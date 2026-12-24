/* The PS1 field's world: built once at boot in integer maths, then the
 * per-frame pieces appended after it each frame. Shapes and places follow
 * the PS2 GS field (ps2/src/hoof3d/h3_field.c) with PS1 polygon counts:
 * fewer sides, no hidden faces, textures that wrap inside 64x64 windows
 * and faces cut to at most 72 units so affine warp and the sort stay
 * small. Vertex colours bake the day and the dusk light. */
#include <string.h>
#include "p3.h"
#include "doomo/palette.h"
#include "doomo/font.h"
#include "../../../slice/slice.h"
#include "../../../slice/score.h"
#include "../../../slice/park_scene.h"

enum { CELL = HOOF_SLICE_CELL, MW = HOOF_SLICE_W, MH = HOOF_SLICE_H };
#define RAMP(r,s) PAL_RAMP(RAMP_##r, s)

/* The tables: the park and the town's far ground (built at boot), then
 * P3_TOWN_SLOTS district slots, then a frame's moving pieces. */
#include "../../../slice/town.h"
enum { PARK_V = 16500, PARK_P = 6750, PARK_O = 1680, DYN_V = 800, DYN_P = 450, DYN_O = 80 };
enum { VMAX = PARK_V + P3_TOWN_SLOTS * P3_SLOT_V + DYN_V, PMAX = PARK_P + P3_TOWN_SLOTS * P3_SLOT_P + DYN_P,
       OMAX = PARK_O + P3_TOWN_SLOTS * P3_SLOT_O + DYN_O };
DOOMO_STATIC_ASSERT(VMAX < 65536 && PMAX < 65536, table_indices_fit);
static unsigned town_park_v = PARK_V, town_park_p = PARK_P, town_park_o = PARK_O;
static unsigned lim_v, lim_p, lim_o;   /* while a slot builds: its end (0: the table's) */
static int town_quantise;              /* a slot's light: colour pairs to a 1/64 step */
static unsigned town_cursor[P3_TOWN_SLOTS][3], town_peak[3];
unsigned p3_town_peak(int k) { return town_peak[k]; }
static unsigned park_used[3];
unsigned p3_park_used(int k) { return park_used[k]; }
P3Vtx p3_vtx[VMAX];
P3Poly p3_poly[PMAX];
P3Object p3_obj[OMAX];
P3Skin p3_skin[P3_SKINS];
uint32_t p3_col[2][P3_COLS], p3_col_now[P3_COLS];
uint8_t p3_sky_rgb[3][3], p3_haze_now[3];
/* This minute's light: how much of each pair's day and dusk colour (256 =
 * all of it) goes into p3_col_now, by channel; lit glass keeps its dusk
 * colour through the night. */
static int day_w[3] = {256, 256, 256}, dusk_w[3], lit_w;
static void colour_now(unsigned i)
{
    uint32_t a = p3_col[0][i], b = p3_col[1][i], out = 0;
    int lit = (b & 255u) >= 200u;
    for (int k = 0; k < 3; ++k) {
        int v = ((int)(a >> (k * 8) & 255u) * day_w[k] + (int)(b >> (k * 8) & 255u) * (lit ? lit_w : dusk_w[k])) >> 8;
        out |= (uint32_t)(v > 255 ? 255 : v) << (k * 8);
    }
    p3_col_now[i] = out;
}
unsigned p3_col_n;
static unsigned static_col_n;
/* The static world's colour pairs are deduplicated through this hash
 * (index + 1, open addressing); a frame's moving pieces append theirs. */
enum { COL_HASH = 4096, COL_STATIC = 1760 };
static uint16_t col_hash[COL_HASH];
static int col_dynamic;
int p3_col_full;
int p3_last_slow;   /* a colour pair found no room (the host test fails) */
static unsigned colour_pair(const uint8_t c[2][3])
{
    uint32_t day = c[0][0] | (uint32_t)c[0][1] << 8 | (uint32_t)c[0][2] << 16;
    uint32_t dusk = c[1][0] | (uint32_t)c[1][1] << 8 | (uint32_t)c[1][2] << 16;
    if (town_quantise) { day &= 0xfcfcfcu; dusk &= 0xfcfcfcu; }
    if (col_dynamic) {
        if (p3_col_n >= P3_COLS) { p3_col_full = 1; return P3_COLS - 1; }
        p3_col[0][p3_col_n] = day; p3_col[1][p3_col_n] = dusk;
        colour_now(p3_col_n);
        return p3_col_n++;
    }
    uint32_t h = (day * 2654435761u ^ dusk * 2246822519u) >> 20;
    for (unsigned probe = 0; probe < COL_HASH; ++probe, h = (h + 1) & (COL_HASH - 1)) {
        unsigned e = col_hash[h];
        if (!e) {
            if (p3_col_n >= COL_STATIC) { p3_col_full = 1; return 0; }
            p3_col[0][p3_col_n] = day; p3_col[1][p3_col_n] = dusk;
            col_hash[h] = (uint16_t)(p3_col_n + 1);
            colour_now(p3_col_n);
            return p3_col_n++;
        }
        if (p3_col[0][e - 1] == day && p3_col[1][e - 1] == dusk) return e - 1;
    }
    p3_col_full = 1;
    return 0;
}
/* Back to the first n pairs (a new landform drops the town's). */
static void colour_reset(unsigned n)
{
    memset(col_hash, 0, sizeof col_hash);
    p3_col_n = 0;
    int dyn = col_dynamic;
    col_dynamic = 0;
    for (unsigned i = 0; i < n; ++i) {
        uint32_t day = p3_col[0][i], dusk = p3_col[1][i];
        uint32_t h = (day * 2654435761u ^ dusk * 2246822519u) >> 20;
        while (col_hash[h]) h = (h + 1) & (COL_HASH - 1);
        col_hash[h] = (uint16_t)(i + 1);
    }
    p3_col_n = n;
    col_dynamic = dyn;
}
unsigned p3_vtx_n, p3_poly_n, p3_obj_n, p3_skin_n, p3_static_obj_n;
int p3_world_full;   /* the static world left too little room for a frame */
static unsigned static_vtx_n, static_poly_n;
const uint8_t p3_fog_rgb[2][3] = {{196, 214, 230}, {150, 112, 160}};
/* What far things fade to (Dec 24): the near range of hills behind them
 * (the sky's own fog colour above at 3/8, the hill green at 5/8), so far
 * trees go grey-green into the hills, not near-white. */
const uint8_t p3_haze_rgb[2][3] = {{155, 174, 168}, {116, 114, 120}};
extern uint16_t p3_res_clut;

/* ---- Integer maths ---------------------------------------------------- */
static const int16_t quarter[65] = {
    0,101,201,301,401,501,601,700,799,897,995,1092,1189,1285,1380,1474,1567,1660,1751,1842,
    1931,2019,2106,2191,2276,2359,2440,2520,2598,2675,2751,2824,2896,2967,3035,3102,3166,
    3229,3290,3349,3406,3461,3513,3564,3612,3659,3703,3745,3784,3822,3857,3889,3920,3948,
    3973,3996,4017,4036,4052,4065,4076,4085,4091,4095,4096};
/* sin of a (4096 = one turn), 4.12 */
static int s12(int a)
{
    a &= 4095;
    int q = a >> 10, f = a & 1023, i = f >> 4, t = f & 15;
    int v0, v1;
    if (q & 1) { i = 64 - i; v0 = quarter[i]; v1 = i ? quarter[i - 1] : 0; }
    else { v0 = quarter[i]; v1 = quarter[i + 1 > 64 ? 64 : i + 1]; }
    int v = v0 + ((v1 - v0) * t >> 4);
    return q >= 2 ? -v : v;
}
static int c12(int a) { return s12(a + 1024); }
static int isqrt(int v)
{
    if (v <= 0) return 0;
    unsigned r = 0, bit = 1u << 30, n = (unsigned)v;
    while (bit > n) bit >>= 2;
    while (bit) {
        if (n >= r + bit) { n -= r + bit; r = (r >> 1) + bit; } else r >>= 1;
        bit >>= 2;
    }
    return (int)r;
}
static void normalize(int n[3])
{
    /* Scale down first so the squares fit 32 bits. */
    int m = 0;
    for (int k = 0; k < 3; ++k) { int a = n[k] < 0 ? -n[k] : n[k]; if (a > m) m = a; }
    while (m > 16000) { for (int k = 0; k < 3; ++k) n[k] /= 2; m /= 2; }
    int l = isqrt(n[0]*n[0] + n[1]*n[1] + n[2]*n[2]);
    if (!l) { n[0] = 0; n[1] = 0; n[2] = 4096; return; }
    for (int k = 0; k < 3; ++k) n[k] = n[k] * 4096 / l;
}
static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int iabs(int v) { return v < 0 ? -v : v; }

/* ---- Builder state ------------------------------------------------------ */
static int cur_skin, cur_emit, uv_scale = 64, base_z = -1000, mirror, textured;
static int albedo[3];
static unsigned cur_obj;
static int band_near, band_far;   /* level-of-detail range for new objects (/8) */
static int raw_mode;           /* vertex colours given directly (shadows, glows) */
static int raw_c[3];
static int near_bias;          /* P3F_NEAR while painting a decal on a face */

static void rgb_of(uint8_t index, int out[3])
{
    uint16_t c = doomo_palette[index];
    out[0] = (c & 31) << 3 | (c & 31) >> 2;
    out[1] = ((c >> 5) & 31) << 3 | ((c >> 5) & 31) >> 2;
    out[2] = ((c >> 10) & 31) << 3 | ((c >> 10) & 31) >> 2;
}

static uint8_t tex_level[P3T_ALL][16][3];

static int skin_for(int tex, uint8_t paint)
{
    for (unsigned i = 0; i < p3_skin_n; ++i)
        if (p3_skin[i].tex == tex && (p3_tex_8bit(tex) || p3_skin[i].paint == paint)) return (int)i;
    if (p3_skin_n >= P3_SKINS) return 0;
    P3Skin *s = &p3_skin[p3_skin_n];
    s->tex = (uint8_t)tex; s->paint = paint;
    if (tex == P3T_NONE) {
        s->tpage = 0; s->clut = 0;
    } else if (p3_tex_8bit(tex)) {
        s->tpage = p3_tex_tpage(tex); s->clut = p3_res_clut;
    } else {
        int a[3];
        uint8_t c[16][3];
        rgb_of(paint, a);
        for (int i = 0; i < 16; ++i) for (int k = 0; k < 3; ++k) c[i][k] = (uint8_t)(tex_level[tex][i][k] * a[k] / 255);
        s->tpage = p3_tex_tpage(tex);
        if (tex == P3T_GLASS) {
            /* After dusk the room lights show: warm panes, dark bars. */
            uint8_t e[16][3];
            for (int i = 0; i < 16; ++i) {
                int bar = tex_level[tex][i][0] > 180;   /* the cream sash */
                e[i][0] = bar ? 58 : 128; e[i][1] = bar ? 44 : (uint8_t)(98 + i * 2); e[i][2] = bar ? 46 : (uint8_t)(54 + i * 4);
            }
            s->clut = p3_make_cluts(c, e);
        } else s->clut = p3_make_cluts(c, NULL);
    }
    return (int)p3_skin_n++;
}

static void material(int tex, uint8_t paint, int scale)
{
    if (tex == P3T_NONE) tex = P3T_SOLID;
    cur_skin = skin_for(tex, paint);
    textured = 1;
    uv_scale = scale; cur_emit = 0; raw_mode = 0;
    rgb_of(paint, albedo);
}

static void begin_object(int kind, int layer)
{
    if (p3_obj_n >= (lim_o ? lim_o : OMAX)) { cur_obj = (lim_o ? lim_o : OMAX) - 1; return; }
    P3Object *o = &p3_obj[p3_obj_n];
    memset(o, 0, sizeof *o);
    o->x0 = 32767; o->y0 = 32767; o->x1 = -32768; o->y1 = -32768; o->z1 = -32768;
    o->kind = (uint8_t)kind; o->layer = (uint8_t)layer;
    o->near_max8 = (uint8_t)band_near; o->far_min8 = (uint8_t)band_far;
    o->v0 = (uint16_t)p3_vtx_n; o->p0 = (uint16_t)p3_poly_n;
    cur_obj = p3_obj_n++;
}
static void end_object(void)
{
    P3Object *o = &p3_obj[cur_obj];
    o->vn = (uint16_t)(p3_vtx_n - o->v0);
    o->pn = (uint16_t)(p3_poly_n - o->p0);
}
/* Another copy of a model object (built at the origin), moved by x,y,z. */
static void instance(unsigned model, int x, int y, int z, int kind, int layer)
{
    if (p3_obj_n >= (lim_o ? lim_o : OMAX) || model >= p3_obj_n) return;
    P3Object *o = &p3_obj[p3_obj_n++];
    *o = p3_obj[model];
    o->kind = (uint8_t)kind; o->layer = (uint8_t)layer;
    o->x0 = (int16_t)(o->x0 + x); o->x1 = (int16_t)(o->x1 + x);
    o->y0 = (int16_t)(o->y0 + y); o->y1 = (int16_t)(o->y1 + y);
    o->z1 = (int16_t)(o->z1 + z);
    o->ox = (int16_t)x; o->oy = (int16_t)y; o->oz = (int16_t)z;
}

/* Sun from the south west, a cool sky fill; dusk keeps a low pink sun.
 * Light is in 1/256; textured skins carry the paint in the CLUT, so their
 * vertex colour is light only (128 = the texel), flat ones multiply it. */
static void light(const int n[3], int ao, uint8_t out[2][3])
{
    static const int sun[2][3] = {{-1720, 2376, 2867}, {-3523, 901, 1393}};
    /* Dec 24: a paint at full sun stays near its own colour (the lawn was
     * lit to 1.6 times it and burnt out); warm sun, a blue sky fill and the
     * lawn's warm bounce under it, so a shaded wall reads as shade. */
    static const int sun_rgb[2][3] = {{214, 190, 146}, {214, 116, 82}};
    static const int sky_rgb[2][3] = {{112, 130, 166}, {98, 92, 150}};
    static const int bounce[2][3] = {{40, 42, 26}, {34, 20, 22}};
    static const int glow[3] = {397, 302, 169};
    for (int d = 0; d < 2; ++d) {
        int lam = (n[0]*sun[d][0] + n[1]*sun[d][1] + n[2]*sun[d][2]) >> 12;
        if (lam < 0) lam = 0;
        int hemi = 184 + (72 * n[2] >> 12);
        for (int k = 0; k < 3; ++k) {
            int l = (sky_rgb[d][k] * hemi >> 8) * ao >> 8;
            l += (sun_rgb[d][k] * lam >> 12) * (115 + (141 * ao >> 8)) >> 8;
            l += (bounce[d][k] * (4096 - n[2]) >> 12) * ao >> 8;
            int v;
            if (textured) {
                if (cur_emit) l = d ? 77 + (glow[k] * cur_emit >> 8) : l + (38 * cur_emit >> 8);
                v = l * 148 >> 8;
            } else {
                v = albedo[k] * l * 296 >> 16;
                if (cur_emit) v = d ? (albedo[k] * 77 >> 8) + (glow[k] * cur_emit >> 8) * 255 / 256
                                    : v + (albedo[k] * 38 * cur_emit >> 16);
            }
            out[d][k] = (uint8_t)clamp(v, 0, 255);
        }
    }
}

static void grow(int x, int y, int z)
{
    P3Object *o = &p3_obj[cur_obj];
    if (x < o->x0) o->x0 = (int16_t)x;
    if (x > o->x1) o->x1 = (int16_t)x;
    if (y < o->y0) o->y0 = (int16_t)y;
    if (y > o->y1) o->y1 = (int16_t)y;
    if (z > o->z1) o->z1 = (int16_t)z;
}

static int vtx(int x, int y, int z, const int n[3], int ao)
{
    if (p3_vtx_n >= (lim_v ? lim_v : VMAX)) return (int)(lim_v ? lim_v : VMAX) - 1;
    P3Vtx *v = &p3_vtx[p3_vtx_n];
    int nn[3] = {n[0], n[1], n[2]};
    if (base_z > -999 && z - base_z < 30) ao = ao * (154 + 102 * clamp(z - base_z, 0, 30) / 30) >> 8;
    if (mirror) { z = -8 - z; nn[2] = -nn[2]; ao = ao * 205 >> 8; }
    v->x = (int16_t)x; v->y = (int16_t)y; v->z = (int16_t)z;
    uint8_t c[2][3];
    /* raw_mode 2: a shadow, half as strong in the dim dusk light. */
    if (raw_mode) for (int d = 0; d < 2; ++d) for (int k = 0; k < 3; ++k) c[d][k] = (uint8_t)(d && raw_mode == 2 ? raw_c[k] / 2 : raw_c[k]);
    else light(nn, ao, c);
    v->col = (uint16_t)colour_pair(c);
    grow(x, y, z);
    return (int)p3_vtx_n++;
}

/* A polygon with texel UVs; shifts them by whole 64-texel repeats so the
 * smallest lands in 0..63 (the 64x64 texture window wraps the rest). */
/* The outward normal of the face being emitted (after the mirror), or
 * none. Faces are stored wound so that front faces turn clockwise on
 * screen; the GPU side culls the rest unless P3F_TWO. */
static int face_n[3], have_n;
static void set_normal(const int n[3])
{
    face_n[0] = n[0]; face_n[1] = n[1]; face_n[2] = mirror ? -n[2] : n[2];
    have_n = 1;
}
static void emit(const int *idx_in, int n, int uv_in[][2], int flags)
{
    if (p3_poly_n >= (lim_p ? lim_p : PMAX)) return;
    int idx[4], uv[4][2];
    for (int i = 0; i < n; ++i) { idx[i] = idx_in[i]; uv[i][0] = uv_in[i][0]; uv[i][1] = uv_in[i][1]; }
    if (have_n && !(flags & P3F_TWO)) {
        const P3Vtx *a = &p3_vtx[idx[0]], *b = &p3_vtx[idx[1]], *c = &p3_vtx[idx[2]];
        int ux = b->x - a->x, uy = b->y - a->y, uz = b->z - a->z, vx = c->x - a->x, vy = c->y - a->y, vz = c->z - a->z;
        int gx = uy*vz - uz*vy, gy = uz*vx - ux*vz, gz = ux*vy - uy*vx;
        int dot = (gx >> 2) * (face_n[0] >> 4) + (gy >> 2) * (face_n[1] >> 4) + (gz >> 2) * (face_n[2] >> 4);
        if (dot < 0) {
            for (int i = 1, j = n - 1; i < j; ++i, --j) {
                int t = idx[i]; idx[i] = idx[j]; idx[j] = t;
                t = uv[i][0]; uv[i][0] = uv[j][0]; uv[j][0] = t;
                t = uv[i][1]; uv[i][1] = uv[j][1]; uv[j][1] = t;
            }
        }
    }
    P3Poly *p = &p3_poly[p3_poly_n++];
    int mu = 1 << 30, mv = 1 << 30;
    for (int i = 0; i < n; ++i) { if (uv[i][0] < mu) mu = uv[i][0]; if (uv[i][1] < mv) mv = uv[i][1]; }
    mu = (mu >= 0 ? mu / 64 : -((-mu + 63) / 64)) * 64;
    mv = (mv >= 0 ? mv / 64 : -((-mv + 63) / 64)) * 64;
    for (int i = 0; i < 4; ++i) {
        int j = i < n ? i : n - 1;
        p->v[i] = (uint16_t)idx[j];
        p->uv[i][0] = (uint8_t)clamp(uv[j][0] - mu, 0, 255);
        p->uv[i][1] = (uint8_t)clamp(uv[j][1] - mv, 0, 255);
    }
    p->skin = (uint8_t)cur_skin;
    p->flags = (uint8_t)((n == 4 ? P3F_QUAD : 0) | flags | near_bias);
}

typedef struct { int x, y, z; } P3;
static int uvs_of(int scale) { return scale > 0 ? 64 * 16 / scale : 16; }  /* texels per unit, x16 */

static void planar(P3 p, const int n[3], int uv[2])
{
    int k = uvs_of(uv_scale);
    int ax = iabs(n[0]), ay = iabs(n[1]), az = iabs(n[2]);
    if (az >= ax && az >= ay) { uv[0] = p.x * k >> 4; uv[1] = p.y * k >> 4; }
    else if (ay >= ax) { uv[0] = p.x * k >> 4; uv[1] = -p.z * k >> 4; }
    else { uv[0] = p.y * k >> 4; uv[1] = -p.z * k >> 4; }
}
static int dist3(P3 a, P3 b) { return isqrt((a.x-b.x)*(a.x-b.x) + (a.y-b.y)*(a.y-b.y) + (a.z-b.z)*(a.z-b.z)); }
static P3 mid(P3 a, P3 b) { return (P3){(a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2}; }

static int MAXE = 96;
/* A flat quad cut into a grid of pieces no longer than MAXE whose UVs
 * stay inside one byte; the pieces share their vertices. */
static P3 bilerp(P3 a, P3 b, P3 c, P3 d, int i, int nu, int j, int nv)
{
    int ux0 = a.x + (b.x - a.x) * i / nu, uy0 = a.y + (b.y - a.y) * i / nu, uz0 = a.z + (b.z - a.z) * i / nu;
    int ux1 = d.x + (c.x - d.x) * i / nu, uy1 = d.y + (c.y - d.y) * i / nu, uz1 = d.z + (c.z - d.z) * i / nu;
    return (P3){ux0 + (ux1 - ux0) * j / nv, uy0 + (uy1 - uy0) * j / nv, uz0 + (uz1 - uz0) * j / nv};
}
static void quad_flat(P3 a, P3 b, P3 c, P3 d, const int n[3], int ao, int flags, int depth)
{
    (void)depth;
    P3 q[4] = {a, b, c, d};
    int uv[4][2], su = 0, sv = 0;
    for (int i = 0; i < 4; ++i) planar(q[i], n, uv[i]);
    int l01 = dist3(a, b), l03 = dist3(a, d);
    int du01 = iabs(uv[1][0] - uv[0][0]) + iabs(uv[1][1] - uv[0][1]);
    int du03 = iabs(uv[3][0] - uv[0][0]) + iabs(uv[3][1] - uv[0][1]);
    int nu = (l01 + MAXE - 1) / MAXE, nv = (l03 + MAXE - 1) / MAXE;
    while (du01 / (nu ? nu : 1) > 160) ++nu;
    while (du03 / (nv ? nv : 1) > 160) ++nv;
    if (nu < 1) nu = 1;
    if (nv < 1) nv = 1;
    if (nu > 8) nu = 8;
    if (nv > 8) nv = 8;
    (void)su; (void)sv;
    int grid[9][9], guv[9][9][2];
    for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) {
        P3 p = bilerp(a, b, c, d, i, nu, j, nv);
        grid[j][i] = vtx(p.x, p.y, p.z, n, ao);
        planar(p, n, guv[j][i]);
    }
    set_normal(n);
    for (int j = 0; j < nv; ++j) for (int i = 0; i < nu; ++i) {
        int idx[4] = {grid[j][i], grid[j][i+1], grid[j+1][i+1], grid[j+1][i]};
        int puv[4][2] = {{guv[j][i][0], guv[j][i][1]}, {guv[j][i+1][0], guv[j][i+1][1]},
                         {guv[j+1][i+1][0], guv[j+1][i+1][1]}, {guv[j+1][i][0], guv[j+1][i][1]}};
        emit(idx, 4, puv, flags);
    }
    have_n = 0;
}
static void tri_flat(P3 a, P3 b, P3 c, const int n[3], int ao, int flags, int depth)
{
    P3 t[3] = {a, b, c};
    int l[3] = {dist3(a, b), dist3(b, c), dist3(c, a)};
    int k = l[0] >= l[1] && l[0] >= l[2] ? 0 : l[1] >= l[2] ? 1 : 2;
    if (depth < 6 && l[k] > MAXE * 3 / 2) {
        P3 m = mid(t[k], t[(k+1)%3]);
        tri_flat(t[k], m, t[(k+2)%3], n, ao, flags, depth + 1);
        tri_flat(m, t[(k+1)%3], t[(k+2)%3], n, ao, flags, depth + 1);
        return;
    }
    int idx[3], uv[3][2];
    for (int i = 0; i < 3; ++i) { planar(t[i], n, uv[i]); idx[i] = vtx(t[i].x, t[i].y, t[i].z, n, ao); }
    set_normal(n);
    emit(idx, 3, uv, flags);
    have_n = 0;
}
/* Convex polygon, up to 8 points, normal given. */
static void poly(const P3 *p, int n, const int nrm[3], int ao, int flags)
{
    if (n == 3) { tri_flat(p[0], p[1], p[2], nrm, ao, flags, 0); return; }
    int i = 1;
    for (; i + 2 < n; i += 2) quad_flat(p[0], p[i], p[i+1], p[i+2], nrm, ao, flags, 0);
    if (i + 1 < n) tri_flat(p[0], p[i], p[i+1], nrm, ao, flags, 0);
}
static void quad_n(P3 a, P3 b, P3 c, P3 d, int nx, int ny, int nz)
{
    int n[3] = {nx, ny, nz};
    if (iabs(nx) + iabs(ny) + iabs(nz) <= 3) { n[0] *= 4096; n[1] *= 4096; n[2] *= 4096; }
    P3 p[4] = {a, b, c, d};
    poly(p, 4, n, 256, 0);
}
static void face_normal(P3 a, P3 b, P3 c, int n[3])
{
    int ux = b.x-a.x, uy = b.y-a.y, uz = b.z-a.z, vx = c.x-a.x, vy = c.y-a.y, vz = c.z-a.z;
    n[0] = uy*vz - uz*vy; n[1] = uz*vx - ux*vz; n[2] = ux*vy - uy*vx;
    normalize(n);
}
static void tri_auto(P3 a, P3 b, P3 c, int up, int flags)
{
    int n[3];
    face_normal(a, b, c, n);
    if ((up && n[2] < 0) || (!up && n[1] < 0 && iabs(n[1]) > iabs(n[2]))) { n[0] = -n[0]; n[1] = -n[1]; n[2] = -n[2]; }
    P3 p[3] = {a, b, c};
    poly(p, 3, n, 256, flags);
}
static void quad_auto(P3 a, P3 b, P3 c, P3 d, int flags)
{
    int n[3];
    face_normal(a, b, c, n);
    if (n[2] < -819 || (iabs(n[2]) <= 819 && n[1] < 0)) { n[0] = -n[0]; n[1] = -n[1]; n[2] = -n[2]; }
    P3 p[4] = {a, b, c, d};
    poly(p, 4, n, 256, flags);
}

/* An axis-aligned box without a floor or a back (the camera always looks
 * north, so north faces are never seen). y0 is north, y1 south. */
static void box(int x0, int x1, int y0, int y1, int z0, int z1)
{
    quad_n((P3){x0,y1,z0}, (P3){x1,y1,z0}, (P3){x1,y1,z1}, (P3){x0,y1,z1}, 0, 1, 0);
    quad_n((P3){x0,y0,z0}, (P3){x0,y1,z0}, (P3){x0,y1,z1}, (P3){x0,y0,z1}, -1, 0, 0);
    quad_n((P3){x1,y0,z0}, (P3){x1,y1,z0}, (P3){x1,y1,z1}, (P3){x1,y0,z1}, 1, 0, 0);
    quad_n((P3){x0,y0,z1}, (P3){x1,y0,z1}, (P3){x1,y1,z1}, (P3){x0,y1,z1}, 0, 0, 1);
}
/* n-sided prism or cone (r1 = 0) around a vertical axis; radii x16. */
static void cylinder(int x, int y, int z0, int z1, int r0, int r1, int sides, int cap)
{
    int k = uvs_of(uv_scale);
    int slope = (r0 - r1) * 4096 / 16 / (z1 - z0 ? z1 - z0 : 1);
    int ring0[12], ring1[12], uv0[12], top = -1;
    if (sides > 11) sides = 11;
    for (int i = 0; i <= sides; ++i) {
        int a = 4096 * i / sides, c = c12(a), s = s12(a);
        int n[3] = {c, s, slope};
        normalize(n);
        ring0[i] = vtx(x + (c * r0 >> 16), y + (s * r0 >> 16), z0, n, 256);
        ring1[i] = vtx(x + (c * r1 >> 16), y + (s * r1 >> 16), z1, n, 256);
        uv0[i] = 128 * i / sides;
    }
    if (cap && r1 > 0) { int up[3] = {0, 0, 4096}; top = vtx(x, y, z1, up, 256); }
    for (int i = 0; i < sides; ++i) {
        int idx[4] = {ring0[i], ring0[i+1], ring1[i+1], ring1[i]};
        int uv[4][2] = {{uv0[i], -z0*k >> 4}, {uv0[i+1], -z0*k >> 4}, {uv0[i+1], -z1*k >> 4}, {uv0[i], -z1*k >> 4}};
        int am = 4096 * (2 * i + 1) / (2 * sides), sn[3] = {c12(am), s12(am), slope};
        normalize(sn);
        set_normal(sn);
        if (r1 > 0) emit(idx, 4, uv, 0);
        else { int t[3] = {idx[0], idx[1], idx[2]}; emit(t, 3, uv, 0); }
        if (top >= 0) {
            int up[3] = {0, 0, 4096};
            set_normal(up);
            int t[3] = {top, ring1[i], ring1[i+1]};
            int tu[3][2] = {{32, 32}, {32 + (c12(4096*i/sides) >> 7), 32 + (s12(4096*i/sides) >> 7)},
                            {32 + (c12(4096*(i+1)/sides) >> 7), 32 + (s12(4096*(i+1)/sides) >> 7)}};
            emit(t, 3, tu, 0);
        }
    }
    have_n = 0;
}
/* A squashed low-poly sphere with smooth normals: crowns, shrubs, fruit. */
static int blob_rings = 3;
static void blob(int x, int y, int z, int rx, int rz, int seg, int ao_low)
{
    const int RINGS = blob_rings;
    int ring[4][10];
    if (seg > 9) seg = 9;
    for (int r = 0; r <= RINGS; ++r) {
        int phi = 2048 * r / RINGS, sp = s12(phi), cp = c12(phi);
        if (RINGS == 2 && r == 1) { sp = 4096; cp = 0; }
        for (int s = 0; s <= seg; ++s) {
            int th = 4096 * s / seg + r * 260;
            int bump = 4096 + (491 * s12(th * 3 + r * 1108 + x * 65) >> 12);
            int n[3] = {sp * c12(th) >> 12, sp * s12(th) >> 12, cp};
            int ao = ao_low + ((256 - ao_low) * (2048 + cp / 2) >> 12);
            int rr = rx * bump >> 12;
            ring[r][s] = vtx(x + (rr * n[0] >> 12), y + (rr * n[1] >> 12), z + (rz * cp >> 12), n, ao);
        }
    }
    int bz = mirror ? -8 - z : z;
    for (int r = 0; r < RINGS; ++r) for (int s = 0; s < seg; ++s) {
        {
            const P3Vtx *a = &p3_vtx[ring[r][s]], *b = &p3_vtx[ring[r+1][s+1 > seg ? seg : s+1]];
            int bn[3] = {(a->x + b->x) / 2 - x, (a->y + b->y) / 2 - y, ((a->z + b->z) / 2 - bz) * 2};
            if (!bn[0] && !bn[1] && !bn[2]) bn[2] = 1;
            face_n[0] = bn[0] * 64; face_n[1] = bn[1] * 64; face_n[2] = bn[2] * 64; have_n = 1;
        }
        int u0 = 192 * s / seg, u1 = 192 * (s + 1) / seg, v0 = 96 * r / RINGS, v1 = 96 * (r + 1) / RINGS;
        if (r == 0) {
            int t[3] = {ring[0][s], ring[1][s], ring[1][s+1]};
            if (RINGS == 2) { int b[3] = {ring[2][s], ring[1][s+1], ring[1][s]}; int ub[3][2] = {{u0, v1}, {u1, v0}, {u0, v0}}; emit(b, 3, ub, 0); }
            int uv[3][2] = {{u0, v0}, {u0, v1}, {u1, v1}};
            emit(t, 3, uv, 0);
        } else if (r == RINGS - 1 && RINGS > 2) {
            int t[3] = {ring[r][s], ring[r+1][s], ring[r][s+1]};
            int uv[3][2] = {{u0, v0}, {u0, v1}, {u1, v0}};
            emit(t, 3, uv, 0);
        } else {
            int q[4] = {ring[r][s], ring[r+1][s], ring[r+1][s+1], ring[r][s+1]};
            int uv[4][2] = {{u0, v0}, {u0, v1}, {u1, v1}, {u1, v0}};
            emit(q, 4, uv, 0);
        }
    }
    have_n = 0;
}
static void gable_x(int x0, int x1, int y0, int y1, int eave, int ridge, int over)
{
    int ym = (y0 + y1) / 2, rise = ridge - eave, run = (y1 - y0) / 2 + over;
    int k = isqrt(rise*rise + run*run);
    int ze = eave - rise * over * 2 / (y1 - y0);
    quad_n((P3){x0-over,ym,ridge}, (P3){x1+over,ym,ridge}, (P3){x1+over,y1+over,ze}, (P3){x0-over,y1+over,ze},
           0, rise * 4096 / k, run * 4096 / k);
    quad_n((P3){x0-over,ym,ridge}, (P3){x1+over,ym,ridge}, (P3){x1+over,y0-over,ze}, (P3){x0-over,y0-over,ze},
           0, -rise * 4096 / k, run * 4096 / k);
}
static void gable_ends_x(int x0, int x1, int y0, int y1, int eave, int ridge)
{
    int ym = (y0 + y1) / 2;
    int w[3] = {-4096, 0, 0}, e[3] = {4096, 0, 0};
    P3 a[3] = {{x0,y0,eave}, {x0,y1,eave}, {x0,ym,ridge}}, b[3] = {{x1,y0,eave}, {x1,y1,eave}, {x1,ym,ridge}};
    poly(a, 3, w, 256, 0); poly(b, 3, e, 256, 0);
}
/* A camera-facing card in the plane y = const, texel UVs. */
static void card(int x, int y, int z, int w, int h, int u0, int v0, int u1, int v1, int flags)
{
    int n[3] = {0, 3973, 993};
    int idx[4] = {vtx(x - w/2, y, z, n, 256), vtx(x + w/2, y, z, n, 256),
                  vtx(x + w/2, y, z + h, n, 256), vtx(x - w/2, y, z + h, n, 256)};
    int uv[4][2] = {{u0, v1}, {u1, v1}, {u1, v0}, {u0, v0}};
    emit(idx, 4, uv, P3F_TWO | flags);
}

/* ---- Scene data --------------------------------------------------------- */
static char tile[MH][MW];
static int anchor[HOOF_PLACES][2];
typedef struct { int y, l, r; } Section;
static Section pond_sec[3][16];
static unsigned pond_n[3];
static int pond_tree[3][2];

static int pond_depth(unsigned p, int x, int y)
{
    unsigned n = pond_n[p];
    if (!n || y < pond_sec[p][0].y - 40 || y > pond_sec[p][n-1].y + 40) return -99;
    if (y <= pond_sec[p][0].y || y >= pond_sec[p][n-1].y) {
        const Section *s = y <= pond_sec[p][0].y ? &pond_sec[p][0] : &pond_sec[p][n-1];
        int dy = iabs(y - s->y), m2 = s->l + s->r, half2 = s->r - s->l;
        int dx = (iabs(2*x - m2) - half2) / 2;
        return -(dy + (dx > 0 ? dx : 0));
    }
    unsigned i = 0;
    while (i + 1 < n && pond_sec[p][i+1].y < y) ++i;
    const Section *a = &pond_sec[p][i], *b = &pond_sec[p][i+1];
    int dyab = b->y - a->y ? b->y - a->y : 1;
    int l = a->l + (b->l - a->l) * (y - a->y) / dyab, r = a->r + (b->r - a->r) * (y - a->y) / dyab;
    int d = x - l < r - x ? x - l : r - x;
    int e = y - pond_sec[p][0].y, f = pond_sec[p][n-1].y - y;
    if (e < d) d = e;
    if (f < d) d = f;
    return d;
}
static int pond_box[3][4];   /* x0, y0, x1, y1 of each pond, 48 units out */
static int water_depth(int x, int y)
{
    int best = -99;
    if (x < 0 || y < 0 || x >= MW * CELL || y >= MH * CELL) return best;   /* the town: no park ponds */
    {
        int near = 0;
        for (unsigned p = 0; p < 3; ++p)
            if (x >= pond_box[p][0] && x <= pond_box[p][2] && y >= pond_box[p][1] && y <= pond_box[p][3]) near = 1;
        if (!near) return best;   /* every pond_depth here is under -8: dry land */
    }
    for (unsigned p = 0; p < 3; ++p) { int d = pond_depth(p, x, y); if (d > best) best = d; }
    return best;
}
static int ground(int x, int y)
{
    int h = hoof_slice_ground(x, y) + hoof_town_lake_depth(x, y);
    int d = water_depth(x, y);
    if (d > 0) h = -4 - (d > 8 ? 8 : d) * 13 / 10;
    else if (d > -8) h = -4 * (8 + d) / 8;
    return h;
}

static uint8_t tile_paint(char t)
{
    switch (t) {
    case '=': case 'L': case 'H': case 'M': return RAMP(PEACH,6);
    case ':': return RAMP(STONE,5);
    case ',': case 'E': case 'S': case 'O': return RAMP(WOOD,6);
    default: return RAMP(GRASS,5);
    }
}
static int tile_tex(char t)
{
    switch (t) {
    case '=': case 'L': case 'H': case 'M': return P3T_PAVE;
    case ':': return P3T_GRAVEL;
    case ',': case 'E': case 'S': case 'O': return P3T_SOIL;
    default: return P3T_GRASS;
    }
}
static int is_path(char t) { return t == ':' || t == '=' || t == 'L' || t == 'H' || t == 'M'; }
static int is_shrub(int col, int row)
{
    if (tile[row][col] != '#') return 0;
    if (row>=9 && row<=10 && col>=9 && col<=10) return 0;
    return row < 11 || row > 12 || !((col >= 2 && col <= 4) || (col >= 19 && col <= 21));
}
static int ground_ao(int x, int y)
{
    int ao = 256;
    int c = x / CELL, r = y / CELL;
    for (int dr = -1; dr <= 1; ++dr) for (int dc = -1; dc <= 1; ++dc) {
        int cc = c + dc, rr = r + dr;
        if (cc < 0 || rr < 0 || cc >= MW || rr >= MH || tile[rr][cc] != '#') continue;
        int nx = clamp(x, cc*CELL, (cc+1)*CELL), ny = clamp(y, rr*CELL, (rr+1)*CELL);
        int d = isqrt((x-nx)*(x-nx) + (y-ny)*(y-ny));
        if (d < 26) { int k = 159 + 97 * d / 26; if (k < ao) ao = k; }
    }
    return ao;
}
static int tint_noise(int x, int y)
{
    int inner = s12(y * 111 / 10) * 1304 >> 12;
    int s = s12(x * 137 / 10 + inner), c = c12(y * 85 / 10 + x * 26 / 10);
    return 235 + (20 * (s * c >> 12) >> 12);
}

/* ---- Terrain ------------------------------------------------------------ */
static void ground_normal(int x, int y, int n[3])
{
    n[0] = (ground(x - 4, y) - ground(x + 4, y)) * 512;
    n[1] = -(ground(x, y - 4) - ground(x, y + 4)) * 512;
    n[2] = 8 * 512;
    normalize(n);
}
/* One map cell: a 2x2 grid of lit, textured quads (4x4 by the water)
 * that share their vertices, plus a single-quad LOD for far views. */
/* Far ground: 4x4 cells as one object of 25 shared vertices and one
 * quad per cell in the cell's main skin (open water left out), shown
 * beyond GROUND_LOD where the cells themselves are hidden. */
enum { GROUND_LOD = 480 };
/* A park cell's 2x2 (or 4x4) quads give way to its one-quad LOD past this
 * (Dec 24: 300 -> 200; the cells were a third of the avenue's polygons). */
enum { PARK_CELL_LOD = 200 };
static void ground_blocks(void)
{
    band_far = GROUND_LOD / 8;
    for (int by = 0; by < MH; by += 4) for (int bx = 0; bx < MW; bx += 4) {
        begin_object(O_CELL, L_GROUND);
        material(P3T_GRASS, RAMP(BONE,7), 64);
        int grid[5][5], up[3] = {0, 0, 4096};
        int nr = MH - by < 4 ? MH - by : 4, nc = MW - bx < 4 ? MW - bx : 4;
        for (int j = 0; j <= nr; ++j) for (int i = 0; i <= nc; ++i) {
            int x = (bx + i) * CELL, y = (by + j) * CELL, n[3];
            ground_normal(x, y, n);
            grid[j][i] = vtx(x, y, ground(x, y), n, ground_ao(x, y) * tint_noise(x, y) >> 8);
        }
        (void)up;
        for (int j = 0; j < nr; ++j) for (int i = 0; i < nc; ++i) {
            char t = tile[by + j][bx + i];
            int cx = (bx + i) * CELL + CELL / 2, cy = (by + j) * CELL + CELL / 2;
            if (t == '~' && water_depth(cx, cy) > 8) continue;
            int tex = tile_tex(t);
            uint8_t paint = t == '#' ? RAMP(GRASS,4) : tex == P3T_GRASS ? RAMP(BONE,7) : tile_paint(t);
            if (t == '~') { tex = P3T_SAND; paint = RAMP(PEACH,6); }
            cur_skin = skin_for(tex, paint);
            int idx[4] = {grid[j][i], grid[j][i+1], grid[j+1][i+1], grid[j+1][i]};
            int uv[4][2] = {{0, 0}, {64, 0}, {64, 64}, {0, 64}};
            emit(idx, 4, uv, P3F_TWO);
        }
        end_object();
    }
    band_far = 0;
}

static void terrain_cell(int col, int row)
{
    char t = tile[row][col];
    int sub = 2;
    for (int dr = -1; dr <= 1; ++dr) for (int dc = -1; dc <= 1; ++dc) {
        int rr = row + dr, cc = col + dc;
        if (rr >= 0 && cc >= 0 && rr < MH && cc < MW && tile[rr][cc] == '~') sub = 4;
    }
    int step = CELL / sub, x0 = col*CELL, y0 = row*CELL;
    begin_object(O_CELL, L_GROUND);
    uint8_t base = tile_paint(t);
    int tex = tile_tex(t);
    if (t == '#') base = RAMP(GRASS,4);
    if (tex == P3T_GRASS) base = RAMP(BONE,7);
    material(tex, base, 64);
    int grid[5][5];
    for (int j = 0; j <= sub; ++j) for (int i = 0; i <= sub; ++i) {
        int x = x0 + i*step, y = y0 + j*step, n[3];
        int h = ground(x, y);
        ground_normal(x, y, n);
        int ao = ground_ao(x, y) * tint_noise(x, y) >> 8;
        if (h < 0) ao = ao * (192 + 64 * clamp(h + 12, 0, 12) / 12) >> 8;
        grid[j][i] = vtx(x, y, h, n, ao);
    }
    int sk_main = cur_skin, sk_bank = skin_for(P3T_SAND, RAMP(PEACH,6)), uniform = 1, emitted = 0;
    for (int j = 0; j < sub; ++j) for (int i = 0; i < sub; ++i) {
        int wet = 0, dry = 0;
        for (int k = 0; k < 4; ++k) {
            int x = x0 + (i + (k == 1 || k == 2)) * step, y = y0 + (j + (k >= 2)) * step;
            int h = p3_vtx[grid[j + (k >= 2)][i + (k == 1 || k == 2)]].z;
            if (h < -4 && water_depth(x, y) > 0) ++wet;
            if (h >= 0) ++dry;
        }
        if (wet == 4) { uniform = 0; continue; }  /* open water: the pond shows */
        int bank = (t == '~' || dry < 4) && water_depth(x0 + i*step + step/2, y0 + j*step + step/2) > -12;
        cur_skin = bank ? sk_bank : sk_main;
        if (bank) uniform = 0;
        int idx[4] = {grid[j][i], grid[j][i+1], grid[j+1][i+1], grid[j+1][i]};
        int u0 = (i*step) & 63, v0 = (j*step) & 63;
        int uv[4][2] = {{u0, v0}, {u0 + step, v0}, {u0 + step, v0 + step}, {u0, v0 + step}};
        emit(idx, 4, uv, 0);
        ++emitted;
    }
    if (uniform && emitted) {
        /* The LOD quad owns the last four vertices, so a far cell
         * transforms only those. */
        cur_skin = sk_main;
        int idx[4];
        const int corner[4][2] = {{0, 0}, {0, sub}, {sub, sub}, {sub, 0}};
        for (int k = 0; k < 4; ++k) {
            const P3Vtx *g = &p3_vtx[grid[corner[k][0]][corner[k][1]]];
            idx[k] = (int)p3_vtx_n;
            if (p3_vtx_n < VMAX) p3_vtx[p3_vtx_n++] = *g;
        }
        int uv[4][2] = {{0, 0}, {64, 0}, {64, 64}, {0, 64}};
        emit(idx, 4, uv, 0);
        p3_obj[cur_obj].coarse = PARK_CELL_LOD / 8;
    }
    end_object();
}

/* Lawn beyond the town (Dec 23: the town's districts have their own
 * ground): 64-unit quads in 3x3 blocks in the band 576 units west and
 * north of the park, then 576-unit tiles three deep round the whole town. */
static void outer_ground(void)
{
    int up[3] = {0, 0, 4096};
    enum { T = 576, NB = 192 };
    const int TW = HOOF_TOWN_W * CELL, TH = HOOF_TOWN_H * CELL;
    for (int by = -T; by < 3*T; by += NB) for (int bx = -T; bx < 4*T; bx += NB) {
        if (bx >= 0 && by >= 0) continue;
        begin_object(O_CELL, L_GROUND);
        material(P3T_GRASS, RAMP(GRASS,4), 64);
        int grid[4][4];
        for (int j = 0; j <= 3; ++j) for (int i = 0; i <= 3; ++i)
            grid[j][i] = vtx(bx + i*64, by + j*64, 0, up, 230 * tint_noise(bx + i*64, by + j*64) >> 8);
        for (int j = 0; j < 3; ++j) for (int i = 0; i < 3; ++i) {
            int idx[4] = {grid[j][i], grid[j][i+1], grid[j+1][i+1], grid[j+1][i]};
            int uv[4][2] = {{0, 0}, {64, 0}, {64, 64}, {0, 64}};
            emit(idx, 4, uv, 0);
        }
        int idx[4];
        const int corner[4][2] = {{0, 0}, {0, 3}, {3, 3}, {3, 0}};
        for (int k = 0; k < 4; ++k) {
            idx[k] = (int)p3_vtx_n;
            if (p3_vtx_n < VMAX) p3_vtx[p3_vtx_n++] = p3_vtx[grid[corner[k][0]][corner[k][1]]];
        }
        int uv[4][2] = {{0, 0}, {192, 0}, {192, 192}, {0, 192}};
        emit(idx, 4, uv, 0);
        p3_obj[cur_obj].coarse = 300 / 8;
        end_object();
    }
    for (int by = -3*T; by < TH + 3*T; by += T) for (int bx = -3*T; bx < TW + 3*T; bx += T) {
        if (bx >= 0 && by >= 0 && bx < TW && by < TH) continue;
        if (bx >= -T && by >= -T && bx < 4*T && by < 3*T) continue;
        begin_object(O_GROUND, L_GROUND);
        material(P3T_GRASS, RAMP(GRASS,4), 64);
        int idx[4] = {vtx(bx, by, 0, up, 220), vtx(bx + T, by, 0, up, 220),
                      vtx(bx + T, by + T, 0, up, 220), vtx(bx, by + T, 0, up, 220)};
        int uv[4][2] = {{0, 0}, {255, 0}, {255, 255}, {0, 255}};
        emit(idx, 4, uv, 0);
        end_object();
    }
}

/* Stone setts along the lanes, the gravel loop and both avenue verges. */
static void kerbs(void)
{
    int up[3] = {0, 0, 4096};
    band_near = 260 / 8;   /* Dec 24: 360 -> 260 (a fifth of the avenue's polygons were setts) */
    for (int row = 0; row < MH; ++row) for (int chunk = 0; chunk < MW; chunk += 4) {
        begin_object(O_GROUND, L_FLAT);
        for (int col = chunk; col < chunk + 4 && col < MW; ++col) {
            char t = tile[row][col];
            if (!is_path(t)) continue;
            material(P3T_STONE, t == ':' ? RAMP(STONE,4) : RAMP(PEACH,4), 16);
            int x0 = col*CELL, x1 = x0 + CELL, y0 = row*CELL, y1 = y0 + CELL;
            int g = hoof_slice_ground((x0+x1)/2, (y0+y1)/2);
            if (g < -1) continue;
            for (int side = 0; side < 4; ++side) {
                int cc = col + (side == 0 ? -1 : side == 1 ? 1 : 0), rr = row + (side == 2 ? -1 : side == 3 ? 1 : 0);
                char o = (cc >= 0 && rr >= 0 && cc < MW && rr < MH) ? tile[rr][cc] : '#';
                if (is_path(o)) continue;
                int ax = side == 1 ? x1 - 4 : x0, bx = side == 0 ? x0 + 4 : x1;
                int ay = side == 3 ? y1 - 4 : y0, by = side == 2 ? y0 + 4 : y1;
                P3 p[4] = {{ax,ay,g+1}, {bx,ay,g+1}, {bx,by,g+1}, {ax,by,g+1}};
                poly(p, 4, up, 230, 0);
            }
        }
        end_object();
    }
    band_near = 0;
}

/* ---- Objects ------------------------------------------------------------ */
static void shadow_fan(int x, int y, int rx, int ry, int dark, int segs)
{
    /* A soft blob for the subtractive shadow layer: dark centre, clear rim. */
    raw_mode = 2; cur_skin = skin_for(P3T_NONE, 0); textured = 0;
    int up[3] = {0, 0, 4096};
    raw_c[0] = dark; raw_c[1] = dark * 15 / 16; raw_c[2] = dark * 3 / 4;
    int c = vtx(x, y, ground(x, y), up, 256);
    raw_c[0] = raw_c[1] = raw_c[2] = 0;
    int rim[17];
    if (segs > 16) segs = 16;
    for (int i = 0; i <= segs; ++i) {
        int a = 4096 * i / segs, px = x + (c12(a) * rx >> 12), py = y + (s12(a) * ry >> 12);
        rim[i] = vtx(px, py, ground(px, py), up, 256);
    }
    int uv[3][2] = {{0, 0}, {0, 0}, {0, 0}};
    for (int i = 0; i < segs; ++i) { int t[3] = {c, rim[i], rim[i+1]}; emit(t, 3, uv, P3F_TWO); }
    raw_mode = 0;
}
static void glow_fan(int x, int y, int z, int r, int vertical, int cr, int cg, int cb, int segs)
{
    raw_mode = 1; cur_skin = skin_for(P3T_NONE, 0); textured = 0;
    int up[3] = {0, 0, 4096};
    raw_c[0] = cr; raw_c[1] = cg; raw_c[2] = cb;
    int c = vtx(x, y, z, up, 256);
    raw_c[0] = raw_c[1] = raw_c[2] = 0;
    int rim[13];
    if (segs > 12) segs = 12;
    for (int i = 0; i <= segs; ++i) {
        int a = 4096 * i / segs;
        rim[i] = vertical ? vtx(x + (c12(a) * r >> 12), y, z + (s12(a) * r >> 12), up, 256)
                          : vtx(x + (c12(a) * r >> 12), y + (s12(a) * r * 7 / 10 >> 12), z, up, 256);
    }
    int uv[3][2] = {{0, 0}, {0, 0}, {0, 0}};
    for (int i = 0; i < segs; ++i) { int t[3] = {c, rim[i], rim[i+1]}; emit(t, 3, uv, P3F_TWO); }
    raw_mode = 0;
}

static void tree_far_model(int x, int y, int z, int variation)
{
    int oak = variation & 1, h = 58 + variation * 6;
    begin_object(O_MODEL, L_OBJ);
    material(P3T_BARK, RAMP(WOOD,3), 24);
    cylinder(x, y, z, z + h * 6 / 10, 80, 48, 3, 0);
    material(P3T_LEAF, oak ? RAMP(GRASS,5) : RAMP(MINT,4), 48);
    blob_rings = 2;
    if (oak) blob(x, y, z + h * 55 / 100 + 14, 27, 22, 4, 150);
    else cylinder(x, y, z + 18, z + h + 8, 24*16, 0, 4, 0);
    blob_rings = 3;
    end_object();
}
static void tree_model(int x, int y, int z, int variation)
{
    int oak = variation & 1, h = 58 + variation * 6;
    begin_object(O_MODEL, mirror ? L_UNDER : L_OBJ);
    material(P3T_BARK, variation == 3 ? RAMP(BONE,5) : RAMP(WOOD,3), 24);
    base_z = z;
    cylinder(x, y, z, z + h * 62 / 100, 88, 51, 4, 0);
    base_z = -1000;
    int lo = z + h * 55 / 100;
    if (oak) {
        material(P3T_LEAF, RAMP(GRASS,5), 48);
        blob(x - 9, y - 3, lo + 11, 21, 17, 5, 140);
        blob_rings = 2;
        blob(x + 10, y + 4, lo + 8, 22, 17, 5, 140);
        blob_rings = 3;
    } else {
        material(P3T_LEAF, RAMP(MINT,4), 40);
        for (int k = 0; k < 2; ++k)
            cylinder(x, y, z + 18 + k * 22, z + 52 + k * 20, (25 - k * 7) * 16, 0, 5, 0);
    }
    if (!mirror) {
        /* Leaf cards: two crossing cut-out panes soften the silhouette. */
        material(P3T_LEAF, oak ? RAMP(GRASS,5) : RAMP(MINT,4), 64);
        int s = oak ? 54 : 44, zc = oak ? lo - 4 : z + 22;
        for (int k = 0; k < 1; ++k) {
            int a = 1365 * k + 683 + variation * 300, cx = c12(a) * s / 2 >> 12, cy = s12(a) * s / 2 >> 12;
            int n[3] = {-s12(a) * 2 / 5, c12(a) * 2 / 5, 3686};
            int idx[4] = {vtx(x - cx, y - cy, zc, n, 192), vtx(x + cx, y + cy, zc, n, 192),
                          vtx(x + cx, y + cy, zc + s * 85 / 100, n, 256), vtx(x - cx, y - cy, zc + s * 85 / 100, n, 256)};
            int uv[4][2] = {{0, 63}, {63, 63}, {63, 0}, {0, 0}};
            emit(idx, 4, uv, P3F_TWO);
        }
    }
    end_object();
}

/* Trees are instances of eight models (four kinds, near and far), their
 * pond reflections of four more, so the park's ninety trees cost the
 * memory of twelve. */
enum { TREE_LOD = 330, BUILDING_LOD = 330 };
static unsigned lamp_pool, lamp_halo;   /* a town lamp's light, instanced */
static unsigned tree_near[4], tree_farm[4], tree_mirror[4], tree_shadow[2], tree_card[2];
enum { TREE_CARD = 620 };
static int ground(int x, int y);
static void tree_models(void)
{
    for (int v = 0; v < 4; ++v) {
        band_far = TREE_LOD / 8; band_near = TREE_CARD / 8;
        tree_farm[v] = p3_obj_n; tree_far_model(0, 0, 0, v);
        band_far = 0; band_near = 0;
        band_near = TREE_LOD / 8; tree_near[v] = p3_obj_n; tree_model(0, 0, 0, v); band_near = 0;
        band_near = 700 / 8; mirror = 1; tree_mirror[v] = p3_obj_n; tree_model(0, 0, 0, v); mirror = 0; band_near = 0;
    }
    /* Beyond TREE_CARD a tree is one cut-out card. */
    band_far = TREE_CARD / 8;
    for (int oak = 0; oak < 2; ++oak) {
        tree_card[oak] = p3_obj_n;
        begin_object(O_MODEL, L_OBJ);
        material(P3T_LEAF, oak ? RAMP(GRASS,5) : RAMP(MINT,4), 64);
        card(0, 0, 6, oak ? 62 : 52, oak ? 70 : 76, 0, 0, 63, 63, 0);
        end_object();
    }
    band_far = 0;
    band_near = 600 / 8;
    for (int oak = 0; oak < 2; ++oak) {
        tree_shadow[oak] = p3_obj_n;   /* (the lamps' pool and halo follow) */
        begin_object(O_MODEL, L_SHADOW);
        shadow_fan(16, -12, oak ? 34 : 26, oak ? 24 : 20, 70, 8);
        end_object();
    }
    band_near = 700 / 8;
    lamp_pool = p3_obj_n; begin_object(O_MODEL, L_POOL); glow_fan(0, 6, 2, 50, 0, 120, 80, 40, 10); end_object();
    p3_obj[cur_obj].dusk_only = 1;
    lamp_halo = p3_obj_n; begin_object(O_MODEL, L_GLOW); glow_fan(0, 1, 45, 14, 1, 130, 92, 50, 8); end_object();
    p3_obj[cur_obj].dusk_only = 1;
    band_near = 0;
}
static void tree(int x, int y, int z, int variation)
{
    if (mirror) { instance(tree_mirror[variation], x, y, 0, O_MIRROR, L_UNDER); return; }
    instance(tree_farm[variation], x, y, z, O_TREE_FAR, L_OBJ);
    instance(tree_card[variation & 1], x, y, z, O_TREE_FAR, L_OBJ);
    if (p3_obj_n) {   /* the card turns to face an orbiting lens */
        P3Object *c = &p3_obj[p3_obj_n - 1];
        c->spin = 3;
        c->y0 = (int16_t)(c->y0 - 32); c->y1 = (int16_t)(c->y1 + 32);
    }
    instance(tree_near[variation], x, y, z, O_TREE, L_OBJ);
    instance(tree_shadow[variation & 1], x, y, z, O_GROUND, L_SHADOW);
}

static void hedge(int west, int east, int row)
{
    int l = west*CELL + 2, r = (east+1)*CELL - 2, back = row*CELL + 3, front = back + CELL - 6;
    int z = hoof_slice_ground(west*CELL, row*CELL);
    begin_object(O_TREE, L_OBJ);
    MAXE = 150;
    material(P3T_LEAF, RAMP(GRASS,3), 32);
    base_z = z;
    quad_n((P3){l,front-3,z}, (P3){r,front-3,z}, (P3){r,front-3,z+9}, (P3){l,front-3,z+9}, 0, 1, 0);
    quad_n((P3){l,back+3,z}, (P3){l,front-3,z}, (P3){l,front-3,z+9}, (P3){l,back+3,z+9}, -1, 0, 0);
    quad_n((P3){r,back+3,z}, (P3){r,front-3,z}, (P3){r,front-3,z+9}, (P3){r,back+3,z+9}, 1, 0, 0);
    base_z = -1000;
    material(P3T_LEAF, RAMP(GRASS,4), 32);
    quad_n((P3){l,front-3,z+9}, (P3){r,front-3,z+9}, (P3){r,front-9,z+15}, (P3){l,front-9,z+15}, 0, 2896, 2896);
    quad_n((P3){l,back+9,z+15}, (P3){r,back+9,z+15}, (P3){r,front-9,z+15}, (P3){l,front-9,z+15}, 0, 0, 1);
    MAXE = 96;
    end_object();
}

static void window_pane(int x0, int x1, int y, int z0, int z1)
{
    material(P3T_WOOD, RAMP(BONE,7), 32);
    quad_n((P3){x0-3,y+2,z0-3}, (P3){x1+3,y+2,z0-3}, (P3){x1+3,y+2,z1+3}, (P3){x0-3,y+2,z1+3}, 0, 1, 0);
    quad_n((P3){x0-5,y+5,z0-2}, (P3){x1+5,y+5,z0-2}, (P3){x1+5,y-1,z0-2}, (P3){x0-5,y-1,z0-2}, 0, 0, 1);
    material(P3T_GLASS, RAMP(BONE,7), 32);
    cur_emit = 256;
    near_bias = P3F_NEAR;
    int n[3] = {0, 4096, 0};
    int k = 64 * 16 / 32;
    int idx[4] = {vtx(x0, y + 3, z0, n, 256), vtx(x1, y + 3, z0, n, 256), vtx(x1, y + 3, z1, n, 256), vtx(x0, y + 3, z1, n, 256)};
    int uv[4][2] = {{0, 63}, {clamp((x1 - x0) * k >> 4, 8, 63), 63}, {clamp((x1 - x0) * k >> 4, 8, 63), 0}, {0, 0}};
    set_normal(n);
    emit(idx, 4, uv, 0);
    have_n = 0;
    near_bias = 0;
    cur_emit = 0;
}
static void side_window(int x, int y0, int y1, int z0, int z1, int out)
{
    material(P3T_WOOD, RAMP(BONE,7), 32);
    int xx = x + out * 2;
    quad_n((P3){xx,y0-3,z0-3}, (P3){xx,y1+3,z0-3}, (P3){xx,y1+3,z1+3}, (P3){xx,y0-3,z1+3}, out, 0, 0);
    material(P3T_GLASS, RAMP(BONE,7), 32);
    cur_emit = 256;
    near_bias = P3F_NEAR;
    int n[3] = {out * 4096, 0, 0};
    xx = x + out * 3;
    int idx[4] = {vtx(xx, y0, z0, n, 256), vtx(xx, y1, z0, n, 256), vtx(xx, y1, z1, n, 256), vtx(xx, y0, z1, n, 256)};
    int uv[4][2] = {{0, 63}, {63, 63}, {63, 0}, {0, 0}};
    set_normal(n);
    emit(idx, 4, uv, 0);
    have_n = 0;
    near_bias = 0;
    cur_emit = 0;
}
static void sign(int x, int y, int z, int half, int word)
{
    static const int len[4] = {4, 3, 6, 5};
    int w = len[word] * 6 + 4, h = 2 * half * 12 / w;
    if (h < 6) h = 6;
    material(P3T_WOOD, RAMP(WOOD,2), 32);
    quad_n((P3){x-half-2,y+1,z-2}, (P3){x+half+2,y+1,z-2}, (P3){x+half+2,y+1,z+h+2}, (P3){x-half-2,y+1,z+h+2}, 0, 1, 0);
    material(P3T_SIGN, RAMP(BONE,7), 64);
    near_bias = P3F_NEAR;
    int n[3] = {0, 4096, 0};
    int u0 = (64 - w) / 2, u1 = u0 + w;
    int idx[4] = {vtx(x - half, y + 2, z, n, 256), vtx(x + half, y + 2, z, n, 256),
                  vtx(x + half, y + 2, z + h, n, 256), vtx(x - half, y + 2, z + h, n, 256)};
    int uv[4][2] = {{u0, word*16 + 14}, {u1, word*16 + 14}, {u1, word*16 + 2}, {u0, word*16 + 2}};
    set_normal(n);
    emit(idx, 4, uv, 0);
    have_n = 0;
    near_bias = 0;
}

/* Roof shadow: the footprint swept away from the sun, with a soft ring. */
static void cast_shadow(int x0, int x1, int y0, int y1, int h)
{
    begin_object(O_GROUND, L_SHADOW);
    raw_mode = 2; cur_skin = skin_for(P3T_NONE, 0); textured = 0;
    int dx = h * 52 / 100, dy = -h * 62 / 100;
    P3 hull[6] = {{x0,y1,0}, {x1,y1,0}, {x1+dx,y1+dy,0}, {x1+dx,y0+dy,0}, {x0+dx,y0+dy,0}, {x0,y0,0}};
    int up[3] = {0, 0, 4096};
    int in[6], out[6], cx = (x0 + x1 + dx) / 2, cy = (y0 + y1 + dy) / 2;
    for (int i = 0; i < 6; ++i) {
        raw_c[0] = 72; raw_c[1] = 68; raw_c[2] = 54;
        in[i] = vtx(hull[i].x, hull[i].y, ground(hull[i].x, hull[i].y), up, 256);
        int ox = hull[i].x + (hull[i].x - cx) * 12 / 100, oy = hull[i].y + (hull[i].y - cy) * 12 / 100;
        raw_c[0] = raw_c[1] = raw_c[2] = 0;
        out[i] = vtx(ox, oy, ground(ox, oy), up, 256);
    }
    int uv[4][2] = {{0}};
    for (int i = 1; i + 1 < 6; ++i) { int t[3] = {in[0], in[i], in[i+1]}; emit(t, 3, uv, P3F_TWO); }
    for (int i = 0; i < 6; ++i) {
        int j = (i + 1) % 6;
        int q[4] = {in[i], out[i], out[j], in[j]};
        emit(q, 4, uv, P3F_TWO);
    }
    raw_mode = 0;
    end_object();
}

static void field_station(void)
{
    int door = anchor[HOOF_PLACE_HOME][0];
    int front = anchor[HOOF_PLACE_HOME][1] - CELL/2, left = 2*CELL + 5, right = left + 3*CELL - 10;
    int back = front - 2*CELL + 5, z = 0;
    cast_shadow(left - 5, right + 5, back, front + 18, 98);
    begin_object(O_HOME, L_OBJ);
    material(P3T_STONE, RAMP(STONE,5), 24);
    box(left - 2, right + 2, back - 2, front + 2, z, z + 9);
    material(P3T_PLASTER, RAMP(BONE,6), 32);
    base_z = z;
    box(left, right, back, front, z + 9, z + 60);
    base_z = -1000;
    material(P3T_WOOD, RAMP(WOOD,3), 32);
    box(left - 1, right + 1, back - 1, front + 1, z + 60, z + 66);
    material(P3T_PLASTER, RAMP(BONE,6), 32);
    gable_ends_x(left, right, back, front, z + 66, z + 98);
    material(P3T_ROOF, RAMP(PASTEL_PINK,3), 28);
    gable_x(left, right, back, front, z + 66, z + 98, 7);
    material(P3T_WOOD, RAMP(WOOD,2), 32);
    box(left - 8, right + 8, (back + front) / 2 - 2, (back + front) / 2 + 2, z + 97, z + 101);
    int ridge = (back + front) / 2;
    material(P3T_STONE, RAMP(STONE,4), 20);
    box(left + 20, left + 35, ridge - 5, ridge + 14, z + 80, z + 114);
    material(P3T_STONE, RAMP(STONE,6), 20);
    box(left + 18, left + 37, ridge - 7, ridge + 16, z + 112, z + 117);
    for (int i = 0; i < 2; ++i) {
        int wx = i ? right - 43 : left + 20;
        material(P3T_WOOD, RAMP(MINT,3), 32);
        near_bias = P3F_NEAR;
        quad_n((P3){wx-11,front+2,z+19}, (P3){wx-4,front+2,z+19}, (P3){wx-4,front+2,z+47}, (P3){wx-11,front+2,z+47}, 0, 1, 0);
        quad_n((P3){wx+30,front+2,z+19}, (P3){wx+37,front+2,z+19}, (P3){wx+37,front+2,z+47}, (P3){wx+30,front+2,z+47}, 0, 1, 0);
        near_bias = 0;
        window_pane(wx, wx + 26, front, z + 23, z + 45);
    }
    material(P3T_WOOD, RAMP(WOOD,2), 24);
    box(door - 14, door + 14, front - 1, front + 1, z + 9, z + 47);
    material(P3T_WOOD, RAMP(MINT,3), 24);
    near_bias = P3F_NEAR;
    quad_n((P3){door-11,front+2,z+9}, (P3){door+11,front+2,z+9}, (P3){door+11,front+2,z+44}, (P3){door-11,front+2,z+44}, 0, 1, 0);
    near_bias = 0;
    window_pane(door - 6, door + 6, front + 1, z + 30, z + 39);
    for (int wy = back + 15; wy < front - 22; wy += 57) {
        side_window(left, wy + 3, wy + 24, z + 24, z + 44, -1);
        side_window(right, wy + 3, wy + 24, z + 24, z + 44, 1);
    }
    /* The dormer and the bay window. */
    int dx = left + 36, dy = front - 20, dz = z + 78;
    material(P3T_PLASTER, RAMP(BONE,6), 32);
    box(dx - 14, dx + 14, dy - 20, dy + 3, dz - 6, dz + 8);
    material(P3T_ROOF, RAMP(PASTEL_PINK,3), 28);
    quad_auto((P3){dx-17,dy-20,dz+6}, (P3){dx,dy-20,dz+22}, (P3){dx,dy+5,dz+22}, (P3){dx-17,dy+5,dz+6}, 0);
    quad_auto((P3){dx,dy-20,dz+22}, (P3){dx+17,dy-20,dz+6}, (P3){dx+17,dy+5,dz+6}, (P3){dx,dy+5,dz+22}, 0);
    material(P3T_PLASTER, RAMP(BONE,6), 32);
    tri_auto((P3){dx-14,dy+3,dz+8}, (P3){dx,dy+3,dz+20}, (P3){dx+14,dy+3,dz+8}, 0, 0);
    window_pane(dx - 6, dx + 6, dy + 3, dz - 3, dz + 7);
    int bx = right - 30, by = front, bz = z;
    material(P3T_PLASTER, RAMP(MINT,2), 32);
    box(bx - 14, bx + 14, by, by + 15, bz + 9, bz + 18);
    material(P3T_GLASS, RAMP(BONE,7), 24);
    cur_emit = 256;
    quad_auto((P3){bx-21,by,bz+18}, (P3){bx-14,by+15,bz+18}, (P3){bx-14,by+15,bz+45}, (P3){bx-21,by,bz+45}, 0);
    quad_auto((P3){bx+14,by+15,bz+18}, (P3){bx+21,by,bz+18}, (P3){bx+21,by,bz+45}, (P3){bx+14,by+15,bz+45}, 0);
    quad_n((P3){bx-14,by+15,bz+18}, (P3){bx+14,by+15,bz+18}, (P3){bx+14,by+15,bz+45}, (P3){bx-14,by+15,bz+45}, 0, 1, 0);
    cur_emit = 0;
    material(P3T_ROOF, RAMP(MINT,3), 24);
    tri_auto((P3){bx-21,by,bz+45}, (P3){bx,by-2,bz+57}, (P3){bx-14,by+15,bz+45}, 1, 0);
    tri_auto((P3){bx-14,by+15,bz+45}, (P3){bx,by-2,bz+57}, (P3){bx+14,by+15,bz+45}, 1, 0);
    tri_auto((P3){bx+14,by+15,bz+45}, (P3){bx,by-2,bz+57}, (P3){bx+21,by,bz+45}, 1, 0);
    /* Porch: deck, two posts and a cross gable over the door. */
    int py = front + 15, pl = door - 27, pr = door + 27;
    material(P3T_WOOD, RAMP(WOOD,5), 24);
    box(pl - 4, pr + 4, front, py + 4, z, z + 4);
    material(P3T_WOOD, RAMP(BONE,7), 24);
    cylinder(pl + 5, py, z + 4, z + 48, 40, 40, 4, 0);
    cylinder(pr - 5, py, z + 4, z + 48, 40, 40, 4, 0);
    box(pl - 3, pr + 3, py - 2, py + 2, z + 46, z + 51);
    material(P3T_ROOF, RAMP(PASTEL_PINK,3), 28);
    quad_auto((P3){pl-3,front-26,z+49}, (P3){door,front-26,z+79}, (P3){door,py+4,z+79}, (P3){pl-3,py+4,z+49}, 0);
    quad_auto((P3){door,front-26,z+79}, (P3){pr+3,front-26,z+49}, (P3){pr+3,py+4,z+49}, (P3){door,py+4,z+79}, 0);
    material(P3T_PLASTER, RAMP(BONE,6), 32);
    tri_auto((P3){pl,py,z+51}, (P3){door,py,z+76}, (P3){pr,py,z+51}, 0, 0);
    material(P3T_WOOD, RAMP(WOOD,3), 32);
    tri_auto((P3){pl+6,py+1,z+53}, (P3){door,py+1,z+70}, (P3){pr-6,py+1,z+53}, 0, P3F_NEAR);
    sign(door, py + 3, z + 53, 14, 0);
    end_object();
}

static void laboratory(void)
{
    int door = anchor[HOOF_PLACE_LAB][0];
    int front = anchor[HOOF_PLACE_LAB][1] - CELL/2, left = 19*CELL + 5, right = left + 3*CELL - 10;
    int back = front - 2*CELL + 5, z = 0;
    cast_shadow(left - 5, right + 5, back, front + 4, 72);
    begin_object(O_LAB, L_OBJ);
    material(P3T_STONE, RAMP(STEEL,3), 24);
    box(left - 1, right + 1, back - 1, front + 1, z, z + 8);
    material(P3T_PLASTER, RAMP(MINT,6), 32);
    base_z = z;
    box(left, right, back, front, z + 8, z + 60);
    base_z = -1000;
    material(P3T_STONE, RAMP(STEEL,5), 32);
    box(left - 5, right + 5, back - 3, front + 4, z + 61, z + 69);
    material(P3T_STONE, RAMP(MINT,2), 32);
    box(left - 6, right + 6, back - 4, front + 5, z + 58, z + 61);
    material(P3T_GRAVEL, RAMP(BONE,7), 32);
    quad_n((P3){left,back,z+70}, (P3){right,back,z+70}, (P3){right,front,z+70}, (P3){left,front,z+70}, 0, 0, 1);
    int lx = right - 53, ly = front - 54, lz = z + 70;
    material(P3T_STONE, RAMP(STEEL,3), 24);
    cylinder(lx, ly + 8, lz, lz + 6, 480, 480, 6, 0);
    material(P3T_GLASS, RAMP(BONE,7), 24);
    cur_emit = 256;
    cylinder(lx, ly + 8, lz + 6, lz + 30, 480, 2, 6, 0);
    cur_emit = 0;
    material(P3T_STONE, RAMP(STEEL,2), 24);
    cylinder(lx, ly + 8, lz + 28, lz + 42, 24, 24, 3, 0);
    material(P3T_STONE, RAMP(STEEL,2), 24);
    box(door - 16, door + 16, front - 1, front + 2, z + 8, z + 44);
    window_pane(door - 11, door + 11, front + 2, z + 8, z + 40);
    int a = door + 37, b = right - 12;
    material(P3T_STONE, RAMP(MINT,2), 24);
    box(a - 5, b + 5, front - 1, front + 2, z + 14, z + 48);
    for (int x = a; x + 4 < b; x += 18) window_pane(x, x + 15 < b ? x + 15 : b, front + 1, z + 20, z + 43);
    for (int wy = back + 18; wy < front - 30; wy += 46) {
        side_window(left, wy, wy + 26, z + 22, z + 46, -1);
        side_window(right, wy, wy + 26, z + 22, z + 46, 1);
    }
    sign(door, front + 3, z + 50, 12, 1);
    end_object();
}

static void lantern(int x, int y, int z)
{
    material(P3T_STONE, RAMP(MINT,1), 24);
    cylinder(x, y, z, z + 38, 35, 26, 4, 0);
    cylinder(x, y, z, z + 5, 72, 56, 4, 0);
    material(P3T_GLASS, RAMP(BONE,7), 16);
    cur_emit = 358;
    cylinder(x, y, z + 38, z + 51, 64, 112, 4, 0);
    cur_emit = 0;
    material(P3T_STONE, RAMP(MINT,1), 24);
    cylinder(x, y, z + 51, z + 60, 144, 0, 4, 0);
}
static void avenue_fixtures(void)
{
    enum { NEAR_FIXTURE = 300 };
    unsigned lamp = p3_obj_n;
    band_near = NEAR_FIXTURE / 8;
    begin_object(O_MODEL, L_OBJ);
    lantern(0, 0, 0);
    end_object();
    band_near = 0; band_far = NEAR_FIXTURE / 8;
    unsigned lamp_far = p3_obj_n;
    begin_object(O_MODEL, L_OBJ);
    material(P3T_STONE, RAMP(MINT,1), 24);
    cylinder(0, 0, 0, 51, 40, 30, 3, 0);
    material(P3T_GLASS, RAMP(BONE,7), 16);
    cur_emit = 358;
    cylinder(0, 0, 38, 60, 112, 0, 3, 0);
    cur_emit = 0;
    end_object();
    band_far = 0;
    unsigned seat = p3_obj_n;
    begin_object(O_MODEL, L_OBJ);
    material(P3T_STONE, RAMP(MINT,1), 16);
    for (int f = -14; f <= 14; f += 28)
        quad_n((P3){f-2,4,0}, (P3){f+2,4,0}, (P3){f+2,4,10}, (P3){f-2,4,10}, 0, 1, 0);
    material(P3T_WOOD, RAMP(WOOD,5), 24);
    box(-21, 21, -4, 5, 9, 11);
    quad_n((P3){-20,-5,13}, (P3){20,-5,13}, (P3){20,-5,21}, (P3){-20,-5,21}, 0, 1, 0);
    end_object();
    for (int south = 0; south < 2; ++south)
        for (unsigned i = 0; i < hoof_park_lamp_count(south); ++i) {
            int x, y, bench;
            hoof_park_lamp(south, i, &x, &y, &bench);
            instance(lamp, x, y, 0, O_LAMP, L_OBJ);
            instance(lamp_far, x, y, 0, O_LAMP, L_OBJ);
            if (bench) instance(seat, bench, y, 0, O_BENCH, L_OBJ);
        }
}

static void market(void)
{
    int door = anchor[HOOF_PLACE_MARKET][0];
    int front = anchor[HOOF_PLACE_MARKET][1] - CELL/2;
    int left = 9*CELL + 5, right = 11*CELL - 5, back = 9*CELL + 5, outer = front + 21;
    cast_shadow(left - 3, right + 3, back, outer, 70);
    begin_object(O_MARKET, L_OBJ);
    material(P3T_PLASTER, RAMP(PEACH,5), 32);
    base_z = 0;
    box(left, right, back, front, 0, 62);
    base_z = -1000;
    material(P3T_WOOD, RAMP(MINT,4), 32);
    box(left - 3, right + 3, back - 3, front + 2, 59, 65);
    material(P3T_WOOD, RAMP(WOOD,1), 32);
    near_bias = P3F_NEAR;
    quad_n((P3){left+10,front+1,8}, (P3){right-10,front+1,8}, (P3){right-10,front+1,46}, (P3){left+10,front+1,46}, 0, 1, 0);
    near_bias = 0;
    material(P3T_WOOD, RAMP(WOOD,4), 24);
    box(left + 8, right - 8, front + 1, outer - 3, 0, 18);
    static const uint8_t produce[3] = {RAMP(PASTEL_PINK,3), RAMP(CANDY,4), RAMP(GRASS,3)};
    for (int i = 0; i < 3; ++i) {
        int x = left + 15 + i * 31;
        material(P3T_WOOD, RAMP(WOOD,5), 24);
        box(x, x + 22, front + 5, outer - 5, 18, 22);
        material(P3T_NONE, produce[i], 24);
        blob_rings = 2;
        blob(x + 11, front + 10, 24, 9, 4, 5, 150);
        blob_rings = 3;
    }
    for (int i = 0; i < 7; ++i) {
        int x0 = left - 5 + i * 18, x1 = x0 + 18;
        material(P3T_PLASTER, (i & 1) ? RAMP(BONE,7) : RAMP(PEACH,3), 32);
        quad_auto((P3){x0,front-1,59}, (P3){x1,front-1,59}, (P3){x1,outer,44}, (P3){x0,outer,44}, 0);
        quad_n((P3){x0,outer,44}, (P3){x1,outer,44}, (P3){x1,outer,38}, (P3){x0,outer,38}, 0, 1, 0);
    }
    material(P3T_WOOD, RAMP(MINT,2), 24);
    cylinder(left + 3, outer, 0, 44, 35, 35, 4, 0);
    cylinder(right - 3, outer, 0, 44, 35, 35, 4, 0);
    material(P3T_GLASS, RAMP(BONE,7), 16);
    cur_emit = 256;
    box(left, left + 6, outer, outer + 5, 24, 34);
    box(right - 6, right, outer, outer + 5, 24, 34);
    cur_emit = 0;
    int cy = front - 18, cb = cy - 34;
    material(P3T_PLASTER, RAMP(BONE,6), 24);
    box(door - 19, door + 19, cb, cy, 64, 91);
    for (int dx = -10; dx <= 10; dx += 10) window_pane(door + dx - 3, door + dx + 3, cy, 70, 86);
    material(P3T_WOOD, RAMP(CANDY,6), 24);
    box(door - 24, door + 24, cb - 5, cy + 5, 88, 92);
    material(P3T_ROOF, RAMP(MINT,4), 20);
    int px = door, py = cy - 17;
    tri_auto((P3){door-24,cy+5,92}, (P3){px,py,112}, (P3){door+24,cy+5,92}, 1, 0);
    tri_auto((P3){door-24,cb-5,92}, (P3){px,py,112}, (P3){door-24,cy+5,92}, 1, 0);
    tri_auto((P3){door+24,cy+5,92}, (P3){px,py,112}, (P3){door+24,cb-5,92}, 1, 0);
    material(P3T_WOOD, RAMP(WOOD,2), 24);
    cylinder(px, py, 110, 138, 19, 16, 3, 0);
    sign(door, front + 1, 62, 22, 2);
    end_object();
}

static void bandstand(void)
{
    int x = HOOF_BANDSTAND_X, front = HOOF_BANDSTAND_Y - 30, back = front - 34;
    cast_shadow(x - 51, x + 51, back - 6, front + 6, 55);
    begin_object(O_BANDSTAND, L_OBJ);
    for (int side = -1; side <= 1; side += 2) {
        int cx = x + side * 64, y = back + 12;
        material(P3T_WOOD, RAMP(WOOD,4), 24);
        box(cx - 19, cx + 19, y - 13, y + 4, 1, 11);
        material(P3T_WOOD, RAMP(MINT,2), 24);
        box(cx - 17, cx + 17, y - 11, y + 2, 11, 24);
        material(P3T_STONE, RAMP(CANDY,5), 32);
        for (int i = 0; i < 4; ++i) {
            int pxx = cx + side * (12 - 8 * i), pyy = y - 3 - i, h = 46 + 10 * i;
            cylinder(pxx, pyy, 23, h, 48, 48, 4, 0);
        }
    }
    material(P3T_WOOD, RAMP(WOOD,5), 24);
    box(x - 48, x + 48, back - 3, front + 3, 0, 7);
    material(P3T_WOOD, RAMP(WOOD,6), 24);
    box(x - 23, x + 23, front + 3, front + 10, 0, 3);
    material(P3T_WOOD, RAMP(MINT,2), 24);
    box(x - 16, x + 16, back + 1, back + 3, 7, 42);
    material(P3T_NONE, RAMP(CANDY,6), 24);
    near_bias = P3F_NEAR;
    quad_n((P3){x-8,back+4,19}, (P3){x-5,back+4,19}, (P3){x-5,back+4,34}, (P3){x-8,back+4,34}, 0, 1, 0);
    quad_n((P3){x+3,back+4,22}, (P3){x+6,back+4,22}, (P3){x+6,back+4,36}, (P3){x+3,back+4,36}, 0, 1, 0);
    quad_n((P3){x-8,back+4,32}, (P3){x+6,back+4,32}, (P3){x+6,back+4,35}, (P3){x-8,back+4,35}, 0, 1, 0);
    near_bias = 0;
    material(P3T_WOOD, RAMP(MINT,2), 24);
    for (int sx = -1; sx <= 1; sx += 2) {
        cylinder(x + sx * 41, front, 7, 47, 40, 40, 4, 0);
        cylinder(x + sx * 41, back + 3, 7, 47, 40, 40, 4, 0);
    }
    material(P3T_WOOD, RAMP(MINT,3), 24);
    box(x - 41, x - 23, front - 1, front + 1, 19, 22);
    box(x + 23, x + 41, front - 1, front + 1, 19, 22);
    box(x - 41, x + 41, back + 2, back + 4, 19, 22);
    int eave = 47, crown = 74, lip = front + 5;
    P3 ridge = {x, back + 11, crown};
    P3 west = {x - 55, front - 12, eave}, east = {x + 55, front - 12, eave};
    P3 l = {x - 40, lip, eave}, r = {x + 40, lip, eave};
    material(P3T_ROOF, RAMP(MINT,3), 22);
    tri_auto((P3){x - 48, back - 5, eave}, ridge, west, 1, 0);
    tri_auto(east, ridge, (P3){x + 48, back - 5, eave}, 1, 0);
    tri_auto(west, ridge, l, 1, 0);
    tri_auto(r, ridge, east, 1, 0);
    tri_auto(l, ridge, r, 1, 0);
    material(P3T_NONE, RAMP(CANDY,5), 24);
    box(x - 40, x + 40, lip - 1, lip + 1, 42, 47);
    material(P3T_NONE, RAMP(PASTEL_PINK,4), 24);
    for (int k = -35; k <= 35; k += 10)
        tri_auto((P3){x+k-5,lip+2,43}, (P3){x+k+5,lip+2,43}, (P3){x+k,lip+2,37}, 0, P3F_NEAR);
    material(P3T_WOOD, RAMP(WOOD,2), 24);
    cylinder(x, back + 11, crown - 2, crown + 15, 24, 19, 3, 0);
    material(P3T_NONE, RAMP(PASTEL_PINK,3), 24);
    tri_auto((P3){x+1,back+11,crown+15}, (P3){x+18,back+11,crown+12}, (P3){x+1,back+11,crown+6}, 0, P3F_TWO);
    sign(x, lip + 2, 49, 17, 3);
    end_object();
}


/* Far models of the buildings: the same masses with painted windows,
 * a tenth of the vertices. */
static void flat_quad(int x0, int x1, int y, int z0, int z1)
{
    near_bias = P3F_NEAR;
    quad_n((P3){x0,y,z0}, (P3){x1,y,z0}, (P3){x1,y,z1}, (P3){x0,y,z1}, 0, 1, 0);
    near_bias = 0;
}
static void buildings_far(void)
{
    band_far = BUILDING_LOD / 8;
    MAXE = 400;
    {   /* home */
        int door = anchor[HOOF_PLACE_HOME][0];
        int front = anchor[HOOF_PLACE_HOME][1] - CELL/2, left = 2*CELL + 5, right = left + 3*CELL - 10;
        int back = front - 2*CELL + 5, ridge = (back + front) / 2;
        begin_object(O_HOME, L_OBJ);
        material(P3T_PLASTER, RAMP(BONE,6), 32);
        box(left, right, back, front, 0, 66);
        gable_ends_x(left, right, back, front, 66, 98);
        material(P3T_ROOF, RAMP(PASTEL_PINK,3), 28);
        gable_x(left, right, back, front, 66, 98, 7);
        material(P3T_STONE, RAMP(STONE,4), 20);
        box(left + 20, left + 35, ridge - 5, ridge + 14, 80, 116);
        material(P3T_GLASS, RAMP(BONE,7), 32);
        cur_emit = 256;
        flat_quad(left + 20, left + 46, front + 1, 23, 45);
        flat_quad(right - 43, right - 17, front + 1, 23, 45);
        cur_emit = 0;
        material(P3T_WOOD, RAMP(MINT,3), 24);
        flat_quad(door - 11, door + 11, front + 1, 0, 44);
        material(P3T_ROOF, RAMP(PASTEL_PINK,3), 28);
        quad_auto((P3){door-30,front-26,49}, (P3){door,front-26,79}, (P3){door,front+19,79}, (P3){door-30,front+19,49}, 0);
        quad_auto((P3){door,front-26,79}, (P3){door+30,front-26,49}, (P3){door+30,front+19,49}, (P3){door,front+19,79}, 0);
        end_object();
    }
    {   /* laboratory */
        int door = anchor[HOOF_PLACE_LAB][0];
        int front = anchor[HOOF_PLACE_LAB][1] - CELL/2, left = 19*CELL + 5, right = left + 3*CELL - 10;
        int back = front - 2*CELL + 5;
        begin_object(O_LAB, L_OBJ);
        material(P3T_PLASTER, RAMP(MINT,6), 32);
        box(left, right, back, front, 0, 60);
        material(P3T_STONE, RAMP(STEEL,5), 32);
        box(left - 5, right + 5, back - 3, front + 4, 60, 69);
        material(P3T_GLASS, RAMP(BONE,7), 24);
        cur_emit = 256;
        flat_quad(door + 32, right - 7, front + 1, 20, 43);
        cylinder(right - 53, front - 46, 70, 100, 480, 2, 4, 0);
        cur_emit = 0;
        material(P3T_STONE, RAMP(STEEL,2), 24);
        flat_quad(door - 16, door + 16, front + 1, 0, 44);
        end_object();
    }
    {   /* market */
        int door = anchor[HOOF_PLACE_MARKET][0];
        int front = anchor[HOOF_PLACE_MARKET][1] - CELL/2;
        int left = 9*CELL + 5, right = 11*CELL - 5, back = 9*CELL + 5, outer = front + 21;
        int cy = front - 18, cb = cy - 34, py = cy - 17;
        begin_object(O_MARKET, L_OBJ);
        material(P3T_PLASTER, RAMP(PEACH,5), 32);
        box(left, right, back, front, 0, 62);
        material(P3T_PLASTER, RAMP(PEACH,3), 32);
        quad_auto((P3){left-5,front-1,59}, (P3){right+5,front-1,59}, (P3){right+5,outer,44}, (P3){left-5,outer,44}, 0);
        material(P3T_WOOD, RAMP(WOOD,4), 24);
        box(left + 8, right - 8, front + 1, outer - 3, 0, 18);
        material(P3T_PLASTER, RAMP(BONE,6), 24);
        box(door - 19, door + 19, cb, cy, 64, 91);
        material(P3T_ROOF, RAMP(MINT,4), 20);
        tri_auto((P3){door-24,cy+5,92}, (P3){door,py,112}, (P3){door+24,cy+5,92}, 1, 0);
        tri_auto((P3){door-24,cb-5,92}, (P3){door,py,112}, (P3){door-24,cy+5,92}, 1, 0);
        tri_auto((P3){door+24,cy+5,92}, (P3){door,py,112}, (P3){door+24,cb-5,92}, 1, 0);
        end_object();
    }
    {   /* bandstand */
        int x = HOOF_BANDSTAND_X, front = HOOF_BANDSTAND_Y - 30, back = front - 34;
        int eave = 47, crown = 74, lip = front + 5;
        begin_object(O_BANDSTAND, L_OBJ);
        material(P3T_WOOD, RAMP(WOOD,5), 24);
        box(x - 48, x + 48, back - 3, front + 3, 0, 7);
        material(P3T_WOOD, RAMP(MINT,2), 24);
        box(x - 81, x - 47, back + 1, back + 14, 0, 24);
        box(x + 47, x + 81, back + 1, back + 14, 0, 24);
        material(P3T_STONE, RAMP(CANDY,5), 32);
        flat_quad(x - 80, x - 48, back + 15, 24, 60);
        flat_quad(x + 48, x + 80, back + 15, 24, 60);
        material(P3T_WOOD, RAMP(MINT,2), 24);
        flat_quad(x - 43, x - 39, front, 7, 47);
        flat_quad(x + 39, x + 43, front, 7, 47);
        P3 ridge = {x, back + 11, crown};
        P3 west = {x - 55, front - 12, eave}, east = {x + 55, front - 12, eave};
        P3 l = {x - 40, lip, eave}, r = {x + 40, lip, eave};
        material(P3T_ROOF, RAMP(MINT,3), 22);
        tri_auto((P3){x - 48, back - 5, eave}, ridge, west, 1, 0);
        tri_auto(east, ridge, (P3){x + 48, back - 5, eave}, 1, 0);
        tri_auto(west, ridge, l, 1, 0);
        tri_auto(r, ridge, east, 1, 0);
        tri_auto(l, ridge, r, 1, 0);
        end_object();
    }
    MAXE = 96;
    band_far = 0;
}

static void mill_house(void)
{
    begin_object(O_BUILDING, L_OBJ);
    material(P3T_STONE, RAMP(STONE,5), 20);
    box(77, 127, 253, 291, -4, 12);
    material(P3T_WOOD, RAMP(WOOD,5), 24);
    box(79, 125, 255, 289, 12, 42);
    window_pane(92, 108, 289, 18, 34);
    material(P3T_PLASTER, RAMP(BONE,6), 24);
    tri_auto((P3){79,289,42}, (P3){101,289,60}, (P3){125,289,42}, 0, 0);
    material(P3T_ROOF, RAMP(MINT,4), 22);
    quad_auto((P3){73,250,42}, (P3){101,250,60}, (P3){101,294,60}, (P3){73,294,42}, 0);
    quad_auto((P3){101,250,60}, (P3){131,250,42}, (P3){131,294,42}, (P3){101,294,60}, 0);
    material(P3T_STONE, RAMP(STONE,5), 20);
    box(82, 90, 269, 282, 45, 66);
    box(76, 96, 276, 301, -4, 15);
    material(P3T_WOOD, RAMP(WOOD,4), 24);
    box(83, 144, 278, 291, 12, 20);
    box(141, 149, 286, 295, -3, 32);
    end_object();
}

static void survey_basin(void)
{
    static const int8_t rim[][2] = {
        {-102,-11},{-86,-44},{-41,-66},{21,-64},{65,-52},{92,-27},
        {100,8},{75,43},{22,58},{-27,55},{-79,31},{-102,-11}
    };
    int x = (anchor[HOOF_PLACE_EDGE][0] + anchor[HOOF_PLACE_SOIL][0]) / 2;
    int y = anchor[HOOF_PLACE_EDGE][1];
    begin_object(O_GROUND, L_FLAT);
    for (unsigned i = 0; i + 1 < sizeof rim / sizeof rim[0]; ++i) {
        if (i == 4 || i == 8) continue;
        int ax = x + rim[i][0], ay = y + rim[i][1], bx = x + rim[i+1][0], by = y + rim[i+1][1];
        int ix = x + rim[i][0]*86/100, iy = y + rim[i][1]*86/100, jx = x + rim[i+1][0]*86/100, jy = y + rim[i+1][1]*86/100;
        int az = ground(ax, ay), bz = ground(bx, by);
        material(P3T_SOIL, i < 6 ? RAMP(BONE,6) : RAMP(PEACH,4), 32);
        quad_auto((P3){ax,ay,az+1}, (P3){bx,by,bz+1}, (P3){(bx+jx)/2,(by+jy)/2,bz+6}, (P3){(ax+ix)/2,(ay+iy)/2,az+6}, 0);
        quad_auto((P3){(ax+ix)/2,(ay+iy)/2,az+6}, (P3){(bx+jx)/2,(by+jy)/2,bz+6}, (P3){jx,jy,ground(jx,jy)+1}, (P3){ix,iy,ground(ix,iy)+1}, 0);
    }
    int z = ground(x, y);
    material(P3T_SAND, RAMP(PEACH,5), 32);
    P3 bed[7] = {{x-47,y-16,z},{x-24,y-37,z},{x+19,y-39,z},{x+47,y-15,z},{x+41,y+14,z},{x+13,y+33,z},{x-27,y+29,z}};
    int up[3] = {0, 0, 4096};
    poly(bed, 7, up, 243, 0);
    near_bias = P3F_NEAR;
    for (int side = -1; side <= 1; side += 2) {
        material(P3T_SOIL, RAMP(WOOD,2), 32);
        P3 outer[6] = {{x+side*13,y-27,z},{x+side*26,y-17,z},{x+side*36,y+12,z},
                       {x+side*32,y+25,z},{x+side*13,y+18,z},{x+side*5,y-5,z}};
        poly(outer, 6, up, 180, P3F_TWO);
        material(P3T_SOIL, RAMP(PEACH,4), 32);
        P3 inner[5] = {{x+side*14,y-16,z},{x+side*24,y-10,z},{x+side*32,y+12,z},
                       {x+side*28,y+18,z},{x+side*15,y+11,z}};
        poly(inner, 5, up, 205, P3F_TWO);
    }
    near_bias = 0;
    end_object();
}

static void pegs(void)
{
    for (int i = HOOF_PLACE_EDGE; i <= HOOF_PLACE_SAMPLE; ++i) {
        int x = anchor[i][0], y = anchor[i][1], z = ground(x, y);
        begin_object(O_LAMP, L_OBJ);
        material(P3T_WOOD, RAMP(WOOD,2), 16);
        box(x - 2, x + 2, y - 2, y + 2, z, z + 31);
        material(P3T_NONE, RAMP(CANDY,7), 16);
        box(x - 3, x + 3, y - 3, y + 3, z + 30, z + 34);
        material(P3T_PLASTER, i == HOOF_PLACE_SAMPLE ? RAMP(MINT,3) : RAMP(PASTEL_PINK,4), 32);
        tri_auto((P3){x+2,y,z+31}, (P3){x+22,y+2,z+26}, (P3){x+2,y,z+20}, 0, P3F_TWO);
        end_object();
    }
}

static void ponds(void)
{
    int up[3] = {0, 0, 4096};
    for (unsigned p = 0; p < 3; ++p) {
        unsigned n = pond_n[p];
        if (!n) continue;
        int x0 = 1 << 20, x1 = -(1 << 20), y0 = pond_sec[p][0].y, y1 = pond_sec[p][n-1].y;
        for (unsigned i = 0; i < n; ++i) {
            if (pond_sec[p][i].l < x0) x0 = pond_sec[p][i].l;
            if (pond_sec[p][i].r > x1) x1 = pond_sec[p][i].r;
        }
        /* Under the surface: the reflected sky, then mirrored trees. */
        begin_object(O_GROUND, L_UNDER);
        material(P3T_NONE, RAMP(SKY,6), 64);
        raw_mode = 1;
        int top[3] = {170, 200, 228}, low[3] = {120, 160, 205};
        for (int j = y0 - 8; j < y1 + 8; j += 32) {
            int j1 = j + 32 > y1 + 8 ? y1 + 8 : j + 32;
            memcpy(raw_c, top, sizeof raw_c);
            int a = vtx(x0 - 8, j, -5, up, 256), b = vtx(x1 + 8, j, -5, up, 256);
            memcpy(raw_c, low, sizeof raw_c);
            int c = vtx(x1 + 8, j1, -5, up, 256), d = vtx(x0 - 8, j1, -5, up, 256);
            int idx[4] = {a, b, c, d}, uv[4][2] = {{0}};
            emit(idx, 4, uv, P3F_TWO);
        }
        raw_mode = 0;
        end_object();
        /* The water surface (semi-transparent) over the whole pond. */
        begin_object(O_GROUND, L_WATER);
        material(P3T_NONE, RAMP(SKY,4), 48);
        raw_mode = 1;
        {
            int gx[16], nx = 0, ny = 0, row_idx[2][16];
            for (int i = x0 - 4; nx < 15; i += 64) { gx[nx++] = i < x1 + 4 ? i : x1 + 4; if (i >= x1 + 4) break; }
            for (int j = y0 - 4; ; j += 32) {
                int jj = j < y1 + 4 ? j : y1 + 4, deep = (ny & 1);
                raw_c[0] = deep ? 30 : 40; raw_c[1] = deep ? 80 : 92; raw_c[2] = deep ? 124 : 132;
                for (int i = 0; i < nx; ++i) row_idx[ny & 1][i] = vtx(gx[i], jj, -4, up, 256);
                if (ny) for (int i = 0; i + 1 < nx; ++i) {
                    int idx[4] = {row_idx[(ny-1) & 1][i], row_idx[(ny-1) & 1][i+1], row_idx[ny & 1][i+1], row_idx[ny & 1][i]};
                    int uv[4][2] = {{0}};
                    emit(idx, 4, uv, P3F_TWO);
                }
                ++ny;
                if (j >= y1 + 4) break;
            }
        }
        raw_mode = 0;
        end_object();
        int tx = pond_tree[p][0], ty = pond_tree[p][1];
        begin_object(O_TREE, L_FLAT);
        material(P3T_NONE, RAMP(GRASS,3), 32);
        for (int j = 0; j < 3; ++j) {
            int ax = tx + 29 + 10 * j, ay = ty + 36 + (j & 1) * 12;
            P3 pad[5] = {{ax-6,ay,-3},{ax-2,ay-6,-3},{ax+7,ay-1,-3},{ax+3,ay+5,-3},{ax-3,ay+4,-3}};
            poly(pad, 5, up, 256, P3F_TWO);
        }
        end_object();
        begin_object(O_TREE, L_OBJ);
        for (int j = 0; j < 4; ++j) {
            int bx = tx - 30 + 5 * j, by = ty + 14 + (j & 1) * 3, h = 12 + j * 3;
            material(P3T_NONE, RAMP(GRASS,2), 16);
            quad_n((P3){bx,by,-4}, (P3){bx+2,by,-4}, (P3){bx+2,by,h}, (P3){bx,by,h}, 0, 1, 0);
            material(P3T_NONE, RAMP(WOOD,3), 16);
            box(bx - 1, bx + 3, by - 1, by + 1, h - 2, h + 5);
        }
        end_object();
    }
}

static void woodland(void)
{
    for (int i = 0; i < 46; ++i) {
        int x = -260 + i * 46 + (i * 37 % 23), y = -150 - (i * 53 % 90), s = 90 + (i * 29 % 50);
        begin_object(O_TREE, L_OBJ);
        material(P3T_LEAF, RAMP(MINT,3), 64);
        card(x, y, -2, s, s * 11 / 10, 0, 0, 63, 63, 0);
        end_object();
    }
    for (int side = 0; side < 2; ++side) for (int i = 0; i < 16; ++i) {
        int x = side ? MW*CELL + 120 + (i * 31 % 60) : -120 - (i * 31 % 60), y = -60 + i * 80;
        int s = 80 + (i * 41 % 40);
        begin_object(O_TREE, L_OBJ);
        material(P3T_LEAF, RAMP(MINT,3), 64);
        /* Turned 45 degrees to the park, so a lens facing north or
         * facing the side both see it (the tables have no room for a
         * second card). */
        int n[3] = {side ? -2809 : 2809, 2809, 993}, hw = s * 181 / 512, dx = side ? hw : -hw;
        int idx[4] = {vtx(x - dx, y - hw, -2, n, 256), vtx(x + dx, y + hw, -2, n, 256),
                      vtx(x + dx, y + hw, -2 + s * 11 / 10, n, 256), vtx(x - dx, y - hw, -2 + s * 11 / 10, n, 256)};
        int uv[4][2] = {{0, 63}, {63, 63}, {63, 0}, {0, 0}};
        emit(idx, 4, uv, P3F_TWO);
        end_object();
    }
    /* The south ring, seen when the camera turns to face south. */
    begin_object(O_TREE, L_OBJ);
    material(P3T_LEAF, RAMP(MINT,3), 64);
    for (int i = 0; i < 15; ++i) {
        int x = -200 + i * 124 + (i * 41 % 23), y = MH*CELL + 140 + (i * 53 % 90), s = 130 + (i * 29 % 50);
        card(x, y, -2, s, s * 11 / 10, 0, 0, 63, 63, 0);
    }
    end_object();
}

static void waterwheel_models(void);
static void dusk_lights(void);
static void post_models(void);
static void groups_build(void);
#include "p3_town.inc"

void p3_world_build(void)
{
    for (int y = 0; y < MH; ++y) for (int x = 0; x < MW; ++x) tile[y][x] = hoof_slice_tile((unsigned)x, (unsigned)y);
    for (int i = 0; i < HOOF_PLACES; ++i) hoof_slice_anchor((HoofSlicePlace)i, &anchor[i][0], &anchor[i][1]);
    for (unsigned p = 0; p < 3 && p < hoof_park_pond_count(); ++p) {
        hoof_park_pond(p, &pond_tree[p][0], &pond_tree[p][1], &pond_n[p]);
        if (pond_n[p] > 16) pond_n[p] = 16;
        for (unsigned s = 0; s < pond_n[p]; ++s)
            hoof_park_pond_section(p, s, &pond_sec[p][s].y, &pond_sec[p][s].l, &pond_sec[p][s].r);
        int x0 = 1 << 20, x1 = -(1 << 20);
        for (unsigned s = 0; s < pond_n[p]; ++s) {
            if (pond_sec[p][s].l < x0) x0 = pond_sec[p][s].l;
            if (pond_sec[p][s].r > x1) x1 = pond_sec[p][s].r;
        }
        pond_box[p][0] = x0 - 48; pond_box[p][2] = x1 + 48;
        pond_box[p][1] = pond_n[p] ? pond_sec[p][0].y - 48 : 0;
        pond_box[p][3] = pond_n[p] ? pond_sec[p][pond_n[p] - 1].y + 48 : -1;
    }
    p3_vtx_n = p3_poly_n = p3_obj_n = 0;
    p3_col_n = 0; col_dynamic = 0; memset(col_hash, 0, sizeof col_hash);
    outer_ground();
    band_near = GROUND_LOD / 8;
    for (int r = 0; r < MH; ++r) for (int c = 0; c < MW; ++c) terrain_cell(c, r);
    band_near = 0;
    ground_blocks();
    kerbs();
    ponds();
    survey_basin();
    woodland();
    tree_models();
    for (int row = 0; row < MH; ++row) {
        for (int col = 0; col < MW;) {
            if (!is_shrub(col, row)) { ++col; continue; }
            int end_col = col;
            while (end_col + 1 < MW && is_shrub(end_col + 1, row)) ++end_col;
            hedge(col, end_col, row);
            for (int t = col; t <= end_col; ++t) {
                int wx = t*CELL + CELL/2, wy = row*CELL + CELL/2;
                tree(wx, wy, ground(wx, wy), (t + row*3) & 3);
            }
            col = end_col + 1;
        }
    }
    for (unsigned p = 0; p < 3; ++p) {
        tree(pond_tree[p][0], pond_tree[p][1], 0, 3);
        mirror = 1; tree(pond_tree[p][0], pond_tree[p][1], 0, 3); mirror = 0;
    }
    mirror = 1;
    for (int c = 1; c <= 4; ++c) tree(c*CELL + CELL/2, CELL/2, 0, c & 3);
    mirror = 0;
    mill_house();
    waterwheel_models();
    dusk_lights();
    post_models();
    buildings_far();
    band_near = BUILDING_LOD / 8;
    field_station();
    laboratory();
    market();
    bandstand();
    band_near = 0;
    avenue_fixtures();
    pegs();
    park_col_n = p3_col_n;
    town_build_far();
    p3_world_full = p3_vtx_n > PARK_V || p3_poly_n > PARK_P || p3_obj_n > PARK_O;
    park_used[0] = p3_vtx_n; park_used[1] = p3_poly_n; park_used[2] = p3_obj_n;
    /* The slots follow the park; a frame's pieces follow the slots. */
    for (unsigned i = p3_obj_n; i < PARK_O; ++i) { memset(&p3_obj[i], 0, sizeof p3_obj[i]); p3_obj[i].kind = O_MODEL; }
    p3_vtx_n = PARK_V + P3_TOWN_SLOTS * P3_SLOT_V;
    p3_poly_n = PARK_P + P3_TOWN_SLOTS * P3_SLOT_P;
    p3_obj_n = PARK_O + P3_TOWN_SLOTS * P3_SLOT_O;
    static_vtx_n = p3_vtx_n; static_poly_n = p3_poly_n; p3_static_obj_n = p3_obj_n;
    static_col_n = p3_col_n; col_dynamic = 1;
    town_build_all();
    groups_build();
}

/* ---- Per frame ----------------------------------------------------------- */
static void billboard_u(int tex, int u0, int flip, int x, int y, int z, int w, int h);
static void billboard(int tex, int x, int y, int z, int w, int h) { billboard_u(tex, 0, 0, x, y, z, w, h); }
static void billboard_u(int tex, int u0, int flip, int x, int y, int z, int w, int h)
{
    material(tex, 0, 64);
    raw_mode = 1;
    raw_c[0] = raw_c[1] = raw_c[2] = 128;
    int n[3] = {0, 4096, 0};
    /* Across the view: x on the chase camera, turned with an orbit. */
    int ax = p3_cam.rx[0] * (w/2) >> 12, ay = p3_cam.rx[1] * (w/2) >> 12;
    int idx[4] = {vtx(x - ax, y - ay, z, n, 256), vtx(x + ax, y + ay, z, n, 256),
                  vtx(x + ax, y + ay, z + h, n, 256), vtx(x - ax, y - ay, z + h, n, 256)};
    int ua = flip ? u0 + 31 : u0, ub = flip ? u0 : u0 + 32;
    int uv[4][2] = {{ua, 48}, {ub, 48}, {ub, 0}, {ua, 0}};
    emit(idx, 4, uv, P3F_TWO);
    raw_mode = 0;
}

/* The mill wheel is built once around its hub and turned by the GTE
 * (p3_wheel_angle); its reflection turns the other way. */
int p3_wheel_angle;
static void waterwheel_models(void)
{
    enum { BACK = 294 - 310, FRONT = 0, R = 32 };
    for (int m = 0; m < 2; ++m) {
        mirror = m;
        band_near = m ? 700 / 8 : 0;
        begin_object(m ? O_MIRROR : O_BUILDING, m ? L_UNDER : L_OBJ);
        material(P3T_WOOD, RAMP(WOOD,4), 24);
        for (int j = 0; j < 12; ++j) {
            int a0 = j * 341, a1 = a0 + 341;
            P3 p0 = {c12(a0)*R >> 12, FRONT, s12(a0)*R >> 12}, p1 = {c12(a1)*R >> 12, FRONT, s12(a1)*R >> 12};
            P3 q0 = {c12(a0)*(R-4) >> 12, FRONT, s12(a0)*(R-4) >> 12}, q1 = {c12(a1)*(R-4) >> 12, FRONT, s12(a1)*(R-4) >> 12};
            quad_n(p0, p1, q1, q0, 0, 1, 0);
            if (!(j & 1)) {
                material(P3T_WOOD, RAMP(WOOD,5), 24);
                P3 a = {c12(a0)*(R+2) >> 12, BACK, s12(a0)*(R+2) >> 12}, b = {a.x, FRONT, a.z};
                P3 c = {c12(a0+180)*(R-7) >> 12, FRONT, s12(a0+180)*(R-7) >> 12}, d = {c.x, BACK, c.z};
                quad_auto(a, b, c, d, P3F_TWO);
                P3 h0 = {0, FRONT, 0}, s1 = {c12(a0+60)*(R-3) >> 12, FRONT, s12(a0+60)*(R-3) >> 12};
                tri_auto(h0, s1, q0, 0, P3F_TWO);
                material(P3T_WOOD, RAMP(WOOD,4), 24);
            }
        }
        material(P3T_NONE, RAMP(CANDY,6), 24);
        box(-5, 5, FRONT, FRONT + 4, -5, 5);
        end_object();
        P3Object *o = &p3_obj[cur_obj];
        /* Place it: hub at (145, 310, 28); the mirror image hangs below. */
        o->ox = 145; o->oy = 310; o->oz = (int16_t)(m ? -28 : 28);
        o->x0 = (int16_t)(o->x0 + 145); o->x1 = (int16_t)(o->x1 + 145);
        o->y0 = (int16_t)(o->y0 + 310); o->y1 = (int16_t)(o->y1 + 310);
        o->z1 = (int16_t)(o->z1 + o->oz);
        o->spin = (uint8_t)(m ? 2 : 1);
    }
    mirror = 0;
    band_near = 0;
}

static void pennant(unsigned clock)
{
    int x = anchor[HOOF_PLACE_MARKET][0], py = anchor[HOOF_PLACE_MARKET][1] - CELL/2 - 18 - 17;
    int ph = (int)(clock & 63u) * 64;
    begin_object(O_BUILDING, L_OBJ);
    material(P3T_PLASTER, RAMP(PASTEL_PINK,4), 32);
    int s = s12(ph), s2 = s12(ph + 800);
    P3 a = {x + 1, py, 133}, b = {x + 1, py, 120};
    P3 m0 = {x + 14, py + (3 * s >> 12), 133 + (3 * s >> 13)}, m1 = {m0.x, m0.y, 121 + (3 * s >> 13)};
    P3 tip = {x + 29, py + (5 * s2 >> 12), 127 + (2 * s2 >> 12)};
    quad_auto(a, m0, m1, b, P3F_TWO);
    tri_auto(m0, tip, m1, 0, P3F_TWO);
    end_object();
}

static unsigned post_model[2], post_shadow, mark_shadow[2];
static void targets(const ParkPlay *pl)
{
    for (int i = 0; i < PLAY_TARGETS; ++i) {
        const ParkTarget *t = &pl->targets[i];
        if (!t->live) continue;
        int x = t->x, y = t->y, floor_z = ground(x, y), z = floor_z + t->z;
        int hot = i == pl->nearest;
        if (t->type == GATE || t->type == HURDLE) {
            if (i > pl->won + 2) continue;
            for (int s = -1; s <= 1; s += 2) {
                int a = x + 36 * s;
                instance(post_model[t->type == HURDLE], a, y, ground(a, y), O_DYN, L_OBJ);
            }
            begin_object(O_DYN, L_OBJ);
            for (int s = -1; s <= 1; s += 2) {
                int a = x + 36 * s, h = ground(a, y);
                material(P3T_PLASTER, hot ? (t->type == HURDLE ? RAMP(CANDY,6) : RAMP(MINT,5)) : RAMP(BONE,6), 16);
                int wave = 3 * s12((int)pl->ticks * 196 + i * 652) >> 12;
                tri_auto((P3){a,y,h+48}, (P3){a-s*21,y+wave,h+41}, (P3){a,y,h+33}, 0, P3F_TWO);
            }
            if (t->type == HURDLE) {
                material(P3T_PLASTER, RAMP(CANDY,7), 16);
                box(x - 33, x + 33, y - 2, y + 2, floor_z + 9, z > floor_z + 12 ? z : floor_z + 16);
            }
            end_object();
            for (int s = -1; s <= 1; s += 2) instance(post_shadow, x + 36 * s, y, ground(x + 36 * s, y), O_DYN, L_SHADOW);
            if (hot) { begin_object(O_DYN, L_GLOW); glow_fan(x, y + 1, floor_z + 45, 15, 1, 120, 100, 60, 8); end_object(); }
            continue;
        }
        int red = t->type == RAIN, fly = t->type == FLY || t->type == HIGH_FLY;
        instance(mark_shadow[red], x, y, floor_z, O_DYN, L_SHADOW);
        begin_object(O_DYN, L_OBJ);
        if (fly) {
            int wing = ((pl->ticks / 4 + (unsigned)i) & 1) ? 7 : 2;
            material(P3T_NONE, RAMP(SKY,7), 16);
            for (int s = -1; s <= 1; s += 2) tri_auto((P3){x,y,z}, (P3){x+s*13,y-3,z+wing}, (P3){x+s*6,y-4,z+9}, 0, P3F_TWO);
        } else {
            material(P3T_NONE, red ? RAMP(PASTEL_PINK,4) : RAMP(CANDY,6), 16);
            cur_emit = red ? 0 : 154;
            P3 top = {x, y, z + 11}, low = {x, y, z - 10}, a = {x - 9, y, z}, b = {x, y + 6, z}, c = {x + 9, y, z};
            tri_auto(a, b, top, 0, P3F_TWO); tri_auto(b, c, top, 0, P3F_TWO);
            tri_auto(a, b, low, 0, P3F_TWO); tri_auto(b, c, low, 0, P3F_TWO);
            cur_emit = 0;
        }
        end_object();
        begin_object(O_DYN, L_GLOW);
        if (fly) { glow_fan(x, y + 1, z - 2, 16, 1, 50, 100, 26, 8); glow_fan(x, y + 2, z + 2, 6, 1, 110, 128, 64, 6); }
        else if (!red) glow_fan(x, y + 2, z, 14, 1, 120, 100, 54, 8);
        end_object();
    }
}

static int dyn_cam_y;
static void town_smoke(void);
/* ---- The hour's light ------------------------------------------------------ */
/* The town clock (town.h) runs a minute a second. The light runs between
 * these hours in a straight line: how much of the day and the dusk colours
 * shows, and the sky's three colours. The dusk CLUTs take over at 18:45 and
 * end at 6:30, where the surfaces are at their dusk colours. */
typedef struct { int16_t minute, day[3], dusk[3]; uint8_t sky[3][3]; } Hour;
#define SKY_NIGHT {{16, 20, 54}, {46, 46, 98}, {82, 84, 128}}
#define SKY_DUSK {{58, 44, 104}, {200, 104, 132}, {226, 150, 132}}
#define SKY_WARM {{92, 138, 200}, {214, 196, 188}, {246, 214, 176}}
#define SKY_DAY {{74, 138, 212}, {140, 192, 238}, {196, 214, 230}}
static const Hour hours[] = {
    {0,    {0, 0, 0},       {126, 142, 236}, SKY_NIGHT},
    {285,  {0, 0, 0},       {126, 142, 236}, SKY_NIGHT},
    {330,  {0, 0, 0},       {256, 256, 256}, SKY_DUSK},
    {390,  {0, 0, 0},       {256, 256, 256}, SKY_DUSK},
    {460,  {272, 236, 190}, {0, 0, 0},       SKY_WARM},
    {570,  {256, 256, 256}, {0, 0, 0},       SKY_DAY},
    {960,  {256, 256, 256}, {0, 0, 0},       SKY_DAY},
    {1065, {272, 230, 180}, {0, 0, 0},       SKY_WARM},
    {1125, {0, 0, 0},       {256, 256, 256}, SKY_DUSK},
    {1185, {0, 0, 0},       {256, 256, 256}, SKY_DUSK},
    {1225, {0, 0, 0},       {126, 142, 236}, SKY_NIGHT},
    {1440, {0, 0, 0},       {126, 142, 236}, SKY_NIGHT},
};
void p3_daylight(int dusk, int plain)
{
    static int seen = -1;
    static unsigned cursor;      /* pairs still to relight, from here up */
    int m = plain ? (dusk ? 1150 : 720) : hoof_life_minute(), weather = plain ? HOOF_WEATHER_CLEAR : hoof_life_weather();
    int key = m * 8 + weather, jump = seen < 0 || (key >> 3) - (seen >> 3) > 2 || key < seen - 7 || ((key ^ seen) & 7);
    if (key != seen) {
        seen = key;
        const Hour *b = hours;
        while (b->minute <= m) ++b;
        const Hour *a = b - 1;
        int span = b->minute - a->minute, t = (m - a->minute) * 256 / span;
        static const int16_t cloud[4][3] = {{256, 256, 256}, {196, 208, 226}, {226, 232, 240}, {256, 256, 256}};
        for (int k = 0; k < 3; ++k) {
            day_w[k] = (a->day[k] + ((b->day[k] - a->day[k]) * t >> 8)) * cloud[weather][k] >> 8;
            dusk_w[k] = (a->dusk[k] + ((b->dusk[k] - a->dusk[k]) * t >> 8)) * cloud[weather][k] >> 8;
            for (int i = 0; i < 3; ++i) p3_sky_rgb[i][k] = (uint8_t)(a->sky[i][k] + ((b->sky[i][k] - a->sky[i][k]) * t >> 8));
        }
        for (int k = 0; k < 3; ++k)
            p3_haze_now[k] = (uint8_t)clamp((p3_haze_rgb[0][k] * day_w[k] + p3_haze_rgb[1][k] * dusk_w[k]) >> 8, 0, 255);
        lit_w = 256 - (day_w[1] > 256 ? 256 : day_w[1]);
        if (weather == HOOF_WEATHER_RAIN || weather == HOOF_WEATHER_FOG)
            for (int i = 0; i < 3; ++i) {     /* cloud: the sky's own brightness, grey */
                int l = (p3_sky_rgb[i][0] * 3 + p3_sky_rgb[i][1] * 4 + p3_sky_rgb[i][2]) * (weather == HOOF_WEATHER_RAIN ? 7 : 8) >> 6;
                static const int tint[3] = {-6, 0, 10};
                for (int k = 0; k < 3; ++k) p3_sky_rgb[i][k] = (uint8_t)clamp((p3_sky_rgb[i][k] + (l + tint[k]) * 5) / 6, 0, 255);
            }
        cursor = p3_col_n < COL_STATIC ? p3_col_n : COL_STATIC;
    }
    /* A minute's change is small: 48 pairs a frame, the whole table on a
     * jump (a load, a call, the notebook's hours). */
    for (unsigned n = jump ? cursor : cursor < 48 ? cursor : 48; n; --n) colour_now(--cursor);
}
/* The chase camera until p3_build sets the frame's lens. */
P3Cam p3_cam = {0, 0, 0, 1, P3_ARM, P3_HY, 0, {4096, 0, 0}, {0, 0, -4096}, {0, -4096, 0}, 0, -4096};
static const DoomoImage *last[2 + P3_CROWD];
static uint32_t uid[2 + P3_CROWD];
static void resident_texture(int slot, const DoomoImage *img)
{
    if (img == last[slot] && img->uid == uid[slot]) return;
    last[slot] = img; uid[slot] = img->uid;
    p3_upload_resident(slot, p3_resident_pixels(img));
}
/* A crowd pose's place in VRAM (Dec 24): the slot that still holds it, else
 * the one unused the longest, so a walk's few poses stay up there and the
 * crowd's changing order costs no uploads. */
static int crowd_slot(const DoomoImage *img)
{
    static uint16_t used[P3_CROWD], now;
    static unsigned frame = ~0u;
    int pick = 0;
    if (frame != p3_last_view.clock) { frame = p3_last_view.clock; ++now; }
    for (int s = 0; s < P3_CROWD; ++s) {
        if (last[2 + s] == img && uid[2 + s] == img->uid) { used[s] = now; return s; }
        if ((uint16_t)(now - used[s]) > (uint16_t)(now - used[pick])) pick = s;
    }
    used[pick] = now;
    resident_texture(2 + pick, img);
    return pick;
}
static __attribute__((noinline)) void figures(const P3View *v)
{
    int w = 20, h = 30;
    if (v->housemate) {
        int hx = anchor[HOOF_PLACE_HOME][0] + 37, hy = anchor[HOOF_PLACE_HOME][1] - 22;
        if ((p3_cam.axis ? dyn_cam_y - hy : ((hx - p3_cam.x) * p3_cam.fx + (hy - p3_cam.y) * p3_cam.fy) >> 12) > P3_NEAR) {
            resident_texture(1, v->housemate);
            begin_object(O_DYN, L_SHADOW); shadow_fan(hx + 2, hy - 1, 9, 5, 80, 8); end_object();
            begin_object(O_DYN, L_OBJ); billboard(P3T_RES1, hx, hy, ground(hx, hy), w, h); end_object();
        }
    }
    int lift = v->lift;
    begin_object(O_DYN, L_SHADOW); shadow_fan(v->x + 2, v->y - 1, 9 - lift / 10, 5 - lift / 16, 90, 8); end_object();
    if (v->resident) {
        resident_texture(0, v->resident);
        begin_object(O_DYN, L_OBJ);
        billboard(P3T_RES0, v->x, v->y, ground(v->x, v->y) + lift, w, h);
        end_object();
    }
    if (v->escorting) {
        int cx = v->x + (v->facing == 1 ? 26 : v->facing == 2 ? -26 : 0);
        int cy = v->y + (v->facing == 0 ? -26 : v->facing == 3 ? 26 : 0), z = ground(cx, cy);
        begin_object(O_DYN, L_SHADOW); shadow_fan(cx, cy, 16, 12, 70, 8); end_object();
        begin_object(O_DYN, L_OBJ);
        material(P3T_WOOD, RAMP(WOOD,5), 16);
        box(cx - 12, cx + 12, cy - 8, cy + 8, z + 4, z + 10);
        material(P3T_STONE, RAMP(STEEL,3), 16);
        for (int s = -1; s <= 1; s += 2) cylinder(cx + s * 8, cy + 8, z, z + 8, 64, 64, 5, 0);
        material(P3T_NONE, RAMP(SKY,4), 16);
        cylinder(cx, cy, z + 10, z + 19, 96, 96, 6, 0);
        material(P3T_NONE, RAMP(BONE,7), 16);
        cylinder(cx, cy, z + 19, z + 22, 112, 32, 6, 1);
        end_object();
    }
    const ParkPlay *pl = v->play;
    if (pl && (pl->dash || pl->trail) && (pl->dx || pl->dy)) {
        static const int tint[4][3] = {{255,180,120}, {255,150,200}, {150,255,200}, {170,210,255}};
        const int *c = tint[pl->trail & 3];
        begin_object(O_DYN, L_GLOW);
        for (int k = 1; k <= (pl->dash ? 6 : 4); ++k) {
            int tx = v->x - (pl->dx > 0 ? 1 : pl->dx < 0 ? -1 : 0) * (5 + k * 4);
            int ty = v->y - (pl->dy > 0 ? 1 : pl->dy < 0 ? -1 : 0) * (5 + k * 4) + 1;
            int s = 110 - k * 14;
            glow_fan(tx, ty, ground(tx, ty) + lift + 4 + (k * 7 % 9), 5, 1, c[0] * s >> 8, c[1] * s >> 8, c[2] * s >> 8, 6);
        }
        end_object();
    }
    if (pl && pl->mode != FREE_WALK) targets(pl);
    /* The town's residents nearby (game.c's crowd pick, nearest first). */
    for (unsigned i = 0, k = 0; i < hoof_crowd_count && k < P3_CROWD; ++i) {
        const HoofCrowdFigure *f = &hoof_crowd[i];
        if (!f->pose) continue;
        int depth = p3_cam.axis ? dyn_cam_y - f->y : ((f->x - p3_cam.x) * p3_cam.fx + (f->y - p3_cam.y) * p3_cam.fy) >> 12;
        if (depth < P3_NEAR + 20 || depth > 700) continue;
        int slot = crowd_slot(f->pose);
        int fz = ground(f->x, f->y), fw = f->kid ? 15 : 20, fh = f->kid ? 22 : 30;
        begin_object(O_DYN, L_SHADOW); shadow_fan(f->x + 2, f->y - 1, f->kid ? 7 : 9, 4, 80, 8); end_object();
        begin_object(O_DYN, L_OBJ);
        billboard_u(P3T_CROWD0 + slot / 2, (slot & 1) * 32, f->flip, f->x, f->y, fz, fw, fh);
        end_object();
        ++k;
    }
}

/* Dusk light, built once: a warm pool under each lamp and door, and a
 * halo round each lantern, shown only at dusk. */
static void lamp_light(int x, int y, int z, int r, int vertical, int cr, int cg, int cb, int layer)
{
    begin_object(O_GROUND, layer);
    glow_fan(x, y, z, r, vertical, cr, cg, cb, vertical ? 8 : 10);
    end_object();
    p3_obj[cur_obj].dusk_only = 1;
}
static void dusk_lights(void)
{
    band_near = 900 / 8;
    for (int south = 0; south < 2; ++south)
        for (unsigned i = 0; i < hoof_park_lamp_count(south); ++i) {
            int x, y, bench;
            hoof_park_lamp(south, i, &x, &y, &bench);
            lamp_light(x, y, ground(x, y), 46, 0, 120, 80, 40, L_POOL);
            lamp_light(x, y + 1, 45, 13, 1, 130, 92, 50, L_GLOW);
        }
    int door = anchor[HOOF_PLACE_MARKET][0], front = anchor[HOOF_PLACE_MARKET][1] - CELL/2;
    lamp_light(door, front + 35, 0, 56, 0, 128, 86, 44, L_POOL);
    lamp_light(HOOF_BANDSTAND_X + 29, HOOF_BANDSTAND_Y - 10, 0, 50, 0, 116, 78, 40, L_POOL);
    lamp_light(anchor[HOOF_PLACE_HOME][0], anchor[HOOF_PLACE_HOME][1] - 6, 0, 40, 0, 104, 70, 36, L_POOL);
    lamp_light(anchor[HOOF_PLACE_LAB][0], anchor[HOOF_PLACE_LAB][1] - 10, 0, 40, 0, 104, 70, 36, L_POOL);
    band_near = 0;
}

/* Slalom and hurdle posts: two models (rings in mint or candy). */
static void post_models(void)
{
    post_shadow = p3_obj_n;
    begin_object(O_MODEL, L_SHADOW);
    shadow_fan(4, -3, 7, 5, 50, 6);
    end_object();
    for (int red = 0; red < 2; ++red) {
        mark_shadow[red] = p3_obj_n;
        begin_object(O_MODEL, L_SHADOW);
        shadow_fan(0, 0, 7, 4, red ? 34 : 50, 6);
        end_object();
    }
    for (int k = 0; k < 2; ++k) {
        post_model[k] = p3_obj_n;
        begin_object(O_MODEL, L_OBJ);
        material(P3T_WOOD, RAMP(BONE,7), 16);
        cylinder(0, 0, 0, 48, 42, 35, 4, 1);
        material(P3T_PLASTER, k ? RAMP(CANDY,6) : RAMP(MINT,5), 16);
        for (int v = 7; v < 40; v += 14) cylinder(0, 0, v, v + 6, 46, 46, 4, 0);
        end_object();
    }
}

/* The orbiting lens (p3_cam): the least value of a row (4096 = 1) times
 * the offset from the lens over a box; the park dips to -40. */
static inline int box_min_xy(int x0, int y0, int x1, int y1, int z1, const int a[3])
{
    const P3Cam *c = &p3_cam;
    return (a[0] * ((a[0] > 0 ? x0 : x1) - c->x) + a[1] * ((a[1] > 0 ? y0 : y1) - c->y) +
            a[2] * ((a[2] > 0 ? -40 : z1) - c->z)) >> 12;
}
static inline int box_min(const P3Object *o, const int a[3])
{
    return box_min_xy(o->x0, o->y0, o->x1, o->y1, o->z1, a);
}
/* The same for a row with no z part (a[2] == 0): one product fewer. */
static inline int box_min2(const P3Object *o, const int a[3])
{
    const P3Cam *c = &p3_cam;
    return (a[0] * ((a[0] > 0 ? o->x0 : o->x1) - c->x) + a[1] * ((a[1] > 0 ? o->y0 : o->y1) - c->y)) >> 12;
}
/* Whether the lens-to-walker segment crosses the footprint (padded),
 * as a fraction of the segment in 1/4096. (Dec 22) A segment whose own
 * bounding box misses the padded footprint returns 0 before any division:
 * for such an axis both crossings lie past an end of the segment (the
 * lens is never 4096 units from the walker), so the slab test below
 * would return 0 too. */
static int segment_hits(const P3Object *o, int wx, int wy, int pad)
{
    const P3Cam *c = &p3_cam;
    int a[2] = {c->x, c->y}, d[2] = {wx - c->x, wy - c->y};
    int lo[2] = {o->x0 - pad, o->y0 - pad}, hi[2] = {o->x1 + pad, o->y1 + pad};
    int t0 = 0, t1 = 4096;
    for (int k = 0; k < 2; ++k) {
        int e = a[k] + d[k];
        if ((a[k] < lo[k] && e < lo[k]) || (a[k] > hi[k] && e > hi[k])) return 0;
    }
    for (int k = 0; k < 2; ++k) {
        if (!d[k]) { if (a[k] < lo[k] || a[k] > hi[k]) return 0; continue; }
        int ta = (lo[k] - a[k]) * 4096 / d[k], tb = (hi[k] - a[k]) * 4096 / d[k];
        if (ta > tb) { int t = ta; ta = tb; tb = t; }
        if (ta > t0) t0 = ta;
        if (tb < t1) t1 = tb;
        if (t0 > t1) return 0;
    }
    return 1;
}

/* (Dec 22) The static world in groups by place (GCELL squares by an
 * object's centre), each with the box round its members, built once.
 * A turned lens tests a group's box first: the four view tests below
 * only ever hide more of a smaller box (the least value over a box is
 * no more than over a box inside it), so a group off the view hides
 * every member exactly as its own tests would, for 4 products instead
 * of up to 20 per member. Objects with no box (models) stay loose. */
/* Dec 23: 256-unit squares over the whole town (the far ground joins the
 * park's groups), and the chase lens uses them too. */
enum { GCELL = 256, GW = (HOOF_TOWN_W * CELL + GCELL - 1) / GCELL, GH = (HOOF_TOWN_H * CELL + GCELL - 1) / GCELL,
       G_LOOSE = 255 };
typedef struct { int16_t x0, y0, x1, y1, z1; uint8_t hide, used; } Group;
static Group group[GW * GH];
static uint8_t obj_group[OMAX];
static uint16_t grp_first[GW * GH + 1], grp_idx[PARK_O], loose_idx[PARK_O];
static unsigned loose_n;
static void groups_build(void)
{
    memset(group, 0, sizeof group);
    for (unsigned i = 0; i < p3_static_obj_n; ++i) {
        const P3Object *o = &p3_obj[i];
        obj_group[i] = G_LOOSE;
        if (o->kind == O_MODEL || o->x0 > o->x1 || o->y0 > o->y1) continue;
        int gx = ((o->x0 + o->x1) / 2) / GCELL, gy = ((o->y0 + o->y1) / 2) / GCELL;
        if (gx < 0 || gy < 0 || gx >= GW || gy >= GH) continue;
        Group *g = &group[gy * GW + gx];
        if (!g->used) { g->used = 1; g->x0 = o->x0; g->y0 = o->y0; g->x1 = o->x1; g->y1 = o->y1; g->z1 = o->z1; }
        else {
            if (o->x0 < g->x0) g->x0 = o->x0;
            if (o->y0 < g->y0) g->y0 = o->y0;
            if (o->x1 > g->x1) g->x1 = o->x1;
            if (o->y1 > g->y1) g->y1 = o->y1;
            if (o->z1 > g->z1) g->z1 = o->z1;
        }
        obj_group[i] = (uint8_t)(gy * GW + gx);
    }
    /* Members by group, and the loose ones, among the park and far
     * ground (models never draw), so a hidden group is skipped whole. */
    unsigned n = 0;
    for (unsigned g = 0; g < GW * GH; ++g) {
        grp_first[g] = (uint16_t)n;
        for (unsigned i = 0; i < park_used[2]; ++i) if (obj_group[i] == g) grp_idx[n++] = (uint16_t)i;
    }
    grp_first[GW * GH] = (uint16_t)n;
    loose_n = 0;
    for (unsigned i = 0; i < park_used[2]; ++i)
        if (obj_group[i] == G_LOOSE && p3_obj[i].kind != O_MODEL && p3_obj[i].pn) loose_idx[loose_n++] = (uint16_t)i;
}
DOOMO_STATIC_ASSERT(GW * GH < G_LOOSE, groups_fit_a_byte);

/* This frame's candidates: the members of groups in view, the loose
 * static objects, the slots' filled entries and the frame's pieces. */
uint16_t p3_vis[OMAX];
unsigned p3_vis_n;
/* Dec 24: a frame whose lens moved at most 6 units since the last full
 * cull (and did not turn) only re-tests the static objects that were
 * shown then, and the frame's own pieces: an object entering the view
 * shows a frame later, nothing else changes. */
static uint16_t keep_vis[OMAX];
static unsigned keep_n;
static int keep_valid, keep_x, keep_y, keep_turn, keep_dusk, cull_reuse;
static void candidates(void)
{
    unsigned n = 0;
    if (cull_reuse) {
        for (unsigned k = 0; k < keep_n; ++k) p3_vis[n++] = keep_vis[k];
        for (unsigned i = p3_static_obj_n; i < p3_obj_n; ++i) p3_vis[n++] = (uint16_t)i;
        p3_vis_n = n;
        return;
    }
    for (unsigned g = 0; g < GW * GH; ++g)
        if (group[g].used && !group[g].hide)
            for (unsigned k = grp_first[g]; k < grp_first[g + 1]; ++k) p3_vis[n++] = grp_idx[k];
    for (unsigned k = 0; k < loose_n; ++k) p3_vis[n++] = loose_idx[k];
    for (unsigned i = PARK_O; i < p3_static_obj_n; ++i) if (p3_obj[i].pn) p3_vis[n++] = (uint16_t)i;
    for (unsigned i = p3_static_obj_n; i < p3_obj_n; ++i) p3_vis[n++] = (uint16_t)i;
    p3_vis_n = n;
}

/* The same rules for a turned lens: off-view boxes drop, levels of detail
 * swap by the horizontal distance ahead, and no solid may stand between
 * the lens (below its top) and the walker, nor round the lens. */
static void cull_orbit(int walker_x, int walker_y, int dusk)
{
    const P3Cam *c = &p3_cam;
    int right[3], left[3], fwd[3] = {c->fx, c->fy, 0}, side[3] = {c->rx[0], c->rx[1], 0};
    int nside[3] = {-c->rx[0], -c->rx[1], 0}, back[3] = {-c->rd[0], -c->rd[1], -c->rd[2]};
    for (int i = 0; i < 3; ++i) {
        /* Rows over 16 keep FOCAL x offset inside 32 bits. */
        right[i] = (c->rx[i] * P3_FOCAL - c->rd[i] * (P3_W - P3_CX + 40)) >> 4;
        left[i] = (-c->rx[i] * P3_FOCAL - c->rd[i] * (P3_CX + 40)) >> 4;
    }
    for (unsigned g = 0; g < GW * GH; ++g) {
        Group *G = &group[g];
        if (!G->used) continue;
        G->hide = -box_min_xy(G->x0, G->y0, G->x1, G->y1, G->z1, back) < P3_NEAR ||
                  box_min_xy(G->x0, G->y0, G->x1, G->y1, G->z1, c->rd) > P3_FAR ||
                  box_min_xy(G->x0, G->y0, G->x1, G->y1, G->z1, right) > 0 ||
                  box_min_xy(G->x0, G->y0, G->x1, G->y1, G->z1, left) > 0;
    }
    candidates();
    unsigned w = 0;
    for (unsigned q = 0; q < p3_vis_n; ++q) {
        unsigned i = p3_vis[q];
        P3Object *o = &p3_obj[i];
        /* Every rule only hides, so they are tried cheapest first (the
         * outcome is the same in any order): the flags, the object's group,
         * its level of detail (one 2D product pair), then its own box. */
        if (o->kind == O_MODEL || (o->dusk_only & 2) || ((o->dusk_only & 1) && !dusk)) { o->hidden = 1; continue; }
        int near_d = box_min2(o, fwd);
        if ((o->near_max8 && near_d > o->near_max8 * 8) || (o->far_min8 && near_d <= o->far_min8 * 8) ||
            -box_min(o, back) < P3_NEAR || box_min(o, c->rd) > P3_FAR ||
            box_min(o, right) > 0 || box_min(o, left) > 0) { o->hidden = 1; continue; }
        int k = o->kind, hide = 0;
        int solid = (k >= O_BUILDING && k <= O_MARKET) ||
                    ((k == O_TREE || k == O_TREE_FAR || k == O_LAMP || k == O_BENCH) && o->z1 > 20);
        if (solid && c->z < o->z1 + 10) {
            if (c->x > o->x0 - 10 && c->x < o->x1 + 10 && c->y > o->y0 - 10 && c->y < o->y1 + 10) hide = 1;
            else if (segment_hits(o, walker_x, walker_y, k >= O_BUILDING ? 4 : 8)) hide = 1;
        }
        if (!hide && (k == O_TREE || k == O_TREE_FAR || k == O_MIRROR) && near_d < c->arm - 20 &&
            box_min2(o, side) < 60 && -box_min2(o, nside) > -P3_SHOULDER - 90 && o->z1 > 12) hide = 1;
        o->hidden = (uint8_t)hide;
        if (!hide) p3_vis[w++] = (uint16_t)i;
    }
    p3_vis_n = w;
}

/* Objects outside the view or between the lens and the walker are hidden
 * (the park_view rules, as on the PS2). */
static __attribute__((noinline)) void cull(int walker_x, int walker_y, int cam_x, int cam_y, int dusk)
{
    if (!p3_cam.axis) { cull_orbit(walker_x, walker_y, dusk); return; }
    /* A group off the view hides its members (the same rules on a box
     * round them only ever hide more). */
    for (unsigned g = 0; g < GW * GH; ++g) {
        Group *G = &group[g];
        if (!G->used) continue;
        int nd = cam_y - G->y1, fd = cam_y - G->y0;
        G->hide = fd < P3_NEAR || nd > P3_FAR || (G->x0 - cam_x) * P3_FOCAL > fd * (P3_W - P3_CX + 40) ||
                  (cam_x - G->x1) * P3_FOCAL > fd * (P3_CX + 40);
    }
    candidates();
    unsigned w = 0;
    for (unsigned q = 0; q < p3_vis_n; ++q) {
        unsigned i = p3_vis[q];
        P3Object *o = &p3_obj[i];
        int near_d = cam_y - o->y1, far_d = cam_y - o->y0;
        int hide = far_d < P3_NEAR || near_d > P3_FAR;
        /* Outside the frustum's sides at the object's far edge (no division). */
        if (!hide && ((o->x0 - cam_x) * P3_FOCAL > far_d * (P3_W - P3_CX + 40) ||
                      (cam_x - o->x1) * P3_FOCAL > far_d * (P3_CX + 40))) hide = 1;
        if (!hide && o->kind >= O_HOME && o->kind <= O_MARKET &&
            walker_y < o->y0 + 14 && walker_x >= o->x0 && walker_x <= o->x1) hide = 1;
        if (!hide && (o->kind == O_TREE || o->kind == O_LAMP || o->kind == O_BENCH) &&
            o->y0 > walker_y + 4 && o->x0 < walker_x + 30 && o->x1 > walker_x - 30 && o->z1 > 20) hide = 1;
        if (!hide && o->near_max8 && near_d > o->near_max8 * 8) hide = 1;
        if (!hide && o->far_min8 && near_d <= o->far_min8 * 8) hide = 1;
        if (!hide && (o->kind == O_TREE || o->kind == O_TREE_FAR || o->kind == O_MIRROR) && near_d < P3_ARM - 20 &&
            o->x0 < cam_x + 60 && o->x1 > cam_x - P3_SHOULDER - 90 && o->z1 > 12) hide = 1;
        if (o->kind == O_MODEL || (o->dusk_only & 2) || ((o->dusk_only & 1) && !dusk)) hide = 1;
        o->hidden = (uint8_t)hide;
        if (!hide) p3_vis[w++] = (uint16_t)i;
    }
    p3_vis_n = w;
}

void p3_world_frame(const P3View *v, int cam_x, int cam_y, int cam_z)
{
    (void)cam_z;
    p3_vtx_n = static_vtx_n; p3_poly_n = static_poly_n; p3_obj_n = p3_static_obj_n;
    p3_col_n = static_col_n;
    p3_daylight(v->dusk, v->plain);
    town_frame(v->x, v->y);
    dyn_cam_y = cam_y;
    figures(v);
    town_smoke();
    p3_wheel_angle = (int)((v->clock >> 1) & 63u) * 64;
    pennant(v->clock);
    {
        const P3Cam *c = &p3_cam;
        cull_reuse = keep_valid && iabs(c->x - keep_x) + iabs(c->y - keep_y) <= 6 &&
                     c->turn == keep_turn && v->dusk == keep_dusk;
        cull(v->x, v->y, cam_x, cam_y, v->dusk);
        if (!cull_reuse) {
            keep_n = 0;
            for (unsigned q = 0; q < p3_vis_n; ++q) if (p3_vis[q] < p3_static_obj_n) keep_vis[keep_n++] = p3_vis[q];
            keep_valid = 1; keep_x = c->x; keep_y = c->y; keep_turn = c->turn; keep_dusk = v->dusk;
        }
    }
}
void p3_cull_reset(void) { keep_valid = 0; }
unsigned p3_world_dyn_polys(void) { return p3_poly_n - static_poly_n; }

/* ---- Textures ------------------------------------------------------------ */
static uint32_t hash(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x;
}
static int noise(int x, int y, int seed) { return (int)(hash((uint32_t)x*73856093u ^ (uint32_t)y*19349663u ^ (uint32_t)seed) & 255); }
static int vnoise(int x, int y, int cell, int period, int seed)
{
    int cx = x / cell, cy = y / cell, fx = x % cell, fy = y % cell, n = period / cell;
    int a = noise(cx % n, cy % n, seed), b = noise((cx+1) % n, cy % n, seed);
    int c = noise(cx % n, (cy+1) % n, seed), d = noise((cx+1) % n, (cy+1) % n, seed);
    int top = a*(cell-fx) + b*fx, bot = c*(cell-fx) + d*fx;
    return (top*(cell-fy) + bot*fy) / (cell*cell);
}

/* Generators write 24-bit colour (alpha in the top byte: 0 = clear) into
 * a 64x64 scratch; the result is quantised to 15 levels by brightness. */
static uint32_t *gbuf;
static uint32_t pack(int r, int g, int b, int a)
{
    return (uint32_t)clamp(r, 0, 255) | (uint32_t)clamp(g, 0, 255) << 8 | (uint32_t)clamp(b, 0, 255) << 16 |
           (uint32_t)(a ? 255 : 0) << 24;
}
static uint32_t mix(uint8_t p, uint8_t q, int t, int lightv)
{
    int x[3], y[3];
    rgb_of(p, x); rgb_of(q, y);
    t = clamp(t, 0, 256);
    return pack(((x[0]*(256-t) + y[0]*t) >> 8) * lightv >> 7, ((x[1]*(256-t) + y[1]*t) >> 8) * lightv >> 7,
                ((x[2]*(256-t) + y[2]*t) >> 8) * lightv >> 7, 1);
}
static uint32_t grey(int v) { return pack(v * 2, v * 2, v * 2, 1); }  /* 128 = white: paint shows as is */

/* One mason's unit (a slab, brick, cobble or tile) wx x wy texels: how far
 * a texel is from its edges, for the bevel: lit from the top left, dark
 * towards the bottom right, `joint` in the gap. */
static int bevel(int fx, int fy, int wx, int wy, int lit, int shade, int joint)
{
    if (fx == wx - 1 || fy == wy - 1) return -joint;
    if (fx == 0 || fy == 0) return lit;
    if (fx == wx - 2 || fy == wy - 2) return -shade;
    return 0;
}
static void gen(int tex, int w)
{
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        uint32_t c = 0;
        int fine = noise(x, y, 2);
        switch (tex) {
        case P3T_GRASS: {
            /* Broad patches, then tufts: short blades, dark at the foot
             * and pale at the tip; a few clover flowers. */
            int big = vnoise(x, y, 32, w, 1) * 5 + vnoise(x, y, 8, w, 31) * 3;
            c = mix(RAMP(GRASS,4), RAMP(GRASS,6), 30 + big / 12, 112 + (fine >> 5));
            for (int k = 0; k < 4; ++k) {
                int by = (y + k) & (w - 1);          /* the blade's foot is k below */
                int bx = (x + (k >> 1)) & (w - 1);
                if (noise(bx, by, 3) > 236)
                    c = mix(RAMP(GRASS,4), RAMP(GRASS,6), 60 + k * 70, k ? 110 + k * 5 : 96);
            }
            if (noise(x, y, 9) == 255) c = mix(RAMP(BONE,7), RAMP(PEACH,6), fine, 126);
            break; }
        case P3T_PAVE: {
            /* Flagstones in four courses of three widths, worn unevenly. */
            static const uint8_t at[4][4] = {{0, 20, 44, 64}, {10, 32, 52, 74}, {0, 26, 42, 64}, {14, 36, 58, 78}};
            int row = y >> 4, xx = x < at[row][0] ? x + w : x, k = 0;
            while (k < 2 && xx >= at[row][k + 1]) ++k;
            int slab = noise(k, row, 4), wear = vnoise(x, y, 8, w, 5);
            int v = 112 + slab / 16 + wear / 22 + (fine >> 6) +
                    bevel(xx - at[row][k], y & 15, at[row][k + 1] - at[row][k], 16, 7, 7, 30);
            c = mix(RAMP(BONE,5), RAMP(BONE,7), 80 + slab / 2, v);
            break; }
        case P3T_GRAVEL: {
            /* Setts: rounded stones in staggered courses. */
            int row = y >> 3, sx = (x + (row & 1) * 4 + (row * 3 & 7)) & (w - 1), fx = sx & 7, fy = y & 7;
            int stone = noise(sx >> 3, row, 6), d = (fx * 2 - 6) * (fx * 2 - 6) + (fy * 2 - 6) * (fy * 2 - 6);
            int v = 118 + stone / 12 - d / 3 + (6 - fx - fy) + (fine >> 6);
            if (fx == 7 || fy == 7) v = 72 + (fine >> 5);
            c = mix(RAMP(STONE,6), RAMP(BONE,6), stone / 2, v + 10);
            break; }
        case P3T_SOIL: {
            int m = vnoise(x, y, 8, w, 9), clod = vnoise(x, y, 4, w, 8);
            c = mix(RAMP(PEACH,5), RAMP(WOOD,6), m, 104 + clod / 9 + (fine >> 6));
            if (noise(x, y, 12) > 250) c = mix(RAMP(BONE,5), RAMP(BONE,6), fine, 122);
            break; }
        case P3T_SAND: {
            /* Low ripples running across, bent by slow noise. */
            int m = vnoise(x, y, 16, w, 11), r = (y * 8 + (vnoise(x, y, 32, w, 10) >> 1)) & 63;
            c = mix(RAMP(BONE,5), RAMP(BONE,7), 60 + m / 2, 112 + (r < 32 ? r : 63 - r) / 4 + (fine >> 6));
            break; }
        case P3T_PLASTER: {
            /* Trowelled lime: slow clouds, fine strokes, faint courses. */
            int v = 118 + vnoise(x, y, 32, w, 23) / 22 + vnoise(x, y, 8, w, 24) / 40 + (noise(x >> 2, y, 25) >> 6);
            int cr = vnoise(x, y, 16, w, 26) - 128;
            if (iabs(cr) < 3 && vnoise(x, y, 32, w, 27) > 150) v -= 12;   /* a hairline crack */
            c = grey(v); break; }
        case P3T_WOOD: {
            /* Lapped boards: a lit upper edge, the lap's shadow below. */
            int board = y >> 3, fy = y & 7, xs = (x + board * 23) & (w - 1);
            int grain = (vnoise(x, y, 8, w, 14) >> 5) + (noise(x >> 3, y, 15) >> 5) - 6;
            int v = 116 + (noise(board, 0, 13) >> 5) + grain;
            if (fy == 0) v += 9; else if (fy == 6) v -= 12; else if (fy == 7) v = 78;
            if (xs == 0 && fy < 7) v -= 30;
            if ((xs == 2 || xs == w - 3) && fy == 3) v -= 26;            /* nails */
            c = grey(v); break; }
        case P3T_ROOF: {
            /* Plain tiles: rounded tails, each lapping the next course. */
            int row = y >> 3, sx = (x + (row & 1) * 4) & (w - 1), fx = sx & 7, fy = y & 7;
            int tone = noise(sx >> 3, row, 16) >> 3, v = 104 + tone + fy * 2;
            if (fx == 7) v -= 26;
            if (fx == 0) v += 5;
            if (fy == 0) v = 76 + (tone >> 1);                          /* under the course above */
            else if (fy == 1) v -= 12;
            if (fy == 7 && (fx == 0 || fx >= 6)) v = 78;                /* the tail's round corners */
            c = grey(v); break; }
        case P3T_STONE: {
            /* Coursed blocks, 16 by 8. */
            int row = y >> 3, sx = (x + (row & 1) * 8) & (w - 1), k = sx >> 4;
            int v = 108 + (noise(k, row, 17) >> 3) + (noise(x, y, 18) >> 5) +
                    bevel(sx & 15, y & 7, 16, 8, 8, 8, 40);
            c = grey(v); break; }
        case P3T_BARK:
            c = grey(92 + vnoise(x*4 % w, y >> 1, 4, w, 20) / 5 + (noise(x, y >> 2, 21) >> 4) - ((x & 7) == 0 ? 20 : 0));
            break;
        case P3T_GLASS: {
            /* A sash: a cream frame with its shadow, four panes that hold
             * the sky above and a dim room below, one slanting glint. */
            int h = w / 2, fx = x % h, fy = y % h;
            c = mix(RAMP(SKY,5), RAMP(SKY,1), y * 280 / w, 118);
            if (x + y > w * 5 / 8 && x + y < w * 7 / 8) c = mix(RAMP(SKY,7), RAMP(SKY,4), y * 256 / w, 124);
            /* Broad bars: a window is seen at a quarter of its texels. */
            if (x < 4 || y < 4 || x >= w-4 || y >= w-4 || fx < 2 || fx >= h - 2 || fy < 2 || fy >= h - 2)
                c = mix(RAMP(BONE,6), RAMP(BONE,7), 160, 122);
            else if (y < 8) c = mix(RAMP(SKY,2), RAMP(SKY,1), 128, 112);
            break; }
        case P3T_SIGN:
            c = mix(RAMP(MINT,1), RAMP(MINT,1), 0, 128);
            break;
        case P3T_SOLID:
            c = pack(255, 255, 255, 1);
            break;
        }
        gbuf[y*64 + x] = c;
    }
    if (tex == P3T_LEAF) {
        /* Clumps of round leaves, clear between them for cut-out cards. */
        for (int i = 0; i < 64*64; ++i) gbuf[i] = 0;
        /* Dark clumps first, then smaller, paler leaves over them, each lit
         * at the top left and with a dark lower rim. */
        for (int i = 0; i < 300; ++i) {
            int cx = noise(i, 0, 19) % w, cy = noise(i, 1, 19) % w, r = i < 80 ? 4 + (noise(i, 2, 19) & 1) : 2 + (noise(i, 2, 19) & 1);
            int shade = i * 220 / 300 + (noise(i, 3, 19) >> 3);
            int d2 = (cx - w/2)*(cx - w/2) + (cy - w/2)*(cy - w/2);
            if (d2 > (w/2 - 5)*(w/2 - 5)) continue;
            for (int yy = -r; yy <= r; ++yy) for (int xx = -r; xx <= r; ++xx) {
                int e = xx*xx + yy*yy;
                if (e > r*r + 1) continue;
                int px = (cx + xx + w) % w, py = (cy + yy + w) % w;
                int v = 100 + i / 12 - (xx + yy) * 5;
                if (e >= r*r - 1 && xx + yy > 0) v -= 26;
                gbuf[py*64 + px] = mix(RAMP(GRASS,3), RAMP(GRASS,6), shade, v);
            }
        }
    }
    if (tex == P3T_SIGN) {
        static const char *const words[4] = {"HOME", "LAB", "MARKET", "MUSIC"};
        for (int k = 0; k < 4; ++k) {
            const char *s = words[k];
            int len = (int)strlen(s), x0 = (64 - len * 6) / 2 + 1, y0 = k * 16 + 4;
            for (int i = 0; s[i]; ++i) {
                const uint8_t *g = doomo_font[s[i] - FONT_FIRST];
                for (int col = 0; col < 5; ++col) for (int row = 0; row < 8; ++row)
                    if (g[col] & (1u << row)) gbuf[(y0 + row)*64 + x0 + i*6 + col] = mix(RAMP(BONE,7), RAMP(BONE,7), 0, 128);
            }
        }
    }
    if (w == 32)  /* small patterns repeat 2x2 in the 64-texel window */
        for (int y = 0; y < 64; ++y) for (int x = 0; x < 64; ++x)
            if (x >= 32 || y >= 32) gbuf[y*64 + x] = gbuf[(y & 31)*64 + (x & 31)];
}

static void quantise(int tex, P3Texture *t)
{
    /* Rank by brightness into 15 levels; each level's
     * colour is the mean of its texels. Index 0 stays clear. */
    static uint16_t hist[256];
    static uint32_t sum[16][3], count[16];
    memset(hist, 0, sizeof hist); memset(sum, 0, sizeof sum); memset(count, 0, sizeof count);
    int opaque = 0;
    for (int i = 0; i < 64*64; ++i) {
        uint32_t c = gbuf[i];
        if (!(c >> 24)) continue;
        int l = ((int)(c & 255) * 77 + (int)((c >> 8) & 255) * 150 + (int)((c >> 16) & 255) * 29) >> 8;
        hist[l]++; opaque++;
    }
    uint8_t level_of[256];
    int acc = 0, lo = 0, hi = 255;
    while (lo < 255 && !hist[lo]) ++lo;
    while (hi > lo && !hist[hi]) --hi;
    for (int l = 0; l < 256; ++l) {
        /* Half by population, half by brightness: joints, glints and
         * flowers are few texels, but they keep levels of their own. */
        int pop = opaque ? (acc + hist[l] / 2) * 256 / opaque : 0, rng = clamp((l - lo) * 256 / (hi - lo + 1), 0, 255);
        int lv = 1 + ((pop + rng) * 15 >> 9);
        level_of[l] = (uint8_t)clamp(lv, 1, 15);
        acc += hist[l];
    }
    memset(t->pix, 0, sizeof t->pix);
    for (int i = 0; i < 64*64; ++i) {
        uint32_t c = gbuf[i];
        int lv = 0;
        if (c >> 24) {
            int l = ((int)(c & 255) * 77 + (int)((c >> 8) & 255) * 150 + (int)((c >> 16) & 255) * 29) >> 8;
            lv = level_of[l];
            sum[lv][0] += c & 255; sum[lv][1] += (c >> 8) & 255; sum[lv][2] += (c >> 16) & 255; count[lv]++;
        }
        t->pix[i >> 1] |= (uint8_t)(lv << ((i & 1) * 4));
    }
    memset(t->level, 0, sizeof t->level);
    for (int lv = 1; lv < 16; ++lv) if (count[lv])
        for (int k = 0; k < 3; ++k) t->level[lv][k] = (uint8_t)(sum[lv][k] / count[lv]);
    memcpy(tex_level[tex], t->level, sizeof t->level);
    t->alpha = opaque < 64*64;
}

/* The town's sign words, in the order the kit first names them. */
static const char *sign_words[16];
static int sign_word_n;
int p3_sign_word(const char *word, int *tex)
{
    for (int i = 0; i < sign_word_n; ++i)
        if (!strcmp(sign_words[i], word)) { *tex = P3T_SIGNS + i / 8; return i % 8; }
    return -1;
}
static void gen_signs(int part)
{
    for (int i = 0; i < 64*64; ++i) gbuf[i] = mix(RAMP(MINT,1), RAMP(MINT,1), 0, 128);
    for (int k = 0; k < 8 && part * 8 + k < sign_word_n; ++k) {
        const char *s = sign_words[part * 8 + k];
        int len = (int)strlen(s), x0 = (64 - len * 6) / 2 + 1, y0 = k * 8;
        for (int i = 0; s[i]; ++i) {
            if (s[i] == ' ') continue;
            const uint8_t *g = doomo_font[s[i] - FONT_FIRST];
            for (int col = 0; col < 5; ++col) for (int row = 0; row < 7; ++row)
                if (g[col] & (1u << row)) gbuf[(y0 + row)*64 + x0 + i*6 + col] = mix(RAMP(BONE,7), RAMP(BONE,7), 0, 128);
        }
    }
}

void p3_textures_build(P3TexWork *work, void (*upload)(int tex, const P3Texture *))
{
    uint32_t *buffer = work->texel;
    P3Texture *scratch = &work->out;
    static const uint8_t size[P3T_RES0] = {64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 32, 64, 64, 64};
    gbuf = buffer;
    for (int tex = 0; tex < P3T_RES0; ++tex) {
        memset(buffer, 0, sizeof work->texel);
        gen(tex, size[tex]);
        quantise(tex, scratch);
        if (upload) upload(tex, scratch);
    }
    sign_word_n = 0;
    for (unsigned i = 0; i < hoof_town_kit_count() && sign_word_n < 16; ++i) {
        const HoofKit *k = hoof_town_kit(i);
        int tex;
        if (k->sign && p3_sign_word(k->sign, &tex) < 0) sign_words[sign_word_n++] = k->sign;
    }
    for (int part = 0; part < 2; ++part) {
        gen_signs(part);
        quantise(P3T_SIGNS + part, scratch);
        if (upload) upload(P3T_SIGNS + part, scratch);
    }
}

/* Scale2x of the indexed pose into 32x48 (index 0 = clear). */
const uint8_t *p3_resident_pixels(const DoomoImage *img)
{
    static uint8_t out[32*48];
    memset(out, 0, sizeof out);
    if (!img || !img->pix) return out;
    int w = img->w > 16 ? 16 : img->w, h = img->h > 24 ? 24 : img->h, ox = (16 - w) / 2, oy = 24 - h;
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        uint8_t e = img->pix[y*img->w + x];
        uint8_t B = y ? img->pix[(y-1)*img->w + x] : e, H = y + 1 < h ? img->pix[(y+1)*img->w + x] : e;
        uint8_t D = x ? img->pix[y*img->w + x - 1] : e, F = x + 1 < w ? img->pix[y*img->w + x + 1] : e;
        uint8_t o[4] = {e, e, e, e};
        if (B != H && D != F) {
            if (D == B) o[0] = D;
            if (B == F) o[1] = F;
            if (D == H) o[2] = D;
            if (H == F) o[3] = F;
        }
        for (int k = 0; k < 4; ++k) out[(2*(y+oy) + (k >> 1))*32 + 2*(x+ox) + (k & 1)] = o[k];
    }
    return out;
}

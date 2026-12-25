/* f3_pvr.c - the Dreamcast PVR backend of Hoof's shared 3D field
 * (sequel/slice/field3d/f3.h; owner: dreamcast).
 *
 * The field is sent in three passes inside the 2D layer's scene
 * (pvr2d.c calls the frame's `under` hook once per list):
 *   opaque list        the sky bands and hills, every opaque bucket
 *   punch-through list the leaf cards (alpha >= 0.5 of the texel x colour)
 *   translucent list   the sun glow and clouds, ground shadows, the pond
 *                      water, lamp light and glows, before the 2D HUD
 * The translucent list is in presort mode (the 2D layer's painter's
 * order), so the field's own blends draw in the PS2's order, and every
 * 2D prim after them draws on top.
 *
 * Beyond the GS frame: textures are filtered (bilinear) with a full
 * mipmap chain on the square ones, the fog is the PVR's per-pixel fog
 * table (the PS2 fogs per vertex), the leaf cards' edges are filtered
 * before the punch-through test, and 32-bit colour precision is kept
 * through to the 16-bit frame with the PVR's dither.
 *
 * Colour: the field's vertex colours follow the GS (128 = the texel as it
 * is, up to 255 = twice as bright). The PVR multiplies by at most 1.0, so
 * the part above 128 becomes the offset colour: that excess times the
 * texture's mean colour. Bright faces keep their light; only their
 * texture contrast is a little lower than on the GS.
 *
 * Vertices: two triangles that share an edge (the field's quads) are sent
 * as one 4-vertex strip; others as 3-vertex strips. */
#include <kos.h>
#include <dc/pvr.h>
#include <string.h>
#include "dc_plat.h"
#include "dc2d.h"
#include "hoof_dc.h"
#include "field3d/f3.h"
#include "f3_pvr.h"
#include "doomo/palette.h"

/* Bytes of TA vertex data the field may send in one frame: the vertex
 * buffer (the 2D layer's size plus F3_PVR_VBUF) less this frame's 2D list
 * (dc2d_stats.vbytes, known before the scene is sent) and a margin for the
 * TA's own list overhead. */
static uint32_t field_budget;
#define FIELD_BUDGET field_budget

typedef struct {
    pvr_ptr_t ptr[2];
    uint32_t fmt;
    uint16_t w, h;
    uint8_t mip, cur, has_alpha;
    uint16_t mean[3];           /* mean texel colour, 0..255 */
} Tex;
static Tex tex[F3T_COUNT];
static uint16_t scratch[128 * 128 * 4 / 3 + 64] __attribute__((aligned(32)));
static uint32_t level_a[64 * 64], level_b[32 * 32];

F3PvrStats f3_pvr_stats;
/* Redrawn while the PVR may still read them: the figures, and the windows
 * when the evening starts or ends. */
#define TWO_COPIES(id) ((id) == F3T_RES0 || (id) == F3T_RES1 || (id) == F3T_CROWD || (id) == F3T_GLASS)
static float uv_du, uv_dv;     /* the water's drift this frame */

/* ---- textures ---------------------------------------------------------------------------- */
static uint32_t spread(uint32_t v)
{
    v = (v | (v << 8)) & 0x00FF00FFu;
    v = (v | (v << 4)) & 0x0F0F0F0Fu;
    v = (v | (v << 2)) & 0x33333333u;
    v = (v | (v << 1)) & 0x55555555u;
    return v;
}
/* Twiddled index of (x, y) in a w x h texture (a rectangle is a row of
 * squares along its longer side). */
static uint32_t twidx(uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
    uint32_t m = w < h ? w : h, blk;
    if (w > h) { blk = x / m; x %= m; } else { blk = y / m; y %= m; }
    return blk * m * m + (spread(x) << 1) + spread(y);
}
/* RGBA8888 (alpha 0x80 = opaque) to the texture's 16-bit format. */
static uint16_t pack16(uint32_t c, uint32_t fmt)
{
    unsigned r = c & 255u, g = (c >> 8) & 255u, b = (c >> 16) & 255u, a = (c >> 24) * 2u;
    if (a > 255) a = 255;
    if (fmt == PVR_TXRFMT_RGB565) return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
    if (fmt == PVR_TXRFMT_ARGB1555) return (uint16_t)((a >= 128 ? 0x8000u : 0) | ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3));
    return (uint16_t)(((a >> 4) << 12) | ((r >> 4) << 8) | ((g >> 4) << 4) | (b >> 4));
}
/* Halve a square level: alpha-weighted colour, mean alpha. */
static void halve(const uint32_t *src, uint32_t *dst, unsigned w)
{
    unsigned h = w / 2;
    for (unsigned y = 0; y < h; ++y) for (unsigned x = 0; x < h; ++x) {
        unsigned sum[3] = {0, 0, 0}, asum = 0;
        for (unsigned k = 0; k < 4; ++k) {
            uint32_t c = src[(2*y + (k >> 1)) * w + 2*x + (k & 1)];
            unsigned a = (c >> 24) + 1;
            sum[0] += (c & 255u) * a; sum[1] += ((c >> 8) & 255u) * a; sum[2] += ((c >> 16) & 255u) * a;
            asum += a;
        }
        dst[y*h + x] = (sum[0] / asum) | (sum[1] / asum) << 8 | (sum[2] / asum) << 16 |
                       ((asum - 4) / 4) << 24;
    }
}
/* Offset of a mip level of size s in a 16-bit twiddled mipmapped texture. */
static uint32_t mip_offset(uint32_t s)
{
    uint32_t off = 6, l = 1;
    while (l < s) { off += l * l * 2; l <<= 1; }
    return off;
}

/* The offset colour of a texture: the light above 1.0 (that excess times
 * the texture's mean colour). */
static uint32_t off_tab[F3T_COUNT][3][256];
static void offset_table(int t)
{
    for (int k = 0; k < 3; ++k) for (unsigned c = 0; c < 256; ++c) {
        unsigned e = c > 128 ? c - 128 : 0, v = e * tex[t].mean[k] >> 7;
        off_tab[t][k][c] = (v > 255 ? 255 : v) << (16 - 8 * k);
    }
}
static void mean_colour(Tex *t, const uint32_t *rgba, uint32_t n)
{
    unsigned long sum[3] = {0, 0, 0}, cnt = 0;
    for (uint32_t i = 0; i < n; ++i)
        if (rgba[i] >> 24 >= 0x40) {
            sum[0] += rgba[i] & 255u; sum[1] += (rgba[i] >> 8) & 255u; sum[2] += (rgba[i] >> 16) & 255u; ++cnt;
        }
    for (int k = 0; k < 3; ++k) t->mean[k] = (uint16_t)(cnt ? sum[k] / cnt : 255);
}

void f3b_upload(int id, unsigned w, unsigned h, const uint32_t *rgba)
{
    Tex *t;
    uint32_t n = w * h, bytes, i;
    if (id < 0 || id >= F3T_COUNT || w > 128 || h > 128) return;
    t = &tex[id];
    if (!t->w) {
        int alpha = 0, binary = 1;
        for (i = 0; i < n; ++i) {
            unsigned a = rgba[i] >> 24;
            if (a < 0x80) alpha = 1;
            if (a && a < 0x80) binary = 0;
        }
        mean_colour(t, rgba, n);
        t->w = (uint16_t)w; t->h = (uint16_t)h;
        t->has_alpha = (uint8_t)alpha;
        /* The residents are redrawn often: two copies, binary alpha. */
        t->fmt = id == F3T_RES0 || id == F3T_RES1 || id == F3T_CROWD ? PVR_TXRFMT_ARGB1555
               : !alpha ? PVR_TXRFMT_RGB565 : binary ? PVR_TXRFMT_ARGB1555 : PVR_TXRFMT_ARGB4444;
        t->mip = (uint8_t)(w == h && w >= 8 && id != F3T_SIGN && id != F3T_GLOW && id != F3T_BLOB && id != F3T_CROWD);
        bytes = t->mip ? mip_offset(w) + n * 2 : n * 2;
        bytes = (bytes + 31u) & ~31u;
        for (i = 0; i < (TWO_COPIES(id) ? 2u : 1u); ++i) {
            t->ptr[i] = pvr_mem_malloc(bytes);
            if (!t->ptr[i]) { dc_log("Hoof 3D: no video RAM for a field texture"); t->w = 0; return; }
        }
        f3_pvr_stats.tex_bytes += bytes * (TWO_COPIES(id) ? 2u : 1u);
    } else if (t->ptr[1]) {
        t->cur ^= 1;            /* the PVR may still draw the other copy */
        if (id == F3T_GLASS && w == t->w && h == t->h) {   /* day panes or lit ones */
            mean_colour(t, rgba, n);
            offset_table(id);
        }
    }
    if (w != t->w || h != t->h) return;
    bytes = t->mip ? mip_offset(w) + n * 2 : n * 2;
    bytes = (bytes + 31u) & ~31u;
    memset(scratch, 0, bytes);
    if (!t->mip) {
        for (uint32_t y = 0; y < h; ++y) for (uint32_t x = 0; x < w; ++x)
            scratch[twidx(x, y, w, h)] = pack16(rgba[y*w + x], t->fmt);
    } else {
        /* Largest level first, then each half down to 1x1. */
        const uint32_t *src = rgba;
        uint32_t s = w;
        uint32_t *bufs[2] = {level_a, level_b};
        int which = 0;
        for (;;) {
            uint16_t *dst = scratch + mip_offset(s) / 2;
            for (uint32_t y = 0; y < s; ++y) for (uint32_t x = 0; x < s; ++x)
                dst[twidx(x, y, s, s)] = pack16(src[y*s + x], t->fmt);
            if (s == 1) break;
            halve(src, bufs[which], s);
            src = bufs[which];
            which ^= 1;
            s /= 2;
        }
    }
    pvr_txr_load(scratch, t->ptr[t->cur], bytes);
}

/* ---- fog -------------------------------------------------------------------------------- */
/* The PVR's fog table: entry i is used at 1/w * FAR_DEPTH = 2^(i/16) *
 * (1 + (i%16)/16), i.e. at distance FAR_DEPTH / that. The PS2 field fogs
 * linearly from 330 to 1400 units, up to 215/255. */
#define FOG_FAR 2048.0f
static float fog_start = 330.0f, fog_end = 1400.0f;
static void fog_init(void)
{
    float table[129];
    for (int i = 0; i <= 128; ++i) {
        float z = (float)(1u << (i >> 4)) * (1.0f + (float)(i & 15) / 16.0f);
        float d = FOG_FAR / z;
        float f = (d - fog_start) / (fog_end - fog_start);
        f = f < 0 ? 0 : f > 1 ? 1 : f;
        table[i] = f * 215.0f / 255.0f;
    }
    pvr_fog_far_depth(FOG_FAR);
    /* KOS scales the table by the fog colour's alpha: set it first (the
     * colour itself is set again every frame in dc_f3_list). */
    const uint8_t *c = f3_fog_rgb(f3_last_view.dusk);
    pvr_fog_table_color(1.0f, c[0] / 255.0f, c[1] / 255.0f, c[2] / 255.0f);
    pvr_fog_table_custom(table);
}

/* Colour tables: GS-style vertex colour (128 = texel as is) to the PVR's
 * base colour (at most 1.0) and, per texture, the offset colour that
 * carries the light above 1.0 (that excess times the texture's mean). */
static uint32_t base_tab[4][256];          /* a, r, g, b: shifted into place */
static uint32_t raw_tab[3][256];           /* r, g, b of an untextured colour */
static const uint32_t (*off_cur)[256];

static void tables_init(void)
{
    for (unsigned c = 0; c < 256; ++c) {
        unsigned a = c * 2 > 255 ? 255 : c * 2, b = (c > 128 ? 128 : c) * 2;
        if (b > 255) b = 255;
        base_tab[0][c] = a << 24;
        base_tab[1][c] = b << 16; base_tab[2][c] = b << 8; base_tab[3][c] = b;
        raw_tab[0][c] = c << 16; raw_tab[1][c] = c << 8; raw_tab[2][c] = c;
    }
    for (int t = 0; t < F3T_COUNT; ++t) offset_table(t);
}

/* ---- init ------------------------------------------------------------------------------- */
int dc_f3_init(void)
{
    uint32_t before = pvr_mem_available();
    f3_field_init();
    for (int i = 0; i < F3T_COUNT; ++i) if (!tex[i].w) return 0;
    fog_init();
    tables_init();
    PVR_SET(PVR_PT_ALPHA_REF, 0x80);
    f3_ready = 1;
    dc_logf("Hoof 3D: PVR field ready, %u objects, %u static triangles, textures %u KiB, video RAM free %u KiB",
            f3_field_objects(), f3_field_static_triangles(), (unsigned)((before - pvr_mem_available()) / 1024),
            (unsigned)(pvr_mem_available() / 1024));
    return 1;
}

/* ---- the stream ------------------------------------------------------------------------- */
static int cur_list = -1;               /* the PVR list being sent         */
static F3State cur;                     /* the current state               */
static int cur_ok;                      /* its list is the one being sent  */
static float sky_z;                     /* the sky's fixed depth, or 0     */
static int sky_count;
static pvr_vertex_t tri[3], held[3];
static int ntri, has_held, nsprite;
static uint32_t bytes;
static pvr_poly_hdr_t hdr __attribute__((aligned(32)));

static int list_of(int mode)
{
    if (mode == F3M_OPAQUE || mode == F3M_SKY) return PVR_LIST_OP_POLY;
    if (mode == F3M_CUTOUT) return PVR_LIST_PT_POLY;
    return PVR_LIST_TR_POLY;
}

static inline void put(const pvr_vertex_t *v, int eol)
{
    pvr_vertex_t *d = pvr_dr_target();
    *d = *v;
    d->flags = eol ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
    pvr_dr_commit(d);
}

static void flush_held(void)
{
    if (!has_held) return;
    put(&held[0], 0); put(&held[1], 0); put(&held[2], 1);
    has_held = 0;
    bytes += 96;
    f3_pvr_stats.strips++;
}

static inline int same_xy(const pvr_vertex_t *a, const pvr_vertex_t *b)
{
    union { float f; uint32_t u; } ax = {a->x}, ay = {a->y}, bx = {b->x}, by = {b->y};
    return ax.u == bx.u && ay.u == by.u;
}

/* A finished triangle: the field's quads come as (a,b,c) then (a,c,d),
 * which go out as one strip b,c,a,d; any other triangle alone. */
static void triangle(void)
{
    if (bytes + 128 > FIELD_BUDGET) { f3_pvr_stats.dropped++; return; }
    if (has_held) {
        if (same_xy(&tri[0], &held[0]) && same_xy(&tri[1], &held[2])) {
            put(&held[1], 0); put(&held[2], 0); put(&held[0], 0); put(&tri[2], 1);
            has_held = 0;
            bytes += 128;
            f3_pvr_stats.strips++;
            return;
        }
        flush_held();
    }
    held[0] = tri[0]; held[1] = tri[1]; held[2] = tri[2];
    has_held = 1;
}

static void header(void)
{
    pvr_poly_cxt_t cx;
    int list = list_of(cur.mode);
    const Tex *t = cur.tex < F3T_COUNT ? &tex[cur.tex] : NULL;
    if (t && t->w) {
        int filter = (cur.flags & F3F_NEAREST) ? PVR_FILTER_NEAREST : PVR_FILTER_BILINEAR;
        pvr_poly_cxt_txr(&cx, list, (int)(t->fmt | PVR_TXRFMT_TWIDDLED), t->w, t->h, t->ptr[t->cur], filter);
        cx.txr.mipmap = t->mip;
        cx.txr.mipmap_bias = PVR_MIPBIAS_NORMAL;
        cx.txr.uv_clamp = (cur.flags & F3F_CLAMP) ? PVR_UVCLAMP_UV : PVR_UVCLAMP_NONE;
        cx.txr.uv_flip = PVR_UVFLIP_NONE;
        cx.txr.env = list == PVR_LIST_OP_POLY ? PVR_TXRENV_MODULATE : PVR_TXRENV_MODULATEALPHA;
        cx.txr.alpha = list == PVR_LIST_OP_POLY;     /* true: ignore the texture's alpha */
        cx.gen.specular = true;                       /* the light above 1.0 */
    } else {
        pvr_poly_cxt_col(&cx, list);
        cx.gen.specular = false;
    }
    cx.gen.culling = PVR_CULLING_NONE;
    cx.gen.shading = (cur.flags & F3F_GOURAUD) != 0;
    cx.gen.fog_type = (cur.flags & F3F_FOG) ? PVR_FOG_TABLE : PVR_FOG_DISABLE;
    cx.gen.alpha = list != PVR_LIST_OP_POLY;
    cx.depth.comparison = PVR_DEPTHCMP_GEQUAL;
    /* The header bit is "depth write DISABLE" (KOS stores the field as
     * is): PVR_DEPTHWRITE_ENABLE is 0. */
    cx.depth.write = list != PVR_LIST_TR_POLY ? PVR_DEPTHWRITE_ENABLE : PVR_DEPTHWRITE_DISABLE;
    switch (cur.mode) {
    case F3M_ADD: case F3M_SKY_ADD:
        cx.blend.src = PVR_BLEND_SRCALPHA; cx.blend.dst = PVR_BLEND_ONE; break;
    case F3M_DECAL: case F3M_WATER: case F3M_SKY_BLEND:
        cx.blend.src = PVR_BLEND_SRCALPHA; cx.blend.dst = PVR_BLEND_INVSRCALPHA; break;
    default:
        cx.blend.src = PVR_BLEND_ONE; cx.blend.dst = PVR_BLEND_ZERO; break;
    }
    pvr_poly_compile(&hdr, &cx);
    pvr_prim(&hdr, sizeof hdr);
    bytes += 32;
    f3_pvr_stats.headers++;
}

void f3b_frame_begin(int top, int bottom)
{
    (void)top; (void)bottom;   /* the HUD bars cover the rows outside the band */
    sky_count = 0;
}

void f3b_state(const F3State *s)
{
    flush_held();
    ntri = nsprite = 0;
    cur = *s;
    cur_ok = list_of(s->mode) == cur_list;
    if (!cur_ok) return;
    /* The sky sits just in front of the background plane (z 0.0001) and
     * behind the farthest field vertex: bands, then glow and clouds, then
     * the hills in front of them. */
    /* Beyond the GS: the pond's ripples drift slowly (the texture
     * repeats, so the offset wraps without a seam). */
    uv_du = uv_dv = 0;
    if (s->mode == F3M_WATER) {
        unsigned c = f3_last_view.clock;
        uv_du = (float)(c % 1024u) / 1024.0f;
        uv_dv = (float)(c % 1536u) / 1536.0f * 2.0f;
    }
    off_cur = s->tex < F3T_COUNT ? (const uint32_t (*)[256])off_tab[s->tex] : NULL;
    sky_z = 0;
    if (s->mode == F3M_SKY) sky_z = sky_count++ ? 0.000140f : 0.000110f;
    if (s->mode == F3M_SKY_ADD) sky_z = 0.000120f;
    if (s->mode == F3M_SKY_BLEND) sky_z = 0.000125f;
    header();
}

static inline void convert(const F3Vert *v, pvr_vertex_t *o)
{
    o->x = v->x; o->y = v->y; o->z = v->q;
    o->u = v->u + uv_du; o->v = v->v + uv_dv;
    if (off_cur) {
        o->argb = base_tab[0][v->a] | base_tab[1][v->r] | base_tab[2][v->g] | base_tab[3][v->b];
        o->oargb = off_cur[0][v->r] | off_cur[1][v->g] | off_cur[2][v->b];
    } else {
        o->argb = base_tab[0][v->a] | raw_tab[0][v->r] | raw_tab[1][v->g] | raw_tab[2][v->b];
        o->oargb = 0;
    }
}

void f3b_tri(const F3Vert v[3])
{
    if (!cur_ok) return;
    if (bytes + 96 > FIELD_BUDGET) { f3_pvr_stats.dropped++; return; }
#ifdef F3_PVR_PAIRS
    convert(&v[0], &tri[0]); convert(&v[1], &tri[1]); convert(&v[2], &tri[2]);
    triangle();
#else
    /* Straight into the store queues as a 3-vertex strip: no copies. */
    for (int k = 0; k < 3; ++k) {
        pvr_vertex_t *d = pvr_dr_target();
        convert(&v[k], d);
        d->flags = k == 2 ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
        pvr_dr_commit(d);
    }
    bytes += 96;
    f3_pvr_stats.strips++;
#endif
}

void f3b_vert(const F3Vert *v)
{
    pvr_vertex_t *o;
    if (!cur_ok) return;
    o = cur.prim == F3_SPRITES ? &tri[nsprite & 1] : &tri[ntri];
    o->x = v->x; o->y = v->y;
    o->z = sky_z > 0 ? sky_z : v->q;
    o->u = v->u; o->v = v->v;
    if (off_cur) {
        o->argb = base_tab[0][v->a] | base_tab[1][v->r] | base_tab[2][v->g] | base_tab[3][v->b];
        o->oargb = off_cur[0][v->r] | off_cur[1][v->g] | off_cur[2][v->b];
    } else {
        o->argb = base_tab[0][v->a] | raw_tab[0][v->r] | raw_tab[1][v->g] | raw_tab[2][v->b];
        o->oargb = 0;
    }
    if (cur.prim == F3_SPRITES) {
        if (!(nsprite++ & 1)) return;
        /* Two corners: a 4-vertex strip. */
        pvr_vertex_t q[4];
        q[0] = tri[0]; q[3] = tri[1];
        q[1] = tri[0]; q[1].x = tri[1].x; q[1].u = tri[1].u;
        q[2] = tri[0]; q[2].y = tri[1].y; q[2].v = tri[1].v;
        if (bytes + 128 > FIELD_BUDGET) { f3_pvr_stats.dropped++; return; }
        put(&q[0], 0); put(&q[1], 0); put(&q[2], 0); put(&q[3], 1);
        bytes += 128;
        return;
    }
    if (++ntri == 3) { ntri = 0; triangle(); }
}

void f3b_fog(const uint8_t rgb[3])
{
    (void)rgb;                 /* the colour is set once per frame in dc_f3_list */
    /* The day's weather moves the fog in (mist) or out (town.h, f3_fog_range):
     * rebuild the table only when the distances change. */
    float start, end;
    f3_fog_range(&start, &end);
    if (start != fog_start || end != fog_end) {
        fog_start = start; fog_end = end;
        fog_init();
    }
}

void f3b_frame_end(void) { flush_held(); }

/* ---- the frame -------------------------------------------------------------------------- */
static int prepared;

void dc_f3_prepare(void)
{
    uint32_t t0 = dc_us();
    f3_field_prepare(&f3_last_view, &f3_pvr_stats.field);
    prepared = 1;
    f3_pvr_stats.prepare_us = dc_us() - t0;
}

/* The 2D layer's hook (DcFrame.under): list 0 opaque, 1 punch-through,
 * 2 translucent (before the 2D prims). */
void dc_f3_list(int list)
{
    static const int lists[3] = {PVR_LIST_OP_POLY, PVR_LIST_PT_POLY, PVR_LIST_TR_POLY};
    static const unsigned passes[3] = {F3_PASS_OPAQUE, F3_PASS_CUTOUT, F3_PASS_BLEND};
    uint32_t t0 = dc_us();
    if (!prepared || list < 0 || list > 2) return;
    if (list == 0) {
        const uint8_t *fog = f3_fog_rgb(f3_last_view.dusk);
        pvr_fog_table_color(1.0f, fog[0] / 255.0f, fog[1] / 255.0f, fog[2] / 255.0f);
        bytes = 0;
        field_budget = DC2D_VBUF_SIZE + F3_PVR_VBUF - dc2d_stats.vbytes - 64u * 1024u;
        f3_pvr_stats.strips = f3_pvr_stats.headers = f3_pvr_stats.dropped = 0;
        f3_pvr_stats.emit_us = 0;
    }
    cur_list = lists[list];
    has_held = 0;
    f3_field_emit(passes[list]);
    flush_held();
    cur_list = -1;
    f3_pvr_stats.emit_us += dc_us() - t0;
    if (list == 2) {
        static unsigned frames;
        f3_field_finish();
        prepared = 0;
        f3_pvr_stats.bytes = bytes;
        if (!(frames++ & 63)) {
            pvr_stats_t ps;
            pvr_get_stats(&ps);
            dc_logf("Hoof 3D: at %d,%d tris %u clipped %u strips %u headers %u bytes %u dropped %u "
                    "prepare %u us emit %u us; pvr frame %u reg %u rnd %u vtx %u",
                    f3_last_view.x, f3_last_view.y, f3_pvr_stats.field.triangles, f3_pvr_stats.field.clipped,
                    (unsigned)f3_pvr_stats.strips, (unsigned)f3_pvr_stats.headers, (unsigned)bytes,
                    (unsigned)f3_pvr_stats.dropped, (unsigned)f3_pvr_stats.prepare_us,
                    (unsigned)f3_pvr_stats.emit_us, (unsigned)(ps.frame_last_time / 1000), (unsigned)(ps.reg_last_time / 1000),
                    (unsigned)(ps.rnd_last_time / 1000), (unsigned)ps.vtx_buffer_used);
        }
    }
}

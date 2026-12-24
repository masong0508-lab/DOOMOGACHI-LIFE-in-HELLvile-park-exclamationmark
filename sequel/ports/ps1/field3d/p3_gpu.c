/* The PS1 field on the GPU: VRAM layout, the GTE camera and the ordering
 * table.
 *
 * VRAM (1024x512 16-bit units):
 *   (0,0) and (0,240)   320x240 display/draw pages
 *   (0,480)             the game palette as an 8-bit CLUT (residents)
 *   (320..831,320..)    32 fogged 16-entry CLUTs per skin, one row each
 *   (320+64k, 0|256)    one 64x64 texture at the origin of each texture
 *                       page, so one 64x64 texture window wraps them all
 *   (320,64) 240x51     the HUD bars of the CPU frame, drawn as sprites
 * No z-buffer: each layer of the OT is sorted back to front by the GTE's
 * screen z; ground is a layer of its own, under everything standing on it. */
#include <string.h>
#include <psxgpu.h>
#include <psxgte.h>
#include <inline_c.h>
#include "p3.h"
#include "doomo/palette.h"
#include "../../../slice/slice.h"

int p3_ready, p3_view_pending;
P3View p3_last_view;
uint16_t p3_res_clut;

enum { TEX_X = 320, HUD_X = 320, HUD_Y = 64, CLUT_X = 320, CLUT_Y = 320 };

/* ---- VRAM ------------------------------------------------------------- */
static int slot_x(int s) { return TEX_X + 64 * (s % 11); }
static int slot_y(int s) { return 256 * (s / 11); }
uint16_t p3_tex_tpage(int tex)
{
    return (uint16_t)getTPage(p3_tex_8bit(tex) ? 1 : 0, 0, slot_x(tex), slot_y(tex));
}
static unsigned clut_n;
uint16_t p3_make_cluts(const uint8_t day[16][3], const uint8_t evening[16][3])
{
    static uint16_t row[32 * 16] __attribute__((aligned(4)));
    int y = CLUT_Y + (int)clut_n;
    if (y > 511) return getClut(CLUT_X, CLUT_Y);
    ++clut_n;
    for (int d = 0; d < 2; ++d) {
      const uint8_t (*rgb)[3] = d && evening ? evening : day;
      int mean[3] = {0, 0, 0}, used = 0;
      for (int i = 1; i < 16; ++i) {
          if (!(day[i][0] | day[i][1] | day[i][2])) continue;   /* a level no texel uses */
          ++used;
          for (int k = 0; k < 3; ++k) mean[k] += rgb[i][k];
      }
      for (int k = 0; k < 3; ++k) mean[k] /= used ? used : 1;
      for (int step = 0; step < 16; ++step) {
        /* Towards the haze, and first towards the skin's own mean: a far
         * texture loses its contrast as a mipmap would, so it does not
         * shimmer. */
        int f = step * 256 / 15, soft = step * 40 > 256 ? 256 : step * 40;
        uint16_t *c = &row[(d * 16 + step) * 16];
        c[0] = 0;
        for (int i = 1; i < 16; ++i) {
            int q[3];
            for (int k = 0; k < 3; ++k) {
                int v = rgb[i][k] + ((mean[k] - rgb[i][k]) * soft >> 8);
                q[k] = v + ((p3_haze_rgb[d][k] - v) * f >> 8);
            }
            int r = q[0], g = q[1], b = q[2];
            uint16_t v = (uint16_t)((r >> 3) | (g >> 3) << 5 | (b >> 3) << 10);
            c[i] = v ? v : 0x8000;   /* 0x0000 would be clear */
        }
      }
    }
    RECT r = {CLUT_X, (int16_t)y, 512, 1};
    LoadImage(&r, (const uint32_t *)row);
    DrawSync(0);
    return (uint16_t)getClut(CLUT_X, y);
}
static void upload_texture(int tex, const P3Texture *t)
{
    RECT r = {(int16_t)slot_x(tex), (int16_t)slot_y(tex), 16, 64};
    LoadImage(&r, (const uint32_t *)t->pix);
    DrawSync(0);
}
static uint8_t res_pix[2 + P3_CROWD][32*48] __attribute__((aligned(4)));
void p3_upload_resident(int slot, const uint8_t *pix)
{
    memcpy(res_pix[slot], pix, sizeof res_pix[slot]);
    RECT r = {(int16_t)slot_x(P3T_RES0 + slot), (int16_t)slot_y(P3T_RES0 + slot), 16, 48};
    if (slot >= 2) {   /* a crowd pose: two to a slot, 16 VRAM columns (32 texels) apart */
        int k = slot - 2;
        r.x = (int16_t)(slot_x(P3T_CROWD0 + k / 2) + (k % 2) * 16);
        r.y = (int16_t)slot_y(P3T_CROWD0 + k / 2);
    }
    LoadImage(&r, (const uint32_t *)res_pix[slot]);
}

/* ---- Ordering table ------------------------------------------------------ */
/* Each layer has `depth` buckets (0 = nearest, drawn last) and one state
 * entry above them, drawn first (blend mode for the layer). */
static const uint16_t layer_depth[L_LAYERS] = {8, 48, 16, 192, 64, 64, 16, 384, 48};
static const uint8_t layer_shift[L_LAYERS] = {0, 4, 4, 3, 4, 4, 4, 2, 4};
enum { FRONT = 8, OT_LEN = FRONT + 1 + 8+48+16+192+64+64+16+384+48 + L_LAYERS };
static uint16_t layer_base[L_LAYERS];
static uint32_t ot[2][OT_LEN];
/* A frame's primitives: the busiest park view measured 49,064 B and the
 * town's views at most 46,200 (PCSX-Redux, Dec 23); a full buffer drops
 * the rest of the frame, so keep a seventh spare. */
enum { PRIM_BYTES = 56 * 1024 };
static uint8_t prims[2][PRIM_BYTES] __attribute__((aligned(4)));
static uint8_t *next, *limit;
static uint32_t *cur_ot;

static inline void *alloc_prim(unsigned words)
{
    if (next + words * 4 > limit) return 0;
    uint32_t *p = (uint32_t *)next;
    next += words * 4;
    p[0] = (words - 1) << 24;
    return p;
}
static inline void add(uint32_t *slot, void *p)
{
    uint32_t *w = (uint32_t *)p;
    w[0] = (w[0] & 0xff000000u) | (*slot & 0x00ffffffu);
    *slot = (*slot & 0xff000000u) | ((uint32_t)w & 0x00ffffffu);
}
static uint32_t *state_slot(int layer) { return &cur_ot[layer_base[layer] + layer_depth[layer]]; }
static void layer_blend(int layer, int abr)
{
    uint32_t *p = alloc_prim(2);
    if (!p) return;
    p[1] = 0xe1000000u | getTPage(0, abr, TEX_X, 0) | (1u << 9);  /* dither on */
    add(state_slot(layer), p);
}

/* ---- Fog ------------------------------------------------------------------ */
static uint8_t fog_of[256];       /* by screen z / 8 */
static uint8_t fog_step[256];     /* the CLUT step (0..15) for that fog */
static void fog_range(int start, int end)
{
    for (int i = 0; i < 256; ++i) {
        int z = i * 8, f = (z - start) * 256 / (end - start);
        f = f < 0 ? 0 : f > 255 ? 255 : f;
        fog_of[i] = (uint8_t)((f * 3 + (f * f >> 8)) >> 2);
        fog_step[i] = (uint8_t)((fog_of[i] * 15 + 128) >> 8);
    }
}
static inline uint32_t rgb(int r, int g, int b) { return (uint32_t)r | (uint32_t)g << 8 | (uint32_t)b << 16; }

/* ---- Init ----------------------------------------------------------------- */
void p3_init(void)
{
    InitGeom();
    gte_SetGeomOffset(P3_CX, P3_HY);
    gte_SetGeomScreen(P3_FOCAL);
    unsigned b = FRONT + 1;
    for (int l = L_LAYERS - 1; l >= 0; --l) { layer_base[l] = (uint16_t)b; b += layer_depth[l] + 1u; }
    fog_range(P3_FOG_START, P3_FOG_END);
    /* The game palette for the residents: index 0 clear, black kept opaque. */
    static uint16_t pal[256] __attribute__((aligned(4)));
    for (int i = 0; i < 256; ++i) pal[i] = doomo_palette[i] ? doomo_palette[i] : 0x8000;
    pal[0] = 0;
    RECT r = {0, 480, 256, 1};
    LoadImage(&r, (const uint32_t *)pal);
    DrawSync(0);
    p3_res_clut = (uint16_t)getClut(0, 480);
    /* The textures are painted in the primitive buffer, idle until the
     * first frame. */
    DOOMO_STATIC_ASSERT(sizeof(P3TexWork) <= PRIM_BYTES, texture_work_fits_the_prims);
    p3_textures_build((P3TexWork *)prims[0], upload_texture);
    p3_world_build();
    p3_ready = 1;
}

/* ---- Transform and emit ----------------------------------------------------- */
/* An object's vertices go to the scratchpad when they fit, else to RAM:
 * screen xy, screen z and the fogged vertex colour. */
enum { PAD_VERTS = 80, PAD_TEX_VERTS = 128, RAM_VERTS = P3_RAM_VERTS };
static uint32_t ram_xy[RAM_VERTS], ram_z[RAM_VERTS], ram_c[RAM_VERTS];
#define PAD ((uint32_t *)0x1f800000)
static uint32_t *vxy, *vz, *vc;
static int dusk;
static P3Stats *st;

/* RGB moved towards the GTE far colour by f/4096 (DPCS). */
static inline uint32_t gte_fade(uint32_t rgb_word, int f)
{
    uint32_t out;
    __asm__ volatile ("mtc2 %1, $6\n\tmtc2 %2, $8\n\tnop\n\tnop\n\tcop2 0x0780010\n\tmfc2 %0, $22\n\tnop"
                      : "=r"(out) : "r"(rgb_word), "r"(f));
    return out & 0xffffffu;
}

static __attribute__((noinline)) void transform(const P3Vtx *v, unsigned n, int layer)
{
    unsigned i = 0;
    for (; i + 2 < n; i += 3) {
        gte_ldv3(&v[i], &v[i+1], &v[i+2]);
        gte_rtpt();
        gte_stsxy3(&vxy[i], &vxy[i+1], &vxy[i+2]);
        gte_stsz3(&vz[i], &vz[i+1], &vz[i+2]);
    }
    for (; i < n; ++i) {
        gte_ldv0(&v[i]);
        gte_rtps();
        gte_stsxy(&vxy[i]);
        gte_stsz(&vz[i]);
    }
    /* Fog: textured surfaces take a fogged CLUT step per polygon; raw
     * layers fade to the fog colour (water) or to nothing (shadows and
     * glows, which blend) per vertex. */
    if (layer == L_WATER || layer == L_UNDER) gte_SetFarColor(p3_haze_now[0], p3_haze_now[1], p3_haze_now[2]);
    else if (layer == L_SHADOW || layer == L_POOL || layer == L_GLOW) gte_SetFarColor(0, 0, 0);
    else return;
    const uint32_t *col = layer == L_WATER || layer == L_UNDER ? p3_col_now : p3_col[dusk];
    for (i = 0; i < n; ++i) {
        uint32_t c = col[v[i].col];
        unsigned z = vz[i] >> 3;
        int f = fog_of[z > 255 ? 255 : z];
        vc[i] = f ? gte_fade(c, f << 4) : c;
    }
}

#define SX(w) ((int)(int16_t)(w))
#define SY(w) ((int)(int16_t)((w) >> 16))

/* Ground that passes under a low lens is cut at the near plane and projected
 * here (the GTE cannot, see draw_textured; it left a bare strip along the
 * bottom of the low view).
 * A few polygons a frame at most: plain integer clipping in the world. */
static __attribute__((noinline)) void clip_poly(const P3Poly *p, uint32_t *lot)
{
    enum { CUT = 34 };
    typedef struct { P3Vtx v; int d, uv[2]; uint32_t c; } Cv;
    Cv in[4], out[6];
    const P3Cam *cam = &p3_cam;
    int n = p->flags & P3F_QUAD ? 4 : 3, m = 0, any = 0;
    for (int i = 0; i < n; ++i) {
        const P3Vtx *v = &p3_vtx[p->v[i]];
        in[i].v = *v;
        in[i].d = ((v->x - cam->x) * cam->rd[0] + (v->y - cam->y) * cam->rd[1] + (v->z - cam->z) * cam->rd[2]) >> 12;
        in[i].uv[0] = p->uv[i][0]; in[i].uv[1] = p->uv[i][1];
        in[i].c = p3_col_now[v->col];
        if (in[i].d > CUT) any = 1;
    }
    if (!any) return;
    for (int i = 0; i < n; ++i) {
        const Cv *a = &in[i], *b = &in[i + 1 == n ? 0 : i + 1];
        if (a->d >= CUT) out[m++] = *a;
        if ((a->d >= CUT) != (b->d >= CUT)) {
            int t = (CUT - a->d) * 256 / (b->d - a->d);
            Cv *o = &out[m++];
            o->d = CUT;
            o->v.x = (int16_t)(a->v.x + ((b->v.x - a->v.x) * t >> 8));
            o->v.y = (int16_t)(a->v.y + ((b->v.y - a->v.y) * t >> 8));
            o->v.z = (int16_t)(a->v.z + ((b->v.z - a->v.z) * t >> 8));
            for (int k = 0; k < 2; ++k) o->uv[k] = a->uv[k] + ((b->uv[k] - a->uv[k]) * t >> 8);
            o->c = 0;
            for (int s = 0; s < 24; s += 8) {
                int ca = (int)(a->c >> s & 255u), cb = (int)(b->c >> s & 255u);
                o->c |= (uint32_t)(ca + ((cb - ca) * t >> 8)) << s;
            }
        }
    }
    uint32_t xy[6];
    int left = 0, right = 0, low = 0;
    for (int i = 0; i < m; ++i) {
        int dx = out[i].v.x - cam->x, dy = out[i].v.y - cam->y, dz = out[i].v.z - cam->z, d = out[i].d;
        int x = P3_CX + ((dx * cam->rx[0] + dy * cam->rx[1] + dz * cam->rx[2]) >> 12) * P3_FOCAL / d;
        int y = P3_HY + ((dx * cam->ry[0] + dy * cam->ry[1] + dz * cam->ry[2]) >> 12) * P3_FOCAL / d;
        if (x < -340 || x > 660 || y < -200 || y > 300) {   /* over the GPU's reach: pulled in, off the screen */
            x = x < -340 ? -340 : x > 660 ? 660 : x;
            y = y < -200 ? -200 : y > 300 ? 300 : y;
        }
        left += x < 0; right += x >= P3_W; low += y >= P3_BOTTOM;
        xy[i] = (uint32_t)(x & 0xffff) | (uint32_t)(y & 0xffff) << 16;
    }
    if (left == m || right == m || low == m) return;
    const P3Skin *s = &p3_skin[p->skin];
    unsigned clut = s->clut + (unsigned)dusk * 16;
    for (int i = 1; i + 1 < m; ++i) {
        const int k[3] = {0, i, i + 1};
        uint32_t *w = alloc_prim(10);
        if (!w) return;
        for (int j = 0; j < 3; ++j) {
            const Cv *q = &out[k[j]];
            w[1 + j * 3] = q->c | (j ? 0 : 0x34u << 24);
            w[2 + j * 3] = xy[k[j]];
            w[3 + j * 3] = (uint32_t)(q->uv[0] & 255) | (uint32_t)(q->uv[1] & 255) << 8 |
                           (j == 0 ? clut << 16 : j == 1 ? (uint32_t)s->tpage << 16 : 0);
        }
        add(lot, w);
        st->polys++;
    }
}

/* The skins as the textured loop wants them: the CLUT base for this
 * frame's day or dusk set and the texture page, both shifted into place;
 * bit 0 of the page word marks an 8-bit texture (no fog steps). */
static uint32_t skin_word[P3_SKINS][2];
static void skin_words(void)
{
    static unsigned have;
    static int have_dusk = -1;
    if (have == p3_skin_n && have_dusk == dusk) return;
    have = p3_skin_n; have_dusk = dusk;
    for (unsigned i = 0; i < p3_skin_n; ++i) {
        const P3Skin *k = &p3_skin[i];
        int wide = p3_tex_8bit(k->tex);
        skin_word[i][0] = ((uint32_t)k->clut + (wide ? 0u : (unsigned)dusk * 16u)) << 16;
        skin_word[i][1] = (uint32_t)k->tpage << 16 | (unsigned)wide;
    }
}

/* Textured polygons (Dec 24: rewritten for fewer steps a polygon; it is
 * half the CPU of a full view). The back-face test comes before the
 * screen's edges, the primitive pointer and counters stay in registers,
 * and an object wholly beyond NEAR_SAFE (far) needs neither the near test
 * nor the GPU's size limits. Two copies, so each loop stays small. */
enum { NEAR_SAFE = 200 };
static inline __attribute__((always_inline)) void draw_textured(const P3Object *o, unsigned v0, unsigned first,
                                                                unsigned last, const int far)
{
    const int layer = o->layer, shift = layer_shift[layer], depth = layer_depth[layer];
    uint32_t *lot = cur_ot + layer_base[layer];
    const uint32_t *xy = vxy - v0, *zs = vz - v0, *col = p3_col_now;
    const P3Vtx *vt = p3_vtx;
    const int cut = !far && !p3_cam.axis && !o->spin && (layer == L_GROUND || layer == L_FLAT);
    const int near_z = cut ? P3_FOCAL / 2 + 1 : P3_NEAR;
    const uint32_t *pw = (const uint32_t *)&p3_poly[first], *end = (const uint32_t *)&p3_poly[last];
    uint32_t *w = (uint32_t *)(void *)next;
    unsigned back = 0, drawn = 0;
    if (next + (last - first) * 52u > limit) return;   /* the most these can take */
    for (; pw != end; pw += 5) {
        const uint32_t v01 = pw[0], v23 = pw[1], sf = pw[4];
        const unsigned a = v01 & 0xffffu, b = v01 >> 16, c = v23 & 0xffffu, d = v23 >> 16;
        const uint32_t wa = xy[a], wb = xy[b], wc = xy[c];
        const int ax = SX(wa), ay = SY(wa), bx = SX(wb), by = SY(wb), cx = SX(wc), cy = SY(wc);
        if (far && !(sf & (unsigned)P3F_TWO << 8) && (bx - ax) * (cy - ay) - (cx - ax) * (by - ay) <= 0) { ++back; continue; }
        const int za = (int)zs[a], zb = (int)zs[b], zc = (int)zs[c], zd = (int)zs[d];
        if (!far) {
            if (za < near_z || zb < near_z || zc < near_z || zd < near_z) {
                if (cut) { next = (uint8_t *)w; clip_poly((const P3Poly *)pw, lot); w = (uint32_t *)(void *)next; }
                continue;
            }
            if (!(sf & (unsigned)P3F_TWO << 8) && (bx - ax) * (cy - ay) - (cx - ax) * (by - ay) <= 0) { ++back; continue; }
        }
        const uint32_t wd = xy[d];
        const int dx = SX(wd), dy = SY(wd);
        if (ax < 0 && bx < 0 && cx < 0 && dx < 0) continue;
        if (ax >= P3_W && bx >= P3_W && cx >= P3_W && dx >= P3_W) continue;
        if (ay < P3_TOP && by < P3_TOP && cy < P3_TOP && dy < P3_TOP) continue;
        if (ay >= P3_BOTTOM && by >= P3_BOTTOM && cy >= P3_BOTTOM && dy >= P3_BOTTOM) continue;
        if (!far && ((unsigned)(ax - bx + 1000) > 2000 || (unsigned)(ax - cx + 1000) > 2000 ||
                     (unsigned)(ay - by + 480) > 960 || (unsigned)(ay - cy + 480) > 960)) continue;
        const uint32_t quad = sf & (unsigned)P3F_QUAD << 8;
        int otz = (za + zb + zc + (quad ? zd : zc)) >> 2;
        if (sf & (unsigned)P3F_NEAR << 8) otz -= 6;
        int k = otz >> shift;
        uint32_t *slot = lot + (k < 0 ? 0 : k >= depth ? depth - 1 : k);
        const uint32_t *skin = skin_word[sf & 255u];
        uint32_t clut = skin[0], page = skin[1];
        if (page & 1u) page &= ~1u;
        else { unsigned fz = (unsigned)otz >> 3; clut += (uint32_t)fog_step[fz > 255 ? 255 : fz] << 16; }
        const uint32_t uv01 = pw[2], uv23 = pw[3], tag = *slot;
        *slot = (uint32_t)w & 0xffffffu;
        w[2] = wa; w[3] = (uv01 & 0xffffu) | clut;
        w[4] = col[vt[b].col]; w[5] = wb; w[6] = (uv01 >> 16) | page;
        if (quad) {
            w[0] = tag | 12u << 24;
            w[1] = col[vt[a].col] | 0x3cu << 24;
            w[7] = col[vt[d].col]; w[8] = wd; w[9] = uv23 >> 16;
            w[10] = col[vt[c].col]; w[11] = wc; w[12] = uv23 & 0xffffu;
            w += 13;
        } else {
            w[0] = tag | 9u << 24;
            w[1] = col[vt[a].col] | 0x34u << 24;
            w[7] = col[vt[c].col]; w[8] = wc; w[9] = uv23 & 0xffffu;
            w += 10;
        }
        ++drawn;
    }
    next = (uint8_t *)w;
    st->polys += drawn; st->culled_back += back;
}
static __attribute__((noinline)) void draw_near(const P3Object *o, unsigned v0, unsigned first, unsigned last)
{
    draw_textured(o, v0, first, last, 0);
}
static __attribute__((noinline)) void draw_far(const P3Object *o, unsigned v0, unsigned first, unsigned last)
{
    draw_textured(o, v0, first, last, 1);
}

/* Untextured polygons: water, shadows, light pools and glows. */
static __attribute__((noinline)) void draw_raw(const P3Object *o, unsigned v0, unsigned first, unsigned last)
{
    const int layer = o->layer, shift = layer_shift[layer], depth = layer_depth[layer];
    uint32_t *lot = cur_ot + layer_base[layer];
    const uint32_t semi = layer != L_UNDER ? 2u << 24 : 0;
    const uint32_t *xy = vxy - v0, *zs = vz - v0, *cs = vc - v0;
    for (unsigned pi = first; pi < last; ++pi) {
        const P3Poly *p = &p3_poly[pi];
        const int quad = p->flags & P3F_QUAD;
        unsigned a = p->v[0], b = p->v[1], c = p->v[2], d = p->v[3];
        int za = (int)zs[a], zb = (int)zs[b], zc = (int)zs[c], zd = (int)zs[d];
        if (za < P3_NEAR || zb < P3_NEAR || zc < P3_NEAR || zd < P3_NEAR) continue;
        uint32_t wa = xy[a], wb = xy[b], wc = xy[c], wd = xy[d];
        int ax = SX(wa), ay = SY(wa), bx = SX(wb), by = SY(wb), cx = SX(wc), cy = SY(wc), dx = SX(wd), dy = SY(wd);
        if (ax < 0 && bx < 0 && cx < 0 && dx < 0) continue;
        if (ax >= P3_W && bx >= P3_W && cx >= P3_W && dx >= P3_W) continue;
        if (ay < P3_TOP && by < P3_TOP && cy < P3_TOP && dy < P3_TOP) continue;
        if (ay >= P3_BOTTOM && by >= P3_BOTTOM && cy >= P3_BOTTOM && dy >= P3_BOTTOM) continue;
        if (!(p->flags & P3F_TWO) && (bx - ax) * (cy - ay) - (cx - ax) * (by - ay) <= 0) { st->culled_back++; continue; }
        if ((unsigned)(ax - bx + 1000) > 2000 || (unsigned)(ax - cx + 1000) > 2000 ||
            (unsigned)(ay - by + 480) > 960 || (unsigned)(ay - cy + 480) > 960) continue;
        int otz = quad ? (za + zb + zc + zd) >> 2 : (za + zb + zc + zc) >> 2, k = otz >> shift;
        uint32_t *slot = lot + (k < 0 ? 0 : k >= depth ? depth - 1 : k);
        uint32_t *w = alloc_prim(quad ? 9 : 7);
        if (!w) return;
        w[1] = cs[a] | semi | (quad ? 0x38u : 0x30u) << 24; w[2] = wa; w[3] = cs[b]; w[4] = wb;
        if (quad) { w[5] = cs[d]; w[6] = wd; w[7] = cs[c]; w[8] = wc; }
        else { w[5] = cs[c]; w[6] = wc; }
        add(slot, w);
        st->polys++;
    }
}

/* ---- Sky ------------------------------------------------------------------- */
static void g4(uint32_t *slot, int x0, int y0, int x1, int y1, uint32_t top, uint32_t bottom, int semi)
{
    uint32_t *w = alloc_prim(9);
    if (!w) return;
    w[1] = top | (semi ? 0x3au : 0x38u) << 24; w[2] = (uint32_t)(x0 & 0xffff) | (uint32_t)y0 << 16;
    w[3] = top; w[4] = (uint32_t)(x1 & 0xffff) | (uint32_t)y0 << 16;
    w[5] = bottom; w[6] = (uint32_t)(x0 & 0xffff) | (uint32_t)y1 << 16;
    w[7] = bottom; w[8] = (uint32_t)(x1 & 0xffff) | (uint32_t)y1 << 16;
    add(slot, w);
}
static void fan2d(uint32_t *slot, int cx, int cy, int rx, int ry, uint32_t centre, int segs)
{
    static const int8_t cs[13][2] = {{127,0},{110,63},{63,110},{0,127},{-63,110},{-110,63},{-127,0},
                                     {-110,-63},{-63,-110},{0,-127},{63,-110},{110,-63},{127,0}};
    (void)segs;
    /* The rim once (shifts, not 48 divisions a fan), then the 12 slices. */
    uint32_t rim[13];
    for (int i = 0; i < 13; ++i) {
        int x = cx + ((cs[i][0] * rx + 64) >> 7), y = cy + ((cs[i][1] * ry + 64) >> 7);
        rim[i] = (uint32_t)(x & 0xffff) | (uint32_t)(y & 0xffff) << 16;
    }
    uint32_t mid = (uint32_t)(cx & 0xffff) | (uint32_t)(cy & 0xffff) << 16;
    for (int i = 0; i < 12; ++i) {
        uint32_t *w = alloc_prim(7);
        if (!w) return;
        w[1] = centre | 0x32u << 24; w[2] = mid;
        w[3] = 0; w[4] = rim[i];
        w[5] = 0; w[6] = rim[i + 1];
        add(slot, w);
    }
}
/* A heap of cloud: a half fan over a flat base, bright along the base. */
static void cloud2d(uint32_t *slot, int cx, int cy, int rx, int ry, uint32_t centre)
{
    static const int8_t cs[7][2] = {{127,0},{104,62},{58,108},{0,120},{-52,112},{-108,60},{-127,0}};
    uint32_t last = 0, mid = (uint32_t)(cx & 0xffff) | (uint32_t)(cy & 0xffff) << 16;
    for (int i = 0; i < 7; ++i) {
        int x = cx + (cs[i][0] * rx >> 7), y = cy - (cs[i][1] * ry >> 7);
        uint32_t at = (uint32_t)(x & 0xffff) | (uint32_t)(y & 0xffff) << 16;
        if (i) {
            uint32_t *w = alloc_prim(7);
            if (!w) return;
            w[1] = centre | 0x32u << 24; w[2] = mid;
            w[3] = 0; w[4] = last;
            w[5] = 0; w[6] = at;
            add(slot, w);
        }
        last = at;
    }
    /* the base's soft underside */
    uint32_t under = (uint32_t)(cx & 0xffff) | (uint32_t)((cy + 3) & 0xffff) << 16;
    for (int i = 0; i < 2; ++i) {
        uint32_t *w = alloc_prim(7);
        if (!w) return;
        w[1] = centre | 0x32u << 24; w[2] = mid;
        w[3] = 0; w[4] = (uint32_t)((cx + (i ? rx : -rx)) & 0xffff) | (uint32_t)(cy & 0xffff) << 16;
        w[5] = 0; w[6] = under;
        add(slot, w);
    }
}
/* Rain: short additive streaks over the whole field. */
static void rain(int cam_x)
{
    if (p3_last_view.plain || hoof_life_weather() != HOOF_WEATHER_RAIN) return;
    uint32_t c = dusk ? rgb(44, 50, 74) : rgb(64, 72, 84);
    for (unsigned i = 0; i < 44; ++i) {
        uint32_t seed = i * 2654435761u;
        int fast = 9 + (int)(i & 3u) * 2, len = 8 + (int)(i & 3u) * 3;
        int x = (int)(((seed >> 7) - (unsigned)cam_x / 2u) % 336u), y = P3_TOP + (int)(((seed >> 17) + hoof_life_tick * (unsigned)fast) % 180u);
        uint32_t *w = alloc_prim(4);
        if (!w) return;
        w[1] = c | 0x42u << 24;
        w[2] = (uint32_t)(x & 0xffff) | (uint32_t)y << 16;
        w[3] = (uint32_t)((x - 2) & 0xffff) | (uint32_t)(y + len) << 16;
        add(cur_ot + layer_base[L_GLOW], w);
    }
}
static int sinb(int a) /* a in 1/256 turns -> -127..127 */
{
    static const int8_t q[17] = {0,12,25,37,49,60,71,81,90,98,106,112,117,122,125,126,127};
    a &= 255;
    int i = (a & 63) >> 2, v = (a & 64) ? q[16 - i] : q[i];
    return a & 128 ? -v : v;
}
static __attribute__((noinline)) void sky(const P3View *v, int cam_x)
{
    /* hz: the horizon (P3_HY on the chase camera, moved by pitch); turn:
     * the yaw in pixels, 1024 a turn, so the hills (whole waves in 1024)
     * and the clouds (940 a turn, two wraps) go round without a seam. */
    const int hz = p3_cam.horizon, turn = p3_cam.turn;
    /* The hour's colours (p3_daylight). */
    const uint8_t *top = p3_sky_rgb[0], *mid = p3_sky_rgb[1], *fog = p3_sky_rgb[2];
    const int minute = v->plain ? (dusk ? 1150 : 720) : hoof_life_minute();
    const int light = v->plain ? (dusk ? HOOF_LIGHT_DUSK : HOOF_LIGHT_DAY) : hoof_life_light();
    const int weather = v->plain ? HOOF_WEATHER_CLEAR : hoof_life_weather();
    const int overcast = weather == HOOF_WEATHER_RAIN || weather == HOOF_WEATHER_FOG;
    {   /* the day's weather sets how far one sees */
        static int fogged = -1;
        static const int16_t reach[4][2] = {{P3_FOG_START, P3_FOG_END}, {170, 760}, {90, 560}, {P3_FOG_START, P3_FOG_END}};
        if (weather != fogged) { fogged = weather; fog_range(reach[weather][0], reach[weather][1]); }
    }
    uint32_t *base = cur_ot + layer_base[L_SKY];
    uint32_t t = rgb(top[0], top[1], top[2]), m = rgb(mid[0], mid[1], mid[2]);
    uint32_t f = rgb(fog[0], fog[1], fog[2]);
    /* Drawn first: the texture window (64x64 repeat at each page origin). */
    uint32_t *tw = alloc_prim(3);
    if (tw) { tw[1] = 0xe2000000u | 24u | 24u << 5; tw[2] = 0xe1000000u | getTPage(0, 1, TEX_X, 0) | (1u << 9); add(base + 7, tw); }
    int h1 = hz - 17 < P3_TOP ? P3_TOP : hz - 17 > P3_BOTTOM ? P3_BOTTOM : hz - 17;
    int h2 = hz + 1 < h1 ? h1 : hz + 1 > P3_BOTTOM ? P3_BOTTOM : hz + 1;
    if (h1 > P3_TOP) g4(base + 6, 0, P3_TOP, P3_W, h1, t, m, 0);
    if (h2 > h1) g4(base + 6, 0, h1, P3_W, h2, m, f, 0);
    if (P3_BOTTOM > h2) g4(base + 6, 0, h2, P3_W, P3_BOTTOM, f, f, 0);
    /* The sun by the clock (from the right at 6:00 to the left at 20:00,
     * highest at 13:00), or a small pale moon and stars: a wide faint halo
     * and a bright disc. Clouds are flat-bottomed heaps lit by the sky's
     * middle colour. All additive; none under rain cloud or mist. */
    if (!overcast) {
        int night = light == HOOF_LIGHT_NIGHT;
        int since = minute < 360 ? 0 : minute > 1200 ? 840 : minute - 360, arc = (since - 420) * (since - 420) / 3400;
        int sx = (night ? 90 + ((minute + 240) % 720) / 4 : 306 - since * 31 / 100) - cam_x / 40 - turn * 490 / 512;
        int sy = night ? hz - 36 : hz - 8 - (52 - arc) * 34 / 52, r = night ? 5 : 7;
        if (sx > -40 && sx < P3_W + 40 && sy > P3_TOP - 30) {
            int low = arc > 24;
            fan2d(base + 5, sx, sy, night ? 16 : low ? 40 : 28, night ? 16 : low ? 30 : 28,
                  night ? rgb(34, 38, 60) : low ? rgb(120, 66, 30) : rgb(70, 66, 44), 12);
            for (int k = 0; k < 2; ++k)   /* twice: a solid disc with a soft edge */
                fan2d(base + 5, sx, sy, r + 2 - k * 2, r + 2 - k * 2, night ? rgb(150, 156, 180) : rgb(255, 230, 170), 12);
        }
        if (light >= HOOF_LIGHT_DUSK)
            for (int i = 0; i < 14; ++i) {
                if (((v->clock >> 4) + (unsigned)i) % 9u == 0) continue;   /* twinkle */
                int x = (int)((unsigned)(i * 83 - cam_x / 40 - turn * 490 / 512) % 340u), y = P3_TOP + 2 + (i * 37 % 34);
                uint32_t *w = alloc_prim(3);
                if (!w) return;
                int s = night ? 200 : 110;
                w[1] = rgb(s, s, s) | 0x6au << 24; w[2] = (uint32_t)x | (uint32_t)y << 16;
                add(base + 5, w);
            }
        uint32_t puff = rgb(mid[0] >> 2, mid[1] >> 2, mid[2] >> 2);
        for (int i = 0; i < 5; ++i) {
            int w = 44 + (i * 53 % 45), h = 9 + (i * 5 & 7);
            int x = (int)(((unsigned)(i * 211) + v->clock * (1u + (unsigned)i % 3) * (weather == HOOF_WEATHER_WIND ? 3u : 1u) / 16u
                           - (unsigned)(cam_x / (10 + i * 3)) - (unsigned)(turn * 940 / 1024)) % (P3_W + 150)) - 75;
            int y = P3_TOP + 14 + (i * 37 % 24) + hz - P3_HY;
            if (y >= hz - 4 || x + w < 0 || x > P3_W) continue;
            cloud2d(base + 4, x + w / 2, y, w / 2, h, puff);
            cloud2d(base + 4, x + w / 3, y, w / 4, h + 4, puff);
        }
    }
    /* Two ranges of hills, far and near, with parallax. */
    for (int layer = 0; layer < 2; ++layer) {
        int shift = cam_x / (layer ? 9 : 22) + turn;
        int hc[3], lc[3];
        for (int k = 0; k < 3; ++k) {
            /* the hills darken with the horizon behind them */
            int far_col = (layer ? 122 : 152) * (fog[0] + fog[1] + fog[2]) / 640;
            hc[k] = (fog[k] * (layer ? 3 : 5) + (k == 1 ? far_col + 20 : far_col) * (layer ? 5 : 3)) / 8;
            lc[k] = (fog[k] * 6 + hc[k] * 2) / 8;
        }
        uint32_t hcol = rgb(hc[0], hc[1], hc[2]), lcol = rgb(lc[0], lc[1], lc[2]);
        int base_y = hz + 2;
        /* Dec 24: each edge's height once, with shifts (was six divisions
         * per strip edge, twice). */
        int amp = layer ? 5 : 8, lift = layer ? 9 : 15;
        int w0 = -8 + shift;
        int h1 = lift + ((amp * sinb(layer ? w0 >> 1 : w0 >> 2)) >> 7) + ((3 * sinb(w0 + (w0 >> 2) + layer * 40)) >> 7);
        for (int x = -8; x < P3_W + 8; x += 8) {
            int h0 = h1, w1 = x + 8 + shift;
            h1 = lift + ((amp * sinb(layer ? w1 >> 1 : w1 >> 2)) >> 7) + ((3 * sinb(w1 + (w1 >> 2) + layer * 40)) >> 7);
            uint32_t *w = alloc_prim(9);
            if (!w) return;
            w[1] = hcol | 0x38u << 24; w[2] = (uint32_t)(x & 0xffff) | (uint32_t)(base_y - h0) << 16;
            w[3] = hcol; w[4] = (uint32_t)((x + 8) & 0xffff) | (uint32_t)(base_y - h1) << 16;
            w[5] = lcol; w[6] = (uint32_t)(x & 0xffff) | (uint32_t)base_y << 16;
            w[7] = lcol; w[8] = (uint32_t)((x + 8) & 0xffff) | (uint32_t)base_y << 16;
            add(base + 3 - layer, w);
        }
    }
    /* Sun and clouds blend additively. */
    uint32_t *sm = alloc_prim(2);
    if (sm) { sm[1] = 0xe1000000u | getTPage(0, 1, TEX_X, 0) | (1u << 9); add(base + 5, sm); }
}

/* ---- HUD ---------------------------------------------------------------------- */
static void hud_bars(const uint16_t *hud)
{
    /* The top bar goes up as 16 rows: a transfer whose word count is not a
     * multiple of 16 makes the SDK print a warning through the BIOS TTY
     * every frame (about a fifth of the frame's CPU, Dec 24); the bottom
     * bar, loaded after it, overwrites the extra row. */
    RECT top = {HUD_X, HUD_Y, 240, 16}, bottom = {HUD_X, HUD_Y + 15, 240, 36};
    LoadImage(&top, (const uint32_t *)hud);
    LoadImage(&bottom, (const uint32_t *)(hud + 124 * 240));
    uint16_t ink = hud[0];
    uint32_t ic = rgb((ink & 31) << 3, ((ink >> 5) & 31) << 3, ((ink >> 10) & 31) << 3);
    /* Added in reverse: state, ink strips, then the two sprites on top. */
    uint32_t *s;
    if ((s = alloc_prim(5))) {   /* SPRT 240x36: bottom bar */
        s[1] = 0x808080u | 0x65u << 24; s[2] = (uint32_t)P3_HUD_LEFT | (uint32_t)P3_BOTTOM << 16;
        s[3] = (uint32_t)(HUD_Y + 15) << 8; s[4] = 240u | 36u << 16;
        add(&cur_ot[0], s);
    }
    if ((s = alloc_prim(5))) {   /* SPRT 240x15: top bar */
        s[1] = 0x808080u | 0x65u << 24; s[2] = (uint32_t)P3_HUD_LEFT | (uint32_t)P3_HUD_TOP_Y << 16;
        s[3] = 0u | (uint32_t)HUD_Y << 8; s[4] = 240u | 15u << 16;
        add(&cur_ot[0], s);
    }
    if ((s = alloc_prim(4))) {   /* ink under the bottom bar */
        s[1] = ic | 0x60u << 24; s[2] = (uint32_t)P3_BOTTOM << 16; s[3] = (uint32_t)P3_W | (uint32_t)(P3_H - P3_BOTTOM) << 16;
        add(&cur_ot[1], s);
    }
    if ((s = alloc_prim(4))) {   /* ink under the top bar */
        s[1] = ic | 0x60u << 24; s[2] = 0; s[3] = (uint32_t)P3_W | (uint32_t)P3_TOP << 16;
        add(&cur_ot[1], s);
    }
    if ((s = alloc_prim(3))) {   /* no texture window; the 16-bit page holding the bars */
        s[1] = 0xe2000000u;
        s[2] = 0xe1000000u | getTPage(2, 0, HUD_X, 0);
        add(&cur_ot[2], s);
    }
}

/* ---- Camera ------------------------------------------------------------------- */
/* The lens (park_camera.h), as the shared field3d one: yaw, tilt and zoom
 * 0 are the chase camera (196 behind, 102 up, 64 right). An orbit turns
 * it about the walker; tilt raises it to 55 degrees (1.15x as far) or
 * lowers it to 14 degrees (0.8x as far); zoom scales the arm 0.65x-1.5x.
 * The lens pitches with the elevation (4096 = a turn) and stays 16 units
 * over the ground under it. */
static void camera(const P3View *v)
{
    P3Cam *c = &p3_cam;
    int gz = hoof_slice_ground(v->x, v->y);
    c->axis = !v->yaw && !v->tilt && !v->zoom;
    if (c->axis) {
        *c = (P3Cam){v->x + P3_SHOULDER, v->y + P3_ARM, gz + P3_CAM_H, 1, P3_ARM, P3_HY, 0,
                     {4096, 0, 0}, {0, 0, -4096}, {0, -4096, 0}, 0, -4096};
        return;
    }
    /* The low end stops at 14 degrees and 0.8x: the GPU field has no
     * near clipping (a face crossing the near plane is dropped), so a
     * lens nearer the lawn would open holes in the ground under it. */
    enum { E0 = 313, E_LOW = 160, E_HIGH = 626, DIST0 = 221 };
    int t = v->tilt, z = v->zoom;
    int elev = t >= 0 ? E0 + t * (E_HIGH - E0) / 256 : E0 + t * (E0 - E_LOW) / 256;
    int dist = DIST0 * (t >= 0 ? 256 + 38 * t / 256 : 256 + 51 * t / 256) / 256;
    dist = dist * (z >= 0 ? 256 + 128 * z / 256 : 256 + 90 * z / 256) / 256;
    int yaw = v->yaw & 4095, sy = isin(yaw), cy = icos(yaw);
    int arm = dist * icos(elev) >> 12, h = dist * isin(elev) >> 12;
    c->axis = 0;
    c->arm = arm;
    c->fx = sy; c->fy = -cy;
    c->x = v->x - (sy * arm >> 12) + (cy * P3_SHOULDER >> 12);
    c->y = v->y + (cy * arm >> 12) + (sy * P3_SHOULDER >> 12);
    c->z = gz + h;
    int under = hoof_slice_ground(c->x, c->y) + 16;
    if (c->z < under) c->z = under;
    int pitch = elev - E0, sp = isin(pitch), cp = icos(pitch);
    c->rx[0] = cy; c->rx[1] = sy; c->rx[2] = 0;
    c->ry[0] = -sp * sy >> 12; c->ry[1] = sp * cy >> 12; c->ry[2] = -cp;
    c->rd[0] = cp * sy >> 12; c->rd[1] = -cp * cy >> 12; c->rd[2] = -sp;
    c->horizon = P3_HY - P3_FOCAL * sp / cp;
    c->turn = (yaw >= 2048 ? yaw - 4096 : yaw) / 4;   /* 1024 a turn */
}
/* m = a * b (4096 = 1). */
static void mat_mul(int16_t m[3][3], const int a[3][3], const int b[3][3])
{
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j)
        m[i][j] = (int16_t)((a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j]) >> 12);
}

/* ---- Frame -------------------------------------------------------------------- */
uint32_t *p3_build(int page, const uint16_t *hud, P3Stats *stats)
{
    static P3Stats scratch;
    st = stats ? stats : &scratch;
    memset(st, 0, sizeof *st);
    {
        static int last_vbl;
        int now = VSync(-1);
        p3_last_slow = now - last_vbl > 2;
        last_vbl = now;
    }
    const P3View *v = &p3_last_view;
    dusk = v->dusk ? 1 : 0;
    camera(v);
    const P3Cam *cam = &p3_cam;
    int cam_x = cam->x, cam_y = cam->y, cam_z = cam->z;
    p3_world_frame(v, cam_x, cam_y, cam_z);
    cur_ot = ot[page];
    ClearOTagR(cur_ot, OT_LEN);
    next = prims[page]; limit = prims[page] + PRIM_BYTES;
    MATRIX m = {{{4096, 0, 0}, {0, 0, -4096}, {0, -4096, 0}}, {-cam_x, cam_z, cam_y}};
    const int rot[3][3] = {{cam->rx[0], cam->rx[1], cam->rx[2]}, {cam->ry[0], cam->ry[1], cam->ry[2]},
                           {cam->rd[0], cam->rd[1], cam->rd[2]}};
    if (!cam->axis) {
        for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) m.m[i][j] = (int16_t)rot[i][j];
        m.t[0] = m.t[1] = m.t[2] = 0;
    }
    gte_SetRotMatrix(&m);
    gte_SetTransMatrix(&m);
    skin_words();
    sky(v, cam_x);
    layer_blend(L_WATER, 0);
    layer_blend(L_SHADOW, 2);
    layer_blend(L_POOL, 1);
    layer_blend(L_GLOW, 1);
    layer_blend(L_UNDER, 0);
    layer_blend(L_GROUND, 0);
    unsigned verts = 0;
    for (unsigned q = 0; q < p3_vis_n; ++q) {
        const P3Object *o = &p3_obj[p3_vis[q]];
        if (!o->pn) continue;
        /* The ground distance to the nearest corner of the object's box. */
        int ahead = cam->axis ? cam_y - o->y1 :
            ((cam->fx > 0 ? o->x0 : o->x1) - cam_x) * cam->fx + ((cam->fy > 0 ? o->y0 : o->y1) - cam_y) * cam->fy >> 12;
        int lod = o->coarse && ahead > o->coarse * 8;
        unsigned v0 = lod ? o->v0 + o->vn - 4u : o->v0, vn = lod ? 4u : o->coarse ? o->vn - 4u : o->vn;
        if (vn > RAM_VERTS) continue;
        /* The scratchpad (1 KB) holds the screen xy and z of up to 128
         * vertices, or 80 with the colour a raw (untextured) layer needs. */
        int raw_layer = o->layer == L_WATER || o->layer == L_SHADOW || o->layer == L_POOL ||
                        o->layer == L_GLOW || o->layer == L_UNDER;
        if (!raw_layer && vn <= PAD_TEX_VERTS) { vxy = PAD; vz = PAD + PAD_TEX_VERTS; vc = ram_c; }
        else if (vn <= PAD_VERTS) { vxy = PAD; vz = PAD + PAD_VERTS; vc = PAD + 2 * PAD_VERTS; }
        else { vxy = ram_xy; vz = ram_z; vc = ram_c; }
        if (cam->axis) { m.t[0] = o->ox - cam_x; m.t[1] = cam_z - o->oz; m.t[2] = cam_y - o->oy; }
        else {
            int dx = o->ox - cam_x, dy = o->oy - cam_y, dz = o->oz - cam_z;
            for (int k = 0; k < 3; ++k) m.t[k] = (rot[k][0] * dx + rot[k][1] * dy + rot[k][2] * dz) >> 12;
        }
        gte_SetTransMatrix(&m);
        if (o->spin && !cam->axis) {
            /* A turned lens times the object's own turn: the wheel about
             * world y, or a card about z to face the lens. */
            int a = o->spin == 2 ? -p3_wheel_angle : p3_wheel_angle, c = icos(a), sn = isin(a);
            int yaw = p3_last_view.yaw & 4095, cy = icos(yaw), sy = isin(yaw);
            const int wheel[3][3] = {{c, 0, -sn}, {0, 4096, 0}, {sn, 0, c}};
            const int face[3][3] = {{cy, -sy, 0}, {sy, cy, 0}, {0, 0, 4096}};
            MATRIX r = {{{0}}, {0, 0, 0}};
            mat_mul(r.m, rot, o->spin == 3 ? face : wheel);
            gte_SetRotMatrix(&r);
        } else if (o->spin == 1 || o->spin == 2) {
            /* Camera times a turn about y: x' = cx - sz, z' = sx + cz. */
            int a = o->spin == 2 ? -p3_wheel_angle : p3_wheel_angle, c = icos(a), sn = isin(a);
            MATRIX r = {{{(int16_t)c, 0, (int16_t)-sn}, {(int16_t)-sn, 0, (int16_t)-c}, {0, -4096, 0}}, {0, 0, 0}};
            gte_SetRotMatrix(&r);
        }
        transform(&p3_vtx[v0], vn, o->layer);
        if (o->spin) gte_SetRotMatrix(&m);
        unsigned first = o->p0, last = o->p0 + o->pn;
        if (o->coarse) { if (lod) first = last - 1; else --last; }
        if (raw_layer) draw_raw(o, v0, first, last);
        else if (ahead > NEAR_SAFE) draw_far(o, v0, first, last);
        else draw_near(o, v0, first, last);
        verts += vn;
        st->objects++;
    }
    st->verts = verts;
    rain(cam_x);
    hud_bars(hud);
    st->bytes = (unsigned)(next - prims[page]);
    return &cur_ot[OT_LEN - 1];
}

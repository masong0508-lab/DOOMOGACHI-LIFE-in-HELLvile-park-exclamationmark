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
uint16_t p3_make_cluts(const uint8_t rgb[16][3])
{
    static uint16_t row[32 * 16] __attribute__((aligned(4)));
    int y = CLUT_Y + (int)clut_n;
    if (y > 511) return getClut(CLUT_X, CLUT_Y);
    ++clut_n;
    for (int d = 0; d < 2; ++d) for (int step = 0; step < 16; ++step) {
        int f = step * 256 / 15;
        uint16_t *c = &row[(d * 16 + step) * 16];
        c[0] = 0;
        for (int i = 1; i < 16; ++i) {
            int r = rgb[i][0] + ((p3_haze_rgb[d][0] - rgb[i][0]) * f >> 8);
            int g = rgb[i][1] + ((p3_haze_rgb[d][1] - rgb[i][1]) * f >> 8);
            int b = rgb[i][2] + ((p3_haze_rgb[d][2] - rgb[i][2]) * f >> 8);
            uint16_t v = (uint16_t)((r >> 3) | (g >> 3) << 5 | (b >> 3) << 10);
            c[i] = v ? v : 0x8000;   /* 0x0000 would be clear */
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
static inline uint32_t rgb(int r, int g, int b) { return (uint32_t)r | (uint32_t)g << 8 | (uint32_t)b << 16; }

/* ---- Init ----------------------------------------------------------------- */
void p3_init(void)
{
    InitGeom();
    gte_SetGeomOffset(P3_CX, P3_HY);
    gte_SetGeomScreen(P3_FOCAL);
    unsigned b = FRONT + 1;
    for (int l = L_LAYERS - 1; l >= 0; --l) { layer_base[l] = (uint16_t)b; b += layer_depth[l] + 1u; }
    for (int i = 0; i < 256; ++i) {
        int z = i * 8, f = (z - P3_FOG_START) * 256 / (P3_FOG_END - P3_FOG_START);
        f = f < 0 ? 0 : f > 255 ? 255 : f;
        fog_of[i] = (uint8_t)((f * 3 + (f * f >> 8)) >> 2);
        fog_step[i] = (uint8_t)((fog_of[i] * 15 + 128) >> 8);
    }
    /* The game palette for the residents: index 0 clear, black kept opaque. */
    static uint16_t pal[256] __attribute__((aligned(4)));
    for (int i = 0; i < 256; ++i) pal[i] = doomo_palette[i] ? doomo_palette[i] : 0x8000;
    pal[0] = 0;
    RECT r = {0, 480, 256, 1};
    LoadImage(&r, (const uint32_t *)pal);
    DrawSync(0);
    p3_res_clut = (uint16_t)getClut(0, 480);
    static P3Texture scratch;
    p3_textures_build(&scratch, upload_texture);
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
    if (layer == L_WATER || layer == L_UNDER) gte_SetFarColor(p3_haze_rgb[dusk][0], p3_haze_rgb[dusk][1], p3_haze_rgb[dusk][2]);
    else if (layer == L_SHADOW || layer == L_POOL || layer == L_GLOW) gte_SetFarColor(0, 0, 0);
    else return;
    for (i = 0; i < n; ++i) {
        uint32_t c = p3_col[dusk][v[i].col];
        unsigned z = vz[i] >> 3;
        int f = fog_of[z > 255 ? 255 : z];
        vc[i] = f ? gte_fade(c, f << 4) : c;
    }
}

#define SX(w) ((int)(int16_t)(w))
#define SY(w) ((int)(int16_t)((w) >> 16))

static __attribute__((noinline)) void draw_object(const P3Object *o, unsigned v0, int lod)
{
    const int layer = o->layer, shift = layer_shift[layer], depth = layer_depth[layer];
    uint32_t *lot = cur_ot + layer_base[layer];
    const int raw = layer == L_WATER || layer == L_SHADOW || layer == L_POOL || layer == L_GLOW || layer == L_UNDER;
    const uint32_t semi = (layer != L_UNDER && raw) ? 2u << 24 : 0;
    const uint32_t *xy = vxy - v0, *zs = vz - v0, *cs = vc - v0;
    unsigned first = o->p0, last = o->p0 + o->pn;
    if (o->coarse) { if (lod) first = last - 1; else last--; }
    for (unsigned pi = first; pi < last; ++pi) {
        const uint32_t *pw = (const uint32_t *)&p3_poly[pi];
        const uint32_t v01 = pw[0], v23 = pw[1], sf = pw[4];
        const unsigned flags = (sf >> 8) & 255u;
        const int quad = flags & P3F_QUAD;
        unsigned a = v01 & 0xffffu, b = v01 >> 16, c = v23 & 0xffffu, d = v23 >> 16;
        int za = (int)zs[a], zb = (int)zs[b], zc = (int)zs[c], zd = (int)zs[d];
        if (za < P3_NEAR || zb < P3_NEAR || zc < P3_NEAR || zd < P3_NEAR) continue;
        uint32_t wa = xy[a], wb = xy[b], wc = xy[c], wd = xy[d];
        int ax = SX(wa), ay = SY(wa), bx = SX(wb), by = SY(wb), cx = SX(wc), cy = SY(wc), dx = SX(wd), dy = SY(wd);
        if (ax < 0 && bx < 0 && cx < 0 && dx < 0) continue;
        if (ax >= P3_W && bx >= P3_W && cx >= P3_W && dx >= P3_W) continue;
        if (ay < P3_TOP && by < P3_TOP && cy < P3_TOP && dy < P3_TOP) continue;
        if (ay >= P3_BOTTOM && by >= P3_BOTTOM && cy >= P3_BOTTOM && dy >= P3_BOTTOM) continue;
        if (!(flags & P3F_TWO) && (bx - ax) * (cy - ay) - (cx - ax) * (by - ay) <= 0) { st->culled_back++; continue; }
        if ((unsigned)(ax - bx + 1000) > 2000 || (unsigned)(ax - cx + 1000) > 2000 ||
            (unsigned)(ay - by + 480) > 960 || (unsigned)(ay - cy + 480) > 960) continue;
        int otz = quad ? (za + zb + zc + zd) >> 2 : (za + zb + zc + zc) >> 2;
        if (flags & P3F_NEAR) otz -= 6;
        int k = otz >> shift;
        uint32_t *slot = lot + (k < 0 ? 0 : k >= depth ? depth - 1 : k);
        uint32_t ca, cb, cc, cd;
        if (!raw) {
            const uint32_t *col = p3_col[dusk];
            ca = col[p3_vtx[a].col]; cb = col[p3_vtx[b].col]; cc = col[p3_vtx[c].col]; cd = col[p3_vtx[d].col];
            const P3Skin *s = &p3_skin[sf & 255u];
            unsigned fz = (unsigned)otz >> 3;
            unsigned clut = s->clut;
            if (!p3_tex_8bit(s->tex)) clut += (unsigned)dusk * 16 + fog_step[fz > 255 ? 255 : fz];
            const uint32_t uv01 = pw[2], uv23 = pw[3];
            uint32_t *w = alloc_prim(quad ? 13 : 10);
            if (!w) return;
            if (quad) {
                w[1] = ca | 0x3cu << 24; w[2] = wa; w[3] = (uv01 & 0xffffu) | clut << 16;
                w[4] = cb; w[5] = wb; w[6] = (uv01 >> 16) | (uint32_t)s->tpage << 16;
                w[7] = cd; w[8] = wd; w[9] = uv23 >> 16;
                w[10] = cc; w[11] = wc; w[12] = uv23 & 0xffffu;
            } else {
                w[1] = ca | 0x34u << 24; w[2] = wa; w[3] = (uv01 & 0xffffu) | clut << 16;
                w[4] = cb; w[5] = wb; w[6] = (uv01 >> 16) | (uint32_t)s->tpage << 16;
                w[7] = cc; w[8] = wc; w[9] = uv23 & 0xffffu;
            }
            add(slot, w);
            st->polys++;
            continue;
        }
        ca = cs[a]; cb = cs[b]; cc = cs[c]; cd = cs[d];
        uint32_t *w = alloc_prim(quad ? 9 : 7);
        if (!w) return;
        if (quad) {
            w[1] = ca | semi | 0x38u << 24; w[2] = wa; w[3] = cb; w[4] = wb;
            w[5] = cd; w[6] = wd; w[7] = cc; w[8] = wc;
        } else {
            w[1] = ca | semi | 0x30u << 24; w[2] = wa; w[3] = cb; w[4] = wb; w[5] = cc; w[6] = wc;
        }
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
    static const uint8_t top[2][3] = {{92, 150, 214}, {58, 44, 104}};
    static const uint8_t mid[2][3] = {{150, 196, 236}, {200, 104, 132}};
    const uint8_t *fog = p3_fog_rgb[dusk];
    uint32_t *base = cur_ot + layer_base[L_SKY];
    uint32_t t = rgb(top[dusk][0], top[dusk][1], top[dusk][2]), m = rgb(mid[dusk][0], mid[dusk][1], mid[dusk][2]);
    uint32_t f = rgb(fog[0], fog[1], fog[2]);
    /* Drawn first: the texture window (64x64 repeat at each page origin). */
    uint32_t *tw = alloc_prim(3);
    if (tw) { tw[1] = 0xe2000000u | 24u | 24u << 5; tw[2] = 0xe1000000u | getTPage(0, 1, TEX_X, 0) | (1u << 9); add(base + 7, tw); }
    int h1 = hz - 17 < P3_TOP ? P3_TOP : hz - 17 > P3_BOTTOM ? P3_BOTTOM : hz - 17;
    int h2 = hz + 1 < h1 ? h1 : hz + 1 > P3_BOTTOM ? P3_BOTTOM : hz + 1;
    if (h1 > P3_TOP) g4(base + 6, 0, P3_TOP, P3_W, h1, t, m, 0);
    if (h2 > h1) g4(base + 6, 0, h1, P3_W, h2, m, f, 0);
    if (P3_BOTTOM > h2) g4(base + 6, 0, h2, P3_W, P3_BOTTOM, f, f, 0);
    /* Sun glow and drifting clouds (additive), scrolling with the camera. */
    int sx = 235 - cam_x / 28 - p3_cam.turn * 490 / 512, sy = dusk ? hz - 8 : hz - 32, r = dusk ? 30 : 22;
    if (sx > -r && sx < P3_W + r && sy > P3_TOP - r) fan2d(base + 5, sx, sy, r, r, dusk ? rgb(150, 80, 40) : rgb(90, 84, 60), 12);
    for (int i = 0; i < 6; ++i) {
        int w = 60 + (i * 53 % 45), h = w * 36 / 200;
        int x = (int)(((unsigned)(i * 211) + v->clock * (1u + (unsigned)i % 3) / 16u - (unsigned)(cam_x / (10 + i * 3))
                       - (unsigned)(turn * 940 / 1024)) % (P3_W + 150)) - 75;
        int y = P3_TOP + 6 + (i * 37 % 26) + hz - P3_HY;
        if (y + h / 2 >= hz) continue;
        fan2d(base + 4, x + w / 2, y + h / 2, w / 2, h / 2, dusk ? rgb(60, 34, 44) : rgb(48, 48, 50), 12);
    }
    /* Two ranges of hills, far and near, with parallax. */
    for (int layer = 0; layer < 2; ++layer) {
        int shift = cam_x / (layer ? 9 : 22) + turn;
        int hc[3], lc[3];
        for (int k = 0; k < 3; ++k) {
            int far_col = dusk ? (layer ? 96 : 120) : (layer ? 130 : 160);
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
        int lod = o->coarse && (cam->axis ? cam_y - o->y1 :
            ((cam->fx > 0 ? o->x0 : o->x1) - cam_x) * cam->fx + ((cam->fy > 0 ? o->y0 : o->y1) - cam_y) * cam->fy >> 12) > o->coarse * 8;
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
        draw_object(o, v0, lod);
        verts += vn;
        st->objects++;
    }
    st->verts = verts;
    hud_bars(hud);
    st->bytes = (unsigned)(next - prims[page]);
    return &cur_ot[OT_LEN - 1];
}

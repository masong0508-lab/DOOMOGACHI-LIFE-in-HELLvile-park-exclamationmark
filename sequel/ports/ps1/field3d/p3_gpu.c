/* The PS1 field on the GPU: VRAM layout, the GTE camera and the ordering
 * table.
 *
 * VRAM (1024x512 16-bit units):
 *   (0,0) and (0,240)   320x240 display/draw pages
 *   (0,480)             the game palette as an 8-bit CLUT (residents)
 *   (0..319,481..511)   16-entry CLUTs, one per skin (texture x paint)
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

enum { TEX_X = 320, HUD_X = 320, HUD_Y = 64, CLUT_Y = 481 };

/* ---- VRAM ------------------------------------------------------------- */
static int slot_x(int s) { return TEX_X + 64 * (s % 11); }
static int slot_y(int s) { return 256 * (s / 11); }
uint16_t p3_tex_tpage(int tex)
{
    return (uint16_t)getTPage(tex >= P3T_RES0 ? 1 : 0, 0, slot_x(tex), slot_y(tex));
}
static unsigned clut_n;
uint16_t p3_make_clut(const uint16_t rgb[16])
{
    static uint16_t row[16] __attribute__((aligned(4)));
    int x = (int)(clut_n % 20) * 16, y = CLUT_Y + (int)(clut_n / 20);
    if (y > 511) return getClut(0, CLUT_Y);
    ++clut_n;
    memcpy(row, rgb, sizeof row);
    RECT r = {(int16_t)x, (int16_t)y, 16, 1};
    LoadImage(&r, (const uint32_t *)row);
    DrawSync(0);
    return (uint16_t)getClut(x, y);
}
static void upload_texture(int tex, const P3Texture *t)
{
    RECT r = {(int16_t)slot_x(tex), (int16_t)slot_y(tex), 16, 64};
    LoadImage(&r, (const uint32_t *)t->pix);
    DrawSync(0);
}
static const uint8_t *res_src[2];
static uint8_t res_pix[2][32*48] __attribute__((aligned(4)));
void p3_upload_resident(int slot, const uint8_t *pix)
{
    if (res_src[slot] && !memcmp(res_pix[slot], pix, sizeof res_pix[slot])) return;
    res_src[slot] = pix;
    memcpy(res_pix[slot], pix, sizeof res_pix[slot]);
    RECT r = {(int16_t)slot_x(P3T_RES0 + slot), (int16_t)slot_y(P3T_RES0 + slot), 16, 48};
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
enum { PRIM_BYTES = 110 * 1024 };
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
static inline int fog_z(int z) { z >>= 3; return fog_of[z > 255 ? 255 : z]; }
static inline uint32_t rgb(int r, int g, int b) { return (uint32_t)r | (uint32_t)g << 8 | (uint32_t)b << 16; }
static inline uint32_t mixc(const uint8_t *c, const uint8_t *t, int f)
{
    return rgb(c[0] + ((t[0] - c[0]) * f >> 8), c[1] + ((t[1] - c[1]) * f >> 8), c[2] + ((t[2] - c[2]) * f >> 8));
}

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
enum { VIS_MAX = 7000 };
static uint32_t sxy[VIS_MAX];
static uint16_t szs[VIS_MAX];
static int dusk;
static P3Stats *st;

static void transform(const P3Vtx *v, unsigned n, unsigned out)
{
    unsigned i = 0;
    int32_t z[3];
    for (; i + 2 < n; i += 3) {
        gte_ldv3(&v[i], &v[i+1], &v[i+2]);
        gte_rtpt();
        gte_stsxy3(&sxy[out+i], &sxy[out+i+1], &sxy[out+i+2]);
        gte_stsz3(&z[0], &z[1], &z[2]);
        szs[out+i] = (uint16_t)z[0]; szs[out+i+1] = (uint16_t)z[1]; szs[out+i+2] = (uint16_t)z[2];
    }
    for (; i < n; ++i) {
        gte_ldv0(&v[i]);
        gte_rtps();
        gte_stsxy(&sxy[out+i]);
        gte_stsz(&z[0]);
        szs[out+i] = (uint16_t)z[0];
    }
}

#define SX(w) ((int)(int16_t)(w))
#define SY(w) ((int)(int16_t)((w) >> 16))

static void draw_object(const P3Object *o, unsigned base, int lod)
{
    const int layer = o->layer, shift = layer_shift[layer], depth = layer_depth[layer];
    uint32_t *lot = cur_ot + layer_base[layer];
    const int raw = layer == L_WATER || layer == L_SHADOW || layer == L_POOL || layer == L_GLOW || layer == L_UNDER;
    const int semi = layer != L_UNDER && raw;
    const uint8_t *fog = p3_fog_rgb[dusk];
    unsigned first = o->p0, last = o->p0 + o->pn;
    if (o->coarse) { if (lod) first = last - 1; else last--; }
    for (unsigned pi = first; pi < last; ++pi) {
        const P3Poly *p = &p3_poly[pi];
        const int quad = p->flags & P3F_QUAD;
        unsigned a = base + p->v[0], b = base + p->v[1], c = base + p->v[2], d = base + p->v[3];
        int za = szs[a], zb = szs[b], zc = szs[c], zd = szs[d];
        if (za < P3_NEAR || zb < P3_NEAR || zc < P3_NEAR || zd < P3_NEAR) continue;
        uint32_t wa = sxy[a], wb = sxy[b], wc = sxy[c], wd = sxy[d];
        int ax = SX(wa), ay = SY(wa), bx = SX(wb), by = SY(wb), cx = SX(wc), cy = SY(wc), dx = SX(wd), dy = SY(wd);
        int minx = ax, maxx = ax, miny = ay, maxy = ay;
        if (bx < minx) minx = bx; if (bx > maxx) maxx = bx; if (by < miny) miny = by; if (by > maxy) maxy = by;
        if (cx < minx) minx = cx; if (cx > maxx) maxx = cx; if (cy < miny) miny = cy; if (cy > maxy) maxy = cy;
        if (dx < minx) minx = dx; if (dx > maxx) maxx = dx; if (dy < miny) miny = dy; if (dy > maxy) maxy = dy;
        if (maxx < 0 || minx >= P3_W || maxy < P3_TOP || miny >= P3_BOTTOM) continue;
        if (maxx - minx > 1000 || maxy - miny > 500) continue;
        if (!(p->flags & P3F_TWO) && (bx - ax) * (cy - ay) - (cx - ax) * (by - ay) <= 0) { st->culled_back++; continue; }
        int otz = quad ? (za + zb + zc + zd) >> 2 : (za + zb + zc + zc) >> 2;
        if (p->flags & P3F_NEAR) otz -= 6;
        int k = otz >> shift;
        uint32_t *slot = lot + (k < 0 ? 0 : k >= depth ? depth - 1 : k);
        const P3Skin *s = &p3_skin[p->skin];
        /* p->v[] hold absolute vertex indices; base maps them to the
         * transformed copies. */
        const P3Vtx *va = &p3_vtx[p->v[0]], *vb = &p3_vtx[p->v[1]], *vc = &p3_vtx[p->v[2]], *vd = &p3_vtx[p->v[3]];
        int fa = fog_z(za), fb = fog_z(zb), fc = fog_z(zc), fd = fog_z(zd);
        uint32_t ca, cb, cc, cd;
        if (raw) {
            if (layer == L_WATER || layer == L_UNDER) {
                ca = mixc(va->c[dusk], fog, fa); cb = mixc(vb->c[dusk], fog, fb);
                cc = mixc(vc->c[dusk], fog, fc); cd = mixc(vd->c[dusk], fog, fd);
            } else {
                static const uint8_t black[3] = {0, 0, 0};
                ca = mixc(va->c[dusk], black, fa); cb = mixc(vb->c[dusk], black, fb);
                cc = mixc(vc->c[dusk], black, fc); cd = mixc(vd->c[dusk], black, fd);
            }
        } else if (s->tex != P3T_NONE) {
            int fmax = fa > fb ? fa : fb;
            if (fc > fmax) fmax = fc;
            if (quad && fd > fmax) fmax = fd;
            if (fmax < 150) {
                const uint8_t *t = s->fogmod[dusk];
                ca = mixc(va->c[dusk], t, fa); cb = mixc(vb->c[dusk], t, fb);
                cc = mixc(vc->c[dusk], t, fc); cd = mixc(vd->c[dusk], t, fd);
                uint32_t uv0 = p->uv[0][0] | p->uv[0][1] << 8, uv1 = p->uv[1][0] | p->uv[1][1] << 8;
                uint32_t uv2 = p->uv[2][0] | p->uv[2][1] << 8, uv3 = p->uv[3][0] | p->uv[3][1] << 8;
                uint32_t *w = alloc_prim(quad ? 13 : 10);
                if (!w) return;
                if (quad) {
                    w[1] = ca | 0x3cu << 24; w[2] = wa; w[3] = uv0 | (uint32_t)s->clut << 16;
                    w[4] = cb; w[5] = wb; w[6] = uv1 | (uint32_t)s->tpage << 16;
                    w[7] = cd; w[8] = wd; w[9] = uv3;
                    w[10] = cc; w[11] = wc; w[12] = uv2;
                } else {
                    w[1] = ca | 0x34u << 24; w[2] = wa; w[3] = uv0 | (uint32_t)s->clut << 16;
                    w[4] = cb; w[5] = wb; w[6] = uv1 | (uint32_t)s->tpage << 16;
                    w[7] = cc; w[8] = wc; w[9] = uv2;
                }
                add(slot, w);
                st->polys++;
                continue;
            }
            /* Far: the skin's mean colour, lit and fogged, untextured. */
            uint8_t t[4][3];
            const P3Vtx *vv[4] = {va, vb, vc, vd};
            for (int i = 0; i < 4; ++i) for (int j = 0; j < 3; ++j) {
                int v = vv[i]->c[dusk][j] * s->avg[j] >> 7;
                t[i][j] = (uint8_t)(v > 255 ? 255 : v);
            }
            ca = mixc(t[0], fog, fa); cb = mixc(t[1], fog, fb); cc = mixc(t[2], fog, fc); cd = mixc(t[3], fog, fd);
            st->fogged++;
        } else {
            ca = mixc(va->c[dusk], fog, fa); cb = mixc(vb->c[dusk], fog, fb);
            cc = mixc(vc->c[dusk], fog, fc); cd = mixc(vd->c[dusk], fog, fd);
        }
        uint32_t code = semi ? 2u << 24 : 0;
        uint32_t *w = alloc_prim(quad ? 9 : 7);
        if (!w) return;
        if (quad) {
            w[1] = ca | code | 0x38u << 24; w[2] = wa; w[3] = cb; w[4] = wb;
            w[5] = cd; w[6] = wd; w[7] = cc; w[8] = wc;
        } else {
            w[1] = ca | code | 0x30u << 24; w[2] = wa; w[3] = cb; w[4] = wb; w[5] = cc; w[6] = wc;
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
    for (int i = 0; i < 12; ++i) {
        uint32_t *w = alloc_prim(7);
        if (!w) return;
        int x1 = cx + cs[i][0] * rx / 127, y1 = cy + cs[i][1] * ry / 127;
        int x2 = cx + cs[i+1][0] * rx / 127, y2 = cy + cs[i+1][1] * ry / 127;
        w[1] = centre | 0x32u << 24; w[2] = (uint32_t)(cx & 0xffff) | (uint32_t)(cy & 0xffff) << 16;
        w[3] = 0; w[4] = (uint32_t)(x1 & 0xffff) | (uint32_t)(y1 & 0xffff) << 16;
        w[5] = 0; w[6] = (uint32_t)(x2 & 0xffff) | (uint32_t)(y2 & 0xffff) << 16;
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
static void sky(const P3View *v, int cam_x)
{
    static const uint8_t top[2][3] = {{92, 150, 214}, {58, 44, 104}};
    static const uint8_t mid[2][3] = {{150, 196, 236}, {200, 104, 132}};
    const uint8_t *fog = p3_fog_rgb[dusk];
    uint32_t *base = cur_ot + layer_base[L_SKY];
    uint32_t t = rgb(top[dusk][0], top[dusk][1], top[dusk][2]), m = rgb(mid[dusk][0], mid[dusk][1], mid[dusk][2]);
    uint32_t f = rgb(fog[0], fog[1], fog[2]);
    /* Drawn first: the texture window (64x64 repeat at each page origin). */
    uint32_t *tw = alloc_prim(3);
    if (tw) { tw[1] = 0xe2000000u | 24u | 24u << 5; tw[2] = 0xe1000000u | getTPage(0, 1, TEX_X, 0) | (1u << 9); add(base + 7, tw); }
    g4(base + 6, 0, P3_TOP, P3_W, P3_HY - 17, t, m, 0);
    g4(base + 6, 0, P3_HY - 17, P3_W, P3_HY + 1, m, f, 0);
    g4(base + 6, 0, P3_HY + 1, P3_W, P3_BOTTOM, f, f, 0);
    /* Sun glow and drifting clouds (additive), scrolling with the camera. */
    int sx = 235 - cam_x / 28, sy = dusk ? P3_HY - 8 : P3_HY - 32, r = dusk ? 30 : 22;
    fan2d(base + 5, sx, sy, r, r, dusk ? rgb(150, 80, 40) : rgb(90, 84, 60), 12);
    for (int i = 0; i < 6; ++i) {
        int w = 60 + (i * 53 % 45), h = w * 36 / 200;
        int x = (int)(((unsigned)(i * 211) + v->clock * (1u + (unsigned)i % 3) / 16u - (unsigned)(cam_x / (10 + i * 3))) % (P3_W + 150)) - 75;
        int y = P3_TOP + 6 + (i * 37 % 26);
        fan2d(base + 4, x + w / 2, y + h / 2, w / 2, h / 2, dusk ? rgb(60, 34, 44) : rgb(48, 48, 50), 12);
    }
    /* Two ranges of hills, far and near, with parallax. */
    for (int layer = 0; layer < 2; ++layer) {
        int shift = cam_x / (layer ? 9 : 22);
        int hc[3], lc[3];
        for (int k = 0; k < 3; ++k) {
            int far_col = dusk ? (layer ? 96 : 120) : (layer ? 130 : 160);
            hc[k] = (fog[k] * (layer ? 3 : 5) + (k == 1 ? far_col + 20 : far_col) * (layer ? 5 : 3)) / 8;
            lc[k] = (fog[k] * 6 + hc[k] * 2) / 8;
        }
        uint32_t hcol = rgb(hc[0], hc[1], hc[2]), lcol = rgb(lc[0], lc[1], lc[2]);
        int base_y = P3_HY + 2;
        for (int x = -8; x < P3_W + 8; x += 8) {
            int w0 = x + shift, w1 = x + 8 + shift;
            int h0 = (layer ? 9 : 15) + (layer ? 5 : 8) * sinb(w0 * (layer ? 45 : 25) / 100) / 127 + 3 * sinb(w0 * 119 / 100 + layer * 40) / 127;
            int h1 = (layer ? 9 : 15) + (layer ? 5 : 8) * sinb(w1 * (layer ? 45 : 25) / 100) / 127 + 3 * sinb(w1 * 119 / 100 + layer * 40) / 127;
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
    RECT top = {HUD_X, HUD_Y, 240, 15}, bottom = {HUD_X, HUD_Y + 15, 240, 36};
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

/* ---- Frame -------------------------------------------------------------------- */
uint32_t *p3_build(int page, const uint16_t *hud, P3Stats *stats)
{
    static P3Stats scratch;
    st = stats ? stats : &scratch;
    memset(st, 0, sizeof *st);
    const P3View *v = &p3_last_view;
    dusk = v->dusk ? 1 : 0;
    int cam_x = v->x + P3_SHOULDER, cam_y = v->y + P3_ARM, cam_z = hoof_slice_ground(v->x, v->y) + P3_CAM_H;
    p3_world_frame(v, cam_x, cam_y, cam_z);
    cur_ot = ot[page];
    ClearOTagR(cur_ot, OT_LEN);
    next = prims[page]; limit = prims[page] + PRIM_BYTES;
    MATRIX m = {{{4096, 0, 0}, {0, 0, -4096}, {0, -4096, 0}}, {-cam_x, cam_z, cam_y}};
    gte_SetRotMatrix(&m);
    gte_SetTransMatrix(&m);
    sky(v, cam_x);
    layer_blend(L_WATER, 0);
    layer_blend(L_SHADOW, 2);
    layer_blend(L_POOL, 1);
    layer_blend(L_GLOW, 1);
    layer_blend(L_UNDER, 0);
    layer_blend(L_GROUND, 0);
    unsigned out = 0;
    for (unsigned i = 0; i < p3_obj_n; ++i) {
        const P3Object *o = &p3_obj[i];
        if (o->hidden || !o->pn) continue;
        if (out + o->vn > VIS_MAX) break;
        m.t[0] = o->ox - cam_x; m.t[1] = cam_z - o->oz; m.t[2] = cam_y - o->oy;
        gte_SetTransMatrix(&m);
        transform(&p3_vtx[o->v0], o->vn, out);
        int lod = o->coarse && cam_y - o->y1 > 420;
        /* Vertex indices are absolute: shift so v0 maps to `out`. */
        draw_object(o, out - o->v0, lod);
        out += o->vn;
        st->objects++;
    }
    st->verts = out;
    hud_bars(hud);
    st->bytes = (unsigned)(next - prims[page]);
    return &cur_ot[OT_LEN - 1];
}

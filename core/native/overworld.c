/* overworld.c - the native top-down plat_overworld() (owner: foundation).
 *
 * Semantics (shared with the GBA's 2D overworld):
 *  - one cell = a 16x16 tile; world units map to pixels at 1/4
 *    (DOOMO_CELL_UNITS / 16); the camera focus is the viewport centre
 *  - open cells: the floor texture sampled down to 16x16; raised floors
 *    (floor_h > 0) are drawn lighter and lifted. Higher ground to the
 *    northwest casts a short contact shadow onto lower tiles.
 *  - solid cells: raised blocks - a top face (floor_tex if set, else the
 *    wall texture) lifted by the block height, and a darker front face
 *  - billboards are drawn feet-anchored, y-sorted with the blocks, at
 *    1 texel = 1 pixel for scale 256 (2x for 512 ...), lifted by z / 4
 *  - daylight 0..15 picks the colormap level (night keeps lit cells
 *    (light >= 13) glowing), then the view tint is applied
 */
#include <string.h>
#include "doomo/ow_contact.h"
#include "doomo/surface_light.h"
#include "native.h"

#ifndef NAT_OW_PROF                        /* a platform's profiler hook: (kind) at a stretch's start, -1 at its end */
#define NAT_OW_PROF(o, k) ((void)0)           /* 0 ground, 1 a sprite, 2 the raised blocks, 3 the colours (o: the drawing) */
#endif

/* (a platform option) the ground drawn on a layer of its own (the Saturn's VDP2): the frame keeps index 0 (see-through)
 * where the ground shows, and a pixel darkened over it reads the ground's colour first (NAT_OW_GROUND_PX) */
#ifndef NAT_OW_UNDER
#define NAT_OW_UNDER(p, x, y) (*(p))
#endif

#define TILE 16
#define UNITS_PER_PX (DOOMO_CELL_UNITS / TILE)
#define BLOCK_H 10

#ifdef NAT_OW_TILE_CACHE
#ifndef TC_N
#define TC_N 64
#endif
#ifndef NAT_OW_TILE_CACHE_SECTION
#define NAT_OW_TILE_CACHE_SECTION
#endif
typedef struct { const void *key; int lvl; uint8_t pix[TILE * TILE]; } NatOwTile;
#endif

/* A drawing of the view: its state, so that two drawings can run at once (a platform with two CPUs draws the view's
 * top rows on one and its bottom rows on the other, each with its own NatOw: nat_ow_band()) */
typedef struct NatOw {
    const DoomoOverworldView *ov;
    int ox, oy, ow, oh, scrollx, scrolly, day_level;
    int main;                                    /* the platform's own drawing (1) or a helper's (0): the profiler */
    int16_t order[256];
    const uint8_t *tex_memo[256];                /* texture_pixels() of each texture, worked out once a frame */
    uint16_t tex_memo_at[256], tex_memo_now;
#ifdef NAT_OW_TILE_CACHE
    NatOwTile *tc;                               /* TC_N lit tiles kept between frames */
    uint8_t tc_age[TC_N], tc_zero[TC_N], tc_now;
#endif
} NatOw;
#define OV          (o->ov)
#define ox          (o->ox)
#define oy          (o->oy)
#define ow          (o->ow)
#define oh          (o->oh)
#define scrollx     (o->scrollx)
#define scrolly     (o->scrolly)
#define day_level   (o->day_level)
#define order       (o->order)
#define tex_memo    (o->tex_memo)
#define tex_memo_at (o->tex_memo_at)
#define tex_memo_now (o->tex_memo_now)
#ifdef NAT_OW_TILE_CACHE
#define tc          (o->tc)
#define tc_age      (o->tc_age)
#define tc_zero     (o->tc_zero)
#define tc_now      (o->tc_now)
#endif

static const uint8_t *ow_tex(NatOw *o, int tex)
{
    if (tex_memo_at[tex & 255] != tex_memo_now) {
        tex_memo[tex & 255] = texture_pixels(tex, OV->time);
        tex_memo_at[tex & 255] = tex_memo_now;
    }
    return tex_memo[tex & 255];
}

static int cell_level(NatOw *o, const DoomoCell *c)
{
    int l = day_level;
    if (c->light >= 13 && l < 10) l += 3;     /* lamps glow at night */
    if (c->light && c->light < 8) l -= (8 - c->light) / 2;
    return DOOMO_CLAMP(l, 2, 15);
}

#ifdef NAT_OW_TILE_CACHE
/* (a platform option: the Saturn defines it) The lit 16x16 tiles kept between frames, keyed by the texture frame
 * (texture_pixels(), before NAT_PIX: unique per animation frame) and the light level, so an unshadowed row is one
 * copy instead of two table reads a pixel. The same pixels as the loop below. */
/* (tc_age: a slot's last use, in frames; two ways: the older one is refilled) */

/* the slot for (key, kl): *hit says whether it already holds it. The texture frames are 4 KB apart, so the address is
 * mixed by a multiply before the slot is picked (a plain modulo put most of them in three slots). */
static int tc_find(NatOw *o, const void *key, int kl, int *hit)
{
    uint32_t m = ((uint32_t)(uintptr_t)key ^ ((uint32_t)kl << 5)) * 2654435761u;
    int a = (int)(((m >> 16) * TC_N) >> 16), b = a + 1 < TC_N ? a + 1 : 0;
    if (tc[a].key == key && tc[a].lvl == kl) { *hit = 1; tc_age[a] = tc_now; return a; }
    if (tc[b].key == key && tc[b].lvl == kl) { *hit = 1; tc_age[b] = tc_now; return b; }
    *hit = 0;
    if ((uint8_t)(tc_now - tc_age[b]) > (uint8_t)(tc_now - tc_age[a])) a = b;
    tc[a].key = key;
    tc[a].lvl = kl;
    tc_age[a] = tc_now;
    return a;
}

static const uint8_t *tile_cached(NatOw *o, const void *key, const uint8_t *tp, uint8_t avg, int lvl, const uint8_t *cm)
{
    int hit, h = tc_find(o, key, lvl, &hit), x, y;
    if (hit) return tc[h].pix;
    for (y = 0; y < TILE; y++) {
        const uint8_t *row = tp ? tp + (y * 4 + 1) * 64 + 1 : NULL;
        for (x = 0; x < TILE; x++) tc[h].pix[y * TILE + x] = cm[row ? row[x * 4] : avg];
    }
    return tc[h].pix;
}

/* a block's front face, h rows (block_front's pixels), in the same cache: keyed with the height (lvl | h << 8) and
 * the pixels resolved only on a miss */
/* (tc_zero: a front's bottom row has see-through pixels, so its contact row reads what is under) */
static const uint8_t *front_cached(NatOw *o, int tex, int lvl, int h, int *zero)
{
    const void *vp = (tex > 0 && tex < 255) ? (const void *)ow_tex(o, tex) : NULL;
    const void *key = vp ? vp : (const void *)(uintptr_t)(tex + 1);
    int hit, s = tc_find(o, key, lvl | (h << 8), &hit), x, y;
    const uint8_t *tp, *cm;
    uint8_t avg;
    if (hit) { *zero = tc_zero[s]; return tc[s].pix; }
    tp = vp ? NAT_PIX((const uint8_t *)vp) : NULL;
    cm = doomo_colormap[lvl];
    avg = tp ? 0 : texture_avg(tex);
    for (y = 0; y < h; y++) {
        const uint8_t *row = tp ? tp + ((y * 64 / h) & 63) * 64 + 2 : NULL;
        for (x = 0; x < TILE; x++) tc[s].pix[y * TILE + x] = cm[row ? row[x * 4] : avg];
    }
    /* the contact row (block_front's darker line over the front's last row) in the spare row 15 */
    tc_zero[s] = 0;
    if (h < TILE)
        for (x = 0; x < TILE; x++) {
            uint8_t f = tc[s].pix[(h - 1) * TILE + x];
            if (!f) tc_zero[s] = 1;
            tc[s].pix[(TILE - 1) * TILE + x] = doomo_colormap[3][f];
        }
    *zero = tc_zero[s];
    return tc[s].pix;
}

/* a top tile (tile_cached's pixels and key), the texture's pixels resolved only on a miss */
static const uint8_t *top_cached(NatOw *o, int tex, int lvl)
{
    const void *vp = (tex > 0 && tex < 255) ? (const void *)ow_tex(o, tex) : NULL;
    const void *key = vp ? vp : (const void *)(uintptr_t)(tex + 1);
    const uint8_t *tp, *cm = doomo_colormap[lvl];
    int hit, s = tc_find(o, key, lvl, &hit), x, y;
    uint8_t avg;
    if (hit) return tc[s].pix;
    tp = vp ? NAT_PIX((const uint8_t *)vp) : NULL;
    avg = tp ? 0 : texture_avg(tex);
    for (y = 0; y < TILE; y++) {
        const uint8_t *row = tp ? tp + (y * 4 + 1) * 64 + 1 : NULL;
        for (x = 0; x < TILE; x++) tc[s].pix[y * TILE + x] = cm[row ? row[x * 4] : avg];
    }
    return tc[s].pix;
}

/* a whole 16-pixel row in words or halfwords where the frame allows (the cached rows are word aligned), not a call */
typedef uint32_t __attribute__((may_alias)) tc_u32;
typedef uint16_t __attribute__((may_alias)) tc_u16;
static void tile_row(uint8_t *d, const uint8_t *s, int n)
{
    int k;
    const tc_u32 *sw = (const tc_u32 *)(const void *)s;
    if (n != TILE) { memcpy(d, s, (size_t)n); return; }
    switch ((uintptr_t)d & 3) {
    case 0: {
        tc_u32 *dw = (tc_u32 *)(void *)d;
        dw[0] = sw[0]; dw[1] = sw[1]; dw[2] = sw[2]; dw[3] = sw[3];
        break;
    }
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    /* (big-endian) the source words shifted into the frame's word boundaries: a byte or halfword at each end */
    case 2: {
        uint32_t w0 = sw[0], w1 = sw[1], w2 = sw[2], w3 = sw[3];
        tc_u32 *dw = (tc_u32 *)(void *)(d + 2);
        *(tc_u16 *)(void *)d = (uint16_t)(w0 >> 16);
        dw[0] = (w0 << 16) | (w1 >> 16); dw[1] = (w1 << 16) | (w2 >> 16); dw[2] = (w2 << 16) | (w3 >> 16);
        *(tc_u16 *)(void *)(d + 14) = (uint16_t)w3;
        break;
    }
    case 1: {
        uint32_t w0 = sw[0], w1 = sw[1], w2 = sw[2], w3 = sw[3];
        tc_u32 *dw = (tc_u32 *)(void *)(d + 3);
        d[0] = (uint8_t)(w0 >> 24);
        *(tc_u16 *)(void *)(d + 1) = (uint16_t)(w0 >> 8);
        dw[0] = (w0 << 24) | (w1 >> 8); dw[1] = (w1 << 24) | (w2 >> 8); dw[2] = (w2 << 24) | (w3 >> 8);
        d[15] = (uint8_t)w3;
        break;
    }
    case 3: {
        uint32_t w0 = sw[0], w1 = sw[1], w2 = sw[2], w3 = sw[3];
        tc_u32 *dw = (tc_u32 *)(void *)(d + 1);
        d[0] = (uint8_t)(w0 >> 24);
        dw[0] = (w0 << 8) | (w1 >> 24); dw[1] = (w1 << 8) | (w2 >> 24); dw[2] = (w2 << 8) | (w3 >> 24);
        *(tc_u16 *)(void *)(d + 13) = (uint16_t)(w3 >> 8);
        d[15] = (uint8_t)w3;
        break;
    }
#else
    case 2: {
        tc_u16 *dh = (tc_u16 *)(void *)d;
        const tc_u16 *sh = (const tc_u16 *)(const void *)s;
        for (k = 0; k < 8; k++) dh[k] = sh[k];
        break;
    }
#endif
    default:
        for (k = 0; k < TILE; k++) d[k] = s[k];
    }
    (void)k;
}
#endif

static void tile_from_tex(NatOw *o, int px, int py, int tex, int lvl, int lift_px, unsigned shadow)
{
    int y0 = DOOMO_MAX(0, oy - (py - lift_px));
    int y1 = DOOMO_MIN(TILE, oy + oh - (py - lift_px));
    int x0 = DOOMO_MAX(0, ox - px), x1 = DOOMO_MIN(TILE, ox + ow - px);
    if (x0 >= x1 || y0 >= y1) return;
#ifdef NAT_OW_TILE_CACHE
    if (!shadow) {                                /* the usual case: rows from the cache, pixels resolved on a miss */
        const uint8_t *c = top_cached(o, tex, DOOMO_CLAMP(lvl, 0, 15));
        for (int y = y0; y < y1; ++y)
            tile_row(&nat_fb[(py + y - lift_px) * nat_w + px + x0], c + y * TILE + x0, x1 - x0);
        return;
    }
#endif
    const uint8_t *tp = (tex > 0 && tex < 255) ? NAT_PIX(ow_tex(o, tex)) : NULL;
    const uint8_t *cm = doomo_colormap[DOOMO_CLAMP(lvl, 0, 15)];
    const uint8_t *shade = doomo_colormap[DOOMO_CLAMP(lvl - 4, 0, 15)];
    uint8_t avg = tp ? 0 : texture_avg(tex);
    /* Convert the sampled corner strengths to short shadows in tile pixels. */
    int north = ((shadow >> SURFACE_NE) & 3u) * 3 / 2;
    int west = (((shadow >> SURFACE_SW) & 3u) + 1) / 2;
    int corner = ((shadow >> SURFACE_NW) & 3u) * 3 / 2;
#ifdef NAT_OW_TILE_CACHE
    const uint8_t *cached = tile_cached(o, tp ? (const void *)ow_tex(o, tex)
                                           : (const void *)(uintptr_t)(tex + 1),
                                        tp, avg, DOOMO_CLAMP(lvl, 0, 15), cm);
#endif
    for (int y = y0; y < y1; ++y) {
        int sy = py + y - lift_px;
#ifdef NAT_OW_TILE_CACHE
        if (y >= north && y >= corner && west <= x0) {      /* no shadow on this row */
            tile_row(&nat_fb[sy * nat_w + px + x0], cached + y * TILE + x0, x1 - x0);
            continue;
        }
#endif
        int end = y < north ? x1 : west;
        if (y < corner && end < (corner + 1) / 2)
            end = (corner + 1) / 2;
        end = DOOMO_MIN(end, x1);
        const uint8_t *row = tp ? tp + (y * 4 + 1) * 64 + 1 : NULL;
        int x = x0;
        for (; x < end; ++x)
            nat_fb[sy * nat_w + px + x] = shade[row ? row[x * 4] : avg];
        for (; x < x1; ++x)
            nat_fb[sy * nat_w + px + x] = cm[row ? row[x * 4] : avg];
    }
}

#ifdef NAT_OW_GROUND_LAYER
/* A ground tile on the platform's layer: drawn into the layer's slot for (tx, ty) only when what the slot shows changes
 * (the texture frame, the light, the shadow corners), the same pixels as tile_from_tex() with no lift.
 * The platform gives: uint8_t *NAT_OW_GROUND_SLOT(tx, ty, key_a, key_b) (a 16x16 buffer to fill, or NULL when the slot
 * already shows it) and NAT_OW_GROUND_PUT(tx, ty) (the filled buffer to the slot). */
static void ground_tile(NatOw *o, int tx, int ty, int px, int py, int tex, int lvl, unsigned shadow)
{
    const uint8_t *vp, *tp, *cm, *shade;
    uint8_t *buf, avg;
    int north, west, corner, x, y;
    if (py + TILE <= oy || py >= oy + oh || px + TILE <= ox || px >= ox + ow) return;
    vp = (tex > 0 && tex < 255) ? ow_tex(o, tex) : NULL;
    lvl = DOOMO_CLAMP(lvl, 0, 15);
    buf = NAT_OW_GROUND_SLOT(tx, ty, vp ? (uint32_t)(uintptr_t)vp : (uint32_t)(tex + 1),
                             (uint32_t)lvl | ((uint32_t)shadow << 8));
    if (!buf) return;
    tp = vp ? NAT_PIX(vp) : NULL;
    cm = doomo_colormap[lvl];
    shade = doomo_colormap[DOOMO_CLAMP(lvl - 4, 0, 15)];
    avg = tp ? 0 : texture_avg(tex);
    north = ((shadow >> SURFACE_NE) & 3u) * 3 / 2;
    west = (((shadow >> SURFACE_SW) & 3u) + 1) / 2;
    corner = ((shadow >> SURFACE_NW) & 3u) * 3 / 2;
    for (y = 0; y < TILE; ++y) {
        int end = y < north ? TILE : west;
        const uint8_t *row = tp ? tp + (y * 4 + 1) * 64 + 1 : NULL;
        if (y < corner && end < (corner + 1) / 2) end = (corner + 1) / 2;
        end = DOOMO_MIN(end, TILE);
        for (x = 0; x < end; ++x) buf[y * TILE + x] = shade[row ? row[x * 4] : avg];
        for (; x < TILE; ++x) buf[y * TILE + x] = cm[row ? row[x * 4] : avg];
    }
    NAT_OW_GROUND_PUT(tx, ty);
}
#endif

static void block_front(NatOw *o, int px, int py, int tex, int lvl, int h)
{
    int x, y, xa = DOOMO_MAX(0, ox - px), xb = DOOMO_MIN(TILE, ox + ow - px);
#ifdef NAT_OW_TILE_CACHE
    if (xa >= xb) return;
    if (h <= TILE) {
        int zero;
        const uint8_t *c = front_cached(o, tex, DOOMO_CLAMP(lvl - 4, 1, 15), h, &zero);
        for (y = 0; y < h; y++) {
            int sy = py + TILE - h + y;
            if (sy >= oy && sy < oy + oh) tile_row(&nat_fb[sy * nat_w + px + xa], c + y * TILE + xa, xb - xa);
        }
        if (h < TILE && !zero) {                     /* the contact row, cached with the front */
            int sy = py + TILE - 1;
            if (sy >= oy && sy < oy + oh)
                tile_row(&nat_fb[sy * nat_w + px + xa], c + (TILE - 1) * TILE + xa, xb - xa);
            return;
        }
        goto contact;
    }
#endif
    const uint8_t *tp = (tex > 0 && tex < 255) ? NAT_PIX(ow_tex(o, tex)) : NULL;
    const uint8_t *cm = doomo_colormap[DOOMO_CLAMP(lvl - 4, 1, 15)];
    uint8_t avg = tp ? 0 : texture_avg(tex);
    if (xa >= xb) return;
    for (y = 0; y < h; y++) {
        int sy = py + TILE - h + y;
        const uint8_t *row;
        uint8_t *d;
        if (sy < oy || sy >= oy + oh) continue;
        row = tp ? tp + ((y * 64 / h) & 63) * 64 + 2 : NULL;   /* once a row, not a pixel */
        d = &nat_fb[sy * nat_w + px];
        if (row) for (x = xa; x < xb; x++) d[x] = cm[row[x * 4]];
        else     for (x = xa; x < xb; x++) d[x] = cm[avg];
    }
#ifdef NAT_OW_TILE_CACHE
contact:
#endif
    /* a darker contact line where the block meets the ground */
    if (py + TILE - 1 >= oy && py + TILE - 1 < oy + oh)
        for (x = 0; x < TILE; x++) {
            int sx = px + x;
            if (sx >= ox && sx < ox + ow) {
                uint8_t *p = &nat_fb[(py + TILE - 1) * nat_w + sx];
                *p = doomo_colormap[3][NAT_OW_UNDER(p, sx, py + TILE - 1)];
            }
        }
}

static void blit_sprite(NatOw *o, const DoomoBillboard *b)
{
    const DoomoImage *img = b->img;
    int scale, w, h, x0, y0, x, y, lvl, sx0, sx1, sy0, sy1;
    uint64_t step_x;
    const uint8_t *cm, *pix;
    if (!img || !img->pix || !img->w || !img->h) return;
    /* Preserve fractional 8.8 billboard scales instead of truncating every
     * value below 2x to 1x. Round the destination extent, then sample by
     * destination extent to avoid missing the last source row/column. */
    scale = DOOMO_CLAMP(b->scale ? b->scale : 256, 64, 1024);
    w = DOOMO_MAX(1, (img->w * scale + 128) / 256);
    h = DOOMO_MAX(1, (img->h * scale + 128) / 256);
    DoomoOwContact contact = ow_contact_at(OV->map,b->x >> 16,b->y >> 16);
    x0 = ox + (int)((b->x >> 16) / UNITS_PER_PX) - scrollx - w / 2;
    y0 = oy + (int)((b->y >> 16) / UNITS_PER_PX) - scrolly - h - ow_contact_feet(contact,b->z >> 16);
    lvl = (b->flags & BB_FULLBRIGHT) ? 15 : DOOMO_CLAMP(day_level + b->light, 2, 15);
    cm = doomo_colormap[lvl];
    if (b->flags & BB_SHADOW) {
        int fy = oy + (int)((b->y >> 16) / UNITS_PER_PX) - scrolly - contact.surface_px;
        int half = ow_contact_radius(w/3+1,(b->z >> 16)-contact.floor_z), k;
        for (k = -1; k <= 0; k++)
            for (x = -half + (k ? 1 : 0); x <= half - (k ? 1 : 0); x++) {
                int sx = x0 + w / 2 + x, sy = fy + k;
                if (sx >= ox && sx < ox + ow && sy >= oy && sy < oy + oh) {
                    uint8_t *p = &nat_fb[sy * nat_w + sx];
                    *p = doomo_colormap[8][NAT_OW_UNDER(p, sx, sy)];
                }
            }
    }
    /* Only process the destination pixels inside the viewport.  For
     * oversized or mostly offscreen sprites this avoids scanning all the
     * invisible rows and columns; the separate ground shadow is retained. */
    sx0 = DOOMO_MAX(0, ox - x0);
    sx1 = DOOMO_MIN(w, ox + ow - x0);
    sy0 = DOOMO_MAX(0, oy - y0);
    sy1 = DOOMO_MIN(h, oy + oh - y0);
    if (sx0 >= sx1 || sy0 >= sy1) return;
    /* 40 fractional bits make nearest-neighbour destination-to-source
     * sampling exact for uint16 images at 0.25x..4x scale, replacing a
     * costly 64-bit division per pixel with one division per sprite. */
    pix = NAT_PIX(img->pix);
    if (!pix) return;
    if (w == img->w && h == img->h) {           /* 1:1, the usual case: no 64-bit sampling (the same texels) */
        for (y = sy0; y < sy1; y++) {
            int sy = y0 + y;
            const uint8_t *src = pix + y * img->w;
            uint8_t *d = &nat_fb[sy * nat_w + x0];
            for (x = sx0; x < sx1; x++) {
                uint8_t c = src[(b->flags & BB_FLIPX) ? img->w - 1 - x : x];
                if (!c) continue;
                if ((b->flags & BB_TRANSLUCENT) && ((x0 + x + sy) & 1)) continue;
                d[x] = cm[c];
            }
        }
        return;
    }
    step_x = (((uint64_t)img->w << 40) + (uint64_t)w - 1) / (uint64_t)w;
    for (y = sy0; y < sy1; y++) {
        int sy = y0 + y;
        const uint8_t *src = pix + ((uint64_t)y * img->h / (uint64_t)h) * img->w;
        uint64_t u = (uint64_t)sx0 * step_x;
        for (x = sx0; x < sx1; x++, u += step_x) {
            int sx = x0 + x, tx = (int)(u >> 40);
            uint8_t c;
            if (b->flags & BB_FLIPX) tx = img->w - 1 - tx;
            c = src[tx];
            if (!c) continue;
            if ((b->flags & BB_TRANSLUCENT) && ((sx + sy) & 1)) continue;
            nat_fb[sy * nat_w + sx] = cm[c];
        }
    }
}


/* the view's rectangle, scroll and light for v, and the cells it shows (t: tx0, ty0, tx1, ty1); 0: nothing to draw */
static int nat_ow_view(NatOw *o, const DoomoOverworldView *v, int *t)
{
    OV = v;
    ox = v->vw > 0 ? v->vx : 0;
    oy = v->vh > 0 ? v->vy : 0;
    ow = v->vw > 0 ? v->vw : nat_w;
    oh = v->vh > 0 ? v->vh : nat_h;
    if (ox < 0) { ow += ox; ox = 0; }
    if (oy < 0) { oh += oy; oy = 0; }
    if (ox + ow > nat_w) ow = nat_w - ox;
    if (oy + oh > nat_h) oh = nat_h - oy;
    if (ow <= 0 || oh <= 0) return 0;
    day_level = 5 + DOOMO_CLAMP(v->daylight, 0, 15) * 10 / 15;
    scrollx = (int)((v->cx >> 16) / UNITS_PER_PX) - ow / 2;
    scrolly = (int)((v->cy >> 16) / UNITS_PER_PX) - oh / 2;
    t[0] = (scrollx >= 0 ? scrollx / TILE : (scrollx - TILE + 1) / TILE) - 1;
    t[1] = (scrolly >= 0 ? scrolly / TILE : (scrolly - TILE + 1) / TILE) - 1;
    t[2] = t[0] + ow / TILE + 3;
    t[3] = t[1] + oh / TILE + 4;
    return 1;
}

/* a new frame for this drawing's memos */
static void nat_ow_frame(NatOw *o)
{
#ifdef NAT_OW_TILE_CACHE
    tc_now++;
#endif
    if (++tex_memo_now == 0) { memset(tex_memo_at, 0, sizeof tex_memo_at); tex_memo_now = 1; }
}

/* the ground on the platform's layer this frame: unless a night or tint colours the whole view (then in the frame) */
static int nat_ow_layer(const DoomoOverworldView *v)
{
#ifdef NAT_OW_GROUND_LAYER
    int tint = v->tint > TINT_NONE && v->tint < TINT_COUNT ? v->tint : TINT_NONE;
    return !(v->daylight < 8) && !(tint && DOOMO_CLAMP(v->tint_level, 0, 16));
#else
    (void)v;
    return 0;
#endif
}

/* the ground: on the layer (the whole view), or in the frame's rows oy .. oy+oh-1 */
static void nat_ow_ground(NatOw *o, const DoomoOverworldView *v, const int *t, int layer)
{
    const DoomoMap *m = v->map;
    int tx, ty;
    NAT_OW_PROF(o, 0);
#ifdef NAT_OW_GROUND_LAYER
    if (layer) NAT_OW_GROUND_BEGIN(ox, oy, ow, oh, scrollx, scrolly);
#else
    (void)layer;
#endif
    for (ty = t[1]; ty <= t[3]; ty++) {
        int py = oy + ty * TILE - scrolly;
        if (!layer && (py + TILE <= oy || py >= oy + oh)) continue;     /* (a row of another band) */
        for (tx = t[0]; tx <= t[2]; tx++) {
            const DoomoCell *c = map_cell_safe(m, tx, ty);
            int px = ox + tx * TILE - scrollx;
            int lvl = cell_level(o, c);
            if (c->wall) {
#ifdef NAT_OW_GROUND_LAYER
                if (layer) { ground_tile(o, tx, ty, px, py, c->floor_tex ? c->floor_tex : TEX_GRASS, lvl - 3, 0); continue; }
#endif
                tile_from_tex(o, px, py, c->floor_tex ? c->floor_tex : TEX_GRASS, lvl - 3, 0, 0);
                continue;
            }
            if (c->floor_h < 0) lvl -= 3;
            unsigned shadow = c->floor_h > 0 ? 0 :
                surface_floor_shadow(m, tx, ty, c->floor_h * DOOMO_HEIGHT_STEP);
#ifdef NAT_OW_GROUND_LAYER
            if (layer) { ground_tile(o, tx, ty, px, py, c->floor_tex, lvl, shadow); continue; }
#endif
            tile_from_tex(o, px, py, c->floor_tex, lvl, 0, shadow);
        }
    }
    NAT_OW_PROF(o, -1);
}

/* The ground when it is in the frame (ground), the raised blocks, the residents and the view's colours, in the frame's
 * rows y0 .. y1-1 only (the whole view: the view's rows). Two bands drawn by two NatOw at once give the same pixels as
 * one: each pixel is drawn by the band that holds it, in the same order. */
static void nat_ow_band(NatOw *o, const DoomoOverworldView *v, int y0, int y1, int ground)
{
    const DoomoMap *m = v->map;
    int t[4], tx, ty, i, n, si;
    nat_ow_frame(o);
    if (!m || !nat_ow_view(o, v, t)) return;
    if (y0 > oy) { int d = y0 - oy; oy += d; oh -= d; scrolly += d; }   /* the same places: oy - scrolly is kept */
    if (oy + oh > y1) oh = y1 - oy;
    if (oh <= 0) return;
    if (ground) nat_ow_ground(o, v, t, 0);

    /* sort sprites by feet y */
    n = v->sprites ? DOOMO_MIN(v->sprite_count, 256) : 0;
    for (i = 0; i < n; i++) {
        int j = i;
        while (j > 0 && v->sprites[order[j - 1]].y > v->sprites[i].y) {
            order[j] = order[j - 1];
            j--;
        }
        order[j] = (int16_t)i;
    }

    /* raised things row by row, sprites interleaved by their feet */
    si = 0;
    NAT_OW_PROF(o, 2);
    for (ty = t[1]; ty <= t[3]; ty++) {
        int32_t row_bottom = (int32_t)(ty + 1) * DOOMO_CELL_UNITS;
        int py = oy + ty * TILE - scrolly;
        if (py + TILE > oy && py - TILE < oy + oh)    /* (a block reaches at most a tile above its cell) */
            for (tx = t[0]; tx <= t[2]; tx++) {
                const DoomoCell *c = map_cell_safe(m, tx, ty);
                int px = ox + tx * TILE - scrollx;
                int lvl;
                if (c->wall) {
                    int h = c->ceil_h > c->floor_h ? DOOMO_CLAMP((c->ceil_h - c->floor_h) * 2, 6, 14) : BLOCK_H;
                    lvl = cell_level(o, c);
                    block_front(o, px, py, c->wall, lvl, h);
                    tile_from_tex(o, px, py, c->floor_tex ? c->floor_tex : c->wall, lvl + 1, h, 0);
                } else if (c->floor_h > 0) {
                    int lift = DOOMO_MIN(c->floor_h * 2, 8);
                    lvl = cell_level(o, c);
                    block_front(o, px, py, c->floor_tex, lvl, lift);
                    tile_from_tex(o, px, py, c->floor_tex, lvl + 1, lift, 0);
                }
            }
        while (si < n && (v->sprites[order[si]].y >> 16) < row_bottom) {
            NAT_OW_PROF(o, 1);
            blit_sprite(o, &v->sprites[order[si]]);
            NAT_OW_PROF(o, -1);
            si++;
        }
    }
    NAT_OW_PROF(o, -1);
    while (si < n) blit_sprite(o, &v->sprites[order[si++]]);

    /* Uniform night and atmosphere colours, in their original order.
     * Only the world viewport is transformed: HUD/dialogue and other views
     * retain their own palette. Transparency remains source coverage. */
    {
        int night = v->daylight < 8 ? (8 - v->daylight) * 2 : 0;
        int tint = v->tint > TINT_NONE && v->tint < TINT_COUNT ? v->tint : TINT_NONE;
        int strength = tint ? DOOMO_CLAMP(v->tint_level, 0, 16) : 0;
        if (night || strength) {
            NAT_OW_PROF(o, 3);
            const uint8_t *nm = palette_tint_blend(TINT_NIGHT, night);
            const uint8_t *tm = palette_tint_blend(tint, strength);
            uint8_t map[256];                    /* both steps in one table (the same colours) */
            typedef uint32_t __attribute__((may_alias)) ow_u32;
            int y, x;
            for (x = 0; x < 256; x++) {
                uint8_t c = (uint8_t)x;
                if (night) c = nm[c];
                if (strength) c = tm[c];
                map[x] = c;
            }
            for (y = oy; y < oy + oh; y++) {
                uint8_t *p = &nat_fb[y * nat_w + ox], *e = p + ow;
                while (p < e && ((uintptr_t)p & 3)) { *p = map[*p]; p++; }
                for (; p + 4 <= e; p += 4) {         /* four pixels a word: the byte order does not matter here */
                    uint32_t w = *(ow_u32 *)(void *)p;
                    *(ow_u32 *)(void *)p = (uint32_t)map[w & 255] | (uint32_t)map[(w >> 8) & 255] << 8 |
                                           (uint32_t)map[(w >> 16) & 255] << 16 | (uint32_t)map[w >> 24] << 24;
                }
                while (p < e) { *p = map[*p]; p++; }
            }
            NAT_OW_PROF(o, -1);
        }
    }
}

static NatOw ow_main_ctx;
#ifdef NAT_OW_TILE_CACHE
static NatOwTile ow_main_tiles[TC_N] NAT_OW_TILE_CACHE_SECTION;
#endif
#ifdef NAT_OW_SPLIT
/* (a platform option) the bands drawn by the platform: NAT_OW_SPLIT(o, v, ground) calls nat_ow_band() for its rows, o
 * for the first ones, NatOw of its own for the others (the platform defines it after this file) */
static void NAT_OW_SPLIT(NatOw *o, const DoomoOverworldView *v, int ground);
#endif

void plat_overworld(const DoomoOverworldView *v)
{
    NatOw *o = &ow_main_ctx;
    int t[4], layer;
    nat_calls[NC_VIEW]++;
    if (!v) return;
    o->main = 1;
#ifdef NAT_OW_TILE_CACHE
    tc = ow_main_tiles;
#endif
    nat_ow_frame(o);
    if (!nat_ow_view(o, v, t)) return;
    if (!v->map) { plat_rect(ox, oy, ow, oh, PAL_RAMP(RAMP_GRASS, 5)); return; }
    layer = nat_ow_layer(v);
    if (layer) nat_ow_ground(o, v, t, 1);              /* (the layer: the whole view first) */
#ifdef NAT_OW_SPLIT
    NAT_OW_SPLIT(o, v, !layer);
#else
    nat_ow_band(o, v, oy, oy + oh, !layer);
#endif
}

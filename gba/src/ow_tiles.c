/* ow_tiles.c - the world of a tile-mode overworld frame (owner: gba; G5,
 * canvas_int.h, docs/GBA.md section 6b).
 *
 * BG2 shows the world as 16x16 cell composites: what the Mode 4 renderer
 * (overworld.c) leaves in a cell's 16x16 screen square before any
 * billboard is drawn. That is a function of the cell and the cell below
 * it only:
 *   - ground (no wall, floor_h <= 0): its lit tile (pits 3 levels darker)
 *   - raised (a wall, or floor_h > 0): its top's rows h..15 (the top is
 *     lifted by h), then the front face (h rows at the bottom, 4 levels
 *     darker) with the dark contact line on its last row
 *   - then, if the cell below is raised by hb, that cell's lifted top
 *     covers this cell's bottom hb rows (drawn later in Mode 4: rows go
 *     top to bottom)
 * The pieces come from lit_cached() (ow_lit), so a composite is the Mode 4
 * pixels byte for byte, dither included (it is anchored to the cell).
 * Composites are cached in VRAM (36 slots of 4 tiles); a slot the screen
 * shows (used by the last shown frame) is never rewritten.
 *
 * The billboards (ow_obj.c, G6) are OBJs over this world, in Mode 4
 * order. In Mode 4 a billboard is drawn right after the raised row its
 * feet are in, so the raised cells of the rows below it (their top and
 * front: x [px, px+16), y [py - h, py + 16)) paint over it; in its OBJ
 * tiles (or in the canvas, for one that gets no OBJ) those parts are
 * cleared (occluders: the lift grid below), which leaves exactly the Mode
 * 4 pixels.
 */
#include "canvas_int.h"
#include "ow_int.h"
#include "doomo/textures.h"
#include "doomo/palette.h"
#include "doomo/map.h"
#include "doomo/ow_roof.h"

#define TILE 16
#define UNITS_PER_PX (DOOMO_CELL_UNITS / TILE)

/* a cell's lift (raised: front face height = top lift), 0 = ground */
static int cell_lift(const DoomoCell *c)
{
    if (c->wall)
        return c->ceil_h > c->floor_h ? DOOMO_CLAMP((c->ceil_h - c->floor_h) * 2, 6, 14) : OW_BLOCK_H;
    if (c->floor_h > 0) return DOOMO_MIN(c->floor_h * 2, 8);
    return 0;
}

static int clamp_lvl(int l) { return l < 0 ? 0 : l > 15 ? 15 : l; }

/* the composite's description (what lit tiles it is made of) */
typedef struct CompDesc {
    int tex_a, lvl_a, h;           /* ground (h = 0) or front face     */
    int tex_t, lvl_t;              /* raised: the top                  */
    int tex_b, lvl_b, hb;          /* the raised cell below: its top   */
    int roof_t, roof_b;            /* OW_ROOF_* bits of this cell / below */
} CompDesc;

/* the last few exact roofs found (doomo_roof_exact), and long flat runs:
 * a cell inside one with its key needs no scan (the Mode 4 frames ask
 * every frame) */
#define ROOF_CACHE 12
static struct { const DoomoMapDef *def; DoomoRoof r; } roof_cache[ROOF_CACHE];
static uint8_t roof_cache_next, roof_cache_hit;

static int roof_find(const DoomoMap *m, int cx, int cy, DoomoRoof *r)
{
    const DoomoCell *c;
    int i;
    if ((unsigned)cx >= m->w || (unsigned)cy >= m->h) return OWROOF_NONE;
    c = &m->cells[cy * m->w + cx];
    if (!doomo_roof_wall_ok(c->wall) || c->ceil_h <= c->floor_h) return OWROOF_NONE;
    if (doomo_roof_flat_tex(c->floor_tex) || c->ceil_h - c->floor_h < DOOMO_ROOF_MIN_H) return OWROOF_FLAT;
    /* the last hit first: neighbouring cells share a roof */
    for (i = 0; i < ROOF_CACHE; i++) {
        int e = i ? i - 1 + (i - 1 >= roof_cache_hit) : roof_cache_hit;
        const DoomoRoof *k = &roof_cache[e].r;
        if (cx >= k->x0 && cx <= k->x1 && cy >= k->y0 && cy <= k->y1 && k->kind &&
            roof_cache[e].def == m->def && doomo_roof_same(&m->cells[k->y0 * m->w + k->x0], c)) {
            roof_cache_hit = (uint8_t)e;
            *r = *k;
            return r->kind;
        }
    }
    {
        int kind = doomo_roof_at(m, cx, cy, r);
        DoomoRoof keep = *r;
        int ok = kind >= OWROOF_GABLE_X && doomo_roof_exact(m, r);
        /* a run too long for a gable (the Unity Stage, a terrace): every
         * cell of its row (or column) run is flat as well */
        if (kind == OWROOF_FLAT && r->x1 - r->x0 + 1 > DOOMO_ROOF_MAX_SPAN) {
            /* the scan stopped at the limit: keep the whole run, so that
             * one entry answers for the row however the view scrolls */
            while (keep.x0 > 0 && doomo_roof_same(c, &m->cells[cy * m->w + keep.x0 - 1])) keep.x0--;
            while (keep.x1 + 1 < m->w && doomo_roof_same(c, &m->cells[cy * m->w + keep.x1 + 1])) keep.x1++;
            keep.y0 = keep.y1 = (uint8_t)cy;
            ok = 1;
        } else if (kind == OWROOF_FLAT && r->y1 - r->y0 + 1 > DOOMO_ROOF_MAX_SPAN) {
            while (keep.y0 > 0 && doomo_roof_same(c, &m->cells[(keep.y0 - 1) * m->w + cx])) keep.y0--;
            while (keep.y1 + 1 < m->h && doomo_roof_same(c, &m->cells[(keep.y1 + 1) * m->w + cx])) keep.y1++;
            keep.x0 = keep.x1 = (uint8_t)cx;
            ok = 1;
        }
        if (ok) {
            roof_cache[roof_cache_next].def = m->def;
            roof_cache[roof_cache_next].r = keep;
            roof_cache_next = (uint8_t)((roof_cache_next + 1) % ROOF_CACHE);
        }
        return kind;
    }
}

/* the roof over a raised cell, as its top shows it (ow_int.h) */
int ow_roof_bits(const DoomoMap *m, int cx, int cy)
{
    DoomoRoof r;
    int side, bits;
    if (roof_find(m, cx, cy, &r) < OWROOF_GABLE_X) return 0;
    side = doomo_roof_side(&r, cx, cy);
    bits = side | OW_ROOF_EAVE;
    if (r.kind == OWROOF_GABLE_X && side == OWROOF_SIDE_LIT && cy > r.y0 &&
        doomo_roof_side(&r, cx, cy - 1) == OWROOF_SIDE_SHADE)
        bits |= OW_ROOF_RIDGE;
    if (r.kind == OWROOF_GABLE_Y && side == OWROOF_SIDE_SHADE && cx > r.x0 &&
        doomo_roof_side(&r, cx - 1, cy) == OWROOF_SIDE_LIT)
        bits |= OW_ROOF_CREASE;
    if (cx == r.x0) bits |= OW_ROOF_VERGE_W;
    if (cx == r.x1) bits |= OW_ROOF_VERGE_E;
    return bits;
}

/* (Mode 4) ow_roof_bits of a row's raised cells, 0 for a raised floor:
 * bits[k] for cell txa + k, for every bit k of mask. Returns the cells with
 * any. Neighbours under one roof share the lookup: an exact roof or long
 * flat run from the cache, or a cell that is flat by itself (greenery, a
 * factory, a low wall), whose equals all are. */
ROM_COLD uint32_t ow_roof_row(const DoomoMap *m, int txa, int ty, uint32_t mask, uint8_t *bits)
{
    const DoomoCell *c;
    uint32_t bit, some = 0, ref = 0;        /* ref: the last looked-up cell's wall, roof and floor height */
    int cx, left = 0, right = -1, ceil = 0; /* the cells that may share its answer, its eave */
    int base = 0;
    if ((unsigned)ty >= m->h) {
        for (; mask; mask >>= 1) *bits++ = 0;
        return 0;
    }
    c = &m->cells[ty * m->w] + txa;
    for (cx = txa, bit = 1; mask; cx++, c++, bits++, bit <<= 1, mask >>= 1) {
        uint32_t key;
        int b;
        if (!(mask & 1)) continue;
        if ((unsigned)cx >= m->w) { *bits = 0; continue; }
        key = *(const uint32_t *)(const void *)c & 0xFF00FFFFu;     /* cells are word aligned */
        if (key == ref && cx <= right && c->ceil_h == ceil) {
            if (!base) { *bits = 0; continue; }
            b = base;
            if (cx == left) b |= OW_ROOF_VERGE_W;
            if (cx == right) b |= OW_ROOF_VERGE_E;
        } else {
            if (!c->wall) { *bits = 0; continue; }
            b = ow_roof_bits(m, cx, ty);
            ref = key;
            ceil = c->ceil_h;
            base = b & ~(OW_ROOF_VERGE_W | OW_ROOF_VERGE_E);
            right = -1;
            if (!doomo_roof_wall_ok(c->wall) || ceil <= c->floor_h || doomo_roof_flat_tex(c->floor_tex) ||
                ceil - c->floor_h < DOOMO_ROOF_MIN_H) {
                right = m->w;               /* flat by itself: so is every equal cell */
            } else {
                /* only a cache entry is known to hold for its whole row;
                 * a north-south roof's sides differ along the row */
                const DoomoRoof *e = &roof_cache[roof_cache_hit].r;
                if (roof_cache[roof_cache_hit].def == m->def && e->kind && e->kind != OWROOF_GABLE_Y &&
                    (e->kind == OWROOF_GABLE_X) == (b != 0) && cx >= e->x0 && cx <= e->x1 && ty >= e->y0 &&
                    ty <= e->y1 && doomo_roof_same(&m->cells[e->y0 * m->w + e->x0], c)) {
                    left = e->x0;
                    right = e->x1;
                }
            }
        }
        *bits = (uint8_t)b;
        if (b) some |= bit;
    }
    return some;
}

static int roof_lvl(int lvl, int bits)
{
    return (bits & OW_ROOF_SIDE) == OWROOF_SIDE_SHADE ? lvl - OW_ROOF_SHADE : lvl;
}

static void describe(const DoomoMap *m, int cx, int cy, CompDesc *d)
{
    const DoomoCell *c = ow_cell(m, cx, cy), *b = ow_cell(m, cx, cy + 1);
    int lvl = ow_cell_level(c);
    d->roof_t = d->roof_b = 0;
    d->h = cell_lift(c);
    if (!d->h) {
        d->tex_a = c->floor_tex;
        d->lvl_a = clamp_lvl(c->floor_h < 0 ? lvl - 3 : lvl);
        d->tex_t = 0; d->lvl_t = 0;
    } else {
        d->tex_a = c->wall ? c->wall : c->floor_tex;
        d->lvl_a = DOOMO_CLAMP(lvl - 4, 1, 15);
        d->tex_t = c->wall ? (c->floor_tex ? c->floor_tex : c->wall) : c->floor_tex;
        d->roof_t = ow_roof_bits(m, cx, cy);
        d->lvl_t = clamp_lvl(roof_lvl(lvl + 1, d->roof_t));
    }
    d->hb = cell_lift(b);
    if (d->hb) {
        d->tex_b = b->wall ? (b->floor_tex ? b->floor_tex : b->wall) : b->floor_tex;
        d->roof_b = ow_roof_bits(m, cx, cy + 1);
        d->lvl_b = clamp_lvl(roof_lvl(ow_cell_level(b) + 1, d->roof_b));
    } else {
        d->tex_b = 0; d->lvl_b = 0;
    }
}

static void unlink_slot(CvMeta *M, int s)
{
    CvComp *c = &M->comp[s];
    int8_t *p;
    if (!c->live) return;
    p = &M->hash[c->h];
    while (*p >= 0) {
        if (*p == s) { *p = c->next; break; }
        p = &M->comp[(int)*p].next;
    }
    c->live = 0;
}

/* a gable roof's verge trim down the first / last column of n top rows */
static void roof_verges(uint8_t *p, int n, int bits)
{
    const uint8_t *cm = doomo_colormap[OW_ROOF_TRIM];
    int y;
    if (bits & OW_ROOF_VERGE_W)
        for (y = 0; y < n; y++) p[y * TILE] = cm[p[y * TILE]];
    if (bits & OW_ROOF_VERGE_E)
        for (y = 0; y < n; y++) p[y * TILE + TILE - 1] = cm[p[y * TILE + TILE - 1]];
}

/* the 16x16 pixels into VRAM slot s (4 tiles, quadrant q = qy * 2 + qx) */
static void build(int s, const CompDesc *d)
{
    uint32_t pix[TILE * TILE / 4];
    uint8_t *p = (uint8_t *)pix;
    int y, x;
    if (!d->h) {
        memcpy(p, ow_lit(d->tex_a, d->lvl_a, 0), TILE * TILE);
    } else {
        const uint8_t *cm3 = doomo_colormap[3];
        /* the top: tile rows h..15 at cell rows 0..15-h */
        memcpy(p, ow_lit(d->tex_t, d->lvl_t, 0) + d->h * TILE, (size_t)(TILE - d->h) * TILE);
        /* the front face: its rows 0..h-1 at cell rows 16-h..15, the
         * contact line darkening its last row */
        memcpy(p + (TILE - d->h) * TILE, ow_lit(d->tex_a, d->lvl_a, d->h), (size_t)d->h * TILE);
        for (x = 0; x < TILE; x++) p[(TILE - 1) * TILE + x] = cm3[p[(TILE - 1) * TILE + x]];
        /* a gable roof: the eaves' shadow on the face's first row; a
         * north-south ridge along the top's first column (the top's
         * first rows, and an east-west ridge, are in the cell above's
         * composite: the lifted top of its cell below) */
        if (d->roof_t & OW_ROOF_EAVE)
            for (x = 0; x < TILE; x++) p[(TILE - d->h) * TILE + x] = cm3[p[(TILE - d->h) * TILE + x]];
        if (d->roof_t & OW_ROOF_CREASE)
            for (y = 0; y < TILE - d->h; y++) p[y * TILE] = cm3[p[y * TILE]];
        roof_verges(p, TILE - d->h, d->roof_t);
    }
    if (d->hb) { /* the lifted top of the cell below: its rows 0..hb-1 */
        const uint8_t *cm3 = doomo_colormap[3];
        uint8_t *q = p + (TILE - d->hb) * TILE;
        memcpy(q, ow_lit(d->tex_b, d->lvl_b, 0), (size_t)d->hb * TILE);
        if (d->roof_b & OW_ROOF_RIDGE)
            for (x = 0; x < TILE; x++) q[x] = cm3[q[x]];
        if (d->roof_b & OW_ROOF_CREASE)
            for (y = 0; y < d->hb; y++) q[y * TILE] = cm3[q[y * TILE]];
        roof_verges(q, d->hb, d->roof_b);
    }
    {
        volatile uint32_t *dst = (volatile uint32_t *)(CV_VRAM + CV_COMP_TILE(s) * 64u);
        int q;
        for (q = 0; q < 4; q++)
            for (y = 0; y < 8; y++) {
                const uint32_t *row = pix + ((q >> 1) * 8 + y) * (TILE / 4) + (q & 1) * 2;
                *dst++ = row[0];
                *dst++ = row[1];
            }
    }
}

/* cv_world_map's cache miss: a slot neither the shown frame (cv.frame - 1)
 * nor this one uses, keyed k (hash h), built; -1 = none free */
int ow_comp_miss(const DoomoMap *m, int cx, int cy, const uint32_t *k, uint32_t h)
{
    CvMeta *M = cv_meta;
    CompDesc d;
    int s, best = -1;
    for (s = 0; s < CV_COMP_N; s++) {
        const CvComp *c = &M->comp[s];
        if (!c->live) { best = s; break; }
        if (c->last + 1u >= cv.frame) continue;
        if (best < 0 || c->last < M->comp[best].last) best = s;
    }
    if (best < 0) return -1;
    unlink_slot(M, best);
    memcpy(M->comp[best].k, k, sizeof(M->comp[best].k));
    M->comp[best].last = cv.frame;
    M->comp[best].live = 1;
    M->comp[best].h = (uint8_t)h;
    M->comp[best].next = M->hash[h];
    M->hash[h] = (int8_t)best;
    describe(m, cx, cy, &d);
    build(best, &d);
    return best;
}

/* ---- the world map pass ------------------------------------------------------ *
 * Every visible cell's composite slot into the map shadow and the lift grid;
 * a cache miss builds the composite (ow_comp_miss). THUMB in ROM: a frame
 * whose cells, scroll origin and key state match the last pass's signature
 * only checks that. 0 = a miss found no free slot. */
static inline uint32_t khash(const uint32_t *k)
{
    uint32_t h = k[0] ^ (k[1] * 3u) ^ (k[2] * 5u) ^ (k[3] * 7u) ^ (k[4] * 0x9E3779B1u) ^ (k[5] * 0x85EBCA6Bu);
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    return (h >> 26) & 63;
}

static inline const DoomoCell *cellp(const DoomoMap *m, int x, int y)
{
    if ((unsigned)x < (unsigned)m->w && (unsigned)y < (unsigned)m->h) return &m->cells[y * m->w + x];
    return ow_cell(m, x, y);
}

/* overworld.c: front face height = top lift of a raised cell, 0 = ground */
static inline int lift_of(const DoomoCell *c)
{
    if (c->wall) {
        int h = (c->ceil_h - c->floor_h) * 2;
        if (c->ceil_h <= c->floor_h) return 10;   /* OW_BLOCK_H */
        return h < 6 ? 6 : h > 14 ? 14 : h;
    }
    if (c->floor_h > 0) return c->floor_h * 2 < 8 ? c->floor_h * 2 : 8;
    return 0;
}

static inline uint32_t raw0(const DoomoCell *c)
{
    return (uint32_t)c->wall | ((uint32_t)c->floor_tex << 8) | ((uint32_t)c->ceil_tex << 16) |
           ((uint32_t)(uint8_t)c->floor_h << 24);
}
static inline uint32_t raw1(const DoomoCell *c)
{
    return (uint32_t)(uint8_t)c->ceil_h | ((uint32_t)c->light << 8) | ((uint32_t)c->flags << 16) |
           ((uint32_t)c->tag << 24);
}
static inline int animated(const CvMeta *M, unsigned t)
{
    if (t >= 64) t = 0;
    return (M->anim_mask[t >> 5] >> (t & 31)) & 1;
}

/* the roof bits (ow_roof_bits) of the raised walls over the world pass's
 * cells, kept across passes: a pass that only scrolled computes just the
 * cells it newly shows (a pass after a new animation frame, none) */
static void roof_grid(const DoomoMap *m, int gx0, int gy0, int gw, int gh)
{
    CvMeta *M = cv_meta;
    uint8_t keep[CV_GRID_H][CV_GRID_W];
    int dx = gx0 - M->rx0, dy = gy0 - M->ry0, x, y;
    int reuse = M->rvalid && M->rmap == (const void *)m->def && M->rw == m->w;
    if (reuse && !dx && !dy && M->rgw == gw && M->rgh == gh) return;
    if (reuse) memcpy(keep, M->roof, sizeof(keep));
    for (y = 0; y < gh; y++)
        for (x = 0; x < gw; x++) {
            int ox = x + dx, oy = y + dy;
            const DoomoCell *c;
            if (reuse && (unsigned)ox < M->rgw && (unsigned)oy < M->rgh) {
                M->roof[y][x] = keep[oy][ox];
                continue;
            }
            c = cellp(m, gx0 + x, gy0 + y);
            M->roof[y][x] = (uint8_t)(c->wall && lift_of(c) ? ow_roof_bits(m, gx0 + x, gy0 + y) : 0);
        }
    M->rx0 = (int16_t)gx0; M->ry0 = (int16_t)gy0;
    M->rgw = (uint8_t)gw; M->rgh = (uint8_t)gh;
    M->rmap = (const void *)m->def; M->rw = m->w;
    M->rvalid = 1;
}

static int world_map(const DoomoMap *m, uint32_t g)
{
    CvMeta *M = cv_meta;
    const int mx0 = cv.sx >> 3, my0 = cv.sy >> 3;
    const int cx0 = mx0 >> 1, cy0 = my0 >> 1, cx1 = (mx0 + 30) >> 1, cy1 = (my0 + CV_WMAP_H - 1) >> 1;
    int cx, cy;
    uint32_t sa = 2166136261u ^ g, sb = (uint32_t)mx0 * 65599u + (uint32_t)my0 + M->anim_epoch * 31u;
    uint32_t used0 = 0, used1 = 0;
    /* the signature of everything the map pass reads: the cells (and the
     * row below), the scroll origin, the key state. Unchanged (the camera
     * moved less than a tile, nothing changed): the last pass stands; its
     * slots are this frame's too. */
    for (cy = cy0; cy <= cy1 + 1; cy++) {
        if (cy >= 0 && cy < m->h && cx0 >= 0 && cx1 < m->w && !((uintptr_t)m->cells & 3)) {
            /* in the map: the row's cells as aligned words (8 B a cell) */
            const uint32_t *w = (const uint32_t *)(const void *)&m->cells[cy * m->w + cx0];
            int n = (cx1 - cx0 + 1) * 2, k;
            for (k = 0; k < n; k++) {
                sa = (sa ^ w[k]) * 16777619u;
                sb = sb * 33u + w[k];
            }
            continue;
        }
        for (cx = cx0; cx <= cx1; cx++) {
            const DoomoCell *c = cellp(m, cx, cy);
            uint32_t r0 = raw0(c), r1 = raw1(c);
            sa = (sa ^ r0) * 16777619u;
            sa = (sa ^ r1) * 16777619u;
            sb = sb * 33u + r0 + (r1 << 3);
        }
    }
    if (M->wvalid && M->wsig[0] == sa && M->wsig[1] == sb) {
        for (cx = 0; cx < CV_COMP_N; cx++)
            if ((cx < 32 ? M->wused[0] >> cx : M->wused[1] >> (cx - 32)) & 1) M->comp[cx].last = cv.frame;
        return 1;
    }
    M->wvalid = 0;
    M->gx0 = (int16_t)cx0;
    M->gy0 = (int16_t)cy0;
    M->gw = (uint8_t)(cx1 - cx0 + 1);
    M->gh = (uint8_t)(cy1 - cy0 + 2);
    roof_grid(m, cx0, cy0, M->gw, M->gh);
    for (cy = cy0; cy <= cy1 + 1; cy++)
        for (cx = cx0; cx <= cx1; cx++)
            M->lift[cy - cy0][cx - cx0] = (uint8_t)lift_of(cellp(m, cx, cy));
    for (cy = cy0; cy <= cy1; cy++)
        for (cx = cx0; cx <= cx1; cx++) {
            const DoomoCell *c = cellp(m, cx, cy);
            uint32_t k[6], h, t;
            int s, q, an;
            k[0] = raw0(c);
            k[1] = raw1(c);
            an = animated(M, c->wall) | animated(M, c->floor_tex);
            if (M->lift[cy - cy0 + 1][cx - cx0]) {
                const DoomoCell *b = cellp(m, cx, cy + 1);
                k[2] = raw0(b);
                k[3] = raw1(b);
                an |= animated(M, b->wall) | animated(M, b->floor_tex);
            } else {
                k[2] = k[3] = 0;
            }
            /* roofs (ow_roof_bits, 7 bits): this cell's in bits 20..26 of
             * k[4], the cell below's in bits 24..30 of k[5] */
            k[4] = g | (uint32_t)M->roof[cy - cy0][cx - cx0] << 20;
            k[5] = an ? M->anim_epoch & 0xFFFFFFu : 0;
            if (M->lift[cy - cy0 + 1][cx - cx0]) k[5] |= (uint32_t)M->roof[cy - cy0 + 1][cx - cx0] << 24;
            h = khash(k);
            for (s = M->hash[h]; s >= 0; s = M->comp[s].next) {
                const uint32_t *ck = M->comp[s].k;
                if (ck[0] == k[0] && ck[1] == k[1] && ck[2] == k[2] && ck[3] == k[3] && ck[4] == k[4] &&
                    ck[5] == k[5])
                    break;
            }
            if (s >= 0) M->comp[s].last = cv.frame;
            else if ((s = ow_comp_miss(m, cx, cy, k, h)) < 0) return 0;
            if (s < 32) used0 |= 1u << s;
            else used1 |= 1u << (s - 32);
            t = CV_COMP_TILE(s);
            for (q = 0; q < 4; q++) {
                int wx = 2 * cx + (q & 1) - mx0, wy = 2 * cy + (q >> 1) - my0;
                if ((unsigned)wx < 31u && (unsigned)wy < (unsigned)CV_WMAP_H)
                    M->wmap[wy * CV_WMAP_W + wx] = (uint16_t)(t + (uint32_t)q);
            }
        }
    for (cy = 0; cy < CV_WMAP_H; cy++) M->wmap[cy * CV_WMAP_W + 31] = CV_ZERO_TILE;
    M->wsig[0] = sa;
    M->wsig[1] = sb;
    M->wused[0] = used0;
    M->wused[1] = used1;
    M->wvalid = 1;
    return 1;
}


DOOMO_STATIC_ASSERT(sizeof(CvMeta) <= CV_META_MAX, cv_meta_fits_the_lower_half);

int ow_tiles_world(const DoomoMap *m)
{
    CvMeta *M = cv_meta;
    int i;
    if (!cv.meta_ok) {
        if (cv.mode != CV_SPARSE) return 0;     /* the shown slots are unknown */
        for (i = 0; i < CV_COMP_N; i++) { M->comp[i].live = 0; M->comp[i].last = 0; M->comp[i].next = -1; }
        for (i = 0; i < 64; i++) M->hash[i] = -1;
        M->anim_mask[0] = M->anim_mask[1] = 0;
        for (i = 1; i < TEX_COUNT; i++)
            if (texture_is_animated(i)) {
                M->anim_mask[i >> 5] |= 1u << (i & 31);
                M->anim_px[i] = 0;
            }
        M->anim_epoch = 1;
        M->wvalid = 0;                          /* the slots are gone: no skip */
        M->rvalid = 0;                          /* and the roof grid */
        cv.meta_ok = 1;
    }
    /* animated textures: a new frame of any of them is a new epoch (the
     * composites that use one are keyed by it) */
    {
        int changed = 0;
        for (i = 1; i < TEX_COUNT; i++)
            if ((M->anim_mask[i >> 5] >> (i & 31)) & 1) {
                const uint8_t *px = texture_pixels(i, owf.time);
                if (px != M->anim_px[i]) { M->anim_px[i] = px; changed = 1; }
            }
        if (changed) M->anim_epoch++;
    }
    cv.sx = (int16_t)owf.scrollx;
    cv.sy = (int16_t)owf.scrolly;
    /* the rest of the key: daylight (cell levels) and the night / tint
     * dither state of the lit tiles */
    return world_map(m, ow_tint_state() | ((uint32_t)owf.day_level << 16) | 0x80000000u);
}
/* ---- billboards: ow_obj.c (G6) ---- */

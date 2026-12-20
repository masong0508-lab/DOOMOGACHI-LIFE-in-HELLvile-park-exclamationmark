/* ow_roof.h - the roof over an overworld building cell (shared by every
 * port's town view; docs/ROOFS.md).
 *
 * A map draws a building as solid cells: `wall` is the wall texture,
 * `floor_tex` the roof, `ceil_h` the eave height. A building is a run of
 * such cells with the same roof texture and heights (door cells carry the
 * building's roof). Most of them get a gable roof: two slopes meeting at a
 * ridge along the longer side, gable ends on the short sides, eaves that
 * overhang the walls. Industrial roofs (metal, grates, chains, the Wall,
 * the vape fog) and long thin runs stay flat.
 *
 * Every port asks per cell, so no table is kept: doomo_roof_at() scans
 * the cell's row and column (at most 2 x DOOMO_ROOF_MAX_SPAN cells).
 * The span is the run through this cell, so for a rectangle every cell
 * agrees on it.
 */
#ifndef DOOMO_OW_ROOF_H
#define DOOMO_OW_ROOF_H
#include "doomo/map.h"
#include "doomo/textures.h"

enum { OWROOF_NONE, OWROOF_FLAT, OWROOF_GABLE_X, OWROOF_GABLE_Y };   /* X: ridge runs east-west */

#define DOOMO_ROOF_MAX_SPAN 12          /* longer runs (the Wall) stay flat */
#define DOOMO_ROOF_OVERHANG 6           /* eaves past the walls, world units */
#define DOOMO_ROOF_MIN_H    6           /* lower walls (fences, stalls) stay flat, x height steps */

typedef struct DoomoRoof {
    uint8_t kind;                       /* ROOF_*                                */
    uint8_t x0, y0, x1, y1;             /* the roof's span in cells (inclusive)  */
    int16_t eave;                       /* eave height, world units              */
    int16_t rise;                       /* ridge above the eave, world units     */
} DoomoRoof;

/* Solid cells that are greenery or fortification, never a building. */
static inline int doomo_roof_wall_ok(int wall)
{
    switch (wall) {
    case 0: case TEX_TREE: case TEX_HEDGE: case TEX_PICKET_FENCE:
    case TEX_VAPE_CLOUD_WALL: case TEX_CHAINS:
        return 0;
    default:
        return 1;
    }
}

/* Roof textures that stay flat (factories, the forge, the arena). */
static inline int doomo_roof_flat_tex(int tex)
{
    switch (tex) {
    case TEX_RUST_METAL: case TEX_TECH_PANEL: case TEX_GRATE: case TEX_CHAINS:
    case TEX_METAL_FLOOR: case TEX_BLOOD_BRICK: case TEX_VAPE_CLOUD_WALL:
    case TEX_HEDGE: case TEX_TREE:
        return 1;
    default:
        return 0;
    }
}

static inline int doomo_roof_same(const DoomoCell *a, const DoomoCell *b)
{
    return doomo_roof_wall_ok(b->wall) && b->floor_tex == a->floor_tex &&
           b->ceil_h == a->ceil_h && b->floor_h == a->floor_h;
}

/* The roof over cell (cx, cy); OWROOF_NONE for an open cell, greenery or
 * a cell outside the map. Returns r->kind. A flat roof's span is only
 * known as far as the scan went (an industrial roof: the cell itself);
 * ports draw it per cell as before. */
static inline int doomo_roof_at(const DoomoMap *m, int cx, int cy, DoomoRoof *r)
{
    const DoomoCell *c;
    int x0 = cx, x1 = cx, y0 = cy, y1 = cy, w, h, half;
    const int lim = DOOMO_ROOF_MAX_SPAN;
    r->kind = OWROOF_NONE;
    if (!m || (unsigned)cx >= m->w || (unsigned)cy >= m->h) return OWROOF_NONE;
    c = &m->cells[cy * m->w + cx];
    if (!doomo_roof_wall_ok(c->wall) || c->ceil_h <= c->floor_h) return OWROOF_NONE;
    r->x0 = r->x1 = (uint8_t)cx; r->y0 = r->y1 = (uint8_t)cy;
    r->eave = (int16_t)(c->ceil_h * DOOMO_HEIGHT_STEP);
    r->rise = 0;
    r->kind = OWROOF_FLAT;
    if (doomo_roof_flat_tex(c->floor_tex) || c->ceil_h - c->floor_h < DOOMO_ROOF_MIN_H) return OWROOF_FLAT;
    /* the runs through the cell; a run past the limit stays flat */
    while (x0 > 0 && x1 - x0 < lim && doomo_roof_same(c, &m->cells[cy * m->w + x0 - 1])) x0--;
    while (x1 + 1 < m->w && x1 - x0 < lim && doomo_roof_same(c, &m->cells[cy * m->w + x1 + 1])) x1++;
    while (y0 > 0 && y1 - y0 < lim && doomo_roof_same(c, &m->cells[(y0 - 1) * m->w + cx])) y0--;
    while (y1 + 1 < m->h && y1 - y0 < lim && doomo_roof_same(c, &m->cells[(y1 + 1) * m->w + cx])) y1++;
    r->x0 = (uint8_t)x0; r->x1 = (uint8_t)x1; r->y0 = (uint8_t)y0; r->y1 = (uint8_t)y1;
    w = x1 - x0 + 1;
    h = y1 - y0 + 1;
    if (w > lim || h > lim || w < 2 || h < 2) return OWROOF_FLAT;
    /* the ridge along the longer side; a deep narrow building turns its
     * gable to the street only with an even width (the ridge then lies on
     * a cell edge, as it always does for an east-west ridge drawn flat) */
    r->kind = (w < h && !(w & 1)) ? OWROOF_GABLE_Y : OWROOF_GABLE_X;
    half = (r->kind == OWROOF_GABLE_X ? h : w) * DOOMO_CELL_UNITS / 2;
    /* a 30-degree-ish pitch (rise = 0.55 run), at most 80 units */
    r->rise = (int16_t)DOOMO_MIN(half * 9 / 16, 80);
    return r->kind;
}

/* 1 if every cell of r's span would find r (a filled rectangle of one
 * roof that no equal neighbour extends): a port may then cache r and
 * answer for all its cells without scanning. */
static inline int doomo_roof_exact(const DoomoMap *m, const DoomoRoof *r)
{
    const DoomoCell *a;
    int x, y;
    if (r->kind == OWROOF_NONE) return 0;
    a = &m->cells[r->y0 * m->w + r->x0];
    for (y = r->y0; y <= r->y1; y++) {
        for (x = r->x0; x <= r->x1; x++)
            if (!doomo_roof_same(a, &m->cells[y * m->w + x])) return 0;
        if (r->x0 > 0 && doomo_roof_same(a, &m->cells[y * m->w + r->x0 - 1])) return 0;
        if (r->x1 + 1 < m->w && doomo_roof_same(a, &m->cells[y * m->w + r->x1 + 1])) return 0;
    }
    for (x = r->x0; x <= r->x1; x++) {
        if (r->y0 > 0 && doomo_roof_same(a, &m->cells[(r->y0 - 1) * m->w + x])) return 0;
        if (r->y1 + 1 < m->h && doomo_roof_same(a, &m->cells[(r->y1 + 1) * m->w + x])) return 0;
    }
    return 1;
}

/* Height above the eave of the roof surface at world point (x, y),
 * clamped to the span (the overhang continues the slope down). */
static inline int doomo_roof_z(const DoomoRoof *r, int x, int y)
{
    int a, b, p, half;
    if (r->kind == OWROOF_GABLE_X) { a = r->y0 * DOOMO_CELL_UNITS; b = (r->y1 + 1) * DOOMO_CELL_UNITS; p = y; }
    else if (r->kind == OWROOF_GABLE_Y) { a = r->x0 * DOOMO_CELL_UNITS; b = (r->x1 + 1) * DOOMO_CELL_UNITS; p = x; }
    else return 0;
    half = (b - a) / 2;
    p -= a + half;
    if (p < 0) p = -p;
    return r->rise - r->rise * p / half;
}

/* The flat-drawn town (GBA, native): which slope a cell's top shows.
 * 0 flat, 1 the shaded slope (north, or east for a north-south ridge),
 * 2 the lit slope (south / west). The ridge lies on the cell edge after
 * the first half (rounded down) of the span. */
enum { OWROOF_SIDE_FLAT, OWROOF_SIDE_SHADE, OWROOF_SIDE_LIT };
static inline int doomo_roof_side(const DoomoRoof *r, int cx, int cy)
{
    if (r->kind == OWROOF_GABLE_X) return cy - r->y0 < (r->y1 - r->y0 + 1) / 2 ? OWROOF_SIDE_SHADE : OWROOF_SIDE_LIT;
    if (r->kind == OWROOF_GABLE_Y) return cx - r->x0 < (r->x1 - r->x0 + 1) / 2 ? OWROOF_SIDE_LIT : OWROOF_SIDE_SHADE;
    return OWROOF_SIDE_FLAT;
}
#endif

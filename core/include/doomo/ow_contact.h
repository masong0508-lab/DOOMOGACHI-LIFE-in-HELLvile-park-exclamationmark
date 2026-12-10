/* Feet and contact shadows on the overworld terrain. The plan view
 * draws open raised tiles at up to eight pixels and pits at base level. */
#ifndef DOOMO_OW_CONTACT_H
#define DOOMO_OW_CONTACT_H
#include "doomo/map.h"

typedef struct { int floor_z, surface_px; } DoomoOwContact;

static inline DoomoOwContact ow_contact_at(const DoomoMap *map, int x, int y)
{
    int cx = x >> 6, cy = y >> 6;
    const DoomoCell *c = map_cell_safe(map,cx,cy);
    int lift = c->floor_h * 2;
    DoomoOwContact result;
    result.floor_z = (c->flags & CELL_LIFT) ? map_floor_z(map,cx,cy) : c->floor_h * DOOMO_HEIGHT_STEP;
    result.surface_px = lift <= 0 ? 0 : lift > 8 ? 8 : lift;
    return result;
}

static inline int ow_contact_feet(DoomoOwContact c, int z)
{
    return c.surface_px + (z - c.floor_z) / 4;
}

static inline int ow_contact_radius(int radius, int clearance)
{
    if (clearance <= 0) return radius;
    if (clearance > 64) clearance = 64;
    return radius - ((radius * clearance) >> 7);
}
#endif

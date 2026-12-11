/* Light cast from the northwest onto a grid floor. The three corners sample
 * the cell immediately up-light of that vertex. Adjacent coplanar tiles thus
 * meet at the same intensity. The southeast corner samples the floor itself. */
#ifndef DOOMO_SURFACE_LIGHT_H
#define DOOMO_SURFACE_LIGHT_H

#include "map.h"
#include "textures.h"

enum { SURFACE_NW = 0, SURFACE_NE = 2, SURFACE_SW = 4 };

static inline unsigned surface_shadow_strength(const DoomoCell *c, int floor_z)
{
    int top = c->floor_h;
    if (c->wall) {
        if (c->ceil_h > top) top = c->ceil_h;
        else top += (c->wall == TEX_HEDGE || c->wall == TEX_PICKET_FENCE) ? 3 : 8;
    }
    /* A low curb only softens the edge. A full-height wall blocks the key. */
    int rise = top * DOOMO_HEIGHT_STEP - floor_z;
    return rise <= 0 ? 0u : rise <= 8 ? 1u : rise <= 24 ? 2u : 3u;
}

static inline unsigned surface_floor_shadow(const DoomoMap *m, int x, int y, int floor_z)
{
    const DoomoCell *c;
    unsigned mask = 0;
    if ((unsigned)x >= m->w || (unsigned)y >= m->h) return 0;
    c = &m->cells[y * m->w + x];
    if ((c->flags & (CELL_LAVA | CELL_PORTAL | CELL_EXIT | CELL_WATER)) ||
        c->floor_tex == TEX_PENTAGRAM_FLOOR) return 0;
    if (y) {
        const DoomoCell *north = c - m->w;
        mask = surface_shadow_strength(north, floor_z) << SURFACE_NE;
        if (x) mask |= surface_shadow_strength(north - 1, floor_z) << SURFACE_NW;
    }
    if (x) mask |= surface_shadow_strength(c - 1, floor_z) << SURFACE_SW;
    return mask;
}

/* A scale of 256 is neutral. The three strengths remove 7%, 14% and 21%. */
static inline unsigned surface_corner_scale(unsigned mask, unsigned corner)
{
    return 256u - ((mask >> corner) & 3u) * 18u;
}

/* Zero ambient resolves to level 12. Dark maps keep a gentler fill. */
static inline int world_key_strength(int ambient)
{
    return !ambient || ambient >= 12 ? 2 : 1;
}

#endif

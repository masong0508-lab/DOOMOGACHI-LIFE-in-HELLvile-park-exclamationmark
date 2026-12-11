#ifndef DOOMO_TOWN_CAMERA_H
#define DOOMO_TOWN_CAMERA_H

#include "doomo/map.h"

/* North-facing overhead view on the two polygon consoles, pitched 660/4096
 * of a turn below the horizon. Distances and heights are world units. */
#define TOWN_CAMERA_DISTANCE 832
#define TOWN_CAMERA_PITCH 660

typedef struct TownHeightRange {
    int16_t low, high;
} TownHeightRange;

static inline void town_include_cell(TownHeightRange *range, const DoomoCell *cell)
{
    int floor = cell->floor_h * DOOMO_HEIGHT_STEP;
    int high = floor;
    if (cell->wall)
        high = cell->ceil_h > cell->floor_h ? cell->ceil_h * DOOMO_HEIGHT_STEP : floor + 56;
    if (cell->flags & CELL_LIFT) {
        int other = (int8_t)cell->tag * DOOMO_HEIGHT_STEP;
        if (other < floor) floor = other;
        if (other > high) high = other;
    }
    if (floor < range->low) range->low = (int16_t)floor;
    if (high > range->high) range->high = (int16_t)high;
}

/* Intersect the viewport's upper/lower rays with the entire occupied height
 * interval. The side rays then narrow each subsequent row. Q8 slopes and a
 * small outward rounding pad keep partial cells and fractional cameras. */
typedef struct TownFootprint {
    int first_y, last_y, x, eye_y, eye_z, low, half_tan;
} TownFootprint;

static inline TownFootprint town_footprint(int x, int eye_y, int eye_z,
                                          TownHeightRange z, int w, int h, int focal)
{
    /* cos/sin of the camera pitch in Q12 */
    const int c = 2170, s = 3474;
    int slope = (h * 128 + focal - 1) / focal;
    int north_den = s * 256 - c * slope;
    int north = north_den > 4096 ? (c * 256 + s * slope) / (north_den >> 8) : 0;
    int south = (c * 256 - s * slope) / ((s * 256 + c * slope) >> 8);
    TownFootprint f;
    f.x = x; f.eye_y = eye_y; f.eye_z = eye_z; f.low = z.low;
    f.half_tan = (w * 128 + focal - 1) / focal;
    int reach = ((eye_z - z.low) * north) >> 8;
    if (north_den <= 4096 || reach > 64 * 64) reach = 64 * 64;
    f.first_y = (eye_y - reach - 8) >> 6;
    f.last_y = (eye_y + ((((south < 0 ? z.low : z.high) - eye_z) * south) >> 8) + 8) >> 6;
    return f;
}

static inline int town_row_half(const TownFootprint *f, int row)
{
    int depth = ((f->eye_y - row * 64) * 2170 + (f->eye_z - f->low) * 3474) >> 12;
    return ((depth * f->half_tan) >> 8) + 8;
}

#endif

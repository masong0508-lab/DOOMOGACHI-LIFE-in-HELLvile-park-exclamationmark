#ifndef GBA_R3D_BOUNDS_H
#define GBA_R3D_BOUNDS_H
#include <stdint.h>
#include <string.h>
#define R3D_MAXCOLS 120
#define R3D_MAXCP 14
/* Window checkpoint: at distance d8 (1/8 world units), the still-open
 * rows of the column are [top, bot). */
typedef struct R3DClip { uint16_t d8; uint8_t top, bot; } R3DClip;
enum { WALL_BIN_SHIFT = 3, WALL_BIN_N = (R3D_MAXCOLS + 7) >> WALL_BIN_SHIFT };
/* The old ray-by-ray scan still visited the remaining columns of a bin
 * after finding an open ray. Skip the rest of that bin outright; its
 * infinite depth cannot be increased. All bin values and the global
 * maximum remain identical, including empty and partial final bins. */
static inline unsigned r3d_wall_bounds(const uint8_t *counts, const R3DClip clips[][R3D_MAXCP], int ncol, uint16_t bins[WALL_BIN_N])
{
    unsigned far = 0;
    int first;
    memset(bins, 0, WALL_BIN_N * sizeof(*bins));
    for (first = 0; first < ncol; first += 1 << WALL_BIN_SHIFT) {
        int c, stop = first + (1 << WALL_BIN_SHIFT);
        unsigned depth = 0;
        if (stop > ncol) stop = ncol;
        for (c = first; c < stop; ++c) {
            int n = counts[c];
            const R3DClip *end;
            if (!n) { depth = UINT16_MAX; break; }
            end = &clips[c][n - 1];
            if (end->top < end->bot || end->d8 == UINT16_MAX) { depth = UINT16_MAX; break; }
            if (end->d8 > depth) depth = end->d8;
        }
        bins[first >> WALL_BIN_SHIFT] = (uint16_t)depth;
        if (depth > far) far = depth;
    }
    return far;
}
/* Preserve the projected extent, including the shadow and edge lanes.
 * On narrow sprites inspect the covered rays individually: an open ray
 * elsewhere in their eight-ray bin need not keep a hidden sprite alive. */
static inline int r3d_wall_span_hidden(const uint16_t bins[WALL_BIN_N], const uint8_t *counts,
                                       const R3DClip clips[][R3D_MAXCP], int ncol,
                                       int32_t x0, int32_t x1, unsigned depth)
{
    int start = (x0 - 1) >> 13;
    int end = (x1 + 0x17FF) >> 13;
    int b;
    if (start < 0) start = 0;
    if (end > ncol) end = ncol;
    if (start >= end) return 0;
    if (end - start <= 4) {
        int c;
        for (c = start; c < end; ++c) {
            int n = counts[c];
            const R3DClip *last;
            if (!n) return 0;
            last = &clips[c][n - 1];
            if (last->d8 > depth || last->top < last->bot) return 0;
        }
        return 1;
    }
    for (b = start >> WALL_BIN_SHIFT; b <= (end - 1) >> WALL_BIN_SHIFT; ++b)
        if (depth < bins[b]) return 0;
    return 1;
}
#endif

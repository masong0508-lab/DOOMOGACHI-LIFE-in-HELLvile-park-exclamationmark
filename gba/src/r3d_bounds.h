#ifndef GBA_R3D_BOUNDS_H
#define GBA_R3D_BOUNDS_H
#include <stdint.h>
#include <string.h>
#define R3D_MAXCOLS 120
#define R3D_MAXCP 14
/* Window checkpoint: at distance d8 (1/8 world units), the still-open
 * rows of the column are [top, bot). */
typedef struct R3DClip { uint16_t d8; uint8_t top, bot; } R3DClip;
/* After the wall bins have been built, far-to-near sprite samples
 * can retire a ray's farther checkpoints. On ARM7TDMI the packed
 * little-endian checkpoint fits one aligned word read, including
 * both window edges. Preserve the last equal-depth checkpoint. */
static inline void r3d_clip_take(const R3DClip *clips, uint8_t *count,
                                 uint32_t depth8, int height, int *top, int *bot)
{
    int n = *count, i = n;
    while (i) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        uint32_t word;
#if defined(__arm__)
        /* bigbuf.c guarantees 8-byte arena alignment; checkpoints are
         * four bytes each, matching the assembly CPSTORE layout. */
        __builtin_memcpy(&word, __builtin_assume_aligned(clips + i - 1, 4), 4);
#else
        memcpy(&word, clips + i - 1, 4);
#endif
        if ((word & 65535u) <= depth8) {
            *top = (word >> 16) & 255u;
            *bot = word >> 24;
            if (i != n) *count = (uint8_t)i;
            return;
        }
#else
        const R3DClip *last = clips + i - 1;
        if (last->d8 <= depth8) {
            *top = last->top; *bot = last->bot;
            if (i != n) *count = (uint8_t)i;
            return;
        }
#endif
        --i;
    }
    if (n) *count = 0;
    *top = 0; *bot = height;
}

/* Use the existing two-word projection records. Preserve far-to-near
 * order (the clip cursor retires farther checkpoints). At one depth the
 * smaller sideways offset is the nearer actor and goes first, as when the
 * list came sorted by distance; then the slot. No new arena storage. */
typedef struct R3DSpriteProjection { int32_t depth, center; } R3DSpriteProjection;

static inline int r3d_sprite_before(const R3DSpriteProjection *p, int32_t middle, int a, int b)
{
    int32_t x, y;
    if (p[a].depth != p[b].depth) return p[a].depth > p[b].depth;
    x = p[a].center - middle; y = p[b].center - middle;
    if (x < 0) x = -x;
    if (y < 0) y = -y;
    return x != y ? x < y : a < b;
}

/* `middle`: the view's centre in the records' 20.12 pixels */
static inline void r3d_sprite_order(uint8_t *order, const R3DSpriteProjection *p, int32_t middle, int n)
{
    int i;
    for (i = 1; i < n; ++i) {
        int idx = order[i], at = i;
        /* Fast append/adjacent insertion for the nearly sorted list;
         * binary insertion avoids repeated depth reads for long runs. */
        if (r3d_sprite_before(p, middle, order[i - 1], idx)) continue;
        if (i == 1 || r3d_sprite_before(p, middle, order[i - 2], idx)) at = i - 1;
        else {
            int lo = 0, hi = i - 1;
            while (lo < hi) {
                int mid = lo + (hi - lo) / 2;
                if (r3d_sprite_before(p, middle, order[mid], idx)) lo = mid + 1;
                else hi = mid;
            }
            at = lo;
        }
        for (int j = i; j > at; --j) order[j] = order[j - 1];
        order[at] = (uint8_t)idx;
    }
}

/* The sprite kernel rounds both edges before clipping to the viewport.
 * An empty body may still cast a shadow, so keep these tests separate. */
static inline int r3d_body_rows(int32_t ytop12, int32_t h12, int vh,
                                int *first, int *last)
{
    int a = (ytop12 + 0x800) >> 12;
    int b = (ytop12 + h12 + 0x800) >> 12;
    *first = a < 0 ? 0 : a;
    *last = b > vh ? vh : b;
    return *last > *first;
}

/* Reject only the same fully off-screen rounded intervals as the sprite
 * renderer. The shadow is independent of the body and must be tested
 * against its own (maximum) vertical extent. */
static inline int r3d_body_offscreen(int32_t top12, int32_t height12, int vh)
{
    return top12 >= (vh << 12) - 0x800 ||
           top12 + height12 < 0x800;
}

static inline int r3d_shadow_offscreen(int sy, int hh, int vh)
{
    return sy + hh <= 0 || sy - hh >= vh;
}

/* The last checkpoint is four bytes, word aligned in the GBA arena.
 * One packed read replaces the separate depth/top/bottom reads in
 * the per-ray closure tests. An open or saturated ray is unknown. */
static inline unsigned r3d_closed_depth(const R3DClip *clips, unsigned n)
{
    if (!n) return UINT16_MAX;
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    uint32_t word;
#if defined(__arm__)
    __builtin_memcpy(&word, __builtin_assume_aligned(clips + n - 1, 4), 4);
#else
    memcpy(&word, clips + n - 1, 4);
#endif
    return ((word >> 16) & 255u) >= (word >> 24) ?
           word & 65535u : UINT16_MAX;
#else
    const R3DClip *last = clips + n - 1;
    return last->top >= last->bot ? last->d8 : UINT16_MAX;
#endif
}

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
        const R3DClip *ray;
        int c, stop = first + (1 << WALL_BIN_SHIFT);
        unsigned depth = 0;
        if (stop > ncol) stop = ncol;
        for (c = first, ray = clips[first]; c < stop; ++c, ray += R3D_MAXCP) {
            unsigned closed = r3d_closed_depth(ray, counts[c]);
            if (closed == UINT16_MAX) { depth = UINT16_MAX; break; }
            if (closed > depth) depth = closed;
        }
        bins[first >> WALL_BIN_SHIFT] = (uint16_t)depth;
        if (depth > far) far = depth;
    }
    return far;
}
/* A closed bin proves all of its rays hidden. At a partially covered
 * boundary bin, an open ray outside the sprite is not relevant: inspect
 * only the covered rays if the bin cannot prove them hidden. Keep the
 * same padded projected extent (including shadow and edge lanes). */
static inline int r3d_rays_hidden(const uint8_t *counts,
                                  const R3DClip clips[][R3D_MAXCP],
                                  int start, int end, unsigned depth)
{
    int c;
    for (c = start; c < end; ++c) {
        unsigned closed = r3d_closed_depth(clips[c], counts[c]);
        if (closed == UINT16_MAX || closed > depth) return 0;
    }
    return 1;
}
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
        /* Most distant billboards occupy just a few rays. A closed
         * containing bin proves the entire span without reading any
         * checkpoints; partial/open bins retain the exact ray test. */
        b = start >> WALL_BIN_SHIFT;
        if (b == ((end - 1) >> WALL_BIN_SHIFT) &&
            bins[b] != UINT16_MAX && depth >= bins[b]) return 1;
        return r3d_rays_hidden(counts, clips, start, end, depth);
    }
    for (b = start >> WALL_BIN_SHIFT; b <= (end - 1) >> WALL_BIN_SHIFT; ++b) {
        int first, stop, a, z;
        if (bins[b] != UINT16_MAX && depth >= bins[b]) continue;
        first = b << WALL_BIN_SHIFT;
        stop = first + (1 << WALL_BIN_SHIFT);
        if (stop > ncol) stop = ncol;
        a = start > first ? start : first;
        z = end < stop ? end : stop;
        if (a == first && z == stop) return 0;
        if (!r3d_rays_hidden(counts, clips, a, z, depth)) return 0;
    }
    return 1;
}
#endif

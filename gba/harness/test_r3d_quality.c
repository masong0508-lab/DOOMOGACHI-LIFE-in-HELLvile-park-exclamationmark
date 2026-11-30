#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "r3d_quality.h"
#include "r3d_bounds.h"
static unsigned checks, fails;
#define CHECK(x) do { ++checks; if (!(x)) { if (++fails <= 8) fprintf(stderr,"line %d: %s\n",__LINE__,#x); } } while (0)
static unsigned oracle(const uint8_t *counts, R3DClip clips[][R3D_MAXCP], int ncol, uint16_t bins[WALL_BIN_N])
{
    unsigned far = 0;
    int c;
    memset(bins, 0, WALL_BIN_N * sizeof(*bins));
    for (c = 0; c < ncol; c++) {
        int bin = c >> WALL_BIN_SHIFT;
        int n = counts[c];
        unsigned depth = UINT16_MAX;
        if (bins[bin] == UINT16_MAX) continue;
        if (n) {
            const R3DClip *end = &clips[c][n - 1];
            if (end->top >= end->bot) depth = end->d8;
        }
        if (depth > bins[bin]) bins[bin] = (uint16_t)depth;
        if (depth > far) far = depth;
    }
    return far;
}
static uint32_t rng = 7;
static uint32_t next(void) { rng = rng * UINT32_C(1664525) + UINT32_C(1013904223); return rng >> 8; }
int main(void)
{
    int q, mode, full, half, i, c, j;
    static R3DClip clips[R3D_MAXCOLS][R3D_MAXCP];
    uint8_t counts[R3D_MAXCOLS];
    uint16_t a[WALL_BIN_N], b[WALL_BIN_N];
    for (q = 0; q <= 5; ++q) for (mode = 0; mode < 3; ++mode)
        for (full = 0; full <= 1; ++full) for (half = 0; half <= 1; ++half) {
            int detail, expected;
            if (full && !half) continue; /* full GBA viewport is half-aligned */
            detail = r3d_quality_tier(q, mode == 0, mode == 1, full, half);
            CHECK(detail != 2);
            if (mode == 1) expected = half ? 1 : 0;
            else if (full && q == 5) expected = 5;
            else if (full && mode == 0 && q >= 2 && q <= 4) expected = q == 2 ? 4 : q;
            else expected = half && q ? 1 : 0;
            CHECK(detail == expected);
        }
    for (i = 0; i < 20000; ++i) {
        int ncol = i % (R3D_MAXCOLS + 1);
        for (c = 0; c < ncol; ++c) {
            counts[c] = (uint8_t)(next() % (R3D_MAXCP + 1));
            for (j = 0; j < counts[c]; ++j) {
                clips[c][j].d8 = (uint16_t)next();
                clips[c][j].top = (uint8_t)(next() % 161);
                clips[c][j].bot = (uint8_t)(next() % 161);
            }
            if (i % 4 == 0 && counts[c]) { clips[c][counts[c]-1].top = 160; clips[c][counts[c]-1].bot = 0; }
            if (i % 5 == 0) counts[c] = 0;
        }
        CHECK(oracle(counts, clips, ncol, a) == r3d_wall_bounds(counts, (const R3DClip (*)[R3D_MAXCP])clips, ncol, b));
        CHECK(!memcmp(a, b, sizeof a));
    }
    printf("3D quality and wall-bin parity: %u checks, %u failures\n",checks,fails);
    return fails != 0;
}

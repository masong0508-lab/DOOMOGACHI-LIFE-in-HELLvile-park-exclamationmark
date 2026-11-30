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
static int span_oracle(const uint16_t bins[WALL_BIN_N], int ncol,
                       int32_t x0, int32_t x1, unsigned depth)
{
    int c, seen = 0;
    int start = (x0 - 1) >> 13, end = (x1 + 0x17FF) >> 13;
    /* Visit the individual rays instead of visiting each bin once. */
    for (c = 0; c < ncol; ++c) {
        if (c < start || c >= end) continue;
        seen = 1;
        if (depth < bins[c / (1 << WALL_BIN_SHIFT)]) return 0;
    }
    return seen;
}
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
            CHECK(detail == 0 || detail == 1 || detail == 5);
            if (mode == 1) expected = half ? 1 : 0;
            else if (full && q == 5) expected = 5;
            else expected = half && q ? 1 : 0;
            CHECK(detail == expected);
        }
    CHECK(r3d_quality_observation(120,80) == 5u);
    CHECK(r3d_quality_observation(160,108) == 9u);
    CHECK(r3d_quality_observation(240,160) == 17u);
    CHECK(r3d_quality_observation(96,64) == 3u);
    CHECK(r3d_quality_observation(80,54) == 3u);
    CHECK(r3d_quality_observation(60,40) == 3u);
    CHECK(r3d_quality_observation(120,79) == 3u);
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
        {
            int32_t x0 = ((int32_t)(next() % 3000u) - 1000) * 4096;
            int32_t x1 = x0 + (int32_t)(next() % (2000u * 4096u));
            unsigned depth = next() % 65536u;
            CHECK(r3d_wall_span_hidden(b, ncol, x0, x1, depth) == span_oracle(a, ncol, x0, x1, depth));
        }
    }
    printf("3D quality, wall-bin and span parity: %u checks, %u failures\n",checks,fails);
    return fails != 0;
}

/* Host fixture for the real GBA-mode fixmath.c branch.
 * Compare its conservative integer bounds with exact 32.32 squares,
 * including fractional coordinates and signed/saturation extremes. */
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include "doomo/fixmath.h"

static uint32_t seed = 0x5eeda;
static unsigned checks;

static uint32_t next(void)
{
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

static void check(fix16 x, fix16 y, fix16 r)
{
    uint64_t s = (uint64_t)((int64_t)x * x) + (uint64_t)((int64_t)y * y);
    uint64_t q = r < 0 ? 0 : (uint64_t)(uint32_t)r + 1u;
    int expected = r < 0 || (r != INT32_MAX && s >= q * q);
    int got = fx_dist_gt(x, y, r);
    checks++;
    if (got != expected) {
        fprintf(stderr, "range mismatch (%ld,%ld,%ld): %d != %d\n",
                (long)x, (long)y, (long)r, got, expected);
        exit(EXIT_FAILURE);
    }
}

int main(void)
{
    static const int radii[] = {0, 1, 8, 16, 64, 255, 1920, 32767};
    static const fix16 ys[] = {-65536, -1, 0, 1, 65536};
    unsigned i, j;
    int d;
    for (i = 0; i < 150000; i++) {
        int rad = (int)(next() % 32768u);
        fix16 r = INT2FIX(rad), x = (fix16)next(), y = (fix16)next();
        check(x, y, r);
        /* Sample the radius square as well as the full coordinate domain. */
        x = (fix16)(((int)(next() % (unsigned)(2 * rad + 1)) - rad) * 65536);
        x += (fix16)(next() & 65535u);
        y = (fix16)(((int)(next() % (unsigned)(2 * rad + 1)) - rad) * 65536);
        y += (fix16)(next() & 65535u);
        check(x, y, r);
    }
    for (i = 0; i < sizeof radii / sizeof radii[0]; i++) {
        fix16 r = INT2FIX(radii[i]);
        for (d = -5; d <= 5; d++)
            for (j = 0; j < sizeof ys / sizeof ys[0]; j++) {
                check(r + d, ys[j], r);
                check(-r - d, ys[j], r);
            }
    }
    check(INT32_MIN, INT32_MIN, INT2FIX(32767));
    check(INT32_MIN, 0, INT32_MAX);
    check(0, 0, -1);
    check(0, 0, 0);
    printf("GBA range bounds: %u exact comparisons passed\n", checks);
    return 0;
}

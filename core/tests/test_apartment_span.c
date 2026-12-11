#include "test.h"
#include "../src/fp_apartment_span.h"

/* Preserve the old floor scan, including roof/ground transitions,
 * elevator intermediate positions and both handheld/wide UI layouts. */
TEST(freeplay_apartment_floor_span_matches_original_scan)
{
    int sh, base, f;
    for (sh = 80; sh <= 480; sh += 5) {
        int big = sh >= 200;
        int fh = big ? 42 : 35;
        int top = big ? 30 : 24;
        int bottom = sh - (big ? 44 : 34);
        int mid = (top + bottom) / 2 - fh / 2;
        for (base = -2 * fh; base <= 52 * fh; ++base) {
            int first, last;
            fp_apartment_span(mid, base, fh, top, bottom, 50, &first, &last);
            for (f = 1; f <= 50; ++f) {
                int y = mid - (f * fh - base);
                int expected = y >= top - fh && y <= bottom;
                CHECK_MSG((f >= first && f <= last) == expected,
                    "height %d elevator %d floor %d span %d..%d", sh, base, f, first, last);
            }
        }
    }
}

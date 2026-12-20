/* Verify the same cloud positions consumed by the native GS and PVR field.
 * A cloud may wrap only when its entire rectangle is beyond the clipping
 * plane. Bounded ticks must retain drift even after long sessions. */
#include <assert.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include "../src/hoof3d/h3_sky.h"

int main(void)
{
    unsigned wraps = 0, positions = 0;
    for (unsigned i = 0; i < 7; ++i)
        for (int cx = -64; cx <= 1472; cx += 128) {
            float w = h3_cloud_width(i);
            float prev = h3_cloud_x(i, 0, (float)cx);
            for (unsigned t = 1; t <= H3_CLOUD_PERIOD * 25u; ++t) {
                float x = h3_cloud_x(i, t, (float)cx);
                float dx = x - prev;
                if (dx < 0.f) {
                    assert(prev >= H3_W && x + w <= 0.f);
                    ++wraps;
                } else {
                    assert(fabsf(dx - .12f * (1 + i % 3)) < .001f);
                }
                prev = x;
                ++positions;
            }
            for (unsigned n = 1; n <= 16; ++n) {
                unsigned t = UINT_MAX - n;
                float a = h3_cloud_x(i, t, (float)cx);
                float b = h3_cloud_x(i, t + 1, (float)cx);
                assert(a != b);
                assert(a == h3_cloud_x(i, t % (H3_CLOUD_PERIOD * 25u), (float)cx));
            }
        }
    assert(wraps > 100);
    printf("GS/PVR sky: %u drift samples, %u fully offscreen wraps, long-session drift retained\n", positions, wraps);
    return 0;
}

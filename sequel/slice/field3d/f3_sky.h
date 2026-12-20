/* The drifting clouds' positions, shared by every field backend (and
 * checked by ps2/tests/hoof_sky_test.c through ps2/src/hoof3d/h3_sky.h). */
#ifndef FIELD3D_F3_SKY_H
#define FIELD3D_F3_SKY_H

#include "f3.h"

enum { F3_CLOUD_PERIOD = 1024 };

static inline float f3_cloud_width(unsigned i)
{
    return (float)(120u + i * 53u % 90u);
}

/* Scroll by exactly 3/25 native units per tick per speed step. Keep the
 * integer phase bounded; converting the full tick count to float loses
 * fractional motion in a long park session. Wrap behind the guard margins
 * at both edges, including the entire widest cloud, never inside the field. */
static inline float f3_cloud_x(unsigned i, unsigned clock, float camera_x)
{
    enum { PERIOD25 = 25u * F3_CLOUD_PERIOD };
    unsigned offset = (i * 211u + 70u) * 25u;
    unsigned advance = (clock % PERIOD25) * 3u * (1u + i % 3u);
    float x = (float)((offset + advance) % PERIOD25) / 25.0f
              - camera_x / (10.0f + i * 3.0f);
    if (x < 0.0f) x += F3_CLOUD_PERIOD;
    if (x >= F3_CLOUD_PERIOD) x -= F3_CLOUD_PERIOD;
    return x - f3_cloud_width(i) - 1.0f;
}

#endif

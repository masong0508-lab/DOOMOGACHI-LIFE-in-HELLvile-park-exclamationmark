#include "test.h"
#include "../gen/ow_firework_offsets.h"

/* The generated table replaces only pure integer trajectory work. Compare
 * every shipping spark/age against the original runtime trigonometry,
 * including signed fixed-point rounding and the young burst's trail. */
TEST(ow_firework_offsets_match_original_trajectories)
{
    int age, k;
    CHECK_EQ(sizeof(ow_firework_offsets), 2408);
    for (age = 14; age <= 56; age++) {
        int radius = (age - 14) * 3 / 2;
        for (k = 0; k < 14; k++) {
            const OwFireworkOffset *p = &ow_firework_offsets[age - 14][k];
            int angle = k * DOOMO_ANG_FULL / 14 + age * 8;
            CHECK_EQ(p->x, FIX2INT(fx_cos(angle) * radius));
            CHECK_EQ(p->y, FIX2INT(fx_sin(angle) * radius) + (age - 14) / 6);
            CHECK_EQ(p->trail_x, FIX2INT(fx_cos(angle) * 3));
            CHECK_EQ(p->trail_y, FIX2INT(fx_sin(angle) * 3));
        }
    }
}

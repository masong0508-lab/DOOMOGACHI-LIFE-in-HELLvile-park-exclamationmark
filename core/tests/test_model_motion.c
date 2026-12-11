/* The PS1 model shares this exact motion integrator with its host test.
 * Rendering fewer or more pictures must not alter its animation clock. */
#include "test.h"
#include "../../ps1/src/model_motion.h"

TEST(ps1_model_motion_follows_logic_ticks)
{
    ModelMotion each = {0}, sparse = {0};
    int t;
    model_motion_step(&each, 0, 0, 65500);
    model_motion_step(&sparse, 0, 0, 65500);
    for (t = 1; t <= 120; ++t) {
        int32_t x = t * 20 * 4096, y = t * -12 * 4096;
        uint16_t tick = (uint16_t)(65500 + t);
        model_motion_step(&each, x, y, tick);
        if (!(t % 4)) {
            model_motion_step(&sparse, x, y, tick);
            CHECK_EQ(each.phase, sparse.phase);
            CHECK_EQ(each.speed, sparse.speed);
            CHECK_EQ(each.dx, sparse.dx);
            CHECK_EQ(each.dy, sparse.dy);
            {
                int p = sparse.phase, sp = sparse.speed;
                model_motion_step(&sparse, x, y, tick);
                CHECK_EQ(sparse.phase, p);
                CHECK_EQ(sparse.speed, sp);
            }
        }
    }
    /* Teleport/new level must not produce a sprinting pose. */
    model_motion_step(&sparse, 100000000, 0, 123);
    CHECK_EQ(sparse.speed, 0);
    CHECK_EQ(sparse.phase, 0);
    CHECK_EQ(sparse.dx, 0);
    /* A stationary actor settles instead of retaining integer drift. */
    for (t = 124; t < 140; ++t)
        model_motion_step(&sparse, 100000000, 0, (uint16_t)t);
    CHECK_EQ(sparse.speed, 0);
}

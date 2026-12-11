/* The PS1 model shares this exact motion integrator with its host test.
 * Rendering fewer or more pictures must not alter its animation clock. */
#include "test.h"
#include "../../ps1/src/model_motion.h"
#include "../../ps1/src/model_pose.h"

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
    /* A scene replacement can also teleport at the same clock tick. */
    model_motion_step(&sparse, 0, 0, 139);
    CHECK_EQ(sparse.phase, 0);
    CHECK_EQ(sparse.x, 0);
}

TEST(ps1_model_pose_preserves_ground_and_upper_body)
{
    ModelPose p;
    int y, z, i, j;
    static const int16_t cs[8] = {4096,2896,0,-2896,-4096,-2896,0,2896};
    static const int16_t sn[8] = {0,2896,4096,2896,0,-2896,-4096,-2896};
    model_pose_setup(&p, 0, 0, 0, 4096);
    y = -17; z = 63;
    model_pose_point(&p, &y, &z);
    CHECK_EQ(y, -17);
    CHECK_EQ(z, 63);
    model_pose_setup(&p, 1, 0, 0, 4096);
    y = 0; z = 0; model_pose_point(&p, &y, &z); CHECK_EQ(z, 0);
    y = 0; z = 32; model_pose_point(&p, &y, &z); CHECK_EQ(z, 16);
    y = 0; z = 64; model_pose_point(&p, &y, &z); CHECK_EQ(z, 48);
    /* Check the whole documented tuck envelope at cardinal/diagonal
     * rotations. The feet/head do not go below the contact plane. */
    for (i = 0; i < 8; ++i) {
        model_pose_setup(&p, 0, 1, sn[i], cs[i]);
        for (j = -32; j <= 32; j += 4) {
            int h;
            for (h = 0; h <= 68; h += 4) {
                y = j; z = h;
                model_pose_point(&p, &y, &z);
                CHECK(z >= 0 && z <= 48);
            }
        }
    }
    model_pose_setup(&p, 0, 1, 4096, 0);
    y = 4096; z = 0;
    model_pose_normal(&p, &y, &z);
    CHECK_EQ(y, 0);
    CHECK_EQ(z, 4096);
    CHECK_EQ(model_roll_angle(12), 0);
    CHECK_EQ(model_roll_angle(6), 2048);
    CHECK_EQ(model_roll_angle(0), 0);
}

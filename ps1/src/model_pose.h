/* Ground-rooted local deformation for the PS1's existing plush model.
 * All coordinates here are whole world units; rotation uses Q12.
 * The standing transform is an identity. Crouching compresses the
 * lower body without flattening the head. A tucked roll compresses
 * the depth/height and tumbles about a bounded central pivot. */
#ifndef PS1_MODEL_POSE_H
#define PS1_MODEL_POSE_H
#include <stdint.h>

typedef struct ModelPose {
    int16_t s, c, center;
    uint8_t mode;
} ModelPose;

enum { MODEL_POSE_STAND, MODEL_POSE_CROUCH, MODEL_POSE_ROLL };

static inline int model_roll_angle(int timer)
{
    if (timer <= 0 || timer > 12) return 0;
    return (4096 - ((12 - timer) * 4096 / 12)) & 4095;
}

static inline void model_pose_setup(ModelPose *p, int crouch, int roll, int s, int c)
{
    p->mode = (uint8_t)(roll ? MODEL_POSE_ROLL :
                        crouch ? MODEL_POSE_CROUCH : MODEL_POSE_STAND);
    p->s = (int16_t)(roll ? s : 0);
    p->c = (int16_t)(roll ? c : 4096);
    /* The tucked body is approximately [-16,16] in depth and
     * [0,34] in height. Lift its centre by the rotated half extents
     * so the compact pose stays above its contact plane. */
    p->center = (int16_t)(roll ?
        ((s < 0 ? -s : s) * 16 + (c < 0 ? -c : c) * 17 + 4095) / 4096 : 0);
}

static inline void model_pose_point(const ModelPose *p, int *y, int *z)
{
    if (p->mode == MODEL_POSE_CROUCH) {
        /* Keep the upper head/hair/accessory geometry rigid. */
        *z = *z <= 32 ? *z / 2 : *z - 16;
    } else if (p->mode == MODEL_POSE_ROLL) {
        int a = *y / 2, b = *z / 2 - 17;
        *y = (a * p->c - b * p->s) >> 12;
        *z = p->center + ((a * p->s + b * p->c) >> 12);
    }
}

static inline void model_pose_normal(const ModelPose *p, int *y, int *z)
{
    if (p->mode == MODEL_POSE_ROLL) {
        int a = *y, b = *z;
        *y = (a * p->c - b * p->s) >> 12;
        *z = (a * p->s + b * p->c) >> 12;
    }
}
#endif

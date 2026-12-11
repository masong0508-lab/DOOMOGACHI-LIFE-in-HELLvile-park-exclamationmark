/* Render-independent motion state for the PS1 third-person model.
 * The map's 16-bit logic clock, not draw calls, drives the cycle. */
#ifndef PS1_MODEL_MOTION_H
#define PS1_MODEL_MOTION_H
#include <stdint.h>

typedef struct ModelMotion {
    int32_t x, y;
    int dx, dy, phase, speed;
    uint16_t tick;
    uint8_t valid;
} ModelMotion;

static inline uint32_t model_motion_sqrt(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    while (b) {
        if (v >= r + b) { v -= r + b; r = (r >> 1) + b; }
        else r >>= 1;
        b >>= 2;
    }
    return r;
}

static inline void model_motion_step(ModelMotion *s, int32_t x, int32_t y, uint16_t tick)
{
    unsigned dt = (uint16_t)(tick - s->tick), i;
    int dx = (x >> 12) - (s->x >> 12);
    int dy = (y >> 12) - (s->y >> 12);
    int sp;
    /* Multiple renders of a paused/held tick must not move the limbs. */
    if (s->valid && !dt && dx <= 4096 && dx >= -4096 && dy <= 4096 && dy >= -4096)
        return;
    if (!s->valid || !dt || dt > 8 || dx > 4096 || dx < -4096 || dy > 4096 || dy < -4096) {
        s->phase = s->speed = s->dx = s->dy = 0;
        s->x = x; s->y = y; s->tick = tick; s->valid = 1;
        return;
    }
    s->x = x; s->y = y; s->tick = tick;
    dx /= (int)dt; dy /= (int)dt;
    if (dx || dy) { s->dx = dx; s->dy = dy; }
    sp = (int)model_motion_sqrt((uint32_t)(dx * dx + dy * dy));
    /* A skipped draw represents elapsed logic ticks, not a larger
     * instantaneous velocity. Integrate each of those ticks. */
    for (i = 0; i < dt; ++i) {
        s->speed += (sp - s->speed) / 3;
        if (!sp && s->speed < 3) s->speed = 0;
        s->phase = (s->phase + 40 + s->speed * 6) & 4095;
    }
}
#endif

/* The roadside, the sign and the fair gate share one trip. The walk clock is
 * relative to the gate cut, so both renderers can reconstruct the same step. */
#ifndef PILOT_ARRIVAL_H
#define PILOT_ARRIVAL_H
#include "rig.h"
#include "wd.h"
#include <math.h>

static inline void arrival_sit(Pose *p, float amount) {
    p->kneel += 0.95f * amount;
    p->sq *= 1 - 0.20f * amount;
    p->lean -= 0.17f * amount;
    p->legL += 4 * amount;
    p->legR += 4 * amount;
    p->soleL = p->soleR = 0.8f * amount;
}

/* The handle is the origin, both on the road and in Sunny's right paw. */
static inline void arrival_case(float x, float y, float s) {
    uint8_t edge = PAL_PAINT(PAINT_CHOCOLATE, 0), leather = PAL_PAINT(PAINT_CARAMEL, 1);
    wd_rect(x - 1.9f*s, y, 3.8f*s, 2.4f*s, leather, edge);
    wd_rect(x - 5.5f*s, y + 1.8f*s, 11*s, 7*s, leather, edge);
    wd_line(x - 5*s, y + 4*s, x + 5*s, y + 4*s, 0.4f*s, edge);
    wd_rect(x - 1.0f*s, y + 3.4f*s, 1.8f*s, 1.7f*s, PAL_PAINT(PAINT_LEMON, 2), 0);
    wd_blob(x + 3*s, y + 6.1f*s, 1.2f*s, 1.15f*s, 0, PAL_PAINT(PAINT_ROSE, 2), 0);
}

static inline void arrival_carry(float s) {
    arrival_case(rig_hand_x[1], rig_hand_y[1], s);
    rig_grip(1, 0, 0.8f*s);
}

static inline void arrival_walk(Pose *p, float gate_frame, float origin) {
    act_walk_to(p, gate_frame, -87, 108, 10 - origin, 155 - origin, 16);
    p->armR = 0.43f;
    p->elbR = -0.14f;
    p->pawR = PW_HOLD;
}

/* The loose pink numeral rolls end over end. Its upper and lower serifs make
 * its orientation visible even at the gate's wide scale. */
static inline void arrival_one(float x, float y, float angle, float s) {
    const float px[] = {-1.7f, 0.4f, 0.4f, -1.7f, 2.2f};
    const float py[] = {-1.4f, -3.0f, 2.8f, 2.8f, 2.8f};
    float dx[5], dy[5], c = cosf(angle)*s, sn = sinf(angle)*s;
    for (int i = 0; i < 5; i++) {
        dx[i] = x + px[i]*c - py[i]*sn;
        dy[i] = y + px[i]*sn + py[i]*c;
    }
    for (int pass = 0; pass < 2; pass++) {
        float w = (pass ? 1.5f : 2.8f)*s;
        uint8_t ink = pass ? PAL_PAINT(PAINT_BUBBLEGUM, 2) : PAL_PAINT(PAINT_MAGENTA, 0);
        wd_line(dx[0], dy[0], dx[1], dy[1], w, ink);
        wd_line(dx[1], dy[1], dx[2], dy[2], w, ink);
        wd_line(dx[3], dy[3], dx[4], dy[4], w, ink);
    }
}

static inline void arrival_rolling_one(float age, float origin, float ground_y) {
    float turns = fmaxf(0, age) / 18;
    float distance = 0.78f * fmaxf(0, age);
    float hop = fabsf(sinf(turns * 6.2831853f)) * 1.5f;
    arrival_one(27 + distance - origin, ground_y - 4 - hop, turns * 6.2831853f, 1);
}

static inline void arrival_tick(double time, float volume) {
    tk_note(time, 0.038, 76, TKV_NOISE, volume);
    tk_slide(time, 0.060, 86, 74, TKV_TRI, volume * 0.55f);
}
#endif

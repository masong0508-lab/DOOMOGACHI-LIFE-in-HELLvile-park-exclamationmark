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

/* The handle is the origin, both on the road and in Sunny's right paw. a = the
 * whole case tipped, radians (it rocks when it lands). */
static inline void arrival_case_at(float x, float y, float s, float a) {
    uint8_t edge = PAL_PAINT(PAINT_CHOCOLATE, 0), leather = PAL_PAINT(PAINT_CARAMEL, 1);
    float c = cosf(a)*s, d = sinf(a)*s;
#define AC(u, v) x + (u)*c - (v)*d, y + (u)*d + (v)*c
    wd_quad(AC(-1.9f, 0), AC(1.9f, 0), AC(1.9f, 2.4f), AC(-1.9f, 2.4f), leather, edge);
    wd_quad(AC(-5.5f, 1.8f), AC(5.5f, 1.8f), AC(5.5f, 8.8f), AC(-5.5f, 8.8f), leather, edge);
    wd_line(AC(-5, 4), AC(5, 4), 0.4f*s, edge);
    wd_quad(AC(-1.0f, 3.4f), AC(0.8f, 3.4f), AC(0.8f, 5.1f), AC(-1.0f, 5.1f), PAL_PAINT(PAINT_LEMON, 2), 0);
    wd_blob(AC(3, 6.1f), 1.2f*s, 1.15f*s, 0, PAL_PAINT(PAINT_ROSE, 2), 0);
#undef AC
}
static inline void arrival_case(float x, float y, float s) { arrival_case_at(x, y, s, 0); }

static inline void arrival_carry(float s) {
    arrival_case(rig_hand_x[1], rig_hand_y[1], s);
    rig_grip(1, 0, 0.8f*s);
}

/* Frames counted from the cut to the gate: the "1" tips over, Sunny goes after it. */
enum { ARR_ROLL = -62, ARR_WALK = -42, ARR_THERE = 94 };
static inline void arrival_walk(Pose *p, float gate_frame, float origin) {
    act_walk_to(p, gate_frame, ARR_WALK, ARR_THERE, 10 - origin, 155 - origin, 16);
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

/* It stands where it fell, tips onto its side, then goes, faster and faster,
 * and settles into one speed. a = frames since it tipped. */
static inline float arrival_roll(float a) {
    if (a <= 0) return 0;
    if (a < 10) { float u = a/10; return 4*u*u; }
    float b = a - 10;
    return b < 14 ? 4 + 0.8f*b + 0.025f*b*b : 4 + 11.2f + 4.9f + 1.5f*(b - 14);
}
static inline float arrival_roll_angle(float a) {
    if (a <= 0) return 0;
    if (a < 10) { float u = a/10; return 1.5708f*u*u; }
    return 1.5708f + (arrival_roll(a) - 4)/3.7f;
}
static inline void arrival_rolling_one(float a, float origin, float ground_y) {
    float t = arrival_roll_angle(a), lie = fabsf(sinf(t));       /* lower on its side, higher on its ends */
    arrival_one(30 + arrival_roll(a) - origin, ground_y - 4 + 1.2f*lie - (a > 10 ? 1.3f*fabsf(sinf(t*2)) : 0), t, 1);
}
/* it clicks every half turn: the frame of click k (0 = as it lands on its side) */
static inline float arrival_click(int k) {
    float want = 1.5708f + k*3.14159f, a = 10;
    while (a < 400 && arrival_roll_angle(a) < want) a += 0.5f;
    return a;
}

static inline void arrival_tick(double time, float volume) {
    tk_note(time, 0.038, 76, TKV_NOISE, volume);
    tk_slide(time, 0.060, 86, 74, TKV_TRI, volume * 0.55f);
}
#endif

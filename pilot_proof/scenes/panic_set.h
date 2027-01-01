/* panic_set.h - THE STAMPEDE: the neighbours of held_set.h, a second later. SC32, SC33.
 * We look from the bandstand, and the Wall is at the left: they run in every direction, and never to the left. Nobody here is a child.
 * Nothing here has a memory: a frame can be drawn alone. t is in seconds. */
#ifndef PILOT_PANIC_SET_H
#define PILOT_PANIC_SET_H
#include "held_set.h"
#include "puff_set.h"

/* one of them. who = a citizen; (x, y) = where it is at clock 0; v = units in a second, always to the right, unless dir says so; s = how big, 1 = as in the front row */
typedef struct { int who; float x, y, s, v, dir; int seed; } Runner;
static float (*pn_clock)(float t, const Runner *r);      /* how long it has run by now. NULL = since clock 0 */
static void (*pn_act)(Pose *p, float t, const Runner *r);      /* what else it does */
static inline float pn_dist(float t, const Runner *r) { return r->v * (pn_clock ? pn_clock(t, r) : t); }
static inline float pn_x(float t, const Runner *r) { return r->x + r->dir * pn_dist(t, r); }
/* arms up, mouth open, ears behind: the run of somebody who would like to say that they are calm */
static inline void pn_pose(float f, Pose *p, void *ctx) {
    const Runner *r = (const Runner *)ctx; const float t = f / 30, d = pn_dist(t, r), ph = d / (17.0f * r->s) + r->seed * 0.37f, w = sinf(ph * 6.2832f * 2 + r->seed); pose_rest(p, r->x + r->dir * d, r->y); p->turn = 0.72f * r->dir; act_stride(p, r->dir * d + r->seed * 7.0f, 17.0f * r->s, 1);
    p->lean += 0.06f * r->dir; p->elbL = p->elbR = 0.25f; switch (r->seed % 4) {
    case 0: p->armL = 2.55f + 0.38f * w; p->armR = 2.70f - 0.38f * w; break;                                                                          /* both up */
    case 1: p->armL = 2.05f; p->armR = 2.05f; p->elbL = p->elbR = 1.55f; p->pawL = p->pawR = PW_SPREAD; break;                                         /* hands to the head */
    case 2: p->armR = 1.75f + 0.25f * w; p->armL = 2.80f - 0.25f * w; p->pawL = PW_SPREAD; break;                                                      /* one ahead, one up */
    default: p->armL = 2.30f - 0.45f * w; p->armR = 1.60f + 0.45f * w; p->pawL = p->pawR = PW_SPREAD; break; }
    p->ears = 0.45f; p->eyes = EY_SHOCK; p->pupil = -0.55f; p->browL = p->browR = 0.85f; p->scowl = -0.55f; p->mshape = MO_OPEN; p->mouth = 0.62f + 0.22f * sinf(ph * 6.2832f + r->seed); act_focus(p, 0.55f * r->dir, 0.45f * r->dir, -0.15f, 1); p->step = 1; if (pn_act) pn_act(p, t, r);
}
static inline Skin pn_skin(const Runner *r) { Skin k = sk_citizen(r->who); k.s *= r->s; return k; }
/* every third frame a drop of sweat leaves them, backwards */
static inline void pn_sweat(float t, const Runner *r, float hx, float hy) {
    const int f = (int)floorf(t * 30 + 0.01f); const float s = r->s;
    for (int k = 0; k < 4; k++) {
        const int b = f - (f + r->seed) % 3 - 3 * k; const float a = (f - b) / 30.0f, moved = pn_dist(t, r) - pn_dist(t - a, r); if (moved < 0.2f) continue; const uint32_t h = tk_hash((uint32_t)(b * 31 + r->seed * 7)); const float u = a / 0.40f; if (u >= 1) continue;
        const float x = hx - r->dir * (moved + (4.5f + 22 * a) * s), y = hy - (3.0f + (h % 5)) * s - 34 * a * s + 150 * a * a * s, q = (1.05f - 0.55f * u) * s; wd_tri(x - 0.8f * q, y, x + 0.8f * q, y, x + 0.9f * q * r->dir, y - 2.3f * q, PAL_PAINT(PAINT_SKY, 2)); wd_blob(x, y + 0.3f * q, 0.95f * q, 1.0f * q, 0, PAL_PAINT(PAINT_SKY, 2), 0); if (wd_z * q > 1.4f) wd_blob(x - 0.25f * q, y, 0.30f * q, 0.35f * q, 0, PAL_WHITE, 0);
    }
}
static inline void pn_one(float t, Runner r) {
    Skin k = pn_skin(&r); const float x = pn_x(t, &r), e = 26 * r.s; if (x < wd_cx - 120 / wd_z - e || x > wd_cx + 120 / wd_z + e) return;
    hl_begin(); rig_play(&k, pn_pose, &r, t * 30, NULL); pn_sweat(t, &r, rig_head_x, rig_head_y); fg_light(HL_FACES, NULL, hd_from_him, 1);
}
static inline void pn_shadow(float t, const Runner *r) { const float x = pn_x(t, r); wd_blob(x, r->y + 0.5f * r->s, 7.0f * r->s, 1.2f * r->s, 0, PAL_PAINT(PAINT_JET, 0), 0); }
#endif

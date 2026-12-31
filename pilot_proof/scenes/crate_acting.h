/* crate_acting.h - Pip and the crate in the gap (SC53's last shots, SC54). The crate stands on the stage where the south boards were:
 * its foot at (CR_X, CR_Y), its lid at CR_TOP. Pip climbs up on its right side, and sits on it with the feet over the front edge. */
#ifndef CRATE_ACTING_H
#define CRATE_ACTING_H
#include "freeze_set.h"
#define CR_X 37.0f
#define CR_Y (-10.0f)
#define CR_TOP (-30.0f)
#define CR_PX 38.5f                       /* where Pip sits */
#define CR_PY (CR_TOP + 2.2f)             /* the feet of somebody who sits up there */
/* sitting: the feet hang over the edge and swing, one after the other. sw 0..1 = how much */
static inline void cr_sit(Pose *p, float x, float t, float sw) {
    pose_rest(p, x, CR_PY); p->plant = 1; p->eyes = EY_DOT; p->mshape = MO_FLAT; p->browL = p->browR = 0.24f; p->kneel = 0.55f; p->plantLx = -0.8f; p->plantRx = 0.8f; float a = sinf(t * 4.2f) * sw; p->footL = 0.3f + 1.5f * a; p->footR = 0.3f - 1.5f * a; p->soleL = 0.45f + 0.45f * a; p->soleR = 0.45f - 0.45f * a; p->armL = p->armR = 0.55f; p->pawL = p->pawR = PW_HOLD;
}
/* Mr. Flops in the lap: both paws on him (cr_lap before the draw), and he is drawn after it. x = Pip's x, y = Pip's feet */
static inline void cr_lap(Pose *p, float x, float y) { rig_contact(p, 0, x - 2.5f, y - 4.7f, 1, 1); rig_contact(p, 1, x + 2.7f, y - 4.5f, 1, -1); }
static inline void cr_lap_flops(float good, float sway, uint8_t fur) {
    float x0 = rig_hand_x[0], y0 = rig_hand_y[0], x1 = rig_hand_x[1], y1 = rig_hand_y[1]; sp_flops(rig_body_x + 0.1f, rig_body_y + 2.2f, 0.62f, 0.16f + 0.05f * sway, good, sway, -1, 0);
    wd_blob_ol(x0, y0, 1.15f, 1.05f, 0, fur, INK, WB_OUT | WB_SHADE); wd_blob_ol(x1, y1, 1.15f, 1.05f, 0, fur, INK, WB_OUT | WB_SHADE);
}
/* Pip, the crayon behind one ear, any pose */
static inline void cr_draw(const Pose *p, float t, int air) {
    if (air) rig_shadow = 0;
    Skin k = gn_pip_skin(); sp_save(); rig_draw(&k, p, NULL, t); float hx = rig_head_x, hy = rig_head_y; sp_only(0, 0, 0, 0); nf_wax(hx + 4.3f, hy - 3.7f, k.s, -0.42f); rig_draw(&k, p, NULL, t); rig_shadow = PAL_PAINT(PAINT_NAVY, 0);
}

/* ------------------------------------------------ SC53: from Nana's side to the steps, up them, and up on the crate */
static const float CR_GO = 20.05f, CR_STEP = 21.0f, CR_TOSS = 21.80f, CR_JUMP = 22.10f, CR_ON = 23.014f, CR_PLOP = 23.871f, CR_LAP = 24.12f;
static inline float cr_b(float t, float a, float len) { float u = (t - a) / len; return u <= 0 || u >= 1 ? 0 : sinf(3.14159265f * u); }
static inline void cr_pip_up(float t) {
    Pose p; float good = 0.35f; int held = 1; float fx = 0, fy = 0, fa = 0;
    if (t < CR_STEP) {                                                 /* watches them; then remembers that there's something to sit on */
        pose_rest(&p, 77.0f, 6); p.eyes = EY_DOT; p.mshape = MO_FLAT; p.browL = p.browR = 0.3f; act_walk_to(&p, t * 30, CR_GO * 30, CR_STEP * 30, 77.0f, 62, 4); float w = seg(t, CR_GO - 0.2f, CR_GO); p.turn = lerp(-0.2f, -0.7f, w); act_focus(&p, lerp(-0.25f, -0.7f, w), -0.8f, lerp(-0.25f, -0.35f, w), 1);
    } else if (t < CR_JUMP) {                                          /* three slabs, three hops */
        static const float X[4] = { 62, 59.4f, 58.6f, 58.2f }, Y[4] = { 6, -3.2f, -6.6f, -10 }; float u = (t - CR_STEP) / 0.22f; int k = u > 2.999f ? 2 : (int)u; float q = fz_c01(u - k), j = fz_c01((q - 0.22f) / 0.78f); pose_rest(&p, lerp(X[k], X[k + 1], j), lerp(Y[k], Y[k + 1], j) - 3.4f * sinf(3.14159f * j) * (u < 3)); p.eyes = EY_DOT; p.mshape = MO_FLAT; p.browL = p.browR = 0.35f; p.turn = -0.66f; act_focus(&p, -0.62f, -0.7f, -0.55f, 1); if (u < 3) { p.sq = 1 - 0.12f * cr_b(q, 0, 0.26f) + 0.07f * sinf(3.14159f * j); p.legL = -1.5f * j * (1 - j) * 4; p.legR = 1.2f * j * (1 - j) * 4; }
        float th = seg(t, CR_TOSS - 0.14f, CR_TOSS); if (t > CR_TOSS - 0.2f) { p.sq *= 1 - 0.08f * cr_b(t, CR_TOSS - 0.14f, 0.16f) + 0.06f * cr_b(t, CR_TOSS, 0.2f); rig_contact(&p, 0, lerp(56.6f, 54.8f, th), lerp(-15.5f, -21.8f, th), th, 1); } p.sq *= 1 - 0.16f * seg(t, CR_JUMP - 0.10f, CR_JUMP); if (t >= CR_TOSS) held = 0;
    } else if (t < CR_ON) {                                            /* the paws have the edge. Kick; kick; and up */
        float up = seg(t, CR_JUMP, CR_JUMP + 0.07f), k1 = cr_b(t, 22.36f, 0.24f), k2 = cr_b(t, 22.65f, 0.24f), pull = seg(t, 22.76f, CR_ON), hang = t > CR_JUMP + 0.07f ? k_spring(t * 30, (CR_JUMP + 0.07f) * 30, 1, 1.0f, 0.16f) : 0; pose_rest(&p, lerp(lerp(58.2f, 59.6f, up), 51.0f, pull * pull), lerp(lerp(-10, -17.4f, up) - 1.6f * (k1 + k2), -29.6f, pull) + 0.9f * hang); p.eyes = pull > 0.2f || k1 + k2 > 0.4f ? EY_SQUINT : EY_DOT; p.mshape = MO_WOBBLE; p.browL = p.browR = -0.1f; p.turn = -0.62f; act_focus(&p, -0.5f, -0.5f, -0.6f, 1);
        p.lean = -0.10f - 0.35f * pull; p.sq = 1 + 0.10f * up * (1 - pull) - 0.05f * (k1 + k2); float sw = sinf(t * 21.9f) * (k1 + k2); p.legL = 1.5f * sw + 1.8f * pull; p.legR = -1.5f * sw + 2.6f * pull; p.footL = 1.6f * (k1 + k2) * (sw > 0) + 0.8f * pull; p.footR = 1.6f * (k1 + k2) * (sw < 0) + 2.0f * pull; rig_contact(&p, 0, lerp(52.8f, 46.6f, pull), CR_TOP - 0.5f, 1, 1); rig_contact(&p, 1, lerp(54.6f, 49.5f, pull), lerp(CR_TOP + 3.6f, CR_TOP - 0.3f, pull), 1, -1); held = 0;
    } else {                                                           /* round, and down: plop */
        float tr = k_ease(t, CR_ON + 0.18f, CR_ON + 0.46f), dn = seg(t, CR_PLOP - 0.22f, CR_PLOP), hit = t > CR_PLOP ? k_spring(t * 30, CR_PLOP * 30, 1, 1.0f, 0.15f) : 0, rd = seg(t, CR_LAP, CR_LAP + 0.16f) * (1 - seg(t, CR_LAP + 0.36f, CR_LAP + 0.46f)), lap = seg(t, CR_LAP + 0.16f, CR_LAP + 0.42f), sw = seg(t, 24.55f, 24.85f);
        cr_sit(&p, CR_PX, t - 24.55f, sw * 0.9f); p.x = lerp(51.0f, CR_PX, k_ease(t, CR_ON + 0.05f, CR_PLOP - 0.1f)); p.y = lerp(CR_TOP + 0.4f, CR_PY, dn * dn) - 2.2f * cr_b(t, CR_PLOP - 0.42f, 0.36f) - 0.8f * cr_b(t, CR_ON + 0.08f, 0.2f); p.kneel = lerp(0.75f * (1 - tr), 0.55f, dn); p.footL = lerp(0, p.footL, dn); p.footR = lerp(0, p.footR, dn); p.soleL *= dn; p.soleR *= dn; p.plantLx *= dn; p.plantRx *= dn;
        p.turn = lerp(-0.62f, -0.08f, tr); p.lean = -0.40f * (1 - tr); p.sq = 1 - 0.13f * hit - 0.05f * cr_b(t, 24.66f, 0.5f); act_focus(&p, lerp(-0.5f, -0.16f, tr), lerp(-0.6f, lerp(-0.7f, -0.55f, lap), tr), lerp(0.2f, lerp(0.45f, -0.1f, sw), rd + lap > 0 ? 1 : tr), 1); p.browL = p.browR = lerp(0.1f, 0.42f, sw); if (sw > 0.3f) p.shrugL = p.shrugR = -0.9f * sw;
        held = 0; if (dn > 0.02f && lap < 1) { rig_contact(&p, 0, lerp(CR_PX - 3.4f, 31.6f, rd), lerp(CR_TOP - 0.6f, CR_TOP - 4.0f, rd), dn, 1); rig_contact(&p, 1, CR_PX + 3.6f, CR_TOP - 0.7f, dn * (1 - lap), -1); }
        if (lap > 0) { float bx = lerp(31.6f, CR_PX - 2.5f, lap), by = lerp(CR_TOP - 4.0f, CR_PY - 4.7f, lap) - 1.6f * cr_b(lap, 0, 1); rig_contact(&p, 0, bx, by, 1, 1); rig_contact(&p, 1, lerp(CR_PX + 3.6f, CR_PX + 2.7f, lap), lerp(CR_TOP - 0.7f, CR_PY - 4.5f, lap), 1, -1); held = lap >= 1 ? 2 : 3; }
        if (t < CR_PLOP - 0.2f && tr < 0.5f) { rig_contact(&p, 0, 46.6f, CR_TOP - 0.4f, 1 - tr * 2, 1); rig_contact(&p, 1, 49.5f, CR_TOP - 0.3f, 1 - tr * 2, -1); }
    }
    if (!held) {                                                       /* he goes first: one arc, and he sits there and waits */
        float u = seg(t, CR_TOSS, CR_TOSS + 0.27f), v = fz_c01((t - CR_TOSS) / 0.27f), b = t > CR_TOSS + 0.27f ? k_spring(t * 30, (CR_TOSS + 0.27f) * 30, 1, 1.1f, 0.2f) : 0; fx = lerp(54.2f, 30.5f, v); fy = lerp(-23, CR_TOP - 3.4f, u) - 9 * sinf(3.14159f * v) + 0.3f * b; fa = -6.28318f * v * (v < 1) + 0.10f * b; sp_flops(fx, fy, 0.62f, fa, 0.35f, 0.3f * b, v < 1 ? 0.6f : -1, 0);
    }
    Skin k = gn_pip_skin(); if (t < CR_TOSS && held == 1) { p.pawL = PW_HOLD; cr_draw(&p, t * 30, 0); float s = 0.66f, gx, gy, a = 0.10f + 0.06f * sinf(t * 12); sp_flops_grip(s, a, 0, &gx, &gy); sp_flops(rig_hand_x[0] - gx, rig_hand_y[0] - gy, s, a, good, 0.2f * sinf(t * 12), 0, 0); rig_grip(0, 0.5f, 0.7f); return; }
    cr_draw(&p, t * 30, t > CR_JUMP); if (held == 2) cr_lap_flops(good, 0.2f * sinf(t * 2.2f), k.fur); if (held == 3) { float hx = rig_hand_x[0], hy = rig_hand_y[0]; { float q = fz_c01((t - CR_LAP - 0.16f) / 0.26f); sp_flops(lerp(hx + 0.8f, rig_body_x + 0.1f, q), lerp(hy + 0.8f, rig_body_y + 2.2f, q), 0.62f, lerp(-0.12f, 0.16f, q), good, 0.3f, -1, 0); } wd_blob_ol(hx, hy, 1.15f, 1.05f, 0, k.fur, INK, WB_OUT | WB_SHADE); }
}
static inline void cr_pip_up_sound(void) {
    for (int k = 0; k < 6; k++) tk_note(CR_GO + 0.14 + k * 0.2, 0.03, 66 + (k & 1) * 3, TKV_SQ25, 0.07f);
    for (int k = 0; k < 3; k++) { tk_slide(CR_STEP + k * 0.22 + 0.04, 0.08, 64 + k * 4, 74 + k * 4, TKV_TRI, 0.12f); tk_note(CR_STEP + (k + 1) * 0.22, 0.04, 50 + k * 2, TKV_NOISE, 0.12f); }
    tk_slide(CR_TOSS, 0.2, 70, 84, TKV_TRI, 0.12f); tk_slide(CR_TOSS + 0.27, 0.07, 92, 97, TKV_SINE, 0.14f); tk_slide(CR_JUMP, 0.08, 62, 78, TKV_TRI, 0.14f); tk_note(CR_JUMP + 0.07, 0.05, 48, TKV_NOISE, 0.14f);
    for (int k = 0; k < 4; k++) tk_note(22.38 + (k / 2) * 0.29 + (k & 1) * 0.11, 0.035, 52 + (k & 1) * 3, TKV_NOISE, 0.13f);
    tk_slide(22.76, 0.24, 60, 72, TKV_TRI, 0.10f); tk_note(CR_ON, 0.05, 46, TKV_NOISE, 0.13f); tk_note(CR_PLOP, 0.07, 43, TKV_TRI, 0.20f); tk_note(CR_PLOP, 0.05, 45, TKV_NOISE, 0.14f); tk_slide(CR_LAP + 0.2, 0.10, 90, 95, TKV_SINE, 0.10f); tk_slide(24.68, 0.34, 76, 68, TKV_SINE, 0.08f);
}
#endif

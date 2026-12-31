/* sc53.c - SC53 (4-05) EXT. BANDSTAND - NIGHT. Four seconds of nothing at all, and then the Mayor flaps up over
 * everybody's heads: "Right! Everybody home! Lovely weather tonight!" Nobody is to look at the boards; everybody
 * does. He lifts the schedule to write the last line, and the grey sheet behind it stands up: "You never asked
 * where it went." Fold, fold, into the pocket where something crinkles. "Old draft!" 23:00 Home! A+.
 * His motif runs through all of it on one grid. The mute takes its top note away, and he writes the last line and
 * stamps it on its six notes. The town goes home; Pip climbs up on the crate that says DO NOT OPEN. */
#include "tk.h"
#include "wd.h"
#include "sets.h"
#include "mayor.h"
#include "cast.h"
#include "show.h"
#include "story_props.h"
#include "bake_set.h"
#include "gate_set.h"
#include "giggle_night.h"
#include "pocket.h"
#include "chalk.h"
#include "launch_props.h"
#include <math.h>
#include <string.h>
#define SHOTS(X) X(a_up, 1.5) X(b_home, 3.4) X(c_breath, 1.5) X(d_boards, 1.7) X(e_turn, 1.5) X(f_official, 1.4) X(g_lift, 1.4) X(h_grey, 2.3) X(i_fold, 0.1333) \
    X(j_pocket, 0.4667) X(k_old, 0.8) X(l_nana, 0.7) X(m_card, 2.2) X(n_go, 3.2) X(o_crate, 2.8)
#include "scene_tl.h"
#undef SHOT
#define SHOT(name, ...) \
    void scene_##name(int f, int n) { float ta = (float)tk_scene_start(#name) + f / 30.0f; (void)n; G0 = ta - f / 30.0f; __VA_ARGS__ } \
    void scene_##name##_audio(double t0, double dur) { (void)t0; (void)dur; }
static float G0;
static float tm53(float f) { return fmaxf(f / 30, G0); }
#define bump fz_bump
/* the MAYOR motif: c12 c12 c12 e4 g4 >c4<, one bar = four beats. Bar 0 begins with "Right!"; the scene opens in the bar before it */
#define BT 0.428571f
#define BAR(k) (1.585714f + 1.714286f * (k))
static const float T_LAND = 1.157143f, T_R = 1.585714f, T_E = 2.014286f, T_L = 3.085714f, T_LL = 4.05f, T_SIGH = 4.95f, T_N = 6.514286f, T_PEEK = 7.74f, T_HEADS = 8.12f, T_SNAP = 9.10f, T_PEN = 9.80f, T_O = 9.728571f, T_SHEET = 11.66f, T_POP = 12.3f, T_FREEZE = 12.4f, T_FOLD = 14.7f, T_IN = 14.8333f, T_D = 15.3f, T_LOOK = 16.27f, T_W = 17.014286f, T_STAMP = 18.3f;
#define GX (-36.0f)                                                    /* where he stands: the front edge, on the half that still has a roof */
#define GS 0.90f

/* ------------------------------------------------ what he says */
static float say53(const char *id, float t, float at, float len) { if (lip_ready(id)) return lip(id, (int)((t - at) * 30), 0); float a = t - at; if (a < 0 || a > len) return 0; return (0.22f + 0.62f * fabsf(sinf(a * 11.8f)) * (0.72f + 0.28f * sinf(a * 5.3f + 1))) * fz_c01((len - a) * 14); }
static float mouth53(float t) {
    if (t < 5 && lip_ready("a4_05_mayor_01")) return lip("a4_05_mayor_01", (int)((t - T_R) * 30), 0);
    float v = 0; if (t < 5) { v = fmaxf(say53("-", t, T_R, 0.32f), say53("-", t, T_E, 0.86f)); v = fmaxf(v, fmaxf(say53("-", t, T_L, 0.84f), say53("-", t, T_LL, 0.78f))); return v; }
    if (t < 9) return say53("a4_05_mayor_03", t, T_N, 1.2f);
    if (t < 12) return say53("a4_05_mayor_04", t, T_O, 1.16f);
    return say53("a4_05_mayor_02", t, T_D, 0.56f);
}
static void words53(float t) {
    fa_caption("Right! Everybody home!", t, T_R, 1.5f); fa_caption("Lovely weather tonight!", t, T_L, T_LL - T_L); fa_caption("Lovely, lovely weather!", t, T_LL, 0.85f);
    fa_caption("Nobody look at the boards!", t, T_N, 1.58f); fa_caption("Let's make it OFFICIAL!", t, T_O, 1.27f); fa_caption("Old draft!", t, T_D, 0.8f);
}

/* ------------------------------------------------ THE MAYOR */
static float fly(float t) { return 1 - seg(t, T_LAND - 0.02f, T_LAND + 0.04f); }
static float gone(float t) { float u = fz_c01((t + 0.10f) / (T_LAND + 0.10f)); return u * u * (3 - 2 * u); }
static void giggs(float f, Mayor *m, void *ctx) {
    (void)ctx; float t = tm53(f); mayor_default(m, GX, Y_STAGE, GS, f); m->blink = 0; m->front = 1; m->fan = 0.45f; m->flutter = 0.14f; m->armL = -0.55f; m->armR = 0.55f; m->expr = MX_GRIN; m->mouth = mouth53(t);
    if (G0 < 1.4f) {                                                   /* off the grass, over all of them, and down on the top note */
        float u = gone(t), w = sinf(f * 1.31f), fl = fly(t), hit = t > T_LAND ? k_spring(f, T_LAND * 30, 1, 1.15f, 0.17f) : 0; m->x = lerp(121, GX, u); m->y = lerp(lerp(3, -14, u), Y_STAGE, seg(t, 0.9f, T_LAND)) - 33 * sinf(SP_PI * powf(u, 0.86f)) - 1.6f * w * fl; m->lean = -0.20f * fl * sinf(SP_PI * u); m->squash = 1 + 0.09f * fl * (1 - u) - 0.24f * hit;
        m->legL = -1.6f * fl; m->legR = -2.4f * fl; m->footL = 0.9f * fl; m->footR = 0.4f * fl; m->fan = 0.45f + 0.5f * fl; m->flutter = 0.14f + 0.9f * fl; m->armL = lerp(-0.62f, -1.5f - 1.05f * w, fl); m->armR = lerp(0.62f, 1.5f + 1.05f * w, fl); m->look_x = -0.7f * fl; m->look_y = 0.5f * fl; m->hat_stretch = 0; m->hat_tilt = 0.10f * hit; m->brow_up = 0.7f; m->expr = MX_HAPPY; return;
    }
    if (G0 < 4.7f) {                                                   /* every inch the host */
        float r = fa_beat(t, T_R - 0.03f, T_R + 0.12f, T_E - 0.08f, T_E + 0.10f), sh = bump(t, T_E, 0.40f) + bump(t, T_E + BT, 0.40f), sky = fa_beat(t, T_L - 0.06f, T_L + 0.20f, T_LL - 0.15f, T_LL + 0.06f), lov = seg(t, T_LL, T_LL + 0.18f), eye = fa_beat(t, 4.30f, 4.38f, 4.58f, 4.66f);
        m->armL = -0.62f - 1.35f * r - 0.95f * (t > T_E && t < T_L) - 0.35f * sh; m->armR = 0.62f + 1.35f * r; m->reachL = 3.5f * r; m->reach = 3.5f * r; m->fan = 0.55f + 0.40f * r + 0.15f * sky; m->squash = 1 - 0.06f * bump(t, T_R - 0.13f, 0.14f) + 0.045f * r + 0.02f * sh; m->flutter = 0.14f + 0.5f * r;
        m->head_dy = 0.7f * sh - 0.6f * r; m->head_tilt = 0.08f * sky - 0.06f * lov; m->head_pitch = -0.35f * sky; m->look_y = -0.8f * sky + 0.1f; m->look_x = 0.45f * sky + 0.95f * eye; m->brow_up = 0.8f * r + 0.6f * sky; m->hat_tilt = 0.07f * sinf((t - T_R) * 7.33f) * (1 - lov);
        m->lean = 0.05f * sinf((t - T_R) * 3.67f) + 0.05f * lov; m->expr = lov > 0.5f ? MX_FIXED : sky > 0.5f ? MX_HAPPY : MX_GRIN; m->head_dx = 0.9f * lov; return;
    }
    if (G0 < 8.0f) {                                                   /* the finger. And he looks himself, with one eye */
        float wag = seg(t, T_N - 0.10f, T_N + 0.08f) * (1 - seg(t, 7.72f, 7.8f)), q = sinf((t - T_N) * 14.66f), pk = fa_beat(t, T_PEEK, T_PEEK + 0.07f, T_PEEK + 0.22f, T_PEEK + 0.28f);
        m->lean = 0.06f * wag; m->head_dx = 1.0f * wag; m->head_tilt = 0.07f * q * wag; m->head_dy = 0.4f * wag; m->brow_up = 0.7f * wag; m->look_x = 0.98f * pk; m->look_y = 0.1f; m->expr = pk > 0.3f ? MX_FIXED : MX_GRIN; m->fan = 0.55f; m->armL = -0.75f; return;
    }
    if (G0 < 10.9f) {                                                  /* the pen */
        float up = seg(t, T_PEN, T_PEN + 0.14f) * (1 - seg(t, 10.80f, 10.98f)), dip = bump(t, T_PEN - 0.16f, 0.2f), off = bump(t, BAR(5), 0.34f);
        m->squash = 1 - 0.05f * dip + 0.05f * up; m->armL = -0.8f - 0.75f * up; m->fan = 0.5f + 0.45f * up; m->flutter = 0.14f + 0.4f * up; m->head_dy = 0.9f * off - 0.5f * up; m->head_tilt = 0.09f * up - 0.05f * off; m->look_x = 0.45f * up; m->look_y = 0.35f * dip - 0.35f * up; m->brow_up = 0.8f * up; m->expr = MX_GRIN; return;
    }
    if (G0 < 12.35f) {                                                 /* he lifts the schedule. Something else comes with it */
        float lk = seg(t, 11.0f, 11.12f), hit = seg(t, T_POP, T_POP + 0.034f), st = t >= T_FREEZE; m->look_y = 0.9f * lk; m->head_dy = 1.3f * lk - 1.8f * hit; m->head_pitch = 0; m->expr = hit > 0.5f ? MX_SHOCK : MX_GRIN; m->eye_pop = 0.45f * hit; m->squash = 1 + 0.045f * hit; m->brow_up = 0.8f * hit; m->flutter = st ? 0 : 0.14f + 0.55f * fa_beat(t, 11.05f, 11.2f, T_POP, T_POP + 0.05f); m->fan = 0.55f + 0.2f * hit; m->hat_stretch = 0.10f * hit; m->head_tilt = 0.05f * lk * (1 - hit); return;
    }
    /* "Old draft!": brisk, far too casual */
    float fl = fa_beat(t, T_D - 0.02f, T_D + 0.10f, T_D + 0.44f, T_D + 0.60f), eye = fa_beat(t, 15.80f, 15.86f, 15.98f, 16.04f); m->expr = t < T_D + 0.05f ? MX_FIXED : MX_GRIN; if (t > 15.78f) m->expr = MX_FIXED; m->head_tilt = 0.11f * fl; m->head_dx = 0.8f * fl; m->brow_up = 0.9f * fl; m->look_x = -0.3f * fl + 0.95f * eye; m->look_y = 0.35f * eye; m->squash = 1 + 0.03f * fl; m->fan = 0.5f; m->sweat = 0.7f; m->armL = -0.6f;
}
static void feather(float x, float y, float a, float s) { wd_blob_ol(x, y, 2.3f * s, 1.55f * s, a, PAL_PAINT(PAINT_CARAMEL, 1), SP_INK, WB_OUT | WB_SHADE); }
static void finger(float x, float y, float a, float s) { wd_blob_ol(x + cosf(a) * 2.7f * s, y + sinf(a) * 2.7f * s, 2.9f * s, 0.95f * s, a, PAL_PAINT(PAINT_RUST, 2), SP_INK, WB_OUT | WB_SHADE); feather(x, y, a, s); }
/* his quill: (x, y) = where he holds it, a = where the nib points, about 12 long */
static void quill53(float x, float y, float a, float s) {
    const float c = cosf(a) * s, d = sinf(a) * s; const uint8_t p0 = PAL_PAINT(PAINT_MAGENTA, 0), p1 = PAL_PAINT(PAINT_MAGENTA, 1), p2 = PAL_PAINT(PAINT_MAGENTA, 2);
#define Q(u, v) x + (u) * c - (v) * d, y + (u) * d + (v) * c
    wd_line(Q(3.4f, 0), Q(-8, 0), 0.9f * s, SP_INK); wd_blob_ol(Q(-6.2f, 0), 4.6f * s, 1.75f * s, a, p1, SP_INK, WB_OUT); wd_blob(Q(-6.6f, -0.5f), 3.4f * s, 0.7f * s, a, p2, 0); wd_line(Q(-1.6f, 0), Q(-9.6f, 0), 0.4f * s, p0); wd_line(Q(2.2f, 0), Q(-1.6f, 0), 0.45f * s, PAL_UI_CREAM); wd_tri(Q(2.0f, -0.65f), Q(2.0f, 0.65f), Q(4.4f, 0), PAL_PAINT(PAINT_HONEY, 1));
#undef Q
}
/* the clipboard, from behind: a brown back, the clip over its top edge */
static void board_back(float x, float y, float s) { wd_quad(x - 6.2f * s, y - 7.4f * s, x + 6.2f * s, y - 7.4f * s, x + 6.0f * s, y + 7.4f * s, x - 6.0f * s, y + 7.4f * s, PAL_PAINT(PAINT_CHOCOLATE, 2), SP_INK); wd_line(x - 5.4f * s, y - 6.5f * s, x + 5.4f * s, y - 6.5f * s, 0.4f * s, PAL_PAINT(PAINT_CARAMEL, 1)); wd_line(x - 4, y - 2 * s, x + 3.2f * s, y - 1.8f * s, 0.01f, PAL_PAINT(PAINT_CHOCOLATE, 1)); wd_line(x - 2, y + 3 * s, x + 4.6f * s, y + 3.1f * s, 0.01f, PAL_PAINT(PAINT_CHOCOLATE, 1)); }
static void clip_back(float x, float y, float s) { wd_quad(x - 2.7f * s, y - 8.4f * s, x + 2.7f * s, y - 8.4f * s, x + 2.4f * s, y - 5.6f * s, x - 2.4f * s, y - 5.6f * s, PAL_GRAY_L, SP_INK); }
/* the board in the far wing: held out to the side, its face to us. It never lies over his face */
static void side_board(const Mayor *m) {
    float hx = mayor_hand_x[0], hy = mayor_hand_y[0], dx = hx - m->x, dy = hy - (m->y - 22), L = sqrtf(dx * dx + dy * dy) + 0.01f; dx /= L; dy /= L; sp_clipboard(hx + dx * 5.0f, hy + dy * 5.0f, 0.88f, 0.5f * dx * (dy < 0 ? -dy + 0.3f : 0.3f), 0, 1, 3); feather(hx + dx * 1.5f, hy + dy * 1.5f, atan2f(dy, dx), 0.95f);
}
/* loose feathers: they fall where he has been */
static void loose(float t) {
    for (int k = 0; k < 5; k++) { float t0 = 0.22f + k * 0.17f, a = t - t0; if (a < 0 || a > 1.3f) continue; float u = gone(t0), x = lerp(121, GX, u) + 7 * sinf(a * 4.2f + k * 2) - 4 * a, y = lerp(3, -14, u) - 33 * sinf(SP_PI * powf(u, 0.86f)) - 9 + 17 * a + 3 * sinf(a * 8.4f + k); wd_blob_ol(x, y, 2.4f, 0.85f, 0.7f * cosf(a * 4.2f + k * 2), PAL_PAINT(k & 1 ? PAINT_RUST : PAINT_CARAMEL, 1), SP_INK, WB_OUT); }
}

/* ------------------------------------------------ the ones on the steps and beside them. They follow him over with their heads */
static void mayor_at(float t, float *x, float *y) { float u = gone(t); *x = lerp(121, GX, u); *y = lerp(lerp(3, -14, u), Y_STAGE, seg(t, 0.9f, T_LAND)) - 33 * sinf(SP_PI * powf(u, 0.86f)) - 22; }
static void eyes_to(float t, float lag, float x, float y, float *gx, float *gy) { float mx, my; mayor_at(t - lag, &mx, &my); *gx = fminf(1, fmaxf(-1, (mx - x) / 34)); *gy = fminf(0.8f, fmaxf(-1, (my - y) / 30)); }
static void steps53(float t) {
    Bones b; float gx, gy; bones_default(&b, 15.5f, -3.4f, 1, 0); bones_lod = 1; b.open = 1; b.sit = 1; b.hip_dy = 6.4f; b.legL = -0.6f; b.legR = 0.6f; eyes_to(t, 0.05f, 15.5f, -40, &gx, &gy); b.look = gx; b.skull_tilt = 0.13f * gx; b.skull_dy = 0.8f * gy; b.jaw = 0.10f + 0.25f * bump(t, 0.52f, 0.5f);
    for (int i = 0; i < 2; i++) { b.hold[i] = 1; b.hold_x[i] = i ? 19.4f : 11.6f; b.hold_y[i] = i ? -11.4f : -11.6f; b.hold_a[i] = i ? 0.18f : 2.96f; b.hold_n[i] = 1; } bones_draw(&b);
    Pose fp, sp; Pet q; hg_fuzz(&fp, t, 1, 0, 1, 1, HG_OUTX, HG_OUTY); hg_sunny(&sp, t, HG_SX, 1); eyes_to(t, 0.02f, HG_FX, -26, &gx, &gy); fp.look_x = gx; fp.look_y = gy; fp.head_yaw = 0.35f * gx; fp.browL = fp.browR = 0.55f; fp.head_pitch = -0.25f * fmaxf(0, -gy); eyes_to(t, 0, HG_SX, -24, &gx, &gy); sp.eyes = EY_DOT; sp.look_x = gx; sp.look_y = gy; sp.head_pitch = -0.25f * fmaxf(0, -gy); sp.browL = sp.browR = 0.5f;
    { float w = bump(t, 0.34f, 0.42f); sp.ear_one[0] = -0.45f * w; sp.ear_one[1] = -0.30f * w; sp.sq *= 1 - 0.05f * w; } memset(&q, 0, sizeof q); rig_pet_rest(&q, 0, 0, 0.66f, t * 30); q.look_x = gx; q.look_y = gy; q.mood = 0; hg_draw(&fp, &sp, &q, t, 2.35f + 0.08f * sinf(t * 13), hg_lick(t) - 0.6f * bump(t, 0.40f, 0.5f));
    static const float X[3] = { 84, 92.5f, 104 }; static const int O[3] = { 0, 2, 1 };
    for (int o = 0; o < 3; o++) {
        int i = O[o]; Skin k = i == 0 ? sk_bloom() : i == 1 ? gn_pip_skin() : sk_nana(); Pose p; eyes_to(t, 0.03f, X[i], i == 1 ? -8 : -20, &gx, &gy); ca_pose(&p, X[i], i == 1 ? 6 : 4.4f, 0.42f * gx, gx, gy); p.head_pitch = -0.3f * fmaxf(0, -gy); p.browL = p.browR = 0.5f; p.armL = p.armR = 0.5f; p.mshape = i == 1 ? MO_O : MO_FLAT; p.sq = 1 - 0.05f * bump(t, 0.10f + 0.05f * (2 - i), 0.3f);
        if (i == 1) { p.pawL = p.pawR = PW_HOLD; rig_contact(&p, 0, X[1] - 1.7f, -1.4f, 1, 1); rig_contact(&p, 1, X[1] + 1.7f, -1.2f, 1, -1); rig_draw(&k, &p, NULL, t * 30); float x0 = rig_hand_x[0], y0 = rig_hand_y[0], x1 = rig_hand_x[1], y1 = rig_hand_y[1]; sp_flops(rig_body_x + 0.4f, rig_body_y + 1.9f, 0.62f, 0.35f, 0, 0, -1, 0); wd_blob_ol(x0, y0, 1.15f, 1.05f, 0, PAL_WHITE, INK, WB_OUT | WB_SHADE); wd_blob_ol(x1, y1, 1.15f, 1.05f, 0, PAL_WHITE, INK, WB_OUT | WB_SHADE); continue; }
        if (i == 2) { p.pawR = PW_HOLD; rig_contact(&p, 1, X[2] + 1.6f, -9.4f, 1, -1); p.pawL = PW_HOLD; } rig_draw(&k, &p, NULL, t * 30);
    }
}
static void tray53(float dx, float dy) { float ox = wd_cx, oy = wd_cy; wd_cam(ox - dx, oy - dy, wd_z); ca_tray(); ca_candle(-7, -18, 0, 0, -1); ca_candle(0, -18, 0, 0, -1); wd_blob_ol(7, -18, 2.05f, 0.70f, 0, PAL_PAINT(PAINT_HONEY, 1), INK, WB_SHADE); wd_cam(ox, oy, wd_z); }
static void night53(float t, float gx, float gy) { (void)t; pa_reset(); ca_stage(24.5f); gt_glow(gx, gy, 1); fz_steps(); }

SHOT(a_up, {
    wd_cam(27, -40, 1.40f); night53(ta, HG_OUTX, -21); lp_boards(); tray53(0, 0); steps53(ta); loose(ta); Mayor m; mayor_solve(giggs, NULL, ta * 30, &m); if (ta >= T_LAND - 0.1f) wd_blob(m.x, Y_STAGE + 0.6f, 9, 1.3f, 0, PAL_PAINT(PAINT_JET, 0), 0); mayor_draw(&m); side_board(&m); pa_reset(); fz_dim(1, 0); st_heads(ta, 21, 0.98f, -66, 118, 9, 31, 0, 0.55f * lerp(1, -1, gone(ta)), ST_NIGHT, -999); fz_dim(0, 2); pa_reset(); if (ta >= T_LAND && ta < T_LAND + 0.1f) tk_post_shake(0, ((int)(ta * 30 + 0.5f) & 1) ? 1 : -1);
})
/* the near wing goes to a place in every one of them */
static void act53(float t, Mayor *m) {
    float ax, ay, w = 0, tx = 0, ty = 0; mayor_solve(giggs, NULL, t * 30, m); mayor_hand_at(m, 1, &ax, &ay);
    if (G0 < 4.7f) {
        float r = fa_beat(t, T_R - 0.05f, T_R + 0.13f, T_E - 0.10f, T_E + 0.08f), sh = fa_beat(t, T_E - 0.06f, T_E + 0.10f, 2.88f, 3.06f), out = bump(t, T_E, 0.40f) + bump(t, T_E + BT, 0.40f), sky = fa_beat(t, T_L - 0.04f, T_L + 0.24f, T_LL - 0.12f, T_LL + 0.06f), lov = seg(t, T_LL, T_LL + 0.16f), s = r + sh + sky + lov + 0.0001f;
        tx = (r * (m->x + 18.5f) + sh * (m->x + 13 + 6.5f * out) + sky * (m->x + 15.0f + 6 * seg(t, T_L + 0.1f, T_LL - 0.1f)) + lov * (m->x + 6.0f)) / s; ty = (r * (m->y - 41) + sh * (m->y - 20 - 7 * out) + sky * (m->y - 45.0f + 4 * seg(t, T_L + 0.1f, T_LL - 0.1f)) + lov * (m->y - 19.5f - 1.4f * bump(t, 4.36f, 0.2f))) / s; w = fz_c01(s);
    } else if (G0 < 8.0f) { float q = sinf((t - T_N) * 14.66f); w = seg(t, T_N - 0.12f, T_N + 0.06f); tx = m->x + 14.5f + 2.6f * q * (t < T_PEEK); ty = m->y - 27.5f + 0.7f * fabsf(q); }
    else if (G0 > 15 && G0 < 16) { float fl = fa_beat(t, T_D - 0.04f, T_D + 0.08f, T_D + 0.42f, T_D + 0.62f); w = 1; tx = m->x + 6.0f + 9.5f * fl + 2.0f * sinf(t * 22) * fl; ty = m->y - 15.0f - 12.5f * fl; }
    if (w > 0) mayor_near_hand(m, lerp(ax, tx, w), lerp(ay, ty, w), NULL, NULL);
}
SHOT(b_home, { wd_cam(-33, -36.5f, 2.62f); night53(ta, HG_OUTX, -21); tray53(0, 0); Mayor m; act53(ta, &m); wd_blob(m.x, Y_STAGE + 0.6f, 9, 1.3f, 0, PAL_PAINT(PAINT_JET, 0), 0); mayor_draw(&m); side_board(&m); pa_reset(); words53(ta); })

/* ------------------------------------------------ the town, from the stage: their backs are to their own fair, and the boards are on OUR left */
static float late(int i, float gap) { return gap * (FZ_CX[i] + 56) + (i < 6 ? 0 : 0.5f * gap * 9); }
static int hatted(int i) { return i == 1 || i == 3 || i == 5; }                    /* the cat, the panda bear and the last cat in the front row: 3, 30 and 7 */
static void bare(Skin *k) { k->extras &= ~(RX_CAP | RX_BERET | RX_PARTYHAT | RX_BOW | RX_FLOWER | RX_TUFT); }
static void hat53(int i, float x, float y, float s, float a, int dir) {                    /* a cloth cap, a straw hat, a cap */
    const float c = cosf(a) * s, d = sinf(a) * s;
#define H(u, v) x + (u) * dir * c - (v) * d, y + (u) * dir * d + (v) * c
    if (i == 3) { const uint8_t st = PAL_PAINT(PAINT_HONEY, 2), sd = PAL_PAINT(PAINT_CARAMEL, 1); wd_blob_ol(H(0, 0.4f), 8.8f * s, 1.9f * s, a, st, SP_INK, WB_OUT | WB_SHADE); wd_quad(H(-4.6f, 0), H(4.6f, 0), H(4.0f, -4.6f), H(-4.0f, -4.6f), st, SP_INK); wd_quad(H(-4.5f, -0.2f), H(4.5f, -0.2f), H(4.3f, -1.8f), H(-4.3f, -1.8f), PAL_PAINT(PAINT_CHERRY, 1), 0); wd_line(H(-3, -3.2f), H(3, -3.2f), 0.01f, sd); }
    else { const uint8_t h = i == 1 ? PAL_PAINT(PAINT_MINT, 1) : PAL_PAINT(PAINT_COBALT, 1); wd_blob_ol(H(0, -1.4f), 6.6f * s, 3.2f * s, a, h, SP_INK, WB_OUT | WB_SHADE); wd_quad(H(2, -0.9f), H(9.4f, -0.4f), H(9.2f, 1.0f), H(1.6f, 0.9f), wd_dk(h), SP_INK); wd_blob(H(0, -4.4f), 0.8f * s, 0.7f * s, 0, wd_dk(h), 0); }
#undef H
}
static float back_on(float t, int i) { return seg(t, T_SIGH + 0.52f + late(i, 0.0032f), T_SIGH + 0.80f + late(i, 0.0032f)); }
static void town53(float f, Pose *p, void *ctx) {
    const int i = *(const int *)ctx; float t = tm53(f), g = FZ_CX[i] < 0 ? 0.26f : -0.22f; pose_rest(p, FZ_CX[i], fz_cy(i)); p->plant = 1; act_focus(p, g, g * 1.6f, -0.35f, 1); p->eyes = EY_DOT; p->mshape = MO_FLAT; p->browL = p->browR = 0.3f; p->armL = p->armR = 0.45f; p->pawL = p->pawR = PW_HOLD;
    if (t < 7) {                                                         /* they have held it since nine o'clock. It goes through them from the front to the sides */
        float a = T_SIGH + 0.0042f * fabsf(FZ_CX[i] - 2) + (i < 6 ? 0 : 0.10f), in = bump(t, a - 0.12f, 0.24f), out = k_ease(t, a, a + 0.22f), dn = bump(t, a, 0.72f), lg = i == 2 ? bump(t, 5.55f, 0.8f) : 0;
        p->sq = 1 + 0.045f * in - 0.075f * dn + 0.03f * fabsf(sinf(t * 21)) * lg; p->shrugL = p->shrugR = 1.6f * in - 1.7f * dn; p->head_pitch = 0.16f * dn; p->blink = bump(t, a + 0.06f, 0.36f); p->browL = p->browR = 0.55f - 0.30f * out; p->mshape = dn > 0.35f && t < a + 0.45f ? MO_O : out > 0.5f ? MO_SMILE : MO_FLAT; p->smile = 0.45f * out; p->ears = 1 - 0.22f * dn;
        if (lg > 0.1f) { p->mshape = MO_OPEN; p->mouth = 0.7f * lg; p->eyes = EY_HAPPY; p->blink = 0; p->head_tilt = 0.12f * lg; }
        if (hatted(i)) { float u = back_on(t, i), s = fz_cs(i); rig_contact(p, 1, p->x + lerp(2.6f, 5.6f, u) * s, p->y - lerp(11.5f, 32.0f, u) * s, 1, -1); rig_contact(p, 0, p->x - lerp(2.6f, 5.0f, 0) * s, p->y - 11.0f * s, 1, 1); p->head_pitch += 0.12f * bump(u, 0.55f, 0.9f); }
        act_idle(p, f + i * 17, 30 + i * 5, 0.25f); if (lg > 0.1f) p->blink = 0;
        return;
    }
    /* "nobody look at the boards": the ones next to them first */
    float a = T_HEADS + late(i, 0.0058f), b = T_SNAP + late(i, 0.0029f), u = k_back(t, a, a + 0.17f, 1.2f) - k_back(t, b, b + 0.085f, 1.25f), ab = fabsf(u); p->turn = lerp(g * 0.78f, -0.80f, u); p->head_dx = -1.1f * u; act_focus(p, lerp(g, -0.95f, u), lerp(g * 1.6f, -1, fz_c01(ab * 1.7f)), lerp(-0.35f, -0.12f, u), 1); p->browL = p->browR = 0.3f + 0.35f * ab; p->mshape = u > 0.6f ? MO_O : MO_FLAT; p->lean = -0.12f * u; p->ears = 1 + 0.10f * bump(t, a, 0.3f) - 0.12f * bump(t, b, 0.26f); p->sq = 1 + 0.035f * bump(t, a, 0.24f) - 0.045f * bump(t, b, 0.22f); if (t > b + 0.1f) { p->mshape = MO_SMILE; p->smile = 0.25f; p->look_x = 0; p->look_y = -0.5f; }
}
static void faces53(float t, int a, int b) {
    for (int i = a; i < b; i++) {
        Skin k = sk_citizen(FZ_WHO[i]); k.s = fz_cs(i); if (hatted(i)) bare(&k); if (i < 6) { k.rim = PAL_PAINT(PAINT_HONEY, 1); k.rim_side = FZ_CX[i] < 0 ? 1 : -1; } rig_shadow = PAL_PAINT(PAINT_JET, 0); rig_play(&k, town53, &i, t * 30, NULL);
        if (hatted(i)) { float u = t < 7 ? back_on(t, i) : 1, s = k.s, hx = rig_hand_x[1], hy = rig_hand_y[1], wx = rig_head_x, wy = rig_top_y + 3.4f * s, set = seg(u, 0.72f, 1), x = lerp(hx - 2.4f * s, wx, set), y = lerp(hy + 0.6f * s, wy, set); hat53(i, x, y, s, lerp(0.10f, 0, set), 1); if (u < 1 || t < 6.2f) wd_blob_ol(hx, hy, 2.05f * s, 1.85f * s, 0, k.fur, SP_INK, WB_OUT | WB_SHADE); }
    }
}
static void out53(float t) { wd_cam(-3, -4, 2.05f); pa_reset(); dk_fair(24.5f, -999); dk_string(24.5f); fz_dim(1, 0); faces53(t, 6, FZ_N); fz_dim(0, 2); nf_halo(wd_cx - 47, wd_cy + 18, 6, 46, PAL_RAMP(RAMP_WOOD, 2), 0.7f); faces53(t, 0, 6); pa_reset(); }
SHOT(c_breath, { out53(ta); })
SHOT(d_boards, {
    wd_cam(-15, -36, 2.42f); night53(ta, HG_OUTX, -21); tray53(0, 0); Bones b; float lk = seg(ta, T_N + 0.75f, T_N + 1.0f); bones_default(&b, 15.5f, -3.4f, 1, 0); bones_lod = 1; b.open = 1; b.sit = 1; b.hip_dy = 6.4f; b.legL = -0.6f; b.legR = 0.6f; b.jaw = 0.10f + 0.12f * lk; b.look = lerp(-0.85f, 0.95f, lk); b.skull_tilt = lerp(-0.08f, 0.16f, lk);
    for (int i = 0; i < 2; i++) { b.hold[i] = 1; b.hold_x[i] = i ? 19.4f : 11.6f; b.hold_y[i] = i ? -11.4f : -11.6f; b.hold_a[i] = i ? 0.18f : 2.96f; b.hold_n[i] = 1; } bones_draw(&b);
    Mayor m; act53(ta, &m); wd_blob(m.x, Y_STAGE + 0.6f, 9, 1.3f, 0, PAL_PAINT(PAINT_JET, 0), 0); mayor_draw(&m); side_board(&m); finger(mayor_hand_x[1], mayor_hand_y[1], -1.5708f + 0.30f * sinf((ta - T_N) * 14.66f) * (ta < T_PEEK), 0.95f); pa_reset(); words53(ta);
})
SHOT(e_turn, { out53(ta); })

/* ------------------------------------------------ the pen, with a flourish: out of his coat, two loops, and a full stop in the air */
static void pen_way(float t, const Mayor *m, float *x, float *y, float *a) {
    float in = seg(t, T_PEN - 0.16f, T_PEN - 0.02f), up = k_ease(t, T_PEN, T_PEN + 0.13f), lp = seg(t, T_PEN + 0.10f, BAR(5) + 0.04f), r = 6.4f * (1 - 0.55f * lp) * seg(t, T_PEN + 0.08f, T_PEN + 0.2f) * (1 - seg(t, BAR(5) - 0.02f, BAR(5) + 0.10f)), th = lp * 12.566f - 1.2f, dn = k_ease(t, 10.74f, 10.95f), ax, ay; mayor_hand_at(m, 1, &ax, &ay);
    float bx = lerp(lerp(ax, m->x + 3.4f, in), m->x + 16.5f, up), by = lerp(lerp(ay, m->y - 20, in), m->y - 34, up); *x = lerp(bx + r * cosf(th), m->x + 8, dn); *y = lerp(by + r * sinf(th), m->y - 21, dn); *a = lerp(lerp(2.6f, 1.95f + 0.45f * sinf(th), up), 2.5f, dn);
}
SHOT(f_official, {
    wd_cam(-30, -38.0f, 2.95f); night53(ta, HG_OUTX, -21); tray53(0, 0); Mayor m; mayor_solve(giggs, NULL, ta * 30, &m); float x; float y; float a; pen_way(ta, &m, &x, &y, &a); if (ta > T_PEN - 0.18f) mayor_near_hand(&m, x, y, NULL, NULL);
    wd_blob(m.x, Y_STAGE + 0.6f, 9, 1.3f, 0, PAL_PAINT(PAINT_JET, 0), 0); mayor_draw(&m); side_board(&m);
    if (ta >= T_PEN) {
        float px = 0; float py = 0; if (ta < BAR(5) + 0.06f) for (int k = 0; k < 7; k++) { float qx; float qy; float qa; pen_way(ta - k * 0.0167f, &m, &qx, &qy, &qa); qx -= cosf(qa) * 10.0f; qy -= sinf(qa) * 10.0f; if (k && ta - k * 0.0167f > T_PEN + 0.02f) wd_line(px, py, qx, qy, 1.15f - 0.14f * k, k < 3 ? PAL_PAINT(PAINT_LEMON, 2) : PAL_PAINT(PAINT_HONEY, 1)); px = qx; py = qy; }
        quill53(mayor_hand_x[1], mayor_hand_y[1], a, 1.0f); feather(mayor_hand_x[1] - 0.3f, mayor_hand_y[1] + 0.2f, -0.5f, 0.95f);
        float g = ta - (BAR(5) + 0.10f); if (g > 0 && g < 0.30f) { float X = mayor_hand_x[1] - cosf(a) * 11.0f; float Y = mayor_hand_y[1] - sinf(a) * 11.0f; float r = 4.6f * sinf(g / 0.30f * SP_PI); wd_line(X - r, Y, X + r, Y, 0.9f, PAL_WHITE); wd_line(X, Y - r, X, Y + r, 0.9f, PAL_WHITE); wd_line(X - r * 0.4f, Y - r * 0.4f, X + r * 0.4f, Y + r * 0.4f, 0.8f, PAL_PAINT(PAINT_LEMON, 2)); wd_line(X - r * 0.4f, Y + r * 0.4f, X + r * 0.4f, Y - r * 0.4f, 0.8f, PAL_PAINT(PAINT_LEMON, 2)); }
    }
    pa_reset(); words53(ta);
})
/* ------------------------------------------------ up goes the schedule. And up comes the other one */
SHOT(g_lift, {
    wd_cam(-35, -40.5f, 3.9f); night53(ta, HG_OUTX, -21); Mayor m; mayor_solve(giggs, NULL, ta * 30, &m); float in = k_ease(ta, 11.0f, 11.24f); float bx = m.x + 0.5f; float by = lerp(-11, -20.6f, in); float lick = fa_beat(ta, 11.22f, 11.34f, 11.44f, 11.56f); float up = k_ease(ta, T_SHEET, T_SHEET + 0.36f); float pop = k_back(ta, T_POP - 0.034f, T_POP + 0.10f, 1.5f);
    float nx = lerp(m.x + 9.4f, m.x + 8.6f, lick); float ny = lerp(by - 3.0f, m.y - 26.6f, lick); nx = lerp(nx, m.x + 6.6f, up); ny = lerp(ny, by - 8.0f - 5.0f * up, up); mayor_far_hand(&m, bx - 6.6f, by + 0.6f, NULL, NULL); mayor_near_hand(&m, nx, ny, NULL, NULL); mayor_draw(&m);
    float top = by - 7.2f; if (up > 0.01f) { float h = 6.6f * up; float cv = 1.6f * sinf(SP_PI * up); wd_quad(bx - 4.9f - cv * 0.3f, top - h, bx + 4.9f, top - h - 1.2f * up, bx + 4.9f, top + 1, bx - 4.9f, top + 1, PAL_UI_CREAM, PAL_PAINT(PAINT_CHOCOLATE, 1)); for (int k = 0; k < 3; k++) if (h > 1.6f + k * 1.7f) wd_line(bx - 3.6f, top - h + 1.4f + k * 1.7f, bx + 3.4f, top - h + 0.8f + k * 1.7f, 0.01f, PAL_PAINT(PAINT_BONE, 1)); }
    if (pop > 0) { float h = 9.4f * pop; wd_quad(bx - 5.4f, top - h, bx + 5.4f, top - h - 0.3f, bx + 5.2f, top + 1, bx - 5.2f, top + 1, PAL_GRAY_L, PAL_GRAY_D); for (int k = 1; k < 4; k++) if (h > k * 2.6f) wd_line(bx - 4.6f, top - h + k * 2.6f, bx + 4.6f, top - h + k * 2.6f - 0.2f, 0.01f, PAL_PAINT(PAINT_SILVER, 0)); }
    board_back(bx, by, 1); clip_back(bx, by, 1); feather(mayor_hand_x[0] - 0.2f, mayor_hand_y[0], 0.3f, 1); quill53(mayor_hand_x[1], mayor_hand_y[1], lerp(lerp(2.5f, 3.05f, lick), 2.75f, up), 0.85f); feather(mayor_hand_x[1], mayor_hand_y[1], -0.3f, 1); pa_reset();
})

/* ------------------------------------------------ what it says. His eyes over the top of it; nothing on him moves */
static void other_big(const char *w, float x, float y, float k, uint8_t c) {      /* the other hand, close: small letters, leaning, and none of them touches another */
    for (; *w; w++) { float gw, lx = 0, ly = 0; const char *g = ch_glyph(*w, &gw); int pen = 0; while (*g) { if (*g == ' ') { pen = 0; g++; continue; } float v = (float)(g[1] - 'd') * k, px = x + (g[0] - '0') * k + 0.30f * v, py = y - v; g += 2; if (pen) wd_line(lx, ly, px, py, 1.7f, c); lx = px; ly = py; pen = 1; } x += (gw + 1.9f) * k; }
}
static float other_w(const char *w, float k) { float x = 0; for (; *w; w++) { float gw; ch_glyph(*w, &gw); x += (gw + 1.9f) * k; } return x - 1.9f * k; }
static void grey53(int fold) {
    wd_cam(GX, -36.4f, 9.4f); pa_reset(); ca_stage(24.5f); G0 = 12.3f; Mayor m; giggs(T_FREEZE * 30 + 1, &m, NULL); m.still = 1; m.look_y = 0.95f; m.look_x = 0; m.expr = fold ? MX_FIXED : MX_SHOCK; m.y = Y_STAGE + 1.4f; mayor_draw(&m); wd_cam(120, 80, 1);
    if (fold < 2) {
        const int y0 = fold ? 108 : 66; sp_grey(14, y0, 212, 130, 0); if (!fold) { static const char *W[2] = { "You never asked", "where it went." }; for (int l = 0; l < 2; l++) other_big(W[l], 118 - other_w(W[l], 2.1f) / 2, 100 + l * 32, 2.1f, PAL_PAINT(PAINT_CHARCOAL, 0)); }
        for (int q = -1; q <= 1; q += 2) { wd_blob_ol(120 + q * 104, 146, 15, 11, q * 0.5f, PAL_PAINT(PAINT_CARAMEL, 1), SP_INK, WB_OUT | WB_SHADE); for (int k = 0; k < 3; k++) wd_blob_ol(120 + q * (93 - (k == 1) * 3), 137 + k * 8, 10, 4.4f, q * (0.25f - k * 0.2f), k == 1 ? PAL_PAINT(PAINT_CARAMEL, 1) : PAL_PAINT(PAINT_RUST, 2), SP_INK, WB_OUT | WB_SHADE); }
    } else { sp_grey(70, 112, 104, 70, 0); wd_blob_ol(176, 150, 17, 13, 0.4f, PAL_PAINT(PAINT_CARAMEL, 1), SP_INK, WB_OUT | WB_SHADE); for (int k = 0; k < 3; k++) wd_blob_ol(162 - (k == 1) * 4, 138 + k * 9, 13, 5.4f, 0.2f - k * 0.2f, k == 1 ? PAL_PAINT(PAINT_CARAMEL, 1) : PAL_PAINT(PAINT_RUST, 2), SP_INK, WB_OUT | WB_SHADE); }
    pa_reset();
}
SHOT(h_grey, { grey53(0); })
SHOT(i_fold, { grey53(f < 2 ? 1 : 2); })
/* ------------------------------------------------ the pocket. There's something in it already */
SHOT(j_pocket, {
    float a = (ta - T_IN) * 30; float in = fz_c01(a / 3.0f); int shut = a > 3.5f; float pat = bump(ta, T_IN + 0.13f, 0.12f); float dy = 2.5f * pat; pk_cloth(dy);
    if (!shut) { pk_back(dy); sp_save(); float x = PK_X - 2; float y = PK_Y + dy - 26 + 40 * in; wd_quad(x - 15, y - 16, x + 14, y - 19, x + 16, y + 20, x - 13, y + 23, PAL_GRAY_L, PAL_GRAY_D); wd_line(x - 14, y + 2, x + 15, y - 1, 1, PAL_GRAY); wd_line(x - 14, y + 3, x + 15, y, 1, PAL_WHITE); sp_only(0, 0, TW, PK_CUT(dy)); pk_front(dy); } else pk_shut(dy, pat);
    pk_coat(); sp_wing_s(98 + 3 * pat, lerp(44, 84, in) + 3 * pat, 2.50f, 1.35f, 230);
})
SHOT(k_old, { wd_cam(-33.5f, -41.5f, 4.3f); night53(ta, HG_OUTX, -21); Mayor m; act53(ta, &m); mayor_draw(&m); side_board(&m); pa_reset(); words53(ta); })
/* eight frames */
SHOT(l_nana, {
    wd_cam(98.5f, -14.5f, 4.1f); night53(ta, 70, -14); float lk = k_ease(ta, T_LOOK - 0.10f, T_LOOK) * (1 - k_ease(ta, T_LOOK + 0.2667f, T_LOOK + 0.40f)); float aw = seg(ta, T_LOOK + 0.2667f, T_LOOK + 0.42f); Skin k = sk_nana(); Pose p; ca_pose(&p, 104, 4.4f, lerp(-0.16f, -0.36f, lk), lerp(-0.2f, -0.98f, lk), lerp(0.25f, -0.42f, lk) + 0.25f * aw);
    p.browL = lerp(0.2f, 0.5f, lk); p.browR = lerp(0.2f, -0.05f, lk); p.head_tilt = 0.05f * lk; p.lid = 0.14f * lk + 0.2f * aw; p.armL = p.armR = 0.5f; p.pawR = PW_HOLD; rig_contact(&p, 1, 105.6f, -9.4f, 1, -1); p.pawL = PW_HOLD; rig_draw(&k, &p, NULL, 0);
    Skin c = gn_pip_skin(); Pose q; float pl = k_ease(ta, T_LOOK + 0.05f, T_LOOK + 0.17f); ca_pose(&q, 87.5f, 6, lerp(-0.30f, 0.30f, pl), lerp(-0.8f, 0.85f, pl), lerp(-0.3f, -0.7f, pl)); q.pawL = q.pawR = PW_HOLD; rig_contact(&q, 0, 85.8f, -1.4f, 1, 1); rig_contact(&q, 1, 89.2f, -1.2f, 1, -1); q.head_pitch = -0.12f * pl; rig_draw(&c, &q, NULL, 0); float x0 = rig_hand_x[0]; float y0 = rig_hand_y[0]; float x1 = rig_hand_x[1]; float y1 = rig_hand_y[1]; sp_flops(rig_body_x + 0.4f, rig_body_y + 1.9f, 0.62f, 0.35f, 0, 0, -1, 1); wd_blob_ol(x0, y0, 1.15f, 1.05f, 0, PAL_WHITE, INK, WB_OUT | WB_SHADE); wd_blob_ol(x1, y1, 1.15f, 1.05f, 0, PAL_WHITE, INK, WB_OUT | WB_SHADE); pa_reset();
})

/* ------------------------------------------------ the last line, in his round happy hand: H, o, m, e, ! on the first five notes of his tune, and the stamp on the sixth */
static const float LET[5] = { 0, 0.142857f, 0.285714f, 0.428571f, 0.857143f };
static void home_letter(int k, float u) {                              /* drawn with a pen: round, joined to nothing, happy */
    if (u <= 0) return;
    const uint8_t c = PAL_PAINT(PAINT_NAVY, 1); static const float P[5][14][2] = {
        { { 0, 0 }, { 0, 15 }, { -9, 0 }, { 0, 7 }, { 8, 7 }, { -9, 0 }, { 8, 0 }, { 8, 15 }, { 99, 0 } }, { { 9, 8 }, { 6, 5.5f }, { 2, 6 }, { 0, 10 }, { 2, 14 }, { 6, 15 }, { 9.5f, 12 }, { 9, 8 }, { 99, 0 } },
        { { 0, 15 }, { 0, 6 }, { 3, 5.5f }, { 5.5f, 8 }, { 5.5f, 15 }, { 5.5f, 8 }, { 8.5f, 5.5f }, { 11.5f, 8 }, { 11.5f, 15 }, { 99, 0 } }, { { 1, 10.5f }, { 9, 10 }, { 8, 6.5f }, { 4.5f, 5.5f }, { 1, 8 }, { 0.5f, 12 }, { 4, 15.3f }, { 9.5f, 13.5f }, { 99, 0 } }, { { 1, 0 }, { 0.5f, 10 }, { -9, 0 }, { 0, 14 }, { 0.6f, 14.8f }, { 99, 0 } } };
    static const float X[5] = { 94, 107, 121, 137, 152 }; float x0 = X[k], y0 = 107, px = 0, py = 0; int n = 0, have = 0; while (P[k][n][0] < 90) n++; float end = u * (n - 1);
    for (int i = 0; i < n; i++) { if (P[k][i][0] < -8) { have = 0; continue; } float x = P[k][i][0], y = P[k][i][1]; if (have) { float q = fz_c01(end - (i - 1)); if (q > 0) { wd_line(x0 + px, y0 + py, x0 + lerp(px, x, q), y0 + lerp(py, y, q), 1.9f, c); wd_blob(x0 + lerp(px, x, q), y0 + lerp(py, y, q), 1.0f, 1.0f, 0, c, 0); } } px = x; py = y; have = 1; }
}
static float wrote(float t, int k) { float e[5] = { 0.13f, 0.13f, 0.13f, 0.30f, 0.16f }; return fz_c01((t - T_W - LET[k] + 0.03f) / e[k]); }
SHOT(m_card, {
    float hit = (ta - T_STAMP) * 30; tk_post_shake(0, hit >= 0 && hit < 2 ? 2 : hit >= 2 && hit < 4 ? -1 : 0); sp_schedule(0, 26); tk_text(54, 116, "23:00", PAL_PAINT(PAINT_NAVY, 1), 1); wd_cam(120, 80, 1); tk_rect(92, 124, 78, 1, PAL_PAINT(PAINT_NAVY, 1)); for (int k = 0; k < 5; k++) home_letter(k, wrote(ta, k));
    if (hit >= 0) bk_aplus(188, 112, 5.4f);
    if (ta < 17.96f) {                                                 /* the pen: it rides on the letter that is being written */
        static const float X[5] = { 98, 112, 127, 142, 153 }; float in = k_ease(ta, 16.80f, T_W - 0.03f); float out = k_ease(ta, 17.92f, 18.02f); float x = X[0]; float w = 0; for (int k = 0; k < 5; k++) { float a = seg(ta, T_W + LET[k] - 0.05f, T_W + LET[k] + 0.02f); x = lerp(x, X[k], a); float b = (ta - T_W - LET[k]) / 0.13f; if (b > 0 && b < 1) w = sinf(b * 9.4f); }
        float y = 115 + 5 * w; x += 2.5f * cosf(ta * 40) * (fabsf(w) > 0); x = lerp(lerp(262, x, in), 270, out); y = lerp(lerp(190, y, in), 170, out); quill53(x + 13, y - 15, 2.28f, 4.6f); sp_wing_s(x + 22, y + 4, -2.72f, 1.05f, 220);
    } else {                                                           /* the stamp, from the pocket */
        float in = k_ease(ta, 18.05f, 18.20f); float dn = seg(ta, T_STAMP - 0.05f, T_STAMP); float lift = k_ease(ta, T_STAMP + 0.10f, T_STAMP + 0.30f); float x = lerp(262, 188, in) + 84 * lift; float y = lerp(lerp(60, 92, in), 112, dn) - 46 * lift; if (ta < T_STAMP + 0.32f) { bk_stamp(x, y, 6.2f, 0.10f * (1 - dn) + 0.15f * lift); sp_wing_s(x + 10, y - 38, -2.95f, 1.0f, 200); }
    }
    if (hit >= 0 && hit < 5) for (int k = 0; k < 9; k++) { float b = k * 0.698f + 0.3f; float r0 = 19 + 2.4f * hit; float r1 = 29 + 1.4f * hit; if (r1 > r0) wd_line(188 + cosf(b) * r0, 112 + sinf(b) * r0, 188 + cosf(b) * r1, 112 + sinf(b) * r1, 1.6f, PAL_PAINT(PAINT_CHERRY, 0)); }
})

/* ------------------------------------------------ and the town goes home, away from the Wall, in twos and threes */
typedef struct { uint8_t who; float x, y, s, t0, v; int act; } Goer;
static const Goer GO[11] = { { 22, -60, 13, 0.86f, 18.3f, 31, 0 }, { 32, -46, 13.6f, 0.86f, 18.36f, 31, 1 }, { 18, -14, 22, 0.98f, 18.6f, 34, 0 }, { 3, 1, 22.6f, 0.98f, 18.7f, 34, 2 }, { 21, 16, 22, 0.98f, 18.65f, 34, 0 }, { 7, 30, 13, 0.86f, 18.6f, 31, 3 }, { 12, 45, 13.4f, 0.86f, 18.66f, 31, 0 }, { 30, 64, 22.4f, 0.98f, 18.8f, 34, 0 }, { 20, 78, 21.8f, 0.98f, 18.9f, 34, 1 }, { 29, 93, 22.6f, 0.98f, 18.85f, 34, 2 }, { 255, 70, 10, 0.98f, 19.8f, 30, 4 } };
static void goer(float f, Pose *p, void *ctx) {
    const Goer *g = ctx; float t = tm53(f); pose_rest(p, g->x, g->y); p->eyes = EY_DOT; p->mshape = MO_SMILE; p->smile = 0.35f; p->browL = p->browR = 0.25f; float d = 170, sec = d / g->v; act_walk_to(p, f, g->t0 * 30, (g->t0 + sec) * 30, g->x, g->x - d, (int)(sec / 0.30f)); float in = seg(t, g->t0 - 0.15f, g->t0 + 0.15f); p->turn = -0.80f * in; act_focus(p, lerp(0.1f, -0.80f, in), -0.7f, 0.05f, 1);
    if (g->act == 1) act_focus(p, -0.35f, 0.75f, -0.1f, seg(t, 20.1f, 20.4f) * (1 - seg(t, 21.2f, 21.5f)));
    if (g->act == 2) { float y = fa_beat(t, 19.7f, 20.1f, 20.7f, 21.0f); p->mshape = y > 0.3f ? MO_OPEN : MO_SMILE; p->mouth = 0.9f * y; p->eyes = y > 0.4f ? EY_CLOSED : EY_DOT; p->head_pitch = -0.3f * y; }
    if (g->act == 4) { float w = fa_beat(t, 20.3f, 20.5f, 21.4f, 21.7f); if (w > 0) { p->armR = lerp(p->armR, 2.5f + 0.35f * sinf(t * 14), w); p->pawR = PW_PALM; act_focus(p, 0.2f, 0.8f, -0.2f, w); } }
}
/* the small table is out of the way already: he sets it down at the side, two dead candles and an empty dish, and sees them off */
static void clears(float t) {
    float dn = k_ease(t, 19.10f, 19.62f), hit = t > 19.62f ? k_spring(t * 30, 19.62f * 30, 1, 1.1f, 0.18f) : 0, up = k_ease(t, 19.8f, 20.2f), w = up * sinf((t - 20.1f) * 9.5f) * (t > 20.1f); Bones b; bones_default(&b, -61, Y_STAGE, 1, 0); bones_lod = 1; b.open = 1; b.jaw = 0.12f; b.lean = -0.10f - 0.26f * dn * (1 - up); b.hip_dy = 1.0f + 3.4f * dn * (1 - up); b.look = lerp(-0.7f, 0.75f, up); b.skull_tilt = lerp(-0.12f, 0.08f, up);
    float ty = lerp(-7.5f, 0, dn) - 0.4f * hit * (t > 19.62f); for (int i = 0; i < 2; i++) { b.hold[i] = i ? 1 : 1 - up; b.hold_x[i] = i ? lerp(-68.0f, -49.0f + 1.5f * w, up) : -80.0f; b.hold_y[i] = i ? lerp(-17.0f + ty, -45.0f, up) : -17.0f + ty; b.hold_a[i] = i ? lerp(2.8f, -1.45f + 0.35f * w, up) : 0.3f; b.hold_n[i] = 0; } bones_draw(&b); tray53(-77, ty);
}
#include "crate_acting.h"
static void stage53(float t) {
    night53(t, 16, -13); lp_boards(); set_crate(CR_X, CR_Y, 1, 1); clears(t); fz_steps();
    Mayor m; mayor_default(&m, GX - 2, Y_STAGE, GS, t * 30); m.front = 1; m.expr = MX_GRIN; m.fan = 0.7f; m.flutter = 0.3f; m.armL = -1.7f - 0.5f * sinf(t * 7.33f); m.armR = 1.7f + 0.5f * sinf(t * 7.33f); m.squash = 1 + 0.02f * sinf(t * 14.66f); m.head_tilt = 0.06f * sinf(t * 7.33f); m.brow_up = 0.6f; if (wd_cx < 20) { wd_blob(m.x, Y_STAGE + 0.6f, 9, 1.3f, 0, PAL_PAINT(PAINT_JET, 0), 0); mayor_draw(&m); }
    Skin sk = sk_sunny(), fk = sk_fuzz(); sk.s = 0.92f; Pose p; Pet q; ca_pose(&p, -15, 4.5f, -0.30f, -0.7f, 0.1f); p.mshape = MO_SMILE; p.smile = 0.3f; act_idle(&p, t * 30, 12, 0.3f); { float w = fa_beat(t, 19.2f, 19.4f, 21.8f, 22.1f); p.armR = lerp(0.4f, 2.45f + 0.3f * sinf(t * 11), w); p.pawR = PW_PALM; } rig_draw(&sk, &p, NULL, t * 30); memset(&q, 0, sizeof q); rig_pet_rest(&q, rig_head_x, rig_top_y + 1.35f, 0.66f, t * 30); q.horn = 1; q.look_x = -0.8f; q.mood = 1; rig_shadow = 0; rig_pet_draw(&q); pa_reset();
    ca_pose(&p, 4, 4.8f, -0.20f, -0.6f, 0.1f); p.mshape = MO_SMILE; p.smile = 0.4f; act_idle(&p, t * 30, 17, 0.3f); p.pawR = PW_HOLD; rig_contact(&p, 1, 15.2f, -7.6f, 1, -1); fk.rim = PAL_PAINT(PAINT_HONEY, 2); fk.rim_side = 1; rig_draw(&fk, &p, NULL, t * 30); { float hx = rig_hand_x[1], hy = rig_hand_y[1]; gt_candle(hx, hy + 0.2f, 0, 2.35f + 0.08f * sinf(t * 13), hg_lick(t)); wd_blob_ol(hx, hy + 1.0f, 2.0f, 1.45f, 0, fk.fur, INK, WB_OUT | WB_SHADE); }
    Skin nk = sk_nana(); ca_pose(&p, 88, 4.4f, -0.35f, -0.8f, 0.05f); p.mshape = MO_SMILE; p.smile = 0.3f; act_idle(&p, t * 30, 21, 0.3f); p.armL = 0.5f; p.armR = 0.5f; rig_draw(&nk, &p, NULL, t * 30);
}
SHOT(n_go, {
    wd_cam(12, -31, 1.28f); stage53(ta); cr_pip_up(ta); static const int O[11] = { 10, 0, 5, 1, 6, 8, 2, 4, 7, 3, 9 };
    for (int o = 0; o < 11; o++) { Goer g = GO[O[o]]; Skin k = g.who == 255 ? sk_bloom() : sk_citizen(g.who); k.s = g.s; int h = g.who == 3 ? 1 : g.who == 30 ? 3 : g.who == 7 ? 5 : 0; if (h) bare(&k); rig_shadow = PAL_PAINT(PAINT_JET, 0); rig_play(&k, goer, &g, ta * 30, NULL); if (h) hat53(h, rig_head_x, rig_top_y + 3.4f * k.s, k.s, -0.04f, -1); } pa_reset();
})
SHOT(o_crate, { wd_cam(40, -25.5f, 2.7f); stage53(ta); cr_pip_up(ta); pa_reset(); })

/* ------------------------------------------------ sound */
static void ring_out(double t, int m, float len, int wave, float v) { static const float L[4] = { 0.28f, 0.52f, 0.76f, 1 }, V[4] = { 0.34f, 0.28f, 0.22f, 0.16f }; for (int k = 0; k < 4; k++) tk_note(t, len * L[k], m, wave, v * V[k]); }
static void crinkle(double t, int n, float vol) { for (int k = 0; k < n; k++) { uint32_t h = tk_hash(k * 91u + (uint32_t)(t * 100)); tk_note(t + k * 0.026 + (h % 10) * 0.001, 0.018 + (h >> 5) % 12 * 0.001, 78 + (h >> 9) % 14, TKV_NOISE, vol * (0.6f + (h >> 14) % 40 * 0.01f)); } }
/* one bar of his motif, too bright. duck = he's talking over it; from..to = what of it is heard */
static void motif(int bar, float duck, float from, float to) {
    static const float A[6] = { 0, 0.142857f, 0.285714f, 0.428571f, 0.857143f, 1.285714f }, L[6] = { 0.10f, 0.10f, 0.10f, 0.36f, 0.36f, 0.38f }; static const int M[6] = { 72, 72, 72, 76, 79, 84 }; const float b = BAR(bar);
    for (int i = 0; i < 6; i++) { float t = b + A[i]; if (t < from || t >= to) continue; tk_note(t, L[i], M[i], TKV_SQ25, 0.085f * duck); tk_note(t, L[i] * 0.5f, M[i] + 12, TKV_SQ12, 0.050f * duck); }
    for (int i = 0; i < 4; i++) { float t = b + i * BT; if (t < from || t >= to) continue; tk_note(t, 0.16, i & 1 ? 43 : 48, TKV_TRI, 0.20f * duck); t += BT * 0.5f; if (t >= from && t < to) for (int j = 0; j < 3; j++) tk_note(t, 0.09, 60 + j * 4 - (j == 2), TKV_SQ12, 0.035f * duck); }
}
void tk_music(void) {
    line_at("a4_05_mayor_01", T_R); line_at("w_giggle_11", T_SIGH); line_at("a4_05_mayor_03", T_N); line_at("a4_05_mayor_04", T_O); line_at("a4_05_mayor_02", T_D);
    static const float D[8] = { 0.62f, 0.62f, 0.9f, 0.62f, 1, 0.66f, 1, 1 }; motif(-1, 1, 0, 9); for (int k = 0; k < 8; k++) motif(k, D[k], 0, T_IN); motif(8, 0.75f, T_D - 0.01f, 99); motif(9, 1, 0, 99);
    /* wings, and the landing */
    for (int k = 0; k < 7; k++) tk_slide(0.02 + k * 0.16, 0.10, 58, 48, TKV_NOISE, 0.15f);
    tk_note(T_LAND, 0.10, 36, TKV_NOISE, 0.22f); tk_note(T_LAND, 0.14, 43, TKV_TRI, 0.20f);
    babble_line(T_R, 0.32f, 66, 0.24f); babble_line(T_E, 0.86f, 66, 0.24f); babble_line(T_L, 0.84f, 68, 0.23f); babble_line(T_LL, 0.78f, 69, 0.23f); babble_line(T_N, 1.2f, 67, 0.24f); babble_line(T_O, 1.16f, 68, 0.24f); babble_line(T_D, 0.56f, 70, 0.25f); for (int k = 0; k < 2; k++) tk_slide(T_E + k * BT, 0.14, 58, 70, TKV_NOISE, 0.09f);
    /* the whole town breathes out; one of them laughs */
    for (int i = 0; i < FZ_N; i++) { float a = T_SIGH + 0.0042f * fabsf(FZ_CX[i] - 2) + (i < 6 ? 0 : 0.10f); tk_slide(a, 0.42, 72 - i % 4, 58 - i % 4, TKV_NOISE, 0.055f); if (i % 3 == 0) tk_slide(a + 0.02, 0.34, 66 + i, 57 + i, TKV_SINE, 0.05f); } for (int k = 0; k < 4; k++) tk_slide(5.62 + k * 0.13, 0.09, 74 - k, 68 - k, TKV_TRI, 0.13f); for (int k = 0; k < 3; k++) tk_note(5.74 + k * 0.10, 0.04, 50, TKV_NOISE, 0.08f);
    for (int k = 0; k < 5; k++) tk_note(T_N + 0.107 + k * 0.2143, 0.035, 79 - (k & 1) * 4, TKV_TRI, 0.13f);                                  /* the finger: tk, tk, tk */
    for (int i = 0; i < FZ_N; i++) { tk_slide(T_HEADS + late(i, 0.0058f), 0.09, 70 + i, 78 + i, TKV_NOISE, 0.075f); tk_slide(T_SNAP + late(i, 0.0029f), 0.05, 84 + i, 72 + i, TKV_NOISE, 0.085f); }
    tk_slide(T_PEN - 0.03, 0.16, 62, 84, TKV_NOISE, 0.14f); for (int k = 0; k < 2; k++) tk_slide(T_PEN + 0.12 + k * 0.12, 0.10, 78, 88, TKV_NOISE, 0.06f); ring_out(BAR(5) + 0.10, 96, 0.6f, TKV_SINE, 0.22f); ring_out(BAR(5) + 0.10, 103, 0.4f, TKV_SINE, 0.10f);
    tk_slide(11.02, 0.14, 60, 70, TKV_NOISE, 0.08f); tk_slide(T_SHEET, 0.34, 68, 82, TKV_NOISE, 0.12f); tk_slide(T_POP - 0.03, 0.07, 66, 90, TKV_NOISE, 0.20f); tk_note(T_POP + 0.05, 0.04, 86, TKV_NOISE, 0.15f);
    tk_note(T_FOLD, 0.045, 80, TKV_NOISE, 0.20f); tk_note(T_FOLD + 0.0667, 0.045, 84, TKV_NOISE, 0.20f); crinkle(T_IN + 0.02, 9, 0.17f); tk_note(T_IN + 0.13, 0.04, 48, TKV_NOISE, 0.13f);
    /* H, o, m, e, ! and the stamp */
    for (int k = 0; k < 5; k++) { tk_slide(T_W + LET[k], k == 3 ? 0.20 : 0.09, 84 + k, 92 + k, TKV_NOISE, 0.10f); } crinkle(17.98, 5, 0.12f); tk_note(T_STAMP, 0.08, 36, TKV_NOISE, 0.30f); tk_note(T_STAMP, 0.14, 40, TKV_TRI, 0.30f); ring_out(T_STAMP + 0.02, 91, 0.7f, TKV_SINE, 0.20f); ring_out(T_STAMP + 0.02, 96, 0.6f, TKV_SINE, 0.14f);
    /* going home: the same tune at half the speed, small and round; feet, and people who are glad to be tired */
    static const float A[6] = { 0, 0.285714f, 0.571429f, 0.857143f, 1.714286f, 2.571429f }; static const int M[6] = { 72, 72, 72, 76, 79, 84 }; for (int r = 0; r < 2; r++) for (int i = 0; i < 6; i++) { double t = BAR(10) + r * 3.428571 + A[i]; ring_out(t, M[i], i < 3 ? 0.4f : 1.0f, TKV_SINE, r ? 0.15f : 0.20f); if (i == 0 || i == 4) ring_out(t, r && i == 4 ? 43 : i ? 43 : 48, 1.2f, TKV_TRI, 0.16f); }
    for (int k = 0; k < 26; k++) { uint32_t h = tk_hash(k * 37u + 11); tk_note(19.0 + k * 0.125 + (h % 50) * 0.001, 0.03, 44 + (h >> 6) % 6, TKV_NOISE, 0.075f * (1 - k * 0.028f)); } for (int k = 0; k < 5; k++) babble_line(19.2 + k * 0.52, 0.42f, 56 + (k * 5) % 13, 0.055f - 0.007f * k);
    cr_pip_up_sound();
}

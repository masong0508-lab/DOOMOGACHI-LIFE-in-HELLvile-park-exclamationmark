/* sc52.c - SC52 (4-04) EXT. BANDSTAND STEPS - NIGHT. It plays BEFORE SC51. The ribs let out a long soft sigh and what
 * was in them leaves: a small tired puff, home over its own unfinished line, at one speed, to the gate it has no key for.
 * He stays as it left him. Father Fuzz sits down with the last candle: "...I got lucky." Sunny hugs him anyway, and the
 * lit candle goes straight out to the side, clear of two people made of plush.
 * Nothing of the breath comes near Pip. Every shot is a pure function of its frame. */
#include "tk.h"
#include "wd.h"
#include "sets.h"
#include "mayor.h"
#include "cast.h"
#include "show.h"
#include "story_props.h"
#include "gate_set.h"
#include "chalk.h"
#include <math.h>
#include <string.h>
#define SHOTS(X) X(a_sigh, 2.5333) X(b_boards, 2.4667) X(c_sit, 2.0) X(d_lucky, 1.7667) X(e_church, 2.4333) X(f_hug, 2.7667) X(g_far, 2.6667) X(h_key, 3.3667)
#include "scene_tl.h"
#undef SHOT
#define SHOT(name, ...) \
    void scene_##name(int f, int n) { float ta = (float)tk_scene_start(#name) + f / 30.0f; (void)n; G0 = ta - f / 30.0f; __VA_ARGS__ } \
    void scene_##name##_audio(double t0, double dur) { (void)t0; (void)dur; }
static float G0;
static float tm52(float f) { float t = f / 30; return t > G0 ? t : G0; }
#define bump fz_bump
static const float T_SIGH = 0.55f, T_DOWN = 0.62f, T_REST = 1.72f, T_OUT = 1.25f, T_GO = 2.5f, T_SIT = 5.12f, F1 = 7.0f, F2 = 8.8f, T_LOOK = 11.2f, T_HUG = 12.4f, T_ARM = 12.90f, T_BTN = 13.6f, T_KEY = 14.4667f;

/* ------------------------------------------------ Bonejangles: what held him up goes out of him */
static void bones52(float t, Bones *b) {
    float in = bump(t, 0.26f, 0.40f), k = seg(t, T_DOWN, 1.60f), kk = k * k * (3 - 2 * k), st = k_spring(t * 30, 1.60f * 30, 1, 0.62f, 0.20f) * (t > 1.6f);
    bones_default(b, X_BONES, Y_STAGE, 1, 0); bones_lod = 1; b->open = 1; b->eyes_out = 1; b->hitL = 0.12f; b->hitR = 0.16f; b->rib_gap = 0.04f + 0.10f * in - 0.07f * kk + 0.03f * st; b->squash = 1 + 0.03f * in - 0.10f * kk + 0.012f * st; b->hip_dy = 8.2f * kk + 0.5f * st;
    b->lean = 0.03f * in * -1 + 1.00f * kk + 0.03f * st; b->skull_tilt = 0.10f + 0.62f * seg(t, T_DOWN + 0.10f, 1.70f) + 0.08f * st; b->skull_dx = 0.9f * kk; b->skull_dy = 0.9f * kk; b->jaw = 0.12f + 0.26f * bump(t, T_SIGH, 1.3f) + 0.10f * kk; b->look = 0.3f * kk; b->rib_dx = t > T_REST ? 0.55f * k_spring(t * 30, T_REST * 30, 1, 2.6f, 0.30f) : 0;
    b->slack = seg(t, T_DOWN, T_DOWN + 0.16f); b->slack_a = -0.30f * bump(t, T_DOWN + 0.05f, 0.7f) + 0.14f * k_spring(t * 30, 1.45f * 30, 1, 0.40f, 0.12f) * (t > 1.45f);
}
static void draw_bones52(float t) { Bones b; bones52(t, &b); bones_draw(&b); }
/* the place between two ribs where it comes out: the side that is up when he folds */
static void rib_gap_at(float t, float *x, float *y) { Bones b; bones52(t, &b); fog_bone_point(&b, -4.6f, -24.8f * b.squash, x, y); }
/* his mallets: they slip out of the paws, tok, tok, and roll off toward the steps */
static void mallets52(float t) {
    for (int i = 0; i < 2; i++) {
        float t0 = T_DOWN + 0.03f + 0.07f * i, a = t - t0, k = i ? 1.0f : -1.0f, x0 = X_BONES + k * 10.46f, y0 = -48.8f, fall = 0.55f; if (a < 0) continue;
        float r = seg(t, t0 + fall - 0.02f, t0 + fall + 1.75f), x = lerp(x0, i ? GT_M1X : GT_M0X, r * (2 - r) * 0.5f + r * 0.5f), y = a < fall ? lerp(y0, -11.6f, (a / fall) * (a / fall)) : -11.6f - 2.4f * bump(t, t0 + fall, 0.16f) - 0.8f * bump(t, t0 + fall + 0.16f, 0.10f), an = a < fall ? 1.57f - 1.50f * a / fall : 0.05f + 0.30f * bump(t, t0 + fall + 0.02f, 0.24f) - 0.16f * bump(t, t0 + fall + 0.30f, 0.6f);
        gt_mallet(x, y, an);
    }
}

/* ------------------------------------------------ the breath: out between two ribs, a rest, and then south at one speed */
static void path52(float t, float *x, float *y) {
    const float HX = -36.0f, HY = -37.5f, V = (GT_X - 6.6f - HX) / (14.0f - T_GO); float ex, ey; if (t >= T_GO) { float u = (t - T_GO) / (14.0f - T_GO); *x = HX + V * (t - T_GO); *y = lerp(HY, -42.5f, seg(t, T_GO, 5.7f)) + 10.5f * seg(t, 5.9f, 7.2f) + (GT_KEY + 32) * u * u * u + 0.55f * sinf(t * 2.3f); return; }
    rib_gap_at(t, &ex, &ey); float u = k_ease(t, T_OUT, 2.10f); *x = lerp(ex, HX, u); *y = lerp(ey, HY + 0.55f * sinf(T_GO * 2.3f), u) + 1.1f * bump(t, 1.98f, 0.52f);
}
static void puff52(float t) {
    if (t < T_OUT) return;
    float x, y, g = k_ease(t, T_OUT, 2.02f), sq = 1 - seg(t, T_OUT, 1.95f); path52(t, &x, &y); gt_puff(x, y, lerp(0.7f, 3.0f, g), 0.55f + 0.45f * bump(t, 1.98f, 0.52f) + 0.15f * sinf(t * 2.3f), t < T_GO ? 0.55f * sq : 0.05f, 1 - 0.35f * sq, 1 + 0.45f * sq, 0);
}
static void stage52(float t) { pa_reset(); ca_stage(t); fz_steps(); }

SHOT(a_sigh, {
    wd_cam(-33, -33.2f, 3.05f); stage52(ta); nf_halo(-36, -38, 6, 26, PAL_PAINT(PAINT_NAVY, 1), 0.35f); draw_bones52(ta); mallets52(ta); gt_dust(ta, T_OUT + 0.3f, 60, 0.06f, 1.6f, 3.4f, 3, path52); puff52(ta);
})

/* ------------------------------------------------ over the boards, and over its own line. Screen pixels: SC36's boards */
static void on_boards(float u, float v, float *x, float *y) { float q = v / CH_ROW; *x = 22 - 5 * q + u * (1.50f + 0.11f * q); *y = 47 + 32 * q + q * q; }
static void planks(void) {                                         /* SC36's boards, now that the ribs give no light */
    static const int Y[7] = { 14, 25, 53, 86, 122, 164, 170 }; tk_clear(PAL_PAINT(PAINT_JET, 0));
    for (int i = 0; i < 26; i++) { uint32_t h = tk_hash(i * 71u + 5); tk_px((int)(h % TW), (int)((h >> 9) % 11), PAL_PAINT(PAINT_NAVY, 1)); }
    for (int k = 0; k < 5; k++) {
        uint8_t c = PAL_RAMP(RAMP_WOOD, k & 1), d = PAL_PAINT(PAINT_JET, 0), l = PAL_RAMP(RAMP_WOOD, k & 1 ? 2 : 1); int a = Y[k], b = Y[k + 1]; tk_rect(0, a, TW, b - a, c); tk_rect(0, a, TW, 1, l); tk_rect(0, b - 2, TW, 2, d);
        for (int j = 0; j < 7; j++) { uint32_t h = tk_hash(k * 37u + j * 101u + 3); int x = (int)(h % TW), y = a + 4 + (int)((h >> 9) % (uint32_t)(b - a - 8)), n = 14 + (int)((h >> 17) % 34); tk_rect(x, y, n, 1, l); tk_rect(x + n - 2, y + 1, 6, 1, l); }
        for (int j = 0; j < 2; j++) { int x = (k * 83 + j * 137 + 29) % TW; tk_rect(x, a + 1, 1, b - a - 3, d); for (int q = -1; q <= 1; q += 2) { tk_rect(x + q * 5 - 1, a + 5, 2, 2, PAL_GRAY_D); tk_rect(x + q * 5 - 1, b - 8, 2, 2, PAL_GRAY_D); } }
    }
    wd_cam(120, 80, 1);
}
static float line_end(void) { static float X; if (X == 0) { float y; int dn; float pu = 0, pv = 0; ch_walk(0, CH_ROWS_36, 1e9f, on_boards, 0, 0, 0, &pu, &pv, &dn); on_boards(pu, pv, &X, &y); } return X; }
static void path_b(float t, float *x, float *y) { *x = -34 + 132.0f * (t - 2.5333f); *y = 72 + 3 * sinf(t * 2.3f); }
SHOT(b_boards, {
    planks(); ch_walk(0, CH_ROWS_36, 1e9f, on_boards, 1.7f, PAL_PAINT(PAINT_BONE, 1), PAL_PAINT(PAINT_BONE, 0), NULL, NULL, NULL);
    float x; float y; path_b(ta, &x, &y); for (int j = 0; j < 15; j++) for (int i = 0; i < 64; i++) { float u = (i - 32) / 31.0f; float v = (j - 7) / 6.8f; float d = u * u + v * v; int X = (int)x + 4 + i - 32; int Y = 112 + j - 7; if (d < 1 && X >= 0 && X < TW && (d < 0.55f || ((X + Y) & 1))) tk_fb[Y][X] = wd_dk(tk_fb[Y][X]); }      /* its shadow goes over the words */
    /* the dust comes down on the boards; past the dash it draws the line on, without words */
    for (int k = 0; k < 150; k++) { float b = 2.5333f + k * 0.0125f; float a = ta - b; if (a < 0) break; float px; float py; path_b(b, &px, &py); uint32_t h = tk_hash(k * 97u + 3); float land = 0.55f + (h & 63) * 0.002f; float Yl = 113 + ((h >> 8) % 7) * 0.5f; px += ((int)((h >> 12) % 100) - 50) * 0.05f; if (a < land) tk_px((int)px, (int)lerp(py + 9, Yl, (a / land) * (a / land)), PAL_PAINT(PAINT_BONE, 1)); else if (px > line_end() + 7 || h % 9 == 0) tk_px((int)px, (int)Yl, h % 3 ? PAL_PAINT(PAINT_BONE, 0) : PAL_PAINT(PAINT_BONE, 1)); }
    gt_puff(x, y, 17, 0.6f + 0.2f * sinf(ta * 2.3f), 0.05f, 1, 1, 0);
})

/* ------------------------------------------------ Father Fuzz, on the step, with the last candle */
static float shakes(float t) { int q = (int)(t * 15 + 0.01f); return (q & 1 ? 0.20f : -0.20f) * (1 + 0.5f * sinf(q * 1.7f)) * seg(t, 4.9f, 5.0f) * (1 - seg(t, T_ARM + 0.15f, T_ARM + 0.6f)); }      /* since nine o'clock; until somebody holds him */
static float carry_x(float t) { return lerp(29.6f, 28.2f, k_ease(t, T_HUG - 0.16f, T_HUG + 0.02f)); }
static float carry_y(float t) { return lerp(-9.6f, -12.6f, k_ease(t, T_HUG - 0.16f, T_HUG + 0.02f)) - 1.0f * bump(t, 5.0f, 0.4f); }
static float lipf(float t) { return lip("a4_04_fuzz_01", (int)((t - F1) * 30), 40) * (t < F1 + 1.4f) + lip("a4_04_fuzz_02", (int)((t - F2) * 30), 68) * (t > F2 - 0.1f); }
static void fuzz52(float t, Pose *p) {
    float hold = seg(t, T_HUG, T_HUG + 0.16f), acc = k_ease(t, T_ARM, T_ARM + 0.42f), stiff = hold * (1 - k_ease(t, T_ARM - 0.04f, T_ARM + 0.30f)), out = k_back(t, T_BTN, T_BTN + 0.14f, 1.35f), sh = shakes(t);
    hg_fuzz(p, t, hold, stiff, acc, out, carry_x(t) + sh * 0.6f, carry_y(t) + sh);
    if (t < T_HUG) {
        float sit = k_back(t, T_SIT, T_SIT + 0.34f, 1.3f), pre = bump(t, T_SIT - 0.16f, 0.22f), b0 = k_ease(t, 5.62f, 5.82f) * (1 - k_ease(t, 6.36f, 6.56f)), pw = k_ease(t, 6.36f, 6.56f) * (1 - k_ease(t, F2 - 0.42f, F2 - 0.20f)), up = k_ease(t, F2 - 0.42f, F2 - 0.20f) * (1 - k_ease(t, 10.75f, 11.0f)), dn = k_ease(t, 10.75f, 11.0f);
        hg_seat(p, sit); p->hug_front = 0; p->sq = 1 + 0.03f * pre - 0.05f * bump(t, T_SIT + 0.20f, 0.30f); act_focus(p, -0.18f - 0.38f * b0 - 0.02f * pw + 0.46f * up + 0.05f * dn, -0.35f - 0.60f * b0 + 0.45f * pw + 1.0f * up + 0.35f * dn, 0.30f - 0.30f * b0 + 0.60f * pw - 0.40f * up + 0.50f * dn, 1); p->head_pitch = 0.30f * pw + 0.18f * dn; p->head_dy = 0.5f * pw; p->turn = -0.10f - 0.10f * b0 + 0.12f * up;
        p->browL = p->browR = 0.36f + 0.10f * pw; p->head_tilt = 0.05f * pw - 0.06f * up; rig_contact(p, 1, lerp(HG_FX + 7.4f, HG_FX + 4.2f, seg(sit, 0.5f, 1)) + sh * 0.7f, lerp(HG_Y - 6.0f, HG_Y - 5.6f, sit) - sh, 1, -1); p->pawR = PW_PALM;
        p->mshape = MO_FLAT; p->smile = 0; if (t > 10.15f) { float s = k_ease(t, 10.75f, 11.1f); p->mshape = s > 0.4f ? MO_SMILE : MO_FLAT; p->smile = 0.30f * s; } float m = lipf(t); if (m > 0.02f) act_say(p, ((int)(t * 7.5f) & 1) ? SAY_SMALL : m > 0.5f ? SAY_WIDE : SAY_ROUND, 0.75f * m); act_idle(p, t * 30, 17, 0.20f);
        p->blink = bump(t, 5.64f, 0.12f) + bump(t, 6.38f, 0.13f) + bump(t, 7.62f, 0.14f) + bump(t, 8.42f, 0.13f) + bump(t, 9.9f, 0.13f) + bump(t, 11.72f, 0.13f);
    } else { p->eyes = stiff > 0.4f ? EY_WIDE : EY_DOT; p->blink = bump(t, 13.02f, 0.16f) + k_ease(t, 15.0f, 15.35f); p->ears = 1 + 0.12f * stiff; p->sq -= 0.07f * bump(t, T_HUG, 0.20f); if (stiff > 0.5f) p->mshape = MO_FLAT; p->look_x = lerp(p->look_x, -0.95f, k_ease(t, T_BTN + 0.02f, T_BTN + 0.10f)); }
}
static void sunny52(float t, Pose *p) {
    float hold = k_back(t, T_HUG - 0.25f, T_HUG + 0.02f, 1.12f), pre = bump(t, T_HUG - 0.56f, 0.34f), x = lerp(56.0f, HG_SX, hold), dn = 1 - k_ease(t, T_SIT + 0.06f, T_SIT + 0.36f), wr = k_ease(t, 5.9f, 6.2f);
    hg_sunny(p, t, x, hold); if (t < T_HUG - 0.2f) { float lk = k_ease(t, T_LOOK + 0.12f, T_LOOK + 0.34f); act_focus(p, lerp(-0.55f, -0.62f, lk), lerp(-0.75f, -0.9f, lk), lerp(0.10f * wr, -0.05f, lk) - 0.45f * dn, 1); p->head_tilt = -0.09f * lk; p->browL = p->browR = 0.24f + 0.16f * lk; p->smile = 0; p->mshape = MO_FLAT; }
    p->lean += 0.06f * pre; p->sq = 1 + 0.03f * pre - 0.06f * bump(t, T_HUG, 0.2f); p->armL += 0.5f * pre; p->armR += 0.5f * pre; p->blink = bump(t, 5.3f, 0.12f) + bump(t, 6.9f, 0.12f) + bump(t, 9.6f, 0.12f) + bump(t, 10.9f, 0.12f) + bump(t, 11.86f, 0.13f); if (t > T_HUG - 0.05f) p->eyes = EY_CLOSED;
}
static float flick(float t) { float a = t - T_BTN; return hg_lick(t) + 0.10f * shakes(t) * 5 + (a > 0 && a < 0.9f ? 0.95f * k_pulse(a, 0, 0.22f) - 0.35f * bump(a, 0.18f, 0.3f) : 0) + (t > T_HUG - 0.16f ? 0.45f * bump(t, T_HUG - 0.16f, 0.3f) : 0); }
static void step52(float t, int sunny) {                           /* the step, and whoever is on it */
    Pose fp, sp; fuzz52(t, &fp); float h = 2.35f + 0.10f * sinf(t * 13) - 0.5f * bump(t, T_BTN, 0.25f); Skin fk = hg_skin(0);
    if (sunny) { sunny52(t, &sp); Pet q; memset(&q, 0, sizeof q); rig_pet_rest(&q, 0, 0, 0.66f, t * 30); q.look_x = -0.8f; q.look_y = 0.35f; q.lean = -0.10f; q.sq = 1 - 0.14f * bump(t, T_HUG, 0.25f); if (t > 13.2f) q.mood = 1; hg_draw(&fp, &sp, &q, t, h, flick(t)); return; }
    pa_reset(); rig_draw(&fk, &fp, NULL, t * 30); gt_candle(rig_hand_x[0], rig_hand_y[0] + 0.2f, 0.03f * shakes(t) * 5, h, flick(t)); wd_blob_ol(rig_hand_x[0], rig_hand_y[0] + 1.0f, 2.0f, 1.45f, 0, fk.fur, INK, WB_OUT | WB_SHADE);
}
static void tray52(float t) { ca_tray(); for (int k = 0; k < 2; k++) ca_candle(-7 + k * 7, -18, t, 0, -1); wd_blob_ol(7, -18, 2.05f, 0.70f, 0, PAL_PAINT(PAINT_HONEY, 1), INK, WB_SHADE); }       /* the third dish is empty */
static void front52(float t, int sunny) {
    float o = k_ease(t, T_BTN, T_BTN + 0.14f); stage52(t); gt_glow(lerp(29.0f, HG_OUTX, o), lerp(-15, -21, o), 1); gt_dust(t, T_GO, 14, 0.07f, 2.2f, 2.4f, 3, path52); puff52(t); draw_bones52(t); fz_steps(); tray52(t); gt_mallets_lie(); step52(t, sunny); pa_reset();
}
SHOT(c_sit, { wd_cam(7.5f, -22.5f, 2.06f); front52(ta, 1); })
SHOT(d_lucky, { wd_cam(29.5f, -16.9f, 5.5f); front52(ta, 1); fa_caption("...I got lucky.", ta, F1, 1.4f); })
SHOT(e_church, { wd_cam(45.5f, -18.6f, 3.8f); front52(ta, 1); fa_caption("You can't run a church on luck.", ta, F2, 2.4f); })
SHOT(f_hug, {
    wd_cam(45.0f, -20.0f, 3.6f); front52(ta, 1); if (ta >= T_HUG && ta < T_HUG + 0.6f) { float a = ta - T_HUG; tk_text_outline(161, 30 - (int)(a * 10), "pff", PAL_WHITE, INK, 1); }
    if (ta >= T_HUG && ta < T_HUG + 0.0667f) tk_post_shake(0, 1);
})

/* ------------------------------------------------ far behind them: the gate */
#define FAR_X 186.0f
#define FAR_Y 106.0f
#define FAR_S 0.92f
static void path_g(float t, float *x, float *y) { float u = t < T_KEY ? t : T_KEY; *x = FAR_X - 7.6f - 19.0f * (T_KEY - u); *y = FAR_Y + (GT_KEY - 0.5f) * FAR_S + 0.7f * sinf(t * 2.3f) - 3.0f * (T_KEY - u); }
SHOT(g_far, {
    gt_far(ta, FAR_X, FAR_Y, FAR_S, 58); wd_cam(120, 80, 1); gt_board(150, 118, 34, 0.10f, 3); gt_board(196, 128, 30, -0.22f, 3.6f); gt_board(122, 134, 26, 0.5f, 4);
    float x; float y; path_g(ta, &x, &y); gt_dust(ta, 12, T_KEY, 0.05f, 1.6f, 3.2f, 4, path_g); gt_puff(x, y, 4.4f, 0.6f + 0.2f * sinf(ta * 2.3f), 0.04f, 1, 1, 0);
    wd_cam(55.5f, -20.5f, 3.3f); wd_rect(-92, -10, 154, 10, PAL_PAINT(PAINT_JET, 2), INK); wd_rect(-96, -3, 160, 3.4f, PAL_PAINT(PAINT_JET, 1), INK); wd_rect(-100, 0.4f, 240, 40, PAL_PAINT(PAINT_JET, 1), 0); gt_glow(HG_OUTX, -21, 1); fz_steps(); gt_mallets_lie(); step52(ta, 1); pa_reset();
})
/* the breath at its own front door */
static void path_h(float t, float *x, float *y) { *x = GT_X - 7.4f; *y = GT_KEY + 0.4f + 0.35f * sinf(t * 2.3f); (void)t; }
SHOT(h_key, {
    static const uint8_t N[3] = { PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_NAVY, 0), PAL_PAINT(PAINT_NAVY, 0) }; tk_vgrad(0, 0, TW, TH, N, 3); wd_cam(GT_X - 4, -28.5f, 2.62f); gt_wall(112, 300, 0, 128, 1); gt_gate(GT_X, 0, 1, 0); wd_rect(100, 0, 220, 40, PAL_RAMP(RAMP_GRASS, 0), 0); wd_quad(GT_X - 13, 0, GT_X + 13, 0, GT_X + 20, 30, GT_X - 26, 30, PAL_RAMP(RAMP_WOOD, 0), 0); for (int i = 0; i < 40; i++) { uint32_t h = tk_hash(i * 53u + 77); float gx = 150 + (h % 1000) * 0.095f; wd_line(gx, 0.6f, gx + (i & 1 ? 0.8f : -0.8f), -1.6f - (h >> 12) % 3, 0.35f, PAL_RAMP(RAMP_GRASS, 1)); }
    float x; float y; path_h(ta, &x, &y); float l = bump(ta, 17.25f, 0.85f); float r = bump(ta, 18.25f, 0.85f); gt_dust(ta, 12, 60, 0.16f, 1.9f, 4.2f, 3, path_h); gt_puff(x, y + 0.5f * (l + r), 3.3f, 0.62f + 0.22f * sinf(ta * 2.3f) + 0.2f * (l + r), -0.26f * l + 0.26f * r, 1, 1, 0);
})

/* ------------------------------------------------ sound */
static void ring_out(double t, int m, float len, int wave, float v) { static const float L[4] = { 0.28f, 0.52f, 0.76f, 1 }, V[4] = { 0.34f, 0.28f, 0.22f, 0.16f }; for (int k = 0; k < 4; k++) tk_note(t, len * L[k], m, wave, v * V[k]); }
static void swell(double t, float len, int m, float v) { tk_note(t, len, m, TKV_SINE, v * 0.30f); tk_note(t + 0.25, len - 0.45, m, TKV_SINE, v * 0.35f); tk_note(t + 0.55, len - 1.1, m, TKV_TRI, v * 0.35f); }
void tk_music(void) {
    tk_slide(0.28, 0.27, 74, 84, TKV_NOISE, 0.05f); tk_slide(T_SIGH, 1.45, 82, 62, TKV_NOISE, 0.13f); tk_slide(T_SIGH + 0.05, 1.3, 58, 46, TKV_SINE, 0.11f);                      /* a long soft sigh. No FWOOMP */
    static const int R[6] = { 83, 79, 76, 74, 71, 67 }; for (int i = 0; i < 6; i++) ring_out(0.74 + i * 0.13, R[i], 0.5f, TKV_SINE, 0.10f);                                             /* the ribs, from the top one down */
    for (int i = 0; i < 2; i++) { double t = T_DOWN + 0.03 + 0.07 * i + 0.55; tk_note(t, 0.025, 84 - i * 3, TKV_SQ50, 0.14f); tk_note(t + 0.16, 0.02, 86 - i * 3, TKV_SQ50, 0.09f); for (int k = 0; k < 9; k++) tk_note(t + 0.30 + k * (0.09 + 0.012 * k), 0.012, 76 + (k & 1) * 2, TKV_TRI, 0.09f - 0.007f * k); }      /* tok, tok, and they roll */
    for (int k = 0; k < 6; k++) tk_note(T_REST + k * 0.055, 0.02, 90 - k * 2, TKV_SQ50, 0.10f - 0.014f * k);                                                                         /* the ribs settle */
    /* GOODBYE, under the breath: e2 d4 c4 | b2 a2. The second time it stops before the B: the amen has a B flat there */
    static const struct { double t; float l; int m; } G[8] = { { 2.5, 1.7f, 76 }, { 4.1, 0.9f, 74 }, { 4.9, 0.9f, 72 }, { 5.7, 1.7f, 71 }, { 7.3, 1.8f, 69 }, { 8.9, 1.7f, 76 }, { 10.5, 0.9f, 74 }, { 11.3, 1.3f, 72 } };
    static const int Lw[8] = { 57, 0, 0, 52, 57, 57, 0, 53 }; for (int i = 0; i < 8; i++) { ring_out(G[i].t, G[i].m, G[i].l * 1.25f, TKV_SINE, 0.24f); ring_out(G[i].t, G[i].m - 12, G[i].l, TKV_TRI, 0.07f); if (Lw[i]) swell(G[i].t, i == 7 ? 1.2f : 2.4f, Lw[i], 0.09f); }
    babble_line(F1, 1.4f, 47, 0.17f); babble_line(F2, 2.4f, 49, 0.18f);
    tk_note(T_SIT + 0.22, 0.05, 46, TKV_NOISE, 0.10f); tk_slide(T_HUG - 0.02, 0.16, 66, 54, TKV_NOISE, 0.15f); tk_note(T_HUG, 0.07, 45, TKV_TRI, 0.12f); tk_slide(T_BTN, 0.12, 66, 80, TKV_NOISE, 0.10f); for (int k = 0; k < 4; k++) tk_note(T_BTN + 0.13 + k * 0.05, 0.025, 70 + (k & 1) * 6, TKV_NOISE, 0.07f);
    /* the amen, solo, two bars: B flat major, F major */
    ring_out(12.55, 65, 1.9f, TKV_TRI, 0.26f); ring_out(14.25, 70, 2.0f, TKV_TRI, 0.26f); ring_out(15.95, 69, 3.4f, TKV_TRI, 0.27f); swell(12.55, 3.6f, 46, 0.10f); swell(15.95, 3.4f, 41, 0.10f); swell(16.0, 3.3f, 48, 0.08f);
    for (int k = 0; k < 3; k++) tk_slide(14.0 + k * 2.0, 2.2, 40 + k, 42 - k, TKV_NOISE, 0.018f);                                                                                       /* the night */
}

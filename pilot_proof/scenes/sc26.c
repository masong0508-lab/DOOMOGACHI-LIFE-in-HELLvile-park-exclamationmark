/* sc26.c - SC26 (1-13) THE MIDSUMMER GIGGLE - NIGHT (21:00), 25 s.
 * Nine o'clock. Everybody looks up. Nothing happens, and it goes on happening: a cricket, a balloon, one look at the
 * Mayor's pocket. Then a pipe sighs on the other side, and every flame leans south while the lanterns hang quite still.
 * From the Wall: three thumps, and one more. At the edge of the crowd Mascotty lifts one foot and answers. Only Sunny sees.
 * No music at all, not even here. The set is giggle_night.h: south is screen left when we look at the faces.
 * Mascotty has no clock: no breath, no blink, no spring. One foot, one speed. */
#include "fair_acting.h"
#include "giggle_night.h"
#define SHOTS(X) X(a_clock, 0.6) X(b_up, 1.8) X(c_bones, 0.8) X(d_sky, 1.8) X(e_wait, 2.5) X(f_pip, 1.2) X(g_pocket, 1.3) X(h_hee, 1.9) \
    X(i_pipe, 0.1333) X(j_lean, 1.8667) X(k_wall, 1.3) X(l_ears, 1.9) X(m_answer, 5.0) X(n_nobody, 2.9)
#include "scene_tl.h"

/* the marks, in seconds of the scene */
static const float T_TICK = 0.20f, T_BONG = 0.7667f, STROKE = 0.31f;     /* nine strokes, bright and quick. The last one rings over the empty sky */
static const float T_MUTE = 3.60f, T_CRICK = 5.87f, T_POP = 6.95f;       /* 26 frames of nothing; one cricket; 21 frames; far off, a balloon */
static const float T_DOWN = 7.22f, T_PAW = 9.1333f, T_PAT2 = 9.53f, T_HEE = 10.40f;
static const float T_LEAN = 12.0333f;
static const float T_W[4] = { 14.3f, 14.8f, 15.3f, 16.33f };             /* from the Wall: three, then one */
static const float T_M[4] = { 18.2f, 18.7f, 19.2f, 20.23f };             /* and back. The duck in 1-04 keeps the same time; don't point it out */
static const float T_RIGHT = 22.85f, T_LEFT = 23.62f;
#define BEAT 0.428f
#define RX_S (-7.0f)                     /* the other way round: Sunny, Pip, and Mascotty at the edge */
#define RX_P 12.5f
#define RY 21.0f
#define MAX (-64.0f)
#define MAY 27.0f

static float G0;                         /* when this shot began: a pose holds still before its own cut, so nothing swings across one */
#define CUT G0 = ta - f / 30.0f;
static float tm(float f) { return fmaxf(f / 30, G0); }
static float bump(float t, float a, float len) { return k_pulse(t, a, len); }

/* ================================================================ the flames */
static float NOW;
/* they lean; two frames later they gutter, nearly out, and come back. They go on leaning */
static float gut(float x) {
    float a = (NOW - T_LEAN) * 30; if (a < 2) return 1;
    uint32_t h = tk_hash((uint32_t)((int)(a / 2.5f) * 131 + (int)(x * 3) + 4000)); float wild = 1 - seg(NOW, T_LEAN + 0.60f, T_LEAN + 1.30f);
    return 0.88f + 0.09f * sinf(NOW * 12 + x) - wild * (0.22f + 0.60f * ((h >> 5) % 100) / 100.0f);
}
static void south(float t) { NOW = t; nf_gut = gut; nf_lean = t >= T_LEAN ? -1 : 0; }

/* ================================================================ everybody */
static void look_up(Pose *p, float t, float at, float yaw) {
    float e = seg(t, at + 0.03f, at + 0.14f), h = seg(t, at + 0.08f, at + 0.30f); p->turn = 0.10f * yaw * h;
    act_focus(p, 0.30f * yaw * h, 0.35f * yaw * e, lerp(0.1f, -1, e), 1); p->head_dy = -0.6f * h + 0.5f * bump(t, at, 0.12f); p->head_pitch = -0.9f * h; p->head_tilt = -0.05f * yaw * h; p->browL = p->browR = 0.55f * h; p->sq *= 1 - 0.05f * bump(t, at, 0.16f) + 0.02f * h;
}
static void face_pose(float f, Pose *p, void *ctx) {
    int i = *(int *)ctx; float t = tm(f), at = T_BONG + 0.03f + fabsf(GN_X[i] - RX_S) * 0.0055f, go = 1 - seg(t, at, at + 0.12f), hope = 1 - seg(t, 5.45f + 0.11f * ((i * 3) % 8), 5.75f + 0.11f * ((i * 3) % 8)); gn_rest(p, i, f); float bl = p->blink;
    look_up(p, t, at, GN_X[i] > 0 ? -0.8f + 0.1f * (i % 3) : 0.6f + 0.2f * (i % 2)); p->blink = bl;
    if (go > 0) {                                                        /* the dance of SC25, until the first stroke */
        float b = (fminf(t, T_BONG) - 0.2f) / BEAT + (i & 1), sway = sinf(SP_PI * b); act_bob(p, b, 0.8f * go); p->lean = 0.10f * sway * go; p->armL += 1.7f * go * fmaxf(0, sway); p->armR += 1.7f * go * fmaxf(0, -sway); if (go > 0.5f) { p->eyes = EY_HAPPY; p->mshape = MO_OPEN; p->mouth = 0.4f; p->blink = 0; }
    }
    if (go <= 0.5f) { int o = i % 3 == 1; p->mshape = hope > 0.5f ? (o ? MO_O : MO_SMILE) : MO_FLAT; p->mouth = o && hope > 0.5f ? 0.28f : 0; p->smile = 0.45f * hope; p->browL -= 0.25f * (1 - hope) * (i & 1); p->browR -= 0.25f * (1 - hope) * !(i & 1); }
}

/* ================================================================ SUNNY */
static float ear(float t) { float q = 0; for (int k = 0; k < 4; k++) q += bump(t, T_W[k] + 0.03f, 0.30f) + 0.7f * bump(t, T_M[k] + 0.03f, 0.26f); return q; }
static void sunny_there(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm(f); pose_rest(p, RX_S, RY - 1); p->plant = 1; p->eyes = EY_DOT; p->pupil = 0.2f; p->mshape = MO_FLAT; p->armL = 0.3f; p->armR = 0.35f;
    float up = seg(t, T_BONG + 0.05f, T_BONG + 0.20f), head = seg(t, T_BONG + 0.10f, T_BONG + 0.36f);                        /* from the "1" to the sky, with everybody */
    float ey = seg(t, T_W[2] + 0.07f, T_W[2] + 0.17f), hd = seg(t, T_W[2] + 0.13f, T_W[2] + 0.38f), foot = seg(t, T_M[0] - 0.24f, T_M[0] - 0.10f), r = fa_beat(t, T_RIGHT, T_RIGHT + 0.18f, T_LEFT, T_LEFT + 0.18f), small = seg(t, 24.05f, 24.5f);
    float yaw = lerp(lerp(lerp(0.50f, 0.04f, head), -0.62f, hd), 0.52f, r), gx = lerp(lerp(lerp(0.88f, 0.05f, up), -1.0f, ey), 0.95f, r), gy = lerp(lerp(lerp(-0.85f, -1, up), 0.0f, ey), lerp(0.42f, -0.35f, r), foot);
    p->turn = lerp(lerp(lerp(0.29f, 0.03f, head), -0.29f, hd), 0.24f, r); act_focus(p, yaw, gx, gy, 1); p->head_dy = lerp(lerp(-0.4f, -0.6f, head), 0, hd); p->head_pitch = lerp(lerp(-0.45f, -0.9f, head), 0, hd); p->head_tilt = lerp(-0.05f * (1 - head), 0.05f, hd) * (1 - r); p->browL = p->browR = 0.35f + 0.2f * hd; p->browL += 0.2f * r;
    p->ears = 1.05f + 0.13f * ear(t) + 0.05f * hd - 0.20f * small; p->sq = 1 + 0.035f * bump(t, T_W[3] + 0.02f, 0.2f); p->lean = -0.035f * hd * (1 - r); act_idle(p, f, 81, 0.10f);
    p->blink = bump(t, T_BONG + 0.03f, 0.12f) + bump(t, 6.35f, 0.13f) + bump(t, T_W[2] + 0.05f, 0.10f) + bump(t, 16.85f, 0.13f) + bump(t, 20.75f, 0.13f) + bump(t, 21.0f, 0.13f) + bump(t, T_RIGHT + 0.02f, 0.12f) + bump(t, T_LEFT + 0.02f, 0.12f) + bump(t, 24.55f, 0.14f);
    if (t < T_BONG + 0.5f) rig_contact(p, 0, RX_S - 1.4f, RY - 9.4f, 1 - seg(t, T_BONG + 0.12f, T_BONG + 0.4f), 1);
}
/* ================================================================ PIP: nine o'clock! Nothing. And then one look, not at the sky */
static float at_the_pocket(float t) { return fa_beat(t, T_DOWN, T_DOWN + 0.22f, 12.4f, 12.8f); }
static void pip_there(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm(f), go = 1 - seg(t, T_BONG, T_BONG + 0.08f), jump = bump(t, T_BONG + 0.05f, 0.42f), hope = 1 - seg(t, 5.9f, 6.3f), w = at_the_pocket(t); pose_rest(p, RX_P, RY + 1); p->plant = jump > 0 ? 0 : 1;
    p->lift = 2.6f * jump; act_focus(p, 0.05f, 0.05f, lerp(-1, -0.18f, w), 1); p->turn = 0.05f; p->head_dy = lerp(-0.5f, 0.1f, w); p->head_pitch = lerp(-1, -0.12f, w); p->eyes = t < 2.6f && t > T_BONG ? EY_SPARKLE : EY_DOT; p->mshape = hope > 0.5f ? (t < T_BONG + 0.5f ? MO_OPEN : MO_SMILE) : MO_FLAT; p->mouth = t < T_BONG + 0.5f ? 0.6f : 0; p->smile = 0.6f * hope; p->blush = 0.3f;
    p->browL = p->browR = lerp(0.6f, 0.05f, w); p->lid = 0.24f * w * seg(t, 7.72f, 7.86f); p->head_tilt = 0.09f * w * seg(t, 7.72f, 7.95f); p->ears = 1 + 0.10f * jump - 0.18f * (1 - hope) + 0.12f * w; p->armL = 1.2f; p->elbL = -0.3f; p->pawL = PW_HOLD; p->armR = 0.45f; rig_contact(p, 0, p->x - 6.8f, p->y - 8.6f - 1.5f * jump, 1, 1);
    if (go > 0) { float b = (fminf(t, T_BONG) - 0.2f) / BEAT, sway = sinf(SP_PI * b); act_bob(p, b, go); p->lean = 0.12f * sway * go; p->eyes = EY_HAPPY; p->mshape = MO_OPEN; p->mouth = 0.5f; }
    act_idle(p, f, 21, 0.10f); p->blink = bump(t, 6.1f, 0.13f) + bump(t, T_DOWN + 0.02f, 0.12f) + bump(t, 8.34f, 0.12f) + bump(t, 13.1f, 0.13f) + bump(t, 23.2f, 0.13f);
}

/* ================================================================ MASCOTTY */
static float foot(float t) { for (int k = 0; k < 4; k++) { float a = (t - T_M[k]) * 30; if (a >= -9 && a < 0) return a > -1 ? 0 : wd_clamp01((a + 9) / 6); } return 0; }
static void mascotty(float t) {
    for (int k = 0; k < 4; k++) {                                        /* what the boards say */
        float a = (t - T_M[k]) * 30; if (a < 0 || a > 10) continue;
        for (int q = -1; q <= 1; q += 2) { float r = (1.0f + 0.16f * a) * (1 - a / 13), x = MAX + 3.3f + q * (3.4f + 0.75f * a - 0.02f * a * a); wd_blob(x, MAY - 0.2f - 0.12f * a, r * 1.5f, r, 0, PAL_RAMP(RAMP_PEACH, 6), 0); wd_blob(x + q * 1.6f, MAY + 0.6f - 0.05f * a, r, r * 0.7f, 0, PAL_RAMP(RAMP_PEACH, 7), 0); }
    }
    Skin k = sk_mascotty(); Pose p; pose_rest(&p, MAX, MAY); p.footR = 3.6f * foot(t); rig_shadow = PAL_RAMP(RAMP_PEACH, 1); rig_draw(&k, &p, NULL, 0);
}

/* ================================================================ the two pictures of giggle_night.h */
static void balloon(float t) {                                           /* a small one, far off, over the tents */
    const float x = 13.5f + 0.7f * sinf(t * 1.1f), y = -41.5f + 0.5f * sinf(t * 1.7f); const uint8_t c = PAL_PAINT(PAINT_CHERRY, 2); float a = (t - T_POP) * 30;
    if (a < 0) { wd_line(x, y + 2.6f, 14.3f, -31, 0.3f, PAL_GRAY_L); wd_blob_ol(x, y, 2.3f, 2.7f, 0, c, PAL_PAINT(PAINT_CHERRY, 0), WB_OUT | WB_SHADE); return; }
    if (a < 4) for (int k = 0; k < 7; k++) { float b = k * 0.9f + 0.3f, r = 1.6f + a * 0.9f; wd_line(x + cosf(b) * r, y + sinf(b) * r, x + cosf(b) * (r + 1.5f), y + sinf(b) * (r + 1.5f), 0.01f, k & 1 ? c : PAL_WHITE); }
    if (a < 26) wd_line(14.3f - 0.05f * a, fminf(-31, -39 + 0.02f * a * a), 14.3f, -31 + 0.018f * a * a, 0.3f, PAL_GRAY_L);
}
static const uint8_t BACK[3] = { 1, 2, 3 }, FRONT[5] = { 6, 7, 8, 9, 10 };
static void them(const uint8_t *L, int n, float t) { for (int k = 0; k < n; k++) gn_faces(face_pose, t, L[k], L[k] + 1); }
static void faces(float t, float cx, float cy, float z) {
    wd_cam(cx, cy, z); south(t); gn_wall = -97; gn_wall_dx = 0; for (int k = 0; k < 4; k++) gn_wall_dx += 0.5f * k_spring(t * 30, T_W[k] * 30, 1, 1.3f, 0.28f);
    gn_fair(t); balloon(t); gn_string(t, 0); nf_lost(t, GN_ONE, gn_wire(GN_ONE), 0.56f, 0, 0, 1, 1); rig_lod = z > 3 ? -1 : 1;
    them(BACK, 3, t); nf_pool((RX_S + RX_P) * 0.5f, RY + 1, 24, 4.6f); wd_blob(RX_S, RY - 0.4f, 7, 1.2f, 0, PAL_RAMP(RAMP_PEACH, 2), 0); wd_blob(RX_P, RY + 1.4f, 4.4f, 0.8f, 0, PAL_RAMP(RAMP_PEACH, 2), 0);
    sp_basket(RX_S - 13.5f, RY + 1, 0.80f, 0, 0, 0.3f, 1); Skin u = sk_sunny(); u.s = 0.88f; rig_shadow = 0; rig_play(&u, sunny_there, NULL, t * 30, NULL);
    rig_shadow = 0; gn_pip(pip_there, t); gn_flops(t, t < T_DOWN ? T_BONG : T_DOWN, 0); mascotty(t); them(FRONT, 5, t); rig_lod = -1;
}
static void wide(float t) { faces(t, 0, -21, 1.6f); }

/* THE MAYOR. He is looking at the sky as well, a little too hard */
static void giggs(float f, Mayor *m, void *ctx) {
    (void)ctx; float t = tm(f), say = t >= T_HEE && t < T_HEE + 1.05f ? lip("a1_13_mayor_01", (int)((t - T_HEE) * 30), 31) : 0, h1 = bump(t, T_HEE + 0.02f, 0.26f), h2 = bump(t, T_HEE + 0.55f, 0.26f), smile = seg(t, T_HEE - 0.06f, T_HEE + 0.06f);
    mayor_default(m, GN_MX, GN_MY, 1, f); m->blink = 0; m->front = 0.86f; m->flutter = 0.04f; m->fan = 0.32f; m->look_x = 0.12f; m->look_y = -1; m->head_pitch = -1; m->hat_tilt = -0.05f; m->head_dy = -0.4f + 0.7f * (h1 + h2); m->brow_up = 0.55f + 0.2f * smile; m->armL = m->armR = 0.45f; m->squash = 1 - 0.03f * (h1 + h2);
    m->expr = smile > 0.5f ? MX_FIXED : MX_NEUTRAL; m->mouth = 0.55f * say; m->wattle += 0.34f * sinf((t - 11.4f) * 19) * fa_beat(t, 11.4f, 11.5f, 11.75f, 11.9f); if (t > 8.6f && t < 9.9f) { float p = bump(t, T_PAW + 0.10f, 0.14f) + 0.7f * bump(t, T_PAT2 + 0.06f, 0.14f); m->squash -= 0.02f * p; }
}

/* ================================================================ the shots */
/* the town clock: one minute to, and then not */
static void clock_shot(float t) {
    wd_cam(0, -4, 2.3f); st_sky(t, ST_NIGHT); const uint8_t ink = FS_INK, lav = PAL_PAINT(PAINT_LAVENDER, 1), rose = PAL_PAINT(PAINT_BUBBLEGUM, 1), gold = PAL_PAINT(PAINT_HONEY, 1), cream = PAL_UI_CREAM, navy = PAL_PAINT(PAINT_NAVY, 0);
    float tick = k_back(t, T_TICK, T_TICK + 0.09f, 2.2f), back = seg(t, T_TICK + 0.16f, 0.6f), sh = 0.35f * k_spring(t * 30, T_TICK * 30, 1, 1.2f, 0.3f);
    wd_rect(-29, -17, 58, 90, lav, ink); for (int k = -2; k <= 2; k++) wd_rect(k * 11.6f - 2.9f, -16.5f, 5.8f, 90, PAL_PAINT(PAINT_LAVENDER, 2), 0);                                             /* the tower */
    wd_quad(-13, -17, 13, -17, 9, -44, -9, -44, PAL_PAINT(PAINT_GRAPE, 0), ink); wd_tri(-17, -36, 17, -36, 0, -62, rose);                                                                     /* where the bell hangs */
    wd_blob_ol(0, -19.6f, 2, 2, 0, PAL_PAINT(PAINT_CARAMEL, 0), ink, WB_OUT); wd_quad(-5.6f, -29, 5.6f, -29, 8.6f, -21.5f, -8.6f, -21.5f, gold, ink); wd_blob_ol(0, -30, 5.7f, 5.4f, 0, gold, ink, WB_OUT); wd_quad(-5.3f, -30, 5.3f, -30, 7.6f, -22, -7.6f, -22, gold, 0); wd_quad(2.2f, -33, 4.8f, -31, 7.2f, -22, 3.4f, -22, PAL_PAINT(PAINT_HONEY, 0), 0); wd_rect(-9.2f, -22.6f, 18.4f, 2.4f, gold, ink); wd_line(-3.0f, -32, -4.6f, -24.5f, 1.1f, PAL_PAINT(PAINT_LEMON, 2)); wd_blob_ol(0, -36, 1.6f, 1.6f, 0, gold, ink, WB_OUT);
    { float a = lerp(0.35f, 1.05f, back), hx = 13 + 11 * sinf(a) * 0.5f, hy = -20 - 11 * cosf(a); wd_line(13.5f, -17, hx, hy, 1.6f, ink); wd_line(13.5f, -17, hx, hy, 0.8f, PAL_GRAY_L); wd_blob_ol(hx, hy, 2.9f, 2.4f, a, PAL_PAINT(PAINT_CHERRY, 1), ink, WB_OUT | WB_SHADE); }      /* and the hammer */
    for (int k = -4; k <= 4; k++) wd_blob_ol(k * 7.3f, -16.5f, 4.0f, 3.4f, 0, k & 1 ? rose : cream, ink, WB_OUT);                                                                          /* icing */
    float cx = sh, cy = 7; wd_blob_ol(cx, cy, 23, 23, 0, gold, ink, WB_OUT | WB_SHADE); wd_blob_ol(cx, cy, 19.6f, 19.6f, 0, cream, PAL_PAINT(PAINT_CARAMEL, 0), WB_OUT);
    for (int k = 0; k < 12; k++) { float a = k * SP_PI / 6, r0 = k % 3 ? 16.6f : 15.0f; wd_line(cx + sinf(a) * r0, cy - cosf(a) * r0, cx + sinf(a) * 18.2f, cy - cosf(a) * 18.2f, k % 3 ? 0.7f : 1.5f, k % 3 ? PAL_PAINT(PAINT_CARAMEL, 1) : navy); }
    for (int q = -1; q <= 1; q += 2) wd_blob(cx + q * 8.2f, cy + 5.6f, 2.6f, 1.5f, 0, PAL_PAINT(PAINT_BUBBLEGUM, 2), 0);
    for (int k = -3; k < 3; k++) wd_line(cx + k * 1.3f, cy + 8.2f - 0.16f * k * k, cx + (k + 1) * 1.3f, cy + 8.2f - 0.16f * (k + 1) * (k + 1), 0.7f, navy);      /* it's a cheerful clock */
    float mn = -0.16f * (1 - tick), hr = -SP_PI / 2 - 0.02f * (1 - tick); wd_line(cx, cy, cx + sinf(hr) * 9.6f, cy - cosf(hr) * 9.6f + 0.05f, 2.2f, navy); wd_line(cx, cy, cx + sinf(mn) * 15.4f + 0.05f, cy - cosf(mn) * 15.4f, 1.4f, navy); wd_blob_ol(cx, cy, 1.9f, 1.9f, 0, PAL_PAINT(PAINT_CHERRY, 1), navy, WB_OUT);
}
SHOT(a_clock, { CUT clock_shot(ta); })
SHOT(b_up, { CUT wide(ta); float s = (ta - T_BONG) * 30; if (s >= 0 && s < 4) tk_post_shake(0, (int)s & 1 ? -1 : 1); })
/* mallets in mid-air. One rib is still humming */
static void bones_pose(float f, Bones *b, void *ctx) {
    (void)ctx; float t = f / 30, s = (T_BONG - 0.2f) / BEAT, up = seg(t, 2.45f, 2.75f); bones_default(b, -84, ST_FLOOR, 0.95f, T_BONG * 30); bones_act_bob(b, s, 1); b->open = 0.9f; b->look = 0.2f; b->ribL = 2; b->ribR = 4; b->hitL = -0.25f; b->hitR = 0.42f; b->ring[1] = 0.8f * expf(-(t - T_BONG) * 1.1f); b->skull_tilt = -0.15f * up; b->skull_dy = -0.9f * up; b->jaw = 0.22f * up;
}
static void bones_shot(float t) { gn_stage(t, -78, -36, 2.9f); bones_play(bones_pose, NULL, t * 30, NULL); st_curb(ST_NIGHT); gn_crowd(t, 15, 1.2f, -118, -34, 5, 3, 0, 0, 0, 999); rig_lod = -1; }
SHOT(c_bones, { CUT bones_shot(ta); })
/* and there it is: nothing */
static void sky_shot(float t) {
    static const uint8_t N[4] = { PAL_PAINT(PAINT_NAVY, 0), PAL_PAINT(PAINT_NAVY, 0), PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_NAVY, 1) }; tk_vgrad(0, 0, TW, TH, N, 4);
    for (int i = 0; i < 130; i++) { uint32_t h = tk_hash(i * 2903u + 5); if ((h >> 20) % 6 == 0 && (((int)(t * 1.6f) + (h >> 24)) & 3) == 0) continue; tk_px(h % TW, (h >> 9) % TH, (h >> 17) % 3 ? PAL_PAINT(PAINT_LAVENDER, 1) : PAL_WHITE); }
    static const uint8_t S[7][2] = { { 38, 34 }, { 92, 98 }, { 121, 41 }, { 163, 116 }, { 198, 27 }, { 214, 88 }, { 60, 131 } };
    for (int i = 0; i < 7; i++) { int x = S[i][0], y = S[i][1], r = 1 + (sinf(t * 2.2f + i * 1.7f) > 0.35f); tk_rect(x - r, y, 2 * r + 1, 1, r > 1 ? PAL_PAINT(PAINT_LAVENDER, 2) : PAL_WHITE); tk_rect(x, y - r, 1, 2 * r + 1, r > 1 ? PAL_PAINT(PAINT_LAVENDER, 2) : PAL_WHITE); tk_px(x, y, PAL_WHITE); }
}
SHOT(d_sky, { CUT sky_shot(ta); })
SHOT(e_wait, { CUT wide(ta); })
SHOT(f_pip, { CUT faces(ta, 13.5f, 1.8f, 3.4f); })
/* his waistcoat, from where Pip stands: a pocket, and the end of something in paper. The paw comes, and it's shut */
static void pocket_shot(float t) {
    wd_cam(TW / 2.0f, TH / 2.0f, 1); const uint8_t ink = FS_INK, teal = PAL_PAINT(PAINT_TEAL, 1), td = PAL_PAINT(PAINT_TEAL, 0), tl = PAL_PAINT(PAINT_TEAL, 2), gold = PAL_PAINT(PAINT_HONEY, 1), gd = PAL_PAINT(PAINT_CARAMEL, 0);
    float on = seg(t, T_PAW, T_PAW + 0.10f), in = seg(t, T_PAW + 0.10f, T_PAW + 0.20f), off = bump(t, T_PAT2 - 0.12f, 0.20f), pat = bump(t, T_PAW + 0.18f, 0.14f) + bump(t, T_PAT2 + 0.06f, 0.14f), dy = 2.5f * pat + 0.5f * sinf(t * 2.4f) * (1 - in); int shut = t > T_PAW + 0.21f;      /* down on the end of it, and in */
    tk_rect(0, 0, TW, TH, PAL_WHITE); wd_quad(168, -4, 250, -4, 250, 170, 176, 170, PAL_GRAY_L, 0); wd_line(119, -4, 121, 170, 1, PAL_GRAY_L); wd_line(153, -4, 155, 170, 1, PAL_GRAY_L);
    for (int k = 0; k < 3; k++) { float y = 34 + k * 54 + 0.4f * dy; wd_blob_ol(137, y, 9, 9, 0, gold, ink, WB_OUT | WB_SHADE); wd_blob_ol(137, y, 5.6f, 5.6f, 0, gold, gd, 0); wd_blob(134.5f, y - 3, 2, 1.6f, 0, PAL_WHITE, 0); wd_line(135, y + 1, 139.5f, y + 1.6f, 1, gd); }
    { float px = 78, py = 92 + dy;                                       /* the pocket */
      wd_line(px - 25, py + 6, px - 22, py + 52, 1, PAL_GRAY); wd_line(px - 22, py + 52, px + 18, py + 52, 1, PAL_GRAY); wd_line(px + 18, py + 52, px + 24, py + 2, 1, PAL_GRAY);
      if (!shut) { wd_quad(px - 25, py + 1, px + 23, py - 3, px + 19, py - 14, px - 19, py - 11, PAL_GRAY_L, ink); sp_save(); sp_sparkler(px - 1 - 7 * in, py + 6 + 62 * in, 6.4f, -1.46f, SPK_WRAPPED, 0); sp_only(0, 0, TW, (int)py + 3); wd_quad(px - 24, py + 6, px + 23, py + 3, px + 18, py + 51, px - 21, py + 51, PAL_WHITE, 0); wd_line(px - 25, py + 6, px - 22, py + 52, 1, PAL_GRAY); wd_line(px + 18, py + 52, px + 24, py + 2, 1, PAL_GRAY); wd_quad(px - 26, py, px + 24, py - 4, px + 24, py + 10, px - 25, py + 14, PAL_WHITE, ink); wd_line(px - 23, py + 10.5f, px + 21.5f, py + 7, 1, PAL_GRAY_L); }
      else { wd_quad(px - 27, py - 1, px + 25, py - 5, px + 21, py + 15, px - 21, py + 19, PAL_WHITE, ink); wd_line(px - 20.5f, py + 15.5f, px + 18.5f, py + 12, 1, PAL_GRAY_L); wd_blob_ol(px, py + 10, 3.6f, 3.6f, 0, gold, ink, WB_OUT); wd_blob(px - 1, py + 9, 1, 1, 0, PAL_WHITE, 0);
             for (int q = -1; q <= 1; q += 2) wd_line(px + q * 13, py + 24, px + q * (15 + 4 * pat), py + 34, 1, PAL_GRAY); } }
    for (int q = 0; q < 2; q++) {                                        /* the coat, open over it */
        float x0 = q ? 192 : 44, x1 = q ? 214 : 22, o = q ? 260 : -20, w = q ? 17 : -17; wd_quad(x0, -4, o, -4, o, 170, x1, 170, teal, ink); wd_quad(x0, -4, x0 + w, -4, x1 + w, 170, x1, 170, tl, ink); wd_line(x0 + w * 1.7f, -4, x1 + w * 1.7f, 170, 1, td); wd_line(q ? 250 : 0, 40, q ? 226 : 6, 90, 6, td);
    }
    for (int q = -1; q <= 1; q += 2) wd_tri(137, -3, 137 + q * 52, -22, 137 + q * 50, 14, PAL_PAINT(PAINT_MAGENTA, 0));
    for (int q = -1; q <= 1; q += 2) wd_tri(137, -4, 137 + q * 44, -20, 137 + q * 43, 8, PAL_PAINT(PAINT_MAGENTA, 1));
    wd_blob_ol(137, -4, 13, 13, 0, PAL_PAINT(PAINT_MAGENTA, 2), ink, WB_OUT);
    if (on > 0) sp_wing_s(lerp(300, 100, on) - 14 * in + 30 * off, lerp(-70, 30, on) + 62 * in - 34 * off + 3 * pat, 2.50f + 0.12f * off, 1.35f, 230);
}
SHOT(g_pocket, { CUT pocket_shot(ta); })
static void hee_shot(float t) {
    gn_stage(t, GN_MX + 0.5f, -43.5f, 3.8f); Mayor m; mayor_solve(giggs, NULL, t * 30, &m); mayor_near_hand(&m, m.x - 1.5f, -21, NULL, NULL); mayor_draw(&m); rig_lod = -1; fa_caption("...Hee. Hee.", t, T_HEE, 1.35f);
}
SHOT(h_hee, { CUT hee_shot(ta); })
/* on the other side, four frames: a pipe heaves a sigh. No faces */
static void pipe_shot(int f) {
    static const uint8_t N[4] = { PAL_PAINT(PAINT_JET, 0), PAL_RAMP(RAMP_BLOOD, 1), PAL_RAMP(RAMP_BLOOD, 2), PAL_RAMP(RAMP_LAVA, 3) }; tk_vgrad(0, 0, TW, TH, N, 4); wd_cam(TW / 2.0f, TH / 2.0f, 1); const uint8_t k0 = PAL_PAINT(PAINT_JET, 0), k1 = PAL_PAINT(PAINT_CHARCOAL, 0), k2 = PAL_PAINT(PAINT_CHARCOAL, 1), k3 = PAL_PAINT(PAINT_CHARCOAL, 2);
    for (int k = 0; k < 6; k++) { int x = 8 + k * 44, h = 34 + (k * 37) % 40; tk_rect(x, TH - h, 15, h, k0); tk_rect(x - 3, TH - h, 21, 6, k0); } wd_line(-10, 142, 250, 136, 9, k0);
    float s = 3.0f * f; wd_line(-20, 172, 96, 92, 62, FS_INK); wd_line(-20, 172, 96, 92, 57, k1); wd_line(-26, 160, 90, 80, 36, k2); wd_line(-31, 152, 85, 72, 10, k3);                       /* the pipe */
    for (int k = 0; k < 2; k++) { float u = k ? 0.80f : 0.28f, x = lerp(-20, 96, u), y = lerp(172, 92, u); wd_line(x - 19, y - 27, x + 19, y + 27, 9, FS_INK); wd_line(x - 19, y - 27, x + 19, y + 27, 5, k3); }
    for (int q = 0; q < 3; q++) { static const uint8_t V[3] = { PAL_RAMP(RAMP_VAPE, 2), PAL_RAMP(RAMP_VAPE, 4), PAL_RAMP(RAMP_VAPE, 6) }; float d = q * 5; for (int k = 0; k < 6; k++) { static const float P[6][3] = { { 118, 74, 24 }, { 140, 58, 27 }, { 166, 62, 24 }, { 152, 38, 21 }, { 186, 46, 16 }, { 128, 42, 17 } }; wd_blob(P[k][0] + s * (0.5f + k * 0.28f) - d * 0.6f, P[k][1] - s * (0.4f + k * 0.12f) - d, P[k][2] + s * 0.8f - d * 1.35f, (P[k][2] + s * 0.8f - d * 1.35f) * 0.9f, 0, V[q], q ? 0 : 0); } }
    wd_blob_ol(101, 88, 20, 34, -0.60f, k0, FS_INK, 0); wd_blob(104, 86, 15, 27, -0.60f, PAL_RAMP(RAMP_VAPE, 2), 0); wd_blob(110, 81, 13, 21, -0.60f, PAL_RAMP(RAMP_VAPE, 4), 0); wd_blob(118, 73, 14, 17, -0.60f, PAL_RAMP(RAMP_VAPE, 6), 0);      /* its mouth */
}
SHOT(i_pipe, { pipe_shot(f); })
SHOT(j_lean, { CUT wide(ta); })
/* the Wall. What falls out of it when somebody on the other side knocks */
static void crumbs(float t) {
    for (int k = 0; k < 4; k++) { float a = (t - T_W[k]) * 30; if (a < 0 || a > 26) continue;
        for (int q = 0; q < 14; q++) { uint32_t h = tk_hash(q * 71u + k * 13u + 9); float x = gn_wall - 2 - (h % 440) * 0.1f, y0 = -66 + ((h >> 9) % 500) * 0.1f, d = a - (h >> 20) % 5; if (d < 0) continue; float y = y0 + 0.10f * d * d; if (y > NF_FAR + 1) continue; wd_blob(x + 0.03f * d * ((int)(h >> 26) % 5 - 2), y, 0.55f + (h >> 28) % 3 * 0.18f, 0.55f, 0, h & 0x40000 ? FS_STONE(6) : PAL_GRAY_L, 0); } }
}
SHOT(k_wall, { CUT faces(ta, -92, -20, 1.9f); crumbs(ta); })
SHOT(l_ears, { CUT faces(ta, -11, -6.5f, 3.3f); })
SHOT(m_answer, { CUT faces(ta, -36, -0.5f, 2.6f); })
SHOT(n_nobody, { CUT wide(ta); })

/* ================================================================ the sound */
/* a bell rings out: the same partial in four lengths, so it falls in steps instead of stopping flat */
static void ring_out(double t, int m, float len, int wave, float v) { static const float L[4] = { 0.28f, 0.52f, 0.76f, 1 }, V[4] = { 0.34f, 0.28f, 0.22f, 0.16f }; for (int k = 0; k < 4; k++) tk_note(t, len * L[k], m, wave, v * V[k]); }
static void bong(double t, float v) { ring_out(t, 76, 1.62f, TKV_SINE, 0.24f * v); ring_out(t, 88, 1.15f, TKV_SINE, 0.10f * v); tk_note(t, 0.5, 95, TKV_TRI, 0.05f * v); ring_out(t, 64, 1.2f, TKV_TRI, 0.12f * v); tk_note(t, 0.03, 84, TKV_NOISE, 0.12f * v); }
static void knock(double t, float v) { tk_slide(t, 0.20, 40, 28, TKV_TRI, 0.36f * v); tk_note(t, 0.06, 34, TKV_NOISE, 0.26f * v); tk_slide(t + 0.02, 0.34, 31, 26, TKV_SINE, 0.24f * v); }
void tk_music(void) {
    static const int mel[8] = { 72, 76, 79, 76, 77, 81, 79, 0 }, bass[2] = { 48, 53 };
    for (int i = 0; i * BEAT / 2 < T_MUTE; i++) {                        /* his ribs stop at the first stroke. The band behind him takes longer to notice */
        double t = i * BEAT / 2 + 0.03; float v = t < T_BONG ? 1 : 0.55f;
        if (t < T_BONG && mel[i % 8]) tk_note(t, BEAT * 0.38, mel[i % 8], TKV_SQ25, 0.12f);
        if (i % 2 == 0) tk_note(t, BEAT * 0.8, bass[(i / 8) % 2], TKV_TRI, 0.15f * v);
        if (i % 4 == 0) tk_kick(t, 0.09f * v);
        tk_hat(t, 0.035f * v);
    }
    tk_note(T_TICK, 0.03, 90, TKV_NOISE, 0.16f); tk_note(T_TICK + 0.01, 0.04, 76, TKV_TRI, 0.12f); tk_slide(T_TICK + 0.16, 0.2, 62, 74, TKV_NOISE, 0.05f);
    for (int k = 0; k < 9; k++) bong(T_BONG + k * STROKE, k == 8 ? 1.0f : 0.82f);
    for (int k = 0; k < 7; k++) babble_line(T_BONG + 0.12 + k * 0.05, 0.22, 64 + (k * 5) % 13, 0.022f);                                                                                       /* ooh */
    for (int c = 0; c < 2; c++) for (int k = 0; k < 3; k++) tk_note(T_CRICK + c * 0.21 + k * 0.034, 0.018, 103, TKV_SQ12, 0.13f);
    tk_note(T_POP, 0.035, 82, TKV_NOISE, 0.15f); tk_slide(T_POP, 0.05, 76, 60, TKV_TRI, 0.10f);
    for (int j = 0; j < 2; j++) for (int k = 0; k < 7; k++) { uint32_t h = tk_hash(k * 91u + j * 17u + 3); tk_note((j ? T_PAT2 + 0.07 : T_PAW + 0.13) + k * 0.026 + (h % 10) * 0.001, 0.018 + (h >> 5) % 12 * 0.001, 78 + (h >> 9) % 14, TKV_NOISE, (j ? 0.11f : 0.18f) * (0.6f + (h >> 14) % 40 * 0.01f)); }      /* crinkle */
    line_at("a1_13_mayor_01", T_HEE);
    tk_slide(11.9, 0.55, 46, 52, TKV_NOISE, 0.20f); tk_slide(12.4, 1.45, 52, 34, TKV_NOISE, 0.17f); tk_slide(11.9, 0.55, 38, 42, TKV_SINE, 0.12f); tk_slide(12.4, 1.45, 42, 31, TKV_SINE, 0.13f);          /* the sigh */
    for (int k = 0; k < 9; k++) tk_note(T_LEAN + 0.08 + k * 0.07 + (k * 7) % 3 * 0.01, 0.04, 60 + (k * 5) % 9, TKV_NOISE, 0.05f - 0.004f * k);
    for (int k = 0; k < 4; k++) { knock(T_W[k], 1); for (int q = 0; q < 4; q++) tk_note(T_W[k] + 0.14 + q * 0.05, 0.012, 92 + (q * 5) % 7, TKV_NOISE, 0.03f); }
    for (int k = 0; k < 4; k++) { tk_note(T_M[k], 0.05, 48, TKV_NOISE, 0.24f); tk_slide(T_M[k], 0.13, 50, 41, TKV_TRI, 0.30f); }                                                              /* a soft foot on the boards */
}

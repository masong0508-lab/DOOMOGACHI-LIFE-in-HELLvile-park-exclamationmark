/* sc17.c - SC17 (1-04) THE MIDSUMMER GIGGLE, HOOK-A-DUCK - DUSK, 16 s.
 * Sunny has come about a page and holds it up; it drips into the tub. The ducks
 * come first: Steamy introduces them like a proud mother at a recital. One at the
 * back faces the Wall, and nobody knows it. It squeaks by itself. It answers:
 * three, then one. Steamy turns her back on it, reads the page upside down and
 * points the way to the comedian with Quackers. He bites. Behind her back her
 * other paw is sinking Duckworth, very slowly. Blub. */
#include "fair_acting.h"
#include "fair_set.h"
#include "story_props.h"
#define SHOTS(X) X(a_fair, 1.2) X(b_ducks, 4.3) X(c_wall, 0.7) X(d_huh, 1.2) X(e_squeak, 3.9) X(f_way, 4.7)
#include "scene_tl.h"

/* the marks, in seconds of the scene (the recorded takes: 0.9, 1.5, 0.8 and 1.8 s) */
static const float T1 = 1.2f, T2 = 2.6f, T_SNAP = 3.62f, T3 = 4.6f, T_POP = 5.5f, T4 = 5.6f, T_HUH = 6.2f, T_LEAN = 7.4f, T_SELF = 7.8f, T_SQZ = 8.33f;
static const float SQ[4] = { 9.0f, 9.5f, 10.0f, 11.03f };                       /* three, then one */
static const float T_TURN = 11.3f, T5 = 11.95f, T_POINT = 14.05f, T_BLUB = 13.75f, T_BITE = 15.2f;

/* ---------------------------------------------------------------- the ducks */
enum { DK_WORTH, DK_QUACK, DK_PLAIN, DK_ODD };
static void duck(float x, float y, float s, int kind, int dir, float sq, float open, float tilt) {
    uint8_t body = PAL_PAINT(PAINT_LEMON, 1), lt = PAL_PAINT(PAINT_LEMON, 2), bill = PAL_PAINT(PAINT_TANGERINE, 1);
    float w = 2 - sq, c = cosf(tilt), n = sinf(tilt);
#define DX(a, b) (x + ((a) * w * dir * c - (b) * sq * n) * s)
#define DY(a, b) (y + ((b) * sq * c + (a) * w * dir * n) * s)
    if (kind == DK_ODD) {                                                  /* a duck from behind: tail, back, the back of a head. No ring: it isn't one of hers */
        wd_quad(DX(3.4f, -6.3f), DY(3.4f, -6.3f), DX(5.3f, -6.6f), DY(5.3f, -6.6f), DX(5.2f, -5.7f), DY(5.2f, -5.7f), DX(3.2f, -5.0f), DY(3.2f, -5.0f), bill, FS_INK);
        wd_blob_ol(DX(1.9f, -5.7f), DY(1.9f, -5.7f), 2.1f * s * w, 2.0f * s * sq, tilt, body, FS_INK, WB_OUT | WB_SHADE);
        wd_blob_ol(DX(0, -1.7f), DY(0, -1.7f), 3.6f * s * w, 2.6f * s * sq, tilt, body, FS_INK, WB_OUT | WB_SHADE);
        wd_tri(DX(-3.6f, -1.6f), DY(-3.6f, -1.6f), DX(-0.6f, -0.4f), DY(-0.6f, -0.4f), DX(-3.9f, -5.0f), DY(-3.9f, -5.0f), FS_INK);
        wd_tri(DX(-3.1f, -1.8f), DY(-3.1f, -1.8f), DX(-1.0f, -0.9f), DY(-1.0f, -0.9f), DX(-3.6f, -4.3f), DY(-3.6f, -4.3f), lt);
        wd_blob_ol(DX(1.2f, -2.2f), DY(1.2f, -2.2f), 1.9f * s, 1.2f * s, tilt - 0.35f * dir, lt, wd_dk(body), WB_OUT);
        return;
    }
    wd_tri(DX(-2.4f, -2.8f), DY(-2.4f, -2.8f), DX(-1.6f, -0.8f), DY(-1.6f, -0.8f), DX(-4.5f, -3.9f), DY(-4.5f, -3.9f), body);
    wd_blob_ol(DX(0, -1.6f), DY(0, -1.6f), 3.6f * s * w, 2.4f * s * sq, tilt, body, FS_INK, WB_OUT | WB_SHADE);
    wd_blob_ol(DX(-0.7f, -1.9f), DY(-0.7f, -1.9f), 1.7f * s, 1.1f * s, tilt - 0.35f * dir, lt, wd_dk(body), WB_OUT);
    wd_quad(DX(3.1f, -5.6f - open), DY(3.1f, -5.6f - open), DX(5.4f, -5.2f - open * 1.5f), DY(5.4f, -5.2f - open * 1.5f), DX(5.3f, -4.6f - open * 0.5f), DY(5.3f, -4.6f - open * 0.5f), DX(3.0f, -4.6f), DY(3.0f, -4.6f), bill, FS_INK);
    if (open > 0.1f) wd_quad(DX(3.0f, -4.6f), DY(3.0f, -4.6f), DX(5.0f, -4.0f + open * 0.5f), DY(5.0f, -4.0f + open * 0.5f), DX(4.8f, -3.5f + open * 0.5f), DY(4.8f, -3.5f + open * 0.5f), DX(2.8f, -3.9f), DY(2.8f, -3.9f), bill, FS_INK);
    wd_blob_ol(DX(1.9f, -5.3f), DY(1.9f, -5.3f), 2.1f * s * w, 2.0f * s * sq, tilt, body, FS_INK, WB_OUT | WB_SHADE);
    wd_blob(DX(2.6f, -5.7f), DY(2.6f, -5.7f), 0.5f * s, 0.65f * s, 0, FS_INK, 0);
    if (kind == DK_QUACK) wd_line(DX(1.5f, -7.0f), DY(1.5f, -7.0f), DX(3.5f, -6.1f), DY(3.5f, -6.1f), 0.55f * s, FS_INK);
    if (kind == DK_WORTH) { wd_tri(DX(2.2f, -3.2f), DY(2.2f, -3.2f), DX(0.9f, -4.1f), DY(0.9f, -4.1f), DX(0.9f, -2.3f), DY(0.9f, -2.3f), PAL_PAINT(PAINT_CHERRY, 1)); wd_tri(DX(2.2f, -3.2f), DY(2.2f, -3.2f), DX(3.5f, -4.1f), DY(3.5f, -4.1f), DX(3.5f, -2.3f), DY(3.5f, -2.3f), PAL_PAINT(PAINT_CHERRY, 1)); }
    wd_blob_ol(DX(1.9f, -8.0f), DY(1.9f, -8.0f), 0.9f * s, 0.9f * s, 0, 0, PAL_PAINT(PAINT_HONEY, 0), WB_OUT);      /* the ring for the hook */
    wd_blob(DX(1.9f, -8.0f), DY(1.9f, -8.0f), 0.45f * s, 0.45f * s, 0, PAL_UI_CREAM, 0);
#undef DX
#undef DY
}
static float bob(float t, float x) { return 0.35f * sinf(t * 3.1f + x * 0.8f); }
static void ring(float x, float y, float a, float s) {
    if (a <= 0 || a >= 0.85f) return;
    for (int k = 0; k < 20; k++) { float u = k * 0.31416f, v = u + 0.31416f, rx = (1 + 6 * a) * s, ry = (0.3f + 1.5f * a) * s; wd_line(x + rx * cosf(u), y + ry * sinf(u), x + rx * cosf(v), y + ry * sinf(v), 0.3f, PAL_WHITE); }
}

/* ---------------------------------------------------------------- the tub */
#define TUBX 4.0f
#define TUBY 2.0f
#define ODDX 25.0f
#define ODDY (-1.5f)
static const float ROWX[4] = { -17, -5, 6.5f, 18 };
static float odd_squash(float t) {
    float q = k_pulse(t, T_SELF, 0.22f); for (int k = 0; k < 4; k++) q += k_pulse(t, SQ[k], 0.22f);
    return 1 - 0.30f * q;
}
static void water(void) {
    wd_blob(TUBX, TUBY + 9.5f, 37, 5.5f, 0, PAL_RAMP(RAMP_PEACH, 4), 0);
    wd_blob_ol(TUBX, TUBY + 7.5f, 33, 7, 0, PAL_PAINT(PAINT_SKY, 0), FS_INK, WB_OUT); wd_rect(TUBX - 33, TUBY, 66, 7.5f, PAL_PAINT(PAINT_SKY, 0), 0);
    for (int k = -4; k <= 4; k++) { float x = k * 7.6f, e = 7 * sqrtf(1 - (x / 34) * (x / 34)); wd_line(TUBX + x * 1.02f, TUBY + e, TUBX + x, TUBY + 7.3f + e, 0.35f, PAL_PAINT(PAINT_NAVY, 2)); wd_blob(TUBX + x + 3.8f, TUBY + 4.4f + e, 1.5f, 1.5f, 0, k & 1 ? PAL_PAINT(PAINT_ROSE, 2) : PAL_WHITE, 0); }
    wd_blob_ol(TUBX, TUBY, 34, 7.6f, 0, PAL_WHITE, FS_INK, WB_OUT);
    wd_blob(TUBX, TUBY + 0.2f, 32, 6.4f, 0, PAL_PAINT(PAINT_SKY, 1), 0); wd_blob(TUBX, TUBY + 1.0f, 31, 5.4f, 0, PAL_PAINT(PAINT_SKY, 2), 0);
}
static void drips(float t, float x, float y) {                               /* what falls off the page */
    for (int k = 0; k < 3; k++) { float a = fmodf(t * 0.95f + k * 0.37f, 1.0f); if (a > 0.45f) ring(x - 1 + k * 1.6f, y, (a - 0.45f) / 0.55f, 0.8f); }
}
/* which ducks are in the water: bit k = duck k of the row */
static void tub_ducks(float t, int row, float lift, float snap) {
    float oy = ODDY + bob(t, 9) * 0.5f;
    for (int k = 0; k < 4; k++) ring(ODDX, ODDY + 0.4f, (t - SQ[k]) / 0.6f, 0.9f);
    ring(ODDX, ODDY + 0.4f, (t - T_SELF) / 0.6f, 0.9f);
    duck(ODDX, oy, 1.0f, DK_ODD, 1, odd_squash(t), 0, 0.04f * sinf(t * 2.1f));
    for (int k = 0; k < 4; k++) if (row >> k & 1) {
        float x = ROWX[k], y = TUBY + 4.2f - (k & 1) * 0.6f + bob(t, x), up = k == 0 ? lift : 0;
        if (up < 0.05f) wd_blob(x, y - 0.1f, 4.3f, 1.0f, 0, PAL_PAINT(PAINT_SKY, 1), 0);
        duck(x + (k == 1 ? -2.0f * snap : 0), y - 6.5f * up, 1.05f, k == 0 ? DK_WORTH : k == 1 ? DK_QUACK : DK_PLAIN, -1, 1, k == 1 ? snap : 0, k == 0 ? 0.13f * up * sinf(t * 5) : k == 1 ? -0.22f * snap : 0);
        if (up < 0.05f) wd_line(x - 3.6f, y + 0.5f, x + 3.6f, y + 0.5f, 0.35f, PAL_WHITE);
    }
}
static void stage(float t, int label) {
    fs_fair(t, -8, FS_WALL);
    fs_stall(4, 80, -43, PAL_PAINT(PAINT_SKY, 1), label ? "HOOK-A-DUCK" : NULL, label);
    fs_prizes(-32, 40, -38, 11, t);
}
/* ---------------------------------------------------------------- the hook pole: one length, sliding through her paw */
#define POLE 37.0f
static void pole(float tx, float ty) {
    float hx = rig_hand_x[1], hy = rig_hand_y[1], dx = hx - tx, dy = hy - ty, L = sqrtf(dx * dx + dy * dy) + 1e-3f; dx /= L; dy /= L;
    wd_line(tx, ty, tx + dx * POLE, ty + dy * POLE, 1.1f, FS_INK); wd_line(tx, ty, tx + dx * POLE, ty + dy * POLE, 0.7f, PAL_PAINT(PAINT_CARAMEL, 1));
    wd_line(tx, ty, tx - 0.4f, ty + 1.6f, 0.6f, PAL_GRAY_D); wd_line(tx - 0.4f, ty + 1.6f, tx + 1.0f, ty + 1.9f, 0.6f, PAL_GRAY_D);
    rig_grip(1, atan2f(-dy, -dx), 0.8f);
}
static float duckworth_up(float t) { return fa_beat(t, T1 - 0.10f, T1 + 0.22f, T1 + 0.78f, T1 + 1.0f); }
static float quack_snap(float t) { return k_pulse(t, T_SNAP - 0.10f, 0.30f); }
/* where the hook is: on Duckworth's ring, a careful way over Quackers, then along the row to the one at the back */
static void hook(float t, float *x, float *y) {
    float a = seg(t, T2 - 0.42f, T2 - 0.05f), b = seg(t, T3 - 0.35f, T3 + 0.10f), c = seg(t, T3 + 0.30f, T3 + 0.72f), jerk = quack_snap(t);
    float ring_y = TUBY + 4.2f + bob(t, ROWX[0]) - 9.6f - 6.5f * duckworth_up(t);
    *x = lerp(ROWX[0] - 2, ROWX[1] - 3.2f, a); *x = lerp(*x, ROWX[2] - 2, b); *x = lerp(*x, ODDX - 1.5f, c);
    *y = lerp(ring_y, TUBY - 7.6f, a) - 5.0f * sinf(3.1416f * a) - 5.5f * jerk; *y = lerp(*y, TUBY - 8.0f, b); *y = lerp(*y, ODDY - 14.0f, c) - 2.4f * sinf(3.1416f * c);
    if (t > T_POP) { *x += 0.35f * sinf(t * 31) * expf(-(t - T_POP) * 0.6f); }                /* the pole trembles */
}
/* ---------------------------------------------------------------- STEAMY */
#define KX (-31.0f)
static void mouth_steamy(Pose *p, float t) {
    p->mouth = lip("a1_04_steamy_01", (int)((t - T1) * 30), 27) + lip("a1_04_steamy_02", (int)((t - T2) * 30), 45) + lip("a1_04_steamy_03", (int)((t - T3) * 30), 24) + lip("a1_04_steamy_04", (int)((t - T4) * 30), 54);
    p->mouth += fmaxf(lip("a1_04_steamy_05", (int)((t - T5) * 30), 21), fmaxf(lip("a1_04_steamy_05b", (int)((t - T5 - 0.85f) * 30), 36), lip("a1_04_steamy_05c", (int)((t - T5 - 2.25f) * 30), 26)));
}
static void keeper_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = f / 30, d1 = fa_beat(t, T1 - 0.3f, T1 + 0.1f, T2 - 0.45f, T2 - 0.1f), d2 = fa_beat(t, T2 - 0.35f, T2, T3 - 0.4f, T3 - 0.1f), d3 = seg(t, T3 - 0.3f, T3 + 0.1f);
    float show = fa_beat(t, T1 + 0.35f, T1 + 0.6f, T1 + 1.0f, T1 + 1.3f) + fa_beat(t, T2 + 0.35f, T2 + 0.55f, T2 + 0.85f, T2 + 0.98f);      /* a look at Sunny: isn't he lovely? */
    float see = seg(t, T3 + 0.35f, T3 + 0.62f), flinch = k_pulse(t, T_SNAP, 0.4f), hx, hy; hook(t, &hx, &hy);
    pose_rest(p, KX, 5); p->plant = 1; act_idle(p, f, 37, 0.15f); p->turn = 0.40f + 0.16f * d3 + 0.10f * see;
    act_focus(p, 0.40f + 0.12f * d2 + 0.22f * d3 + 0.20f * show, 0.42f + 0.2f * d2 + 0.35f * d3 + 0.35f * show, 0.62f * d1 * (1 - show) + 0.62f * d2 * (1 - show) + 0.42f * d3 - 0.05f, 1);
    p->lean = 0.05f * d1 + 0.05f * d2 + 0.12f * d3; p->head_tilt = -0.09f * d1 * (1 - d2) - 0.10f * show + 0.12f * see; p->head_dy = 0.5f * see - 0.8f * flinch; p->lift += 0.8f * flinch;
    p->eyes = flinch > 0.3f ? EY_SQUINT : EY_DOT; p->browL = p->browR = 0.30f * show + 0.20f * d1; p->browL += 0.35f * see; p->browR -= 0.10f * see; p->blush = 0.5f * (d1 + d2) * (1 - see);
    mouth_steamy(p, t); p->mshape = p->mouth > 0.05f ? MO_OPEN : see > 0.5f ? MO_FLAT : MO_SMILE; p->smile = 0.6f - 0.6f * see;
    p->pawR = PW_HOLD; p->armR = 0.88f; p->elbR = -0.55f; rig_contact(p, 1, KX + 7.6f + 0.10f * (hx + 17), 5 - 10.5f + 0.18f * (hy + 8), 1, -1);
    p->armL = 0.4f; p->pawL = PW_PALM; rig_contact(p, 0, KX + 0.5f, 5 - 10.8f, 0.9f * (1 - 0.6f * see), 1);              /* a paw on her heart */
}
static void steamy_at_tub(float t) {
    Skin c = sk_steamy(); c.s = 1.05f; rig_shadow = PAL_RAMP(RAMP_PEACH, 4); rig_play(&c, keeper_pose, NULL, t * 30, NULL);
    float hx, hy; hook(t, &hx, &hy); pole(hx, hy);
}
/* ---------------------------------------------------------------- SUNNY, about a page */
#define SX 47.0f
static void sunny_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = f / 30;
    pose_rest(p, SX, 13); if (t < T1) act_walk_to(p, f, 0, T1 * 30, SX + 25, SX, 4); else { p->plant = 1; act_idle(p, f, 81, 0.12f); }
    float d1 = fa_beat(t, T1 + 0.05f, T1 + 0.35f, T1 + 0.95f, T1 + 1.25f), d2 = fa_beat(t, T2 + 0.05f, T2 + 0.35f, T_SNAP + 0.55f, T_SNAP + 0.85f), d3 = seg(t, T3 + 0.45f, T3 + 0.75f), snap = k_pulse(t, T_SNAP, 0.45f);
    float offer = fa_beat(t, T1 + 1.15f, T1 + 1.32f, T2 + 0.05f, T2 + 0.25f);                                    /* the page, a little higher, again */
    p->turn = -0.50f; act_focus(p, -0.62f + 0.24f * d3, -0.75f + 0.10f * d2 + 0.35f * d3, -0.05f + 0.55f * d1 + 0.55f * d2 + 0.50f * d3, 1);
    p->head_tilt = 0.05f * d1 + 0.09f * d3; p->ears = 1 + 0.14f * snap + 0.08f * d3; p->head_dy = -0.6f * snap;
    p->eyes = EY_DOT; p->mshape = MO_FLAT; p->browL = p->browR = 0.18f * offer + 0.22f * snap + 0.18f * d3; p->blink = fmaxf(p->blink, k_blinks(f, 42));
    p->armR = 0.43f; p->elbR = -0.14f; p->pawR = PW_HOLD; p->armL = 0.9f; p->pawL = PW_HOLD;
    rig_contact(p, 0, p->x - 10.6f, p->y - 14.0f - 2.6f * offer - 0.8f * d3 + 0.35f * sinf(t * 2.2f), 1, 1);
}
static void sunny(float t, void (*pose)(float, Pose *, void *), float s, float ground) {
    Skin u = sk_sunny(); u.s = s; rig_shadow = PAL_RAMP(RAMP_PEACH, 4); rig_play(&u, pose, NULL, t * 30, NULL); fa_case(u.s);
    sp_ticket(rig_hand_x[1] + 2.4f, rig_hand_y[1] + 1.6f, 0.68f, 0.12f, 1); rig_grip(1, 0, 0.8f * u.s);
    sp_page_one(rig_hand_x[0], rig_hand_y[0], 0.86f * s / 0.9f, -0.08f + 0.04f * sinf(t * 2.3f), 0.42f + 0.08f * sinf(t * 2.9f), t, ground - rig_hand_y[0]); rig_grip(0, 0, 0.7f);
}
/* ================================================================== the shots */
SHOT(a_fair, {
    float u = k_ease(ta, 0, T1); wd_cam(lerp(-2, 10, u), lerp(-24, -21, u), 1.5f); rig_lod = 0;
    stage(ta, 1); water(); drips(ta, SX - 13, TUBY + 2.5f); tub_ducks(ta, 15, duckworth_up(ta), 0); steamy_at_tub(ta); sunny(ta, sunny_pose, 0.9f, TUBY + 2.5f); rig_lod = -1;
})
SHOT(b_ducks, {
    wd_cam(9 + 1.5f * seg(ta, T3, T3 + 0.7f), -10.5f, 2.3f); stage(ta, 0); water(); drips(ta, SX - 12, TUBY + 2.5f);
    tub_ducks(ta, 15, duckworth_up(ta), quack_snap(ta)); steamy_at_tub(ta); sunny(ta, sunny_pose, 0.9f, TUBY + 2.5f);
    if (ta >= T_SNAP && ta < T_SNAP + 0.3f) tk_text_outline((int)wd_sx(ROWX[1]) - 14, (int)wd_sy(-16), "clack!", PAL_WHITE, PAL_PAINT(PAINT_TANGERINE, 0), 1);
    fa_caption("This is Duckworth!", ta, T1, 1.0f); fa_caption("That's Quackers. He bites.", ta, T2, 1.6f); fa_caption("And that's...", ta, T3, 0.9f);
})
/* the pop: the one at the back. Beyond it the lanterns stop, and there is the Wall */
static void to_the_wall(float t) {
    static const uint8_t c[] = { PAL_PAINT(PAINT_LAVENDER, 1), PAL_PAINT(PAINT_LAVENDER, 2), PAL_RAMP(RAMP_PASTEL_PINK, 6) };
    tk_vgrad(0, 0, TW, TH, c, 3);
    fs_wall(-60, 120, -6, 13, 1); wd_rect(-60, -7.5f, 180, 2, FS_STONE(2), 0);
    wd_quad(-100, -6, 160, -6, 200, 60, -140, 60, PAL_RAMP(RAMP_PEACH, 6), 0); wd_quad(16, -6, 44, -6, 90, 60, -20, 60, PAL_RAMP(RAMP_PEACH, 5), 0);
    for (int k = 0; k < 4; k++) wd_line(-100, -6 + k * k * 1.0f, 160, -6 + k * k * 1.0f, 0.2f, PAL_RAMP(RAMP_PEACH, 4));
    fs_booth(7, -2, 0.85f, 3); fs_booth(47, -2, 0.85f, 0);
    fs_string(-4, -21, 15, -18.5f, 1.2f, 4, 0.9f, t, 2, 1); fs_string(39, -18.5f, 58, -21, 1.2f, 4, 0.9f, t, 5, 1);         /* the lanterns stop here */
}
SHOT(c_wall, {
    float a = (ta - T_POP) * 30; float push = k_ease(a, 0, 4);
    wd_cam(lerp(20, 25.5f, push), lerp(-6, -7.5f, push), lerp(3.4f, 5.6f, push) + wd_spring(a, 4, 0.22f, 0.9f, 0.25f)); to_the_wall(ta);
    if (a < 6) for (int k = 0; k < 14; k++) { float r = k * 0.4488f + 0.2f; float q = 17 + a * 1.6f; wd_line(25.5f + cosf(r) * q, -7 + sinf(r) * q * 0.7f, 25.5f + cosf(r) * (q + 9), -7 + sinf(r) * (q + 9) * 0.7f, 0.5f, PAL_WHITE); }
    water(); tub_ducks(ta, 14, 0, 0);
})
/* she does not know that one, and she knows all of them */
static void huh_pose(float f, Pose *p, void *ctx) {
    float t = f / 30; keeper_pose(f, p, ctx); float back = seg(t, T_HUH + 0.55f, T_HUH + 0.85f), lean = seg(t, T_HUH, T_HUH + 0.5f);
    p->lean = 0.16f - 0.13f * back + 0.03f * lean; p->head_tilt = 0.17f - 0.08f * back; p->scowl = 0.10f; p->browL = 0.65f; p->browR = 0.10f + 0.35f * back; p->eyes = EY_DOT; p->pupil = -0.25f; p->blink = k_pulse(f, (T_HUH + 0.50f) * 30, 4);
    p->head_dy = 0.4f + 0.10f * sinf(t * 23) * back;                                      /* a little wobble of alarm */
}
SHOT(d_huh, {
    wd_cam(-19, -14.5f, 4.0f + 0.25f * seg(ta, T_HUH, T_LEAN)); stage(ta, 0); water(); tub_ducks(ta, 15, 0, 0); rig_lod = 2;
    Skin c = sk_steamy(); c.s = 1.05f; rig_shadow = PAL_RAMP(RAMP_PEACH, 4); rig_play(&c, huh_pose, NULL, ta * 30, NULL);
    float hx; float hy; hook(ta, &hx, &hy); pole(hx, hy); rig_lod = -1;
    fa_caption("...Huh. I don't know that one.", ta, 0, 7.45f);
})
/* both of them, looking at it. It squeaks. She squeezes Duckworth at it. It answers */
static float heard(float t) { float q = k_pulse(t, T_SELF, 0.5f); for (int k = 0; k < 4; k++) q = fmaxf(q, k_pulse(t, SQ[k], k == 3 ? 0.6f : 0.36f)); return q; }
static float squeeze(float t) { return k_pulse(t, T_SQZ, 0.24f); }
static void lean_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = f / 30, hear = heard(t), hold = seg(t, T_SQZ - 0.28f, T_SQZ - 0.02f), sq = squeeze(t), last = seg(t, SQ[3], SQ[3] + 0.15f);
    pose_rest(p, -20, 6); p->plant = 1; p->turn = 0.52f; p->lean = 0.15f - 0.11f * hear - 0.08f * last; p->head_dy = 0.5f - 1.0f * hear; p->sq *= 1 + 0.03f * hear;
    act_focus(p, 0.62f, 0.85f, 0.28f, 1); p->head_tilt = 0.10f - 0.06f * hear;
    p->eyes = hear > 0.45f ? EY_WIDE : EY_DOT; p->browL = 0.45f + 0.2f * hear; p->browR = 0.25f + 0.2f * hear; p->mshape = MO_FLAT; p->smile = -0.2f; p->mouth = 0; p->blink = fmaxf(k_pulse(f, 8.78f * 30, 4), k_pulse(f, 10.62f * 30, 4));
    p->pawL = p->pawR = PW_HOLD; p->armR = 0.9f; p->armL = 0.8f;
    float x = lerp(-13.5f, -9.0f, hold), y = -6.0f - 2.0f * hold; rig_contact(p, 1, x + 2.4f - 0.9f * sq, y, 1, -1); rig_contact(p, 0, x - 2.4f + 0.9f * sq, y + 0.6f, 1, 1);
}
static void watch_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = f / 30, hear = heard(t), sq = k_pulse(t, T_SQZ, 0.4f), last = seg(t, SQ[3] + 0.05f, SQ[3] + 0.25f);
    pose_rest(p, 45, 13); p->plant = 1; p->turn = -0.50f; p->lean = -0.10f + 0.06f * hear; act_focus(p, -0.62f, -0.72f - 0.2f * sq, 0.42f - 0.35f * sq, 1);
    p->head_tilt = -0.06f - 0.05f * last; p->head_dy = 0.4f - 0.9f * hear; p->ears = 1 + 0.16f * hear; p->browL = p->browR = 0.15f + 0.25f * hear; p->mshape = MO_FLAT; p->eyes = EY_DOT; p->blink = fmaxf(k_pulse(f, 8.70f * 30, 4), k_pulse(f, 10.5f * 30, 4));
    p->armR = 0.43f; p->elbR = -0.14f; p->pawR = PW_HOLD; p->armL = 0.7f; p->pawL = PW_HOLD; rig_contact(p, 0, p->x - 9.6f, p->y - 10.6f, 1, 1);
}
static void squeak_word(float t, float t0, float x, float y, int last) {
    if (t < t0 || t >= t0 + 0.34f) return;
    int w = tk_text_w("squeak", 1), X = (int)wd_sx(x) - w / 2, Y = (int)wd_sy(y) - (int)((t - t0) * 12);
    tk_text_outline(X, Y, last ? "...squeak" : "squeak", PAL_WHITE, PAL_PAINT(PAINT_HONEY, 0), 1);
    for (int k = -1; k <= 1; k += 2) for (int q = 0; q < 2; q++) wd_line(x + k * (4.2f + q), y + 5 + q * 2.5f, x + k * (6.2f + q), y + 4 + q * 3.2f, 0.4f, PAL_WHITE);
}
SHOT(e_squeak, {
    wd_cam(13, -9.5f, 2.6f); rig_lod = 1; stage(ta, 0); water(); drips(ta, SX - 12, TUBY + 2.5f); tub_ducks(ta, 14, 0, 0);
    Skin c = sk_steamy(); c.s = 1.05f; rig_shadow = PAL_RAMP(RAMP_PEACH, 4); rig_play(&c, lean_pose, NULL, ta * 30, NULL);
    float dx = (rig_hand_x[0] + rig_hand_x[1]) * 0.5f; float dy = (rig_hand_y[0] + rig_hand_y[1]) * 0.5f;
    duck(dx, dy + 2.2f, 1.05f, DK_WORTH, 1, 1 - 0.32f * squeeze(ta), 0.7f * squeeze(ta), 0); rig_grip(0, 0, 0.7f); rig_grip(1, 0, 0.7f);
    sunny(ta, watch_pose, 0.9f, TUBY + 2.5f); rig_lod = -1;
    squeak_word(ta, T_SELF, ODDX, -18, 0); squeak_word(ta, T_SQZ, dx + 6, -20, 0); for (int k = 0; k < 4; k++) squeak_word(ta, SQ[k], ODDX, -18, k == 3);
})
/* she turns her back on it */
#define DWX (-13.2f)
#define DWY 7.0f
#define FRONT 5.0f            /* she has stepped round to this side: the tub is behind her, and nearer */
static float sunk(float t) { return 0.12f * seg(t, 12.0f, 12.5f) + 0.88f * seg(t, 12.3f, T_BLUB + 0.05f); }
static void way_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = f / 30, turn = seg(t, T_TURN, T_TURN + 0.26f), read = fa_beat(t, 11.52f, 11.78f, T5 + 0.02f, T5 + 0.26f), fond = fa_beat(t, 12.75f, 13.05f, 13.65f, 13.95f), pt = seg(t, T_POINT, T_POINT + 0.3f), bite = seg(t, T_BITE, T_BITE + 0.07f);
    pose_rest(p, 1, 22); p->plant = 1; act_idle(p, f, 37, 0.12f); p->turn = lerp(-0.45f, 0.42f, turn); p->sq += wd_spring(f, (T_TURN + 0.26f) * 30, 0.05f, 0.7f, 0.2f);
    act_focus(p, lerp(-0.6f, 0.45f, turn) + 0.25f * pt * (1 - bite), lerp(-0.8f, 0.62f, turn) + 0.30f * pt - 0.25f * fond, 0.10f + 0.22f * read - 0.55f * fond - 0.05f * pt, 1);
    p->head_tilt = 0.62f * read + 0.09f * fond - 0.05f * pt + 0.10f * bite; p->lean = 0.12f * read + 0.07f * pt; p->head_dy = -0.4f * pt + 0.9f * bite;
    p->eyes = bite > 0.5f ? EY_SQUINT : EY_DOT; p->lid = 0.35f * fond; p->browL = p->browR = 0.42f * turn - 0.2f * read; p->blush = 0.4f; p->blink = fmaxf(k_pulse(f, T_TURN * 30, 5), k_pulse(f, 13.98f * 30, 4));
    mouth_steamy(p, t); p->mshape = bite > 0.5f ? MO_SMILE : p->mouth > 0.05f ? MO_OPEN : MO_SMILE; p->smile = 0.75f * turn;
    p->pawR = PW_HOLD; p->armR = 1.0f; float shake = bite * 0.6f * sinf(t * 48) * expf(-(t - T_BITE) * 3.0f);
    rig_contact(p, 1, lerp(8.6f, 15.2f, pt) + shake, lerp(12.5f, 3.0f, pt) + shake * 0.6f, 1, -1);                     /* Quackers, at arm's length */
    p->armL = 0.8f; p->pawL = PW_MITT; rig_contact(p, 0, DWX + 0.6f, DWY + FRONT - 7.6f + 5.2f * sunk(t), 1, 1);            /* and behind her back... */
}
static void told_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = f / 30, show = fa_beat(t, T_TURN + 0.05f, T_TURN + 0.3f, 13.9f, 14.3f), blub = fa_beat(t, T_BLUB + 0.02f, T_BLUB + 0.14f, T_BLUB + 0.42f, T_BLUB + 0.55f), way = seg(t, T_POINT + 0.28f, T_POINT + 0.6f) * (1 - blub), bite = k_pulse(t, T_BITE, 0.5f);
    pose_rest(p, 42, 23); p->plant = 1; act_idle(p, f, 81, 0.12f); p->turn = -0.45f + 0.30f * way; p->lean = 0.05f * bite;
    act_focus(p, -0.55f - 0.10f * blub + 0.85f * way - 0.35f * bite, -0.70f - 0.30f * blub + 1.35f * way - 0.9f * bite, -0.05f + 0.55f * blub - 0.05f * way + 0.15f * bite, 1);
    p->ears = 1 + 0.10f * blub + 0.16f * bite; p->head_dy = -0.8f * bite; p->head_tilt = -0.06f * blub + 0.05f * way; p->mshape = MO_FLAT; p->eyes = EY_DOT; p->browL = p->browR = 0.15f * show + 0.25f * blub + 0.3f * bite; p->blink = fmaxf(k_pulse(f, 12.9f * 30, 4), k_pulse(f, (T_BLUB + 0.5f) * 30, 4));
    p->armR = 0.43f; p->elbR = -0.14f; p->pawR = PW_HOLD; p->armL = 0.8f; p->pawL = PW_HOLD; rig_contact(p, 0, p->x - lerp(8.4f, 9.6f, show), p->y - lerp(9.0f, 13.6f, show), 1, 1);
}
SHOT(f_way, {
    wd_cam(14, 1.5f, 2.45f); rig_lod = 1; stage(ta, 0); wd_cy -= FRONT; water(); tub_ducks(ta, 4, 0, 0);
    float s = sunk(ta); float blub = ta - T_BLUB;
    wd_blob(DWX, DWY + 0.3f, 4.6f, 1.2f, 0, PAL_PAINT(PAINT_SKY, 1), 0);
    if (s < 0.97f) { sp_save(); duck(DWX, DWY + bob(ta, 3) * (1 - s) + 9.2f * s, 1.12f, DK_WORTH, -1, 1, 0, 0); sp_only((int)wd_sx(DWX - 9), 0, (int)(18 * wd_z), (int)wd_sy(DWY + 0.7f)); }
    wd_line(DWX - 4, DWY + 0.6f, DWX + 4, DWY + 0.6f, 0.4f, PAL_WHITE);
    if (blub > 0) { ring(DWX, DWY + 0.6f, blub / 0.7f, 1.0f); ring(DWX, DWY + 0.6f, (blub - 0.25f) / 0.7f, 0.8f); }
    wd_cy += FRONT;
    Skin c = sk_steamy(); c.s = 1.05f; rig_shadow = PAL_RAMP(RAMP_PEACH, 4); rig_play(&c, way_pose, NULL, ta * 30, NULL);
    if (blub > 0) { for (int k = 0; k < 4; k++) { float a = blub - k * 0.13f; if (a > 0 && a < 0.5f) wd_blob_ol(DWX - 4.5f + k * 1.7f, DWY + FRONT - 0.5f - a * 7, 0.9f - 0.1f * k, 0.9f - 0.1f * k, 0, PAL_PAINT(PAINT_SKY, 2), PAL_WHITE, WB_OUT); } }
    float bt = seg(ta, T_BITE - 0.10f, T_BITE);                             /* he turns round in her paw, and shuts his bill on it */
    float qx = rig_hand_x[1]; float qy = rig_hand_y[1];
    duck(qx + 1.0f - 0.4f * bt, qy + 0.6f, 1.05f, DK_QUACK, bt > 0.5f ? -1 : 1, 1, bt > 0.05f && ta < T_BITE + 0.03f ? 1 : 0, bt > 0.5f ? -0.35f : 0); rig_grip(1, 0, 0.9f);
    sunny(ta, told_pose, 0.92f, 24); rig_lod = -1;
    if (blub > 0 && blub < 0.45f) tk_text_outline((int)wd_sx(DWX) - 34, (int)wd_sy(DWY + FRONT - 9), "blub", PAL_WHITE, PAL_PAINT(PAINT_SKY, 0), 1);
    if (ta >= T_BITE && ta < T_BITE + 0.35f) tk_text_outline((int)wd_sx(qx) - 12, (int)wd_sy(qy - 15), "clack!", PAL_WHITE, PAL_PAINT(PAINT_TANGERINE, 0), 1);
    fa_caption("The Mayor's! He loses it every Midsummer. Try the comedian.", ta, T5, 3.2f);
})
void tk_music(void) {
    hahaland_bed(0, 16, 0.08f, 0, 0);
    for (int k = 0; k < 5; k++) tk_slide(0.1 + k * 0.5, 0.3, 62 + k * 2, 66 + k * 2, TKV_TRI, 0.02f);                 /* happy walla */
    for (int k = 0; k < 4; k++) tk_note((k * 8 + 7) / 30.0, 0.03, 48, TKV_NOISE, 0.06f);                              /* Sunny walks up */
    for (int k = 0; k < 15; k++) if (k * 1.053 + 0.6 < 11.2) tk_note(0.6 + k * 1.053, 0.04, 92 - (k % 3) * 3, TKV_SINE, 0.05f);     /* it drips into the tub */
    babble_line(T1, 0.9f, 70, 0.2f); babble_line(T2, 1.5f, 70, 0.2f); babble_line(T3, 0.8f, 70, 0.2f);
    tk_slide(T1 - 0.05, 0.12, 70, 82, TKV_SINE, 0.06f); tk_note(T1 + 0.95, 0.10, 58, TKV_NOISE, 0.05f);              /* Duckworth goes up, and down */
    tk_note(T_SNAP, 0.03, 86, TKV_SQ12, 0.22f); tk_note(T_SNAP + 0.03, 0.03, 74, TKV_NOISE, 0.14f);                  /* clack */
    tk_note(T_POP, 0.05, 90, TKV_SQ12, 0.2f); tk_slide(T_POP, 0.14, 50, 38, TKV_TRI, 0.18f);
    babble_line(T4, 1.8f, 66, 0.2f);
    tk_slide(T_SELF, 0.12, 88, 92, TKV_SQ25, 0.2f); tk_slide(T_SQZ, 0.12, 84, 88, TKV_SQ25, 0.2f);
    for (int i = 0; i < 4; i++) tk_slide(SQ[i], 0.12, 88, 92, TKV_SQ25, 0.2f);
    babble_line(T5, 0.7f, 72, 0.2f); babble_line(T5 + 0.85, 1.2f, 70, 0.2f); babble_line(T5 + 2.25, 0.85f, 71, 0.2f);
    tk_slide(T_BLUB, 0.3, 60, 48, TKV_SINE, 0.15f); tk_slide(T_BLUB + 0.45, 0.2, 58, 50, TKV_SINE, 0.07f);           /* blub */
    tk_note(T_BITE, 0.03, 86, TKV_SQ12, 0.22f); tk_note(T_BITE + 0.03, 0.03, 74, TKV_NOISE, 0.14f);
}

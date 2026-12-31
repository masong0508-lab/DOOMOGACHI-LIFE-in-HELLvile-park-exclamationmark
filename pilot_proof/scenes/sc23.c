/* sc23.c - SC23 (1-10) THE FUN FAIR, A STRING OF LANTERNS - NIGHT (19:40), 32 s.
 * Pip, the whole Junior Festival Patrol, ties Sunny's "1" to a lantern: LOST PROPERTY. Only somebody who has
 * been counted can have it. "When do the fireworks start?" The Mayor sweeps past, clipboard first, freezes with
 * one foot in the air, and it's nothing, nothing at nine. Pip isn't worried: Patrol brought one. He comes back,
 * backwards, at exactly the speed he left, and takes it. Pip's paw stays open.
 * The night fair is night_set.h; the sparkler and Mr. Flops are in story_props.h. All the voices are scratch. */
#include "fair_acting.h"
#include "night_set.h"
#include "mayor.h"
#define SHOTS(X) X(a_tie, 1.5) X(b_found, 4.4) X(c_counted, 3.6) X(d_patrol, 3.5) X(e_pass, 7.6) X(f_card, 1.0) X(g_one, 2.6) X(h_back, 2.6667) X(i_open, 1.5) X(j_baby, 2.6) X(k_flop, 1.0333)
#include "scene_tl.h"

/* the marks, in seconds of the scene */
static const float T_TUG = 0.22f, T_TUG2 = 0.55f, T_KNOT = 0.92f, T_HOP = 2.30f, T_LAND = 2.70f, T_LOST = 2.95f, T_OWNER = 4.55f;
static const float T_PAW = 5.95f, T_CRAY = 6.43f, T_NO = 7.85f, T_TUCK = 8.40f, T_RULES = 8.72f, T_SAL = 9.62f, T_FSAL = 9.98f, T_WHOLE = 10.35f, T_AND = 11.80f;
static const float T_WHEN = 13.40f, T_FZ = 17.50f, T_THAW = 17.9333f, T_NOTH = 17.95f;
static const float T_REACH = 21.75f, T_TADA = 22.17f, T_ARR = 25.22f, T_TAKE = 25.52f, T_POCK = 26.03f, T_GO = 26.30f;
static const float T_DOWN = 29.95f, T_FLOP = 31.30f;
/* the place */
#define LX (-12.0f)                      /* the lantern with the "1" */
#define NX0 (-101.0f)
#define NX1 101.0f
#define NY (-35.0f)
#define CRX (-21.0f)                     /* the crate */
#define CRY 5.0f
#define CRH 11.0f
#define PS 0.55f                         /* Pip */
#define PX (-1.0f)
#define PY 13.0f
#define SS 0.88f                         /* Sunny */
#define SX 26.0f
#define MS 0.80f                         /* the Mayor, and the lane behind them */
#define MY 9.0f
#define X_FZ (-34.0f)
#define X_TK 12.5f
#define VM 20.0f                         /* his speed, units a second; after the freeze it is twice that, there and back */
static const uint8_t SHADE = PAL_RAMP(RAMP_PEACH, 2);

static float G0;                         /* when this shot began: a pose holds still before its own cut, so nothing swings across one */
#define CUT G0 = ta - f / 30.0f;
static float tm(float f) { return fmaxf(f / 30, G0); }
static float bump(float t, float a, float len) { return k_pulse(t, a, len); }

/* ================================================================ who talks when */
typedef struct Line { float at, len; } Line;
static float talk(const Line *L, int n, float t) { float m = 0; for (int k = 0; k < n; k++) if (t >= L[k].at && t < L[k].at + L[k].len) m = lip("sc23_scratch", (int)((t - L[k].at) * 30), (int)(L[k].len * 30)); return m; }
static const Line PL[] = { { 1.35f, 1.15f }, { 2.95f, 1.45f }, { 4.55f, 1.25f }, { 6.65f, 1.0f }, { 8.72f, 0.65f }, { 10.35f, 1.1f }, { 11.80f, 0.75f }, { 13.40f, 1.3f }, { 22.35f, 0.75f }, { 23.25f, 0.8f }, { 27.28f, 0.98f }, { 28.45f, 0.82f }, { 29.42f, 1.0f } };
static const Line ML[] = { { 15.0f, 1.45f }, { 16.62f, 0.88f }, { 17.95f, 0.6f }, { 18.68f, 0.8f }, { 19.62f, 0.95f }, { 25.28f, 0.34f }, { 25.72f, 0.95f } };
static float pip_talk(float t) { return talk(PL, 13, t); }
static float mayor_talk(float t) { return talk(ML, 7, t); }
static void words(float t) {
    static const struct { const char *s; float at, len; } W[] = {
        { "Found your number one!", 1.35f, 1.4f }, { "Lost stuff goes on a lantern,", 2.95f, 1.55f }, { "so the owner can find it.", 4.55f, 1.35f }, { "Are you counted yet?", 6.65f, 1.2f }, { "Patrol rules.", 8.72f, 0.78f },
        { "I'm the whole patrol.", 10.35f, 1.35f }, { "And Mr. Flops!", 11.80f, 1.2f }, { "When do the fireworks start?", 13.40f, 1.45f }, { "Ooh, at nine o'clock", 15.0f, 1.55f }, { "there's a lovely...", 16.62f, 1.25f },
        { "...nothing!", 17.95f, 0.68f }, { "Nothing at nine!", 18.68f, 0.9f }, { "A lovely big nothing!", 19.62f, 0.98f }, { "For nine o'clock.", 22.35f, 0.85f }, { "Patrol brought one.", 23.25f, 0.95f },
        { "Lovely!", 25.28f, 0.42f }, { "I'll keep that safe.", 25.72f, 1.14f }, { "I saw fireworks once.", 27.28f, 1.07f }, { "But I was a baby,", 28.45f, 0.92f }, { "so it doesn't count.", 29.42f, 1.5f } };
    for (int k = 0; k < (int)(sizeof W / sizeof W[0]); k++) if (W[k].at >= G0 - 1.0f) fa_caption(W[k].s, t, W[k].at, W[k].len);
}

/* ================================================================ the string, the crate */
static float wire_y(float x) { float u = (x - NX0) / (NX1 - NX0); return NY + 4 * 2.2f * u * (1 - u); }
static float tied(float t) { return 0.36f * k_back(t, T_TUG, T_TUG + 0.13f, 1.6f) + 0.34f * k_back(t, T_TUG2, T_TUG2 + 0.13f, 1.6f) + 0.30f * k_back(t, T_KNOT, T_KNOT + 0.12f, 2.2f); }
static float swing(float t) { float f = t * 30; return k_spring(f, T_TUG * 30, 0.10f, 0.42f, 0.10f) - k_spring(f, T_TUG2 * 30, 0.10f, 0.42f, 0.10f) + k_spring(f, T_KNOT * 30, 0.26f, 0.38f, 0.055f) + k_spring(f, 5.94f * 30, 0.07f, 0.3f, 0.05f) - k_spring(f, 18.2f * 30, 0.30f, 0.33f, 0.045f) + k_spring(f, 24.6f * 30, 0.22f, 0.33f, 0.05f); }
static void crate(void) {
    const uint8_t w = PAL_PAINT(PAINT_CARAMEL, 1), l = PAL_PAINT(PAINT_CARAMEL, 2), d = PAL_PAINT(PAINT_CARAMEL, 0); const float x0 = CRX - 7, y0 = CRY - CRH;
    wd_blob(CRX + 0.6f, CRY + 0.4f, 8.6f, 1.5f, 0, SHADE, 0);
    wd_quad(x0 + 0.9f, y0 - 2.4f, x0 + 13.1f, y0 - 2.4f, x0 + 14, y0, x0, y0, l, FS_INK); for (int k = 1; k < 4; k++) wd_line(x0 + 0.9f + k * 3.05f, y0 - 2.2f, x0 + k * 3.5f, y0 - 0.1f, 0.2f, w);
    wd_rect(x0, y0, 14, CRH, w, FS_INK); for (int k = 1; k < 3; k++) wd_rect(x0 + 0.4f, y0 + k * 3.67f - 0.2f, 13.2f, 0.45f, d, 0); wd_rect(x0 + 0.4f, y0 + 0.4f, 13.2f, 0.5f, l, 0);
    for (int q = 0; q < 2; q++) { wd_rect(x0 + (q ? 11.7f : 0.3f), y0 + 0.4f, 2.0f, CRH - 0.7f, l, d); for (int e = 0; e < 3; e++) wd_blob(x0 + (q ? 12.7f : 1.3f), y0 + 1.9f + e * 3.67f, 0.32f, 0.32f, 0, PAL_GRAY_D, 0); }
    for (int q = 0; q < 2; q++) { float ax = x0 + 5.2f + q * 3.6f, ay = y0 + 5.4f; wd_rect(ax - 0.4f, ay - 1.9f, 0.8f, 2.4f, PAL_PAINT(PAINT_CHERRY, 0), 0); wd_tri(ax - 1.3f, ay + 0.4f, ax + 1.3f, ay + 0.4f, ax, ay + 2.3f, PAL_PAINT(PAINT_CHERRY, 0)); }      /* THIS WAY UP. It isn't */
}
static void place(float t, float cups) {
    nf_gap_a = wd_z > 5 ? -60 : -19; nf_gap_b = wd_z > 5 ? 60 : 19;
    nf_fair(t, cups, cups > 900 ? NF_NOCUPS : 0); nf_near_string(t, NX0, NX1, NY, 2.2f, 27, 3.2f, LX);
    nf_pool(LX + 6, CRY + 5, 27, 5.0f); crate(); nf_lost(t, LX, wire_y(LX), 1, swing(t), 1, tied(t), 1);
}

/* ================================================================ PIP */
static void crayon(float x, float y, float s, float a) {                  /* (x, y) = its middle, a = where its point is */
    const float c = cosf(a) * s, d = sinf(a) * s; const uint8_t k = PAL_PAINT(PAINT_COBALT, 1);
#define CY(u, v) x + (u) * c - (v) * d, y + (u) * d + (v) * c
    wd_line(CY(-3.0f, 0), CY(2.6f, 0), 1.9f * s, FS_INK); wd_tri(CY(2.2f, -0.95f), CY(2.2f, 0.95f), CY(4.3f, 0), FS_INK); wd_line(CY(-2.7f, 0), CY(2.3f, 0), 1.2f * s, k); wd_tri(CY(2.3f, -0.6f), CY(2.3f, 0.6f), CY(3.6f, 0), PAL_PAINT(PAINT_COBALT, 0)); wd_line(CY(-1.7f, 0), CY(1.4f, 0), 1.2f * s, PAL_PAINT(PAINT_COBALT, 2));
#undef CY
}
static float held(float t) { return fa_beat(t, T_CRAY - 0.02f, T_CRAY, T_TUCK + 0.16f, T_TUCK + 0.18f); }      /* 1 = the crayon is in the paw, not behind the ear */
static void pip_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm(f), x = PX, y = PY, say = pip_talk(t);
    if (t < T_HOP) { x = -22.4f; y = CRY - CRH - 1.0f; }
    else if (t < T_LAND) { float u = (t - T_HOP) / (T_LAND - T_HOP); x = lerp(-22.4f, -12, u); y = lerp(CRY - CRH - 1.0f, PY, u) - 4 * 8.0f * u * (1 - u); }
    pose_rest(p, x, y); p->turn = 0.46f; p->armL = 0.94f; p->elbL = -1.12f; p->pawL = PW_HOLD; p->flops_cup = 0; p->smile = 0.3f; p->mshape = MO_SMILE; p->blush = 0.3f; p->ears = 1;
    if (t < T_HOP) {
        float pull = bump(t, T_TUG - 0.03f, 0.2f) + bump(t, T_TUG2 - 0.03f, 0.2f) + 1.3f * bump(t, T_KNOT - 0.03f, 0.24f), sees = seg(t, 1.42f, 1.58f), dip = seg(t, 2.06f, 2.22f);
        p->sq = 1.07f - 0.05f * pull - 0.05f * sees - 0.14f * dip; p->lift = 1.1f * (1 - sees); p->lean = 0.10f * (1 - sees) + 0.05f * dip; p->hips = 0.6f * (1 - sees);
        act_focus(p, lerp(0.42f, 0.66f, sees), lerp(0.75f, 0.9f, sees), lerp(-0.42f, 0.35f, sees), 1); p->head_tilt = lerp(-0.10f, 0.04f, sees); p->head_dy = -0.5f * (1 - sees) + 0.9f * bump(t, 1.36f, 0.2f);
        p->mshape = t < 1.33f ? MO_CAT : MO_OPEN; p->eyes = sees > 0.5f ? EY_SPARKLE : EY_DOT; p->lid = 0.10f * (1 - sees); p->browL = p->browR = 0.35f * sees; p->ears = 0.94f + 0.12f * sees; p->flops_cup = 1; p->armR = 2.7f - 1.5f * seg(t, 1.5f, 1.75f); p->elbR = -0.2f; p->pawR = sees > 0.5f ? PW_SPREAD : PW_MITT;
        p->mouth = say; if (t > 1.33f) p->smile = 0.8f; p->blink = k_blinks(f, 4) * (1 - sees); return;
    }
    if (t < T_LAND) { float u = (t - T_HOP) / (T_LAND - T_HOP); p->sq = 1.10f - 0.04f * u; p->armR = 2.0f + 0.4f * sinf(u * 3); p->pawR = PW_SPREAD; p->legL = 1.2f; p->legR = -0.8f; p->footL = p->footR = 1.0f; p->mshape = MO_OPEN; p->mouth = fmaxf(say, 0.55f); p->smile = 0.9f; p->eyes = EY_HAPPY; p->ears = 1.0f + 0.3f * u; act_focus(p, 0.6f, 0.9f, 0.4f, 1); p->step = 1; return; }
    if (t < 5.9f && G0 < 5.8f) {
        act_walk_to(p, f, 85, 99, -12, PX, 3); float land = f - T_LAND * 30, one = fa_beat(t, T_LOST + 0.02f, T_LOST + 0.16f, 4.30f, 4.48f), up = fa_beat(t, 3.62f, 3.76f, 4.12f, 4.30f), own = fa_beat(t, T_OWNER, T_OWNER + 0.16f, 5.80f, 5.95f);
        p->sq *= 1 - 0.20f * expf(-0.30f * land) * cosf(0.55f * land); p->lean += -0.04f * own;
        act_focus(p, 0.62f - 0.85f * up, 0.85f - 1.4f * up, -0.55f - 0.25f * up, 1); p->head_tilt = 0.05f * sinf(t * 6.5f) * one + 0.08f * own; p->head_dy = -0.6f + 0.55f * say; p->eyes = EY_DOT; p->browL = 0.35f; p->browR = 0.35f + 0.2f * own;
        p->flops_cup = 1; p->pawR = one > 0.4f ? PW_POINT : own > 0.4f ? PW_PALM : PW_MITT; { float g = fmaxf(one, own); rig_contact(p, 1, p->x + lerp(7.3f, 8.4f, own), PY - lerp(12.2f, 8.2f, own) - 0.5f * sinf(t * 13) * one, g, -1); p->armR += 1.3f * g; } p->mshape = MO_OPEN; p->mouth = say; p->smile = 0.65f; p->ears = 1 + 0.06f * say; p->blink = k_blinks(f, 9); if (say < 0.02f) p->mshape = MO_SMILE; act_idle(p, f, 21, 0.18f); return;
    }
    if (G0 < 9.4f) {                                                     /* strictly business */
        float get = fa_beat(t, 6.18f, T_CRAY - 0.02f, T_CRAY + 0.02f, T_CRAY + 0.10f), gate = fa_beat(t, T_CRAY, T_CRAY + 0.12f, 8.22f, T_TUCK), put = fa_beat(t, 8.22f, T_TUCK + 0.06f, T_TUCK + 0.18f, T_TUCK + 0.30f), rule = seg(t, T_TUCK + 0.22f, T_RULES), tap = bump(t, T_RULES + 0.02f, 0.2f) + bump(t, T_RULES + 0.30f, 0.2f), sorry = seg(t, T_TUCK, T_RULES);
        act_focus(p, 0.60f, 0.82f, lerp(-0.72f, -0.55f, sorry), 1); p->head_dy = -0.9f + 0.5f * say + 0.7f * tap; p->head_tilt = lerp(-0.04f, 0.13f, sorry); p->eyes = EY_DOT; p->lid = 0.22f * gate; p->browL = lerp(0.15f, 0.3f, sorry); p->browR = lerp(0.62f, 0.3f, sorry); p->scowl = -0.6f * sorry; p->ears = 1 - 0.10f * sorry; p->smile = lerp(0.05f, 0.1f, sorry);
        p->mshape = say > 0.02f ? MO_OPEN : sorry > 0.5f ? MO_FLAT : MO_CAT; p->mouth = say * 0.85f; p->lean = 0.03f * gate; p->sq = 1 + 0.03f * gate - 0.02f * tap; p->blink = fmaxf(bump(t, 7.70f, 0.13f), bump(t, 8.98f, 0.13f)); p->pawR = rule > 0.5f ? PW_POINT : PW_HOLD;
        float ear = fmaxf(get, put), wx = lerp(PX + 6.4f, PX + 5.3f, ear), wy = lerp(PY - 9.4f, PY - 12.6f, ear); wx = lerp(wx, PX + 1.9f + 0.7f * (1 - tap), rule); wy = lerp(wy, PY - 6.2f - 0.7f * (1 - tap), rule); p->flops_cup = 1; rig_contact(p, 1, wx, wy, seg(t, 6.12f, 6.28f), -1); act_idle(p, f, 21, 0.16f); return;
    }
    if (G0 < 12.9f) {                                                    /* the whole patrol */
        float sal = k_back(t, T_SAL - 0.05f, T_SAL + 0.09f, 1.3f) * (1 - seg(t, 12.72f, 12.86f)), glance = fa_beat(t, 11.52f, 11.68f, 12.36f, 12.5f), proud = seg(t, T_WHOLE - 0.1f, T_WHOLE + 0.1f) * (1 - glance);
        act_focus(p, lerp(0.42f, -0.42f, glance), lerp(0.6f, -0.85f, glance), lerp(-0.42f, 0.35f, glance), 1); p->turn = lerp(0.06f, -0.04f, glance); p->sq = 1 + 0.05f * sal + 0.02f * proud - 0.06f * bump(t, T_SAL - 0.14f, 0.12f); p->lean = -0.05f * sal; p->head_dy = -0.7f * sal + 0.5f * say; p->head_tilt = -0.05f * sal + 0.02f * proud - 0.10f * glance;
        p->browL = p->browR = 0.38f * sal; p->eyes = proud > 0.5f && t > 11.05f ? EY_HAPPY : EY_DOT; p->mshape = say > 0.02f ? MO_OPEN : MO_SMILE; p->mouth = say; p->smile = 0.75f; p->ears = 1 + 0.10f * sal; p->blush = 0.3f + 0.5f * proud; p->blink = bump(t, 9.54f, 0.12f) + bump(t, 11.50f, 0.13f);
        p->pawR = PW_PALM; rig_contact(p, 1, lerp(PX + 5.4f, PX + 5.0f, sal), lerp(PY - 5.0f, PY - 14.2f, sal), 1, -1);
        float fs = seg(t, T_FSAL - 0.12f, T_FSAL); p->armL = 1.2f; p->elbL = -0.3f; p->pawL = PW_HOLD; rig_contact(p, 0, PX - 6.8f, PY - lerp(8.4f, 8.8f, fs) - 0.8f * bump(t, T_AND + 0.05f, 0.25f), 1, 1); act_idle(p, f, 21, 0.14f); return;
    }
    if (G0 < 20.0f) {                                                    /* hopeful; then his voice, and all of him */
        float ask = seg(t, 13.02f, 13.3f) * (1 - seg(t, 14.95f, 15.15f)), turn = fa_beat(t, 15.08f, 15.35f, 18.35f, 18.8f), pass = seg(t, 18.35f, 19.4f), after = seg(t, 19.9f, 20.15f), idea = seg(t, 20.12f, 20.3f);
        float yaw = lerp(lerp(0.52f, -0.62f, turn), 0.70f, pass), gx = lerp(lerp(0.75f, -0.9f, turn), 0.95f, pass), gy = lerp(lerp(-0.85f, -0.55f, turn), -0.35f, after); if (ask > 0.4f && t > 14.2f) { yaw = 0.2f; gx = 0.3f; gy = -1; }
        act_focus(p, lerp(yaw, 0.30f, idea), lerp(gx, 0.2f, idea), gy, 1); p->turn = lerp(lerp(0.46f, -0.30f, turn), 0.40f, pass); p->head_dy = -0.9f * ask + 0.5f * say; p->head_tilt = -0.07f * ask; p->browL = p->browR = 0.4f * ask + 0.25f * turn; p->eyes = ask > 0.5f ? EY_SPARKLE : EY_DOT; p->pupil = 0.3f * ask;
        p->mshape = say > 0.02f ? MO_OPEN : t > T_NOTH && t < 20.0f ? MO_FLAT : MO_SMILE; p->mouth = say; p->smile = 0.4f; p->armR = 0.4f + 0.75f * ask; p->elbR = 1.35f * ask; p->pawR = PW_MITT; p->ears = 1 + 0.10f * bump(t, 15.0f, 0.4f) - 0.12f * seg(t, 18.0f, 18.3f) * (1 - idea); p->blink = bump(t, 17.72f, 0.13f) + bump(t, 19.96f, 0.13f) + (t < 17.4f ? k_blinks(f, 11) : 0); act_idle(p, f, 21, t > T_FZ && t < T_THAW ? 0.05f : 0.2f); return;
    }
    if (G0 < 24.0f) {                                                    /* it has all been thought of */
        float dig = fa_beat(t, 21.66f, T_REACH + 0.05f, 22.04f, 22.12f), out = k_back(t, 22.06f, T_TADA + 0.04f, 1.5f), rum = sinf(t * 44) * dig, glad = seg(t, 23.92f, 24.05f);
        act_focus(p, lerp(0.10f, 0.52f, out), lerp(0.2f, 0.8f, out), lerp(0.75f, -0.55f, out), 1); p->head_dy = 0.8f * (1 - out) - 0.6f * out + 0.5f * say; p->head_tilt = 0.10f * dig - 0.07f * out; p->mshape = say > 0.02f ? MO_OPEN : out > 0.5f ? MO_SMILE : MO_CAT; p->mouth = say; p->smile = 0.4f + 0.5f * out; p->eyes = glad > 0.5f ? EY_HAPPY : EY_DOT; p->browL = p->browR = 0.42f * out; p->sq = 1 - 0.05f * dig + 0.05f * bump(t, 22.1f, 0.3f); p->ears = 1 - 0.06f * dig + 0.1f * bump(t, 22.1f, 0.4f); p->blush = 0.3f + 0.3f * out; p->blink = bump(t, 21.62f, 0.12f) + bump(t, 23.12f, 0.12f);
        p->pawR = out > 0.3f || dig > 0.3f ? PW_HOLD : PW_MITT; p->flops_cup = 1; rig_contact(p, 1, lerp(PX + 0.8f + 0.5f * rum, PX + 6.6f, out), lerp(PY - 4.9f + 0.3f * rum, PY - 9.0f, out), 1, -1); act_idle(p, f, 21, 0.14f); return;
    }
    if (G0 < 30.9f) {                                                    /* the paw stays where it was */
        float took = seg(t, T_TAKE - 0.02f, T_TAKE + 0.06f), look = fa_beat(t, 24.72f, 24.95f, 26.35f, 26.6f), to = seg(t, 27.02f, 27.24f), away = seg(t, T_DOWN - 0.12f, T_DOWN + 0.20f), mem = fa_beat(t, 28.45f, 28.8f, 29.85f, 30.1f);
        if (G0 > 26) { took = 1; look = 0; }
        act_focus(p, lerp(0.52f, 0.60f, look), lerp(lerp(0.8f, 0.45f, took * (1 - to)), 0.85f, to), lerp(lerp(-0.55f, -0.85f, look), lerp(0.10f, -0.62f, to), G0 > 26 ? 1 : 0), 1); p->head_dy = -0.5f + 0.45f * say; p->head_tilt = -0.05f * look + 0.09f * mem; p->mshape = say > 0.02f ? MO_OPEN : t < T_TAKE ? MO_SMILE : MO_FLAT; p->mouth = say * 0.8f; p->smile = t < T_TAKE ? 0.6f : 0.12f; p->browL = p->browR = 0.32f * look + 0.22f * (1 - look); p->eyes = EY_DOT;
        p->ears = 1 - 0.10f * seg(t, T_TAKE + 0.1f, T_TAKE + 0.4f); p->blush = 0.35f; p->blink = bump(t, T_TAKE + 0.03f, 0.12f) + bump(t, 27.02f, 0.13f) + bump(t, 28.92f, 0.13f) + bump(t, 30.42f, 0.13f); p->pawR = took > 0.5f && away < 0.6f ? PW_SPREAD : away > 0.6f ? PW_MITT : PW_HOLD;
        rig_contact(p, 1, lerp(PX + 6.6f, PX - 0.8f, away), lerp(PY - 9.0f + 0.4f * took * (1 - to), PY - 4.6f, away), 1, -1); p->flops_cup = away > 0.6f; act_idle(p, f, 21, t < 27.25f && G0 > 26 ? 0.05f : 0.14f); return;
    }
    p->turn = 0.18f; act_focus(p, -0.10f, -0.2f, 0.75f, 1); p->head_dy = 0.6f; p->head_tilt = -0.05f; p->mshape = MO_SMILE; p->smile = 0.2f; p->armR = 1.0f; p->elbR = -1.1f; p->pawR = PW_HOLD; rig_contact(p, 0, PX - 2.0f, PY - 4.2f, 1, 1); rig_contact(p, 1, PX + 1.9f, PY - 4.0f, 1, -1); p->ears = 0.9f; act_idle(p, f, 21, 0.10f); p->blink = bump(t, 31.66f, 0.13f);      /* eyes open when the ear goes */
}
static Skin pip_skin(int toy) { Skin k = sk_pip(); k.s = PS; if (!toy) k.extras &= ~RX_FLOPS; return k; }
/* a paw that has to go further than the arm: the sleeve stretches. k = who's: 0 Pip, 1 Sunny; paw 1 = a mitten, 2 = open */
static void long_arm(int k, int h, float tx, float ty, float w, int paw) {
    const uint8_t fur = k ? PAL_PAINT(PAINT_BONE, 2) : PAL_WHITE, cloth = PAL_PAINT(PAINT_SKY, 1); const float s = k ? SS : PS; float x = lerp(rig_hand_x[h], tx, w), y = lerp(rig_hand_y[h], ty, w), a = atan2f(y - rig_hand_y[h], x - rig_hand_x[h]); if (w < 0.02f) return;
    wd_line(rig_hand_x[h], rig_hand_y[h], x, y, 4.2f * s, FS_INK); wd_blob_ol(rig_hand_x[h], rig_hand_y[h], 2.0f * s, 2.0f * s, 0, cloth, FS_INK, WB_OUT); wd_line(rig_hand_x[h], rig_hand_y[h], x, y, 3.2f * s, cloth); wd_blob(rig_hand_x[h], rig_hand_y[h], 1.9f * s, 1.9f * s, 0, cloth, 0);
    if (paw == 1) wd_blob_ol(x, y, 2.4f * s, 2.3f * s, 0, fur, FS_INK, WB_OUT | WB_SHADE); else if (paw == 2) sp_open_hand(x, y, 1.15f * s, a, fur);
}
static void pip(float t, int toy) {
    Skin k = pip_skin(toy); rig_shadow = t > T_HOP - 0.02f && t < T_LAND ? 0 : t < T_HOP ? PAL_PAINT(PAINT_CARAMEL, 1) : SHADE;
    if (rig_shadow == 0) { float u = (t - T_HOP) / (T_LAND - T_HOP); wd_blob(lerp(-17, -12, u), PY + 0.2f, 4.6f * u, 0.9f * u, 0, SHADE, 0); }
    if (held(t) < 0.5f) { sp_save(); rig_play(&k, pip_pose, NULL, t * 30, NULL); float hx = rig_head_x, hy = rig_head_y; sp_only(0, 0, 0, 0); crayon(hx + 4.3f, hy - 3.7f, PS, -0.42f); }      /* behind one ear */
    rig_play(&k, pip_pose, NULL, t * 30, NULL);
}

/* ================================================================ SUNNY: not a word */
static float paw_up(float t) { return k_back(t, T_PAW + 0.02f, 6.36f, 1.0f) * (1 - seg(t, 8.12f, 8.42f)); }
static void sunny_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm(f), x = SX; pose_rest(p, x, PY); p->turn = -0.29f; p->smile = 0.25f; p->mshape = MO_SMILE; p->armR = 0.9f; p->elbR = 0.9f; p->pawR = PW_HOLD;
    if (G0 < 5.8f) {
        act_walk_to(p, f, 34, 80, 54, SX, 6); float sees = seg(t, 2.75f, 2.92f), set = fa_beat(t, 2.98f, 3.16f, 3.24f, 3.42f), me = fa_beat(t, 5.05f, 5.25f, 6.2f, 6.4f), hear = seg(t, 3.5f, 3.75f);
        act_focus(p, -0.56f, -0.85f, lerp(lerp(0.15f, -0.45f, sees), 0.32f, hear * (1 - me)) + 0.5f * set, 1); p->ears = 1 + 0.16f * k_pulse(t, 2.78f, 0.5f); p->eyes = sees > 0.5f && t < 3.5f ? EY_SPARKLE : EY_DOT; p->browL = p->browR = 0.32f * sees; p->blink = k_blinks(f, 6); p->smile = 0.25f + 0.55f * sees; p->lean -= 0.10f * set; p->sq *= 1 - 0.06f * set; p->pawL = PW_HOLD;
        p->armL += 0.15f; if (t > 2.9f) { float gone = seg(t, 3.24f, 3.42f); if (t < 3.42f) rig_contact(p, 0, SX - 8.8f, PY - lerp(8.2f, 6.9f, set), set, 1); if (gone > 0.5f) p->pawL = PW_MITT; }
        if (me > 0) { p->pawL = PW_POINT; rig_contact(p, 0, SX - 2.0f, PY - 9.8f + 0.5f * sinf(t * 18) * me, me, 1); p->head_tilt = 0.06f * me; }
        act_idle(p, f, 22, 0.16f); return;
    }
    if (G0 < 9.4f) {
        float in = act_walk_to(p, f, 177, 189, SX, SX - 4, 2); (void)in; if (t > 8.42f) act_walk_to(p, f, 253, 266, SX - 4, SX, 2);
        float up = paw_up(t), stop = seg(t, T_CRAY + 0.04f, T_CRAY + 0.12f), no = fa_beat(t, T_NO, T_NO + 0.08f, 8.34f, 8.42f), sad = seg(t, 8.0f, 8.3f), nod = bump(t, 9.12f, 0.3f);
        act_focus(p, -0.52f + 0.42f * sinf((t - T_NO) * 19.0f) * no, lerp(-0.85f, -0.5f, stop) + 0.5f * sinf((t - T_NO) * 19.0f) * no, lerp(-0.42f, 0.62f, stop), 1); p->head_dy = 0.9f * nod; p->eyes = stop < 0.5f ? EY_SPARKLE : EY_DOT; p->browL = p->browR = lerp(0.35f, 0.1f, stop) + 0.2f * sad; p->scowl = -0.5f * sad; p->mshape = stop > 0.5f ? MO_FLAT : MO_SMILE; p->smile = lerp(0.8f, 0.0f, stop); p->ears = 1.05f - 0.10f * stop - 0.18f * sad; p->blink = bump(t, T_CRAY + 0.14f, 0.13f) + bump(t, 8.36f, 0.13f);
        p->pawL = PW_SPREAD; p->lean -= 0.12f * up; p->sq *= 1 + 0.03f * up; rig_contact(p, 0, SX - 16.0f, PY - 22.0f, up, 1); act_idle(p, f, 22, 0.14f); return;
    }
    if (G0 < 24.0f) {
        float up = seg(t, 14.15f, 14.4f) * (1 - seg(t, 14.95f, 15.15f)), turn = seg(t, 15.12f, 15.4f), pass = seg(t, 18.6f, 19.5f), back = seg(t, 20.05f, 20.35f), yaw = lerp(lerp(-0.52f, -0.62f, turn), 0.55f, pass * (1 - back));
        act_focus(p, yaw, lerp(lerp(-0.7f, -0.95f, turn), 0.9f, pass * (1 - back)), lerp(lerp(0.42f, -1.0f, up), -0.25f, turn * (1 - back)), 1); p->head_dy = -0.8f * up; p->eyes = EY_DOT; p->browL = p->browR = 0.25f * up + 0.3f * seg(t, 17.6f, 17.7f) * (1 - back); p->mshape = t > 17.6f ? MO_FLAT : MO_SMILE; p->smile = t > 17.6f ? 0 : 0.35f; p->ears = 1 + 0.06f * turn - 0.08f * pass; p->blink = bump(t, 17.86f, 0.13f) + (t < 17.4f || t > 18.4f ? k_blinks(f, 5) : 0); p->turn = lerp(-0.29f, -0.1f, pass * (1 - back)); act_idle(p, f, 22, t > T_FZ && t < T_THAW ? 0.05f : 0.18f); return;
    }
    if (G0 < 26.6f) { float look = seg(t, 24.4f, 24.65f), took = seg(t, T_TAKE + 0.15f, T_TAKE + 0.35f), go = seg(t, 26.4f, 26.6f); act_focus(p, lerp(-0.52f, -0.30f, look), lerp(-0.8f, -0.75f, look), lerp(lerp(0.42f, -0.5f, look), 0.15f, took), 1); p->browL = 0.2f + 0.3f * took; p->browR = 0.2f; p->mshape = took > 0.5f ? MO_FLAT : MO_SMILE; p->ears = 1 - 0.10f * took; p->blink = bump(t, 25.02f, 0.12f) + bump(t, 26.12f, 0.13f); (void)go; act_idle(p, f, 22, 0.14f); return; }
    { float soft = seg(t, 28.2f, 29.2f), nod = bump(t, 30.2f, 0.4f); act_focus(p, -0.52f, -0.82f, 0.46f, 1); p->head_tilt = -0.09f * soft; p->head_dy = 0.8f * nod; p->browL = p->browR = 0.16f + 0.14f * soft; p->scowl = -0.55f * soft; p->mshape = MO_SMILE; p->smile = 0.12f + 0.25f * seg(t, 30.0f, 30.4f); p->ears = 0.95f - 0.12f * soft; p->blink = bump(t, 28.7f, 0.13f) + bump(t, 30.5f, 0.13f); act_idle(p, f, 22, 0.16f); }
}
static void sunny(float t) {
    Skin k = sk_sunny(); k.s = SS; rig_shadow = SHADE; rig_play(&k, sunny_pose, NULL, t * 30, NULL); float a = sinf(t * 2.1f) * 0.02f;
    sp_basket(rig_hand_x[1] + 1.0f, rig_hand_y[1] + 12.4f, 0.80f, t, a, 0.3f, 1); wd_blob_ol(rig_hand_x[1], rig_hand_y[1], 1.8f, 1.7f, 0, PAL_PAINT(PAINT_BONE, 2), FS_INK, WB_OUT | WB_SHADE);
    if (G0 < 5.8f && t < 3.2f) { sp_case_on(rig_hand_x[0], rig_hand_y[0] + 7.6f, 0.95f, 0); wd_blob_ol(rig_hand_x[0], rig_hand_y[0], 1.8f, 1.7f, 0, PAL_PAINT(PAINT_BONE, 2), FS_INK, WB_OUT | WB_SHADE); }
    else sp_case_on(SX - 8.8f, PY + 0.7f, 0.95f, 0);
}

/* ================================================================ THE MAYOR on his rounds */
static void giggs(float f, Mayor *m, void *ctx) {
    (void)ctx; float t = tm(f); mayor_default(m, X_FZ, MY, MS, f); m->blink = 0; m->fan = 0.55f; m->flutter = 0.35f; m->expr = MX_HAPPY;
    if (G0 < 20) {
        float st = mayor_stride(m, 1), at = 24.5f * st, run = fmaxf(0, t - T_THAW), d = t < T_FZ ? at - VM * (T_FZ - t) : at + 2 * VM * (run < 0.12f ? run * run / 0.24f : run - 0.06f), up = fa_beat(t, 15.9f, 16.2f, 18.0f, 18.2f), stop = t >= T_FZ && t < T_THAW, fast = seg(run, 0, 0.12f);
        m->x = X_FZ - at; mayor_act_hurry(m, d, 0); m->look_x = 0.75f; m->look_y = 0.45f; m->brow_up = 0.6f; m->armR = 1.35f + 0.05f * sinf(t * 21) * !stop; m->armL = 0.6f + 1.5f * up + 0.22f * sinf(t * 17) * !stop; m->reach = 1.0f; m->lean = 0.12f + 0.12f * fast; m->mouth = mayor_talk(t); m->head_tilt = -0.05f + 0.05f * sinf(t * 5) * !stop;
        if (stop) { mayor_act_freeze(m, 1); m->footR = 3.6f; m->legR = 4.2f; m->footL = 0; m->legL = -1.5f; m->armR = 1.35f; m->armL = 2.1f; m->expr = MX_FIXED; m->mouth = 0.42f; m->eye_pop = 0.35f; m->look_x = 0.2f; m->look_y = -0.1f; m->flutter = 0; }
        else if (run > 0) { m->expr = MX_GRIN; m->sweat = 1; m->flutter = 0.9f; m->look_x = 0.95f; m->look_y = -0.2f; m->fan = 0.7f; }
        return;
    }
    float back = fmaxf(0, T_ARR - t), go = fmaxf(0, t - T_GO), d = 2 * VM * (back > 0 ? back : go < 0.12f ? go * go / 0.24f : go - 0.06f), here = back > 0 ? 0 : 1, take = fa_beat(t, 25.30f, T_TAKE, T_TAKE + 0.06f, T_POCK - 0.04f), pat = bump(t, T_POCK + 0.05f, 0.14f), away = seg(t, T_GO - 0.06f, T_GO + 0.04f);
    m->x = X_TK; mayor_act_hurry(m, d, 0); m->front = 0.62f; m->look_x = lerp(-0.75f, 0.9f, away); m->look_y = lerp(0.65f, 0, away); m->head_tilt = -0.10f * here * (1 - away); m->head_dx = -1.2f * here * (1 - away); m->head_dy = 1.0f * take; m->lean = -0.05f * (1 - away) + 0.12f * away; m->brow_up = 0.5f; m->armR = 0.55f; m->armL = -0.5f; m->flutter = here && !away ? 0.1f : 0.6f; m->mouth = mayor_talk(t); m->expr = t > T_POCK + 0.05f ? MX_GUILTY : MX_HAPPY; m->squash = 1 + wd_spring(f, T_ARR * 30, -0.05f, 0.6f, 0.2f) - 0.03f * pat; m->sweat = t > 25.9f;
}
static void sweep_card(const Mayor *m) { (void)m; sp_clipboard(mayor_hand_x[1] + 2.2f, mayor_hand_y[1] - 2.6f, 0.80f, 0.10f, 0, 1, 2); }
static void his_card(const Mayor *m) { sp_clipboard(m->x + 6.6f, m->y - 12.0f, 0.78f, 0.14f, 0, 1, 2); }                /* under his other wing */

/* ================================================================ the shots */
static void tie_shot(float t) {
    wd_cam(-12.5f, -18.4f, 6.4f); place(t, 999); pip(t, 1); float pull = bump(t, T_TUG - 0.03f, 0.2f) + bump(t, T_TUG2 - 0.03f, 0.2f) + 1.4f * bump(t, T_KNOT - 0.03f, 0.24f), pat = fa_beat(t, 1.12f, 1.22f, 1.60f, 1.7f);
    long_arm(0, 1, lerp(nf_knot_x - 0.6f + 0.9f * pull, nf_one_x - 1.7f, pat), lerp(nf_knot_y + 0.3f + 1.2f * pull, nf_one_y - 0.8f, pat), 1, 1); words(t);
}
SHOT(a_tie, { CUT tie_shot(ta); })
static void found_shot(float t) {
    wd_cam(9, -15, 2.5f); place(t, 58); sunny(t); pip(t, 1);
    { float a = t - T_LAND; if (a >= 0 && a < 0.36f) for (int k = -1; k <= 1; k += 2) for (int i = 0; i < 2; i++) wd_blob(-12 + k * (4 + 15 * a + i * 2.4f), PY - 0.4f - a * (3 + 4 * i), 1.5f * (1 - a / 0.36f) + 0.2f, 1.1f * (1 - a / 0.36f) + 0.1f, 0, PAL_RAMP(RAMP_PEACH, 5), 0); }
    words(t);
}
SHOT(b_found, { CUT found_shot(ta); })
static void counted_shot(float t) {
    wd_cam(9.5f, -8.5f, 3.6f); place(t, 58); sunny(t); long_arm(1, 0, 8.6f, -9.4f, t < 7 ? wd_clamp01(paw_up(t) * 1.4f - 0.4f) : wd_clamp01(paw_up(t) * 2.2f - 1.2f), 2); pip(t, 1);
    float ear = fmaxf(fa_beat(t, 6.22f, T_CRAY - 0.06f, T_CRAY + 0.02f, T_CRAY + 0.10f), fa_beat(t, 8.26f, T_TUCK + 0.05f, T_TUCK + 0.18f, T_TUCK + 0.28f)); float tx = rig_head_x + 5.6f, ty = rig_head_y - 4.0f;
    if (held(t) > 0.5f) { float hx = lerp(rig_hand_x[1], tx, ear), hy = lerp(rig_hand_y[1], ty, ear); crayon(hx + 0.5f, hy - 1.8f, 0.72f, lerp(-1.30f, -0.42f, ear)); if (ear < 0.05f) rig_grip(1, -1.3f, 0.9f); }
    if (ear > 0.05f) long_arm(0, 1, tx, ty, ear, 1);
    words(t);
}
SHOT(c_counted, { CUT counted_shot(ta); })
/* Mr. Flops, held by one arm: he hangs from Pip's paw; the paw flicks, he swings up, and that's a salute */
static void patrol_shot(float t) {
    wd_cam(-4.0f, 1.0f, 5.4f); place(t, 999); pip(t, 0); float s = 0.66f, sal = k_back(t, T_FSAL - 0.12f, T_FSAL + 0.05f, 1.6f), sw = k_spring(t * 30, T_FSAL * 30, 0.8f, 0.6f, 0.13f) + 0.06f * sinf(t * 3), gx, gy, a = lerp(0.14f, -0.04f, sal) + 0.08f * sw;
    sp_flops_grip(s, a, sal, &gx, &gy); sp_flops(rig_hand_x[0] - gx, rig_hand_y[0] - gy - 0.5f * bump(t, T_AND + 0.05f, 0.25f), s, a, 1, sw, sal, 0); rig_grip(0, 0.5f, 0.7f); words(t);
}
SHOT(d_patrol, { CUT patrol_shot(ta); })
static void pass_shot(float t) {
    wd_cam(2, -19, 2.1f); place(t, -46); Mayor m; mayor_solve(giggs, NULL, t * 30, &m); wd_blob(m.x, MY + 0.4f, 8, 1.3f, 0, SHADE, 0); mayor_draw(&m); sweep_card(&m); { float hx = mayor_hand_x[1], hy = mayor_hand_y[1]; wd_blob_ol(hx, hy, 1.7f, 1.5f, 0, PAL_PAINT(PAINT_CARAMEL, 1), FS_INK, WB_OUT); }
    sunny(t); pip(t, 1); words(t);
}
SHOT(e_pass, { CUT pass_shot(ta); })
/* a held insert, but he is still running: the fair goes by behind the board */
static void card_shot(float t) {
    static const uint8_t N[3] = { PAL_PAINT(PAINT_NAVY, 0), PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_GRAPE, 0) }; tk_vgrad(0, 0, TW, TH, N, 3); float d = (t - 20.6f) * 30;
    for (int k = 0; k < 16; k++) { uint32_t h = tk_hash(k * 37u + 11); int w = 26 + h % 30, y = 4 + (int)((h >> 6) % 150), x = (int)fmodf((h >> 3) % 400 + 4000 - d * (17 + (h >> 9) % 7), 400) - 80; uint8_t c = FS_COL[k % 5]; tk_rect(x, y, w, 3, wd_dk(c)); tk_rect(x, y + 1, w - 8, 1, c); }
    sp_card(5, 99, 2, 0, 0); sp_wing(226, 122 + ((int)(d / 3) & 1), SP_PI + 0.25f);
}
SHOT(f_card, { CUT card_shot(ta); })
static void one_shot(float t) {
    wd_cam(-2.4f, 0.8f, 5.6f); place(t, 999); pip(t, 1); float out = seg(t, 22.03f, 22.10f), hx = rig_hand_x[1], hy = rig_hand_y[1];
    if (out > 0) { sp_sparkler(hx, hy, lerp(0.5f, 0.92f, out), lerp(-2.3f, -1.32f, k_back(t, 22.06f, T_TADA + 0.04f, 1.4f)), SPK_WRAPPED, t); rig_grip(1, -1.32f, 0.9f); }
    { float a = (t - T_TADA) * 30, x = hx + 2.7f, y = hy - 10.2f; if (a >= 0 && a < 9) for (int k = 0; k < 6; k++) { float b = -2.25f + k * 0.52f, r0 = 2.2f + 0.32f * a, r1 = r0 + 2.3f * (1 - a / 9); wd_line(x + cosf(b) * r0, y + sinf(b) * r0, x + cosf(b) * r1, y + sinf(b) * r1, 0.45f, PAL_UI_GOLD); } }      /* ta-da */
    words(t);
}
SHOT(g_one, { CUT one_shot(ta); })
static void back_shot(float t) {
    wd_cam(8, -14.5f, 2.75f); place(t, -46); Mayor m; mayor_solve(giggs, NULL, t * 30, &m); wd_blob(m.x, MY + 0.4f, 8, 1.3f, 0, SHADE, 0);
    float gx = PX + 7.4f, gy = PY - 13.2f, px = m.x - 3.4f, py = MY - 10.2f, hx, hy, r = fa_beat(t, 25.30f, T_TAKE, T_GO - 0.02f, T_GO + 0.14f), in = seg(t, T_TAKE + 0.06f, T_POCK - 0.02f); mayor_hand_at(&m, 0, &hx, &hy);
    if (r > 0) { float tx = lerp(gx, px, in), ty = lerp(gy, py, in) - 2.0f * sinf(in * SP_PI) + 0.8f * bump(t, T_POCK + 0.05f, 0.14f); mayor_far_hand(&m, lerp(hx, tx, r), lerp(hy, ty, r), NULL, NULL); }
    mayor_draw(&m); his_card(&m); int mine = t >= T_TAKE;
    if (mine && t < T_POCK + 0.05f) { sp_save(); sp_sparkler(mayor_hand_x[0], mayor_hand_y[0] + 1.0f, 0.92f, lerp(-1.32f, -1.75f, in), SPK_WRAPPED, t); }
    sunny(t); pip(t, 1); if (!mine) { sp_sparkler(rig_hand_x[1], rig_hand_y[1], 0.92f, -1.32f, SPK_WRAPPED, t); rig_grip(1, -1.32f, 0.9f); }
    words(t);
}
SHOT(h_back, { CUT back_shot(ta); })
static void open_paw(float t) { if (t < T_DOWN) sp_open_hand(rig_hand_x[1] + 0.5f, rig_hand_y[1] - 0.3f, 0.80f, -1.42f, PAL_WHITE); }      /* still up, still open */
static void open_shot(float t) { wd_cam(1.5f, 0.6f, 6.2f); place(t, 999); pip(t, 1); open_paw(t); words(t); }
SHOT(i_open, { CUT open_shot(ta); })
static void baby_shot(float t) { wd_cam(12, -6.5f, 3.6f); place(t, 999); sunny(t); pip(t, 1); open_paw(t); words(t); }
SHOT(j_baby, { CUT baby_shot(ta); })
static void flop_shot(float t) {
    wd_cam(PX - 0.2f, PY - 9.0f, 9.6f); place(t, 999); pip(t, 0); float good = 1 - k_back(t, T_FLOP, T_FLOP + 0.13f, 1.7f), sw = k_spring(t * 30, T_FLOP * 30 + 3, 0.5f, 0.7f, 0.16f);
    sp_flops(PX - 0.1f, PY - 4.9f, PS * 1.12f, 0.03f, good, sw, -1, 1); for (int q = -1; q <= 1; q += 2) wd_blob_ol(rig_hand_x[q > 0], rig_hand_y[q > 0], 1.35f, 1.15f, q * 0.4f, PAL_WHITE, FS_INK, WB_OUT | WB_SHADE);
}
SHOT(k_flop, { CUT flop_shot(ta); })

/* ================================================================ sound */
static float quiet(float t) { return pip_talk(t) > 0 || mayor_talk(t) > 0 ? 0.55f : 1; }
/* the PIP motif, plucked; HaHaland Day goes on under it, further off */
static void pizz(double t0, double t1, double step, int up, float vol) {
    static const int PM[8] = { 79, 83, 86, 83, 81, 79, 76, 0 }, BS[4] = { 55, 62, 60, 62 };
    for (int i = 0; ; i++) { double t = t0 + i * step; if (t >= t1) break; float v = vol * quiet((float)t); int m = PM[i % 8]; if (m) { tk_note(t, 0.07, m + up, TKV_TRI, v); tk_note(t, 0.03, m + up + 12, TKV_SINE, v * 0.35f); } if (i % 4 == 0) tk_note(t, 0.10, BS[i / 4 % 4] + (up < 0 ? -12 : 0), TKV_TRI, v * 0.8f); }
}
static void crinkle(double t, int n, float vol) { for (int k = 0; k < n; k++) { uint32_t h = tk_hash(k * 91u + (uint32_t)(t * 100)); tk_note(t + k * 0.026 + (h % 10) * 0.001, 0.018 + (h >> 5) % 12 * 0.001, 78 + (h >> 9) % 14, TKV_NOISE, vol * (0.6f + (h >> 14) % 40 * 0.01f)); } }
static void say(const Line *L, int k, float pitch, float vol) { babble_line(L[k].at, L[k].len, pitch, vol); }
void tk_music(void) {
    hahaland_bed(0, T_FZ, 0.022f, 0, 0); hahaland_bed(T_THAW + 0.02, T_TAKE, 0.022f, 0, 0);
    pizz(0, T_WHEN - 0.1, 0.28, 0, 0.11f); pizz(T_WHEN + 1.4, T_FZ, 0.28, 0, 0.08f); pizz(T_THAW + 0.02, 20.6, 0.14, 0, 0.09f); pizz(20.6, T_TAKE, 0.28, 0, 0.10f);      /* the freeze stops all of it; after it, twice as fast */
    /* the knot */
    for (int k = 0; k < 2; k++) tk_slide(k ? T_TUG2 : T_TUG, 0.10, 62 + k * 3, 70 + k * 3, TKV_TRI, 0.12f);
    tk_slide(T_KNOT, 0.10, 68, 80, TKV_TRI, 0.15f); tk_note(T_KNOT + 0.10, 0.05, 88, TKV_SINE, 0.14f); tk_note(T_KNOT + 0.10, 0.04, 60, TKV_NOISE, 0.10f); for (int k = 0; k < 2; k++) tk_note(1.24 + k * 0.12, 0.03, 56, TKV_NOISE, 0.08f);
    say(PL, 0, 82, 0.20f);
    tk_slide(T_HOP - 0.02, 0.16, 70, 84, TKV_SINE, 0.10f); tk_slide(T_HOP + 0.16, 0.22, 84, 66, TKV_SINE, 0.06f); tk_note(T_LAND, 0.07, 46, TKV_NOISE, 0.16f); tk_note(T_LAND, 0.09, 48, TKV_TRI, 0.16f); for (int k = 0; k < 3; k++) tk_note(2.93 + k * 0.13, 0.025, 60 + (k & 1) * 4, TKV_NOISE, 0.07f);
    for (int k = 0; k < 6; k++) tk_note(1.32 + k * 0.255, 0.03, 50 + (k & 1) * 4, TKV_NOISE, 0.06f);
    tk_note(3.17, 0.06, 44, TKV_NOISE, 0.14f); tk_note(3.17, 0.05, 52, TKV_TRI, 0.10f);      /* Sunny's feet, and the suitcase */
    for (int k = 0; k < 2; k++) tk_note(2.80 + k * 0.08, 0.10, 91 + k * 5, TKV_SINE, 0.08f);
    say(PL, 1, 81, 0.20f); say(PL, 2, 82, 0.20f);
    /* the crayon, and the rule */
    tk_slide(T_PAW + 0.05, 0.28, 64, 76, TKV_SINE, 0.07f); crinkle(6.30, 2, 0.05f); tk_note(T_CRAY, 0.04, 86, TKV_NOISE, 0.12f); tk_note(T_CRAY + 0.03, 0.06, 90, TKV_SQ12, 0.05f); say(PL, 3, 79, 0.20f);
    tk_note(T_NO + 0.02, 0.08, 67, TKV_SINE, 0.09f); tk_note(T_NO + 0.20, 0.08, 64, TKV_SINE, 0.09f); tk_slide(8.14, 0.24, 70, 60, TKV_SINE, 0.05f); tk_note(T_TUCK + 0.14, 0.04, 80, TKV_NOISE, 0.09f); say(PL, 4, 78, 0.19f); for (int k = 0; k < 2; k++) tk_note(T_RULES + 0.10 + k * 0.28, 0.04, 72, TKV_TRI, 0.12f);
    /* two salutes */
    tk_slide(T_SAL - 0.05, 0.08, 66, 82, TKV_NOISE, 0.10f); tk_note(T_SAL + 0.05, 0.04, 58, TKV_NOISE, 0.13f); tk_slide(T_FSAL - 0.10, 0.09, 88, 97, TKV_SINE, 0.11f); tk_slide(T_FSAL + 0.03, 0.07, 97, 92, TKV_SINE, 0.09f); say(PL, 5, 82, 0.21f); say(PL, 6, 84, 0.21f); tk_slide(T_AND + 0.62, 0.07, 90, 96, TKV_SINE, 0.06f);
    say(PL, 7, 83, 0.20f);
    /* he sweeps past. Thirteen frames of nothing. Then the same, at twice the speed */
    say(ML, 0, 66, 0.20f); say(ML, 1, 70, 0.22f); for (int k = 0; k < 16; k++) { double t = T_FZ - 0.12 - k * 0.24; if (t < 15.4) break; tk_note(t, 0.03, 52 + (k & 1) * 4, TKV_NOISE, 0.10f * (float)((t - 14.2) / 3.2)); }
    tk_slide(T_FZ - 0.02, 0.05, 74, 90, TKV_NOISE, 0.08f);
    say(ML, 2, 74, 0.24f); say(ML, 3, 72, 0.22f); say(ML, 4, 70, 0.17f); for (int k = 0; k < 22; k++) { double t = T_THAW + 0.05 + k * 0.12; if (t > 20.58) break; tk_note(t, 0.03, 54 + (k & 1) * 4, TKV_NOISE, 0.12f * (float)((21.2 - t) / 3.2)); }
    for (int k = 0; k < 8; k++) tk_note(20.62 + k * 0.12, 0.03, 54 + (k & 1) * 4, TKV_NOISE, 0.05f);
    /* Patrol brought one */
    crinkle(T_REACH - 0.02, 9, 0.08f); { static const int A[4] = { 79, 83, 86, 91 }; for (int k = 0; k < 4; k++) { tk_note(T_TADA - 0.05 + k * 0.045, 0.16, A[k], TKV_TRI, 0.15f); tk_note(T_TADA - 0.05 + k * 0.045, 0.20, A[k] + 12, TKV_SINE, 0.06f); } } say(PL, 8, 82, 0.20f); say(PL, 9, 84, 0.21f);
    for (int k = 0; k < 9; k++) { double t = T_ARR - 0.05 - k * 0.12; tk_note(t, 0.03, 54 + (k & 1) * 4, TKV_NOISE, 0.11f * (1 - k * 0.08f)); } tk_note(T_ARR + 0.02, 0.05, 48, TKV_NOISE, 0.12f);
    say(ML, 5, 74, 0.23f); crinkle(T_TAKE - 0.02, 3, 0.08f); say(ML, 6, 68, 0.20f); crinkle(T_POCK - 0.02, 8, 0.14f); tk_note(T_POCK + 0.14, 0.05, 50, TKV_NOISE, 0.10f); for (int k = 0; k < 6; k++) tk_note(T_GO + 0.05 + k * 0.12, 0.03, 54 + (k & 1) * 4, TKV_NOISE, 0.10f * (1 - k * 0.14f));
    /* and then nobody plays. Thirteen frames; a few plucked notes, an octave down */
    say(PL, 10, 80, 0.19f); say(PL, 11, 79, 0.18f); say(PL, 12, 78, 0.18f);
    { static const int Q[5] = { 67, 71, 74, 71, 67 }; static const double A[5] = { 28.30, 28.86, 29.32, 30.46, 30.86 }; for (int k = 0; k < 5; k++) { tk_note(A[k], 0.5, Q[k], TKV_TRI, 0.075f); tk_note(A[k], 0.6, Q[k] + 12, TKV_SINE, 0.03f); } }
    tk_slide(T_DOWN - 0.1, 0.2, 60, 52, TKV_NOISE, 0.04f); tk_slide(T_FLOP - 0.01, 0.16, 74, 58, TKV_TRI, 0.16f); tk_note(T_FLOP + 0.15, 0.06, 42, TKV_NOISE, 0.10f);
}

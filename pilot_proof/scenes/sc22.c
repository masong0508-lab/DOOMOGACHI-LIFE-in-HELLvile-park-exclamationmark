/* sc22.c - SC22 (1-09) THE BAKE TENT - NIGHT (19:00), 55 s.
 * Two of everything on Nana's stall, and one name. The Mayor judges a pie, floats, stamps it; his stamp
 * drifts to the other pie and stops over the blank card. "Habit, sweet pea." Then her big square tin: a tray
 * of twelve muffins, a key in one of them, and four bites fifteen frames apart. Raisin. Raisin. A button.
 * For four frames the key has horns. The tray goes back in on top of something folded, and the tin goes to
 * the back of the stall. A crimp, on page two. The egg. She doesn't let go. "...Mostly."
 * The tent and the stall are bake_set.h; the tin, the key and the basket are story_props.h. */
#include "fair_acting.h"
#include "bake_set.h"
#include "mayor.h"
#define SHOTS(X) X(a_card, 1.6) X(b_tent, 2.6) X(c_taste, 1.0) X(d_mm, 2.0) X(e_stamp, 1.9) X(f_second, 4.4) X(g_tin, 2.4) X(h_which, 6.0) X(i_twelve, 1.3) \
    X(j_bites, 2.4) X(j_out, 1.0) X(k_button, 1.0) X(l_fourth, 1.3333) X(m_xray, 0.1334) X(n_key, 1.0) X(o_there, 2.2667) X(p_tunk, 1.4) X(q_pies, 2.0) X(r_crimp, 5.6) \
    X(s_two, 1.6) X(t_basket, 1.2) X(u_egg, 1.5) X(v_right, 3.3667) X(w_mostly, 6.0)
#include "scene_tl.h"

/* the marks, in seconds of the scene */
static const float T_ARR = 3.75f, T_DIP = 4.42f, T_BITE = 4.80f, T_MM = 5.25f, T_FLAKY = 5.85f, T_BUTTER = 6.50f, T_PLUS = 7.25f, T_STAMP = 7.72f, T_DRIFT = 8.12f, T_STOP = 8.72f;
static const float T_AND = 9.2f, T_WHO = 9.95f, T_HABIT = 11.45f, T_OFF = 12.87f;
static const float T_NOW = 13.9f, T_LID = 14.2f, T_TRAY = 14.75f, T_UNBEND = 15.45f, T_ASK = 17.9f, T_FORGOT = 19.3f, T_ALWAYS = 20.3f, T_LOOKB = 22.60f;
static const float T_B1 = 23.7f, T_STEP = 0.5f, T_BTN = 25.10f, T_OUT = 25.62f, T_GAP = 26.78f, T_FOUR = 27.75f, T_CRUNCH = 28.5f;       /* bites 1, 2 and 3 are fifteen frames apart, always */
static const float T_KEY = 29.0667f, T_TIK = 29.1333f, T_THERE = 29.7f, T_MIND = 30.95f, T_DOWN = 32.55f, T_TUNK = 33.03f, T_PUSH = 33.27f;
static const float T_LIFT = 34.05f, T_BUMP = 35.0f, T_CLAP = 35.42f, T_CRIMP = 35.9f, T_SNAP = 36.42f, T_CATCH = 38.35f, T_GIVE = 39.55f, T_EAT = 40.75f;
static const float T_UP = 43.05f, T_THIS = 43.35f, T_EGG = 44.35f, T_RIGHT = 45.75f, T_HOLD = 47.75f, T_GO = 48.73f;
static const float T_LAST = 49.15f, T_HA = 51.55f, T_OUTM = 52.90f, T_MOST = 53.17f, T_TUCK = 54.27f;
/* the stall */
#define PIE1 7.0f
#define PIE2 23.0f
#define TRAY 42.0f
#define TRAYY (-12.8f)
#define TIN 45.5f
#define TINB 49.5f                        /* ... and at the back of the stall */
#define SCALE 0.88f                      /* Sunny */

static float G0;                         /* when this shot began: a pose holds still before its own cut, so nothing swings across one */
#define CUT G0 = ta - f / 30.0f;
static float tm(float f) { return fmaxf(f / 30, G0); }
static float bump(float t, float a, float len) { return k_pulse(t, a, len); }

/* ================================================================ who talks when */
static float nana_talk(float t) {
    static const struct { float at, len; } L[] = { { 11.45f, 1.05f }, { 13.9f, 3.7f }, { 17.9f, 1.0f }, { 19.3f, 0.6f }, { 20.3f, 1.0f }, { 23.86f, 0.32f }, { 24.36f, 0.32f }, { 25.10f, 1.0f }, { 29.7f, 0.75f }, { 30.95f, 0.9f },
        { 35.9f, 2.1f }, { 38.35f, 1.9f }, { 43.35f, 0.5f }, { 44.35f, 0.7f }, { 45.75f, 2.3f }, { 49.15f, 2.2f }, { 51.55f, 0.35f }, { 52.05f, 0.75f }, { 53.17f, 0.65f } };
    float m = 0; for (int k = 0; k < (int)(sizeof L / sizeof L[0]); k++) if (t >= L[k].at && t < L[k].at + L[k].len) m = lip("sc22_scratch", (int)((t - L[k].at) * 30), (int)(L[k].len * 30)); return m;
}
static float mayor_talk(float t) {
    static const struct { float at, len; } L[] = { { 5.25f, 0.45f }, { 5.85f, 0.5f }, { 6.5f, 0.6f }, { 7.25f, 0.55f }, { 9.2f, 0.55f }, { 9.95f, 1.2f } };
    float m = 0; for (int k = 0; k < 6; k++) if (t >= L[k].at && t < L[k].at + L[k].len) m = lip("sc22_scratch", (int)((t - L[k].at) * 30), (int)(L[k].len * 30)); return m;
}
static void words(float t) {
    static const struct { const char *s; float at, len; } W[] = {
        { "Mm!", 5.25f, 0.55f }, { "Flaky!", 5.85f, 0.6f }, { "Buttery!", 6.5f, 0.70f }, { "A-plus!", 7.25f, 0.85f }, { "And, ah...", 9.2f, 0.7f }, { "who's the second one for?", 9.95f, 1.4f }, { "Habit, sweet pea.", 11.45f, 1.4f },
        { "Now, your new house key's baked", 13.9f, 1.95f }, { "in one of these muffins.", 15.9f, 1.8f }, { "Don't ask me which.", 17.9f, 1.25f }, { "I forgot.", 19.3f, 0.85f }, { "I always forget.", 20.3f, 1.4f },
        { "Raisin.", 23.86f, 0.42f }, { "Raisin.", 24.36f, 0.6f }, { "...That's a button.", 25.1f, 1.45f }, { "There it is!", 29.7f, 1.1f }, { "Mind your teeth.", 30.95f, 1.3f },
        { "Have the crimp off mine, love.", 35.9f, 2.35f }, { "His speech'll catch the crumbs.", 38.35f, 2.2f }, { "And this.", 43.35f, 0.75f }, { "It's an egg.", 44.35f, 1.1f }, { "It's been waiting", 45.75f, 1.0f }, { "for the right person.", 46.8f, 1.5f },
        { "The last one hatched into", 49.15f, 1.15f }, { "a little demon!", 50.33f, 1.15f }, { "Ha! Only kidding.", 51.55f, 1.35f }, { "...Mostly.", 53.17f, 1.1f } };
    for (int k = 0; k < (int)(sizeof W / sizeof W[0]); k++) if (W[k].at >= G0 - 1.0f) fa_caption(W[k].s, t, W[k].at, W[k].len);
}

/* ================================================================ small things */
static void crumbs(float t, float t0, float x, float y, int n, int seed, float push) {
    float a = t - t0; if (a < 0 || a > 0.7f) return;
    for (int k = 0; k < n; k++) { uint32_t h = tk_hash(k * 53u + seed); float vx = ((float)(h % 200) / 100 - 1) * push, vy = -(0.4f + (float)((h >> 8) % 100) / 100) * push, r = 0.35f + (float)((h >> 16) % 3) * 0.14f; wd_blob(x + vx * a, y + vy * a + 46 * a * a, r, r, 0, k & 1 ? PAL_PAINT(PAINT_CARAMEL, 2) : PAL_PAINT(PAINT_CARAMEL, 0), 0); }
}
static void ticks(float t, float t0, float x, float y, float r, int n, uint8_t c) {                    /* a hit: short lines that fly out and are gone */
    float a = (t - t0) * 30; if (a < 0 || a >= 5) return;
    for (int k = 0; k < n; k++) { float b = k * 2 * SP_PI / n + 0.3f, r0 = r * (0.75f + 0.13f * a), r1 = r * (1.25f + 0.10f * a) - r * 0.05f * a; wd_line(x + cosf(b) * r0, y + sinf(b) * r0, x + cosf(b) * r1, y + sinf(b) * r1, 0.35f, c); }
}
static float SX = 60;                    /* where Sunny stands in this shot */
static void hits(float t, float t0, int n) {                                                             /* the same, round Sunny's head and behind it */
    float a = (t - t0) * 30; if (a < 0 || a >= 6) return;
    for (int k = 0; k < n; k++) { float b = -SP_PI * 0.5f + (k - (n - 1) * 0.5f) * (n > 6 ? 0.42f : 0.55f), r0 = 11.6f + 0.55f * a, r1 = 11.6f + (3.2f + 0.45f * n) * (0.45f + 0.14f * a); if (r1 > r0) wd_line(SX + cosf(b) * r0 * 1.02f, -19 + sinf(b) * r0, SX + cosf(b) * r1 * 1.02f, -19 + sinf(b) * r1, 0.55f, PAL_PAINT(PAINT_TANGERINE, 1)); }
}
static void rubber_stamp(float x, float y, float s, float a) {                                         /* (x, y) = its red underside */
    float c = cosf(a) * s, d = sinf(a) * s;
#define RS(u, v) x + (u) * c - (v) * d, y + (u) * d + (v) * c
    wd_quad(RS(-0.75f, -5.0f), RS(0.75f, -5.0f), RS(0.95f, -1.9f), RS(-0.95f, -1.9f), PAL_RAMP(RAMP_WOOD, 4), SP_INK); wd_blob_ol(RS(0, -5.6f), 1.75f * s, 1.5f * s, a, PAL_RAMP(RAMP_WOOD, 5), SP_INK, WB_OUT | WB_SHADE);
    wd_quad(RS(-2.7f, -2.1f), RS(2.7f, -2.1f), RS(2.7f, -0.55f), RS(-2.7f, -0.55f), PAL_RAMP(RAMP_WOOD, 3), SP_INK); wd_quad(RS(-2.5f, -0.6f), RS(2.5f, -0.6f), RS(2.5f, 0), RS(-2.5f, 0), PAL_PAINT(PAINT_CHERRY, 1), SP_INK);
#undef RS
}
/* the speech, folded into something you can feed a person off. bit 0..1 = how much of the crimp is on it */
static void plate(float x, float y, float s, float bit) {
    const uint8_t c = PAL_UI_CREAM, e = PAL_PAINT(PAINT_SKY, 0);
    wd_quad(x - 6.4f * s, y - 2.6f * s, x + 6.4f * s, y - 2.6f * s, x + 4.6f * s, y, x - 4.6f * s, y, c, SP_INK); wd_line(x - 2.0f * s, y - 2.3f * s, x - 1.4f * s, y - 0.2f * s, 0.01f, e); wd_line(x + 2.4f * s, y - 2.3f * s, x + 1.8f * s, y - 0.2f * s, 0.01f, e);
    for (int k = 0; k < 2; k++) wd_line(x - 5.0f * s + k * 0.6f * s, y - (1.7f - k * 0.8f) * s, x - 2.6f * s, y - (1.7f - k * 0.8f) * s, 0.01f, PAL_PAINT(PAINT_SKY, 1));
    if (bit > 0) { for (int k = 0; k < 3; k++) if (k < 3 * bit) wd_blob_ol(x + (-1.9f + k * 1.9f) * s, y - (3.1f + (k == 1) * 0.5f) * s, 1.4f * s, 1.05f * s, 0, PAL_PAINT(PAINT_CARAMEL, 2), PAL_PAINT(PAINT_CARAMEL, 0), WB_OUT); }
}
static void crimp_in_paw(float x, float y) { for (int k = 0; k < 2; k++) wd_blob_ol(x + k * 1.9f - 1, y - k * 0.5f, 1.4f, 1.05f, 0, PAL_PAINT(PAINT_CARAMEL, 2), PAL_PAINT(PAINT_CARAMEL, 0), WB_OUT); }
/* page two, where it has been since the pies stood on it */
static void page_under(void) {
    wd_quad(-1.5f, -17.0f, 31.0f, -17.0f, 31.8f, -13.2f, -2.4f, -13.2f, PAL_UI_CREAM, SP_INK);
    for (int k = 0; k < 2; k++) { wd_blob_ol(k ? PIE2 : PIE1, -15.0f, 5.9f, 1.35f, 0, PAL_PAINT(PAINT_BONE, 1), PAL_PAINT(PAINT_CHERRY, 2), WB_OUT); wd_blob(k ? PIE2 : PIE1, -15.0f, 5.0f, 0.95f, 0, PAL_UI_CREAM, 0); }
    for (int k = 0; k < 3; k++) wd_line(-0.4f, -16.2f + k * 1.1f, 0.9f - k * 0.3f, -16.2f + k * 1.1f, 0.01f, PAL_PAINT(PAINT_SKY, 1));
    wd_line(14.1f, -16.0f, 15.9f, -16.0f, 0.01f, PAL_PAINT(PAINT_SKY, 1)); wd_line(14.0f, -14.2f, 16.1f, -14.2f, 0.01f, PAL_PAINT(PAINT_SKY, 1));
}
/* the sheet in the tin: everybody signed it. All we see is a fold and a bit of magenta at its edge. up = how far it stands out of the tin */
static void folded_sheet(float x, float y, float up) {
    if (up < 0.1f) return;
    wd_quad(x - 5.0f, y - 0.4f * up, x + 3.6f, y - up, x + 5.2f, y + 2, x - 5.4f, y + 2, PAL_UI_CREAM, SP_INK); wd_line(x - 4.6f, y - 0.4f * up + 0.8f, x + 3.4f, y - up + 0.8f, 0.55f, PAL_PAINT(PAINT_MAGENTA, 1)); wd_line(x + 0.8f, y - 0.7f * up + 1.0f, x + 1.6f, y + 1.5f, 0.01f, PAL_PAINT(PAINT_BONE, 0));
}

/* ================================================================ the stall */
enum { S_STAMPED = 1, S_NOPIES = 2, S_TIN = 4, S_OPEN = 8, S_BACK = 16, S_BIT = 32, S_LID = 64 };
static void goods(float t, int o, int muffins, int shut) {
    bk_loaf(-42, BK_ON, 1); bk_loaf(-30.5f, BK_ON, 1); bk_cake(-18.5f, BK_ON, 1); bk_cake(-6.5f, BK_ON, 1);
    bk_name(PIE1, -10.9f, "NANA", o & S_STAMPED ? 40 : -1); if (o & S_STAMPED) bk_aplus(PIE1 + 6.6f, -6.6f, 0.9f); bk_name(PIE2, -10.9f, 0, -1);
    if (o & S_LID) sp_tin_lid(31.5f, -15.4f, 1);
    if (!(o & S_NOPIES)) { bk_pie(PIE1, BK_ON, 1, o & S_BIT ? 1 : 0, t); bk_pie(PIE2, BK_ON, 1, 0, t + 0.37f); }
    if (o & S_TIN) sp_tin(TIN, BK_ON + 0.5f, 1);
    if (o & S_OPEN) { sp_tin_back(TIN, BK_ON + 0.5f, 1); folded_sheet(TIN, BK_ON + 0.5f - SP_TIN_H, 2.6f); sp_tin_front(TIN, BK_ON + 0.5f, 1); }
    if (muffins) bk_tray(TRAY, TRAYY, 1, muffins, shut);
}
static void tin_at_the_back(void) {                                      /* ... in the shade of the dresser */
    sp_tin(TINB, BK_BACK + 0.4f, 0.95f); int a = (int)(wd_sx(TINB - 8.55f) + 0.5f), b = (int)(wd_sx(TINB + 8.55f) + 0.5f), y0 = (int)(wd_sy(BK_BACK + 0.4f - 14.8f) + 0.5f), y1 = (int)(wd_sy(BK_BACK + 0.4f) + 0.5f);
    for (int y = y0 < 0 ? 0 : y0; y < y1 && y < TH; y++) for (int x = a < 0 ? 0 : a; x < b && x < TW; x++) tk_fb[y][x] = wd_dk(tk_fb[y][x]);
}

/* the basket hangs from her paw by its handle: where its foot is */
#define BKS 0.92f
#define BKH (15.8f * BKS)
#define SXE 65.5f                        /* where Sunny stands for the egg */
static float tugs(float t) { return bump(t, 48.18f, 0.22f) + bump(t, 48.46f, 0.20f); }
static void basket_at(float t, float *x, float *y) {
    if (t < 45) { float up = k_ease(t, T_UP + 0.10f, T_UP + 0.34f), on = k_ease(t, T_UP + 0.32f, T_UP + 0.58f); *x = lerp(33.5f, 44, on); *y = lerp(lerp(12, -20.5f, up), BK_ON + 0.4f, on) - 2.0f * sinf(SP_PI * on) + wd_spring(t * 30, (T_UP + 0.58f) * 30, -0.8f, 0.9f, 0.25f) * (t > T_UP + 0.58f); return; }
    float out = k_ease(t, 45.75f, 46.30f), fall = seg(t, T_GO, T_GO + 0.09f); *x = 44 + 4 * out + 1.1f * tugs(t) * (t < T_GO); *y = lerp(BK_ON + 0.4f - 2.2f * out - 1.2f * sinf(SP_PI * out), BK_ON + 0.4f, fall) + wd_spring(t * 30, (T_GO + 0.09f) * 30, -0.7f, 0.9f, 0.25f) * (t > T_GO + 0.09f);
}

/* ================================================================ NANA PUDDIN */
#define NFUR PAL_PAINT(PAINT_BONE, 2)
#define NCARD PAL_PAINT(PAINT_LAVENDER, 1)
static void nana_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm(f), x = 16; int face = 0;
    pose_rest(p, x, -12); p->plant = 1; act_idle(p, f, 32, 0.14f); p->eyes = EY_DOT; p->lid = 0.10f; p->smile = 0.35f; p->mshape = MO_SMILE; p->armL = p->armR = 0.42f; p->pawL = p->pawR = PW_MITT;
    float talk = nana_talk(t);
    if (G0 < 4.1f) {                                                     /* she wipes her paws on her apron; then there is a judge */
        float up = seg(t, 3.2f, 3.45f), w = (1 - up) * sinf(t * 17); act_focus(p, -0.35f * up, -0.55f * up, 0.75f * (1 - up), 1); p->turn = -0.2f * up;
        rig_contact(p, 0, x - 3.6f, -21.0f + 1.3f * w, 1, 1); rig_contact(p, 1, x + 3.6f, -21.0f - 1.3f * w, 1, -1);
    } else if (G0 < 5.1f) { x = 21; p->x = x; p->turn = -0.35f; act_focus(p, -0.45f, -0.75f, 0.10f, 1); p->smile = 0.55f; p->browL = p->browR = 0.35f; rig_contact(p, 0, x - 2.0f, -21.5f, 1, 1); rig_contact(p, 1, x + 2.0f, -21.0f, 1, -1); }
    else if (G0 < 13.4f) {                                               /* pinching up the crimp of the other pie. She never looks up */
        float stop = seg(t, 10.55f, 10.75f), k = (1 - stop) * sinf(t * 9.5f), last = bump(t, 12.60f, 0.34f), soft = seg(t, 11.1f, 11.5f);
        x = 23.5f; p->x = x; p->turn = 0.10f; act_focus(p, 0.20f, 0.30f, 0.85f, 1); p->head_dy = 1.0f + 0.5f * soft; p->head_tilt = 0.05f + 0.05f * soft; p->smile = 0.35f - 0.10f * soft; p->lid = 0.30f + 0.12f * soft; p->blink = fmaxf(p->blink, bump(t, 10.75f, 0.2f)); face = 1;
        rig_contact(p, 0, PIE2 - 6.8f, -18.0f - 0.7f * fmaxf(0, k) - 0.8f * last, 1, 1); rig_contact(p, 1, PIE2 + 6.4f, -18.0f - 0.7f * fmaxf(0, -k) - 0.8f * last, 1, -1); p->pawL = p->pawR = PW_HOLD;
    } else if (G0 < 22.5f) {                                             /* the muffins */
        x = 27; p->x = x; float pat = fa_beat(t, 15.5f, 15.6f, 16.25f, 16.45f), sweep = fa_beat(t, 16.45f, 16.7f, 17.45f, 17.7f), ask = fa_beat(t, T_ASK, T_ASK + 0.22f, 18.95f, 19.15f), forgot = fa_beat(t, T_FORGOT - 0.08f, T_FORGOT + 0.14f, 20.05f, 20.25f), far = fa_beat(t, T_ALWAYS - 0.02f, T_ALWAYS + 0.3f, 21.25f, 21.5f);
        p->turn = 0.40f - 0.25f * forgot - 0.35f * far; act_focus(p, 0.45f - 0.35f * forgot - 0.55f * far, 0.70f - 0.9f * forgot - 1.0f * far, 0.30f * (1 - ask) - 0.55f * forgot - 0.55f * far + 0.35f * sweep, 1);
        p->head_tilt = 0.08f * ask * sinf((t - T_ASK) * 11) - 0.10f * forgot - 0.05f * far; p->browL = p->browR = 0.25f + 0.35f * ask + 0.2f * forgot; p->blink = fmaxf(p->blink, 0.9f * fa_beat(t, T_ASK + 0.05f, T_ASK + 0.15f, 18.7f, 18.8f)); p->smile = 0.55f - 0.35f * far; p->sq *= 1 + 0.03f * bump(t, T_ASK, 0.3f) - 0.02f * forgot;
        float w1 = fmaxf(fmaxf(pat, sweep), ask), hx = x + 14, hy = -17.0f; if (sweep > 0) { hx = lerp(x + 11, x + 17, seg(t, 16.7f, 17.4f)); hy = -21.5f - 1.5f * sinf((t - 16.7f) * 9); } if (ask > 0) { hx = x + 11.0f; hy = -27.0f; }
        rig_contact(p, 1, hx, hy, w1, -1); p->pawR = ask > 0.3f || sweep > 0.3f ? PW_PALM : PW_MITT; rig_contact(p, 0, ask > forgot ? x - 11.0f : x - 10.2f, ask > forgot ? -27.0f : -32.5f, fmaxf(ask, forgot), 1); p->pawL = ask > 0.3f ? PW_PALM : PW_MITT;
    } else if (G0 < 27.4f) {                                             /* by ear, like a wine expert */
        x = 27; p->x = x; float eyes = seg(t, T_BTN - 0.16f, T_BTN - 0.06f), nod = bump(t, T_B1 + 0.1f, 0.28f) + bump(t, T_B1 + T_STEP + 0.1f, 0.28f), cup = 1 - seg(t, 25.85f, 26.05f), look = seg(t, 26.1f, 26.25f), paw = seg(t, T_GAP, T_GAP + 0.17f), away = seg(t, 27.05f, 27.2f);
        p->turn = -0.10f + 0.3f * eyes * (1 - look); act_focus(p, -0.12f + 0.45f * eyes * (1 - look), 0.55f * eyes * (1 - look) - 0.30f * look + 0.35f * away, 0.75f * look * (1 - away) - 0.1f * away, 1); p->blink = 1 - eyes; p->head_dy = 1.1f * nod - 0.5f * (1 - eyes); p->head_tilt = 0.09f * (1 - eyes) + 0.05f * nod - 0.03f * eyes; p->browL = p->browR = 0.5f * (1 - eyes) + 0.35f * bump(t, T_BTN - 0.15f, 0.5f); p->smile = 0.45f - 0.2f * eyes + 0.35f * away;
        rig_contact(p, 1, x + 11.8f, -31.0f, cup, -1); p->pawR = PW_PALM; rig_contact(p, 0, lerp(x - 6.5f, x - 3.6f, paw) + 0.5f * sinf(t * 21) * paw * (1 - away), lerp(-17.5f, -21.9f, paw), 1, 1);
    } else if (G0 < 33.5f) {                                             /* there it is. A little late */
        x = 27; p->x = x; float glad = seg(t, T_THERE, T_THERE + 0.12f), hop = bump(t, T_THERE + 0.02f, 0.30f), wag = fa_beat(t, T_MIND - 0.08f, T_MIND + 0.12f, 31.95f, 32.2f);
        p->turn = 0.42f; act_focus(p, 0.5f, 0.8f, 0.15f, 1); p->eyes = glad > 0.5f && wag < 0.5f ? EY_HAPPY : EY_DOT; p->smile = 0.8f; p->browL = p->browR = 0.5f * glad; p->sq *= 1 + 0.06f * hop; p->lift = 2.2f * hop; p->head_tilt = 0.10f * glad - 0.12f * wag; p->blush = 0.4f;
        rig_contact(p, 0, x + 1.5f, -23.0f - 1.0f * hop, 1 - 0.0f * wag, 1); rig_contact(p, 1, lerp(x + 4.5f, x + 13, wag), lerp(-23.0f - 1.0f * hop, -28.5f, wag) + 0.9f * sinf(t * 15) * wag, 1, -1); p->pawR = wag > 0.4f ? PW_POINT : PW_MITT;
    } else if (G0 < 35.6f) {                                             /* both pies, one on each paw */
        float dip = bump(t, T_LIFT - 0.18f, 0.24f), up = k_back(t, T_LIFT, T_LIFT + 0.23f, 1.3f) * (1 - seg(t, T_BUMP + 0.02f, T_BUMP + 0.18f)), hip = bump(t, T_BUMP - 0.10f, 0.20f), clap = seg(t, T_CLAP - 0.12f, T_CLAP);
        p->turn = 0; act_focus(p, 0, 0.0f, 0.25f - 0.75f * seg(t, T_BUMP + 0.05f, T_BUMP + 0.15f) + 0.9f * clap, 1); p->sq *= 1 - 0.07f * dip + 0.05f * up - 0.07f * hip + 0.05f * bump(t, T_BUMP + 0.08f, 0.2f); p->hips = 2.0f * hip; p->smile = 0.55f; p->browL = p->browR = 0.35f * up;
        rig_contact(p, 0, lerp(lerp(x - 9, x - 13.2f, up), x - 6.8f, clap), lerp(lerp(-16.5f, -24.5f, up), -23.6f, clap), 1, 1); rig_contact(p, 1, lerp(lerp(x + 9, x + 13.2f, up), x + 6.8f, clap), lerp(lerp(-16.5f, -24.5f, up), -23.6f, clap), 1, -1); p->pawL = p->pawR = PW_PALM; face = 1;
    } else if (G0 < 42.0f) {                                             /* the crimp off the A-plus */
        float go = k_ease(t, 36.95f, 37.75f), reach = seg(t, T_CRIMP - 0.02f, T_CRIMP + 0.25f) * (1 - seg(t, T_SNAP + 0.05f, T_SNAP + 0.35f)), put = seg(t, T_SNAP + 0.05f, T_SNAP + 0.40f) * (1 - seg(t, 37.0f, 37.25f)), out = seg(t, 37.5f, 37.95f) * (1 - seg(t, T_GIVE + 0.55f, T_GIVE + 0.85f)), tap = fa_beat(t, 38.35f, 38.6f, 39.15f, 39.4f), wait = fa_beat(t, 40.4f, 40.7f, 45, 46);
        x = lerp(16, 28, go); p->x = x; p->lift = 1.0f * fabsf(sinf(go * SP_PI * 3)) * (go > 0.01f && go < 0.99f); p->hips = 1.2f * sinf(go * SP_PI * 3); p->turn = -0.30f * reach + 0.42f * go; act_focus(p, -0.40f * reach + 0.45f * go, -0.6f * reach + 0.3f * put + 0.75f * go * (1 - tap * 0.4f), 0.70f * reach + 0.75f * put + 0.45f * tap + 0.05f, 1);
        p->smile = 0.5f + 0.2f * wait; p->browL = p->browR = 0.2f + 0.3f * out; p->sq *= 1 - 0.05f * bump(t, T_SNAP - 0.08f, 0.16f) + 0.03f * bump(t, T_SNAP + 0.04f, 0.2f); p->lean = -0.10f * reach + 0.10f * out;
        rig_contact(p, 0, reach > 0.01f ? lerp(x - 6, 1.2f, reach) : put > 0.01f ? lerp(x - 6, x + 5.5f, put) : tap > 0.01f ? lerp(x - 6, x + 10.0f, tap) : x - 6, reach > 0.01f ? lerp(-20, -17.3f, reach) : put > 0.01f ? lerp(-20, -24.5f, put) : tap > 0.01f ? lerp(-20, -21.4f - 1.2f * bump(t, 38.62f, 0.2f) - 1.2f * bump(t, 38.9f, 0.2f), tap) : -20 + 1.0f * wait, 1, 1); p->pawL = tap > 0.4f ? PW_POINT : PW_HOLD;
        rig_contact(p, 1, lerp(x + 9, x + 15, out), lerp(-20.5f, -18.8f, out), 1, -1); p->pawR = PW_PALM; if (t > T_GIVE + 0.6f) { p->pawR = PW_MITT; rig_contact(p, 1, lerp(x + 15, x + 6, seg(t, T_GIVE + 0.6f, T_GIVE + 0.95f)), lerp(-18.8f, -20, seg(t, T_GIVE + 0.6f, T_GIVE + 0.95f)), 1, -1); }
    } else if (G0 < 44.2f) {                                             /* down behind the counter, and up with the basket */
        x = 26; p->x = x; float in = 1 - k_back(t, T_UP, T_UP + 0.26f, 1.2f), bx, by, down = seg(t, T_UP + 0.60f, T_UP + 0.85f); basket_at(t, &bx, &by); p->y = -12 + 26 * in; p->lean = -0.16f * bump(t, T_UP + 0.12f, 0.42f) + 0.07f * seg(t, T_UP + 0.45f, T_UP + 0.62f); p->sq *= 1 + 0.05f * bump(t, T_UP + 0.1f, 0.25f) + wd_spring(t * 30, (T_UP + 0.26f) * 30, -0.05f, 0.7f, 0.2f);
        p->turn = 0.34f; act_focus(p, 0.40f, 0.65f + 0.15f * down, 0.25f - 0.15f * down, 1); p->smile = 0.45f; p->browL = p->browR = 0.3f; p->blink = 0;
        rig_contact(p, 1, lerp(x + 9, bx, seg(t, T_UP + 0.12f, T_UP + 0.26f)), lerp(p->y - 9, by - BKH, seg(t, T_UP + 0.12f, T_UP + 0.26f)), 1, -1); rig_contact(p, 0, x - 3, p->y - 8.5f, 1, 1); p->pawR = PW_HOLD;
    } else if (G0 < 48.9f) {                                             /* she holds it out. She doesn't let go. Then she does */
        x = 26; p->x = x; float bx, by, out = seg(t, 45.75f, 46.35f), hold = fa_beat(t, 48.10f, 48.24f, T_GO - 0.02f, T_GO + 0.08f), gone = seg(t, T_GO + 0.06f, T_GO + 0.26f), tug = tugs(t); basket_at(t, &bx, &by);
        p->turn = 0.40f; act_focus(p, 0.45f, 0.72f, 0.42f - 0.42f * seg(t, 46.55f, 46.7f) + 0.70f * hold - 0.20f * gone, 1); p->lean = 0.10f * out - 0.04f * gone + 0.03f * tug; p->smile = 0.42f - 0.36f * hold; if (hold > 0.5f) p->mshape = MO_FLAT; p->browL = 0.2f + 0.30f * hold; p->browR = 0.2f + 0.12f * hold; p->scowl = -0.35f * hold; p->head_tilt = 0.06f * hold; p->head_dy = 0.8f * hold; p->sq *= 1 - 0.03f * seg(t, T_GO, T_GO + 0.2f); p->blink = bump(t, 47.88f, 0.2f);
        rig_contact(p, 1, lerp(t < T_GO ? bx : 48, x + 8, gone), lerp(t < T_GO ? by - BKH : -30.4f, -20.5f, gone), 1, -1); p->pawR = t < T_GO ? PW_HOLD : gone < 0.5f ? PW_SPREAD : PW_MITT; rig_contact(p, 0, x - 3, -20.5f, 1, 1);
    } else {                                                             /* bright, a fib; and then the brightness falls out */
        x = 26; p->x = x; float horns = fa_beat(t, 49.95f, 50.15f, 51.30f, 51.48f), ha = bump(t, T_HA - 0.05f, 0.42f), wave = fa_beat(t, 52.0f, 52.15f, 52.85f, 53.05f), fall = seg(t, T_OUTM + 0.02f, T_MOST + 0.15f), tuck = seg(t, T_TUCK - 0.20f, T_TUCK), two = bump(t, T_TUCK + 0.02f, 0.18f) + bump(t, T_TUCK + 0.24f, 0.18f);
        p->turn = 0.34f - 0.10f * fall + 0.10f * tuck; act_focus(p, 0.42f - 0.30f * fall + 0.28f * tuck, 0.75f - 0.95f * fall * (1 - tuck), -0.05f + 0.70f * fall, 1); p->eyes = ha > 0.2f || (t > T_HA && t < T_OUTM - 0.1f) ? EY_HAPPY : EY_DOT;
        p->sq *= 1 + 0.03f * bump(t, T_LAST, 0.3f) + 0.05f * ha - 0.035f * fall; p->head_dy = -0.9f * ha + 1.0f * fall; p->head_tilt = 0.07f * horns * sinf(t * 9) - 0.10f * ha + 0.07f * fall; p->smile = 0.75f - 0.75f * fall; if (fall > 0.6f) p->mshape = MO_FLAT; p->browL = p->browR = 0.45f * (1 - fall) + 0.15f * fall; p->scowl = -0.45f * fall; p->lid = 0.08f + 0.18f * fall; p->lean = 0.09f * tuck;
        float wx = x + 12.0f + 1.8f * sinf(t * 16) * wave; rig_contact(p, 0, horns > 0 ? lerp(x - 3, x - 11.0f, horns) : x - 3, horns > 0 ? lerp(-20.5f, -30.0f - 1.3f * sinf(t * 15), horns) : -20.5f, 1, 1); p->pawL = horns > 0.4f ? PW_SPREAD : PW_MITT;
        rig_contact(p, 1, tuck > 0 ? lerp(x + 7, x + 15.5f, tuck) : wave > 0 ? lerp(x + 7, wx, wave) : horns > 0 ? lerp(x + 7, x + 11.0f, horns) : x + 7, tuck > 0 ? lerp(-20, -21.5f - 0.9f * two, tuck) : wave > 0 ? lerp(-20, -28.5f, wave) : horns > 0 ? lerp(-20, -30.0f + 1.3f * sinf(t * 15), horns) : -20, 1, -1); p->pawR = wave > 0.4f ? PW_PALM : horns > 0.4f ? PW_SPREAD : PW_MITT;
        p->blink = fmaxf(p->blink, bump(t, T_MOST - 0.18f, 0.2f)); if (t > T_MOST) talk *= 0.6f;
    }
    (void)face; if (talk > 0.02f) { p->mouth = talk; p->mshape = MO_OPEN; }
}
/* four buttonholes on her cardigan, and three buttons */
static void buttons(float s, float turn) {
    for (int i = 0; i < 4; i++) {
        float x = rig_body_x - 5.3f * s + 0.55f * turn * s, y = rig_body_y - 3.6f * s + i * 1.9f * s;
        if (i == 2) { wd_line(x, y, x + 0.5f * s, y + 0.75f * s, 0.16f * s, PAL_PAINT(PAINT_HONEY, 0)); wd_line(x + 0.5f * s, y + 0.75f * s, x + 0.15f * s, y + 1.2f * s, 0.16f * s, PAL_PAINT(PAINT_HONEY, 0)); continue; }      /* a loose thread */
        wd_blob_ol(x, y, 0.72f * s, 0.72f * s, 0, PAL_PAINT(PAINT_HONEY, 2), SP_INK, WB_OUT); if (wd_z * s > 5) for (int q = -1; q <= 1; q += 2) wd_blob(x + q * 0.24f * s, y, 0.13f * s, 0.13f * s, 0, SP_INK, 0);
    }
}
static void nana(float t) { Skin k = sk_nana(); Pose p; rig_shadow = 0; rig_play(&k, nana_pose, NULL, t * 30, &p); buttons(1, p.turn); }
/* her paw and her cuff once more, over what she is holding. far = the sleeve reaches further than an arm */
static void paw_over(int h, float x, float y) {
    float hx = rig_hand_x[h], hy = rig_hand_y[h], c = cosf(rig_hand_a[h]), d = sinf(rig_hand_a[h]), sx = hx - c * 5.0f, sy = hy - d * 5.0f, dx = x - sx, dy = y - sy, L = sqrtf(dx * dx + dy * dy) + 0.01f; dx /= L; dy /= L;
    wd_line(sx, sy, x - dx * 1.6f, y - dy * 1.6f, 4.3f, SP_INK); wd_line(sx, sy, x - dx * 1.6f, y - dy * 1.6f, 3.4f, NCARD); wd_blob_ol(x - dx * 2.0f, y - dy * 2.0f, 0.9f, 2.0f, atan2f(dy, dx), PAL_PAINT(PAINT_LAVENDER, 2), SP_INK, WB_OUT); wd_blob_ol(x, y, 2.2f, 2.0f, atan2f(dy, dx), NFUR, SP_INK, WB_OUT | WB_SHADE);
}
static void paw_here(int h) { paw_over(h, rig_hand_x[h], rig_hand_y[h]); }

/* ================================================================ SUNNY */
static float cheeks(float t) { return bump(t, T_B1, 0.30f) + bump(t, T_B1 + T_STEP, 0.32f) + bump(t, T_B1 + 2 * T_STEP, 0.40f); }
static void sunny_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm(f); pose_rest(p, SX, 3); p->plant = 1; act_idle(p, f, 81, 0.12f); p->eyes = EY_DOT; p->mshape = MO_FLAT; p->turn = -0.42f; p->armL = p->armR = 0.40f; p->browL = p->browR = 0.15f;
    if (G0 < 4.1f) { act_focus(p, -0.5f, -0.75f, 0.05f, 1); return; }
    if (G0 < 22.5f) {                                                    /* the tray, her, the tray */
        float her = fa_beat(t, 17.5f, 17.62f, 20.9f, 21.05f), key = bump(t, 16.05f, 0.5f), sink = seg(t, T_FORGOT + 0.1f, T_FORGOT + 0.5f), far = seg(t, 20.75f, 21.0f);
        act_focus(p, -0.5f, -0.80f, lerp(0.35f, -0.45f, her), 1); p->ears = 1 + 0.18f * key - 0.28f * sink - 0.12f * far; p->browL = p->browR = 0.15f + 0.35f * key + 0.2f * her; p->head_tilt = -0.05f * sink; p->head_dy = 0.5f * far; p->blink = fmaxf(p->blink, bump(t, 19.75f, 0.2f)); return;
    }
    if (G0 < 27.0f) {                                                    /* three bites, fifteen frames apart */
        float u = (t - T_B1) / T_STEP, k = floorf(u), v = u - k; int on = u < 3; float chew = cheeks(t), mx = SX - 1.6f, my = -10.6f, tx = TRAY + 8.0f, ty = -15.5f, w;
        w = !on ? 1 : u < 0 ? seg(t, T_B1 - 0.22f, T_B1 - 0.02f) : fmaxf(1 - seg(v, 0.18f, 0.42f), seg(v, 0.62f, 0.94f)); float out = fa_beat(t, T_OUT - 0.24f, T_OUT - 0.14f, T_OUT, T_OUT + 0.02f), got = seg(t, T_OUT, T_OUT + 0.2f);
        act_focus(p, -0.40f, -0.45f - 0.3f * (1 - w), 0.35f + 0.35f * (1 - w) - 0.25f * chew, 1); p->sq *= 1 - 0.045f * bump(t, T_B1, 0.16f) - 0.065f * bump(t, T_B1 + T_STEP, 0.16f) - 0.09f * bump(t, T_B1 + 2 * T_STEP, 0.18f); p->ears = 1 + 0.10f * bump(t, T_B1, 0.25f) + 0.18f * bump(t, T_B1 + T_STEP, 0.25f) + 0.28f * bump(t, T_B1 + 2 * T_STEP, 0.3f) - 0.15f * got; p->blink = fmaxf(bump(t, T_B1 - 0.02f, 0.14f), fmaxf(bump(t, T_B1 + T_STEP - 0.02f, 0.14f), bump(t, T_B1 + 2 * T_STEP - 0.02f, 0.20f))); p->blush = 0.5f * chew;
        p->mouth = 0.55f * (on ? seg(v, 0.80f, 0.95f) + (u < 0 ? seg(t, T_B1 - 0.12f, T_B1 - 0.03f) : 0) : 0) + 0.45f * out; p->mshape = p->mouth > 0.1f ? MO_OPEN : t > T_B1 + 1.05f && t < T_OUT ? MO_WOBBLE : MO_FLAT; p->browL = 0.2f + 0.4f * seg(t, T_BTN - 0.1f, T_BTN); p->browR = 0.2f + 0.15f * got;
        rig_contact(p, 0, lerp(tx, mx - 3.5f, w), lerp(ty, my, w), 1, 1); rig_contact(p, 1, lerp(SX + 2, mx + 3.5f, on ? w : 1 - got), lerp(-7, my, on ? w : 1 - got), 1, -1); p->pawL = p->pawR = PW_HOLD;
        if (got > 0) { float her = seg(t, 26.22f, 26.32f); rig_contact(p, 0, lerp(mx - 3.5f, SX - 9.0f, got), lerp(my, -16.6f, got), 1, 1); act_focus(p, -0.35f, -0.75f * got, 0.35f * (1 - got) - 0.10f * got - 0.45f * her, 1); p->pupil = 0.25f * got * (1 - her); p->blink = bump(t, 26.18f, 0.14f); } return;
    }
    if (G0 < 29.9f) {                                                    /* the fourth: close. After the crunch nothing moves but the ears */
        float in = seg(t, T_FOUR, T_FOUR + 0.2f), ant = seg(t, T_CRUNCH - 0.10f, T_CRUNCH - 0.02f), hit = seg(t, T_CRUNCH, T_CRUNCH + 0.034f), key = seg(t, T_KEY - 0.01f, T_KEY), calm = seg(t, T_THERE - 0.05f, T_THERE + 0.2f), look = seg(t, T_KEY + 0.25f, T_KEY + 0.34f);
        p->blink = 0; p->step = 1; p->turn = -0.22f; act_focus(p, -0.25f, -0.25f * (1 - hit) - 0.15f * look, 0.45f * (1 - hit) + 0.45f * look, 1); p->sq *= 1 - 0.10f * bump(t, T_CRUNCH, 0.14f); p->ears = 0.85f + 0.55f * hit - 0.25f * calm; p->pupil = -0.75f * hit + 0.55f * calm; p->eyes = hit > 0.5f && !calm ? EY_WIDE : EY_DOT; p->browL = p->browR = 0.15f + 0.55f * hit - 0.2f * calm; p->mouth = 0.6f * ant * (1 - hit); p->mshape = p->mouth > 0.1f ? MO_OPEN : MO_FLAT; p->browL -= 0.25f * in * (1 - hit);
        float my = lerp(-7.5f, -10.4f, in); rig_contact(p, 0, SX - 5.0f, my, 1, 1); rig_contact(p, 1, SX + 2.8f, my, 1, -1); p->pawL = p->pawR = PW_HOLD; (void)key; return;
    }
    if (G0 < 33.5f) {                                                    /* the key, and she knew all along */
        float up = 1, her = fa_beat(t, 30.55f, 30.67f, 31.6f, 31.75f), teeth = fa_beat(t, 31.35f, 31.5f, 31.95f, 32.1f); act_focus(p, -0.45f, -0.62f, lerp(0.05f, -0.40f, her), 1); p->smile = 0.35f; p->mshape = teeth > 0.3f ? MO_GRIN : MO_SMILE; p->ears = 1.05f; p->browL = p->browR = 0.35f; p->pupil = 0.2f; p->blink = fmaxf(p->blink, bump(t, 30.42f, 0.2f)); rig_contact(p, 0, SX - 9.4f, -17.0f * up, 1, 1); p->pawL = PW_HOLD; return;
    }
    if (G0 < 42.0f) {                                                    /* fed */
        float want = seg(t, 38.6f, 38.9f), take = seg(t, T_GIVE - 0.25f, T_GIVE + 0.05f), in = seg(t, T_GIVE + 0.55f, T_GIVE + 0.9f), eat = seg(t, T_EAT - 0.1f, T_EAT + 0.05f), chew = seg(t, T_EAT + 0.05f, T_EAT + 0.1f), crack = bump(t, T_SNAP, 0.4f);
        act_focus(p, -0.48f, lerp(-0.85f, -0.35f, in), 0.15f + 0.25f * want + 0.25f * in, 1); p->ears = 1 + 0.15f * crack + 0.08f * in; p->browL = p->browR = 0.2f + 0.2f * want; p->smile = 0.35f * chew; p->mouth = 0.5f * eat * (1 - chew); p->mshape = p->mouth > 0.1f ? MO_OPEN : chew > 0.5f ? MO_SMILE : MO_FLAT; p->sq *= 1 - 0.025f * fabsf(sinf((t - T_EAT) * 13)) * chew; p->blush = 0.5f * chew; p->eyes = chew > 0.5f ? EY_HAPPY : EY_DOT;
        rig_contact(p, 1, lerp(lerp(SX + 4, SX - 7.5f, take), SX - 1.0f, in), lerp(lerp(-5, -11.5f, take), -8.2f, in), 1, -1); rig_contact(p, 0, lerp(lerp(lerp(SX - 6, SX - 10.0f, take), SX - 5.5f, in), SX - 3.2f, eat), lerp(lerp(lerp(-5, -12.0f, take), -9.4f, in), -11.6f, eat), 1, 1); p->pawL = p->pawR = PW_HOLD; return;
    }
    if (G0 < 44.2f) { act_focus(p, -0.48f, -0.78f, 0.25f - 0.35f * seg(t, T_UP + 0.1f, T_UP + 0.3f), 1); p->ears = 1 + 0.2f * bump(t, T_UP + 0.12f, 0.4f); p->browL = p->browR = 0.15f + 0.3f * seg(t, T_UP + 0.1f, T_UP + 0.25f); rig_contact(p, 1, SX + 1, -6.5f, 1, -1); p->pawR = PW_HOLD; p->blink = 0; return; }
    float bx, by, take = G0 > 48.9f ? 1 : seg(t, T_HOLD - 0.3f, T_HOLD), look = fa_beat(t, 46.5f, 46.62f, 47.3f, 47.42f), tug = tugs(t), got = G0 > 48.9f ? 1 : seg(t, T_GO, T_GO + 0.2f), her = fa_beat(t, 48.30f, 48.38f, T_GO, T_GO + 0.1f); basket_at(t, &bx, &by);
    float dem = fa_beat(t, 50.75f, 50.87f, 51.6f, 51.72f), most = seg(t, T_MOST + 0.25f, T_MOST + 0.6f); int last = G0 > 48.9f;
    act_focus(p, -0.46f, last ? -0.72f : -0.78f, last ? -0.35f + 0.75f * dem + 0.70f * most * (1 - dem) : 0.20f - 0.60f * look - 0.55f * her + 0.15f * got, 1); if (!last) p->blink = bump(t, 47.05f, 0.17f);
    p->ears = 1 + 0.10f * look + 0.12f * bump(t, 50.8f, 0.4f) - 0.35f * most; p->browL = p->browR = 0.2f + 0.3f * look + 0.25f * dem + 0.2f * her; p->lean = -0.04f * take + 0.06f * tug * (1 - got); p->sq *= 1 - 0.03f * bump(t, T_GO + 0.05f, 0.22f); if (last && t > 51.75f && t < T_OUTM + 0.1f) { p->smile = 0.3f; p->mshape = MO_SMILE; }
    rig_contact(p, 0, lerp(SX - 7, bx + 6.6f, take), lerp(-4, by - 1.6f, take), 1, 1); p->pawL = PW_HOLD; rig_contact(p, 1, lerp(SX + 6, SX - 1.5f, got), lerp(-3, -7.2f, got), 1, -1);
}
static void sunny(float t) { Skin k = sk_sunny(); k.s = SCALE; rig_shadow = PAL_RAMP(RAMP_WOOD, 4); rig_play(&k, sunny_pose, NULL, t * 30, NULL); }
static void sunny_paw(int h) { wd_blob_ol(rig_hand_x[h], rig_hand_y[h], 1.9f, 1.75f, 0, PAL_PAINT(PAINT_BONE, 2), SP_INK, WB_OUT | WB_SHADE); }
static void case_down(int page) { sp_case_on(77.5f, 5, 0.95f, 0); if (page) wd_quad(72.6f, -3.4f, 76.9f, -4.1f, 77.2f, -1.6f, 73.0f, -1.0f, PAL_UI_CREAM, SP_INK); }

/* ================================================================ THE MAYOR, judging */
static void giggs(float f, Mayor *m, void *ctx) {
    (void)ctx; float t = tm(f); mayor_default(m, -15, 0, 1, f); m->blink = 0; m->fan = 0.45f; m->flutter = 0.12f; m->expr = MX_HAPPY; m->look_x = 0.4f; m->armR = 0.7f; m->armL = 0.5f;
    if (G0 < 4.1f) {
        float tot = 68.0f, u = wd_clamp01((t - 1.55f) / (T_ARR - 1.55f)), d = tot * (u + 0.10f * sinf(2 * SP_PI * u) / (2 * SP_PI)); m->x = -15 - tot; mayor_act_walk(m, d, tot); m->fan = 0.7f; m->armR = 1.9f + 0.12f * sinf(t * 14) * (u < 1); m->brow_up = 0.5f; m->expr = MX_SMUG;
        m->look_x = 0.5f; m->look_y = 0.4f * seg(t, 3.6f, 3.8f); m->squash = 1 + wd_spring(f, T_ARR * 30, -0.06f, 0.6f, 0.2f); return;
    }
    if (G0 < 5.1f) { float dip = fa_beat(t, 4.25f, T_DIP, T_DIP + 0.08f, T_BITE - 0.05f), bite = seg(t, T_BITE - 0.04f, T_BITE), melt = seg(t, T_BITE + 0.06f, T_BITE + 0.2f); m->lean = 0.20f * dip; m->head_dy = 1.6f * dip; m->look_y = 0.7f * (1 - melt); m->look_x = 0.7f; m->mouth = 0.75f * seg(t, T_BITE - 0.2f, T_BITE - 0.06f) * (1 - bite); m->expr = melt > 0.3f ? MX_HAPPY : MX_NEUTRAL; m->blink = melt; m->squash = 1 - 0.05f * bump(t, T_BITE, 0.14f) + 0.05f * melt; m->head_tilt = -0.10f * melt; m->fan = 0.45f + 0.5f * melt; m->flutter = 0.12f + 0.4f * melt; m->brow_up = 0.8f * melt; return; }
    /* the second card. Lightly, too lightly */
    float ask = fa_beat(t, T_AND - 0.1f, T_AND + 0.1f, 9.7f, 9.9f), who = fa_beat(t, T_WHO - 0.05f, T_WHO + 0.2f, 11.2f, 11.4f), heard = seg(t, 12.35f, 12.55f), up = seg(t, T_OFF - 0.02f, T_OFF + 0.09f), run = t < T_OFF + 0.09f ? 0 : (t - T_OFF - 0.09f);
    m->front = 0.10f; m->lean = 0.24f * (1 - up) - 0.05f * up; m->head_dx = 1.5f * (1 - up); m->head_tilt = 0.10f * who - 0.06f * ask; m->expr = heard > 0.5f ? MX_WORRY : who > 0.4f || ask > 0.4f ? MX_GRIN : MX_FIXED; m->look_x = 0.75f - 1.0f * ask; m->look_y = 0.45f * (1 - who) - 0.45f * ask; m->brow_up = 0.4f * ask + 0.8f * who + 0.5f * heard; m->mouth = mayor_talk(t); m->sweat = seg(t, 12.0f, 12.2f); m->squash = 1 - 0.07f * bump(t, T_OFF - 0.12f, 0.16f) + 0.08f * bump(t, T_OFF + 0.02f, 0.2f); m->armL = 0.5f; m->fan = 0.45f - 0.35f * heard; m->still = heard * (1 - up);
    if (run > 0) { float d = 150 * run * run + 26 * run; m->x += 0; mayor_act_hurry(m, d, 0); m->y += 5 * seg(run, 0, 0.35f); m->lean = 0.20f; m->flutter = 0.6f; m->look_x = 0.9f; m->look_y = -0.1f; }
}
static void rosette(float dx) {                                          /* JUDGE. On his bow tie */
    float x = mayor_head_x + dx, y = mayor_head_y + 10.6f;
    for (int k = 0; k < 2; k++) wd_quad(x + (k ? 0.2f : -2.0f), y + 1, x + (k ? 2.0f : -0.2f), y + 1, x + (k ? 2.8f : -1.0f), y + 5.2f, x + (k ? 1.0f : -2.8f), y + 5.2f, PAL_PAINT(PAINT_SKY, 1), SP_INK);
    for (int q = 0; q < 2; q++) for (int k = 0; k < 8; k++) { float a = k * SP_PI / 4; wd_blob(x + cosf(a) * 2.1f, y + sinf(a) * 2.1f, q ? 1.2f : 1.6f, q ? 1.2f : 1.6f, 0, q ? PAL_PAINT(PAINT_SKY, 2) : SP_INK, 0); }
    wd_blob_ol(x, y, 1.7f, 1.7f, 0, PAL_UI_GOLD, SP_INK, WB_OUT | WB_SHADE);
}
static void little_fork(float x, float y, float a, int bit) {            /* (x, y) = in his hand; a = where the tines point */
    float c = cosf(a), d = sinf(a), ex = x + c * 5.0f, ey = y + d * 5.0f;
    for (int q = 0; q < 2; q++) { float w = q ? 0.55f : 1.15f; uint8_t k = q ? PAL_WHITE : SP_INK; wd_line(x - c * 2.0f, y - d * 2.0f, ex, ey, w, k); wd_line(ex - d * 0.9f, ey + c * 0.9f, ex + d * 0.9f, ey - c * 0.9f, w, k); for (int i = -1; i <= 1; i++) wd_line(ex - d * i * 0.9f, ey + c * i * 0.9f, ex - d * i * 0.9f + c * 2.0f, ey + c * i * 0.9f + d * 2.0f, w * 0.8f, k); }
    if (bit) wd_blob_ol(ex + c * 1.6f, ey + d * 1.6f, 1.7f, 1.4f, a, PAL_PAINT(PAINT_CARAMEL, 2), SP_INK, WB_OUT | WB_SHADE);
}
static void his_card(const Mayor *m) { sp_clipboard(m->x - 6.0f * m->flip, m->y - 17, 0.92f, -0.12f, 0, 1, 2); }      /* under the far wing, behind him */

/* ================================================================ the shots */
SHOT(a_card, { CUT sp_festival_card(5, 99, 1, seg(ta, 0.35f, 0.60f)); })

static void tent_shot(float t) {
    wd_cam(-6, -33, 1.5f); bk_tent(t, 0); SX = 66; nana(t); bk_counter(); goods(t, S_TIN, 0, 0); case_down(0); sunny(t);
    Mayor m; mayor_solve(giggs, NULL, t * 30, &m); his_card(&m); wd_blob(m.x, 0.5f, 8, 1.2f, 0, PAL_RAMP(RAMP_WOOD, 4), 0); mayor_draw(&m); rosette(2); little_fork(mayor_hand_x[1], mayor_hand_y[1], -1.35f, 0);
}
SHOT(b_tent, { CUT tent_shot(ta); })
static void taste_shot(float t) {
    wd_cam(3, -25, 2.5f); bk_tent(t, BK_NOFOLK); nana(t); bk_counter(); goods(t, S_TIN, 0, 0);
    Mayor m; mayor_solve(giggs, NULL, t * 30, &m); float ax, ay; mayor_hand_at(&m, 1, &ax, &ay); float dip = seg(t, 4.22f, T_DIP) * (1 - seg(t, T_DIP + 0.08f, T_BITE - 0.08f)), eat = seg(t, T_DIP + 0.08f, T_BITE - 0.08f) * (1 - seg(t, T_BITE + 0.03f, T_BITE + 0.16f)), w = fmaxf(dip, eat);
    float fx = lerp(m.x + 11.5f, PIE1 - 5.5f, dip), fy = lerp(-27.0f, -25.5f, dip), fa = lerp(-1.2f, 1.0f, dip); if (eat > 0 && t > T_DIP + 0.08f) { fx = lerp(PIE1 - 5.5f, m.x + 15.0f, eat); fy = lerp(-25.5f, -30.8f, eat); fa = lerp(1.0f, 3.30f, eat); } if (t > T_BITE + 0.03f) { fx = m.x + 13; fy = -27; fa = lerp(3.30f, 4.6f, 1 - eat); }
    mayor_near_hand(&m, lerp(ax, fx, fmaxf(w, 0.999f)), lerp(ay, fy, fmaxf(w, 0.999f)), NULL, NULL); his_card(&m); wd_blob(m.x, 0.5f, 9, 1.4f, 0, PAL_RAMP(RAMP_WOOD, 4), 0); mayor_draw(&m); rosette(2); little_fork(mayor_hand_x[1], mayor_hand_y[1], fa, t > T_DIP && t < T_BITE - 0.02f);
    crumbs(t, T_DIP + 0.02f, PIE1 - 2, -21, 5, 3, 9); words(t);
}
SHOT(c_taste, { CUT taste_shot(ta); })

/* transported: the pie comes up behind him like the sun */
static void float_pose(float f, Mayor *m, void *ctx) {
    (void)ctx; float t = tm(f), up = k_back(t, 5.2f, 5.6f, 1.1f), a = bump(t, T_MM, 0.34f), b = bump(t, T_FLAKY, 0.34f), c = bump(t, T_BUTTER, 0.40f); mayor_default(m, 0, 12 - 8 * up + 0.9f * sinf(t * 3.4f), 1, f); m->front = 1; m->expr = MX_HAPPY; m->blink = 1; m->still = 0.3f; m->fan = 0.5f + 0.5f * up + 0.2f * b; m->flutter = 0.3f + 0.5f * b;
    m->armL = m->armR = 0.9f + 0.9f * b + 1.5f * c + 0.35f * a + 0.2f * sinf(t * 3.4f); m->armL *= -1; m->reach = m->reachL = 2.0f * c + 1.0f * b; m->squash = 1 + 0.05f * a + 0.06f * b + 0.09f * c; m->head_tilt = 0.09f * sinf(t * 2.6f); m->hat_tilt = 0.14f * sinf(t * 3.0f); m->brow_up = 0.8f; m->mouth = mayor_talk(t); m->legL = -0.8f; m->legR = 0.8f; m->footL = 0.9f; m->footR = 0.5f; m->hair_kick = 0.5f * up;
}
static void mm_shot(float t) {
    static const uint8_t R[2] = { PAL_RAMP(RAMP_PEACH, 7), PAL_PAINT(PAINT_LEMON, 2) }; wd_cam(0, -24, 2.35f); tk_clear(R[0]); float rot = (t - 5.2f) * 0.35f, rise = k_back(t, 5.2f, 5.62f, 0.9f), py = 40 - 34 * rise;
    for (int k = 0; k < 12; k++) { float a = rot + k * SP_PI / 6, b = a + SP_PI / 12; wd_tri(0, py - 18, cosf(a) * 130, py - 18 + sinf(a) * 130, cosf(b) * 130, py - 18 + sinf(b) * 130, R[1]); }
    bk_pie(0, py + 14, 5.4f, 0, -1); for (int k = 0; k < 3; k++) { float u = fmodf(t * 0.5f + k * 0.33f, 1), sx = -22 + k * 22 + 3 * sinf(u * 7 + k); wd_blob(sx, py - 26 - u * 34, 5.5f - 4 * u, 2.6f, 0.2f, PAL_WHITE, 0); }
    float bt = t - T_BUTTER; if (bt > 0) for (int k = 0; k < 9; k++) { float x = -56 + k * 14.0f, len = fminf(1, bt * 2.2f) * (10 + (k * 37) % 13); wd_rect(x - 3.2f, -62, 6.4f, 6 + len, PAL_PAINT(PAINT_LEMON, 1), 0); wd_blob(x, -56 + len, 3.9f, 4.6f, 0, PAL_PAINT(PAINT_LEMON, 1), 0); wd_rect(x - 2.0f, -62, 0.9f, 4 + len * 0.8f, PAL_WHITE, 0); }      /* butter */
    Mayor m; mayor_play(float_pose, NULL, t * 30, &m); rosette(0);
    for (int k = 0; k < 16; k++) {                                       /* crust, coming down like petals; more of it on "Flaky!" */
        uint32_t h = tk_hash(k * 97u + 3); float t0 = k < 6 ? 5.2f - (h % 100) / 60.0f : T_FLAKY + (h % 40) / 100.0f, a = t - t0; if (a < 0) continue; float x = (float)(h % 96) - 48 + 5 * sinf(a * 2.4f + k), y = -62 + (k < 6 ? 0 : -4) + a * (17 + (h >> 9) % 9); wd_blob_ol(x, y, 1.9f, 1.0f, sinf(a * 3 + k) * 1.2f, PAL_PAINT(PAINT_CARAMEL, 2), PAL_PAINT(PAINT_CARAMEL, 0), WB_OUT);
    }
    ticks(t, T_MM, mayor_head_x, mayor_head_y - 4, 17, 10, PAL_PAINT(PAINT_TANGERINE, 1)); words(t);
}
SHOT(d_mm, { CUT mm_shot(ta); })

/* two cards. One of them has a name on it */
static void stamp_shot(float t) {
    wd_cam(15.5f, -8.2f, 6.2f); float hit = (t - T_STAMP) * 30; tk_post_shake(0, hit >= 0 && hit < 2 ? 2 : hit >= 2 && hit < 4 ? -1 : 0); bk_tent(t, BK_NOFOLK); bk_counter();
    bk_name(PIE1, -10.9f, "NANA", hit >= 0 ? hit : -1); if (hit >= 0) bk_aplus(PIE1 + 3.6f, -6.0f, 0.86f); bk_name(PIE2, -10.9f, 0, -1); bk_pie(PIE1, BK_ON, 1, 0, -1); bk_pie(PIE2, BK_ON, 1, 0, -1);
    float in = seg(t, 7.32f, 7.55f), wind = fa_beat(t, 7.50f, 7.62f, 7.64f, T_STAMP), dr = seg(t, T_DRIFT, T_STOP), st = t > T_STOP ? wd_spring(t * 30, T_STOP * 30, 0.7f, 0.7f, 0.22f) : 0, lift = seg(t, T_STAMP + 0.07f, T_STAMP + 0.22f);
    float x = lerp(lerp(-8, PIE1 + 3.6f, in), PIE2 + 0.6f, dr) + st, y = t < T_STAMP - 0.001f ? lerp(-18, -11.5f, in) - 3.5f * wind + 5.4f * seg(t, 7.66f, T_STAMP) : lerp(-5.9f, -11.8f, lift) - 1.6f * sinf(SP_PI * dr); float a = -0.10f * (1 - lift) * (t > T_STAMP) + 0.14f * sinf(SP_PI * dr);
    rubber_stamp(x, y, 1.15f, a); sp_wing(wd_sx(x) - 6, wd_sy(y - 7.4f), 0.55f);
    if (t > T_STOP + 0.05f) { float d = seg(t, T_STOP + 0.05f, 9.05f); wd_blob(x + 0.8f, y + 0.3f + 0.4f * d, 0.45f, 0.25f + 0.55f * d, 0, PAL_PAINT(PAINT_CHERRY, 1), 0); }      /* a drop of red gathers under it. It doesn't fall either */
    ticks(t, T_STAMP, PIE1 + 3.6f, -6.0f, 3.6f, 9, PAL_PAINT(PAINT_CHERRY, 0)); words(t);
}
SHOT(e_stamp, { CUT stamp_shot(ta); })

static void second_shot(float t) {
    wd_cam(6, -25, 2.45f); bk_tent(t, BK_NOFOLK); nana(t); bk_counter(); goods(t, S_STAMPED | S_TIN, 0, 0); paw_here(0); paw_here(1);
    Mayor m; mayor_solve(giggs, NULL, t * 30, &m); float hold = 1 - seg(t, T_OFF - 0.02f, T_OFF + 0.08f), hx = 7.6f + 0.25f * sinf(t * 5), hy = -26.5f + 0.6f * seg(t, 11.2f, 11.5f); mayor_near_hand(&m, lerp(m.x - 6, hx, hold), lerp(-19, hy, hold), NULL, NULL);
    his_card(&m); if (hold < 0.5f) rubber_stamp(m.x - 9, -14, 1, 0.5f); wd_blob(m.x, m.y + 0.5f, 9, 1.4f, 0, PAL_RAMP(RAMP_WOOD, 4), 0); mayor_draw(&m); rosette(2);
    if (hold >= 0.5f) { rubber_stamp(mayor_hand_x[1] + 1.2f, mayor_hand_y[1] + 5.0f, 0.95f, 0.05f); wd_blob_ol(mayor_hand_x[1] + 0.9f, mayor_hand_y[1] - 0.2f, 2.4f, 1.7f, 0.3f, PAL_PAINT(PAINT_CARAMEL, 1), SP_INK, WB_OUT | WB_SHADE); }
    if (t > T_OFF + 0.1f) for (int k = 0; k < 3; k++) { float a = t - (T_OFF + 0.12f + k * 0.10f); if (a > 0 && a < 0.35f) for (int q = 0; q < 2; q++) wd_blob(-15 + k * 9 - a * 9 + q * 2.2f, 0.4f - a * 7 - q * 1.2f, 2.3f * (1 - a * 2.6f), 1.9f * (1 - a * 2.6f), 0, q ? PAL_WHITE : PAL_PAINT(PAINT_BONE, 2), 0); }
    words(t);
}
SHOT(f_second, { CUT second_shot(ta); })

/* the tin: the lid off, and twelve of them */
static void tin_shot(float t) {
    wd_cam(TIN, -21.5f, 4.7f); bk_tent(t, BK_NOFOLK); bk_counter(); float y = BK_ON + 0.5f, lid = seg(t, T_LID, T_LID + 0.42f), up = k_ease(t, T_TRAY, T_TRAY + 0.62f), on = seg(t, 13.85f, 14.05f), pop = bump(t, T_LID - 0.06f, 0.12f), tr = seg(t, 14.55f, 14.72f);
    float ly = y - SP_TIN_H + 0.6f - 0.5f * pop - 26 * lid * lid, ty = y - 4.0f - 8.6f * up; uint8_t fur = NFUR, card = NCARD;
    if (lid > 0) { sp_tin_back(TIN, y, 1); folded_sheet(TIN, y - SP_TIN_H, 2.8f * k_back(t, T_UNBEND, T_UNBEND + 0.16f, 1.6f) * (up > 0.5f)); if (t > T_LID + 0.1f) { bk_tray(TIN, ty, 1, 12, 0); } }
    sp_tin_front(TIN, y, 1); if (lid < 1) sp_tin_lid(TIN, ly, 1);
    if (t < T_LID + 0.45f) for (int q = -1; q <= 1; q += 2) sp_mitt_c(wd_sx(TIN) + q * lerp(88, 45, on), wd_sy(ly - 2.2f) + 2, q > 0 ? SP_PI : 0, wd_sx(TIN) + q * 150, wd_sy(ly) - 60, 0.72f, 0, q, fur, card);
    else if (tr > 0) for (int q = -1; q <= 1; q += 2) sp_mitt_c(wd_sx(TIN) + q * lerp(150, 45, tr), wd_sy(ty - 0.6f) - 30 * (1 - tr), q > 0 ? SP_PI : 0, wd_sx(TIN) + q * lerp(250, 150, tr), wd_sy(ty) - 56 - 40 * (1 - tr), 0.72f, 0, q, fur, card);
    ticks(t, T_LID, TIN, y - SP_TIN_H, 11, 12, PAL_WHITE); words(t);
}
SHOT(g_tin, { CUT tin_shot(ta); })

static void two_shot(float t, int o, int muffins) { wd_cam(42, -21, 2.75f); bk_tent(t, BK_NOFOLK); nana(t); bk_counter(); goods(t, o, muffins, 0); }
static void which_shot(float t) { SX = 61; two_shot(t, S_STAMPED | S_OPEN | S_LID, 12); if (rig_hand_x[1] > 35.5f) paw_here(1); case_down(0); sunny(t); words(t); }
SHOT(h_which, { CUT which_shot(ta); })

/* twelve muffins look back */
static void twelve_pose(float f, Pose *p, void *ctx) { (void)ctx; float t = tm(f), a = seg(t, 21.98f, 22.42f); pose_rest(p, 0, 5.5f); p->plant = 1; p->eyes = EY_DOT; p->mshape = MO_FLAT; act_focus(p, 0, lerp(-0.75f, 0.75f, a) * (1 - seg(t, 22.45f, 22.55f)), 0.85f, 1); p->blink = bump(t, T_LOOKB + 0.26f, 0.17f); p->ears = 0.9f; p->browL = p->browR = 0.3f + 0.25f * seg(t, T_LOOKB, T_LOOKB + 0.1f); p->head_dy = 0.5f * a; }
static void twelve_shot(float t) {
    wd_cam(42, -30, 4.0f); bk_tent(t, BK_NOFOLK); wd_cam(0, -20, 4.0f); Skin k = sk_sunny(); k.s = 1.30f; rig_shadow = 0; rig_lod = 2; rig_play(&k, twelve_pose, NULL, t * 30, NULL); rig_lod = -1;
    wd_rect(-40, -3.0f, 80, 9, PAL_WHITE, SP_INK); for (int i = 0; i < 12; i++) if (i & 1) wd_rect(-40 + i * 7.0f, -2.8f, 7.0f, 9, PAL_PAINT(PAINT_ROSE, 2), 0); bk_tray(0, -0.6f, 2.35f, 12, t >= T_LOOKB && t < T_LOOKB + 0.13f);
}
SHOT(i_twelve, { CUT twelve_shot(ta); })

static void held_muffin(float s, int bite) { bk_muffin((rig_hand_x[0] + rig_hand_x[1]) * 0.5f, (rig_hand_y[0] + rig_hand_y[1]) * 0.5f + 1.7f * s, s, 0, 0, bite); sunny_paw(0); sunny_paw(1); }
static void big_button(float x, float y, float r) { wd_blob_ol(x, y, r, r, 0, PAL_PAINT(PAINT_HONEY, 2), SP_INK, WB_OUT | WB_SHADE); for (int q = 0; q < 4; q++) wd_blob(x + (q & 1 ? 0.33f : -0.33f) * r, y + (q & 2 ? 0.33f : -0.33f) * r, 0.17f * r, 0.17f * r, 0, SP_INK, 0); }
static void bites_shot(float t) {
    SX = 60; float u = (t - T_B1) / T_STEP; int k = u < 0 ? -1 : u >= 3 ? 3 : (int)u, d = (int)((t - T_B1 - (k < 0 ? 0 : k > 2 ? 2 : k) * T_STEP) * 30 + 0.01f), amp = k < 0 ? 0 : k > 2 ? 3 : k + 1; if (k >= 0 && d < 4) tk_post_shake(d & 1 ? -amp / 2 : amp / 2, d & 1 ? amp : -amp);
    float v = u - floorf(u); int left = 12 - (u < -0.35f ? 0 : u >= 2 ? 3 : (int)floorf(u) + 1 + (u >= 0 && v > 0.5f)); if (left < 9) left = 9;
    two_shot(t, S_STAMPED | S_OPEN | S_LID, left); case_down(0); for (int i = 0; i < 3; i++) hits(t, T_B1 + i * T_STEP, 4 + i * 2); sunny(t);
    if (u > -0.35f && u < 3) { int bit = u >= 0 && v < 0.42f; if (u < 2.35f && (v < 0.36f || v > 0.52f || u < 0)) held_muffin(1.15f, bit); }
    for (int i = 0; i < 3; i++) { float t0 = T_B1 + i * T_STEP; crumbs(t, t0, SX - 3, -11.5f, 5 + i * 4, i * 7 + 1, 13 + i * 6); }
    words(t);
}
SHOT(j_bites, { CUT bites_shot(ta); })
/* the fourth, and what came out of the third: close */
static void close_on(float t, int left) { wd_cam(SX - 1.5f, -17.5f, 4.1f); bk_tent(t, BK_NOFOLK); bk_counter(); goods(t, S_STAMPED | S_OPEN | S_LID, left, 0); hits(t, T_CRUNCH, 9); rig_lod = 2; sunny(t); rig_lod = -1; }
static void out_shot(float t) {
    SX = 60; close_on(t, 9); float got = seg(t, T_OUT, T_OUT + 0.2f), x = lerp(SX - 2.0f, rig_hand_x[0] - 0.4f, got), y = lerp(-11.4f, rig_hand_y[0] - 3.6f, got); if (t >= T_OUT) { big_button(x, y, 2.7f); sunny_paw(0); float g = (t - T_OUT - 0.2f) * 30; if (g >= 0 && g < 7) tk_star(wd_sx(x - 1.8f), wd_sy(y - 1.8f), g < 2 ? 3 : g < 5 ? 5 : 2, PAL_WHITE); } words(t);
}
SHOT(j_out, { CUT out_shot(ta); })
/* her cardigan: four buttonholes, three buttons, and a paw that would rather you didn't look */
static void button_shot(float t) {
    const uint8_t c = PAL_PAINT(PAINT_LAVENDER, 1), l = PAL_PAINT(PAINT_LAVENDER, 2), d = PAL_PAINT(PAINT_LAVENDER, 0), hon = PAL_PAINT(PAINT_HONEY, 0); wd_cam(120, 80, 1); tk_clear(c); int br = (int)lroundf(1.2f * sinf(t * 2.1f));
    for (int j = -1; j < 17; j++) for (int i = 0; i < 20; i++) { int x = 6 + i * 13, y = j * 10 + 4 + br; tk_line(x, y, x + 4, y + 7, l); tk_line(x + 1, y, x + 5, y + 7, l); tk_line(x + 10, y, x + 6, y + 7, d); }      /* knitted */
    tk_rect(118, 0, 38, TH, l); for (int k = 0; k < 7; k++) tk_rect(121 + k * 5, 0, 2, TH, c); tk_rect(117, 0, 1, TH, SP_INK); tk_rect(156, 0, 1, TH, d);
    tk_rect(0, 0, 58, TH, PAL_WHITE); for (int k = -1; k < 11; k++) wd_blob_ol(60, k * 17 + 6 + br, 11, 9.5f, 0, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 1), WB_OUT | WB_SHADE); tk_rect(0, 0, 52, TH, PAL_WHITE); tk_rect(46, 0, 2, TH, PAL_PAINT(PAINT_ROSE, 2));      /* her apron, over it */
    for (int k = 0; k < 4; k++) {
        float y = 14 + k * 46 + br; tk_rect(127, (int)y - 1, 21, 3, d);                                       /* the buttonhole */
        if (k == 2) { static const float T[2][4][2] = { { { 137, 0 }, { 143, 5 }, { 141, 12 }, { 146, 17 } }, { { 137, 0 }, { 133, 6 }, { 135, 11 }, { 130, 14 } } }; for (int q = 0; q < 2; q++) for (int i = 0; i < 3; i++) wd_line(T[q][i][0], y + T[q][i][1], T[q][i + 1][0] + (i == 2 ? 1.5f * sinf(t * 5 + q) : 0), y + T[q][i + 1][1], 1.6f, hon); continue; }
        big_button(137, y, 13);
    }
    float in = k_back(t, T_GAP, T_GAP + 0.17f, 1.15f), pat = bump(t, T_GAP + 0.30f, 0.16f) + bump(t, T_GAP + 0.50f, 0.16f); if (t > T_GAP - 0.02f) sp_mitt_c(lerp(262, 143, in), lerp(150, 111, in) + br - 3 * pat, SP_PI + 0.15f, 300, 176, 1.25f, 0.25f, 1, NFUR, c);
}
SHOT(k_button, { CUT button_shot(ta); })

static void fourth_shot(float t) { SX = 60; int d = (int)((t - T_CRUNCH) * 30 + 0.01f); if (d >= 0 && d < 6) tk_post_shake(d & 1 ? -2 : 2, d & 1 ? 4 - d / 2 : d / 2 - 4); close_on(t, 8); held_muffin(1.35f, t >= T_CRUNCH); crumbs(t, T_CRUNCH, SX - 1, -11, 18, 40, 30); }
SHOT(l_fourth, { CUT fourth_shot(ta); })
/* four frames: what is in the muffin */
static void xray_shot(void) {
    const uint8_t g = PAL_PAINT(PAINT_CYAN, 1), h = PAL_PAINT(PAINT_CYAN, 2), n = PAL_PAINT(PAINT_NAVY, 0); wd_cam(120, 80, 1); tk_clear(n); for (int i = 0; i < TH; i += 4) tk_rect(0, i, TW, 1, PAL_PAINT(PAINT_NAVY, 1));
    wd_blob_ol(120, 62, 76, 48, 0, PAL_PAINT(PAINT_TEAL, 0), g, WB_OUT); wd_blob(120, 64, 68, 41, 0, PAL_PAINT(PAINT_NAVY, 1), 0); wd_quad(58, 82, 182, 82, 164, 150, 76, 150, PAL_PAINT(PAINT_TEAL, 0), g); for (int k = -3; k <= 3; k++) wd_line(120 + k * 17.0f, 85, 120 + k * 12.5f, 148, 1, g);
    sp_key(120, 70, 9.2f, SP_PI / 2 + 0.06f, 1, PAL_WHITE, h);
}
SHOT(m_xray, { CUT xray_shot(); })
static void key_shot(float t) { SX = 60; close_on(t, 8); float x = (rig_hand_x[0] + rig_hand_x[1]) * 0.5f, y = (rig_hand_y[0] + rig_hand_y[1]) * 0.5f; sp_key(x, y - 2.6f, 1.55f, SP_PI / 2, 0, PAL_PAINT(PAINT_BUBBLEGUM, 1), SP_INK); sunny_paw(0); sunny_paw(1); float g = (t - T_TIK) * 30; if (g >= 0 && g < 7) tk_star(wd_sx(x - 2.6f), wd_sy(y - 5.0f), g < 2 ? 3 : g < 5 ? 6 : 2, PAL_WHITE); words(t); }
SHOT(n_key, { CUT key_shot(ta); })
static void there_shot(float t) { SX = 60; two_shot(t, S_STAMPED | S_OPEN | S_LID, 8); if (rig_hand_x[1] > 33) paw_here(1); case_down(0); sunny(t); sp_key(rig_hand_x[0] - 0.6f, rig_hand_y[0] - 5.4f, 1.05f, SP_PI / 2 - 0.12f, 0, PAL_PAINT(PAINT_BUBBLEGUM, 1), SP_INK); sunny_paw(0); words(t); }
SHOT(o_there, { CUT there_shot(ta); })

/* the tray back in, on top of something folded; the lid; tunk; and to the back of the stall */
static void tunk_shot(float t) {
    float back = k_back(t, T_PUSH, T_PUSH + 0.22f, 1.15f), y = BK_ON + 0.5f - (3.0f) * back, dn = k_ease(t, 32.38f, T_DOWN), s = 1 - 0.05f * back, tx = TIN + (TINB - TIN) * back; int d = (int)((t - T_TUNK) * 30 + 0.01f); if (d >= 0 && d < 3) tk_post_shake(0, d == 0 ? 2 : -1);
    wd_cam(TIN, -21.5f, 4.7f); bk_tent(t, BK_NOFOLK); bk_counter(); float ty = lerp(y - 22.0f, y - 4.0f, dn), press = seg(t, T_DOWN - 0.06f, T_DOWN), lid = seg(t, T_TUNK - 0.22f, T_TUNK), ly = y - SP_TIN_H * s + 0.6f - 24 * (1 - lid * lid) + 0.9f * bump(t, T_TUNK, 0.10f);
    sp_tin_back(tx, y, s); if (t < T_TUNK) { folded_sheet(tx, y - SP_TIN_H, 2.8f * (1 - press)); bk_tray(tx, ty, 1, 8, 0); } sp_tin_front(tx, y, s); if (lid > 0) sp_tin_lid(tx, ly, s);
    float off = seg(t, T_TUNK + 0.06f, T_TUNK + 0.18f), push = seg(t, T_PUSH - 0.09f, T_PUSH) * (1 - seg(t, T_PUSH + 0.24f, T_PUSH + 0.36f));
    float let = seg(t, T_DOWN + 0.02f, T_DOWN + 0.17f); if (let < 1) for (int q = -1; q <= 1; q += 2) sp_mitt_c(wd_sx(TIN) + q * lerp(45, 150, let), wd_sy(ty - 0.6f) - 40 * let, q > 0 ? SP_PI : 0, wd_sx(TIN) + q * lerp(150, 250, let), wd_sy(ty) - 56 - 60 * let, 0.72f, 0.4f * let, q, NFUR, NCARD);
    else if (lid > 0 && off < 1) for (int q = -1; q <= 1; q += 2) sp_mitt_c(wd_sx(TIN) + q * lerp(45, 95, off), wd_sy(ly - 2.2f) + 2 - 30 * off, q > 0 ? SP_PI : 0, wd_sx(TIN) + q * 150, wd_sy(ly) - 60, 0.72f, 0, q, NFUR, NCARD);
    if (push > 0) sp_mitt_c(wd_sx(tx) - lerp(110, 49, push), wd_sy(y - 6), 0, -40, wd_sy(y) - 62, 0.8f, 0.2f, 1, NFUR, NCARD);
    ticks(t, T_TUNK, TIN, y - SP_TIN_H - 1, 12, 12, PAL_WHITE);
}
SHOT(p_tunk, { CUT tunk_shot(ta); })

/* both pies at once, from long practice */
static void pies_shot(float t) {
    wd_cam(19, -25, 2.75f); bk_tent(t, BK_NOFOLK); nana(t); bk_counter(); goods(t, S_STAMPED | S_NOPIES, 0, 0); tin_at_the_back();
    float hx[2] = { rig_hand_x[0], rig_hand_x[1] }, hy[2] = { rig_hand_y[0], rig_hand_y[1] }, up = seg(t, T_LIFT, T_LIFT + 0.12f) * (1 - seg(t, T_BUMP + 0.12f, T_BUMP + 0.2f)), fl = wd_clamp01((t - T_BUMP) / (T_CLAP - T_BUMP)), clap = seg(t, T_CLAP - 0.02f, T_CLAP + 0.02f);
    if (t < T_BUMP) page_under();
    else if (t < T_CLAP) { float y = -15 - 30 * fl + 21.5f * fl * fl, w = lerp(15, 6.5f, fl), a = 0.35f * sinf(fl * 9), h = 1.8f + 3.6f * sinf(fl * SP_PI); float c = cosf(a), d = sinf(a); wd_quad(16 - w * c + h * d, y - w * d - h * c, 16 + w * c + h * d, y + w * d - h * c, 16 + w * c - h * d, y + w * d + h * c, 16 - w * c - h * d, y - w * d + h * c, PAL_UI_CREAM, SP_INK); }
    for (int q = 0; q < 2; q++) {                                        /* the paws go under, and the sleeves go with them */
        float px = lerp(q ? PIE2 : PIE1, hx[q] + (q ? 1.2f : -1.2f), up), lift = k_back(t, T_LIFT, T_LIFT + 0.23f, 1.3f) * (1 - seg(t, T_BUMP + 0.02f, T_BUMP + 0.18f)), py = BK_ON - (BK_ON - (hy[q] - 0.8f)) * lift; if (t > T_BUMP + 0.2f) { px = q ? PIE2 : PIE1; py = BK_ON; }
        bk_pie(px, py + wd_spring(t * 30, (T_BUMP + 0.19f) * 30, 0.5f, 0.9f, 0.25f) * (t > T_BUMP + 0.19f), 1, 0, t + q * 0.37f); if (t < T_BUMP + 0.15f) paw_over(q, hx[q], hy[q] + 0.6f);
    }
    if (clap > 0) { plate(16, -21.9f + 0.8f * bump(t, T_CLAP, 0.12f), 1.15f, 0); paw_here(0); paw_here(1); ticks(t, T_CLAP, 16, -24, 10, 10, PAL_PAINT(PAINT_TANGERINE, 1)); }
}
SHOT(q_pies, { CUT pies_shot(ta); })

static void crimp_shot(float t) {
    SX = 63; wd_cam(39, -21, 2.65f); bk_tent(t, BK_NOFOLK); nana(t); float nx[2] = { rig_hand_x[0], rig_hand_x[1] }, ny[2] = { rig_hand_y[0], rig_hand_y[1] }; bk_counter(); int off = t >= T_SNAP; goods(t, S_STAMPED | (off ? S_BIT : 0), 0, 0); tin_at_the_back();
    float on = t > T_SNAP + 0.40f ? 1 : 0, given = seg(t, T_GIVE + 0.05f, T_GIVE + 0.5f), ate = t >= T_EAT; paw_here(0); if (off && !on) { crimp_in_paw(nx[0], ny[0] - 1.6f); paw_here(0); }
    if (given < 0.5f) { plate(nx[1] + 1.5f, ny[1] - 0.6f, 1, on); paw_here(1); }
    float save[4] = { rig_hand_x[0], rig_hand_y[0], rig_hand_x[1], rig_hand_y[1] }; (void)save; case_down(0); sunny(t);
    if (given >= 0.5f) { plate(rig_hand_x[1] - 1.5f, rig_hand_y[1] - 0.6f, 1, ate ? 0.6f : 1); sunny_paw(1); }
    sunny_paw(0); if (t > T_EAT - 0.12f && t < T_EAT + 0.04f) crimp_in_paw(rig_hand_x[0], rig_hand_y[0] - 1.4f);
    crumbs(t, T_SNAP, 0, -17, 8, 21, 14); crumbs(t, T_EAT + 0.04f, SX - 3, -12, 7, 61, 9); ticks(t, T_SNAP, 0, -17, 4, 8, PAL_WHITE); words(t);
}
SHOT(r_crimp, { CUT crimp_shot(ta); })

/* the plate is page two */
static void two_page(float t) {
    int in = (int)(10 * (1 - seg(t, 41.33f, 41.5f))); static const uint8_t bg[2] = { PAL_RAMP(RAMP_WOOD, 5), PAL_RAMP(RAMP_WOOD, 4) }; for (int j = 0; j < 8; j++) tk_rect(0, j * 20, TW, 20, bg[j & 1]);
    int x0 = 24, y0 = 6 + in; tk_rect(x0 + 5, y0 + 6, 192, 150, PAL_RAMP(RAMP_WOOD, 3)); sp_speech_page(x0, y0, 192, 156, 2, 1);
    float ox = wd_cx, oy = wd_cy, oz = wd_z; wd_cam(120, 80, 1);
    for (int k = 0; k < 40; k++) { float a = k * SP_PI / 20, b = a + SP_PI / 20; uint8_t c = (k * 7) % 5 ? PAL_PAINT(PAINT_CHERRY, 2) : PAL_PAINT(PAINT_ROSE, 2); if ((k * 11) % 13 == 0) continue; wd_line(142 + cosf(a) * 56, y0 + 93 + sinf(a) * 50, 142 + cosf(b) * 56, y0 + 93 + sinf(b) * 50, 2.6f, c); }      /* a ring of pie juice */
    wd_blob(196, y0 + 118, 4, 3, 0, PAL_PAINT(PAINT_CHERRY, 2), 0); wd_blob(203, y0 + 126, 2, 2, 0, PAL_PAINT(PAINT_CHERRY, 2), 0);
    tk_rect(x0 + 1, y0 + 76, 190, 1, PAL_PAINT(PAINT_BONE, 0)); tk_rect(x0 + 1, y0 + 77, 190, 1, PAL_WHITE); tk_rect(x0 + 104, y0 + 1, 1, 154, PAL_PAINT(PAINT_BONE, 0)); tk_rect(x0 + 105, y0 + 1, 1, 154, PAL_WHITE);      /* where she folded it */
    for (int k = 0; k < 9; k++) { uint32_t h = tk_hash(k * 31u + 7); wd_blob(92 + h % 96, y0 + 50 + (h >> 8) % 76, 1.6f + (h >> 16) % 2, 1.3f, 0, k & 1 ? PAL_PAINT(PAINT_CARAMEL, 1) : PAL_PAINT(PAINT_CARAMEL, 2), WB_OUT); }
    wd_cam(ox, oy, oz); sp_big_thumb(x0 + 2, y0 + 118, -0.25f, 1.15f, 15); sp_big_thumb(x0 + 190, y0 + 112, SP_PI + 0.25f, 1.15f, 15);
}
SHOT(s_two, { CUT two_page(ta); })

/* the basket from the window */
static void basket_here(float t, float tuck) { float x, y; basket_at(t, &x, &y); float a = t - T_UP - 0.55f, b = t - T_GO; sp_basket(x, y, BKS, t, (a > 0 ? 0.09f * sinf(a * 20) * expf(-a * 5) : 0) + (b > 0 ? 0.10f * sinf(b * 20) * expf(-b * 5) : 0), tuck, 1); }
static void basket_shot(float t) {
    SX = SXE; wd_cam(45, -21, 2.75f); bk_tent(t, BK_NOFOLK); float bx, by; basket_at(t, &bx, &by); int over = t >= T_UP + 0.33f; sp_save(); nana(t); if (!over) basket_here(t, 0); sp_only(0, 0, TW, (int)wd_sy(-1)); bk_counter(); goods(t, S_STAMPED | S_BIT, 0, 0); tin_at_the_back();
    if (over) basket_here(t, 0);
    if (t > T_UP + 0.17f) paw_over(1, bx, by - BKH);
    case_down(1); sunny(t); words(t);
}
SHOT(t_basket, { CUT basket_shot(ta); })
static void egg_shot(float t) {
    wd_cam(41, -22, 6.4f); bk_tent(t, BK_NOFOLK); bk_counter(); sp_basket(38.5f, BK_ON + 0.4f, 1.15f, t, 0.16f * sinf((t - 45.05f) * 19) * expf(-(t - 45.05f) * 4.5f) * (t > 45.05f), 0, 2); words(t);
}
SHOT(u_egg, { CUT egg_shot(ta); })
static void right_shot(float t) {
    SX = SXE; wd_cam(45, -21, 2.75f); bk_tent(t, BK_NOFOLK); nana(t); bk_counter(); goods(t, S_STAMPED | S_BIT, 0, 0); tin_at_the_back(); float bx, by; basket_at(t, &bx, &by); basket_here(t, 0); if (t < T_GO) paw_over(1, bx, by - BKH); else paw_here(1);
    case_down(1); sunny(t); sunny_paw(0); words(t);
}
SHOT(v_right, { CUT right_shot(ta); })
static void mostly_shot(float t) {
    SX = SXE; wd_cam(45, -21.5f, 2.95f); bk_tent(t, BK_NOFOLK); nana(t); bk_counter(); goods(t, S_STAMPED | S_BIT, 0, 0); tin_at_the_back(); basket_here(t, k_back(t, T_TUCK, T_TUCK + 0.12f, 1.2f));
    if (t > 52 && t < 53.05f) paw_here(1); else if (t > T_TUCK - 0.18f) paw_over(1, lerp(rig_hand_x[1], 43.6f, seg(t, T_TUCK - 0.18f, T_TUCK)), lerp(rig_hand_y[1], -21.6f - 0.8f * (bump(t, T_TUCK + 0.02f, 0.18f) + bump(t, T_TUCK + 0.24f, 0.18f)), seg(t, T_TUCK - 0.18f, T_TUCK)));
    case_down(1); sunny(t); sunny_paw(0); words(t);
}
SHOT(w_mostly, { CUT mostly_shot(ta); })

/* ================================================================ sound */
static float quiet(float t) { return nana_talk(t) > 0 || (t > T_AND && t < 11.2f) ? 0.55f : 1; }
static void waltz(double t0, double t1, double from) {                    /* the NANA motif: a music box, and a bass that walks */
    static const int mel[12] = { 67, 72, 76, 74, 72, 69, 67, 69, 72, 71, 67, 0 };
    for (int i = 0; ; i++) {
        double t = from + i * 0.5; if (t >= t1) break; if (t < t0 - 0.001) continue; float v = quiet((float)t); int m = mel[i % 12]; double d = t1 - t;
        if (m) { tk_note(t, d < 0.45 ? d : 0.45, m + 12, TKV_SINE, 0.20f * v); tk_note(t, d < 0.1 ? d : 0.1, m + 24, TKV_TRI, 0.055f * v); }
        if (i % 3 == 0) tk_note(t, d < 1.2 ? d : 1.2, 48 + (i / 3 % 2) * 5, TKV_TRI, 0.14f * v); else if (d > 0.25) tk_note(t, 0.2, 60 + (i / 3 % 2) * 5 + (i % 3 == 2 ? 4 : 0), TKV_SINE, 0.05f * v);
    }
}
static void crunch(double t, int n) {                                    /* n = 0..3: bigger, and lower */
    for (int k = 0; k < 3 + n * 2; k++) tk_note(t + k * 0.022, 0.035 + n * 0.008, 74 - n * 9 - k * 2, TKV_NOISE, 0.16f + 0.05f * n);
    tk_note(t, 0.07 + 0.03 * n, 50 - n * 6, TKV_TRI, 0.12f + 0.07f * n);
}
void tk_music(void) {
    waltz(1.6, T_CRUNCH, 1.6); waltz(T_THERE - 0.1, T_OUTM, 1.6);         /* the crunch stops it. Four frames of one tone. Then a tik */
    tk_note(0.42, 0.06, 76, TKV_NOISE, 0.13f); tk_note(0.52, 0.05, 80, TKV_NOISE, 0.12f);
    for (int k = 0; k < 9; k++) tk_note(1.75 + k * 0.235, 0.03, 52 + (k & 1) * 4, TKV_NOISE, 0.07f);
    tk_note(T_DIP, 0.10, 100, TKV_SINE, 0.07f); tk_note(T_BITE, 0.05, 62, TKV_NOISE, 0.12f);
    /* transported */
    for (int k = 0; k < 14; k++) tk_note(5.2 + k * 0.035, 0.30, 72 + (int[]){ 0, 4, 7, 11, 12, 16, 19 }[k % 7] + 12 * (k / 7), TKV_SINE, 0.055f);
    for (int k = 0; k < 20; k++) tk_note(5.75 + k * 0.07, 0.12, 88 + (int[]){ 0, 3, 7, 10, 7 }[k % 5], TKV_SINE, 0.03f);
    tk_slide(T_BUTTER, 0.6, 79, 67, TKV_SINE, 0.09f);
    babble_line(T_MM, 0.45f, 70, 0.24f); babble_line(T_FLAKY, 0.5f, 73, 0.24f); babble_line(T_BUTTER, 0.6f, 76, 0.24f); babble_line(T_PLUS, 0.55f, 70, 0.24f);
    tk_note(T_STAMP, 0.10, 40, TKV_NOISE, 0.30f); tk_note(T_STAMP, 0.14, 38, TKV_TRI, 0.30f); tk_note(T_STAMP + 0.07, 0.04, 72, TKV_NOISE, 0.08f); tk_slide(T_DRIFT, 0.55, 58, 62, TKV_SINE, 0.05f);
    babble_line(T_AND, 0.55f, 66, 0.2f); babble_line(T_WHO, 1.2f, 70, 0.2f); babble_line(T_HABIT, 1.05f, 62, 0.22f);
    for (int k = 0; k < 7; k++) tk_note(T_OFF + 0.1 + k * 0.075, 0.03, 54 + (k & 1) * 5, TKV_NOISE, 0.11f * (1 - k * 0.1f));
    tk_slide(T_OFF, 0.12, 60, 76, TKV_NOISE, 0.08f);
    /* the tin */
    tk_note(T_LID, 0.03, 90, TKV_SQ12, 0.10f); tk_slide(T_LID, 0.09, 70, 84, TKV_SINE, 0.12f); for (int k = 0; k < 4; k++) tk_note(T_TRAY + k * 0.11, 0.03, 84 + k, TKV_NOISE, 0.06f); tk_note(T_UNBEND + 0.02, 0.05, 78, TKV_NOISE, 0.07f);
    babble_line(T_NOW, 3.7f, 63, 0.22f); babble_line(T_ASK, 1.0f, 64, 0.22f); babble_line(T_FORGOT, 0.6f, 66, 0.2f); babble_line(T_ALWAYS, 1.0f, 61, 0.18f); tk_note(15.95, 0.04, 80, TKV_NOISE, 0.06f);
    for (int k = 0; k < 2; k++) tk_note(T_LOOKB + k * 0.12, 0.04, 96 - k * 4, TKV_SINE, 0.09f);      /* twenty-four eyes, shut and open */
    for (int k = 0; k < 3; k++) crunch(T_B1 + k * T_STEP, k);
    babble_line(T_B1 + 0.16f, 0.32f, 63, 0.24f); babble_line(T_B1 + T_STEP + 0.16f, 0.32f, 63, 0.24f); babble_line(T_BTN, 1.0f, 60, 0.22f);
    tk_note(T_OUT + 0.02, 0.05, 98, TKV_SINE, 0.12f); tk_note(T_OUT + 0.09, 0.10, 103, TKV_SINE, 0.09f); tk_note(T_GAP + 0.17, 0.05, 66, TKV_NOISE, 0.05f);
    crunch(T_CRUNCH, 3); tk_note(tk_scene_start("m_xray"), 0.1333, 88, TKV_SQ50, 0.30f); tk_note(T_TIK, 0.05, 108, TKV_SINE, 0.22f); tk_note(T_TIK, 0.02, 90, TKV_NOISE, 0.08f);
    babble_line(T_THERE, 0.75f, 68, 0.24f); babble_line(T_MIND, 0.9f, 65, 0.22f);
    for (int k = 0; k < 3; k++) tk_note(32.40 + k * 0.06, 0.03, 84 - k, TKV_NOISE, 0.06f);
    tk_note(T_DOWN, 0.05, 70, TKV_NOISE, 0.08f); tk_note(T_TUNK, 0.09, 46, TKV_NOISE, 0.24f); tk_note(T_TUNK, 0.16, 52, TKV_TRI, 0.28f); tk_note(T_TUNK, 0.10, 76, TKV_SINE, 0.09f); tk_slide(T_PUSH, 0.18, 50, 46, TKV_NOISE, 0.10f);
    /* from long practice */
    tk_slide(T_LIFT, 0.2, 64, 76, TKV_SINE, 0.10f); tk_note(T_BUMP, 0.07, 42, TKV_TRI, 0.22f); tk_slide(T_BUMP + 0.03, 0.3, 80, 88, TKV_NOISE, 0.06f); for (int k = 0; k < 2; k++) tk_note(T_BUMP + 0.18 + k * 0.03, 0.04, 58, TKV_NOISE, 0.10f); tk_note(T_CLAP, 0.05, 72, TKV_NOISE, 0.16f); tk_note(T_CLAP + 0.08, 0.04, 80, TKV_NOISE, 0.10f);
    babble_line(T_CRIMP, 2.1f, 64, 0.22f); tk_note(T_SNAP, 0.05, 78, TKV_NOISE, 0.18f); tk_note(T_SNAP + 0.03, 0.04, 70, TKV_NOISE, 0.12f); babble_line(T_CATCH, 1.9f, 63, 0.22f); tk_slide(T_GIVE, 0.2, 76, 80, TKV_NOISE, 0.05f); for (int k = 0; k < 4; k++) tk_note(T_EAT + 0.04 + k * 0.13, 0.04, 70 - k, TKV_NOISE, 0.10f);
    tk_slide(41.34, 0.12, 78, 84, TKV_NOISE, 0.09f);
    /* the egg */
    tk_slide(T_UP, 0.2, 55, 64, TKV_NOISE, 0.06f); for (int k = 0; k < 3; k++) tk_note(T_UP + 0.28 + k * 0.07, 0.03, 66 + k * 3, TKV_NOISE, 0.07f); babble_line(T_THIS, 0.5f, 62, 0.2f); babble_line(T_EGG, 0.7f, 63, 0.2f); for (int k = 0; k < 2; k++) tk_note(45.05 + k * 0.16, 0.05, 84 - k * 3, TKV_TRI, 0.12f);
    babble_line(T_RIGHT, 2.3f, 61, 0.2f); for (int k = 0; k < 2; k++) tk_slide(48.18 + k * 0.28, 0.12, 60 + k * 2, 63 + k * 2, TKV_SQ12, 0.035f); tk_note(T_GO + 0.12, 0.06, 56, TKV_NOISE, 0.08f);
    babble_line(T_LAST, 2.2f, 67, 0.24f); babble_line(T_HA, 0.35f, 74, 0.26f); babble_line(52.05f, 0.75f, 68, 0.22f); babble_line(T_MOST, 0.65f, 57, 0.15f); for (int k = 0; k < 2; k++) tk_note(T_TUCK + 0.02 + k * 0.22, 0.09, 74, TKV_NOISE, 0.05f);
}

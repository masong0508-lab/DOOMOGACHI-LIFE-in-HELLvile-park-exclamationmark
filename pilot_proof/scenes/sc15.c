/* sc15.c - SC15 (1-02) EXT. TOWN SIGN - SUNSET, 20 s. No dialogue.
 * The sign drops in: 500. A cheerful chime: 501. TINK, the "1" falls off. Sunny
 * puts it back (R13, TINK) and leans on it with both paws (one off, the other
 * off, TINK). A pencil adds "and Sunny." and nobody is holding it. The ticket:
 * the front, and the rule on its back, held for reading. The "1" rolls away
 * downhill and Sunny goes after it: the walk goes on through the cut to the gate. */
#include "tk.h"
#include "wd.h"
#include "sets.h"
#include "arrival.h"
#include "story_props.h"
#include "show.h"
#include <math.h>

#define SHOTS(X) X(a_sign, 4.2) X(b_hold, 1.4667) X(c_lean, 2.3334) X(d_pencil, 2.5) X(e_ticket, 9.5)
#include "scene_tl.h"
#define INK PAL_PAINT(PAINT_JET, 1)
static float lerp(float a, float b, float u) { return a + (b - a) * u; }
static float spring(float f, float f0, float amp) { return wd_spring(f, f0, amp, 0.55f, 0.11f); }

/* ---- every mark, in frames of the scene ---- */
enum { SIGN_FRAMES = 600,
       F_THUD = 14, F_ROLL = 72, F_501 = 80, F_TINK1 = 96, F_LAND1 = 106, F_GRAB1 = 121,      /* the sign, 501, the first TINK  */
       F_B = 126, F_PUT1 = 131, F_GO1 = 140, F_TINK2 = 153, F_CATCH = 160,                    /* try one: it stays for R13      */
       F_C = 170, F_PUT2 = 175, F_OFF1 = 197, F_OFF2 = 212, F_TINK3 = 225,                    /* try two: both paws             */
       F_D = 240, F_PENCIL = 254, F_NOTE = 292,                                               /* R13, then the pencil           */
       F_E = 315, F_TICKET = 361, F_SLIDE = 367, F_CARD = 376, F_TURN = 414, F_BACK = 422, F_DOWN = 536,      /* nobody; the ticket */
       F_AWAY = SIGN_FRAMES + ARR_ROLL, F_PICK = 552, F_WALK = SIGN_FRAMES + ARR_WALK };      /* the "1" goes, and so does Sunny */
static const float feet_y = 30, case_x = 21;
#define SIGN_TOP (-32.0f)          /* where the board hangs */
#define SIGN_REACH (-21.0f)        /* the two tries: we are close, and Sunny stands on the case */

static void sky(void) {
    static const uint8_t c[] = { PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_RAMP(RAMP_PEACH, 6), PAL_PAINT(PAINT_LEMON, 2) };
    tk_vgrad(0, 0, TW, TH, c, 3);
    for (int k = 0; k < 4; k++) { float x = -130 + k * 82 + wd_cx * 0.8f, y = -50 + (k * 19) % 24; wd_blob(x, y, 18, 2.8f, 0, PAL_PAINT(PAINT_BUBBLEGUM, 2), 0); wd_blob(x + 8, y - 2.4f, 10, 2.8f, 0, PAL_PAINT(PAINT_BUBBLEGUM, 2), 0); }
}
static void lolly(float x, float y, float s, uint8_t c) {
    wd_line(x, y - 9 * s, x, y + 0.5f, 1.0f * s, PAL_WHITE);
    wd_blob_ol(x, y - 11 * s, 3.8f * s, 3.8f * s, 0, c, wd_dk(wd_dk(c)), WB_OUT | WB_SHADE);
    if (wd_z * s > 1.5f) wd_blob_ol(x, y - 11 * s, 1.7f * s, 1.7f * s, 0, PAL_WHITE, c, 0);
}
static void ground(float t) {
    /* The hills from the bus stop continue behind the new angle. The lantern
     * wire leads along the road and comes into view during the tracking shot. */
    for (int i = -4; i <= 6; i++) wd_blob(i * 66 + wd_cx * 0.4f, 4, 47, 27 + (i & 1) * 5, 0, PAL_PAINT(PAINT_MINT, 2), 0);
    for (int i = -4; i <= 6; i++) wd_blob_ol(i * 62 + 14 + wd_cx * 0.2f, 9, 43, 22 + (i & 1) * 4, 0, PAL_PAINT(PAINT_MINT, 1), PAL_PAINT(PAINT_MINT, 1), WB_SHADE);
    wd_rect(-300, 0, 900, 140, PAL_RAMP(RAMP_GRASS, 4), 0); wd_rect(-300, 0, 900, 1.6f, PAL_RAMP(RAMP_GRASS, 5), 0);
    lolly(-72, 9, 1.1f, PAL_PAINT(PAINT_ROSE, 2)); lolly(44, 5, 0.8f, PAL_PAINT(PAINT_MINT, 2)); lolly(148, 8, 1, PAL_PAINT(PAINT_LEMON, 2));
    wd_quad(-250, 20, 320, 24, 320, 50, -250, 40, PAL_PAINT(PAINT_CARAMEL, 2), 0);
    wd_line(-250, 20, 320, 24, 1, PAL_PAINT(PAINT_CARAMEL, 1)); wd_line(-250, 40, 320, 50, 1, PAL_PAINT(PAINT_CARAMEL, 1));
    for (int k = 0; k < 40; k++) { uint32_t h = tk_hash(k * 7u + 1); wd_rect(-120 + k * 8 + h % 5, 25 + (h >> 4) % 15, 1.6f, 0.7f, PAL_PAINT(PAINT_CARAMEL, 1), 0); }
    for (int k = 0; k < 26; k++) { float x = -120 + k * 13 + tk_hash(k * 5u) % 7, y = 6 + tk_hash(k * 3u) % 11; wd_line(x, y, x - 1.2f, y - 2.6f, 0.4f, PAL_RAMP(RAMP_GRASS, 5)); wd_line(x + 1, y, x + 2, y - 2.2f, 0.4f, PAL_RAMP(RAMP_GRASS, 5)); }
    for (int i = 0; i < 14; i++) {
        float x = 50 + i * 15, y = -14 + 0.6f * i, sw = 0.5f * sinf(t * 1.9f + i * 1.3f);
        wd_line(x, y, x + 15, y + 0.6f, 0.45f, PAL_PAINT(PAINT_CHOCOLATE, 1)); wd_line(x + 7, y, x + 7 + sw * 0.5f, y + 2.5f, 0.5f, PAL_PAINT(PAINT_CHOCOLATE, 1));
        uint8_t c = i & 1 ? PAL_PAINT(PAINT_LEMON, 2) : PAL_PAINT(PAINT_ROSE, 2);
        wd_blob_ol(x + 7 + sw, y + 4.7f, 2.1f, 2.6f, 0, c, wd_dk(wd_dk(c)), WB_OUT | WB_SHADE);
    }
}

/* The letters are the game's font, always whole pixels: b = pixels of the small text at this zoom. */
static int body_px(void) { int b = (int)(wd_z / 1.6f + 0.35f); return b < 1 ? 1 : b; }
#define SLOT_X 13.1f                             /* the last digit: the middle of its slot, at 1.6 px a unit and its doubles */
#define SLOT_DY 17.9f
/* roll 0 = the painted 0 .. 1 = the 1 has rolled in; one = the 1 is in its slot; note = how much of the pencil line is there */
static void sign(float top, float shake, float roll, int one, float note) {
    const uint8_t pink = PAL_RAMP(RAMP_PASTEL_PINK, 6), navy = PAL_PAINT(PAINT_NAVY, 1), wood = PAL_PAINT(PAINT_CARAMEL, 0);
    int b = body_px(); float x0 = -53 + shake, w = 74, h = 42;
    for (int k = 0; k < 2; k++) { float px = k ? 11 : -45; wd_rect(px + shake * 0.6f, top + h - 1, 4, 13.5f, wood, INK); if (top > SIGN_TOP - 1) wd_blob(px + 2, 22.5f, 5, 1.6f, 0, PAL_RAMP(RAMP_GRASS, 5), 0); }
    wd_rect(x0, top + 1, w + 1, h + 1, PAL_PAINT(PAINT_ROSE, 0), 0);
    wd_rect(x0, top, w, h, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 0)); wd_rect(x0 + 2, top + 2, w - 4, h - 4, pink, 0);
    for (int k = 0; k < 4; k++) wd_blob_ol(x0 + (k & 1 ? w - 4.4f : 4.4f), top + (k & 2 ? h - 4.4f : 4.4f), 0.9f, 0.9f, 0, PAL_UI_GOLD, PAL_PAINT(PAINT_HONEY, 0), 0);
    int left = (int)wd_sx(x0 + 4), num = left + 72 * b, ny = (int)wd_sy(top + 13.5f);
    tk_text(left + b, (int)wd_sy(top + 3.2f) + b, "HaHaland!", PAL_PAINT(PAINT_BUBBLEGUM, 1), 2 * b); tk_text(left + b, (int)wd_sy(top + 3.2f), "HaHaland!", PAL_PAINT(PAINT_MAGENTA, 0), 2 * b);
    /* painted over, once, by somebody in a hurry: a patch, and the old number still in it */
    for (int k = 0; k < 6; k++) tk_rect(num - 12 * b + (k % 3) * b, ny + k * 3 * b, 47 * b - (k % 2) * 2 * b, 2 * b, PAL_WHITE);
    tk_text(num - 10 * b, ny + 2 * b, "1000", PAL_RAMP(RAMP_PASTEL_PINK, 5), 2 * b);
    tk_text(left, (int)wd_sy(top + 16.6f), "Population:", navy, b); tk_text(num, ny, "50", navy, 2 * b);
    /* the last digit sits in a window of its own, like a counter */
    int sx = num + 24 * b, sw = 12 * b, sh = 17 * b;
    tk_rect(sx - 2 * b, ny - 2 * b, sw + 2 * b, sh + b, PAL_WHITE); tk_frame(sx - 2 * b, ny - 2 * b, sw + 2 * b, sh + b, PAL_PAINT(PAINT_ROSE, 1));
    sp_save();
    if (!one && roll < 1) tk_text(sx, ny - (int)(roll * 18 * b), "0", navy, 2 * b);
    if (one || roll > 0) arrival_one(SLOT_X + shake, top + SLOT_DY + (one ? 0 : (1 - roll) * 11.2f), 0, 1);
    sp_only(sx - b, ny - b, sw, sh - b);
    tk_text(left, (int)wd_sy(top + 25.4f), "lovely citizens", navy, b);
    if (note > 0) {
        char s[] = "and Sunny."; int n = (int)(note * (sizeof s - 1) + 0.999f); if (n < (int)sizeof s) s[n] = 0;
        tk_text(left + 3 * b, (int)wd_sy(top + 33.2f), s, PAL_GRAY_D, b);
    }
}
/* the sign comes down like a stage flat: 7 frames, a stop, a rattle */
static float sign_y(float f) { return SIGN_TOP - 120 * (1 - k_ease(f, F_THUD - 8, F_THUD)) + spring(f, F_THUD, 2.3f); }
static float sign_shake(float f) { return f < F_THUD ? 0 : 0.7f * sinf((f - F_THUD) * 1.9f) * expf(-(f - F_THUD) * 0.17f); }

/* ================================================================== A */
static void sit_pose(float f, Pose *p, void *ctx) {
    (void)ctx;
    pose_rest(p, 10, feet_y); p->turn = 0.42f; arrival_sit(p, 1);
    float startle = k_pulse(f, F_THUD, 12), chime = k_ease(f, F_501 - 2, F_501 + 6) * (1 - k_ease(f, F_TINK1 + 1, F_TINK1 + 6));
    float fall = k_ease(f, F_TINK1 + 2, F_LAND1 + 3), read = k_ease(f, 24, 36), reach = k_ease(f, F_LAND1 + 5, F_GRAB1);
    p->lift += 2.2f * startle; p->sq += spring(f, F_THUD + 11, -0.07f);
    p->ears = 1 + 0.16f * startle + 0.12f * chime - 0.24f * fall;
    float yaw = lerp(-0.24f, -0.44f, read), gx = lerp(-0.32f, -0.62f, read), gy = lerp(-0.53f, -0.88f, read);
    float along = k_ease(f, 40, 62);                                    /* it reads the line from left to right */
    act_focus(p, lerp(yaw + 0.16f * along, 0.02f, fall), lerp(gx + 0.62f * along, 0.02f, fall), lerp(gy, 0.86f, fall), 1);
    p->head_tilt = -0.06f - 0.05f * read + 0.10f * chime + 0.05f * fall; p->head_dy = 0.8f * fall;
    p->eyes = chime > 0.6f ? EY_SPARKLE : EY_DOT; p->pupil = 0.5f * chime;
    p->mshape = chime > 0.4f ? MO_SMILE : MO_FLAT; p->smile = 0.55f * chime; p->blush = 0.6f * chime;
    p->browL = p->browR = 0.25f * chime + 0.18f * startle;
    p->blink = fmaxf(k_pulse(f, 66, 4), k_pulse(f, F_LAND1 + 2, 4));
    p->armR = 0.43f; p->elbR = -0.14f;
    p->lean += 0.10f * reach; p->pawL = reach > 0.5f ? PW_HOLD : PW_MITT;
    rig_contact(p, 0, 7.4f, feet_y - 2.6f, reach, -1);
}
void scene_a_sign(int f, int n) {
    float t = f / 30.0f, jolt = f >= F_THUD && f < F_THUD + 4 ? ((f & 1) ? 1 : -1) : 0;
    wd_cam(-4, -6 + jolt, 1.6f); sky(); ground(t);
    float roll = k_ease(f, F_ROLL, F_501), back = k_ease(f, F_TINK1 + 6, F_TINK1 + 9);         /* the painted 0 snaps back */
    sign(sign_y(f), sign_shake(f) + (f >= F_TINK1 ? 0.5f * sinf((f - F_TINK1) * 2.2f) * expf(-(f - F_TINK1) * 0.3f) : 0),
         f < F_TINK1 ? roll : -0.6f * (1 - back), f >= F_501 && f < F_TINK1 + 1, 0);
    if (f >= F_501 && f < F_501 + 12) for (int k = 0; k < 5; k++) { float a = -2.6f + k * 0.52f, r = 8 + (f - F_501) * 0.7f; wd_line(SLOT_X + cosf(a) * r, SIGN_TOP + SLOT_DY + sinf(a) * r, SLOT_X + cosf(a) * (r + 3), SIGN_TOP + SLOT_DY + sinf(a) * (r + 3), 0.8f, PAL_UI_GOLD); }
    Skin u = sk_sunny(); rig_shadow = PAL_PAINT(PAINT_CARAMEL, 1);
    rig_play(&u, sit_pose, NULL, (float)f, NULL); arrival_case(case_x, feet_y - 8.8f * u.s, u.s);
    if (f >= F_TINK1 + 1) {                                              /* off the board, one bounce, at Sunny's feet */
        float a = f - F_TINK1 - 1, u1 = wd_clamp01(a / (F_LAND1 - F_TINK1 - 1)), b = f - F_LAND1, up = b > 0 && b < 7 ? 5 * sinf(b / 7 * 3.1416f) : 0;
        float x = lerp(SLOT_X, 5.5f, u1) + (b > 0 ? wd_clamp01(b / 7) * 2 : 0), y = lerp(SIGN_TOP + SLOT_DY, feet_y + 2, u1 * u1) - up, r = -4.0f * u1 - (b > 0 ? 0.71f * wd_clamp01(b / 7) : 0);
        if (f >= F_GRAB1) { x = rig_hand_x[0]; y = rig_hand_y[0] - 1.5f; }
        arrival_one(x, y, r - (b >= 7 ? 0 : 0), 1); if (f >= F_GRAB1) rig_grip(0, 0, 1);
    }
    if (f >= F_TINK1 && f < F_TINK1 + 14) tk_text_outline((int)wd_sx(24), (int)wd_sy(SIGN_TOP + 12), "TINK", PAL_WHITE, PAL_PAINT(PAINT_MAGENTA, 0), 1);
    (void)n;
}
void scene_a_sign_audio(double t0, double dur) {
#define AT(fr) (t0 + ((fr) - 0) / 30.0)
    arrival_tick(AT(2), 0.065f);   /* second click of the sign catch */
    tk_sfx(AT(F_THUD - 6), SFX_WHOOSH, 0.2f); tk_sfx(AT(F_THUD), SFX_THUD, 0.4f); for (int k = 1; k < 5; k++) tk_note(AT(F_THUD + k * 3), 0.03, 58 + k, TKV_NOISE, 0.09f / k);
    for (int k = 0; k < 4; k++) tk_note(AT(F_ROLL + k * 2), 0.02, 74 + k * 3, TKV_SQ12, 0.09f);                               /* the counter rolls */
    tk_note(AT(F_501), 0.3, 88, TKV_SINE, 0.25f); tk_note(AT(F_501 + 3), 0.3, 93, TKV_SINE, 0.2f); tk_note(AT(F_501 + 6), 0.4, 96, TKV_SINE, 0.16f);   /* a cheerful chime */
    tk_note(AT(F_TINK1), 0.05, 100, TKV_SINE, 0.3f); tk_note(AT(F_TINK1 + 7), 0.03, 70, TKV_SQ12, 0.14f);                    /* TINK; the 0 is back */
    arrival_tick(AT(F_LAND1), 0.12f); arrival_tick(AT(F_LAND1 + 7), 0.06f);
    (void)dur;
#undef AT
}
/* ================================================================== B: it stays up for exactly R13 */
#define HOLD_X 27.5f
#define CASE_UP 20.2f                               /* the top of the suitcase, stood on its end */
static float wobble(float f) { return 0.030f * sinf(f * 0.31f) + 0.05f * k_pulse(f, F_TINK2 + 1, 10) * sinf(f * 1.1f); }
static void hold_pose(float f, Pose *p, void *ctx) {
    (void)ctx;
    float put = k_ease(f, F_B - 3, F_PUT1), let = k_ease(f, F_GO1, F_GO1 + 5), miss = k_ease(f, F_TINK2 + 1, F_CATCH), grit = k_ease(f, F_CATCH + 2, F_CATCH + 7);
    pose_rest(p, HOLD_X + 5 * wobble(f), CASE_UP); p->turn = -0.34f; p->lean = -0.05f + 0.06f * let + wobble(f); p->plant = 1;
    p->sq *= 1 + 0.05f * put * (1 - let); p->sq += spring(f, F_CATCH, -0.10f);
    act_focus(p, lerp(-0.62f, -0.30f, miss), lerp(-0.90f, -0.35f, miss), lerp(-0.35f, 0.80f, miss), 1);
    p->ears = 1.05f + 0.10f * let - 0.15f * miss; p->head_tilt = -0.05f + 0.06f * let;
    p->mshape = let > 0.4f && miss < 0.3f ? MO_SMILE : MO_FLAT; p->smile = 0.35f * let * (1 - miss);
    p->eyes = miss > 0.2f && f < F_CATCH ? EY_WIDE : EY_DOT; p->browL = p->browR = 0.28f * let * (1 - miss); p->scowl = 0.45f * grit;
    p->blink = k_pulse(f, F_CATCH + 1, 4);
    p->armR = 1.15f + 0.25f * let; p->elbR = -0.35f; p->pawR = PW_SPREAD; p->pawL = let > 0.4f && miss < 0.4f ? PW_SPREAD : PW_HOLD;
    float x = lerp(lerp(22, 16.9f, put), 20.2f, let), y = lerp(lerp(10, 2.9f, put), 6.4f, let);
    rig_contact(p, 0, lerp(x, HOLD_X - 2.4f, miss), lerp(y, 9.6f, miss), 1, 1); rig_contact(p, 1, HOLD_X + 2.2f, 9.8f, miss, -1);
}
void scene_b_hold(int f, int n) {
    float g = F_B + f, sx = SLOT_X, sy = SIGN_REACH + SLOT_DY;
    wd_cam(14, 2.5f, 3.2f); sky(); ground(g / 30);
    int in = g >= F_PUT1 && g < F_TINK2;
    sign(SIGN_REACH, g >= F_TINK2 ? 0.4f * sinf((g - F_TINK2) * 2.2f) * expf(-(g - F_TINK2) * 0.3f) : 0.3f * k_pulse(g, F_PUT1, 5), g >= F_TINK2 ? -0.6f * (1 - k_ease(g, F_TINK2 + 5, F_TINK2 + 8)) : g >= F_PUT1 - 2 ? 1 : 0, in, 0);
    arrival_case_at(HOLD_X + 4.8f, 25.2f, 0.9f, 1.5708f + wobble(g));
    Skin u = sk_sunny(); rig_shadow = 0;
    rig_play(&u, hold_pose, NULL, g, NULL);
    if (!in) {
        float fall = wd_clamp01((g - F_TINK2) / (F_CATCH - F_TINK2)), px = (rig_hand_x[0] + rig_hand_x[1]) * 0.5f, py = (rig_hand_y[0] + rig_hand_y[1]) * 0.5f - 1.6f;
        if (g < F_PUT1) arrival_one(rig_hand_x[0] - 3.6f, rig_hand_y[0] - 5.4f, 0.25f * (1 - k_ease(g, F_B - 3, F_PUT1)), 1);
        else arrival_one(lerp(sx, px, fall), lerp(sy, py, fall * fall), 6.2832f * fall, 1);
        if (g < F_PUT1 || g >= F_CATCH) { rig_grip(0, 0, 1.2f); if (g >= F_CATCH) rig_grip(1, 0, 1.2f); }
    }
    if (g >= F_TINK2 && g < F_TINK2 + 13) tk_text_outline((int)wd_sx(37), (int)wd_sy(-13), "TINK", PAL_WHITE, PAL_PAINT(PAINT_MAGENTA, 0), 1);
    (void)n;
}
void scene_b_hold_audio(double t0, double dur) {
#define AT(fr) (t0 + ((fr) - F_B) / 30.0)
    tk_note(AT(F_PUT1), 0.04, 84, TKV_SQ12, 0.16f); tk_note(AT(F_PUT1 + 1), 0.2, 88, TKV_SINE, 0.12f);
    tk_note(AT(F_TINK2), 0.05, 100, TKV_SINE, 0.3f); tk_note(AT(F_CATCH), 0.05, 58, TKV_NOISE, 0.12f);
    (void)dur;
#undef AT
}
/* ================================================================== C: both paws */
void scene_c_lean(int f, int n) {
    float g = F_C + f, press = k_ease(g, F_C - 1, F_PUT2);
    int in = g >= F_PUT2 && g < F_TINK3;
    float push = k_ease(g, F_PUT2, F_PUT2 + 6) * (1 - k_ease(g, F_OFF1 - 2, F_OFF1 + 4)), shiver = push * 0.12f * sinf(g * 2.6f);
    wd_cam(9 + shiver, -3, 6.4f); sky(); ground(g / 30);
    sign(SIGN_REACH, g >= F_TINK3 ? 0.3f * sinf((g - F_TINK3) * 2.2f) * expf(-(g - F_TINK3) * 0.3f) : 0, g >= F_TINK3 ? -0.6f * (1 - k_ease(g, F_TINK3 + 6, F_TINK3 + 9)) : g >= F_PUT2 - 3 ? 1 : 0, in, 0);
    float ox = wd_sx(SLOT_X), oy = wd_sy(SIGN_REACH + SLOT_DY), low = (1 - press) * 74;
    if (!in && g < F_PUT2) arrival_one(SLOT_X, SIGN_REACH + SLOT_DY + low / 6.4f, 0, 1);
    if (g >= F_TINK3) { float a = g - F_TINK3; arrival_one(SLOT_X + a * 0.10f, SIGN_REACH + SLOT_DY + 0.10f * a * a, a * 0.21f, 1); }
    /* the right paw goes first, a finger at a time; the left one last. Both come back a moment too late */
    float o1 = k_ease(g, F_OFF1, F_OFF1 + 9), o2 = k_ease(g, F_OFF2, F_OFF2 + 9), late = k_ease(g, F_TINK3 + 3, F_TINK3 + 6) * (1 - k_ease(g, F_TINK3 + 9, F_C + n)), gone = k_ease(g, F_TINK3 + 9, F_C + n + 4);
    float creep = 1.5f * sinf(g * 0.16f);
    sp_mitt(ox + 32 + 44 * o1 - 20 * late + creep * o1 + 14 * gone, oy + 8 + low + 10 * o1 - 6 * late + 86 * gone, -2.95f + 0.25f * o1, 262, 176 + 40 * gone, 0.95f, o1, -1);
    sp_mitt(ox - 13 - 12 * o2 + 5 * late - creep * o2, oy + 45 + low + 28 * o2 - 14 * late + 70 * gone, -1.35f - 0.2f * o2, 100, 236, 0.95f, o2, 1);
    if (g >= F_TINK3 && g < F_C + n) tk_text_outline((int)ox - 108, (int)oy + 32, "TINK", PAL_WHITE, PAL_PAINT(PAINT_MAGENTA, 0), 2);
}
void scene_c_lean_audio(double t0, double dur) {
#define AT(fr) (t0 + ((fr) - F_C) / 30.0)
    tk_note(AT(F_PUT2), 0.05, 82, TKV_SQ12, 0.18f); tk_note(AT(F_PUT2 + 1), 0.25, 88, TKV_SINE, 0.12f); tk_note(AT(F_PUT2 + 4), 0.3, 93, TKV_SINE, 0.09f);
    tk_slide(AT(F_PUT2 + 2), 0.5, 44, 46, TKV_NOISE, 0.03f);                          /* leaning */
    tk_note(AT(F_OFF1 + 2), 0.03, 72, TKV_NOISE, 0.05f); tk_note(AT(F_OFF2 + 2), 0.03, 74, TKV_NOISE, 0.05f);
    tk_note(AT(F_TINK3), 0.06, 100, TKV_SINE, 0.32f); arrival_tick(AT(F_TINK3 + 11), 0.10f);
    (void)dur;
#undef AT
}
/* ================================================================== D: "and Sunny." Nobody is holding the pencil */
static void ear_pose(float f, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, 9, 45.5f); p->turn = -0.2f;
    float hear = k_ease(f, F_PENCIL + 3, F_PENCIL + 11);
    p->ears = 0.62f + 0.48f * hear + 0.05f * k_pulse(f, F_NOTE + 4, 8); p->head_tilt = -0.10f * hear; p->step = 1;
}
void scene_d_pencil(int f, int n) {
    float g = F_D + f;
    wd_cam(-16, -9, 3.2f); sky(); ground(g / 30);
    sign(SIGN_TOP, 0, 0, 0, wd_clamp01((g - F_PENCIL) / (F_NOTE - F_PENCIL)));
    Skin u = sk_sunny(); rig_shadow = 0; rig_play(&u, ear_pose, NULL, g, NULL);
    (void)n;
}
void scene_d_pencil_audio(double t0, double dur) {
#define AT(fr) (t0 + ((fr) - F_D) / 30.0)
    for (int k = 0; k < 10; k++) if (k != 3) tk_slide(AT(F_PENCIL + k * 3.8f), 0.09, 70 + (k * 5) % 7, 76 - (k * 3) % 5, TKV_NOISE, 0.07f);          /* a pencil scratch, a letter at a time */
    static const int H[8] = { 72, 74, 76, 79, 76, 74, 72, 0 };          /* two bars of the HOME motif, music box */
    for (int i = 0; i < 8; i++) if (H[i]) tk_note(AT(F_PENCIL + 12) + i * 0.24, 0.4, H[i] + 12, TKV_SINE, 0.2f);
    (void)dur;
#undef AT
}
/* ================================================================== E: nobody, the ticket, and away */
static void ticket_pose(float f, Pose *p, void *ctx) {
    (void)ctx;
    pose_rest(p, 10, feet_y); p->turn = 0.10f;
    float l = k_ease(f, 318, 325), r = k_ease(f, 333, 341), ahead = k_ease(f, 351, 357);
    float hit = k_ease(f, F_TICKET, F_TICKET + 2), slide = k_ease(f, F_SLIDE - 3, F_SLIDE + 3), have = k_ease(f, F_SLIDE, F_CARD - 2);
    float see = k_ease(f, F_AWAY + 3, F_AWAY + 8), bend = k_ease(f, F_AWAY + 5, F_PICK), rise = k_ease(f, F_PICK, F_WALK + 3);
    float yaw = -0.85f * l + 1.70f * r - 0.85f * ahead, gx = yaw * 1.1f, gy = -0.10f - 0.80f * hit + 1.55f * slide;
    if (f >= F_DOWN) { yaw = lerp(-0.15f, 0.72f, see); gx = lerp(-0.25f, 0.95f, see); gy = lerp(0.62f, 0.20f, see) + 0.45f * bend * (1 - rise); }
    act_focus(p, yaw, gx, gy, 1);
    p->head_tilt = 0.05f * yaw - 0.14f * slide * (1 - have); p->head_dy = 1.1f * slide * (1 - see); p->turn = 0.10f + 0.12f * yaw * (1 - hit) + 0.42f * see;
    p->ears = 1 + 0.08f * l; p->sq += spring(f, F_TICKET, -0.17f);
    p->eyes = f >= F_TICKET && f < F_TICKET + 4 ? EY_SQUINT : EY_DOT; p->mshape = MO_FLAT; p->browL = 0.25f * hit * (1 - have) + 0.20f * see; p->browR = 0.15f * hit * (1 - have) + 0.20f * see;
    p->blink = fmaxf(k_pulse(f, 328, 4), k_pulse(f, 353, 4));
    p->kneel += 0.8f * bend * (1 - rise); p->lean += 0.22f * bend * (1 - rise);
    if (f >= F_WALK) { p->turn = 0.62f; arrival_walk(p, f - SIGN_FRAMES, 0); }
    p->armR = 0.43f; p->elbR = -0.14f; p->pawR = f >= F_PICK ? PW_HOLD : PW_MITT;
    p->pawL = have > 0.4f && f < F_PICK ? PW_HOLD : PW_MITT;
    float hold = have * (1 - k_ease(f, F_PICK + 1, F_WALK)), reach = bend * (1 - rise);
    rig_contact(p, 0, lerp(5.6f, case_x - 4, reach), lerp(feet_y - 11.5f, feet_y - 9, reach), hold, 1);
    if (f < F_DOWN) rig_contact(p, 1, 14.6f, feet_y - 11.5f, have, -1);
    else rig_contact(p, 1, case_x, feet_y - 8.8f * 0.9f, bend * (1 - rise), 1);
}
static void ticket_air(float f, float hx, float hy, float *x, float *y, float *a) {
    float u = wd_clamp01((f - 326) / (F_TICKET - 326));                  /* it takes its time: two and a half swings */
    *x = lerp(-14, hx, u) + 13 * sinf(u * 15.7f) * (1 - u); *y = lerp(-64, hy, u); *a = 0.65f * cosf(u * 15.7f) * (1 - u);
}
void scene_e_ticket(int f, int n) {
    float g = F_E + f; (void)n;
    if (g >= F_CARD && g < F_DOWN) {                                      /* held up for reading: the front, then the rule */
        float in = k_ease(g, F_CARD, F_CARD + 5), over = spring(g, F_CARD + 5, -3), turn = k_ease(g, F_TURN, F_BACK);
        static const uint8_t soft[] = { PAL_RAMP(RAMP_PEACH, 6), PAL_PAINT(PAINT_MINT, 2), PAL_PAINT(PAINT_MINT, 1), PAL_PAINT(PAINT_CARAMEL, 2) };
        tk_vgrad(0, 0, TW, TH, soft, 4);                                  /* the hills behind it, out of focus */
        for (int k = 0; k < 4; k++) tk_circle(150 + k * 27, 10 + (k * 13) % 9, 7, k & 1 ? PAL_PAINT(PAINT_LEMON, 2) : PAL_PAINT(PAINT_ROSE, 2));
        float lift = 5 * sinf(turn * 3.1416f), breathe = g > F_BACK + 8 ? 0.8f * sinf((g - F_BACK) * 0.07f) : 0;
        sp_ticket_card(turn, (int)(lerp(190, 74, in) + over - lift + breathe), k_ease(g, F_BACK + 52, F_BACK + 64));
        return;
    }
    Pose pose; ticket_pose(g, &pose, NULL);
    float track = k_ease(g, F_AWAY, F_WALK + 8);
    wd_cam(lerp(2, 20 + 0.93f * (pose.x - 10), track), lerp(-4, 0, track), 1.9f); sky(); ground(g / 30);
    sign(SIGN_TOP, 0, 0, 0, 1);
    Skin u = sk_sunny(); rig_shadow = PAL_PAINT(PAINT_CARAMEL, 1);
    rig_play(&u, ticket_pose, NULL, g, NULL);
    if (g < F_PICK) arrival_case(case_x, feet_y - 8.8f * u.s, u.s); else arrival_carry(u.s);
    float tx, ty, ta;
    if (g < F_TICKET) ticket_air(g, rig_head_x, rig_top_y + 1.2f, &tx, &ty, &ta);
    else {
        float s = k_ease(g, F_SLIDE, F_CARD - 3), fall = s * s;           /* flat on the head, down over the nose, into both paws */
        tx = lerp(rig_head_x, 10, s); ty = lerp(rig_top_y + 1.2f - (g < F_TICKET + 4 ? 0.8f : 0), feet_y - 12.4f, fall); ta = 0.10f * sinf(s * 3.1416f);
    }
    if (g >= F_DOWN) { float s = k_ease(g, F_PICK - 7, F_PICK); tx = lerp(rig_hand_x[0] + 2, g >= F_PICK ? rig_hand_x[1] + 2.4f : case_x + 2.4f, s); ty = lerp(rig_hand_y[0] - 1, g >= F_PICK ? rig_hand_y[1] + 1.6f : feet_y - 5.9f, s); ta = lerp(-0.25f, 0.12f, s); }
    if (g >= 326) sp_ticket(tx, ty, lerp(1, 0.72f, k_ease(g, F_PICK - 7, F_PICK)), ta, g >= F_DOWN);
    if (g >= F_DOWN && g < F_PICK - 5) rig_grip(0, 0, 0.7f);
    if (g >= F_PICK) rig_grip(1, 0, 0.8f * u.s);
    arrival_rolling_one(g - F_AWAY, 0, feet_y);
}
void scene_e_ticket_audio(double t0, double dur) {
#define AT(fr) (t0 + ((fr) - F_E) / 30.0)
    tk_slide(AT(330), 0.9, 84, 78, TKV_SINE, 0.06f);
    tk_note(AT(F_TICKET), 0.06, 70, TKV_NOISE, 0.12f);                                                             /* the ticket lands */
    tk_slide(AT(F_CARD), 0.10, 62, 74, TKV_NOISE, 0.07f); tk_slide(AT(F_TURN), 0.22, 76, 66, TKV_NOISE, 0.09f);    /* up to the light; over */
    for (int k = 0; arrival_click(k) < -ARR_ROLL; k++) arrival_tick(AT(F_AWAY + arrival_click(k)), k & 1 ? 0.055f : 0.085f);
    arrival_tick(AT(F_PICK), 0.11f);                                                                               /* the latch at the grip */
    (void)dur;
#undef AT
}
void tk_music(void) {}

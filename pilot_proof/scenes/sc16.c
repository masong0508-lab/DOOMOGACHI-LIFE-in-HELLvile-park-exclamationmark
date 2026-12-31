/* sc16.c - SC16 (1-03) EXT. PARK GATE, GIGGLING FOUNTAIN - SUNSET, 13 s. No dialogue.
 * Sunny follows the "1" to the gate and loses it among the lanterns. The fountain
 * giggles, late, at nobody. A soggy page: WELCOME SPEECH, p.1, every sentence run,
 * "Hee. Hee." in the margin. The ticket beside it: welcomed, WELCOME. The same
 * word. It giggles again, on time. One careful step back, and Sunny goes to look
 * for somebody to give a page to. */
#include "tk.h"
#include "wd.h"
#include "sets.h"
#include "cast.h"
#include "arrival.h"
#include "story_props.h"
#include "show.h"
#include <math.h>

#define SHOTS(X) X(a_gate, 3.6) X(b_page, 5.2) X(c_ontime, 4.2)
#include "scene_tl.h"
#define INK PAL_PAINT(PAINT_JET, 1)
static float seg(float f, float a, float b) { return wd_seg(f, a, b); }
static float lerp(float a, float b, float u) { return a + (b - a) * u; }
#define T_LATE   4.0f
#define T_FISH   5.15f
#define T_READ   5.85f
#define T_TICKET 7.25f      /* the ticket goes up beside the page */
#define T_SAME1  7.75f
#define T_SAME2  8.10f
#define T_LOOKUP 8.8f
#define T_ONTIME 9.75f
#define T_BACK   10.55f
#define T_GO     11.45f

/* ---------------------------------------------------------------- the gate, and the fair behind it */
static const uint8_t STRIPE[5] = { PAL_PAINT(PAINT_ROSE, 2), PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_LEMON, 1), PAL_PAINT(PAINT_MINT, 1), PAL_PAINT(PAINT_LAVENDER, 1) };
static void far_stall(float x, float y, float s, int k) {
    uint8_t c = STRIPE[k % 5];
    wd_rect(x - 8 * s, y - 15 * s, 16 * s, 15 * s, PAL_PAINT(PAINT_BONE, 1), 0); wd_rect(x - 8 * s, y - 6 * s, 16 * s, 6 * s, c, wd_dk(wd_dk(c)));
    for (int i = 0; i < 6; i++) { uint8_t q = i & 1 ? PAL_WHITE : c; wd_rect(x + (-9 + i * 3) * s, y - 19 * s, 3.1f * s, 5 * s, q, 0); wd_blob(x + (-7.5f + i * 3) * s, y - 14 * s, 1.5f * s, 1.2f * s, 0, q, 0); }
    wd_line(x - 9 * s, y - 19 * s, x + 9 * s, y - 19 * s, 0.01f, wd_dk(wd_dk(c)));
}
static void far_tent(float x, float y, float s, int k) {
    uint8_t c = STRIPE[k % 5];
    for (int i = 0; i < 6; i++) wd_quad(x + (-9 + i * 3) * s, y - 14 * s, x + (-6 + i * 3) * s, y - 14 * s, x + (-6 + i * 3) * 1.1f * s, y, x + (-9 + i * 3) * 1.1f * s, y, i & 1 ? PAL_WHITE : c, 0);
    for (int i = 0; i < 6; i++) wd_tri(x + (-11 + i * 3.67f) * s, y - 13.5f * s, x + (-7.33f + i * 3.67f) * s, y - 13.5f * s, x, y - 27 * s, i & 1 ? PAL_WHITE : c);
    wd_line(x, y - 27 * s, x, y - 31 * s, 0.5f, PAL_PAINT(PAINT_CHOCOLATE, 1)); wd_tri(x, y - 31 * s, x, y - 28.4f * s, x + 4 * s, y - 29.7f * s, c);
}
static void far_folk(float x, float y, float s, int k, float t) {        /* neighbours, far off: a body and a head */
    static const uint8_t F[4] = { PAL_PAINT(PAINT_CARAMEL, 1), PAL_WHITE, PAL_PAINT(PAINT_HONEY, 2), PAL_PAINT(PAINT_SKY, 2) };
    float b = 0.5f * fabsf(sinf(t * 2.6f + k * 1.7f));
    wd_blob_ol(x, y - 2.4f * s, 1.9f * s, 2.5f * s, 0, STRIPE[(k * 2 + 1) % 5], INK, 0); wd_blob_ol(x, y - (6.3f + b) * s, 2.5f * s, 2.4f * s, 0, F[k % 4], INK, 0);
    for (int q = -1; q <= 1; q += 2) wd_blob(x + q * 1.6f * s, y - (8.8f + b) * s, 0.8f * s, (k & 1 ? 2.0f : 0.9f) * s, 0, F[k % 4], 0);
}
static void lantern(float x, float y, float r, uint8_t c) { wd_blob(x, y, r * 1.9f, r * 1.9f, 0, PAL_PAINT(PAINT_LEMON, 2), 0); wd_blob_ol(x, y, r, r * 1.2f, 0, c, wd_dk(wd_dk(c)), 0); }
static void gate_back(float t) {
    static const uint8_t c[] = { PAL_PAINT(PAINT_LAVENDER, 2), PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_RAMP(RAMP_PEACH, 6) };
    tk_vgrad(0, 0, TW, TH, c, 3);
    /* the fair, seen through the gate: small, lit, and full of lanterns */
    far_tent(-30, 22, 1.25f, 0); far_tent(31, 21, 1.35f, 4); far_tent(2, 18, 1.0f, 2);
    wd_rect(-300, 21, 600, 24, PAL_RAMP(RAMP_PEACH, 6), 0); wd_quad(-20, 21, 20, 21, 48, 40, -48, 40, PAL_RAMP(RAMP_PEACH, 5), 0);
    far_stall(-42, 27, 0.9f, 1); far_stall(-22, 25, 0.8f, 3); far_stall(43, 27, 0.9f, 0); far_stall(23, 25, 0.8f, 1);
    for (int k = 0; k < 7; k++) far_folk(-40 + k * 13.0f + (k % 3) * 3, 29 + (k * 5) % 4, 0.8f, k, t);
    for (int r = 0; r < 2; r++) for (int i = 0; i < 9; i++) {
        float u = (i + 0.5f) / 9, x = lerp(-64, 64, u), y = (r ? -20 : -6) + (r ? 34 : 22) * u * (1 - u) + 0.5f * sinf(t * 1.7f + i);
        if (i < 8) wd_line(x, y - 1.5f, lerp(-64, 64, u + 1 / 9.0f), (r ? -20 : -6) + (r ? 34 : 22) * (u + 1 / 9.0f) * (1 - u - 1 / 9.0f) - 1.5f, 0.01f, PAL_PAINT(PAINT_CHOCOLATE, 1));
        lantern(x, y, r ? 1.7f : 1.3f, STRIPE[(i + r) % 5]);
    }
    /* the hedge, open where the path goes in */
    for (int i = -7; i <= 7; i++) { float x = i * 25.0f; if (fabsf(x) < 66) continue; wd_blob_ol(x, 23, 20, 18, 0, PAL_RAMP(RAMP_GRASS, 3), PAL_RAMP(RAMP_GRASS, 2), WB_SHADE); wd_blob(x - 4, 16, 13, 13, 0, PAL_RAMP(RAMP_GRASS, 4), WB_SHADE); }
    wd_rect(-300, 40, 600, 100, PAL_RAMP(RAMP_PEACH, 6), 0); wd_quad(-48, 40, 48, 40, 115, 93, -115, 93, PAL_RAMP(RAMP_PEACH, 5), 0);
    for (int j = 0; j < 5; j++) wd_line(-240, 40 + j * j * 2.1f, 240, 40 + j * j * 2.1f, 0.35f, PAL_RAMP(RAMP_PEACH, 4));
    for (int j = -4; j <= 4; j++) wd_line(j * 12.0f, 40, j * 27.0f, 95, 0.3f, PAL_RAMP(RAMP_PEACH, 4));
}
static void gate_front(float t) {
    for (int i = 0; i < 9; i++) {                                         /* the wire from the sign ends at the striped post */
        float x = -208 + i * 15, y = -32 - i * 1.0f;
        wd_line(x, y, x + 15, y - 1, 0.45f, PAL_PAINT(PAINT_CHOCOLATE, 1)); wd_line(x + 7, y - 0.6f, x + 7, y + 2, 0.5f, PAL_PAINT(PAINT_CHOCOLATE, 1));
        uint8_t c = i & 1 ? PAL_PAINT(PAINT_LEMON, 2) : PAL_PAINT(PAINT_ROSE, 2);
        wd_blob_ol(x + 7 + 0.5f * sinf(t * 1.9f + i), y + 4.4f, 2.1f, 2.6f, 0, c, wd_dk(wd_dk(c)), WB_OUT | WB_SHADE);
    }
    for (int k = -1; k <= 1; k += 2) {
        wd_rect(k * 70 - 5, -60, 10, 101, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 0)); for (int i = 0; i < 10; i++) wd_quad(k * 70 - 5, -58 + i * 10, k * 70 + 5, -60 + i * 10, k * 70 + 5, -56 + i * 10, k * 70 - 5, -54 + i * 10, PAL_PAINT(PAINT_ROSE, 2), 0);
        wd_blob_ol(k * 70, -64, 5, 5, 0, PAL_UI_GOLD, PAL_PAINT(PAINT_HONEY, 0), WB_OUT | WB_SHADE); wd_blob(k * 70, 41, 9, 2, 0, PAL_RAMP(RAMP_PEACH, 4), 0);
    }
    wd_rect(-66, -66, 132, 18, PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_PAINT(PAINT_MAGENTA, 0)); wd_rect(-64.5f, -64.5f, 129, 15, PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_PAINT(PAINT_ROSE, 2));
    wd_text(-31, -62, "GIGGLE", 1.7f, PAL_WHITE, PAL_PAINT(PAINT_MAGENTA, 1));
    /* the cupcake balloon, still tied over the middle, still facing front */
    float s = 0.6f * sinf(t * 1.3f);
    wd_line(-2 + s, -45, -2, -48, 0.4f, PAL_PAINT(PAINT_CHOCOLATE, 1));
    wd_blob_ol(-2 + s, -58, 10, 8, 0, PAL_PAINT(PAINT_BUBBLEGUM, 2), PAL_PAINT(PAINT_ROSE, 0), WB_OUT | WB_SHADE);
    wd_quad(-8 + s, -52, 4 + s, -52, 2 + s, -44, -6 + s, -44, PAL_PAINT(PAINT_CARAMEL, 2), PAL_PAINT(PAINT_CARAMEL, 0));
    wd_blob_ol(-2 + s, -66, 2, 2, 0, PAL_PAINT(PAINT_CHERRY, 1), INK, WB_OUT);
    wd_blob(-5 + s, -57, 0.9f, 0.9f, 0, INK, 0); wd_blob(1 + s, -57, 0.9f, 0.9f, 0, INK, 0);
}
/* down the road, then up between the stalls, smaller and smaller, and gone */
static float one_in(float a, float *x, float *y, float *s) {
    float d = 30 + arrival_roll(a) - 163, u = (d + 34) / 62;
    *x = d; *y = 44; *s = 1;
    if (u > 0) { float e = u * u * (3 - 2 * u); *x = -34 + 44 * (1 - (1 - u) * (1 - u)); *y = 44 - 15 * e; *s = 1 - 0.62f * e; }
    return u;
}
static void gate_pose(float f, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, 0, 48); p->turn = 0.62f;
    arrival_walk(p, f, 163);
    float lost = k_ease(f, 66, 74), up = k_ease(f, 74, 84), left = k_ease(f, 86, 92), ear = k_ease(f, 97, 102);
    act_focus(p, 0.74f - 0.34f * up - 0.60f * left + 0.62f * ear, 0.80f - 0.30f * up - 0.95f * left + 1.05f * ear, 0.10f - 0.95f * up + 0.55f * ear, 1);
    p->head_tilt = -0.07f * up + 0.10f * ear; p->browL = 0.22f * lost; p->browR = 0.14f * lost; p->turn -= 0.30f * up;
    p->eyes = EY_DOT; p->mshape = MO_FLAT; p->ears = 1 + 0.12f * lost + 0.05f * ear; p->blink = fmaxf(k_blinks(f, 81), k_pulse(f, 72, 4));
    p->armR = 0.43f; p->elbR = -0.14f; p->pawR = PW_HOLD;
}
static void carry_case(float scale, int ticket) {
    arrival_carry(scale);
    if (ticket) { sp_ticket(rig_hand_x[1] + 2.4f, rig_hand_y[1] + 1.6f, 0.72f, 0.12f, 1); rig_grip(1, 0, 0.8f * scale); }       /* caught under the handle at the sign */
}
void scene_a_gate(int f, int n) {
    Pose pose; gate_pose((float)f, &pose, NULL);
    wd_cam(-3 + 0.7f * (pose.x + 8), -5, 1.17f);
    float t = f / 30.0f, x, y, s, u = one_in((float)f - ARR_ROLL, &x, &y, &s);
    gate_back(t);
    if (u > 0 && u < 1) arrival_one(x, y, arrival_roll_angle((float)f - ARR_ROLL), s);
    gate_front(t);
    if (u <= 0) arrival_one(x, y - 1.3f * fabsf(sinf(2 * arrival_roll_angle((float)f - ARR_ROLL))), arrival_roll_angle((float)f - ARR_ROLL), 1);
    Skin k = sk_sunny(); rig_shadow = PAL_RAMP(RAMP_PEACH, 4); rig_play(&k, gate_pose, NULL, (float)f, NULL); carry_case(k.s, 1);
    (void)n;
}
void scene_a_gate_audio(double t0, double dur) {
    static const int M[8] = { 72, 76, 79, 76, 77, 81, 79, 0 };            /* HaHaland Day + walla, filtered by distance */
    for (int i = 0; i * 0.214 < 11.4; i++) if (M[i % 8]) tk_note(t0 + i * 0.214, 0.15, M[i % 8] - 12, TKV_TRI, 0.05f);
    for (int k = 0; k < 6; k++) tk_slide(t0 + k * 0.5, 0.3, 62 + k, 66 + k, TKV_TRI, 0.02f);
    for (int k = 0; k < 30; k++) {                                         /* tik, tik, tik: the same half turns, further and further in */
        float at = arrival_click(k) + ARR_ROLL; if (at < 0) continue; if (at > dur * 30 + 30) break;
        arrival_tick(t0 + at / 30.0, (k & 1 ? 0.085f : 0.060f) * (1 - 0.62f * wd_clamp01(at / 100)));
    }
}

/* ---------------------------------------------------------------- the fountain */
static void fountain_shot(float ta, int giggling, float g0, float cx) {
    static const uint8_t c[] = { PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_RAMP(RAMP_PEACH, 6) };
    tk_vgrad(0, 0, TW, TH, c, 2);
    wd_cam(cx, FOUNT_Y - 10, 2.15f);
    for (int i = 0; i < 9; i++) { float x = FOUNT_X - 66 + i * 21, y = FOUNT_Y - 47 + 2.4f * sinf(i * 1.4f); wd_line(x, y - 2.6f, x + 21, FOUNT_Y - 49.6f + 2.4f * sinf((i + 1) * 1.4f), 0.4f, PAL_PAINT(PAINT_CHOCOLATE, 1)); lantern(x, y + 0.4f * sinf(ta * 2 + i), 1.8f, STRIPE[i % 5]); }
    for (int k = 0; k < 8; k++) wd_blob(FOUNT_X - 80 + k * 34, FOUNT_Y - 37, 20, 12, 0, PAL_RAMP(RAMP_GRASS, 4), WB_SHADE);
    wd_rect(-300, FOUNT_Y - 30, 600, 200, PAL_RAMP(RAMP_PEACH, 6), 0);
    for (int k = 0; k < 6; k++) wd_line(-300, FOUNT_Y - 26 + k * k * 2.6f, 300, FOUNT_Y - 26 + k * k * 2.6f, 0.4f, PAL_RAMP(RAMP_PEACH, 5));
    for (int k = -6; k <= 9; k++) wd_line(FOUNT_X + k * 15, FOUNT_Y - 30, FOUNT_X + 12 + (k * 15 - 12) * 2.0f, FOUNT_Y + 40, 0.3f, PAL_RAMP(RAMP_PEACH, 5));
    wd_blob(FOUNT_X, FOUNT_Y + 5, 33, 5, 0, PAL_RAMP(RAMP_PEACH, 4), 0);
    set_fountain(ta * 30, giggling, g0 * 30);
}
/* notice the water, turn, lean and reach, take the page, read; hear the second laugh, stop
 * still, one step back, and off to find somebody. One clock runs through the insert. */
#define FX0 (FOUNT_X + 38)
#define FX1 (FOUNT_X + 28)
#define FX2 (FOUNT_X + 37)
static void fountain_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = f / 30.0f;
    float notice = seg(t, T_LATE + 0.05f, T_LATE + 0.28f), head = seg(t, T_LATE + 0.14f, T_LATE + 0.55f), reach = seg(t, T_FISH - 0.45f, T_FISH), lift = seg(t, T_FISH, T_FISH + 0.5f);
    float read = seg(t, T_FISH + 0.38f, T_FISH + 0.62f) * (1 - seg(t, T_ONTIME, T_ONTIME + 0.15f)), hear = seg(t, T_ONTIME, T_ONTIME + 0.14f), step = seg(t, T_BACK, T_BACK + 0.55f), go = seg(t, T_GO - 0.22f, T_GO + 0.18f);
    pose_rest(p, FX0, FOUNT_Y + 14);
    if (t < T_BACK) act_walk_to(p, f, (T_LATE + 0.32f) * 30, (T_LATE + 0.98f) * 30, FX0, FX1, 2);
    else if (t < T_GO) act_walk_to(p, f, T_BACK * 30, (T_BACK + 0.55f) * 30, FX1, FX2, 2);
    else act_walk_to(p, f, T_GO * 30, 13.6f * 30, FX2, FX2 + 62, 7);
    p->turn = lerp(-0.30f - 0.30f * head + 0.12f * read, 0.58f, go);
    p->lean += -0.13f * reach * (1 - lift) + 0.07f * hear * (1 - step);
    p->kneel += 0.40f * reach * (1 - lift);
    p->sq *= 1 + 0.07f * k_pulse(t, T_ONTIME, 0.26f);
    act_focus(p, lerp(-0.30f - 0.50f * head + 0.26f * read, 0.75f, go), lerp(-0.40f - 0.45f * notice + 0.10f * read, 0.90f, go), lerp(0.05f - 0.25f * notice + 0.95f * reach * (1 - lift) + 0.50f * read, -0.10f, go), 1);
    p->head_tilt = 0.12f * read - 0.07f * hear * (1 - go); p->head_dy = 0.5f * read - 0.8f * hear * (1 - step);
    p->ears = 1 + 0.10f * notice - 0.14f * reach * (1 - lift) + 0.16f * hear * (1 - go);
    p->eyes = hear > 0.5f && step < 0.4f ? EY_WIDE : EY_DOT; p->mshape = MO_FLAT; p->browL = 0.18f * notice + 0.30f * hear * (1 - go); p->browR = 0.08f * notice + 0.22f * hear * (1 - go);
    p->blink = fmaxf(k_pulse(f, (T_LATE + 0.7f) * 30, 4), fmaxf(k_pulse(f, (T_LOOKUP + 0.25f) * 30, 4), k_pulse(f, (T_BACK + 0.62f) * 30, 4)));
    p->armR = 0.43f; p->elbR = -0.14f; p->pawR = PW_HOLD; p->pawL = lift > 0.05f ? PW_HOLD : PW_PALM; p->armL = 0.4f;
    rig_contact(p, 0, p->x - lerp(9.6f, 11.4f, lift), p->y - lerp(5.8f, 12.4f, lift) + 0.5f * go * sinf(t * 9), reach, 1);
}
static void sunny_fountain(float ta) {
    Skin u = sk_sunny(); u.s = 0.94f; rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    rig_play(&u, fountain_pose, NULL, ta * 30, NULL); carry_case(u.s, 1);
    float a = -0.10f + 0.05f * sinf(ta * 2.3f), flop = 0.34f + 0.10f * sinf(ta * 2.9f) + 0.5f * wd_seg(ta, T_FISH + 0.5f, T_FISH) * wd_seg(ta, T_FISH - 0.01f, T_FISH);
    if (ta >= T_FISH) { sp_page_one(rig_hand_x[0], rig_hand_y[0], 0.86f, a, flop, ta, FOUNT_Y + 14.5f - rig_hand_y[0]); rig_grip(0, 0, 0.7f); }
    else if (ta >= T_LATE - 0.4f) {                                        /* it turns over in the water */
        float r = (ta - T_LATE) * 1.1f, x = FOUNT_X + 9 + 3.4f * seg(ta, T_LATE, T_FISH), w = 4.6f * fabsf(cosf(r));
        wd_quad(x - 5, FOUNT_Y - 8.6f - w * 0.32f, x + 4, FOUNT_Y - 8.9f - w * 0.32f, x + 5, FOUNT_Y - 8 + w * 0.32f, x - 4, FOUNT_Y - 7.7f + w * 0.32f, PAL_WHITE, PAL_PAINT(PAINT_SKY, 0));
    }
}
/* the page, close: the title held, every sentence gone, what is left of it in the margin */
static void page_insert(float t) {
    static const uint8_t w[] = { PAL_PAINT(PAINT_SKY, 2), PAL_PAINT(PAINT_SKY, 1) };
    tk_vgrad(0, 0, TW, TH, w, 2);
    for (int k = 0; k < 5; k++) { float r = fmodf(t * 9 + k * 26, 130) + 6; for (int q = 0; q < 40; q++) { float a = q * SP_PI / 20; tk_px((int)(34 + r * cosf(a)), (int)(118 + r * 0.42f * sinf(a)), PAL_WHITE); } }
    int x0 = 58, y0 = 3;
    tk_rect(x0 + 3, y0 + 3, 174, 160, PAL_PAINT(PAINT_SKY, 0)); tk_rect(x0, y0, 174, 160, PAL_WHITE); tk_frame(x0, y0, 174, 170, PAL_PAINT(PAINT_SKY, 0));
    for (int k = 0; k < 7; k++) tk_ellipse(x0 + 30 + (k * 53) % 140, 44 + (k * 31) % 104, 13 + k % 4 * 3, 7 + k % 3 * 2, PAL_RAMP(RAMP_PASTEL_PINK, 7));
    tk_text(90, 10, "WELCOME", PAL_PAINT(PAINT_NAVY, 1), 2); tk_text(90, 28, "SPEECH, p.1", PAL_PAINT(PAINT_NAVY, 1), 1);
    for (int i = 0; i < 8; i++) {
        int y = 44 + i * 14, n = 34 + (i * 23) % 9;
        for (int k = 0; k < n; k++) {                                       /* handwriting, once: it has run down the page */
            uint32_t h = tk_hash(k * 7u + i * 131u); int x = 98 + k * 3; if (h % 6 == 0) continue;
            int len = 2 + (h >> 3) % 4 + ((h >> 9) % 5 == 0 ? 5 : 0); tk_rect(x, y + (h >> 6) % 3, 2, len, PAL_PAINT(PAINT_SKY, (h >> 7) & 1));
        }
        tk_text(66, y, "Hee.", PAL_PAINT(PAINT_NAVY, 1), 1);
    }
    for (int k = 0; k < 4; k++) { float u = fmodf(t * 0.7f + k * 0.27f, 1); int x = 76 + k * 46; if (u > 0.35f) tk_rect(x, 60 + (int)((u - 0.35f) * 150), 2, 3, PAL_PAINT(PAINT_SKY, 1)); }
    sp_mitt(50, 132, -0.15f, 4, 190, 0.95f, 0, 0); sp_big_thumb(68, 130, -0.1f, 0.95f, 13);
    if (t < T_TICKET) return;
    float in = 1 - (1 - seg(t, T_TICKET, T_TICKET + 0.26f)), over = wd_spring(t * 30, (T_TICKET + 0.26f) * 30, -4, 0.55f, 0.16f);
    int cy = (int)(lerp(226, 100, in) + over), X = 22, Y = cy - 52;
    sp_ticket_flat(X, Y, 196, 104, 1);
    float a = seg(t, T_SAME1, T_SAME1 + 0.2f), b = seg(t, T_SAME2, T_SAME2 + 0.2f);
    int ha = t >= T_SAME1 && t < T_SAME1 + 0.1f ? -2 : 0, hb = t >= T_SAME2 && t < T_SAME2 + 0.1f ? -2 : 0;
    if (a > 0) { tk_rect(X + 73, Y + 43, 8 * 12, 16, PAL_RAMP(RAMP_PASTEL_PINK, 6)); tk_text(X + 73, Y + 44 + ha, "welcomed", PAL_PAINT(PAINT_CHERRY, 1), 2); tk_rect(X + 73, Y + 59, (int)(94 * a), 2, PAL_PAINT(PAINT_CHERRY, 1)); }
    if (b > 0) { tk_rect(90, 8, 84, 17, PAL_WHITE); tk_text(90, 10 + hb, "WELCOME", PAL_PAINT(PAINT_CHERRY, 1), 2); tk_rect(90, 25, (int)(82 * b), 2, PAL_PAINT(PAINT_CHERRY, 1)); }
    sp_mitt(X + 206, cy + 46, -2.75f, 252, 214, 0.92f, 0, 0); sp_big_thumb(X + 190, cy + 40, 0.3f, 0.92f, 13);
}
void scene_b_page(int f, int n) {
    float ta = 3.6f + f / 30.0f; (void)n;
    if (ta >= T_READ && ta < T_LOOKUP) { page_insert(ta); return; }
    int g = ta >= T_LATE && ta < T_LATE + 0.8f;
    fountain_shot(ta, g, T_LATE, FOUNT_X + 13); sunny_fountain(ta);
    if (g) tk_text_outline((int)wd_sx(FOUNT_X - 21), (int)wd_sy(FOUNT_Y - 27) - (int)((ta - T_LATE) * 6), "hee hee", PAL_WHITE, PAL_PAINT(PAINT_SKY, 0), 1);
}
void scene_b_page_audio(double t0, double dur) {
#define AT(ts) (t0 + (ts) - 3.6)
    /* [R8] the fountain giggles, late, at nobody (library take stand-in) */
    for (int k = 0; k < 2; k++) { tk_slide(AT(T_LATE) + k * 0.25, 0.08, 84, 89, TKV_SQ12, 0.1f); tk_slide(AT(T_LATE) + 0.01 + k * 0.25, 0.08, 72, 77, TKV_TRI, 0.08f); }
    tk_note(AT(T_FISH - 0.12), 0.2, 60, TKV_NOISE, 0.08f);                 /* fished out */
    for (int k = 0; k < 6; k++) tk_note(AT(T_FISH + 0.35) + k * 0.47, 0.03, 90 - (k % 3) * 2, TKV_SINE, 0.05f);
    tk_slide(AT(T_TICKET), 0.12, 62, 74, TKV_NOISE, 0.07f);
    tk_note(AT(T_SAME1), 0.35, 84, TKV_SINE, 0.16f); tk_note(AT(T_SAME2), 0.45, 84, TKV_SINE, 0.16f);        /* the same word: the same note */
    (void)dur;
#undef AT
}
void scene_c_ontime(int f, int n) {
    float ta = 8.8f + f / 30.0f; int g = ta >= T_ONTIME && ta < T_ONTIME + 0.45f; (void)n;
    fountain_shot(ta, g, T_ONTIME, FOUNT_X + 13 + 20 * seg(ta, T_GO, 13.2f)); sunny_fountain(ta);
    if (g) tk_text_outline((int)wd_sx(FOUNT_X - 21), (int)wd_sy(FOUNT_Y - 27), "...Hee.", PAL_WHITE, PAL_PAINT(PAINT_SKY, 0), 1);
}
void scene_c_ontime_audio(double t0, double dur) {
#define AT(ts) (t0 + (ts) - 8.8)
    tk_slide(AT(T_ONTIME), 0.12, 82, 78, TKV_SQ12, 0.12f); tk_slide(AT(T_ONTIME) + 0.01, 0.12, 70, 66, TKV_TRI, 0.1f);          /* on time this time */
    tk_note(AT(T_BACK + 0.28), 0.05, 45, TKV_NOISE, 0.1f);                                                                  /* one careful step back */
    for (int k = 0; k < 6; k++) tk_note(AT(T_GO + 0.24) + k * 0.31, 0.03, 48, TKV_NOISE, 0.06f);
    for (int k = 0; k < 8; k++) tk_note(AT(9.0) + k * 0.5, 0.03, 90 - (k % 3) * 2, TKV_SINE, 0.04f);                           /* it drips */
    (void)dur;
#undef AT
}
void tk_music(void) {}

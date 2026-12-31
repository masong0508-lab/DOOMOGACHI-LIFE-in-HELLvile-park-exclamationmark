/* sc49.c - SC49 (4-01) ACT CARD / EXT. BANDSTAND - NIGHT. His own card has a blank line on it. The town stands exactly
 * where Act Three left it. Nana gets as far as "Cl..."; the Mayor looks at the sky; Sunny opens their mouth and nothing
 * comes. So Sunny does the one thing they have done all day: holds the page up so that somebody can read it. Nobody
 * looks. Then somebody small sniffs. No words are given to Sunny. Every shot is a pure function of its frame. */
#include "tk.h"
#include "wd.h"
#include "sets.h"
#include "mayor.h"
#include "cast.h"
#include "show.h"
#include "story_props.h"
#include "freeze_set.h"
#include <math.h>
#include <string.h>
#define SHOTS(X) X(a_card, 3.0) X(b_held, 2.0) X(c_faces, 1.3) X(d_nana, 3.1) X(e_sky, 2.5) X(f_mouth, 3.2333) X(g_bead, 1.0667) X(h_take, 2.1667) X(h_paws, 0.9) X(i_high, 1.4333) X(j_nobody, 1.0) X(k_sniff, 1.3)
#include "scene_tl.h"
#undef SHOT
#define SHOT(name, ...) \
    void scene_##name(int f, int n) { float ta = (float)tk_scene_start(#name) + f / 30.0f; (void)n; G0 = ta - f / 30.0f; __VA_ARGS__ } \
    void scene_##name##_audio(double t0, double dur) { (void)t0; (void)dur; }
static float G0;
static float tm49(float f) { float t = f / 30; return t > G0 ? t : G0; }
#define bump fz_bump
static const float T_POP = 0.30f, T_CL = 7.40f, T_EYES = 8.73f, T_SKY = 9.45f, T_OPEN = 12.60f, T_PET = 13.87f, T_SHUT = 14.57f, T_LEAN = 15.40f, T_STEP = 16.80f, T_GRAB = 18.60f, T_LIFT = 18.70f, T_UP = 19.60f, T_SNIFF = 22.0f; enum { X_BY = 15 };

/* ------------------------------------------------ the Mayor's clipboard, in his own round hand; the whole night is on it */
static void card49(float t) {
    const uint8_t ink = PAL_PAINT(PAINT_NAVY, 1), red = PAL_PAINT(PAINT_CHERRY, 1), faint = PAL_PAINT(PAINT_BONE, 2); sp_board(0, 1); tk_rect(31, 18, 176, 142, PAL_PAINT(PAINT_BONE, 1)); tk_rect(29, 16, 176, 144, PAL_UI_CREAM); tk_frame(29, 16, 176, 150, PAL_PAINT(PAINT_CHOCOLATE, 1));
    /* from the sheet behind it: another hand, back to front, between his lines */
    { static uint8_t K[12][TW]; static const char *W[2] = { "You never asked", "where it went." }; for (int l = 0; l < 2; l++) { int y = 72 + l * 22, w = tk_text_w(W[l], 1) + 8, x0 = 184 - w; for (int j = 0; j < 12; j++) memcpy(K[j], tk_fb[y + j], TW); sp_other_hand(x0, y, W[l], faint); for (int j = 0; j < 12; j++) { uint8_t r[TW]; memcpy(r, tk_fb[y + j], TW); memcpy(tk_fb[y + j], K[j], TW); for (int i = 0; i < w; i++) if (r[x0 + i] == faint) tk_px(x0 + w - 1 - i, y + j, faint); } } }
    for (int i = 0; i < 6; i++) tk_rect(52, 47 + i * 21, 144, 1, PAL_PAINT(PAINT_BONE, 1));
    sp_board_clip(0);
    { int x = 186, y = 34; for (int k = 0; k < 8; k++) { float a = k * SP_PI / 4; tk_line(x + (int)(7 * cosf(a)), y + (int)(7 * sinf(a)), x + (int)(10 * cosf(a)), y + (int)(10 * sinf(a)), PAL_PAINT(PAINT_HONEY, 1)); } tk_circle(x, y, 5, PAL_PAINT(PAINT_LEMON, 1)); tk_ring(x, y, 5, PAL_PAINT(PAINT_HONEY, 0)); tk_px(x - 2, y - 1, SP_INK); tk_px(x + 2, y - 1, SP_INK); tk_line(x - 1, y + 2, x + 1, y + 2, SP_INK); }
    static const char *L[5] = { "18:00 Welcome!", "19:00 Bake-Off!", "20:00 Bandstand!", "21:00 (we don't do that)", "22:00 Bedtime! weather" }; for (int i = 0; i < 5; i++) tk_text(54, 37 + i * 21, L[i], ink, 1); for (int i = 0; i < 3; i++) sp_tick(36, 40 + i * 21, 1, red);
    tk_line(90, 109, 197, 108, red); tk_line(91, 111, 196, 111, red);                          /* underlined, twice */
    for (int k = 0; k < 3; k++) tk_line(88, 126 + (k & 1) - (k == 2), 139, 123 + k, ink);                          /* one hard stroke through Bedtime! */
    if (t >= T_POP) { float a = t - T_POP; int d = a < 0.034f ? -3 : a < 0.067f ? 1 : 0; tk_text(54, 142 + d, "23:00", ink, 1); tk_rect(92, 150 + d, 62, 1, ink); }
}
SHOT(a_card, { card49(ta); })

/* ------------------------------------------------ the held town */
static void flame49(float t) { float l = k_ease(t, T_LEAN, T_LEAN + 0.38f), q = 0.10f * sinf(t * 19) * l; fz_flame(lerp(0.62f, 0.56f, l), 0.62f, 0.20f + 0.75f * l + q, 1); }
/* 0 = the sheet is in his paws, 1 = it is Sunny's */
static float taken(float t) { return k_ease(t, T_LIFT, T_LIFT + 0.34f); }
/* its two lower corners on the way: up, over the candles, and to Sunny's chest */
static void sheet_way(float t, float *ax, float *ay, float *bx, float *by) { float g = taken(t), q = fz_c01((g - 0.17f) / 0.83f), up = 9.5f * sinf(3.14159265f * powf(g, 0.72f)); *ax = lerp(-5, 14.0f, q); *bx = lerp(3, 22.4f, q); *ay = lerp(-18.5f, -19.6f, g) - up - 1.1f * sinf(3.14159265f * g); *by = lerp(-18.5f, -19.6f, g) - up; }
static float up49(float t) { return k_back(t, T_UP, T_UP + 0.27f, 1.3f); }
static void sunny_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm49(f); ca_pose(p, X_SUNNY, Y_STAGE, -0.24f, -0.9f, -0.1f); p->plant = 1; p->mshape = MO_FLAT; p->browL = 0.42f; p->browR = 0.26f; p->armL = 0.55f; p->armR = 0.5f; p->pawL = p->pawR = PW_HOLD; p->ear_one[0] = -0.62f * (1 - seg(t, 12.2f, 12.4f)); act_focus(p, -0.62f, -0.80f, 0.20f, 1);
    if (t >= 11.5f && t < 16.0f) {                                /* the mouth opens, eight frames; nothing; it closes, thirteen */
        float o = seg(t, T_OPEN, T_OPEN + 0.27f) * (1 - seg(t, T_SHUT, T_SHUT + 0.43f)), pet = seg(t, T_PET + 0.10f, T_PET + 0.26f) * (1 - seg(t, T_SHUT + 0.25f, T_SHUT + 0.45f)), low = seg(t, T_SHUT + 0.10f, T_SHUT + 0.5f); p->turn = -0.10f; act_focus(p, -0.18f, lerp(-0.35f, 0, pet), lerp(-0.10f + 0.6f * low, -0.90f, pet), 1); p->browL = p->browR = 0.30f + 0.30f * o - 0.10f * low; p->ears = 1 + 0.10f * o - 0.26f * low; p->sq = 1 + 0.03f * o - 0.02f * low; p->head_dy = 0.7f * low; if (o > 0.03f) act_say(p, o > 0.45f ? SAY_ROUND : SAY_SMALL, 0.75f * o); p->smile = -0.25f * low; p->ear_one[0] = 0;
    }
    if (t >= 16.0f) {                                             /* the sheet; two steps; the paw goes out; and it is taken */
        act_walk_to(p, f, T_STEP * 30, (T_STEP + 0.95f) * 30, X_SUNNY, X_BY, 3); p->pawL = p->pawR = PW_HOLD; float see = seg(t, 16.25f, 16.45f), r = k_ease(t, 18.10f, 18.52f), tn = seg(t, 19.27f, 19.45f); act_focus(p, lerp(-0.55f, 0, tn), lerp(lerp(-0.2f, -0.95f, see), 0.0f, tn), lerp(0.5f, 0.15f, tn) - 0.85f * up49(t), 1); p->turn = -0.22f * (1 - tn); p->browL = p->browR = 0.32f + 0.10f * up49(t); p->ear_one[0] = -0.40f * see * (1 - tn);
        if (t >= 18.36f && t < 19.26f) { float ax, ay, bx, by, a = k_ease(t, 18.30f, 18.58f), g = taken(t); sheet_way(t, &ax, &ay, &bx, &by); p->x = 18.2f; p->turn = -0.29f; act_focus(p, -0.5f, -0.9f, 0.5f, 1); rig_contact(p, 0, lerp(p->x - 6.5f, bx + 0.4f, a), lerp(p->y - 7.4f, by - 0.6f, a), 1, 1); p->lean = -0.17f * a * (1 - g); p->pawL = t < T_GRAB ? PW_SPREAD : PW_HOLD; }
        else if (t < 19.26f) { rig_contact(p, 0, lerp(p->x - 5.2f, 5.0f, r), lerp(p->y - 7.4f, -18.7f, r), r, 1); p->lean = -0.11f * r; }
        else { float u = up49(t), dip = k_pulse(t, T_UP - 0.14f, 0.2f); p->sq = 1 - 0.09f * dip + 0.05f * u; p->ears = 1 - 0.45f * u; p->head_dy = 0.6f * u; p->pawL = p->pawR = PW_FIST; p->shrugL = p->shrugR = 1.0f * u; p->armL = p->armR = 0.9f; rig_contact(p, 0, p->x - lerp(4.4f, 11.8f, u), p->y - lerp(9.2f, 18.0f, u), 1, 1); rig_contact(p, 1, p->x + lerp(4.4f, 11.8f, u), p->y - lerp(9.2f, 18.0f, u), 1, -1); }
        if (t > T_SNIFF) { float e = k_back(t, T_SNIFF + 0.42f, T_SNIFF + 0.60f, 1.5f), l = seg(t, T_SNIFF + 0.66f, T_SNIFF + 0.82f); p->ear_one[1] = 0.35f * e; act_focus(p, 0.22f * l, 0.85f * l, lerp(-0.70f, 0.35f, l), 1); }
    }
    act_idle(p, f, 12, 0.22f); p->blink = bump(t, 4.2f, 0.13f) + bump(t, 12.25f, 0.13f) + bump(t, T_SHUT + 0.30f, 0.14f) + bump(t, 16.18f, 0.12f) + bump(t, 20.35f, 0.13f) + bump(t, T_SNIFF + 0.60f, 0.11f);
}
static void draw_sunny(float t) {
    Skin k = sk_sunny(); k.s = 0.92f; rig_play(&k, sunny_pose, NULL, t * 30, NULL); float hx = rig_head_x, ty = rig_top_y; Pet q; rig_pet_rest(&q, hx, ty + 1.35f, 0.66f, t * 30); q.horn = 1; q.look_x = -0.5f; float over = 0;
    if (t >= 11.5f && t < 16.0f) { over = k_ease(t, T_PET, T_PET + 0.27f) * (1 - k_ease(t, T_SHUT + 0.42f, T_SHUT + 0.62f)); q.sq = 1 - 0.16f * bump(t, T_PET - 0.12f, 0.16f); q.look_x = 0; q.look_y = over > 0.5f ? -0.9f : 0.5f; if (over > 0.6f) q.y = ty + 0.9f; }
    if (t > T_SNIFF) { float l = k_back(t, T_SNIFF + 0.12f, T_SNIFF + 0.26f, 1.4f); q.look_x = lerp(-0.2f, 1, l); q.look_y = 0.6f * l; q.lean = 0.16f * l; } else if (t >= 19.26f) q.look_x = 0;
    if (t >= 19.26f) fz_hold_up(X_BY, Y_STAGE, up49(t), 0, t);
    fz_pet_over(&q, over);
}
static void all49(float t) {
    pa_reset(); fz_stage(t); fz_glow(0.62f, 1); fz_bones(t, 0, 0); a4_fuzz(t, -1, t < T_LIFT, 0);
    int fly = t >= T_LIFT && t < 19.26f, over = taken(t) > 0.30f; float ax, ay, bx, by; sheet_way(t, &ax, &ay, &bx, &by); if (fly && !over) a4_sheet(ax, ay, bx, by, 0);                          /* his paws stay */
    fz_tray(24.5f); flame49(t); pa_reset(); fz_bloom(t, -1); draw_sunny(t); pa_reset(); if (fly && over) { a4_sheet(ax, ay, bx, by, 0); wd_blob_ol(rig_hand_x[0], rig_hand_y[0], 2.0f, 1.9f, 0, PAL_PAINT(PAINT_BONE, 2), INK, WB_OUT | WB_SHADE); }
    { Skin k = gn_pip_skin(); Pose p; float ck = k_blinks(t * 30, 7); ca_pose(&p, X_PIP, Y_GROUND, -0.24f, -0.5f, -0.2f); p.browL = p.browR = 0.6f; p.mshape = MO_WOBBLE; p.pawL = p.pawR = PW_HOLD; rig_contact(&p, 0, p.x - 2.0f, p.y - 5.2f, 1, 1); rig_contact(&p, 1, p.x + 1.4f, p.y - 5.4f, 1, -1); p.ears = 0.8f; act_idle(&p, t * 30, 21, 0.3f); p.blink = ck; rig_draw(&k, &p, NULL, t * 30); sp_flops(rig_body_x - 4.2f, rig_body_y + 1.1f, 0.62f, -0.95f, 1, 0, -1, 0); for (int h = 0; h < 2; h++) wd_blob_ol(rig_hand_x[h], rig_hand_y[h], 1.1f, 1.05f, 0, PAL_WHITE, INK, WB_OUT | WB_SHADE); }
    /* her mouth works; it finds the first sound; the sound dies in it */
    float try1 = bump(t, 6.62f, 0.26f) * 0.30f, try2 = bump(t, 6.98f, 0.30f) * 0.38f, cl = seg(t, T_CL, T_CL + 0.07f) * (1 - seg(t, T_CL + 0.34f, T_CL + 0.88f)); fz_nana(t, -1, k_ease(t, T_EYES, T_EYES + 0.20f), fmaxf(fmaxf(try1, try2), 0.62f * cl), SAY_SMALL);
    fz_mayor(t, -1, seg(t, T_SKY, T_SKY + 0.75f)); pa_reset();
}
SHOT(b_held, { wd_cam(-15, -25, 2.25f); all49(ta); })
SHOT(c_faces, { fz_town(fz_held_pose, ta, -3, -4, 2.05f, -999); fz_bead_near(ta); })
SHOT(d_nana, { wd_cam(84, -15, 3.7f); all49(ta); fa_caption("Cl...", ta, T_CL, 0.9f); })
SHOT(e_sky, { wd_cam(94, -21, 3.9f); all49(ta); })
SHOT(f_mouth, { wd_cam(19, -27.5f, 4.6f); all49(ta); })
SHOT(g_bead, { fz_close(ta, 1, 1, flame49); })
SHOT(h_take, { wd_cam(7, -25, 2.75f); all49(ta); })
/* his paws, holding nothing */
SHOT(h_paws, { wd_cam(1.5f, -21.0f, 7.2f); all49(ta); })
SHOT(i_high, { wd_cam(X_BY, -39, 2.6f); all49(ta); })
/* from behind the page: a hundred faces, and none of them turned to it */
SHOT(j_nobody, {
    fz_town(fz_held_pose, ta, -3, -9, 1.85f, -40); wd_cam(120, 80, 1); float w = 0.8f * sinf(ta * 5);
    wd_line(70, 172, 84 + w, 127, 17, INK); wd_line(170, 172, 156 + w, 127, 17, INK); wd_line(70, 172, 84 + w, 127, 14, PAL_PAINT(PAINT_SKY, 0)); wd_line(170, 172, 156 + w, 127, 14, PAL_PAINT(PAINT_SKY, 0));
    wd_quad(83 + w, 128, 157 + w, 128, 159 + w * 1.6f, 34, 86 + w * 1.6f, 36, PAL_PAINT(PAINT_BONE, 1), INK); wd_quad(145 + w, 128, 157 + w, 128, 159 + w * 1.6f, 34, 147 + w * 1.6f, 34.5f, PAL_PAINT(PAINT_BONE, 0), 0); for (int k = 0; k < 7; k++) { static const uint8_t L[7] = { 30, 44, 40, 24, 46, 20, 34 }; wd_rect(141 - L[k] + w, 46 + k * 11, L[k], 2, PAL_PAINT(PAINT_BONE, 0), 0); }
    for (int q = 0; q < 2; q++) { float x = (q ? 157 : 83) + w; wd_blob_ol(x, 128, 10.5f, 10, 0, PAL_PAINT(PAINT_BONE, 1), INK, WB_OUT | WB_SHADE); wd_blob_ol(x + (q ? -5 : 5), 119, 4.6f, 6.4f, q ? 0.3f : -0.3f, PAL_PAINT(PAINT_BONE, 2), INK, WB_OUT); }
})
SHOT(k_sniff, { wd_cam(X_BY, -39, 2.6f); all49(ta); fa_caption("(sniff)", ta, T_SNIFF, 1.0f); })

/* ------------------------------------------------ sound: a bell, one sound, three steps, paper, one sniff. Nothing is scored */
static void ring_out(double t, int m, float len, int wave, float v) { static const float L[4] = { 0.28f, 0.52f, 0.76f, 1 }, V[4] = { 0.34f, 0.28f, 0.22f, 0.16f }; for (int k = 0; k < 4; k++) tk_note(t, len * L[k], m, wave, v * V[k]); }
void tk_music(void) {
    ring_out(0, 82, 1.7f, TKV_SINE, 0.34f); ring_out(0, 94, 0.7f, TKV_SINE, 0.09f); tk_note(0, 0.02, 60, TKV_NOISE, 0.10f); tk_note(T_POP, 0.03, 74, TKV_TRI, 0.10f);
    { static const float R[7] = { 3.35f, 3.42f, 3.96f, 4.70f, 4.76f, 5.55f, 6.05f }; for (int k = 0; k < 7; k++) tk_note(R[k], 0.018, 88 + (k * 5) % 7, TKV_TRI, 0.13f); }                          /* bones, very small */
    tk_note(T_CL, 0.05, 82, TKV_NOISE, 0.05f); tk_note(T_CL + 0.03, 0.12, 60, TKV_TRI, 0.13f); tk_note(T_CL + 0.15, 0.14, 58, TKV_TRI, 0.06f);
    for (int i = 0; i < 3; i++) tk_note(T_STEP + 0.26 + i * 0.32, 0.06, 57 + (i & 1) * 2, TKV_NOISE, 0.17f);
    tk_note(T_GRAB, 0.025, 82, TKV_NOISE, 0.12f); for (int k = 0; k < 4; k++) tk_note(T_LIFT + 0.02 + k * 0.06, 0.03, 78 + (k * 3) % 5, TKV_NOISE, 0.16f); tk_slide(T_UP, 0.26, 66, 80, TKV_NOISE, 0.15f); tk_note(T_UP + 0.27, 0.03, 80, TKV_NOISE, 0.16f);
    tk_slide(T_SNIFF, 0.10, 86, 92, TKV_NOISE, 0.17f); tk_slide(T_SNIFF + 0.13, 0.16, 84, 95, TKV_NOISE, 0.22f);
}

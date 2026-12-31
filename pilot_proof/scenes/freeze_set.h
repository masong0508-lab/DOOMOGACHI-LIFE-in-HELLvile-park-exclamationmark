/* freeze_set.h - THE BANDSTAND WHILE THE TOWN STANDS STILL, and after: the pieces that SC46, SC49, SC50, SC52 and
 * SC51 share. The stage marks are act4b_common.h's. The tray with the three candles stands in front of Fuzz, as in
 * Act Two: the last flame is a story point. The crowd is seen from the stage, at its real size.
 * Nothing here has a memory: a frame can be drawn alone. t is in seconds. */
#ifndef PILOT_FREEZE_SET_H
#define PILOT_FREEZE_SET_H
#include "act4b_common.h"
#include "giggle_night.h"
#include "dark_set.h"
#include <string.h>
static const uint8_t FZ_B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
static inline float fz_c01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static inline float fz_bump(float t, float a, float len) { return t <= a || t >= a + len ? 0 : sinf(3.14159265f * (t - a) / len); }

/* ================================================================ the last candle. Its wick stands at (FZ_X, FZ_Y) */
#define FZ_X 7.0f
#define FZ_Y (-23.6f)
/* h = half its height (gold 2.3, tall 4.2, the bead .62), w = its width, lean in radians. In a wide shot the bead keeps a size that can be seen */
static inline void fz_flame_at(float X0, float Y0, float h, float w, float lean, int blue) {
    float cx = X0 + sinf(lean) * h * 0.55f, cy = Y0 - cosf(lean) * h * 0.55f + (blue ? 0.1f : 0);
    wd_line(X0, Y0 + 0.6f, X0 + 0.05f, Y0 - 0.4f, 0.34f, INK);
    if (blue) { float m = wd_z < 3.4f ? 1.75f / wd_z : 0, rx = fmaxf(w * 0.95f, m), ry = fmaxf(h * 1.05f, m * 1.25f); if (m > 0) nf_halo(cx, cy - ry * 0.3f, rx * 1.2f, rx * 4.6f, PAL_PAINT(PAINT_COBALT, 0), 0.8f); wd_blob_ol(cx, Y0 - ry * 0.55f, rx, ry, lean, PAL_PAINT(PAINT_COBALT, 1), PAL_PAINT(PAINT_NAVY, 1), 0); wd_blob(cx, Y0 - ry * 0.40f, rx * 0.6f, ry * 0.55f, lean, PAL_PAINT(PAINT_SKY, 2), 0); return; }
    float tx = X0 + sinf(lean) * h * 1.65f, ty = Y0 - cosf(lean) * h * 1.65f; wd_blob_ol(cx, cy, w, h * 0.72f, lean, PAL_PAINT(PAINT_HONEY, 1), PAL_PAINT(PAINT_TANGERINE, 0), 0); wd_tri(cx - w * 0.78f * cosf(lean), cy - w * 0.78f * sinf(lean) - h * 0.2f, cx + w * 0.78f * cosf(lean), cy + w * 0.78f * sinf(lean) - h * 0.2f, tx, ty, PAL_PAINT(PAINT_HONEY, 1));
    wd_blob(cx, cy + h * 0.10f, w * 0.62f, h * 0.52f, lean, PAL_PAINT(PAINT_LEMON, 1), 0); wd_blob(cx, cy + h * 0.24f, w * 0.34f, h * 0.28f, lean, PAL_WHITE, 0);
}
static inline void fz_flame(float h, float w, float lean, int blue) { fz_flame_at(FZ_X, FZ_Y, h, w, lean, blue); }
/* what the flame gives the stage behind them; drawn before the players */
static inline void fz_glow(float h, int blue) {
    float k = h / 2.3f; if (blue) { nf_halo(FZ_X, FZ_Y, 2.5f, 12, PAL_PAINT(PAINT_NAVY, 1), 0.55f); return; }
    nf_halo(FZ_X, FZ_Y - 2, 8 * k, 30 * k, PAL_RAMP(RAMP_WOOD, 0), 0.75f); nf_halo(FZ_X, FZ_Y - 2, 4 * k, 16 * k, PAL_RAMP(RAMP_WOOD, 1), 0.65f);
}
/* the tray and its three candles, without the flame */
static inline void fz_tray(float t) { ca_tray(); for (int k = 0; k < 3; k++) ca_candle(-7 + k * 7, -18, t, 0, -1); }

/* ================================================================ the possessed ribs: light in the bars; wet 0..1 = the water ran over them (one shade less), out 0..1 = it leaves, from the top rib down */
static inline void fz_rib_light(const Bones *b, float wet, float out) {
    if (out <= 0) fog_rib_light(b, 0.24f + 0.30f * (1 - wet));
    if (wet > 0) for (int i = 0; i < 6; i++) { float x, y, on = seg(wet, i / 6.0f, i / 6.0f + 0.2f) * (1 - seg(out, i / 6.0f, (i + 1) / 6.0f)), w = (6.5f - fabsf(i - 2.5f) * 0.6f); if (on < 0.1f) continue; fog_bone_point(b, b->rib_dx * ((i & 1) ? 1 : -0.7f), -(31 - (2.5f + (i - 2.5f) * 1.04f) * 2.6f), &x, &y); wd_blob(x, y, w * 0.9f, 0.86f, 0, PAL_PAINT(PAINT_LAVENDER, 0), 0); wd_blob(x - 0.6f, y - 0.2f, w * 0.55f, 0.32f, 0, PAL_PAINT(PAINT_SKY, 2), 0); }
    if (out < 0.9f) fog_red_eyes(b, 3);
}

/* the light has gone and nobody is home yet: two dark sockets */
static inline void fz_dark_eyes(const Bones *b) { float hy = -41 * b->s * b->squash, p = hy + 5.5f * b->s, c = cosf(b->skull_tilt), s = sinf(b->skull_tilt); for (int i = 0; i < 2; i++) { float lx = ((i ? 2.4f : -2.4f) + 0.2f) * b->s, ax = lx * c - (hy - p) * s + b->skull_dx * b->s, ay = p + lx * s + (hy - p) * c + b->skull_dy * b->s, x, y; fog_bone_point(b, ax, ay, &x, &y); wd_blob(x, y, 1.75f * b->s, 1.95f * b->s, 0, INK, 0); wd_blob(x + 0.2f, y + 0.9f, 1.0f * b->s, 0.7f * b->s, 0, PAL_PAINT(PAINT_CHARCOAL, 0), 0); } }

/* ================================================================ the town, from the stage: two rows of grown-ups and the dark fair */
enum { FZ_N = 12 };
static const uint8_t FZ_WHO[FZ_N] = { 18, 3, 21, 30, 12, 7, 2, 22, 32, 20, 29, 15 };
static const float FZ_CX[FZ_N] = { -46, -27, -8, 11, 30, 49, -56, -37, -18, 1, 20, 40 };
static inline float fz_cy(int i) { return i < 6 ? 22.0f : 8.0f; }
static inline float fz_cs(int i) { return i < 6 ? 0.98f : 0.86f; }
static inline void fz_faces(PoseFn fn, float t, int a, int b, int cold) { for (int i = a; i < b; i++) { Skin k = sk_citizen(FZ_WHO[i]); k.s = fz_cs(i); if (i < 6) { k.rim = cold ? PAL_PAINT(PAINT_COBALT, 1) : PAL_PAINT(PAINT_HONEY, 1); k.rim_side = FZ_CX[i] < 0 ? 1 : -1; } rig_shadow = PAL_PAINT(PAINT_JET, 0); rig_play(&k, fn, &i, t * 30, NULL); } }
/* fz_dim(1, 0) ... draw ... fz_dim(0, n): what was drawn in between goes n shades down */
static inline void fz_dim(int on, int n) { static uint8_t D[TH][TW]; if (on) { memcpy(D, tk_fb, sizeof D); return; } for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) if (tk_fb[j][i] != D[j][i]) for (int k = 0; k < n; k++) tk_fb[j][i] = wd_dk(tk_fb[j][i]); }
static inline void fz_bones_near(float t) {                                 /* himself, close to us and against the fair: only a shape, with his own light on its edge */
    static uint8_t S[TH][TW]; const uint8_t KEY = PAL_PAINT(PAINT_SLIME, 2); memcpy(S, tk_fb, sizeof S); memset(tk_fb, KEY, sizeof S); wd_cam(-57.4f, -42.0f, 4.7f); Bones b; bones_default(&b, X_BONES, Y_STAGE, 1, t * 30); bones_lod = 1; b.open = 1; b.possess = 0; b.hitL = 0.12f; b.hitR = 0.16f; b.rib_gap = 0.10f; b.lean = 0.04f; bones_act_twitch(&b, t * 30, 1.0f); bones_draw(&b);
    static uint8_t D[TH][TW]; memcpy(D, tk_fb, sizeof D);
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) { uint8_t c = D[j][i]; if (c == KEY) { tk_fb[j][i] = S[j][i]; continue; } int e = (i > 0 && D[j][i - 1] == KEY) || (j > 0 && D[j - 1][i] == KEY), red = c == PAL_PAINT(PAINT_CHERRY, 0) || c == PAL_PAINT(PAINT_CHERRY, 1) || c == PAL_PAINT(PAINT_CHERRY, 2) || c == PAL_PAINT(PAINT_BLOOD, 1) || c == PAL_PAINT(PAINT_BLOOD, 2); tk_fb[j][i] = e ? PAL_PAINT(PAINT_GRAPE, 1) : red && i < 170 ? PAL_PAINT(PAINT_BLOOD, 0) : PAL_PAINT(PAINT_JET, 0); }
}
static inline void fz_bead_near(float t) {                                  /* the last candle, close to us: the whole light there is */
    const float X = 23, Y = 122; wd_cam(120, 80, 1); float f = 0.6f * sinf(t * 21) + 0.4f * sinf(t * 33); wd_rect(X - 8, Y + 4, 16, 60, PAL_PAINT(PAINT_LAVENDER, 1), INK); wd_rect(X - 7.4f, Y + 4, 4.5f, 60, PAL_PAINT(PAINT_LAVENDER, 0), 0); wd_blob_ol(X, Y + 4, 8, 2.4f, 0, PAL_PAINT(PAINT_LAVENDER, 2), INK, 0); wd_line(X, Y + 4, X + 0.3f, Y - 3, 1.5f, INK);
    wd_blob_ol(X + 0.3f, Y - 6, 4.2f + 0.25f * f, 5.6f + 0.4f * f, 0, PAL_PAINT(PAINT_COBALT, 1), PAL_PAINT(PAINT_NAVY, 1), 0); wd_blob(X + 0.3f, Y - 4.8f, 2.2f, 3.0f, 0, PAL_PAINT(PAINT_SKY, 2), 0);
}

/* ================================================================ the three candles, close. d 0..1 = the light goes down: gold, dim, blue, each sinking into the next. paper = the sheet is in his paw */
static inline void fz_state(float t, float d, int paper, void (*flame)(float), int g) {
    static const uint8_t N[4] = { PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_CHOCOLATE, 0) }; tk_vgrad(0, 0, TW, TH, N, 4); wd_cam(4.6f, -24.6f, 9);
    nf_halo(FZ_X, FZ_Y - 2, 5 * (1 - d) + 0.5f, 15 * (1 - d) + 2, g == 2 ? PAL_PAINT(PAINT_NAVY, 1) : PAL_RAMP(RAMP_WOOD, 2), 0.95f); if (g < 2) nf_halo(FZ_X, FZ_Y - 2, 2.5f * (1 - d), 8 * (1 - d), PAL_RAMP(RAMP_WOOD, 3), 0.8f);
    static const uint8_t P[3] = { PAL_UI_CREAM, PAL_PAINT(PAINT_BONE, 0), PAL_PAINT(PAINT_NAVY, 2) }, L[3] = { PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_LAVENDER, 0), PAL_PAINT(PAINT_NAVY, 1) }, W[3] = { PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_NAVY, 0) }, F[3] = { PAL_PAINT(PAINT_CARAMEL, 1), PAL_PAINT(PAINT_CARAMEL, 0), PAL_PAINT(PAINT_CHOCOLATE, 0) };
    if (paper) { wd_quad(-9.4f, -36, 2.6f, -36, 2.9f, -20.4f, -9.1f, -19.8f, P[g], INK); for (int k = 0; k < 6; k++) { float y = -33.4f + k * 2.3f; wd_rect(-9.2f, y + 0.9f, 11.6f, 0.14f, L[g], 0); if (k < 5) for (int j = 0; j < 6 - (k * 5) % 4; j++) wd_rect(-8.4f + j * 1.35f, y - 0.25f, 0.95f, 0.55f, W[g], 0); } }
    wd_blob_ol(1.6f, -20.2f, 2.5f, 2.0f, -0.15f, F[g], INK, WB_OUT | (g < 2 ? WB_SHADE : 0)); wd_blob_ol(0.4f, -21.6f, 1.2f, 0.95f, -0.3f, F[g], INK, WB_OUT); wd_blob_ol(-7.6f, -20.0f, 2.5f, 2.0f, 0.1f, F[g], INK, WB_OUT | (g < 2 ? WB_SHADE : 0));
    static const uint8_t T[3] = { PAL_PAINT(PAINT_TANGERINE, 0), PAL_PAINT(PAINT_RUST, 0), PAL_PAINT(PAINT_CHOCOLATE, 0) }, C[3] = { PAL_UI_CREAM, PAL_PAINT(PAINT_BONE, 1), PAL_PAINT(PAINT_LAVENDER, 0) }, K[3] = { PAL_PAINT(PAINT_BONE, 1), PAL_PAINT(PAINT_BONE, 0), PAL_PAINT(PAINT_NAVY, 2) }; wd_rect(-40, -18.0f, 90, 12, T[g], INK); wd_rect(-40, -17.9f, 90, 0.30f, g ? T[g] : PAL_PAINT(PAINT_HONEY, 1), 0);
    for (int k = 0; k < 3; k++) { float x = -7 + k * 7; wd_rect(x - 1.35f, -23.2f, 2.7f, 5.4f, C[g], INK); wd_rect(x - 1.25f, -23.1f, 0.8f, 5.2f, K[g], 0); wd_blob_ol(x, -23.2f, 1.35f, 0.42f, 0, g < 2 ? PAL_WHITE : PAL_PAINT(PAINT_LAVENDER, 1), INK, 0); if (k < 2) { wd_line(x, -23.2f, x + 0.35f, -24.3f, 0.28f, INK); wd_blob(x + 0.35f, -24.3f, 0.2f, 0.2f, 0, PAL_PAINT(PAINT_CHARCOAL, 1), 0); } }
    wd_blob_ol(8.1f, -21.9f, 0.38f, 1.2f, 0, C[g], INK, WB_OUT); flame(t);
}
static inline void fz_close(float t, float d, int paper, void (*flame)(float)) {
    float m = seg(d, 0.18f, 0.48f) + seg(d, 0.60f, 0.90f); int g = m >= 2 ? 2 : (int)m; fz_state(t, d, paper, flame, g); float q = m - g; if (g > 1 || q < 0.02f) return;
    static uint8_t A[TH][TW]; memcpy(A, tk_fb, sizeof A); fz_state(t, d, paper, flame, g + 1); for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) if (q * 16 <= FZ_B[(j & 3) * 4 + (i & 3)] + 0.5f) tk_fb[j][i] = A[j][i];
}
/* ================================================================ the ones who are held. thaw < 0: nobody moves; else the second their clocks start again */
static inline void fz_bones(float t, float out, int still) {
    Bones b; bones_default(&b, X_BONES, Y_STAGE, 1, t * 30); bones_lod = 1; b.open = 1; b.possess = 0.70f * (1 - out); b.hitL = 0.12f; b.hitR = 0.16f; b.rib_gap = 0.04f; if (!still && out < 1) bones_act_twitch(&b, t * 30, 0.275f * (1 - out)); if (out > 0.9f) { b.skull_tilt = 0.10f * seg(out, 0.9f, 1); b.jaw = 0.12f; } bones_draw(&b); fz_rib_light(&b, 1, out); if (out > 0.86f) fz_dark_eyes(&b);
}
/* the stage, with nothing in front of Fuzz yet */
static inline void fz_steps(void) { for (int i = 0; i < 3; i++) wd_rect(20 + i * 7, -10 + i * 3.4f, 40 - i * 7, 3.4f, PAL_PAINT(PAINT_SILVER, i & 1), PAL_PAINT(PAINT_CHARCOAL, 1)); }
static inline void fz_stage(float t) { (void)t; ca_stage(24.5f); fz_steps(); }
static inline void fz_bloom(float t, float thaw) {
    float u = thaw < 0 ? 0 : seg(t, thaw + 0.10f, thaw + 0.75f), pop = thaw < 0 ? 0 : fz_bump(t, thaw + 0.10f, 0.34f); Skin b = sk_bloom(); Pose p; ca_pose(&p, X_BLOOM, -3.2f, lerp(-0.72f, -0.32f, u), -0.85f, -0.1f); p.armL = 0.5f; p.armR = 0.6f - 0.16f * u; p.browL = 0.16f; p.browR = 0.10f; p.lid = 0.15f * (1 - u); p.sq = 1 + 0.035f * pop; if (u > 0.01f) act_idle(&p, (t - thaw - 0.1f) * 30, 21, 0.34f * u); p.blink = thaw >= 0 ? fz_bump(t, thaw + 0.16f, 0.13f) : 0; rig_draw(&b, &p, NULL, u * 30);
}
static inline void fz_nana(float t, float thaw, float eye, float mouth, int shape) {
    float n = thaw < 0 ? 0 : seg(t, thaw, thaw + 0.7f), pop = thaw < 0 ? 0 : fz_bump(t, thaw, 0.36f); Skin k = sk_nana(); Pose p; ca_pose(&p, X_NANA, Y_GROUND, -0.24f, lerp(-0.8f, 0.92f, eye) * (1 - n) - 0.8f * n, 0.05f * eye); p.armL = 0.55f; p.armR = 0.61f; p.elbL = -0.55f; p.elbR = -0.6f; p.pawL = p.pawR = PW_PALM; p.browL = 0.19f + 0.16f * eye * (1 - n); p.browR = 0.14f + 0.16f * eye * (1 - n); p.sq = 1 + 0.04f * pop; p.mshape = n > 0.5f ? MO_SMILE : MO_FLAT; if (n > 0.01f) act_idle(&p, (t - thaw) * 30, 4, 0.28f * n); if (mouth > 0.02f) act_say(&p, shape, mouth); p.blink = thaw >= 0 ? fz_bump(t, thaw + 0.08f, 0.13f) : 0; rig_draw(&k, &p, NULL, n * 30);
}
/* he sits on his bale, the clipboard flat on his knees. up 0..1 = he looks at the sky (the eyes go first) */
static inline void fz_mayor(float t, float thaw, float up) {
    float m = thaw < 0 ? 0 : seg(t, thaw, thaw + 0.8f), stut = 0; if (thaw >= 0 && t > thaw) { float a = (t - thaw) * 30; stut = a < 3 ? 0.5f : a < 7 ? 0 : a < 10 ? 0.7f : a < 13 ? 0 : 1; } Mayor y; mayor_default(&y, X_MAYOR, 4, 0.90f, m > 0 ? (t - thaw) * 30 : 0); y.flip = -1; y.squash = 0.885f - 0.03f * m; float ey = fz_c01(up * 2), hd = seg(up, 0.35f, 1);
    y.look_y = lerp(lerp(0.90f, -0.95f, ey), 0.2f, m); y.look_x = lerp(-0.2f, 0.1f, ey) - 0.35f * m; y.head_pitch = -0.75f * hd * (1 - m); y.head_tilt = -0.07f * hd * (1 - m); y.head_dy = 0.5f - 1.0f * hd * (1 - m); y.expr = m > 0.3f ? MX_WORRY : MX_BLANK; y.brow_up = 0.25f * hd * (1 - m); y.sweat = up > 0.9f && m < 0.1f ? 0.5f : 0; y.flutter = 0.22f * stut; y.fan = 0.18f; y.still = m <= 0; y.armL = y.armR = 0.8f; y.blink = thaw >= 0 ? fz_bump(t, thaw + 0.12f, 0.16f) : 0;
    pa_hay(X_MAYOR + 1, 4.6f); mayor_near_hand(&y, 95, -10, NULL, NULL); mayor_far_hand(&y, 102, -10, NULL, NULL); mayor_draw(&y);
    wd_quad(93.2f, -12.4f, 104.4f, -12.0f, 105.4f, -5.2f, 92.4f, -5.6f, PAL_PAINT(PAINT_CARAMEL, 1), INK); wd_quad(94.6f, -11.3f, 103.0f, -11.0f, 103.7f, -6.3f, 94.0f, -6.6f, PAL_UI_CREAM, 0); wd_rect(97.2f, -12.9f, 3.4f, 1.3f, PAL_PAINT(PAINT_SILVER, 1), INK); for (int k = 0; k < 3; k++) wd_line(95.4f, -10.0f + k * 1.3f, 101.6f - k, -9.9f + k * 1.3f, 0.25f, PAL_PAINT(PAINT_NAVY, 1));
}
/* the front of the town, held: each one stopped in a different place, one of them in the middle of a blink */
static inline void fz_held_pose(float f, Pose *p, void *ctx) {
    int i = *(int *)ctx; (void)f; pose_rest(p, FZ_CX[i], fz_cy(i)); p->plant = 1; float g = FZ_CX[i] < 0 ? 0.35f : -0.3f, c = 0.35f + 0.1f * (i % 3), a = 137.0f + i * 1.9f; act_focus(p, g, g * 1.8f, -0.55f, 1); p->head_pitch = -0.18f; p->mshape = MO_FLAT; p->browL = p->browR = 0.25f; p->armL = p->armR = 0.55f; p->pawL = p->pawR = PW_HOLD;
    rig_contact(p, 0, p->x - lerp(5.6f, 0.8f, c), p->y - lerp(9.6f, 12.4f, c), 1, 1); rig_contact(p, 1, p->x + lerp(5.6f, 0.8f, c), p->y - lerp(9.6f, 12.4f, c), 1, -1); p->lean += 0.05f * sinf(a); p->head_tilt += 0.09f * sinf(a * 1.4f); p->look_x += 0.3f * sinf(a * 0.7f); p->blink = i == 4 ? 0.55f : 0;
}
static inline void fz_town(PoseFn fn, float t, float cx, float cy, float z, float wall) { wd_cam(cx, cy, z); pa_reset(); dk_fair(24.5f, wall); dk_string(24.5f); fz_dim(1, 0); fz_faces(fn, t, 6, FZ_N, 1); fz_dim(0, 2); nf_halo(wd_cx - 97 / wd_z, wd_cy + 37 / wd_z, 5, 40, PAL_PAINT(PAINT_COBALT, 0), 0.6f); fz_faces(fn, t, 0, 6, 1); pa_reset(); }

/* ================================================================ the sign-up sheet at the size it is held up: (x, y) the middle of its lower edge */
static inline void fz_sheet(float x, float y, float s, float a, float flop, int back) {
    float c = cosf(a), n = sinf(a);
#define FS2(u, v) (x + ((u) * c - (v) * n) * s), (y + ((u) * n + (v) * c) * s)
    float k = 1.1f * flop; wd_quad(FS2(-4.4f, 0), FS2(4.4f, 0), FS2(4.4f + k, -11.6f), FS2(-4.4f + k, -11.6f), back ? PAL_PAINT(PAINT_BONE, 1) : PAL_UI_CREAM, PAL_PAINT(PAINT_CARAMEL, 0)); if (back) return;
    wd_line(FS2(-3.4f + k * 0.9f, -10.6f), FS2(1.6f + k * 0.9f, -10.6f), 0.62f * s, PAL_PAINT(PAINT_MAGENTA, 0)); wd_line(FS2(-3.4f + k * 0.8f, -9.6f), FS2(2.8f + k * 0.8f, -9.6f), 0.5f * s, PAL_PAINT(PAINT_MAGENTA, 0));
    static const float L[6] = { 6.4f, 3.6f, 6.8f, 2.8f, 4.6f, 7.2f }; for (int i = 0; i < 6; i++) { float v = -8.1f + i * 1.35f, q = k * -v / 11.6f; wd_line(FS2(-3.6f + q, v), FS2(-3.6f + L[i] + q, v), 0.48f * s, PAL_PAINT(PAINT_NAVY, 1)); if (wd_z * s > 2.2f) wd_line(FS2(-3.8f + q, v + 0.6f), FS2(3.8f + q, v + 0.6f), 0.18f * s, PAL_PAINT(PAINT_SKY, 1)); }
    wd_tri(FS2(4.4f + k * 0.62f, -7.4f), FS2(2.0f + k * 0.62f, -7.3f), FS2(4.4f + k * 0.55f, -6.2f), PAL_PAINT(PAINT_BONE, 1));
#undef FS2
}
/* Sunny holds it up: high, in both paws, at arm's length: page one again (SC21). up 0 = at the chest .. 1 = as high as it goes; low = brought down to where a child can read it. Call it after rig_play / rig_draw of Sunny; x, y = Sunny's feet */
static inline void fz_sheet_at(float x, float y, float up, float low, float t, float *sx, float *sy) { *sx = x + 0.35f * sinf(t * 5) * up * (1 - low) + 5.2f * low; *sy = y - lerp(8.5f, 30.5f, up) + 0.6f * low; }
static inline void fz_hold_up(float x, float y, float up, float low, float t) {
    float px, py; fz_sheet_at(x, y, up, low, t, &px, &py); const uint8_t fur = PAL_PAINT(PAINT_BONE, 2), cloth = PAL_PAINT(PAINT_SKY, 1); float hx[2] = { rig_hand_x[0], rig_hand_x[1] }, hy[2] = { rig_hand_y[0], rig_hand_y[1] };
    fz_sheet(px, py, lerp(0.95f, 1.2f, up), 0.03f * sinf(t * 5) * up, 0.12f + 0.05f * sinf(t * 3), 0);
    for (int q = 0; q < 2; q++) { float ax = px + (q ? 4.9f : -4.9f), ay = py + 0.4f; if (up > 0.25f) { wd_line(hx[q], hy[q], ax, ay, 3.7f, INK); wd_blob_ol(hx[q], hy[q], 1.9f, 1.9f, 0, cloth, INK, WB_OUT); wd_line(hx[q], hy[q], ax, ay, 2.9f, cloth); wd_blob(hx[q], hy[q], 1.8f, 1.8f, 0, cloth, 0); } wd_blob_ol(ax, ay, 2.1f, 2.0f, 0, fur, INK, WB_OUT | WB_SHADE); }
}
/* the pet tips over the edge of the head and hangs there, upside down. over 0 = it sits .. 1 = it hangs. (Turning towards us: first shorter, then the other way up) */
static inline void fz_pet_over(Pet *q, float over) {
    static uint8_t S[TH][TW], D[TH][TW]; const uint8_t KEY = PAL_PAINT(PAINT_SLIME, 2); uint8_t keep = rig_shadow; rig_shadow = 0; if (over < 0.02f) { rig_pet_draw(q); rig_shadow = keep; return; }
    memcpy(S, tk_fb, sizeof S); memset(tk_fb, KEY, sizeof S); rig_pet_draw(q); memcpy(D, tk_fb, sizeof D); memcpy(tk_fb, S, sizeof S); rig_shadow = keep;
    float v = cosf(over * 3.14159265f), av = fabsf(v); int py = (int)(wd_sy(q->y) + 0.5f); if (av < 0.06f) av = 0.06f; for (int j = 0; j < TH; j++) { float d = v > 0 ? (py - 0.5f - j) / av : (j + 0.5f - py) / av; if (d < -4) continue; int src = (int)floorf(py - d); if (v < 0 && j < py) continue; if (src < 0 || src >= TH) continue; for (int i = 0; i < TW; i++) if (D[src][i] != KEY) tk_fb[j][i] = D[src][i]; }
}
#endif

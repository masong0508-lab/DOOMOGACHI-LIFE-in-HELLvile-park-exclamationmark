/* sc36.c - SC36 (2-07) BANDSTAND BOARDS - NIGHT. The ribs stop. What wears Bonejangles folds down like a ruler and
 * writes half a poem at one speed; something beyond the Wall answers: clink. "...Three. Needs an ending."
 * Pip has heard it too. Nana remembers a six. Fuzz sees the way: a name. The name is on her sheet, the sheet is in
 * her tin, the tin is on her stall, and Pip does not let go of her paw. Then the way there, in the dark, with eyes.
 * Every shot is a pure function of its frame. */
#include "act2_common.h"
#include "clergy_acting.h"
#include "dark_set.h"
#include "giggle_night.h"
#include "bake_set.h"
#include "chalk.h"
#define SHOTS(X) X(a_fold, 0.9333) X(b_chalk, 7.7) X(c_three, 2.7667) X(d_pip, 3.6) X(e_six, 3.7333) X(f_cheek, 2.7667) X(g_fuzz, 4.0) \
                 X(h_sheet, 4.2) X(i_mayor, 1.6) X(j_go, 2.3) X(k_paw, 1.8) X(l_turn, 0.9) X(m_push, 3.7)
#include "scene_tl.h"
#define CUT G0 = ta - f / 30.0f; (void)G0;
static float G0;
static const float T_STOP = 0.15f, T_FOLD = 0.30f, T_TOUCH = 0.60f, T_END = 8.20f, V1 = 9.0f, V2 = 10.0f,
                   P1 = 11.6f, N1 = 15.2f, N1B = 16.35f, N2 = 18.9f, N2B = 20.25f, F1 = 21.7f, N3 = 25.6f, N3B = 27.35f, M1 = 29.9f, N5 = 31.4f, N5B = 32.45f, T_HELD = 33.27f, T_TURN = 35.5f, T_IN = 36.3f;
static float tm36(float f) { float t = f / 30; return t > G0 ? t : G0; }

/* ------------------------------------------------ the possessed: straight lines, one speed, dead stops */
#define BJX (-40.0f)
#define BJY (-10.0f)
#define FOLD (-1.75f)                     /* how far down: a ruler with one hinge, at the pelvis */
static const float TIPX = -74.5f, TIPY = -10.2f, TIPA = 2.36f;
static float lin(float t, float a, float b) { return t <= a ? 0 : t >= b ? 1 : (t - a) / (b - a); }
/* k = the hinge 0..1, arm = the pointing arm 0..1, skull = its own tilt on the neck */
static void possessed(float t, float k, float arm, float skull, float look, float jaw, float ring, float still, Bones *b) {
    bones_default(b, BJX, BJY, 1, still >= 0 ? still * 30 : t * 30); bones_lod = 1; b->open = 1; b->possess = 1; b->aura_body = 1; b->look = look; b->jaw = jaw; b->hitL = 0.09f; b->hitR = lerp(0.12f, 1.0f, k);
    b->lean = FOLD * k; b->skull_tilt = skull; for (int i = 0; i < 6; i++) b->ring[i] = i == 2 ? ring : 0;
    float r = b->lean - FOLD, c = cosf(r), s = sinf(r), px = BJX, py = BJY - 15, dx = TIPX - px, dy = TIPY - py;
    b->reach[0] = arm; b->reach_x[0] = px + dx * c - dy * s; b->reach_y[0] = py + dx * s + dy * c; b->reach_a[0] = TIPA + r; b->reach_b[0] = 1;
}
static void bj_lids(const Bones *b, float h) {                   /* unimpressed: a lid of bone over the top of each socket */
    if (h <= 0) return;
    float hy = -41, p = hy + 5.5f, c = cosf(b->skull_tilt), s = sinf(b->skull_tilt);
    for (int e = -1; e <= 1; e += 2) { float X[4], Y[4]; for (int i = 0; i < 4; i++) { float lx = e * 2.4f + b->look * 1.3f + (i == 0 || i == 3 ? -2.1f : 2.1f), ly = hy + 0.5f + (i < 2 ? -2.3f : -2.3f + 4.0f * h + (i == 2 ? 0.35f : -0.35f) * e * -1), ax = lx * c - (ly - p) * s + b->skull_dx, ay = p + lx * s + (ly - p) * c + b->skull_dy; fog_bone_point(b, ax, ay, &X[i], &Y[i]); }
        wd_quad(X[0], Y[0], X[1], Y[1], X[2], Y[2], X[3], Y[3], PAL_PAINT(PAINT_BONE, 2), 0); wd_line(X[3], Y[3], X[2], Y[2], 0.45f, INK); }
}
static void bj_draw(Bones *b, float glow, float lids) { bones_draw(b); fog_rib_light(b, glow); fog_red_eyes(b, 3); bj_lids(b, lids); }
static void dust(float x, float y, float age, int seed) {       /* it falls off the finger and lies there */
    if (age < 0) return;
    for (int i = 0; i < 9; i++) { uint32_t h = tk_hash(seed * 131u + i * 17u); float vx = ((int)(h % 100) - 50) * 0.05f, u = age * 5; if (u > 1) u = 1; float gx = x + vx * u, gy = y - (0.4f + (h >> 8) % 10 * 0.12f) * 4 * u * (1 - u); if (age < 0.9f || i < 4) wd_rect(gx, gy, 0.35f, 0.35f, i & 1 ? PAL_UI_CREAM : PAL_PAINT(PAINT_BONE, 1), 0); }
}
static void church(float t, float recoil, float calm) {         /* Fuzz and Bloom, where SC35 left them */
    Skin k = sk_fuzz(); k.s = 1.07f; Pose p; ca_pose(&p, 12, -10, -0.78f, -0.88f, 0.1f); p.lean = 0.06f * recoil; p.sq = 1 + 0.05f * recoil; p.browL = 0.28f + 0.3f * recoil; p.browR = 0.2f + 0.3f * recoil; p.pawL = p.pawR = PW_PALM;
    p.eyes = recoil > 0.5f ? EY_WIDE : EY_DOT; p.mshape = recoil > 0.3f ? MO_O : MO_FLAT; p.mouth = 0.25f * recoil; rig_contact(&p, 0, p.x - 1.4f, -20.6f - 1.5f * recoil, 1, 1); rig_contact(&p, 1, p.x + 1.0f, -20.6f - 1.5f * recoil, 1, -1); (void)calm; rig_draw(&k, &p, NULL, t * 30);
    k = sk_bloom(); k.s = 0.98f; ca_pose(&p, 32, -9, -0.72f, -0.85f, 0.2f + 0.3f * recoil); p.lid = 0.13f * (1 - recoil); p.armL = 0.45f; p.browL = 0.12f + 0.25f * recoil; rig_draw(&k, &p, NULL, t * 30);
    ca_tray(); ca_candles(t, -5, 0);
}
static void glow_on_stage(void) { nf_halo(0, -27, 9, 27, PAL_RAMP(RAMP_WOOD, 0), 0.55f); }
SHOT(a_fold, {
    CUT float k = lin(ta, T_FOLD, T_TOUCH), arm = lin(ta, T_FOLD - 0.10f, T_FOLD); Bones b;
    wd_cam(-35, -28, 2.05f); ca_stage(ta); glow_on_stage();
    church(ta, seg(ta, T_FOLD + 0.05f, T_TOUCH + 0.05f), 0);
    possessed(ta, k, arm, 0, -0.25f * k + 0.25f * (1 - k), ta >= T_TOUCH && ta < T_TOUCH + 0.1f ? 0.7f : 0.06f, ta < T_STOP ? 0.8f * (1 - ta / T_STOP) : 0, -1, &b); b.clack = ta >= T_TOUCH ? fmaxf(0, 1 - (ta - T_TOUCH) * 8) : 0; bj_draw(&b, 0.34f, 0);
    dust(TIPX, TIPY, ta - T_TOUCH, 3); dust(TIPX, TIPY, ta - T_TOUCH - 0.16f, 8);
    if (ta >= T_TOUCH && ta < T_TOUCH + 0.0667f) tk_post_shake(0, 1);
})

/* ------------------------------------------------ over his shoulder. Screen pixels: the camera is wd_cam(120, 80, 1) */
static void on_boards(float u, float v, float *x, float *y) { float q = v / CH_ROW; *x = 22 - 5 * q + u * (1.50f + 0.11f * q); *y = 47 + 32 * q + q * q; }
static float chalk_len(void) { static float L; if (L == 0) L = ch_walk(0, CH_ROWS_36, 1e9f, on_boards, 0, 0, 0, NULL, NULL, NULL); return L; }
static float chalk_at(float t) { return chalk_len() * lin(t, T_TOUCH, T_END); }
static float t_clink(void) { static float T; if (T == 0) T = T_TOUCH + (T_END - T_TOUCH) * ch_walk(0, 2, 1e9f, on_boards, 0, 0, 0, NULL, NULL, NULL) / chalk_len() + 0.10f; return T; }
static void planks(float t) {
    static const int Y[7] = { 14, 25, 53, 86, 122, 164, 170 }; tk_clear(PAL_PAINT(PAINT_JET, 0));
    for (int i = 0; i < 26; i++) { uint32_t h = tk_hash(i * 71u + 5); tk_px((int)(h % TW), (int)((h >> 9) % 11), PAL_PAINT(PAINT_NAVY, 1)); }
    for (int k = 0; k < 5; k++) {
        uint8_t c = PAL_RAMP(RAMP_WOOD, k & 1 ? 2 : 1), d = PAL_RAMP(RAMP_WOOD, 0), l = PAL_RAMP(RAMP_WOOD, k & 1 ? 3 : 2); int a = Y[k], b = Y[k + 1];
        tk_rect(0, a, TW, b - a, c); tk_rect(0, a, TW, 1, l); tk_rect(0, b - 2, TW, 2, PAL_PAINT(PAINT_JET, 0));
        for (int j = 0; j < 7; j++) { uint32_t h = tk_hash(k * 37u + j * 101u + 3); int x = (int)(h % TW), y = a + 4 + (int)((h >> 9) % (uint32_t)(b - a - 8)), n = 14 + (int)((h >> 17) % 34); tk_rect(x, y, n, 1, d); tk_rect(x + n - 2, y + 1, 6, 1, d); }
        for (int j = 0; j < 2; j++) { int x = (k * 83 + j * 137 + 29) % TW; tk_rect(x, a + 1, 1, b - a - 3, PAL_PAINT(PAINT_JET, 0)); for (int q = -1; q <= 1; q += 2) { tk_rect(x + q * 5 - 1, a + 5, 2, 2, PAL_GRAY_D); tk_rect(x + q * 5 - 1, b - 8, 2, 2, PAL_GRAY_D); } }
    }
    wd_cam(120, 80, 1); (void)t;
}
static int tint_y = 14;
static void tint(float cx, float cy, float r0, float r1, float full, int up) {   /* light on the boards: the same picture, a shade up */
    static const uint8_t B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    for (int j = tint_y; j < TH; j++) for (int i = 0; i < TW; i++) { float d = sqrtf((i - cx) * (i - cx) + (j - cy) * (j - cy) * 2.2f); if (d >= r1) continue; float u = d <= r0 ? 1 : 1 - (d - r0) / (r1 - r0); if (u * full * 16 > B[(j & 3) * 4 + (i & 3)] + 0.5f) for (int q = 0; q < up; q++) tk_fb[j][i] = wd_lt(tk_fb[j][i]); }
}
static void settled(float t) {                                   /* what falls from the finger stays on the boards; when the clink comes, it hops */
    float T0 = T_TOUCH, hop = t - t_clink();
    for (int i = 0; T0 + i * 0.05f < t && i < 160; i++) {
        float tb = T0 + i * 0.05f, u, v, x, y, a = t - tb; int dn; ch_walk(0, CH_ROWS_36, chalk_at(tb), on_boards, 0, 0, 0, &u, &v, &dn); if (!dn) continue; on_boards(u, v, &x, &y); uint32_t h = tk_hash(i * 53u + 7);
        float r = 2 + (h % 7), an = (h >> 5) % 628 * 0.01f, k = 1 - expf(-a * 7); x += cosf(an) * r * k; y += sinf(an) * r * 0.6f * k + 1.5f * k; float o = hop - x * 0.0006f; if (o > 0 && o < 0.1f) y -= 1;
        tk_px((int)x, (int)y, a < 0.25f ? PAL_WHITE : i % 3 ? PAL_PAINT(PAINT_BONE, 0) : PAL_PAINT(PAINT_BONE, 1));
    }
}
static void over_shoulder(float t) {
    tint_y = 14; float tt = fminf(t, T_END), u, v, x, y; int dn; planks(t); tint(-10, 62, 40, 150, 1, 1); tint(-6, 58, 8, 74, 0.9f, 1);
    ch_walk(0, CH_ROWS_36, chalk_at(tt), on_boards, 2.3f, PAL_UI_CREAM, PAL_PAINT(PAINT_BONE, 0), &u, &v, &dn); on_boards(u, v, &x, &y); settled(tt);
    /* the arm: from the shoulder at the bottom, so it never lies over a word that is written */
    float s = 3.05f, wx, wy, a = -2.20f - 0.0009f * (x - 120), Sx = 162, Sy = 176; if (!dn) y -= 2.5f;
    wx = x - 10.4f * s * cosf(a) - 1.6f * s * sinf(a); wy = y - 10.4f * s * sinf(a) + 1.6f * s * cosf(a);
    float dx = wx - Sx, dy = wy - Sy, d = sqrtf(dx * dx + dy * dy), L = 78; if (d > 2 * L) L = d / 2; float b = sqrtf(L * L - d * d / 4) / d, ex = (Sx + wx) / 2 - dy * b, ey = (Sy + wy) / 2 + dx * b; const uint8_t bn = PAL_PAINT(PAINT_BONE, 2), bd = PAL_PAINT(PAINT_BONE, 0);
    wd_blob(x + 5, y + 7, 9, 3.5f, 0.6f, PAL_PAINT(PAINT_JET, 0), 0); wd_line(x + 14, y + 16, wx + 6, wy + 9, 9, PAL_PAINT(PAINT_JET, 0));      /* the hand's shadow, close under it */
    wd_tube(Sx, Sy, ex, ey, 5.2f, 4.6f, INK, bd, bn, PAL_WHITE);
    float nx = -(wy - ey) / L * 3.0f, ny = (wx - ex) / L * 3.0f; wd_tube(ex + nx, ey + ny, wx + nx * 0.7f, wy + ny * 0.7f, 2.6f, 2.2f, INK, bd, bn, PAL_WHITE); wd_tube(ex - nx, ey - ny, wx - nx * 0.7f, wy - ny * 0.7f, 2.9f, 2.4f, INK, bd, bn, PAL_WHITE);
    wd_blob_ol(ex, ey, 5.6f, 5.2f, 0, bn, INK, WB_OUT | WB_SHADE); bones_hand(x, y, s, a, 1, NULL, NULL);
    /* his skull and his cap, from behind, at the bottom of the frame */
    int fr = (int)floorf(tt * 30 + 0.5f); float jx = t < T_END ? ((int)(tk_hash(fr * 7u + 1) % 3) - 1) * 0.8f : 0, hx = 90 + 0.10f * (x - 120) + jx, hy = 163;
    for (int k = 0; k < 7; k++) { float q = k * 0.9f + tt * 1.5f, r = 30 + 8 * sinf(tt * 9 + k); wd_blob(hx + cosf(q) * r * 1.2f, hy - 4 + sinf(q) * r * 0.75f, 11, 10, 0, PAL_PAINT(PAINT_GRAPE, k & 1), 0); }
    wd_blob_ol(162, 172, 9, 8, 0, bn, INK, WB_OUT | WB_SHADE); wd_tube(hx + 18, 170, 158, 171, 3.4f, 3.4f, INK, bd, bn, bn);
    wd_blob_ol(hx, hy - 27, 26, 5.5f, 0, PAL_PAINT(PAINT_JET, 2), INK, 0); wd_blob_ol(hx, hy, 31, 25, 0, bn, INK, WB_SHADE);                /* the peak looks out on the far side; then the skull */
    wd_line(hx + 9, hy - 8, hx + 13, hy - 4, 1.0f, bd); wd_line(hx + 13, hy - 4, hx + 11, hy + 1, 1.0f, bd);
    wd_quad(hx - 21, hy - 28, hx + 21, hy - 28, hx + 23, hy - 17, hx - 23, hy - 17, PAL_PAINT(PAINT_CHERRY, 1), INK); wd_blob_ol(hx, hy - 17, 23, 5.0f, 0, PAL_PAINT(PAINT_CHERRY, 1), INK, 0); wd_quad(hx - 20.5f, hy - 27.5f, hx + 20.5f, hy - 27.5f, hx + 22.4f, hy - 17, hx - 22.4f, hy - 17, PAL_PAINT(PAINT_CHERRY, 1), 0);
    wd_quad(hx + 10, hy - 27, hx + 20.5f, hy - 27, hx + 22.4f, hy - 17, hx + 11, hy - 13, PAL_PAINT(PAINT_CHERRY, 0), 0); wd_blob_ol(hx, hy - 28, 21, 5.4f, 0, PAL_PAINT(PAINT_CHERRY, 2), INK, 0); wd_blob(hx, hy - 28, 14, 3.2f, 0, PAL_PAINT(PAINT_ROSE, 1), 0);
    for (int k = 0; k < 10; k++) { float a0 = SP_PI * (0.06f + k * 0.088f), a1 = SP_PI * (0.06f + (k + 1) * 0.088f); wd_line(hx + cosf(a0) * 22.6f, hy - 18.5f + sinf(a0) * 4.6f, hx + cosf(a1) * 22.6f, hy - 18.5f + sinf(a1) * 4.6f, 1.5f, PAL_UI_GOLD); }
    fa_caption("[a faint clink, beyond the Wall]", t, t_clink(), 1.55f);
}
SHOT(b_chalk, { CUT over_shoulder(ta); })

/* ------------------------------------------------ and how it likes it */
SHOT(c_three, {
    CUT Bones b; float up = lin(ta, 8.75f, 8.85f), read = lin(ta, 8.87f, 9.3f) * (1 - lin(ta, 9.75f, 9.85f)), tap = 0; for (int k = 0; k < 2; k++) tap += fmaxf(0, 1 - fabsf(ta - (V2 + 0.62f + k * 0.2f)) * 14);
    float jaw = 0; { float a = ta - V1, c = ta - V2; if (a > 0 && a < 0.45f) jaw = 0.65f * fabsf(sinf(a * 7)); if (c > 0 && c < 1.0f) jaw = 0.6f * fabsf(sinf(c * 9.4f)); }
    wd_cam(-54, -20.5f, 4.15f); ca_stage(ta);
    possessed(ta, 1, 1, 1.42f * up, lerp(-0.9f, 0.9f, read) * up - 0.25f * (1 - up), jaw, 0, -1, &b); b.reach_y[0] -= 1.5f * tap; bj_draw(&b, 0.34f, 0.52f * lin(ta, V1 - 0.07f, V1 + 0.03f)); dust(TIPX, TIPY, ta - V2 - 0.62f, 5); dust(TIPX, TIPY, ta - V2 - 0.82f, 11);
    if (ta >= V1 && ta < V2) verdict("...Three.", ta - V1, 137); if (ta >= V2) verdict("Needs an ending.", ta - V2, 137);
})

/* ------------------------------------------------ at the foot of the stage, seen from the chalk. The Wall is to the left, the way to the tent to the right */
#define NX 4.0f
#define NY 13.0f
#define PX (-9.5f)
typedef struct { float at, len; } Say;
static const Say S_PIP[] = { { 11.6f, 1.15f }, { 12.8f, 0.98f }, { 13.9f, 0.85f } }, S_NANA[] = { { 15.2f, 0.95f }, { 16.35f, 2.2f }, { 18.9f, 1.2f }, { 20.25f, 0.95f }, { 25.6f, 1.6f }, { 27.35f, 1.75f }, { 31.4f, 0.95f }, { 32.45f, 0.8f } }, S_FUZZ[] = { { 21.7f, 1.45f }, { 23.25f, 1.75f } };
static float talk(const Say *L, int n, float t) { float m = 0; for (int k = 0; k < n; k++) if (t >= L[k].at && t < L[k].at + L[k].len) m = lip("sc36_scratch", (int)((t - L[k].at) * 30), (int)(L[k].len * 30)); return m; }
#define TALK(L, t) talk(L, (int)(sizeof L / sizeof *L), t)
static void lips(Pose *p, float m, int rest) { if (m > 0.05f) act_say(p, m > 0.42f ? SAY_WIDE : SAY_SMALL, fminf(1, m * 1.5f)); else { p->mshape = rest; p->mouth = 0; } }
static float bump(float t, float a, float len) { return t <= a || t >= a + len ? 0 : sinf(SP_PI * (t - a) / len); }
static void words(float t) {
    static const struct { const char *s; float at, len; } W[] = { { "Something over the Wall", 11.6f, 1.2f }, { "keeps going clink.", 12.8f, 1.1f }, { "Like in the poem.", 13.9f, 1.05f }, { "Last Mingle,", 15.2f, 1.15f }, { "somebody gave my pie a six.", 16.35f, 2.35f },
        { "Said it needed salt.", 18.9f, 1.35f }, { "The CHEEK.", 20.25f, 1.15f }, { "If we find out its name,", 21.7f, 1.55f }, { "we can send it home!", 23.25f, 2.05f }, { "Everybody signed my sheet.", 25.6f, 1.75f }, { "It's in my recipe tin.", 27.35f, 2.05f },
        { "...And where's the tin?", 29.9f, 1.3f }, { "On my stall.", 31.4f, 1.05f }, { "I'll get it.", 32.45f, 1.0f } };
    for (int k = 0; k < (int)(sizeof W / sizeof W[0]); k++) if (W[k].at >= G0 - 0.6f) fa_caption(W[k].s, t, W[k].at, W[k].len);
}
static void darker(int y0) { for (int j = y0; j < TH; j++) for (int i = 0; i < TW; i++) tk_fb[j][i] = wd_dk(tk_fb[j][i]); }
static void bales(float t) {                                     /* the crowd has regrouped behind the hay */
    static const struct { uint8_t who; float x, y; } C[5] = { { 21, 29, 1 }, { 3, 41, 3 }, { 18, -34, 0.5f }, { 30, 55, 2 }, { 12, -22.5f, 1.5f } };
    int keep = rig_lod; rig_lod = 0;
    for (int k = 0; k < 5; k++) { Skin c = sk_citizen(C[k].who); c.s = 0.62f; Pose p; pose_rest(&p, C[k].x, C[k].y); float r = k_back(t, 35.63f + 0.0012f * fabsf(C[k].x) + 0.03f * k, 35.83f + 0.0012f * fabsf(C[k].x) + 0.03f * k, 1.5f) * (G0 > 35); act_focus(&p, lerp(C[k].x > 0 ? -0.35f : 0.3f, 0.75f, r), lerp(C[k].x > 0 ? -0.6f : 0.6f, 0.95f, r), 0.1f, 1); p.turn = 0.27f * r; act_idle(&p, t * 30, 60 + k * 9, 0.3f); p.browL = p.browR = 0.4f; p.mshape = MO_WOBBLE; rig_draw(&c, &p, NULL, t * 30 + k * 11); }
    rig_lod = keep; pa_hay(26, 5.5f); pa_hay(46, 7); pa_hay(-30, 4.5f);
}
static void foot(float t, float cx, float cy, float z) {
    wd_cam(cx, cy, z); pa_reset(); dk_fair(t, -58); dk_string(t); bales(t); darker(0);
    tint_y = (int)wd_sy(NF_FAR + 9); if (tint_y < 0) tint_y = 0; tint(wd_sx(NX - 34), wd_sy(NY + 9), 14 * z, 40 * z, 1, 1); tint(wd_sx(NX + 2), wd_sy(NY + 4), 10 * z, 36 * z, 1, 1);
    rig_lod = z > 2.2f ? 1 : 0; rig_shadow = PAL_PAINT(PAINT_JET, 0);
}
static void edge(void) {                                          /* the edge of the stage, close to us */
    wd_rect(-220, NY + 4.5f, 440, 60, PAL_RAMP(RAMP_WOOD, 2), 0); wd_rect(-220, NY + 4.5f, 440, 0.5f, PAL_RAMP(RAMP_WOOD, 4), 0); wd_rect(-220, NY + 9.5f, 440, 0.7f, PAL_PAINT(PAINT_JET, 0), 0);
    for (int k = -4; k < 5; k++) wd_rect(k * 27 + 6, NY + 5, 0.5f, 4.6f, PAL_PAINT(PAINT_JET, 0), 0);
}
static Skin lit(Skin k, float side) { k.rim = PAL_PAINT(PAINT_HONEY, 1); k.rim_side = side; return k; }

/* Pip, from behind the apron: ears first, then the rest, then Mr. Flops */
static void pip_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm36(f), m = TALK(S_PIP, t);
    if (G0 < 14) {                                               /* leaning out, toward the Wall */
        float o = k_back(t, 11.42f, 11.62f, 1.6f), poem = seg(t, 13.72f, 13.9f), hark = bump(t, 12.95f, 0.8f);
        pose_rest(p, lerp(NX - 1.5f, NX - 9.2f, o), NY - 1.2f); p->plant = 1; p->lean = -0.20f * o; p->turn = -0.24f; act_focus(p, lerp(-0.80f, -0.10f, poem), lerp(-0.95f, -0.2f, poem), lerp(-0.25f, 0.75f, poem), 1); p->head_pitch = lerp(-0.12f, 0.25f, poem);
        p->ears = 0.55f + 0.62f * k_back(t, 11.46f, 11.60f, 2.4f) + 0.10f * hark; p->head_tilt = -0.10f * o + 0.05f * poem; p->browL = p->browR = 0.55f; p->eyes = EY_DOT; lips(p, m, MO_FLAT);
p->armL = 0.9f; p->pawL = PW_HOLD; rig_contact(p, 0, p->x - lerp(2.0f, 7.0f, k_back(t, 11.50f, 11.70f, 1.5f)), p->y - 5.4f - 1.0f * hark, 1, 1); p->armR = 0.8f; rig_contact(p, 1, p->x + 3.6f, p->y - 5.0f, 1, -1); act_idle(p, f, 21, 0.10f); p->blink = bump(t, 12.70f, 0.13f);
        return;
    }
    if (G0 < 30) {                                               /* beside her, looking up at her */
        pose_rest(p, PX, NY - 0.6f); p->plant = 1; p->turn = 0.24f; float look = seg(t, 27.3f, 27.5f); act_focus(p, 0.55f, 0.75f, -0.70f, 1); p->head_pitch = -0.40f; p->ears = 1.0f; p->browL = p->browR = 0.35f + 0.25f * look; p->mshape = MO_FLAT; p->eyes = EY_DOT;
        p->armL = 0.55f; p->pawL = PW_HOLD; p->armR = 0.8f; p->pawR = PW_HOLD; rig_contact(p, 1, p->x + 4.4f, p->y - 7.6f, 1, -1); act_idle(p, f, 21, 0.15f); p->blink = bump(t, 28.2f, 0.13f); return;
    }
    /* she is going: the paw goes after her, catches hers, and stays */
    float go = seg(t, 32.62f, 32.85f), got = seg(t, 32.80f, 33.0f), taut = bump(t, 33.22f, 0.30f), after = seg(t, 33.9f, 34.3f); (void)got;
    pose_rest(p, PX + 2.6f * go, NY - 0.6f); p->plant = 1; p->turn = 0.26f; p->lean = 0.13f * go + 0.05f * taut; act_focus(p, 0.62f, 0.85f, lerp(-0.45f, -0.62f, after), 1); p->head_pitch = -0.22f - 0.16f * after; p->ears = 1.0f - 0.42f * go + 0.05f * taut; p->sq = 1 - 0.05f * taut;
    p->browL = p->browR = 0.45f + 0.45f * go; p->mshape = go > 0.4f ? MO_POUT : MO_FLAT; p->eyes = EY_DOT; p->pupil = 0.25f * after; p->armL = 1.25f; p->pawL = PW_HOLD; rig_contact(p, 0, p->x - 1.9f, p->y - 4.6f, 1, 1);
    if (G0 > 35) { float r = k_back(t, T_TURN + 0.067f, T_TURN + 0.26f, 1.6f); act_focus(p, lerp(0.62f, 0.85f, r), lerp(0.85f, 1, r), lerp(-0.62f, -0.08f, r), 1); p->head_pitch = lerp(-0.38f, -0.04f, r); p->ears = lerp(0.58f, 1.05f, r); p->mshape = MO_FLAT; p->pupil = 0; }
    act_idle(p, f, 21, 0.08f); p->blink = bump(t, 34.55f, 0.13f); (void)m;
}
static float HANDX, HANDY;                                       /* where her paw and Pip's meet */
static void pip_reach(float f, Pose *p, void *ctx) { pip_pose(f, p, ctx); float t = tm36(f), go = k_back(t, 32.66f, 32.88f, 1.2f); p->armR = 0.8f; p->pawR = PW_HOLD; rig_contact(p, 1, lerp(p->x + 4.4f, HANDX - 0.9f, go), lerp(p->y - 7.6f, HANDY + 0.5f, go), 1, -1); }
/* Nana. The chalk lies between us and her: she looks down at it */
static void nana_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm36(f), m = TALK(S_NANA, t); pose_rest(p, NX, NY); p->plant = 1; p->eyes = EY_DOT; p->turn = 0; p->armL = 0.5f; p->armR = 0.5f; p->pawL = p->pawR = PW_HOLD;
    if (G0 < 14) {                                               /* the way she looks at a cake that has sunk; one arm keeps Pip behind her */
        float heed = seg(t, 11.75f, 11.95f) * (1 - seg(t, 13.95f, 14.2f)); act_focus(p, lerp(0.04f, -0.22f, heed), lerp(-0.05f, -0.75f, heed), lerp(0.85f, 0.55f, heed), 1); p->head_pitch = lerp(0.42f, 0.22f, heed); p->head_tilt = -0.05f * heed + 0.03f; p->browL = p->browR = 0.45f; p->mshape = MO_FLAT; p->lid = 0.16f;
        p->pawL = PW_PALM; rig_contact(p, 0, p->x - 7.2f, p->y - 7.6f + 0.6f * heed, 1, 1); rig_contact(p, 1, p->x + 1.6f, p->y - 9.6f, 1, -1); act_idle(p, f, 5, 0.30f); p->blink = bump(t, 12.35f, 0.14f) + bump(t, 14.3f, 0.14f); return;
    }
    if (G0 < 18) {                                               /* slow; remembering */
        float far = seg(t, 15.1f, 15.4f) * (1 - seg(t, 16.9f, 17.25f)), six = seg(t, 17.5f, 17.75f); act_focus(p, lerp(-0.04f, 0.26f, far), lerp(-0.05f, 0.55f, far), lerp(0.80f, -0.55f, far), 1); p->head_pitch = lerp(0.36f, -0.18f, far); p->head_tilt = 0.09f * far - 0.05f * six; p->browL = p->browR = 0.35f + 0.25f * far - 0.35f * six; p->browR += 0.25f * six; p->lid = 0.10f + 0.24f * six; lips(p, 0.66f * m, six > 0.5f ? MO_FLAT : MO_SMILE); p->smile = 0.25f * far;
        p->pawR = PW_HOLD; rig_contact(p, 1, p->x + 2.6f, p->y - 13.4f + 0.5f * six, 1, -1); rig_contact(p, 0, p->x + 1.2f, p->y - 9.0f, 1, 1); act_idle(p, f, 5, 0.25f); p->blink = bump(t, 16.95f, 0.16f); return;
    }
    if (G0 < 21) {                                               /* the warmth drops out */
        float hit = k_back(t, 20.22f, 20.34f, 1.6f), drop = seg(t, 18.76f, 18.92f); act_focus(p, 0, 0, 0.18f - 0.18f * hit, 1); p->head_pitch = 0.12f + 0.10f * hit; p->browL = p->browR = lerp(0.1f, -0.35f, drop) - 0.35f * hit; p->scowl = 0.25f * drop + 0.35f * hit; p->lid = 0.36f * drop * (1 - 0.6f * hit); p->head_dy = 0.8f * drop + 0.7f * hit; p->sq = 1 + 0.05f * hit; lips(p, m, hit > 0.5f ? MO_FROWN : MO_FLAT);
        if (t > 20.2f) { if (t > 20.42f && t < 20.86f) { act_say(p, SAY_F, 1); p->smile = -1; } else if (m > 0.05f && t < 20.42f) act_say(p, SAY_SMALL, 0.8f); else { p->mshape = MO_FROWN; p->mouth = 0; } } p->pawL = p->pawR = PW_FIST; rig_contact(p, 0, p->x - 6.2f, p->y - 8.4f - 0.8f * hit, 1, 1); rig_contact(p, 1, p->x + 6.2f, p->y - 8.4f - 0.8f * hit, 1, -1); act_idle(p, f, 5, 0.08f); p->blink = bump(t, 18.78f, 0.12f); return;
    }
    if (G0 < 30) {                                               /* steady, sure: up to Fuzz, who stands to the left on the stage; the tin is so wide, and so high */
        float box = seg(t, 27.30f, 27.55f), down = seg(t, 27.95f, 28.25f), end = seg(t, 28.95f, 29.25f), nod = bump(t, 25.95f, 0.35f) + bump(t, 29.1f, 0.4f); act_focus(p, -0.38f, -0.72f, -0.42f, 1); p->head_pitch = -0.14f + 0.22f * nod; p->head_dy = 0.6f * nod; p->browL = p->browR = 0.22f; p->smile = 0.35f; lips(p, 0.70f * m, MO_SMILE);
        p->pawL = p->pawR = box * (1 - end) > 0.35f ? PW_PALM : PW_HOLD; rig_contact(p, 0, p->x - lerp(1.4f, 5.4f, box * (1 - end)), p->y - lerp(9.2f, lerp(13.4f, 8.6f, down), box * (1 - end)), 1, 1); rig_contact(p, 1, p->x + lerp(1.4f, 5.4f, box * (1 - end)), p->y - lerp(9.2f, lerp(13.4f, 8.6f, down), box * (1 - end)), 1, -1); act_idle(p, f, 5, 0.25f); p->blink = bump(t, 27.2f, 0.14f); return;
    }
    /* already going: to the right, one step; then her paw comes to an end */
    float s1 = seg(t, 32.55f, 33.02f), held = k_back(t, T_HELD - 0.05f, T_HELD + 0.12f, 2.0f), look = seg(t, 33.62f, 33.95f), soft = seg(t, 34.15f, 34.75f), x1 = NX + 7.0f;
    if (G0 < 33.5f) { act_walk_to(p, t * 30, 32.55f * 30, 33.05f * 30, NX, x1, 2); }
    else p->x = x1;
    p->x -= 0.9f * held * (1 - 0.0f * look); p->turn = lerp(0.29f, 0.12f, look); p->lean = 0.10f * s1 * (1 - held) - 0.05f * held; act_focus(p, lerp(0.70f, -0.42f, look), lerp(0.90f, -0.85f, look), lerp(-0.05f, 0.80f, look), 1); p->head_pitch = lerp(-0.02f, 0.34f, look); p->head_tilt = -0.09f * soft; p->browL = p->browR = lerp(0.10f, 0.50f, soft) + 0.4f * bump(t, T_HELD, 0.35f); p->lid = 0.20f * soft; p->smile = 0.30f * soft; lips(p, m, soft > 0.4f ? MO_SMILE : MO_FLAT);
    if (G0 > 35) { float r = k_back(t, T_TURN, T_TURN + 0.20f, 1.4f); p->turn = lerp(0.12f, 0.29f, r); act_focus(p, lerp(-0.42f, 0.78f, r), lerp(-0.85f, 0.95f, r), lerp(0.80f, -0.10f, r), 1); p->head_pitch = lerp(0.34f, -0.05f, r); p->head_tilt = 0; p->browL = p->browR = 0.35f; p->lid = 0; p->smile = 0; p->mshape = MO_FLAT; }
    p->armR = 0.65f; p->elbR = -0.5f; p->pawL = PW_HOLD; float back = seg(t, 32.60f, 32.90f); rig_contact(p, 0, lerp(p->x - 5.2f, HANDX, back), lerp(p->y - 7.0f, HANDY, back), 1, 1); act_idle(p, f, 5, 0.12f); p->blink = bump(t, 34.05f, 0.18f); (void)ctx;
}
static void flops_at(float x, float y, float a, float sway) { sp_flops(x, y, 0.62f, a, 1, sway, -1, 0); }
SHOT(d_pip, {
    CUT foot(ta, -3.0f, -5.5f, 3.35f); Skin k = lit(gn_pip_skin(), -1); float o = k_back(ta, 11.54f, 11.74f, 1.8f);
    sp_save(); rig_play(&k, pip_pose, NULL, ta * 30, NULL); float hx = rig_head_x, hy = rig_head_y; sp_only(0, 0, 0, 0);
    nf_wax(hx + 4.3f, hy - 3.7f, k.s, -0.42f); rig_play(&k, pip_pose, NULL, ta * 30, NULL); float px = rig_hand_x[0], py = rig_hand_y[0]; flops_at(px - 1.0f, py - 0.2f, -0.36f * o, k_spring(ta * 30, 11.60f * 30, 1.2f, 0.6f, 0.13f)); wd_blob_ol(px + 0.7f, py + 0.5f, 1.05f, 1.0f, 0, PAL_WHITE, INK, WB_SHADE);
    k = lit(sk_nana(), -1); rig_play(&k, nana_pose, NULL, ta * 30, NULL); edge(); words(ta);
})
static void nana_near(float t, float cx, float cy, float z) { foot(t, cx, cy, z); Skin k = lit(sk_nana(), -1); rig_play(&k, nana_pose, NULL, t * 30, NULL); }
SHOT(e_six, { CUT nana_near(ta, NX, -7.0f, 5.0f); words(ta); })
SHOT(f_cheek, {
    CUT nana_near(ta, NX, -8.6f, 6.4f); float fl = ta - 20.24f;
    if (fl >= 0 && fl < 0.30f) for (int q = 0; q < 2; q++) { float r = rig_lens_r; wd_blob_ol(rig_lens_x[q], rig_lens_y[q], r, 0.92f * r, 0, PAL_WHITE, PAL_PAINT(PAINT_CARAMEL, 0), WB_OUT); float u = fl / 0.30f * 2.2f - 1.1f; if (fabsf(u) < 0.8f) wd_line(rig_lens_x[q] + (u - 0.25f) * r, rig_lens_y[q] + 0.6f * r, rig_lens_x[q] + (u + 0.25f) * r, rig_lens_y[q] - 0.6f * r, 0.5f, PAL_PAINT(PAINT_SKY, 2)); }
    gn_light(120, 74, 104, 80, 0, 0, 0, 0); words(ta); if (fl >= 0 && fl < 0.0667f) tk_post_shake(0, 1);
})
/* the two candles that are left */
static void hope_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm36(f), m = TALK(S_FUZZ, t), up = k_back(t, 21.95f, 22.15f, 1.5f), home = k_back(t, 23.2f, 23.4f, 1.4f), a = seg(t, 21.55f, 21.68f); ca_pose(p, 13, -10, -0.55f, -0.8f, 0.5f);
    p->turn = lerp(-0.26f, 0.22f, up); act_focus(p, lerp(lerp(-0.62f, -0.40f, a), 0.34f, up), lerp(lerp(-0.95f, -0.55f, a), 0.62f, up), lerp(0.80f, 0.30f, up), 1); p->head_pitch = lerp(0.30f, 0, up); p->ears = lerp(0.7f, 1.12f, up); p->browL = p->browR = lerp(0.30f, 0.62f, up); p->sq = 1 + 0.035f * up + 0.04f * bump(t, 23.2f, 0.22f); p->head_dy = 0.7f * (1 - up);
    lips(p, m, up > 0.5f ? MO_SMILE : MO_FLAT); p->smile = 0.5f * up; p->pawL = p->pawR = PW_PALM; rig_contact(p, 0, lerp(p->x - 1.4f, p->x - 7.4f, home), lerp(-20.6f, -24.4f, home), 1, 1); rig_contact(p, 1, lerp(p->x + 1.0f, p->x + 7.8f, home), lerp(-20.6f, -24.0f, home), 1, -1); act_idle(p, f, 9, 0.2f); p->blink = bump(t, 21.90f, 0.12f) + bump(t, 24.3f, 0.13f);
}
SHOT(g_fuzz, {
    CUT float w = seg(ta, 21.95f, 22.20f), grow = 1 + 0.30f * k_back(ta, 21.95f, 22.25f, 1.8f) + 0.05f * sinf(ta * 9); int st = ta < 21.95f ? 0 : ta < 22.05f ? 1 : 2; wd_cam(8, -27, 3.3f); ca_stage(ta); nf_halo(3, -26, 8 + 8 * w, 24 + 12 * w, PAL_RAMP(RAMP_WOOD, 0), 0.8f); nf_halo(3, -26, 3 + 5 * w, 13 + 8 * w, PAL_RAMP(RAMP_WOOD, 1), 0.7f);
    Skin k = sk_bloom(); k.s = 0.98f; Pose b; ca_pose(&b, 33, -9, -0.60f, -0.80f, 0.05f); b.lid = 0.12f; b.head_dy = 0.6f * bump(ta, 24.6f, 0.4f); b.browL = 0.12f; b.smile = 0.2f; act_idle(&b, ta * 30, 31, 0.2f); if (st < 2) { k.fur = PAL_PAINT(PAINT_MINT, 1); k.furd = PAL_PAINT(PAINT_MINT, 0); k.outfit = PAL_PAINT(PAINT_BUBBLEGUM, 1); } rig_draw(&k, &b, NULL, ta * 30);
    k = sk_fuzz(); k.s = 1.07f; if (st < 2) { k.fur = PAL_PAINT(PAINT_CARAMEL, 0); k.furd = PAL_PAINT(PAINT_CHOCOLATE, st ? 1 : 0); } else { k.rim = PAL_PAINT(PAINT_LEMON, 1); k.rim_side = -1; } if (st == 1) k.fur = PAL_PAINT(PAINT_CARAMEL, 1);
    rig_play(&k, hope_pose, NULL, ta * 30, NULL); ca_tray(); ca_candle(-7, -18, ta, 0, -1);
    for (int i = 1; i < 3; i++) { ca_candle(-7 + i * 7, -18, ta, 0, -1); float x = -7 + i * 7, sw = 0.18f * sinf(ta * 11 + x); wd_blob_ol(x + sw, -25.2f - 1.0f * (grow - 1), 1.25f * grow, 2.0f * grow, sw, PAL_PAINT(PAINT_HONEY, 1), INK, 0); wd_blob(x + sw, -25.3f - 1.0f * (grow - 1), 0.63f * grow, 1.25f * grow, sw, PAL_PAINT(PAINT_LEMON, 2), 0); }
    words(ta);
})
static void pip_and_flops(PoseFn fn, float t, float sway) {
    Skin k = lit(gn_pip_skin(), -1); sp_save(); rig_play(&k, fn, NULL, t * 30, NULL); float hx = rig_head_x, hy = rig_head_y; sp_only(0, 0, 0, 0); nf_wax(hx + 4.3f, hy - 3.7f, k.s, -0.42f); rig_play(&k, fn, NULL, t * 30, NULL);
    if (G0 < 30) gn_flops(t, 25.5f, 0); else { flops_at(rig_body_x - 3.0f, rig_body_y + 0.9f, -1.02f, sway); wd_blob_ol(rig_hand_x[0], rig_hand_y[0], 1.05f, 1.0f, 0, PAL_WHITE, INK, WB_SHADE); }
}
SHOT(h_sheet, { CUT foot(ta, -2.0f, -5.5f, 3.35f); Skin k = lit(sk_nana(), -1); rig_play(&k, nana_pose, NULL, ta * 30, NULL); pip_and_flops(pip_pose, ta, 0); edge(); words(ta); })
static void going(float t) { HANDX = NX - 0.4f; HANDY = NY - 7.4f; Skin k = lit(sk_nana(), -1); rig_play(&k, nana_pose, NULL, t * 30, NULL); float nx = rig_hand_x[0], ny = rig_hand_y[0]; pip_and_flops(pip_reach, t, k_spring(t * 30, 33.27f * 30, 0.6f, 0.6f, 0.13f)); (void)nx; (void)ny; if (t > 32.88f) wd_blob_ol(rig_hand_x[1] + 0.2f, rig_hand_y[1] - 0.2f, 1.15f, 1.0f, 0, PAL_WHITE, INK, WB_SHADE); }
SHOT(j_go, { CUT foot(ta, 1.0f, -5.5f, 3.2f); going(ta); edge(); words(ta); })
SHOT(k_paw, { CUT foot(ta, 1.5f, -2.0f, 4.3f); going(ta); edge(); })
typedef struct { float x, y, at, yaw, gx; int who; } Look;
static const Look *LK;
static void look_pose(float f, Pose *p, void *ctx) {              /* what everybody does at this moment: to the far side */
    (void)ctx; float t = tm36(f), r = k_back(t, LK->at, LK->at + 0.20f, 1.5f); pose_rest(p, LK->x, LK->y); p->turn = lerp(LK->yaw * 0.5f, 0.29f, r); act_focus(p, lerp(LK->yaw, 0.80f, r), lerp(LK->gx, 0.95f, r), lerp(0.10f, -0.10f, r), 1); p->browL = p->browR = 0.40f; p->mshape = MO_FLAT; p->eyes = EY_DOT; p->sq = 1 + 0.03f * bump(t, LK->at, 0.2f); p->ears = 1 + 0.12f * bump(t, LK->at, 0.25f); act_idle(p, f, 40 + LK->who * 7, 0.15f); p->blink = bump(t, LK->at - 0.03f, 0.12f);
}
SHOT(l_turn, {
    CUT foot(ta, 1.5f, -5.0f, 2.0f); going(ta); edge(); static const Look L[3] = { { -33, NY + 20, 35.70f, -0.10f, 0.2f, 1 }, { -51, NY + 21, 35.77f, 0.10f, 0.4f, 2 }, { 37, NY + 20, 35.83f, -0.45f, -0.7f, 3 } }; Skin k;
    LK = &L[1]; k = lit(sk_bloom(), 1); k.s = 0.98f; rig_play(&k, look_pose, NULL, ta * 30, NULL); LK = &L[0]; k = lit(sk_fuzz(), 1); k.s = 1.07f; rig_play(&k, look_pose, NULL, ta * 30, NULL);
    LK = &L[2]; k = lit(sk_sunny(), -1); rig_play(&k, look_pose, NULL, ta * 30, NULL); { Pet q; rig_pet_rest(&q, rig_head_x, rig_top_y + 1.3f, 0.70f, ta * 30); uint8_t keep = rig_shadow; rig_shadow = 0; rig_pet_draw(&q); rig_shadow = keep; }
})

/* ------------------------------------------------ an inch of light under the tablecloth. Screen pixels */
static float lifted(float t) { return k_back(t, 29.80f, 29.98f, 1.5f) + 0.05f * bump(t, 30.42f, 0.25f); }
static float hem(float x, float t) { float d = (x - 124) / 70, e = d * d; int shake = ((int)(t * 30) >> 1) & 1; return 139 - 63 * lifted(t) * expf(-e * e * 0.9f - e * 0.35f) + 1.6f * sinf(x * 0.21f) + (t > 29.95f ? shake * 0.8f : 0); }
SHOT(i_mayor, {
    CUT float t = tm36(ta * 30); static const uint8_t N[4] = { PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_CHOCOLATE, 0), PAL_PAINT(PAINT_CHOCOLATE, 0) }; tk_vgrad(0, 0, TW, TH, N, 4); wd_cam(120, 80, 1);
    tk_rect(0, 132, TW, 28, PAL_RAMP(RAMP_WOOD, 1)); tk_rect(0, 132, TW, 1, PAL_RAMP(RAMP_WOOD, 2)); tk_rect(0, 143, TW, 1, PAL_RAMP(RAMP_WOOD, 0)); for (int k = 0; k < 5; k++) wd_line(18 + k * 52, 132, 6 + k * 57, 160, 1, PAL_RAMP(RAMP_WOOD, 0));
    /* the face: chin on the boards; the rest of him is behind it, in the dark */
    int sh = ((int)(ta * 30) >> 1) & 1; float mx = -1.2f; sp_save(); wd_cam(-0.4f, -36.6f, 5.2f); Mayor m; mayor_default(&m, mx, 0, 1, ta * 30); m.flip = 1; m.front = 0.96f; m.expr = MX_WORRY; m.fan = 0; m.hat_tilt = 0.12f; m.head_dx = sh * 0.16f; float gl = seg(t, 30.0f, 30.08f) - 2 * seg(t, 30.42f, 30.50f) + seg(t, 30.86f, 30.94f);
    m.look_x = 0.75f * gl; m.look_y = -0.35f; m.brow_up = 0.9f; m.eye_pop = 0.25f; m.mouth = lip("a2_07_mayor_01", (int)((ta - M1) * 30), 38); m.blink = bump(t, 31.12f, 0.12f); mayor_draw(&m); sp_only(20, 0, 208, 132); wd_cam(120, 80, 1);
    /* the cloth: the folds run to the place that is held up */
    float gx = 178, gh = hem(gx, t); (void)gh;
    for (int i = 0; i < TW; i++) { float h = hem(i + 0.5f, t); for (int j = 0; j < (int)h && j < TH; j++) { float v = j / h, u = i + (gx - i) * 0.42f * lifted(t) * v * v * expf(-(i - gx) * (i - gx) / 9000.0f), w = sinf(u * 0.155f) + 0.45f * sinf(u * 0.41f + 1.3f); static const uint8_t C[5] = { PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_GRAPE, 0), PAL_PAINT(PAINT_LAVENDER, 0), PAL_PAINT(PAINT_LAVENDER, 1), PAL_PAINT(PAINT_BONE, 1) }; int q = w > 1.05f ? 4 : w > 0.35f ? 3 : w > -0.55f ? 2 : w > -1.05f ? 1 : 0; if (j < 5) q = 4; if (j == 5) q = 1; if (q && (j < 26 || i < 26) && ((i ^ j) & 1)) q--; tk_px(i, j, C[q]); } }
    for (int k = -1; k < 18; k++) { float x = k * 14.6f + 4, y = hem(x, t), a = atan2f(hem(x + 4, t) - hem(x - 4, t), 8); wd_blob_ol(x, y - 1, 8.2f, 5.4f, a, PAL_PAINT(PAINT_ROSE, 0), INK, WB_OUT); wd_blob(x - 2, y - 2.6f, 4.2f, 1.9f, a, PAL_PAINT(PAINT_ROSE, 1), 0); }
    for (int i = 0; i < TW; i++) { int y = (int)hem(i + 0.5f, t) - 6; if (y > 0 && y < TH) { tk_px(i, y, PAL_PAINT(PAINT_GRAPE, 0)); } }
    for (int k = 0; k < 3; k++) { float x = gx - 11 + k * 10, y = hem(x, t) - 4.5f - (k == 1) * 2 + (k & 1 ? sh : 0); wd_blob_ol(x, y, 4.6f, 9.4f, 0.16f * (k - 1), k == 1 ? PAL_PAINT(PAINT_CARAMEL, 1) : PAL_PAINT(PAINT_RUST, 2), INK, WB_OUT | WB_SHADE); }
    words(ta);
})

/* ------------------------------------------------ across the whole dark fair. d = how far in, X = how far to the side (units);
 * the eye travels 22 above the boards. The nearer a thing is, the bigger; nothing here is a zoom */
#define PF 130.0f
#define PH 64.0f
#define PE 21.0f
#define TENT 420.0f
enum { O_STALL, O_TENT, O_CUPS, O_HAY, O_FOG, O_BAKE, O_INSIDE };
static uint8_t DIM[TH][TW];
static void dim_on(void) { memcpy(DIM, tk_fb, sizeof DIM); }
static void dim_off(int n) { for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) if (tk_fb[j][i] != DIM[j][i]) for (int q = 0; q < n; q++) tk_fb[j][i] = wd_dk(tk_fb[j][i]); }
static float go(float t) { float u = lin(t, T_IN, 39.62f); u = u * u * (3 - 2 * u); return u; }
static float way(float t) { return TENT - TENT * powf(34.0f / TENT, go(t)); }
static float side(float t) { float u = go(t); return -5 * (1 - u) + 7 * sinf(SP_PI * u) * (1 - u); }
static float put(float d, float X, float t) { float D = d - way(t), s = PF / D, x = 120 + (X - side(t)) * s; if (D < 9) return 0; wd_cam((120 - x) / s, (80 - PH) / s - PE, s); return s; }
static float wakes(int k) { return T_IN + 0.13f + k * 8 / 30.0f; }
static void ground(float t) {
    float c = way(t); for (int j = (int)PH; j < TH; j++) { float D = PF * PE / (j + 0.5f - PH); uint8_t q = D > 260 ? PAL_PAINT(PAINT_JET, 0) : D > 105 ? PAL_RAMP(RAMP_WOOD, 0) : PAL_RAMP(RAMP_WOOD, 1); int row = (int)floorf((D + c) / 9), prev = (int)floorf((PF * PE / (j + 1.5f - PH) + c) / 9); if (row != prev && D < 150) q = D < 105 ? PAL_RAMP(RAMP_WOOD, 0) : PAL_PAINT(PAINT_JET, 0); tk_rect(0, j, TW, 1, q); }
    for (int k = -9; k <= 9; k++) { float s = PF / 25.0f, x = 120 + (k * 17 + 6 - side(t)) * s; wd_cam(120, 80, 1); wd_line(120 + (x - 120) * 0.26f, PH + PE * s * 0.26f, x, PH + PE * s, 1, PAL_RAMP(RAMP_WOOD, 0)); }
}
static void small_sign(float x, float y, float h, const char *w, uint8_t c) {      /* letters that grow with what they stand on: h = one font pixel, in units */
    static uint8_t M[7][64]; static int N; if (!N) { uint8_t K[7][64]; for (int j = 0; j < 7; j++) for (int i = 0; i < 64; i++) { K[j][i] = tk_fb[j][i]; tk_fb[j][i] = 0; } N = tk_text(0, 0, w, 1, 1); for (int j = 0; j < 7; j++) for (int i = 0; i < 64; i++) { M[j][i] = tk_fb[j][i] == 1; tk_fb[j][i] = K[j][i]; } }
    for (int j = 0; j < 7; j++) for (int i = 0; i < 64; i++) if (M[j][i]) { int n = 1; while (i + n < 64 && M[j][i + n]) n++; wd_rect(x + (i - N * 0.5f) * h, y + j * h, n * h, h * 1.02f, c, 0); i += n; }
}
static void bake_front(float t) {                                 /* mint and cream, pink scallops, a pink sign: the lamps are out, and its bunting hangs */
    const uint8_t ra = PAL_PAINT(PAINT_MINT, 0), rb = PAL_PAINT(PAINT_LAVENDER, 1), a = PAL_PAINT(PAINT_TEAL, 0), b = PAL_PAINT(PAINT_LAVENDER, 0), ad = PAL_PAINT(PAINT_NAVY, 1), bd = PAL_PAINT(PAINT_GRAPE, 1), pk = PAL_PAINT(PAINT_ROSE, 0); const float W = 34, E = -44, F = 13;
    for (int k = 0; k < 9; k++) { float x0 = -W - 5 + k * (2 * W + 10) / 9, x1 = x0 + (2 * W + 10) / 9; wd_tri(x0, E, x1, E, 0, -82, k & 1 ? rb : ra); }
    for (int e = -1; e <= 1; e += 2) for (int k = 0; k < 3; k++) { float x0 = F + k * 7, x1 = x0 + 7; wd_quad(e * x0, E, e * x1, E, e * x1 * 1.03f, 0, e * x0 * 1.03f, 0, k & 1 ? b : a, 0); wd_quad(e * (x1 - 1.8f), E, e * x1, E, e * x1 * 1.03f, 0, e * (x1 - 1.8f) * 1.03f, 0, k & 1 ? bd : ad, 0); }
    { static const uint8_t B4[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; int j0 = (int)wd_sy(E), j1 = (int)wd_sy(0), i0 = (int)wd_sx(-W * 1.05f), i1 = (int)wd_sx(W * 1.05f); for (int j = j0 < 0 ? 0 : j0; j < j1 && j < TH; j++) for (int i = i0 < 0 ? 0 : i0; i < i1 && i < TW; i++) { float u = (j - j0) / (float)(j1 - j0); if ((u * 1.25f - 0.12f) * 16 > B4[(j & 3) * 4 + (i & 3)] + 0.5f) { uint8_t c = tk_fb[j][i]; tk_fb[j][i] = c == b ? bd : c == a ? ad : c == bd ? PAL_PAINT(PAINT_GRAPE, 0) : c == ad ? PAL_PAINT(PAINT_NAVY, 0) : c; } } }
    for (int e = -1; e <= 1; e += 2) {                            /* the flap is open: each half is tied back, and nobody has let it down */
        wd_quad(e * (F + 1), E, e * 3.0f, E, e * (F - 2.6f), -19, e * (F + 1), -19, bd, INK); wd_quad(e * (F + 1), E, e * 7.2f, E, e * (F - 0.8f), -19, e * (F + 1), -19, b, 0); wd_quad(e * (F - 2.6f), -19, e * (F + 1), -19, e * (F + 1), 0, e * (F - 4.2f), 0, bd, INK); wd_quad(e * (F - 0.6f), -19, e * (F + 1), -19, e * (F + 1), 0, e * (F - 1.6f), 0, b, 0); wd_rect(e > 0 ? F - 3.2f : -F - 1.4f, -20.2f, 4.6f, 2.2f, pk, INK);
    }
    for (int k = 0; k < 11; k++) wd_blob_ol(-W - 1 + k * 7, E + 1.5f, 3.7f, 3.2f, 0, k & 1 ? pk : ra, INK, 0);
    wd_rect(-W - 5, E - 1.4f, 2 * W + 10, 2.4f, b, 0);
    wd_rect(-23, E - 15.5f, 46, 11, PAL_PAINT(PAINT_ROSE, 0), INK); wd_rect(-22, E - 14.5f, 44, 9, PAL_PAINT(PAINT_ROSE, 1), 0); small_sign(0, E - 13.0f, 0.74f, "BAKE TENT", PAL_PAINT(PAINT_MAGENTA, 0));
    float lx = -W, ly = -39; for (int k = 1; k <= 14; k++) { float u = k / 14.0f, x = -W + 2 * W * u, y = -39 + 9 * 4 * u * (1 - u) * 0.62f; wd_line(lx, ly, x, y, 0.3f, INK); if (k < 14) { static const uint8_t C[4] = { PAL_PAINT(PAINT_ROSE, 0), PAL_PAINT(PAINT_HONEY, 0), PAL_PAINT(PAINT_TEAL, 0), PAL_PAINT(PAINT_GRAPE, 1) }; uint8_t c = C[k & 3]; float q = 0.25f * sinf(k * 2.1f + t * 0.7f); wd_quad(x - 0.9f, y, x + 1.0f, y, x + 0.75f + q, y + 3.6f, x - 0.35f + q, y + 3.4f, c, 0); wd_tri(x - 0.35f + q, y + 3.3f, x + 0.75f + q, y + 3.3f, x + 0.5f + q * 1.4f, y + 5.6f, wd_dk(c)); } lx = x; ly = y; }
}
#define STX 49.5f
static void inside(float t) {                                     /* through the flap: her stall, and at the back of it, very small, the tin */
    float s = put(TENT, 0, t); if (s <= 0.55f) return; int x0 = (int)wd_sx(-12.5f), x1 = (int)wd_sx(12.5f), y0 = (int)wd_sy(-45), y1 = (int)wd_sy(0); if (x0 < 0) x0 = 0; if (x1 > TW) x1 = TW; if (y0 < 0) y0 = 0; if (y1 > TH) y1 = TH; if (x1 <= x0 || y1 <= y0) return;
    sp_save(); float D = TENT + 46 - way(t), q = PF / D, X = STX - 3.5f; wd_cam(X + side(t) * 0.5f, (80 - PH) / q - PE, q); bk_tent(t, BK_CLOSED); bk_counter(); tk_post_darken(4);
    int a = (int)(wd_sx(STX - 8.7f) + 0.5f), b = (int)(wd_sx(STX + 8.7f) + 0.5f), c = (int)(wd_sy(BK_BACK - 14.6f) + 0.5f), d = (int)(wd_sy(BK_BACK + 0.4f) + 0.5f); static uint8_t K[TH][TW]; if (a < 0) a = 0; if (b > TW) b = TW; if (c < 0) c = 0; for (int j = c; j < d; j++) for (int i = a; i < b; i++) K[j][i] = tk_fb[j][i];
    sp_tin(STX, BK_BACK + 0.4f, 0.95f); for (int j = c; j < d; j++) for (int i = a; i < b; i++) if (tk_fb[j][i] != K[j][i]) tk_fb[j][i] = wd_dk(tk_fb[j][i]);
    for (int k = 0; k < 2; k++) { float x = STX - 15 + k * 28.5f, o = dk_wake(t, wakes(11 + k), 3 + k * 5); if (!k && o > 0) wd_quad(x - 5, -0.4f, x - 3, -4.6f, x + 3.4f, -4.2f, x + 5, -0.4f, DK_INK, 0); dk_eyes(x, k ? -4.4f : -2.2f, k ? 1.05f : 0.9f, o); } sp_only(x0, y0, x1 - x0, y1 - y0);
}
typedef struct { float d, X; uint8_t o, k; float s, ex, ey, es; int8_t w; } Thing;
static const Thing FAIR[] = {                                     /* far to near. w = its number in the string of lights; -1 = nobody */
    { 560, -96, O_TENT, 1, 2.2f, 0, 0, 0, -1 }, { 560, 104, O_TENT, 3, 2.4f, 0, 0, 0, -1 }, { 520, 58, O_TENT, 4, 1.8f, 0, 0, 0, -1 }, { 520, -54, O_TENT, 2, 1.9f, 0, 0, 0, -1 },
    { 420, 0, O_INSIDE, 0, 1, 0, 0, 0, -1 }, { 420, 0, O_BAKE, 0, 1, 0, 0, 0, -1 }, { 419, -27, O_FOG, 0, 1, 0, -3.0f, 0.95f, 7 }, { 419, 27.5f, O_FOG, 0, 1, 0, -5.6f, 1.05f, 8 }, { 418, 18, O_FOG, 0, 1, 0, -2.0f, 0.72f, 9 }, { 418, -17.5f, O_FOG, 0, 1, 0, -6.4f, 0.8f, 10 },
    { 392, -52, O_STALL, 1, 1.25f, 0, 0, 0, -1 }, { 372, -17, O_FOG, 0, 1, 0, -3, 1.0f, 6 }, { 352, 38, O_STALL, 2, 1.25f, 1.5f, -4.0f, 1.0f, 5 }, { 322, -36, O_STALL, 3, 1.25f, -1, -4.2f, 1.05f, 4 }, { 300, 44, O_TENT, 0, 1.3f, 0, 0, 0, -1 }, { 262, 17, O_FOG, 0, 1, 0, -3.2f, 1.1f, 3 },
    { 250, -48, O_TENT, 3, 1.4f, 0, 0, 0, -1 }, { 226, -33, O_STALL, 4, 1.25f, 1, -4.2f, 1.1f, 2 }, { 190, 54, O_CUPS, 0, 1, 0, 0, 1.0f, 1 }, { 150, -52, O_TENT, 1, 1.4f, 0, 0, 0, -1 }, { 104, -35, O_STALL, 0, 1.25f, -1, -4.2f, 1.1f, 0 }, { 84, 47, O_STALL, 2, 1.25f, 0, 0, 0, -1 }, { 58, -44, O_HAY, 0, 1.3f, 0, 0, 0, -1 }, { 50, 40, O_HAY, 0, 1.3f, 0, 0, 0, -1 } };
static void fog_at(float d, float t, float full) {                /* a bank of it, lying across the way */
    float D = d - way(t); if (D < 20) return; const uint8_t hi = PAL_PAINT(PAINT_GRAPE, 1); float s = PF / D, y = PH + PE * s; if (D < 60 && d < 400) full *= (D - 20) / 40; dk_mist(t, (int)(y - 11 * s) - 1, (int)(y + 3.5f * s) + 2, full, -side(t) * s + d * 3, PAL_PAINT(PAINT_GRAPE, 0), s > 2.2f ? hi : PAL_PAINT(PAINT_GRAPE, 0));
}
SHOT(m_push, {
    CUT wd_cam(0, 0, 1); dk_sky(ta); for (int k = 0; k < 6; k++) { float s = 0.9f + 0.55f * go(ta); wd_cam(120, 80, 1); wd_blob(120 + (k * 62 - 160 - side(ta)) * s, PH + 4, 50 * s, (17 + (k & 1) * 5) * s, 0, PAL_PAINT(PAINT_NAVY, 0), 0); } ground(ta); static const float B[7] = { 470, 415, 340, 280, 206, 130, 74 }; int b = 0;
    for (int i = 0; i < (int)(sizeof FAIR / sizeof *FAIR); i++) { const Thing *o = &FAIR[i]; while (b < 7 && B[b] > o->d) { fog_at(B[b], ta, 0.62f); b++; } if (o->o == O_INSIDE) { inside(ta); continue; } float s = put(o->d, o->X, ta); if (s <= 0) continue; float ex = o->ex, ey = o->ey;
        if (o->o == O_STALL) dk_booth(0, 0, o->s, o->k); else if (o->o == O_TENT) dk_tent(0, 0, o->s, o->k); else if (o->o == O_HAY) { dim_on(); pa_hay(0, 0); dim_off(1); } else if (o->o == O_BAKE) bake_front(ta); else if (o->o == O_CUPS) dk_cups(0, 0, 1, &ex, &ey);
        if (o->w >= 0) dk_eyes(ex, ey, o->es, dk_wake(ta, wakes(o->w), o->w * 3 + 1)); }
    while (b < 7) { fog_at(B[b], ta, 0.62f); b++; }
})

/* ------------------------------------------------ SOUND. No score while the bones write: only the chalk, and what answers it */
static void ring_out(double t, int m, float len, int wave, float v) { static const float L[4] = { 0.28f, 0.52f, 0.76f, 1 }, V[4] = { 0.34f, 0.28f, 0.22f, 0.16f }; for (int k = 0; k < 4; k++) tk_note(t, len * L[k], m, wave, v * V[k]); }
static void scrape(void) {
    int was = 0; for (int i = 0; T_TOUCH + i / 30.0 < T_END; i++) {
        double t = T_TOUCH + i / 30.0; float u, v; int dn; ch_walk(0, CH_ROWS_36, chalk_at(t + 0.016f), on_boards, 0, 0, 0, &u, &v, &dn); uint32_t h = tk_hash(i * 13u + 5);
        if (dn) { tk_note(t, 0.036, 96 + (int)(h % 5), TKV_NOISE, 0.095f + 0.028f * ((h >> 6) % 3)); if (!was) tk_note(t, 0.016, 79 + (int)(h % 6), TKV_SQ12, 0.12f); } was = dn;
    }
}
static void bed(double a, double b, float v) { tk_slide(a, b - a, 33, 33.4, TKV_TRI, 1.0f * v); if (b - a > 1.4) tk_slide(a + 1.1, b - a - 1.1, 45, 44.7, TKV_SINE, 0.7f * v); if (b - a > 2.6) tk_slide(a + 2.3, b - a - 2.3, 40, 39.6, TKV_SINE, 0.55f * v); }
static void says(const Say *L, int k, float pitch, float vol) { babble_line(L[k].at, L[k].len, pitch, vol); }
void tk_music(void) {
    ring_out(0, 72, 0.15f, TKV_SINE, 0.20f); tk_note(0, 0.12, 40, TKV_TRI, 0.10f);                                                           /* the last rib */
    tk_note(T_FOLD - 0.10, 0.03, 88, TKV_SQ12, 0.10f); for (int k = 0; k < 4; k++) { tk_note(T_FOLD + k * 0.075, 0.022, 76 - k * 3, TKV_SQ25, 0.19f); tk_note(T_FOLD + k * 0.075, 0.02, 84, TKV_NOISE, 0.15f); }
    tk_note(T_TOUCH, 0.035, 64, TKV_SQ50, 0.16f); tk_note(T_TOUCH, 0.05, 50, TKV_NOISE, 0.16f); tk_note(T_TOUCH + 0.07, 0.02, 90, TKV_SQ12, 0.08f);
    scrape(); { double c = t_clink(); ring_out(c, 100, 0.55f, TKV_SINE, 0.125f); ring_out(c, 107, 0.34f, TKV_SINE, 0.075f); tk_note(c, 0.012, 96, TKV_SQ12, 0.035f); ring_out(c + 0.19, 100, 0.40f, TKV_SINE, 0.045f); }
    for (int k = 0; k < 3; k++) tk_note(8.75 + k / 30.0, 0.020, 74 + k * 3, TKV_SQ25, 0.22f);                                                 /* the neck */
    flat2(V1, 0.72f); flat2(V2, 1.02f); for (int k = 0; k < 2; k++) { tk_note(V2 + 0.62 + k * 0.2, 0.03, 66, TKV_SQ50, 0.10f); tk_note(V2 + 0.62 + k * 0.2, 0.03, 60, TKV_NOISE, 0.08f); }
    bed(9.0, 20.12, 0.050f);
    tk_slide(11.42, 0.10, 70, 82, TKV_TRI, 0.06f); tk_slide(11.54, 0.09, 74, 86, TKV_TRI, 0.05f); for (int k = 0; k < 3; k++) says(S_PIP, k, 80, 0.17f);
    says(S_NANA, 0, 64, 0.18f); says(S_NANA, 1, 63, 0.18f); says(S_NANA, 2, 61, 0.19f); says(S_NANA, 3, 60, 0.24f);
    ring_out(20.24, 98, 0.45f, TKV_SINE, 0.13f); ring_out(20.27, 105, 0.30f, TKV_SINE, 0.07f); tk_note(20.24, 0.10, 38, TKV_TRI, 0.20f);
    tk_slide(21.95, 0.16, 62, 74, TKV_NOISE, 0.05f); { static const int H[4] = { 48, 64, 67, 72 }; for (int k = 0; k < 4; k++) ring_out(22.0 + k * 0.05, H[k], 3.0f, TKV_TRI, 0.085f); static const int J[3] = { 65, 69, 72 }; for (int k = 0; k < 3; k++) ring_out(23.2 + k * 0.05, J[k], 2.2f, TKV_TRI, 0.085f); }
    says(S_FUZZ, 0, 52, 0.20f); says(S_FUZZ, 1, 54, 0.22f);
    bed(25.5, 33.2, 0.030f); says(S_NANA, 4, 64, 0.18f); says(S_NANA, 5, 63, 0.18f);
    tk_slide(29.80, 0.15, 66, 80, TKV_NOISE, 0.07f); line_at("a2_07_mayor_01", M1); for (int k = 0; k < 13; k++) tk_note(30.0 + k * 0.0667, 0.012, 93 + (k & 1), TKV_SQ12, 0.022f);                      /* something of his is chattering */
    says(S_NANA, 6, 64, 0.18f); says(S_NANA, 7, 62, 0.18f); for (int k = 0; k < 2; k++) tk_note(32.80 + k * 0.22, 0.05, 44, TKV_NOISE, 0.10f);
    tk_slide(T_HELD - 0.03, 0.08, 68, 61, TKV_TRI, 0.09f); tk_note(T_HELD - 0.02, 0.03, 54, TKV_NOISE, 0.07f);                               /* a very small stop. Then nothing */
    for (int k = 0; k < 8; k++) tk_slide(T_TURN + k * 0.0667, 0.06, 58 + k * 2, 66 + k * 2, TKV_NOISE, 0.045f);
    riff(40 - 3 * 1.76, 40, 0.075f, 0, 35.55); tk_slide(T_IN, 3.7, 28, 26, TKV_TRI, 0.07f);
    for (int k = 0; k < 13; k++) { tk_note(wakes(k), 0.05, 86 - k, TKV_SQ12, 0.040f); ring_out(wakes(k), 80 - k, 0.30f, TKV_SINE, 0.085f); tk_note(wakes(k), 0.09, 35, TKV_TRI, 0.10f); }
}

/* sc24.c - SC24 (1-11) THE FUN FAIR, EDGE OF THE CROWD - NIGHT (19:55), 18 s. No music and not one line: only the crowd.
 * Where the lanterns stop stands Mascotty, in a cool light from nowhere, one paw shut on a piece of paper. On its corner:
 * Hee. Sunny stops in front of her. Nobody moves; the crowd goes round the two of them like water round two stones.
 * Then her paw opens: PAGE THREE. She waves, very slowly. Sunny waves back with the page, just as slowly.
 * Mascotty has no clock: no breath, no blink, no spring. What she does, she does at one constant speed. */
#include "fair_acting.h"
#include "night_set.h"
#define SHOTS(X) X(a_edge, 3.0) X(b_corner, 1.2) X(c_still, 3.3) X(d_open, 1.5) X(e_take, 2.6) X(f_wave, 3.3) X(g_back, 3.1)
#include "scene_tl.h"

/* the marks, in seconds of the scene */
static const float T_SEE = 1.45f, T_STOP = 2.27f, T_STILL = 2.70f;       /* Sunny notices, stops, and then not even breath */
static const float T_OPEN = 8.0f;                                        /* eight frames, one speed */
static const float T_LOW = 9.10f, T_DOWN = 9.48f, T_REACH = 9.92f, T_TAKE = 10.35f, T_HAVE = 10.80f, T_UPLOOK = 11.22f;
static const float T_ARM = 11.85f, T_NOTE = 12.75f;                      /* her arm goes up; the one note as it gets there */
static const float T_BACK = 15.05f;
/* the place */
#define MX 57.0f                         /* Mascotty */
#define SX 22.0f                         /* Sunny */
#define GY 12.0f
#define SS 0.88f
#define WAG (64 / 30.0f)                 /* there and back: a phase of 8 frames, at quarter speed */

static float G0;                         /* when this shot began: a pose holds still before its own cut, so nothing swings across one */
#define CUT G0 = ta - f / 30.0f;
static float tm(float f) { return fmaxf(f / 30, G0); }
static float bump(float t, float a, float len) { return k_pulse(t, a, len); }

/* ================================================================ the edge of the fair */
static const uint8_t BAYER[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
/* the boards get darker where the lanterns stop, and turn cool where that light falls. Only colours of the boards change */
static void light(void) {
    const uint8_t p0 = PAL_RAMP(RAMP_PEACH, 0); static const uint8_t COOL[8] = { PAL_PAINT(PAINT_GRAPE, 0), PAL_PAINT(PAINT_LAVENDER, 0), PAL_PAINT(PAINT_LAVENDER, 1), PAL_PAINT(PAINT_LAVENDER, 2), PAL_PAINT(PAINT_LAVENDER, 2), PAL_WHITE, PAL_WHITE, PAL_WHITE };
    for (int j = (int)wd_sy(NF_FAR); j < TH; j++) for (int i = 0; i < TW; i++) {
        if (j < 0) continue;
        uint8_t c = tk_fb[j][i]; if (c < p0 || c > p0 + 7) continue;
        float x = wd_cx + (i + 0.5f - TW / 2.0f) / wd_z, y = wd_cy + (j + 0.5f - TH / 2.0f) / wd_z, b = (BAYER[(j & 3) * 4 + (i & 3)] + 0.5f) / 16;
        float dx = (x - MX) / 21, dy = (y - GY - 0.5f) / 6.2f, d = sqrtf(dx * dx + dy * dy), dark = (x - 26) / 22, k = c - p0;
        if ((1.15f - d) / 0.42f > b) { tk_fb[j][i] = COOL[(int)k]; continue; }
        k -= dark > b; k -= dark - 1.0f > b; tk_fb[j][i] = (uint8_t)(p0 + (k < 0 ? 0 : k));
    }
}
/* the crowd. Somebody who comes too near the two of them goes round behind, or in front, close to us */
static void one_of(int id, float x, float y, float s, float dist, float dir, float t, float chat) {
    Skin k = sk_citizen((uint32_t)id); k.s = s; if (y > 30) k.extras &= ~(RX_MASK | RX_SPOTS | RX_BIB);
    for (int q = 0; q < (y > 30 ? 2 : 1); q++) { k.fur = wd_dk(k.fur); k.furd = wd_dk(k.furd); k.outfit = wd_dk(k.outfit); k.accent = wd_dk(k.accent); }      /* they are not in the light */
    Pose p; pose_rest(&p, x, y); p.turn = 0.62f * dir; act_focus(&p, 0.72f * dir, dir, 0.1f, 1); p.smile = 0.4f; p.mshape = MO_SMILE;
    if (dist != 0) act_stride(&p, dist, 6.4f, 0);
    else { float b = fabsf(sinf(t * 5.2f + id)); p.sq = 1 + 0.035f * b; p.head_dy = -0.7f * b; p.head_tilt = 0.07f * sinf(t * 2.6f + id); p.armL = 0.35f + 0.5f * b * (id & 1); p.armR = 0.35f + 0.5f * b * !(id & 1); }
    if (chat > 0.5f) { p.mshape = MO_OPEN; p.mouth = 0.35f + 0.35f * sinf(t * 17 + id); }
    p.blink = fmodf(t + id * 0.37f, 2.9f) < 0.13f; rig_shadow = PAL_RAMP(RAMP_PEACH, 2); rig_draw(&k, &p, NULL, t * 30 + id * 19);
}
static void flow(float t, int front) {
    static const struct { uint8_t id; float lane, sp, off, s; } W[] = {
        { 18, 0.0f, 10.5f, 26, 0.66f }, { 21, 6.5f, -9.6f, 52, 0.70f }, { 30, 1.0f, 8.4f, 112, 0.67f }, { 3, 6.0f, 11.4f, 110, 0.70f }, { 32, 6.5f, -12.0f, 152, 0.70f }, { 29, 5.0f, -8.2f, 186, 0.68f }, { 22, 1.5f, -10.2f, 6, 0.67f },
        { 20, 41.0f, 26.0f, 8, 1.0f }, { 15, 43.0f, -29.0f, 262, 1.02f } };
    const int n = (int)(sizeof W / sizeof W[0]); float X[16], Y[16]; int o[16];
    for (int k = 0; k < n; k++) {
        float w = fmodf(W[k].off + W[k].sp * t + 1200, front ? 300 : 200); X[k] = w - 58; o[k] = k;
        float d = fmaxf(fmaxf(SX - 3 - X[k], X[k] - MX - 3), 0) / 12, near = expf(-d * d); Y[k] = W[k].lane + (W[k].lane > 30 ? 3.0f : -1.0f * W[k].lane) * near;
    }
    for (int i = 1; i < n; i++) for (int j = i; j > 0 && Y[o[j - 1]] > Y[o[j]]; j--) { int q = o[j]; o[j] = o[j - 1]; o[j - 1] = q; }
    if (!front) { one_of(33, -27, -3.2f, 0.62f, 0, 1, t, sinf(t * 1.9f) > 0); one_of(2, -18, -2.9f, 0.62f, 0, -1, t, sinf(t * 1.9f) <= 0); one_of(12, 1, -3.4f, 0.64f, 0, 1, t, sinf(t * 1.5f + 1) > 0); one_of(7, 10, -3.1f, 0.62f, 0, -1, t, sinf(t * 1.5f + 1) <= 0); }
    for (int i = 0; i < n; i++) { int k = o[i]; if ((W[k].lane > 30) != front) continue; one_of(W[k].id, X[k], Y[k], W[k].s, W[k].sp * t + W[k].off, W[k].sp > 0 ? 1 : -1, t, sinf(t * 1.3f + k * 2) > 0.3f); }
}
static void place(float t) { nf_fair(t, 0, NF_WALL | NF_NOCUPS | NF_NOFOLK); light(); flow(t, 0); }

/* ================================================================ MASCOTTY */
static float opened(float t) { return wd_clamp01((t - T_OPEN) * 30 / 8); }
static float raised(float t) { return wd_clamp01((t - T_ARM) / (T_NOTE - T_ARM)); }
static float wag(float t) { return t < T_NOTE ? 0 : sinf((t - T_NOTE) / WAG * 2 * SP_PI); }
static void page3(float x, float y, float s, float a) { sp_page(x, y, s, a, 0, 0, 0, 0, 1); }
static void mascotty(float t) {
    Skin k = sk_mascotty(); k.rim = PAL_PAINT(PAINT_SKY, 2); k.rim_side = 1; Pose p; pose_rest(&p, MX, GY); float u = raised(t);
    p.armL = lerp(0.5f, 2.05f, u); p.elbL = lerp(1.15f, -0.12f + 0.50f * wag(t), u); p.pawL = opened(t) < 1 ? PW_FIST : u > 0.3f ? PW_SPREAD : PW_PALM;
    rig_shadow = PAL_PAINT(PAINT_LAVENDER, 1); rig_draw(&k, &p, NULL, 0); float x = rig_hand_x[0], y = rig_hand_y[0];
    if (t < T_OPEN) { wd_quad(x - 3.0f, y - 5.0f, x + 0.4f, y - 5.6f, x + 1.0f, y - 1.6f, x - 1.6f, y - 1.2f, PAL_UI_CREAM, PAL_PAINT(PAINT_SKY, 0)); rig_grip(0, 0, 0.7f); }
    else if (t < T_TAKE) { page3(x, y - 0.9f, 0.86f, -0.03f); rig_grip(0, 0, 0.4f); }
}

/* ================================================================ SUNNY: not a word either */
static void sunny_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm(f); pose_rest(p, SX, GY); p->turn = 0.27f; p->smile = 0.22f; p->mshape = MO_SMILE; p->armL = 0.9f; p->elbL = 0.9f; p->pawL = PW_HOLD; p->pawR = PW_HOLD; p->armR = 0.30f;
    if (G0 < 8.9f) {                                                     /* walks in, sees her, stops; and then nothing at all */
        act_walk_to(p, f, 3, T_STOP * 30, -18, SX, 8); float see = seg(t, T_SEE, T_SEE + 0.16f), set = fa_beat(t, T_STOP - 0.03f, T_STOP + 0.10f, T_STOP + 0.14f, T_STILL - 0.08f);
        act_focus(p, lerp(0.34f, 0.46f, see), lerp(0.15f, 0.85f, see), lerp(0.1f, -0.38f, see), 1); p->browL = p->browR = 0.30f * see; p->ears = 1 + 0.12f * see + 0.10f * k_pulse(t, T_SEE, 0.35f); p->mshape = see > 0.5f ? MO_FLAT : MO_SMILE; p->smile = lerp(0.3f, 0, see);
        p->sq *= 1 - 0.05f * set; p->lean -= 0.05f * set; if (t < T_STILL) act_idle(p, f, 22, 0.16f * (1 - see)); return;
    }
    if (G0 < 11.5f) {
        float down = fa_beat(t, T_LOW, T_DOWN, T_DOWN + 0.06f, T_DOWN + 0.36f), rea = seg(t, T_REACH, T_TAKE), have = k_back(t, T_TAKE + 0.03f, T_HAVE, 1.2f), read = fa_beat(t, T_TAKE + 0.05f, T_TAKE + 0.25f, T_UPLOOK, T_UPLOOK + 0.18f), glad = seg(t, T_UPLOOK + 0.05f, T_UPLOOK + 0.25f);
        act_focus(p, 0.46f - 0.10f * read, 0.85f - 0.45f * read, lerp(-0.05f, 0.85f, fmaxf(read, 0.8f * down)), 1); p->kneel = 0.55f * down; p->lean = 0.10f * down + 0.12f * rea * (1 - have); p->head_dy = 0.8f * read; p->browL = p->browR = 0.25f; p->lid = 0.38f * read; p->ears = 1.10f - 0.06f * read + 0.08f * glad;
        p->mshape = glad > 0.5f || rea > 0.5f ? MO_SMILE : MO_FLAT; p->smile = 0.15f * rea + 0.45f * glad; p->blink = bump(t, 9.02f, 0.13f) + bump(t, T_UPLOOK - 0.02f, 0.13f);
        act_walk_to(p, f, (T_DOWN + 0.30f) * 30, (T_REACH + 0.16f) * 30, SX, SX + 9, 2); float hx = SX + 8.4f, hy = GY - 5.6f; if (t < T_DOWN + 0.05f) rig_contact(p, 1, hx, lerp(hy, GY - 5.4f + 2.0f * down, 1), 1, -1);
        else { float g = seg(t, T_DOWN + 0.10f, T_REACH), px = lerp(lerp(hx, p->x + 7.6f, g), MX - 15.0f, rea * (1 - have)), py = lerp(lerp(GY - 3.6f, GY - 9.5f, g), GY - 14.4f, rea * (1 - have)); if (have > 0) { px = lerp(MX - 15.0f, p->x + 10.2f, have); py = lerp(GY - 14.4f, GY - 8.8f, have); } p->pawR = t < T_TAKE - 0.06f ? PW_SPREAD : PW_HOLD; rig_contact(p, 1, px, py, 1, -1); }
        act_idle(p, f, 22, 0.14f * seg(t, 9.0f, 9.4f)); return;
    }
    {   float up = seg(t, T_BACK, T_BACK + 0.9f), w = wag(t) * up, glad = seg(t, 15.6f, 16.2f); act_focus(p, 0.44f, 0.82f, -0.38f, 1); p->browL = p->browR = 0.22f; p->ears = 1.06f; p->mshape = MO_SMILE; p->smile = lerp(0.45f, 0.75f, glad); p->eyes = glad > 0.6f && t > 16.9f ? EY_HAPPY : EY_DOT; p->head_tilt = 0.06f * w; p->blink = bump(t, 15.42f, 0.13f);
        rig_contact(p, 1, SX + lerp(9.6f, 11.2f, up) + 0.8f * w, GY - lerp(9.0f, 16.6f, up) + 0.3f * fabsf(w), 1, -1); act_idle(p, f, 22, 0.12f); }
}
static void grip_dot(int h) { wd_blob_ol(rig_hand_x[h], rig_hand_y[h], 1.8f, 1.7f, 0, PAL_PAINT(PAINT_BONE, 2), FS_INK, WB_OUT | WB_SHADE); }
static void sunny(float t) {
    Skin k = sk_sunny(); k.s = SS; rig_shadow = PAL_RAMP(RAMP_PEACH, 1); rig_play(&k, sunny_pose, NULL, t * 30, NULL); int still = t > T_STILL && t < 8.9f; float a = still ? 0 : 0.02f * sinf(t * 2.1f) * (t < T_STILL ? seg(t, T_STILL, T_STOP) : 1);
    sp_basket(rig_hand_x[0] - 1.0f, rig_hand_y[0] + 12.4f, 0.80f, still ? T_STILL : t, a, 0.3f, 1); grip_dot(0);
    if (t < T_DOWN) { sp_case_on(rig_hand_x[1], rig_hand_y[1] + 7.6f, 0.95f, 0); grip_dot(1); } else sp_case_on(SX + 8.4f, GY + 0.9f, 0.95f, 0);
    if (t >= T_TAKE) { float pa = G0 > 14.5f ? 0.22f + 0.26f * wag(t) * seg(t, T_BACK, T_BACK + 0.9f) : lerp(-0.03f, 0.16f, seg(t, T_TAKE, T_HAVE)); page3(rig_hand_x[1] + 2.6f * cosf(pa), rig_hand_y[1] + 2.6f * sinf(pa) - 0.8f, 0.86f, pa); grip_dot(1); }
}

/* ================================================================ close to her paw */
/* in screen pixels: her arm from the right, plush, white; open 0 = a fist .. 1 = flat, and the paper in it */
static void her_paw(float t) {
    float ox = wd_cx, oy = wd_cy, oz = wd_z, o = opened(t), a = (t - T_OPEN) * 30 - 8; const uint8_t w = PAL_WHITE, ink = FS_INK, cl = PAL_PAINT(PAINT_SKY, 1), g = PAL_GRAY_L; wd_cam(TW / 2.0f, TH / 2.0f, 1);
    wd_line(262, 40, 168, 110, 57, ink); wd_line(262, 40, 168, 110, 54, PAL_PAINT(PAINT_SKY, 0)); wd_line(259, 34, 164, 104, 42, cl); wd_line(250, 26, 158, 94, 14, PAL_PAINT(PAINT_SKY, 2));      /* the sleeve */
    static const float FC[3][3] = { { 92, 96, 2.9f }, { 86, 112, 3.14f }, { 92, 128, 3.4f } }, FO[3][3] = { { 78, 106, 3.30f }, { 70, 119, 3.14f }, { 80, 132, 2.95f } };
    float th = lerp(-0.35f, -1.15f, o), tx = lerp(110, 148, o), ty = lerp(88, 92, o);
    if (o < 0.5f) {                                                       /* the corner of a page */
        wd_quad(56, 34, 122, 28, 128, 98, 74, 100, PAL_UI_CREAM, PAL_PAINT(PAINT_SKY, 0)); wd_line(84, 100, 98, 64, 1, PAL_PAINT(PAINT_BONE, 1)); wd_line(98, 64, 125, 56, 1, PAL_PAINT(PAINT_BONE, 1)); wd_line(98, 64, 68, 72, 1, PAL_PAINT(PAINT_BONE, 1));
        tk_text(67, 42, "Hee.", PAL_PAINT(PAINT_NAVY, 1), 2);
    } else {                                                              /* and it unfolds: paper does have a spring in it */
        float h = a < 0 ? lerp(40, 92, (o - 0.5f) * 2) : 108 + 7 * expf(-a * 0.28f) * cosf(a * 0.75f); int wd = a < 0 ? (int)lerp(84, 132, (o - 0.5f) * 2) : 150, x0 = 122 - wd / 2 - 4, y0 = 118 - (int)h;
        if (a < 3) { wd_quad(x0, y0 + 4, x0 + wd, y0, x0 + wd - 5, y0 + (int)h, x0 + 6, y0 + (int)h, PAL_UI_CREAM, PAL_PAINT(PAINT_SKY, 0)); for (int k = 1; k < 3; k++) { wd_line(x0 + 2, y0 + k * h / 3, x0 + wd - 2, y0 + k * h / 3 + 4, 1, PAL_PAINT(PAINT_BONE, 1)); wd_line(x0 + k * wd / 3.0f, y0 + 3, x0 + k * wd / 3.0f + 4, y0 + h - 2, 1, PAL_PAINT(PAINT_BONE, 1)); } }
        else { sp_save(); sp_speech_page(x0, y0, wd, (int)h, 3, 1); sp_only(x0, y0, wd, (int)h); }
    }
    wd_blob_ol(160, 114, 12, 27, 0.66f, g, ink, WB_OUT); for (int k = 0; k < 5; k++) wd_line(150 + k * 5.2f, 128 - k * 6.8f, 154 + k * 5.2f, 131 - k * 6.8f, 1, PAL_GRAY);      /* the cuff, and its stitches */
    wd_blob_ol(124, 117, lerp(36, 42, o), lerp(31, 23, o), 0.06f, w, ink, WB_OUT | WB_SHADE);
    for (int k = 0; k < 3; k++) wd_blob_ol(lerp(FC[k][0], FO[k][0], o), lerp(FC[k][1], FO[k][1], o), lerp(19, 23, o), 10.5f, lerp(FC[k][2], FO[k][2], o), w, ink, WB_OUT);
    if (o > 0) { wd_blob(112, 117, 30 * o, 15 * o, 0, w, 0); for (int k = 0; k < 3; k++) wd_blob(lerp(FC[k][0], FO[k][0], o) + 8, lerp(FC[k][1], FO[k][1], o), 18 * o, 9 * o, lerp(FC[k][2], FO[k][2], o), w, 0); }      /* the fingers grow out of the palm */
    if (o >= 1) for (int k = 0; k < 2; k++) wd_line(60, 112.5f + k * 13, 86, 113.5f + k * 11, 1, k ? PAL_GRAY : PAL_GRAY);
    wd_blob_ol(tx, ty, 21, 11, th, w, ink, WB_OUT); if (o > 0.4f) wd_blob(lerp(tx, 134, 0.6f), lerp(ty, 108, 0.6f), 9, 9, 0, w, 0);      /* the thumb, in front of the page */
    wd_cam(ox, oy, oz);
}
static void near_shot(float t) { wd_cam(10, -11, 3.2f); nf_wall_x = 40; nf_fair(t, 0, NF_WALL | NF_NOCUPS | NF_NOFOLK); flow(t, 0); her_paw(t); }

/* ================================================================ the seven shots */
/* the two of them, and everybody else going round */
static void pair_shot(float t) { place(t); mascotty(t); sunny(t); flow(t, 1); }
SHOT(a_edge, { CUT nf_wall_x = 20; wd_cam(28, -14, 2.0f); pair_shot(ta); })
SHOT(b_corner, { CUT near_shot(ta); })
SHOT(c_still, { CUT nf_wall_x = 20; wd_cam(40, -14, 2.4f); pair_shot(ta); })
SHOT(d_open, { CUT near_shot(ta); })
SHOT(e_take, { CUT nf_wall_x = 20; wd_cam(40, -14, 2.4f); pair_shot(ta); })
SHOT(f_wave, { CUT nf_wall_x = 10; wd_cam(MX - 5, -11.5f, 3.7f); place(ta); mascotty(ta); })
SHOT(g_back, { CUT nf_wall_x = 20; wd_cam(40, -14, 2.4f); pair_shot(ta); })

/* ================================================================ sound: no music. The crowd, close and ordinary; one note */
static void crinkle(double t, int n, float vol) { for (int k = 0; k < n; k++) { uint32_t h = tk_hash(k * 91u + (uint32_t)(t * 100)); tk_note(t + k * 0.028 + (h % 10) * 0.001, 0.018 + (h >> 5) % 12 * 0.001, 78 + (h >> 9) % 14, TKV_NOISE, vol * (0.6f + (h >> 14) % 40 * 0.01f)); } }
void tk_music(void) {
    for (int k = 0; k < 58; k++) { uint32_t h = tk_hash(k * 53u + 7); double t = k * 0.315 + (h % 17) * 0.01; if (t < 17.4) babble_line(t, 0.35 + (h >> 5) % 5 * 0.12, 56 + (h >> 9) % 19, 0.022f + (h >> 14) % 5 * 0.004f); }
    for (int k = 0; k < 8; k++) tk_note(0.24 + k * 0.29, 0.03, 50 + (k & 1) * 4, TKV_NOISE, 0.10f - 0.006f * k);                                                     /* Sunny's feet: eight steps, and then none */
    crinkle(T_OPEN, 9, 0.10f); tk_slide(T_OPEN, 0.26, 50, 54, TKV_TRI, 0.05f); tk_note(T_OPEN + 0.27, 0.05, 80, TKV_NOISE, 0.14f); tk_slide(T_OPEN + 0.32, 0.16, 84, 78, TKV_NOISE, 0.05f);
    tk_note(T_DOWN, 0.07, 46, TKV_NOISE, 0.18f); tk_note(T_DOWN, 0.09, 52, TKV_TRI, 0.14f); for (int k = 0; k < 2; k++) tk_note(9.88 + k * 0.15, 0.03, 52 + k * 4, TKV_NOISE, 0.08f); tk_slide(T_TAKE, 0.13, 80, 88, TKV_NOISE, 0.08f); crinkle(T_TAKE + 0.2, 3, 0.05f);
    tk_note(T_NOTE, 1.5, 84, TKV_SINE, 0.22f); tk_note(T_NOTE, 0.9, 96, TKV_SINE, 0.07f); tk_note(T_NOTE, 0.22, 103, TKV_SINE, 0.03f);                                 /* a music box, once */
    for (int k = 0; k < 3; k++) tk_slide(T_BACK + 0.15 + k * WAG / 2, 0.7, k & 1 ? 74 : 70, k & 1 ? 70 : 74, TKV_NOISE, 0.022f);                                     /* a page, waved slowly */
}

/* sc20.c - SC20 (1-07) THE MIDSUMMER GIGGLE, MISS LULLA'S CRAFT TENT - DUSK, 13 s.
 * A finger on a pair of lips; through the tied seam she and Hattie keep quiet
 * together. Sunny holds up the page, Lulla shakes her head at it and looks at the
 * string: eleven drawings, eleven hands, one friend. The last is on the same cream
 * paper; the back of it is blank. Through the flap: a sign that flickers twice, a
 * crowd going by, Mascotty perfectly still, and then a spotlight at the bandstand. */
#include "fair_acting.h"
#include "fair_set.h"
#include "story_props.h"
#include <stdlib.h>
#define SHOTS(X) X(a_hush, 1.3) X(b_page, 1.6) X(c_string, 3.6) X(d_cream, 1.5) X(e_flap, 5.0)
#include "scene_tl.h"
static const float T1 = 1.2f, T_NO = 1.42f, T_LOOK = 2.15f, T_PAN = 2.9f, T_CREAM = 6.5f, T_PEG = 6.86f, T_OVER = 7.06f, T_BACK = 7.52f, T_F1 = 9.0f, T_F2 = 9.7f, T_SPOT = 12.0f, T_SHOW = 12.35f;
#define STRING_Y (-48.0f)
#define DRAW_X(i) (26.0f + (i) * 17.0f)

/* ---------------------------------------------------------------- eleven drawings: one purple cloud, a crown, no string */
static void drawing(float x, float y, int i, float sway) {
    static const uint8_t P[4] = { PAL_PAINT(PAINT_GRAPE, 2), PAL_PAINT(PAINT_GRAPE, 1), PAL_PAINT(PAINT_LAVENDER, 0), PAL_PAINT(PAINT_LAVENDER, 1) };
    uint32_t h = tk_hash(i * 7u + 3); uint8_t c = P[h % 4], d = i % 3 ? wd_dk(c) : c, gold = i & 1 ? PAL_PAINT(PAINT_HONEY, 1) : PAL_UI_GOLD; float a = 0.05f * sinf(sway + i * 1.7f), ca = cosf(a), sa = sinf(a), w = ((int)(h % 5) - 2) * 0.35f;
#define PX(u, v) x + (u) * ca - (v) * sa, y + (u) * sa + (v) * ca
    wd_quad(PX(-7.4f, 0), PX(7.4f, 0), PX(7.2f, 13), PX(-7.4f, 12.8f), i == 10 ? PAL_UI_CREAM : PAL_WHITE, i == 10 ? PAL_PAINT(PAINT_CARAMEL, 1) : PAL_GRAY_L);
    if (i == 3 || i == 8) wd_line(PX(-7, 11.4f), PX(7, 11.2f), 0.9f, PAL_PAINT(PAINT_MINT, 0));                              /* some of them drew the ground */
    if (i == 1 || i == 6) { float q = i == 1 ? -5.4f : 5.4f; wd_blob(PX(q, 2.4f), 1.3f, 1.3f, 0, PAL_PAINT(PAINT_LEMON, 1), 0); }        /* and some of them the sun */
    int n = 4 + (h >> 4) % 2; float r = i == 4 ? 1.5f : 2.0f + 0.12f * (h % 4);
    for (int k = 0; k < n; k++) { float u = (k - (n - 1) * 0.5f) * 2.3f + w, v = 8.2f - 0.9f * ((k & 1) ^ (i & 1)) - (k == n / 2 ? 0.7f : 0); wd_blob(PX(u, v), r + 0.35f, r + 0.1f, 0, d, 0); }
    for (int k = 0; k < n; k++) { float u = (k - (n - 1) * 0.5f) * 2.3f + w, v = 8.2f - 0.9f * ((k & 1) ^ (i & 1)) - (k == n / 2 ? 0.7f : 0); wd_blob(PX(u, v), r - 0.25f, r - 0.45f, 0, c, 0); }
    if (wd_z > 2.2f) for (int k = 0; k < 5; k++) { float u = -4 + k * 1.9f + w; wd_line(PX(u, 9.4f), PX(u + 1.3f, 6.6f + (k % 2) * 0.6f), 0.18f, i % 2 ? PAL_PAINT(PAINT_LAVENDER, 2) : wd_lt(c)); }      /* crayon */
    float kx = w + (i % 3 - 1) * 0.5f, ky = 5.4f - (i == 5 ? 0.8f : 0), kw = 1.9f + 0.25f * (h % 3);
    wd_quad(PX(kx - kw, ky - 1.1f), PX(kx + kw, ky - 1.1f), PX(kx + kw * 0.9f, ky + 0.3f), PX(kx - kw * 0.9f, ky + 0.3f), gold, 0);
    for (int j = -1; j <= 1; j++) wd_tri(PX(kx + j * kw * 0.68f - kw * 0.36f, ky - 0.9f), PX(kx + j * kw * 0.68f + kw * 0.36f, ky - 0.9f), PX(kx + j * kw * 0.85f, ky - 3.0f + 0.4f * abs(j)), gold);
    for (int q = -1; q <= 1; q += 2) wd_blob(PX(w + q * 1.3f, 7.7f), 0.42f, i == 9 ? 0.7f : 0.48f, 0, FS_INK, 0);
    if (i != 2) { wd_line(PX(w - 0.9f, 9.0f), PX(w, 9.5f), 0.35f, FS_INK); wd_line(PX(w, 9.5f), PX(w + 0.9f, 9.0f), 0.35f, FS_INK); }
    if (i == 7) { wd_blob(PX(-5.6f, 8.0f), 0.8f, 0.8f, 0, PAL_PAINT(PAINT_ROSE, 1), 0); wd_line(PX(-5.6f, 8.6f), PX(-5.6f, 10.6f), 0.4f, PAL_PAINT(PAINT_SKY, 0)); wd_line(PX(-5.6f, 9.4f), PX(-3.6f, 9.0f), 0.35f, PAL_PAINT(PAINT_SKY, 0)); wd_line(PX(-5.6f, 10.6f), PX(-6.4f, 12), 0.35f, PAL_PAINT(PAINT_SKY, 0)); wd_line(PX(-5.6f, 10.6f), PX(-4.8f, 12), 0.35f, PAL_PAINT(PAINT_SKY, 0)); }      /* one drew the two of them, holding hands */
#undef PX
}
static void peg(float x, float y) { wd_rect(x - 0.8f, y - 1.6f, 1.6f, 3.4f, PAL_PAINT(PAINT_CARAMEL, 1), PAL_PAINT(PAINT_CHOCOLATE, 1)); }
/* ---------------------------------------------------------------- the tent: hushed and warm */
static void tent_wall(void) {
    static const uint8_t c[] = { PAL_PAINT(PAINT_LAVENDER, 0), PAL_PAINT(PAINT_LAVENDER, 1), PAL_PAINT(PAINT_LAVENDER, 2) };
    tk_vgrad(0, 0, TW, TH, c, 3);
    for (int k = -8; k < 16; k++) { float x = k * 21.0f; wd_quad(x - 9, -90, x + 7, -90, x + 10, 4, x - 11, 4, PAL_PAINT(PAINT_LAVENDER, 1), 0); wd_line(x - 9, -90, x - 11, 4, 0.4f, PAL_PAINT(PAINT_LAVENDER, 0)); wd_line(x + 2, -90, x + 4, 4, 0.3f, PAL_PAINT(PAINT_LAVENDER, 2)); }
    wd_rect(-230, 4, 640, 130, PAL_RAMP(RAMP_WOOD, 5), 0); for (int k = -10; k < 16; k++) wd_line(k * 22.0f, 4, k * 35.0f - 40, 90, 0.3f, PAL_RAMP(RAMP_WOOD, 4));
}
/* the seam from the other side: rose canvas, stage light, and Hattie, mic down, keeping quiet too */
static void hattie_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = f / 30; pose_rest(p, -27, 0); p->plant = 1; act_idle(p, f, 9, 0.12f); p->turn = 0.45f; act_focus(p, 0.62f, 0.75f, 0.10f, 1);
    p->head_tilt = 0.08f; p->head_dy = 0.5f + 0.9f * k_pulse(t, 0.55f, 0.35f); p->eyes = EY_DOT; p->lid = 0.12f; p->mshape = MO_FLAT; p->armR = 0.35f; p->pawR = PW_HOLD; p->armL = 0.3f; p->browL = p->browR = 0.25f;
}
static void seam(float t) {
    sp_save();
    static const uint8_t c[] = { PAL_PAINT(PAINT_GRAPE, 0), PAL_PAINT(PAINT_ROSE, 0), PAL_PAINT(PAINT_ROSE, 1) }; tk_vgrad(0, 0, TW, TH, c, 3);
    for (int k = 0; k < 6; k++) wd_quad(-44 + k * 7, -70, -41 + k * 7, -70, -40 + k * 7, 0, -44 + k * 7, 0, PAL_PAINT(PAINT_GRAPE, 1), 0);
    wd_rect(-60, -1, 60, 8, PAL_RAMP(RAMP_WOOD, 5), 0); wd_blob(-27, 1, 9, 1.6f, 0, PAL_RAMP(RAMP_WOOD, 7), 0);
    Skin h = sk_hattie(); h.s = 0.66f; rig_shadow = 0; rig_play(&h, hattie_pose, NULL, t * 30, NULL);
    float x = rig_hand_x[1], y = rig_hand_y[1]; wd_line(x, y - 1, x + 0.6f, y + 3, 1.0f, PAL_GRAY_D); wd_blob_ol(x + 0.8f, y + 3.8f, 1.2f, 1.2f, 0, PAL_GRAY, FS_INK, WB_OUT); rig_grip(1, 1.4f, 0.6f);
    /* only what the opening shows: a long slit, pinched where the tie is */
    for (int j = 0; j < TH; j++) { float v = wd_cy + (j - TH / 2) / wd_z, u = (v + 62) / 66, g = u < 0 || v > 4 ? 0 : 9.5f * u; if (fabsf(v + 33) < 7) g *= 0.35f + 0.65f * fabsf(v + 33) / 7; int a = (int)wd_sx(-27 - g), b = (int)wd_sx(-27 + g * 0.9f);
        for (int i = 0; i < TW; i++) if (i < a || i >= b) tk_fb[j][i] = sp_keep[j][i]; else if (i == a || i == b - 1) tk_fb[j][i] = PAL_PAINT(PAINT_LAVENDER, 0); }
    wd_line(-33, -33.6f, -21, -32.4f, 1.1f, PAL_PAINT(PAINT_HONEY, 2)); wd_blob_ol(-27, -33, 1.9f, 1.5f, 0.2f, PAL_PAINT(PAINT_HONEY, 2), PAL_PAINT(PAINT_HONEY, 0), WB_OUT); wd_line(-26.6f, -32, -28.4f, -27, 0.9f, PAL_PAINT(PAINT_HONEY, 2)); wd_line(-26.6f, -32, -25, -27.6f, 0.9f, PAL_PAINT(PAINT_HONEY, 2));
}
/* eleven small ones, nodding over their crayons. Kept far down in the frame, and soft */
static void children(float t) {
    wd_rect(18, -3, 190, 3, PAL_PAINT(PAINT_MINT, 2), PAL_PAINT(PAINT_TEAL, 1)); wd_rect(18, 0, 190, 9, PAL_PAINT(PAINT_MINT, 1), 0);
    for (int i = 0; i < 11; i++) {
        static const uint8_t F[4] = { PAL_PAINT(PAINT_BONE, 2), PAL_PAINT(PAINT_HONEY, 2), PAL_PAINT(PAINT_SKY, 2), PAL_PAINT(PAINT_BUBBLEGUM, 2) }; static const uint8_t O[3] = { PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_LEMON, 1), PAL_PAINT(PAINT_LAVENDER, 1) };
        float x = DRAW_X(i) - 1, n = 0.5f + 0.5f * sinf(t * 1.3f + i * 1.9f), y = -9.5f + 1.3f * n, a = 0.10f * sinf(i * 2.3f) + 0.05f * n; uint8_t f = F[(i * 3 + 1) % 4], o = wd_dk(wd_dk(f));
        wd_blob_ol(x, -2.4f, 4.4f, 4, 0, O[i % 3], wd_dk(wd_dk(O[i % 3])), WB_OUT | WB_SHADE);
        for (int q = -1; q <= 1; q += 2) wd_blob_ol(x + q * 3.0f, y - 4.3f, 1.4f, i % 3 == 0 ? 3.4f : 1.6f, q * 0.2f + a, f, o, WB_OUT | WB_SHADE);
        wd_blob_ol(x, y, 5.2f, 4.7f, a, f, o, WB_OUT | WB_SHADE);
        for (int q = -1; q <= 1; q += 2) { wd_line(x + q * 2.0f - 0.9f, y + 0.6f, x + q * 2.0f, y + 1.1f, 0.4f, FS_INK); wd_line(x + q * 2.0f, y + 1.1f, x + q * 2.0f + 0.9f, y + 0.6f, 0.4f, FS_INK); wd_blob(x + q * 3.3f, y + 2.1f, 0.9f, 0.6f, 0, PAL_PAINT(PAINT_ROSE, 2), 0); }
        wd_blob(x, y + 1.9f, 0.5f, 0.4f, 0, PAL_PAINT(PAINT_ROSE, 1), 0);
        wd_line(x + 4.4f, -3.4f, x + 6.2f, -5.8f, 0.9f, FS_COL[(i * 2) % 5]); wd_blob_ol(x + 4.2f, -3.4f, 1.3f, 1.2f, 0, f, o, WB_OUT); wd_quad(x - 5.6f, -2.6f, x - 0.4f, -2.8f, x + 0.4f, -1.2f, x - 5.4f, -1.0f, PAL_WHITE, 0);
    }
}
static void string_of(float t, int last) {
    wd_line(12, STRING_Y - 3, DRAW_X(0) - 8, STRING_Y, 0.6f, PAL_PAINT(PAINT_CARAMEL, 0)); wd_line(DRAW_X(0) - 8, STRING_Y, DRAW_X(10) + 9, STRING_Y, 0.6f, PAL_PAINT(PAINT_CARAMEL, 0)); wd_line(DRAW_X(10) + 9, STRING_Y, DRAW_X(10) + 22, STRING_Y - 4, 0.6f, PAL_PAINT(PAINT_CARAMEL, 0));
    for (int i = 0; i < 10 + last; i++) { drawing(DRAW_X(i), STRING_Y + 0.6f, i, t * 1.1f); peg(DRAW_X(i), STRING_Y); }
}
/* ---------------------------------------------------------------- MISS LULLA: white sheepkin, honey curls, yellow top, a sky-blue teddy */
static Skin lulla_skin(void) {
    Skin k = sk_nana(); k.s = 1.02f; k.fur = PAL_WHITE; k.furd = PAL_PAINT(PAINT_BONE, 1); k.outfit = PAL_PAINT(PAINT_LEMON, 1); k.accent = PAL_PAINT(PAINT_SKY, 1); k.iris = PAL_PAINT(PAINT_GRAPE, 1); k.extras = RX_KNIT; k.headsz = 0.02f; k.fat = -0.04f; return k;
}
static void lulla_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = f / 30, hush = 1 - seg(t, 0.95f, 1.3f), see = fa_beat(t, 1.0f, 1.25f, T_LOOK - 0.1f, T_LOOK + 0.15f), up = seg(t, T_LOOK, T_LOOK + 0.35f), no = fa_beat(t, T_NO, T_NO + 0.08f, T_NO + 0.5f, T_NO + 0.62f) * sinf((t - T_NO) * 19);
    pose_rest(p, 0, 9); p->plant = 1; act_idle(p, f, 31, 0.15f); p->turn = -0.10f * hush + 0.34f * (1 - hush) + 0.05f * up;
    act_focus(p, -0.14f * hush + 0.48f * see + 0.22f * no + 0.45f * up, -0.85f * hush + 0.75f * see + 0.45f * up, 0.02f + 0.18f * see - 0.80f * up, 1);
    p->head_tilt = 0.05f * hush + 0.05f * no - 0.10f * up; p->head_dy = 1.4f * hush - 0.4f * up; p->eyes = EY_SLEEPY; p->lid = 0.10f; p->browL = 0.22f + 0.15f * up; p->browR = 0.16f + 0.15f * up; p->blush = 0.4f;
    p->mouth = 0.55f * lip("a1_07_lulla_01", (int)((t - T1) * 30), 165); p->mshape = p->mouth > 0.05f ? MO_OPEN : MO_SMILE; p->smile = 0.28f; p->blink = fmaxf(k_pulse(f, 0.5f * 30, 5), k_pulse(f, 1.05f * 30, 4));
    p->armL = 0.78f; p->elbL = -0.68f; p->pawL = PW_HOLD; rig_contact(p, 0, p->x - 4.0f, p->y - 9.6f, 0.95f, 1);            /* one arm never lets go of the teddy */
    p->armR = 0.4f + 1.0f * up; p->elbR = -0.45f; p->pawR = hush > 0.25f ? PW_POINT : PW_PALM; rig_contact(p, 1, p->x + 1.6f, p->y - 15.6f, hush, -1); if (up > 0) rig_contact(p, 1, p->x + 11.5f, p->y - 19.0f, up, -1);
}
static void lulla(float t) {
    Skin k = lulla_skin(); Pose p; rig_play(&k, lulla_pose, NULL, t * 30, &p);
    float hx = rig_head_x, hy = rig_head_y, s = k.s, a = p.head_tilt + 0.45f * p.lean, ca = cosf(a), sa = sinf(a);
    for (int j = 0; j < 5; j++) { float x = (j - 2) * 2.8f * s, y = (-7.4f + 0.36f * fabsf((float)(j - 2))) * s; wd_blob_ol(hx + x * ca - y * sa, hy + x * sa + y * ca, 2.2f * s, 2.0f * s, a, PAL_PAINT(PAINT_HONEY, 2), PAL_PAINT(PAINT_CARAMEL, 1), WB_OUT | WB_SHADE); }
    float x = rig_hand_x[0] - 1.7f, y = rig_hand_y[0] - 2.8f; uint8_t sky = PAL_PAINT(PAINT_SKY, 1);
    wd_blob_ol(x, y + 2, 2.7f, 3.3f, 0, sky, FS_INK, WB_OUT | WB_SHADE); for (int q = -1; q <= 1; q += 2) { wd_blob_ol(x + q * 2, y - 4, 1.4f, 1.4f, 0, sky, FS_INK, WB_OUT); wd_blob_ol(x + q * 2.5f, y + 4, 1.3f, 1.4f, 0, sky, FS_INK, WB_OUT); }
    wd_blob_ol(x, y - 2.5f, 2.7f, 2.4f, 0, sky, FS_INK, WB_OUT | WB_SHADE); for (int q = -1; q <= 1; q += 2) wd_blob(x + q * 0.8f, y - 3, 0.35f, 0.35f, 0, FS_INK, 0); wd_blob(x, y - 2, 0.55f, 0.35f, 0, FS_INK, 0); rig_grip(0, 0, 0.7f);
    float hush = 1 - seg(t, 0.95f, 1.1f);                                  /* the finger, right across the lips */
    if (hush > 0) { float fx = rig_hand_x[1], fy = rig_hand_y[1], tx = lerp(fx, rig_mouth_x + 0.2f, hush), ty = lerp(fy, rig_mouth_y - 2.2f, hush), a2 = atan2f(ty - fy, tx - fx), L = sqrtf((tx - fx) * (tx - fx) + (ty - fy) * (ty - fy)) * 0.5f + 0.9f; wd_blob_ol((fx + tx) * 0.5f, (fy + ty) * 0.5f, L, 1.15f, a2, PAL_WHITE, FS_INK, WB_OUT); wd_blob_ol(fx, fy, 2.3f, 2.2f, 0, PAL_WHITE, FS_INK, WB_OUT | WB_SHADE); wd_blob((fx * 0.6f + tx * 0.4f), (fy * 0.6f + ty * 0.4f), L * 0.5f, 0.85f, a2, PAL_WHITE, 0); }
}
static void sunny_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = f / 30, up = seg(t, 1.05f, 1.32f), no = seg(t, T_NO + 0.12f, T_NO + 0.4f), look = seg(t, T_LOOK + 0.2f, T_LOOK + 0.5f), low = seg(t, T_LOOK + 0.25f, T_LOOK + 0.7f);
    pose_rest(p, 33, 11); p->plant = 1; act_idle(p, f, 72, 0.12f); p->turn = -0.46f + 0.36f * look;
    act_focus(p, -0.60f + 0.62f * look, -0.72f + 0.85f * look, -0.12f - 0.80f * look, 1); p->head_tilt = 0.05f * no + 0.07f * look; p->head_dy = 0.5f * no - 0.8f * look; p->ears = 1 - 0.10f * no * (1 - look) + 0.05f * look;
    p->eyes = EY_DOT; p->browL = 0.24f * up; p->browR = 0.18f * up; p->mshape = MO_FLAT; p->blink = fmaxf(k_pulse(f, (T_NO + 0.32f) * 30, 4), k_pulse(f, (T_LOOK + 0.2f) * 30, 4));
    p->armR = 0.43f; p->elbR = -0.14f; p->pawR = PW_HOLD; p->armL = 0.9f; p->pawL = PW_HOLD; rig_contact(p, 0, p->x - 9.4f, p->y - lerp(10.5f, 15.0f, up * (1 - 0.75f * low)), 1, 1);
}
static void sunny(float t) {
    Skin u = sk_sunny(); u.s = 0.9f; rig_play(&u, sunny_pose, NULL, t * 30, NULL); fa_case(u.s); sp_ticket(rig_hand_x[1] + 2.4f, rig_hand_y[1] + 1.6f, 0.68f, 0.12f, 1); rig_grip(1, 0, 0.8f * u.s);
    sp_page_one(rig_hand_x[0], rig_hand_y[0], 0.86f, -0.14f + 0.03f * sinf(t * 2.3f), 0.42f + 0.06f * sinf(t * 2.9f), t * 0.6f, 11.5f - rig_hand_y[0]); rig_grip(0, 0, 0.7f);
}
static void lulla_line(float t) { fa_caption("They all drew the same friend.", t, T1, 2.35f); fa_caption("Purple cloud, little crown. I've no idea who he is.", t, T1 + 2.6f, 2.95f); }

SHOT(a_hush, { wd_cam(-12, -17.5f, 4.4f); rig_lod = 2; tent_wall(); seam(ta); rig_shadow = PAL_RAMP(RAMP_WOOD, 4); lulla(ta); rig_lod = -1; lulla_line(ta); })
SHOT(b_page, { float u = seg(ta, T_LOOK + 0.15f, T_PAN + 0.5f); wd_cam(15, -15 - 9 * u, 2.5f); rig_lod = 1; tent_wall(); seam(ta); children(ta); string_of(ta, 1); rig_shadow = PAL_RAMP(RAMP_WOOD, 4); lulla(ta); sunny(ta); rig_lod = -1; lulla_line(ta); })
/* one speed, and a whole number of pixels a frame, so the drawings stay crisp */
SHOT(c_string, { wd_cam(40 + f * 1.5f, -33, 2.6667f); tent_wall(); children(ta); string_of(ta, 1); lulla_line(ta); })
/* the same cream paper. And the back of it is blank */
SHOT(d_cream, {
    float x = DRAW_X(10); float z = 5.2f; wd_cam(x - 3, -42, z); tent_wall(); string_of(ta, 0);
    float a = seg(ta, T_OVER, T_OVER + 0.2f); float b = seg(ta, T_BACK, T_BACK + 0.2f); float turn = a - b; float off = fa_beat(ta, T_PEG, T_PEG + 0.15f, T_BACK + 0.18f, T_BACK + 0.36f); float w = fmaxf(0.04f, fabsf(cosf(turn * SP_PI))); float y = STRING_Y + 0.6f + 2.2f * off;
    if (turn < 0.03f) drawing(x, y, 10, ta * 1.1f);
    else if (turn < 0.5f) { sp_save(); static uint8_t flat[TH][TW]; drawing(x, y, 10, 0); memcpy(flat, tk_fb, sizeof flat); memcpy(tk_fb, sp_keep, sizeof sp_keep); int cx = (int)wd_sx(x); int hw = (int)(7.8f * z); for (int j = 0; j < TH; j++) for (int i = -hw; i <= hw; i++) if (flat[j][cx + i < 0 ? 0 : cx + i >= TW ? TW - 1 : cx + i] != sp_keep[j][cx + i < 0 ? 0 : cx + i >= TW ? TW - 1 : cx + i]) tk_px(cx + (int)(i * w), j, flat[j][cx + i < 0 ? 0 : cx + i >= TW ? TW - 1 : cx + i]); }
    else { wd_quad(x - 7.4f * w, y, x + 7.4f * w, y, x + 7.3f * w, y + 12.9f, x - 7.4f * w, y + 12.9f, PAL_UI_CREAM, PAL_PAINT(PAINT_CARAMEL, 1)); if (w > 0.8f) { wd_line(x - 7.2f, y + 4.3f, x + 7.2f, y + 4.3f, 0.2f, PAL_PAINT(PAINT_BONE, 1)); wd_line(x - 7.2f, y + 8.6f, x + 7.2f, y + 8.6f, 0.2f, PAL_PAINT(PAINT_BONE, 1)); } }      /* two folds, and nothing else */
    peg(x + 2.5f * off, STRING_Y - 2.0f * off);
    /* Sunny's page, held up beside it; a finger from the other side */
    float in = k_ease(ta, T_CREAM - 0.05f, T_CREAM + 0.18f); float sx = lerp(-60, 48, in); int py = 40;
    tk_rect((int)sx - 34, py, 68, 76, PAL_UI_CREAM); tk_frame((int)sx - 34, py, 68, 76, PAL_PAINT(PAINT_CARAMEL, 1)); tk_text((int)sx - 21, py + 6, "WELCOME", PAL_PAINT(PAINT_NAVY, 1), 1); tk_text((int)sx - 27, py + 15, "SPEECH,p.1", PAL_PAINT(PAINT_NAVY, 1), 1);
    for (int j = 0; j < 5; j++) for (int k = 0; k < 13; k++) { uint32_t h = tk_hash(k * 7u + j * 131u); if (h % 5) tk_rect((int)sx - 26 + k * 4, py + 28 + j * 9 + (h >> 6) % 2, 2, 2 + (h >> 3) % 4, PAL_PAINT(PAINT_SKY, (h >> 7) & 1)); }
    sp_mitt(sx - 22, 118, -0.9f, sx - 60, 200, 0.85f, 0, 0); sp_big_thumb(sx - 16, 108, -1.0f, 0.85f, 12);
    uint8_t wool = PAL_WHITE; uint8_t yel = PAL_PAINT(PAINT_LEMON, 1); float lin = k_ease(ta, T_PEG - 0.16f, T_PEG); float lo = k_ease(ta, T_BACK + 0.34f, T_CREAM + 1.5f);
    float lx = wd_sx(x + 8.5f) + lerp(70, 0, lin) + 60 * lo - 8 * sinf(turn * SP_PI); float ly = wd_sy(y + 6) + lerp(50, 0, lin) + 60 * lo;
    if (lin > 0) sp_mitt_c(lx, ly, -2.8f, 262, 190, 0.85f, 0.2f, 1, wool, yel);
    lulla_line(ta);
})
/* ---------------------------------------------------------------- through the flap, across the fair */
static void walker(float f, Pose *p, void *ctx) { const float *w = ctx; pose_rest(p, w[0], w[2]); act_walk_to(p, f, 0, 150, w[0], w[1], 13); p->turn = w[1] > w[0] ? 0.55f : -0.55f; act_focus(p, w[1] > w[0] ? 0.6f : -0.6f, w[1] > w[0] ? 0.6f : -0.6f, -0.05f, 1); p->mshape = MO_SMILE; p->eyes = EY_DOT; p->smile = 0.3f; p->blink = k_blinks(f, w[3] * 17); }
static void walkers(float f, int front) {
    static const float W[7][4] = { { -34, 60, 1, 3 }, { 46, -50, 0, 8 }, { -78, 14, 2, 5 }, { 92, -4, 1.5f, 12 }, { 34, -62, 17, 6 }, { -84, 20, 19, 10 }, { 124, 34, 18, 15 } };
    for (int k = front ? 4 : 0; k < (front ? 7 : 4); k++) { Skin c = sk_citizen((uint32_t)W[k][3]); c.s = front ? 0.95f : 0.80f; float w[4] = { W[k][0], W[k][1], W[k][2], W[k][3] }; rig_play(&c, walker, w, f, NULL); }
}
SHOT(e_flap, {
    wd_cam(0, -21, 2.0f); float sp = seg(ta, T_SPOT, T_SPOT + 0.1f); fs_fair(ta + 30, -8, FS_WALL);
    /* the bandstand, on its rise, over everybody's head; then the light comes on */
    float bx = -25; float by = -27; wd_blob(bx, -4, 34, 24, 0, PAL_PAINT(PAINT_MINT, 1), 0); wd_blob(bx - 3, -3, 30, 21, 0, PAL_PAINT(PAINT_MINT, 2), 0);
    wd_rect(bx - 15, by - 4, 30, 5, PAL_PAINT(PAINT_ROSE, 1), wd_dk(PAL_PAINT(PAINT_ROSE, 0))); wd_rect(bx - 12, by - 19, 24, 15, PAL_PAINT(PAINT_LAVENDER, 1), 0); for (int k = -1; k <= 1; k++) wd_rect(bx + k * 12 - 0.7f, by - 20, 1.4f, 16, PAL_WHITE, 0);
    for (int k = 0; k < 6; k++) { wd_tri(bx - 18 + k * 6, by - 18, bx - 12 + k * 6, by - 18, bx, by - 30, k & 1 ? PAL_WHITE : PAL_PAINT(PAINT_ROSE, 2)); wd_blob(bx - 15 + k * 6, by - 18, 3, 1.8f, 0, k & 1 ? PAL_WHITE : PAL_PAINT(PAINT_ROSE, 2), 0); } wd_blob_ol(bx, by - 30.5f, 1.4f, 1.4f, 0, PAL_UI_GOLD, FS_INK, WB_OUT);
    if (sp > 0) { sp_beam(bx + 52, by - 48, 1.0f, bx - 11, bx + 11, by - 3); sp_beam(bx + 52, by - 48, 0.6f, bx - 7, bx + 7, by - 3); wd_blob(bx, by - 3.6f, 11 * sp, 1.5f, 0, PAL_PAINT(PAINT_LEMON, 2), 0); }
    /* the sign by the Wall. No product, no smoke: a sign */
    int lit = !((ta >= T_F1 && ta < T_F1 + 0.15f) || (ta >= T_F2 && ta < T_F2 + 0.15f) || (ta >= T_F2 + 0.2f && ta < T_F2 + 0.27f)); uint8_t neon = lit ? PAL_PAINT(PAINT_LAVENDER, 2) : PAL_PAINT(PAINT_GRAPE, 1);
    float gx = 22; wd_rect(gx - 14, -40, 1.6f, 32, PAL_GRAY_D, 0); wd_rect(gx + 12, -40, 1.6f, 32, PAL_GRAY_D, 0); wd_rect(gx - 20.5f, -57, 41, 22, PAL_PAINT(PAINT_GRAPE, 0), FS_INK); wd_rect(gx - 19, -55.5f, 38, 19, PAL_PAINT(PAINT_GRAPE, 0), lit ? PAL_PAINT(PAINT_GRAPE, 2) : PAL_PAINT(PAINT_GRAPE, 1));
    tk_text((int)wd_sx(gx) - tk_text_w("Cloud Nine", 1) / 2, (int)wd_sy(-55) + 2, "Cloud Nine", neon, 1); tk_text((int)wd_sx(gx) - tk_text_w("Vapor", 1) / 2, (int)wd_sy(-55) + 12, "Vapor", neon, 1); tk_text((int)wd_sx(gx) - tk_text_w("COMING SOON", 1) / 2, (int)wd_sy(-55) + 25, "COMING SOON", lit ? PAL_PAINT(PAINT_ROSE, 2) : PAL_PAINT(PAINT_GRAPE, 1), 1);
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4); rig_lod = 1; walkers((ta - 8.0f) * 30, 0);
    Skin k = sk_mascotty(); Pose p; pose_rest(&p, -2, 9); rig_draw(&k, &p, NULL, 0);                /* no clock: Mascotty doesn't move */
    walkers((ta - 8.0f) * 30, 1); rig_lod = -1;
    /* the canvas on both sides of us, and Lulla's paw: over there */
    wd_cam(TW * 0.5f, TH * 0.5f, 1); float br = 1.5f * sinf(ta * 0.9f); uint8_t cv = PAL_PAINT(PAINT_LAVENDER, 0); uint8_t cd = wd_dk(PAL_PAINT(PAINT_GRAPE, 1));
    for (int k2 = 0; k2 < 2; k2++) for (int j = 0; j < 3; j++) { float o = 18 - j * 9; if (!k2) wd_quad(-20, -4, 20 + o + br, -4, 4 + o * 0.8f, 164, -20, 164, j == 0 ? cd : j == 1 ? cv : PAL_PAINT(PAINT_LAVENDER, 1), 0); else wd_quad(260, -4, 224 - o - br, -4, 238 - o * 0.8f, 164, 260, 164, j == 0 ? cd : j == 1 ? cv : PAL_PAINT(PAINT_LAVENDER, 1), 0); }
    float e = k_ease(ta, T_SHOW, T_SHOW + 0.25f); float ov = wd_spring(ta * 30, (T_SHOW + 0.25f) * 30, 3, 0.6f, 0.2f);
    if (e > 0) { float hy = lerp(236, 172, e); for (int q = -1; q <= 1; q += 2) { float a = q * 0.15f - 0.06f + 0.03f * sinf(ta * 3 + q); wd_blob_ol(168 + q * 13 + sinf(a) * 28, hy - 20 - cosf(a) * 24, 8, 27, a, PAL_PAINT(PAINT_BONE, 2), FS_INK, WB_OUT | WB_SHADE); }
        wd_blob_ol(168, hy, 33, 31, 0, PAL_PAINT(PAINT_BONE, 2), FS_INK, WB_OUT | WB_SHADE);                       /* Sunny, from behind, looking up */
        float px = lerp(30, 74, e) + ov * 0.3f; float py = lerp(200, 122, e) - ov; sp_mitt_c(px, py, -1.62f, 4, 220, 0.9f, 0, 0, PAL_WHITE, PAL_PAINT(PAINT_LEMON, 1)); wd_blob_ol(px - 1, py - 24, 12, 5.2f, -1.62f, PAL_WHITE, FS_INK, WB_OUT); wd_blob(px - 0.5f, py - 13, 6, 4.6f, -1.62f, PAL_WHITE, 0); }
})
void tk_music(void) {
    hahaland_bed(0, 13, 0.035f, 0, 0.95);                                    /* the fair, through canvas: 6 dB down */
    for (int k = 1; k < 9; k++) tk_note(0.5 + k * 1.4, 0.8, 52 + (k & 1) * 3, TKV_SINE, 0.03f);
    babble_line(T1, 2.0f, 64, 0.14f); babble_line(T1 + 2.6, 2.9f, 62, 0.12f);
    tk_note(T_PEG, 0.03, 90, TKV_SQ12, 0.07f); tk_slide(T_OVER, 0.12, 72, 64, TKV_NOISE, 0.05f); tk_slide(T_BACK, 0.12, 64, 72, TKV_NOISE, 0.05f); tk_note(T_BACK + 0.36, 0.03, 86, TKV_SQ12, 0.07f);
    tk_note(T_F1, 0.05, 40, TKV_SQ12, 0.05f); tk_note(T_F2, 0.05, 40, TKV_SQ12, 0.05f); tk_note(T_F2 + 0.2, 0.03, 40, TKV_SQ12, 0.04f);
    tk_note(T_SPOT, 0.05, 45, TKV_NOISE, 0.16f); tk_note(T_SPOT + 0.03, 0.5, 88, TKV_SINE, 0.05f);      /* clunk: the spotlight */
}

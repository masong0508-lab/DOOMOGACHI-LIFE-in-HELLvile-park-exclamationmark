/* sc30.c - SC30 (2-01) ACT CARD / BANDSTAND - NIGHT, 22 s. Act Two begins with the Mayor's clipboard, and a hand that shakes.
 * Then the whole fair, held: nobody moves, nothing swings, and he does not bob. Only the light beats. It is the RIFF, and nobody plays it.
 * Tik. Tik. Sunny is the one still thing in the park that is still on purpose. Then the ribs speak: eleven beats, a rest, eleven beats, a rest. One
 * syllable on every beat, and the jaw stays shut. What they want is on the picture: the cake, and the last bite of somebody's slice.
 * South is screen right when we look at the stage, and screen left when we look from it. No child is in a picture here. */
#include "fair_acting.h"
#include "giggle_night.h"
#include "gate_set.h"
#include "held_set.h"
#define F(n) ((n) / 30.0)
#define SHOTS(X) X(a_card, F(94)) X(b_held, F(52)) X(c_faces, F(64)) X(d_tik, F(39)) X(e_sunny, F(51)) X(f_fog, F(103)) X(g_cake, F(51)) X(h_slice, F(65)) X(i_take, F(90)) X(j_creak, F(51))
#include "scene_tl.h"
/* the RIFF: eleven bars, from here to the cut. Its last bar ends where SC31 begins */
#define T0 (22 - 44 * LN_BT)
#define BEAT(n) (T0 + (n) * LN_BT)
static const float T_TIK = BEAT(10), T_TILT = BEAT(40) + 13 / 30.0f;
#define L1 16
#define L2 28
static float LINE1[11], LINE2[11];
static void lines(void) { for (int k = 0; k < 11; k++) { LINE1[k] = BEAT(L1 + k); LINE2[k] = BEAT(L2 + k); } }
static float six_at(float t) { return (t - T0) / (LN_BT / 4); }
static float says(float t) { return fmaxf(ln_pulse(t, LINE1, 11, 0.36f), ln_pulse(t, LINE2, 11, 0.36f)); }
/* how bright the ribs are: the RIFF beats in them, and every syllable */
static float riff_at(float t) { const float s = six_at(t); if (s < 0) return 0; float v = 0; for (int k = 0; k < 4; k++) { const int i = (int)floorf(s) - k; if (i < 0) break; if (LN_RIFF[i & 15] >= 0) { const float w = expf(-(s - i) * 0.75f) * (i % 4 == 0 ? 1 : 0.62f); if (w > v) v = w; } } return v; }
static float glow(float t) { return ln_flick(t) * (0.80f + 0.16f * riff_at(t) + 0.55f * says(t)); }
#define CUT lines(); pa_reset(); rig_shadow = 0;

/* ================================================================ one: the card. The same page as Act One's, and a hand that shakes underlines 21:00, twice */
SHOT(a_card, { sp_schedule_at(0, 0, seg(ta, 0.30f, 0.72f) + seg(ta, 0.95f, 1.50f), 0, 0); })

/* ================================================================ him, and the stage round him */
static void him(float t, float cx, float cy, float z, float look, float tilt, float el, float er, float gx, float gy) {
    Bones b; for (int i = 0; i < 7; i++) ln_burn[i] = 0; ln_stage(0, cx, cy, z, 0, 0); ln_held(&b, t, look, 1); b.skull_tilt = tilt; ln_rings(&b, six_at(t), 0.8f); b.rib_gap += 0.16f * says(t); ln_says = t < BEAT(27.5f) ? LINE1 : LINE2; ln_says_n = 11; ln_says_t = t; ln_bones(&b, glow(t)); ln_says = NULL; ln_smoke(&b, t, 1); ln_coals(&b, el, er, gx, gy);
}
/* in front of us, from behind: party hats, a balloon on a very still paw, and a wand on its way to somebody's mouth. They are as dark as the boards */
static void dark(float v) { hl_shape(PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_NAVY, 1), ln_gx, ln_gy, v, PAL_RAMP(RAMP_VAPE, 5), PAL_RAMP(RAMP_VAPE, 3)); }
static void backs_held(float v) {
    /* each of them is a shape of its own, with its own light edge: otherwise it is one dark lump with ears */
    static const struct { float x, y, s; uint8_t id; } H[8] = { { -69, 31, 1.15f, 14 }, { -44, 30, 1.10f, 7 }, { -20, 30.5f, 1.12f, 13 }, { 5, 31, 1.10f, 11 }, { 30, 30, 1.14f, 18 }, { -56, 41, 1.50f, 9 }, { -8, 42, 1.50f, 4 }, { 43, 41.5f, 1.52f, 12 } };
    for (int i = 0; i < 8; i++) {
        hl_begin(); st_head(2.0f, H[i].x, H[i].y, H[i].s, H[i].id, 0, lerp(0.8f, -0.9f, (H[i].x + 75) / 120), ST_NIGHT);
        if (i == 0) { wd_line(-62.5f, 24, -60.5f, 12, 4.2f, FS_INK); wd_blob(-60.3f, 10.8f, 2.7f, 2.6f, 0, FS_INK, 0); wd_line(-60.3f, 10, -60.2f, -38, 0.5f, FS_INK); wd_blob(-60.2f, -46.5f, 7.6f, 9.2f, 0, FS_INK, 0); wd_tri(-61.6f, -36.2f, -58.8f, -36.2f, -60.2f, -38.4f, FS_INK); }
        if (i == 4) { wd_line(36.5f, 25, 39.5f, 13.5f, 4.0f, FS_INK); wd_blob(39.7f, 12.2f, 2.6f, 2.5f, 0, FS_INK, 0); wd_line(39.7f, 11.5f, 38.2f, 3.6f, 1.1f, FS_INK); const int x = (int)wd_sx(37.6f), y = (int)wd_sy(0.2f), r = (int)(3.6f * wd_z); for (int q = 0; q < 2; q++) tk_ring(x, y, r - q, FS_INK); }
        dark(i < 5 ? v : v * 0.9f);
    }
    for (int k = 0; k < 3; k++) hd_soap(k == 0 ? 46.0f : k == 1 ? 51.5f : 47.5f, k == 0 ? -7.5f : k == 1 ? -15.0f : -22.0f, k == 0 ? 2.8f : k == 1 ? 2.0f : 1.4f);      /* three bubbles. They do not go anywhere */
}
SHOT(b_held, { CUT ln_wide = 1.75f; him(ta, -15, -25, 1.35f, 0, 0, 0, 0, 0, 0); ln_wide = 1; backs_held(1.05f + 0.45f * riff_at(ta)); rig_lod = -1; })

/* Sunny, in the middle of them, with the egg in its tea towel. Sunny breathes, and looks, and holds it a little tighter */
#define SX HD_SX
#define SY HD_SY
static float tight(float t) { return k_ease(t, BEAT(14), BEAT(14) + 0.30f); }
static void sunny_pose(float f, Pose *p, void *ctx) {
    (void)ctx; const float t = f / 30, br = sinf(t * 2.2f), g = tight(t), by = SY - 5.6f - 0.8f * g; pose_rest(p, SX, SY - 1); p->plant = 1; p->lean = -0.02f; act_focus(p, 0.05f, 0.16f, -0.16f + 0.06f * g, 1); p->head_dy = -0.3f + 0.25f * br; p->head_tilt = 0.05f; p->eyes = EY_DOT; p->pupil = -0.10f; p->mshape = MO_FLAT; p->browL = p->browR = 0.50f - 0.20f * g; p->scowl = -0.45f + 0.85f * g;
    p->ears = 0.74f + 0.03f * br + 0.06f * g; p->sq = 0.975f + 0.014f * br; p->blink = k_pulse(t, 6.50f, 0.12f) + k_pulse(t, BEAT(13), 0.13f); p->pawL = p->pawR = PW_HOLD; rig_contact(p, 0, SX + 0.3f - 6.9f, by - 5.0f, 1, 1); rig_contact(p, 1, SX + 0.3f + 6.9f, by - 4.6f, 1, -1);
}
static float NOW;
static void sunny(void) { const float t = NOW; Skin u = sk_sunny(); u.s = 0.88f; rig_shadow = 0; rig_play(&u, sunny_pose, NULL, t * 30, NULL); sp_basket(SX + 0.3f, SY - 5.6f - 0.8f * tight(t), 0.80f, HD_STOP, 0, 1, 0); rig_grip(0, 1.45f, 1.5f); rig_grip(1, 1.65f, 1.5f); }
/* the town has the light of the ribs on its faces, and the RIFF beats in it */
static void the_town(float t, float cx, float cy, float z) { NOW = t; hd_k = 0.52f + 0.40f * riff_at(t) + 0.40f * says(t); hd_town(cx, cy, z, sunny); }
SHOT(c_faces, { CUT hd_slice = 0; the_town(ta, lerp(-56, -31, seg(ta, BEAT(4), BEAT(9))), -13, 2.1f); rig_lod = -1; })
SHOT(d_tik, { CUT const float a = (ta - T_TIK) * 30; him(ta, LN_X + 1.0f, -47, 5.6f, 0, 0, a < 0 ? 0 : a < 1 ? 0.5f : a < 2 ? 1.25f : 1, a < 2 ? 0 : a < 3 ? 0.5f : a < 4 ? 1.25f : 1, 0, 0); rig_lod = -1; })
SHOT(e_sunny, { CUT hd_slice = 0; const float u = seg(ta, BEAT(12), BEAT(16)); the_town(ta, -5.5f, lerp(3.0f, 3.4f, u), lerp(3.35f, 3.7f, u)); rig_lod = -1; })
SHOT(f_fog, { CUT const float u = seg(ta, BEAT(16), BEAT(24)); him(ta, LN_X + 2, lerp(-34, -35, u), lerp(2.35f, 2.65f, u), 0, 0, 1, 1, 0, 0); ln_line("We came on the fog,", ta, LINE1, LINE1[5]); ln_line("and we came for the cake.", ta, LINE1 + 5, BEAT(28)); rig_lod = -1; })
static float from_the_left(float x, float y) { const float dx = (x + 40) / 420, dy = (y - 60) / 200; return (0.55f + 0.25f * riff_at(NOW) + 0.45f * says(NOW)) * (1.15f - sqrtf(dx * dx + dy * dy)); }
static float dim_left(float x, float y) { return 0.38f * from_the_left(x, y); }
static void st_burn0(void) { for (int i = 0; i < 7; i++) ln_burn[i] = 0; }
SHOT(g_cake, { CUT NOW = ta; st_burn0(); ln_stage(HD_STOP, LN_TX + 1.5f, -8.5f, 6.2f, 0, 0); ln_gk = 0; ln_gr = 1; fg_light(HL_THINGS, hd_none, dim_left, 0); hl_begin(); ln_table(HD_STOP, TB_ALL, 0); fg_light(HL_THINGS, NULL, from_the_left, 1); hl_edge(-200, 20, 1, 0.45f + 0.55f * says(ta), PAL_RAMP(RAMP_VAPE, 6)); rig_lod = -1; ln_line("and we came for the cake.", ta, LINE1 + 5, BEAT(28)); })
SHOT(h_slice, { CUT hd_slice = k_ease(ta, LINE2[4] - 0.05f, LINE2[4] + 0.07f); the_town(ta, 35, 11.5f, 4.3f); rig_lod = -1; ln_line("You left us no slice,", ta, LINE2, LINE2[5]); })
/* the ribs, because that is where the voice is. The jaw over them stays shut */
SHOT(i_take, { CUT const float u = seg(ta, BEAT(33), BEAT(40)); him(ta, LN_X + 0.4f, lerp(-35.6f, -34.8f, u), lerp(6.2f, 7.0f, u), 0, 0, 1, 1, 0, 0); ln_line("so the whole thing we'll take.", ta, LINE2 + 5, BEAT(40)); rig_lod = -1; })
SHOT(j_creak, { CUT const float a = (ta - T_TILT) * 30, q = a < 0 ? 0 : a < 3 ? 0.030f : a < 7 ? 0.055f : 0.085f; him(ta, LN_X + 4, -41.5f, 4.6f, 0, q, 1, 1, a > 11 ? 1 : 0, a > 11 ? 0.3f : 0); rig_lod = -1; })

/* ================================================================ the sound */
/* how near he is: in the town's pictures the RIFF is further off, and under his voice it steps back */
static float riff_loud(double t) { const float v = t < BEAT(4) ? 0.95f : t < BEAT(9) ? 0.62f : t < BEAT(12) ? 1.05f : t < BEAT(16) ? 0.50f : t < BEAT(40) ? 0.70f : 1.0f; return v; }
void tk_music(void) {
    ln_cut = 1e9; lines();
    /* the bell of every act card. It has never sounded less right. Then the pen; then the pen in a hand that shakes; then nothing */
    tk_note(0, 0.3, 84, TKV_SINE, 0.3f); tk_note(0.12, 0.3, 79, TKV_SINE, 0.25f); ln_nt(0, 0.05, 96, TKV_SINE, 0.06f);
    ln_sl(0.30, 0.42, 92, 97, TKV_NOISE, 0.075f); ln_nt(0.72, 0.03, 70, TKV_NOISE, 0.07f); for (int i = 0; i < 9; i++) ln_sl(0.95 + i * 0.061, 0.050, 90 + i % 3 * 2, 96, TKV_NOISE, 0.055f + 0.035f * (i & 1)); ln_nt(1.50, 0.04, 67, TKV_NOISE, 0.09f);
    /* the RIFF. Nobody plays it. Under it: what hums in a lantern */
    ln_riff(T0, 0, 176, riff_loud);
    for (double t = T0; t < 21.96; t += 0.25) { const float v = t < T0 + 0.5 ? 0.5f : 1; ln_cut = 22; ln_nt(t, 0.265, 40, TKV_TRI, 0.080f * v); ln_nt(t, 0.265, 28, TKV_SAW, 0.030f * v); ln_nt(t, 0.265, 52, TKV_CHORAL_OO, 0.055f * v); ln_nt(t, 0.265, 59, TKV_CHORAL_OO, 0.030f * v); } ln_cut = 1e9;
    ln_air(T0, BEAT(9), 0.014f, 0.022f, 104); ln_air(BEAT(9), BEAT(16), 0.020f, 0.014f, 104); ln_air(BEAT(16), 22, 0.016f, 0.022f, 102);
    /* tik. tik. Two coals */
    for (int k = 0; k < 2; k++) { const double t = T_TIK + k * 2 / 30.0; ln_tik(t, 1.9f - 0.2f * k); ln_sl(t, 0.30, 100, 84, TKV_NOISE, 0.050f); ln_nt(t + 0.02, 0.45, 64 + k, TKV_SINE, 0.045f); }
    /* Sunny breathes. A tea towel */
    ln_sl(8.55, 0.36, 98, 102, TKV_NOISE, 0.022f); ln_sl(9.02, 0.34, 101, 96, TKV_NOISE, 0.018f); for (int k = 0; k < 4; k++) ln_nt(BEAT(14) + k * 0.05, 0.035, 92 + k * 3 % 5, TKV_NOISE, 0.055f);
    /* We came on the fog, and we came for the cake. You left us no slice, so the whole thing we'll take */
    static const char V1[12] = "iiaaaaiioai", V2[12] = "oaaoaoaoiii"; static const unsigned char C1[11] = { 2, 2, 0, 1, 3, 0, 2, 2, 3, 1, 2 }, C2[11] = { 1, 1, 0, 1, 3, 3, 1, 2, 3, 2, 3 };
    for (int k = 0; k < 11; k++) { const int last = k == 10; ln_say(LINE1[k], last ? 0.44 : 0.34, V1[k], C1[k], 1.0f); ln_say(LINE2[k], last ? 0.46 : 0.34, V2[k], C2[k], k == 10 ? 1.18f : 1.04f); }
    /* the skull goes one notch to the side, toward the cake. It has not been oiled for two hundred years */
    for (int k = 0; k < 3; k++) { const double t = T_TILT + (k == 0 ? 0 : k == 1 ? 0.10 : 0.233); ln_sl(t, 0.10, 54 - k * 2, 49 - k * 2, TKV_SAW, 0.11f + 0.03f * k); ln_sl(t, 0.09, 78 - k * 3, 70 - k * 3, TKV_NOISE, 0.13f); } ln_tik(T_TILT + 0.26, 0.9f);
}

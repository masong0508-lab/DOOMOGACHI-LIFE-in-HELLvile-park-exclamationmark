/* sc51.c - SC51 (4-03) EXT. BANDSTAND STEPS / THE SEALED GATE - NIGHT. Protected hold 2 of 3. It plays AFTER SC52.
 * In a heap of bones two warm pinpricks light. "...Clack?" He sits on the top step beside the hug and says what was in
 * there with him, finds his mallets, and gives the poem its ending: the hook in C, the fourth note on C. The breath
 * waits until the note has quite finished; then it goes home through the keyhole. "...Seven.", for once on time.
 * Then four seconds of nothing at all. No button. Every shot is a pure function of its frame. */
#include "tk.h"
#include "wd.h"
#include "sets.h"
#include "mayor.h"
#include "cast.h"
#include "show.h"
#include "story_props.h"
#include "gate_set.h"
#include "giggle_night.h"
#include <math.h>
#include <string.h>
#define SHOTS(X) X(a_heap, 0.7667) X(b_jaw, 0.8333) X(c_step, 1.6667) X(d_out, 0.6333) X(e_with, 3.0) X(f_poem, 3.4) X(g_gate, 1.1) X(h_count, 1.5) X(i_hook, 1.7) \
    X(j_wall, 3.4333) X(k_waits, 1.7) X(l_pink, 2.6667) X(m_home, 5.9) X(n_seven, 1.7) X(o_hold, 4.0)
#include "scene_tl.h"
#undef SHOT
#define SHOT(name, ...) \
    void scene_##name(int f, int n) { float ta = (float)tk_scene_start(#name) + f / 30.0f; (void)n; G0 = ta - f / 30.0f; __VA_ARGS__ } \
    void scene_##name##_audio(double t0, double dur) { (void)t0; (void)dur; }
static float G0;
#define bump fz_bump
static const float T_PIN = 0.30f, T_JAW = 0.84f, T_CLICK = 1.04f, T_RISE = 1.14f, T_IN = 1.60f, T_SIT = 2.16f, T_DOWN = 2.33f, L1 = 2.6f, T_OUT = 3.2667f, L2 = 3.9f, L3 = 6.9f, T_LOOK = 9.9f, T_FIND = 11.45f, T_C1 = 12.0429f, T_C2 = 12.4714f, T_HOOK = 12.9f, T_SONG = 14.6143f, T_PINK = 21.0429f, T_RING = 23.45f, T_SEVEN = 29.0f;
#define BT 0.428571f
#define BX_ 15.5f                                                  /* he sits at the end of the top step, between the tray and the candle */
#define BY_ (-3.4f)

/* ------------------------------------------------ the couplet: syllable, when (in beats), how long, which note, which rib */
static const struct { float b, len; int m; } SONG[16] = {
    { 0, 1, 76 }, { 1, 0.5f, 76 }, { 1.5f, 0.5f, 79 }, { 2, 2, 84 },                     { 4, 0.5f, 83 }, { 4.5f, 0.5f, 79 }, { 5, 1, 81 }, { 6, 1, 79 }, { 7, 1, 76 },
    { 8.5f, 0.5f, 74 }, { 9, 1, 76 }, { 10, 1, 76 }, { 11, 1, 79 },                      { 12, 0.5f, 77 }, { 12.5f, 0.5f, 76 }, { 13, 1, 81 } };
static const char *const RIBS51 = "44341.3." "4.431..." "232.3.4." ".54.4.3." "442.2.1." "...................."; /* one bar of the hook, then the four: one character = half a beat */
static float mouth51(float t) {
    float v = 0; const float q = t * 7.5f; if (t < L1 + 0.7f) return t < L1 ? 0 : lip_ready("a4_03_bone_01") ? lip("a4_03_bone_01", (int)((t - L1) * 30), 0) : 0.85f * bump(t, L1 + 0.04f, 0.46f);
    if (t < 10.4f) { if (lip_ready("a4_03_bone_02")) return lip("a4_03_bone_02", (int)((t - L2) * 30), 0); if ((t > L2 && t < 5.1f) || (t > 5.25f && t < 6.45f) || (t > L3 && t < 8.35f) || (t > 8.55f && t < 9.85f)) v = 0.16f + 0.46f * fabsf(sinf(q * 1.57f)) * (0.75f + 0.25f * sinf(q * 0.9f)); return v; }
    if (t < T_SONG - 0.05f) return 0;
    if (lip_ready("a4_03_bone_03")) return lip("a4_03_bone_03", (int)((t - T_SONG) * 30), 0);
    float b = (t - T_SONG) / BT; for (int i = 0; i < 16; i++) { float a = b - SONG[i].b; if (a >= 0 && a < SONG[i].len) v = 0.88f * fz_c01(a * 9 + 0.3f) * (1 - 0.72f * fz_c01(a / (SONG[i].len * 0.92f))); } if (b >= 14 && b < 15) { float a = b - 14; v = 0.7f * (1 - a); } if (b >= 15 && b < 18.2f) { float a = b - 15; v = 0.92f * fz_c01(a * 9 + 0.3f) * (1 - 0.85f * seg(a, 1.6f, 3.2f)); } return v;
}
static void words51(float t) {
    fa_caption("...Clack?", t, L1, 0.6667f); fa_caption("Something was in there with me.", t, L2, 3.0f); fa_caption("It kept trying to finish a poem.", t, L3, 3.2f);
    static const char *const W[4] = { "~ Down by the Wall ~", "~ where the pumps go clink, ~", "~ we work all night, ~", "~ and we dream in pink. ~" }; for (int i = 0; i < 4; i++) fa_caption(W[i], t, T_SONG + i * 4 * BT, i == 3 ? 2.4f : 4 * BT); fa_caption("...Seven.", t, T_SEVEN, 0.8f);
}

/* ------------------------------------------------ Bonejangles */
static void hand51(Bones *b, int i, float x, float y, float a, int mallet, float u) { b->hold[i] = u; b->hold_x[i] = x; b->hold_y[i] = y; b->hold_a[i] = a; b->hold_n[i] = (uint8_t)mallet; }
static void ball51(Bones *b, int i, float x, float y, float a, float u) { hand51(b, i, x - 6.6f * cosf(a), y - 6.6f * sinf(a), a, 1, u); }      /* told by where the ball is */
static void seated51(float t, Bones *b) {
    float k = seg(t, T_SIT, T_DOWN), q = k * k, hit = t > T_DOWN ? k_spring(t * 30, T_DOWN * 30, 1, 1.25f, 0.14f) : 0; bones_default(b, BX_, lerp(Y_STAGE, BY_, q), 1, 0); bones_lod = 1; b->open = 1; b->sit = seg(q, 0.35f, 1); b->hip_dy = 6.4f * q + 0.7f * hit * (t < T_DOWN + 0.8f); b->legL = -0.6f * q; b->legR = 0.6f * q;
    float calm = seg(t, 3.0f, 3.8f); b->rib_dx = t > T_DOWN ? 1.05f * k_spring(t * 30, T_DOWN * 30, 1, 2.5f, 0.13f) : 0; b->skull_dy = 1.5f * bump(t, T_DOWN, 0.26f) - 0.8f * bump(t, T_DOWN + 0.24f, 0.2f); b->squash = 1 - 0.05f * bump(t, T_DOWN, 0.24f) + 0.010f * sinf(t * 1.9f) * calm; b->clack = bump(t, T_DOWN, 0.22f);
    b->jaw = 0.10f + 0.5f * bump(t, T_DOWN + 0.02f, 0.2f) + mouth51(t);
    /* where he looks: both ways; his own ribs; the two beside him; the gate; the mallets */
    float lr = bump(t, 2.42f, 0.24f) * -0.9f + 0.9f * bump(t, 2.9f, 0.5f), in = k_ease(t, 3.9f, 4.2f) * (1 - k_ease(t, 5.6f, 5.9f)), pair = k_ease(t, 5.7f, 6.0f) * (1 - k_ease(t, 7.2f, 7.5f)) + k_ease(t, 8.5f, 8.8f) * (1 - k_ease(t, T_LOOK, T_LOOK + 0.2f)), far = k_ease(t, T_LOOK, T_LOOK + 0.25f) * (1 - k_ease(t, 11.3f, 11.45f)), fd = k_ease(t, 11.3f, 11.5f) * (1 - k_ease(t, 11.7f, 11.9f));
    b->look = lr + 0.35f * in + 0.72f * pair + 1.0f * far + 0.9f * fd; b->skull_tilt = 0.10f * bump(t, 2.6f, 0.8f) + 0.13f * in + 0.05f * pair - 0.10f * bump(t, 7.0f, 1.6f) + 0.06f * far + 0.20f * fd; b->skull_dy += 0.8f * in + 0.9f * fd - 0.4f * far; b->lean = 0.03f * in + 0.02f * pair + 0.05f * far + 0.13f * fd;
    /* his empty hands: on his knees; one feels along his ribs: in there */
    float bones_ = 1 - k_ease(t, 3.9f, 4.25f) * (1 - k_ease(t, 7.0f, 7.35f)), tap = 0.9f * fabsf(sinf((t - 4.3f) * 5.2f)) * (t > 4.3f && t < 5.9f); float up = 1.8f * bump(t, L1 - 0.05f, 0.5f);
    hand51(b, 0, lerp(13.2f + 0.6f * sinf(t * 1.3f), 9.2f, bones_), lerp(-22.6f + tap, -11.8f - up, bones_), lerp(0.0f, 1.2f, bones_), 0, 1); hand51(b, 1, 21.8f, -11.8f - up, 1.9f, 0, 1);
    { float wr = k_ease(t, 7.55f, 7.85f) * (1 - k_ease(t, 9.75f, 10.05f)), go = seg(t, 7.85f, 9.25f), wv = (t - 7.85f) * 11; if (wr > 0) { hand51(b, 0, lerp(9.2f, -4.6f + 6.4f * go, wr), lerp(-11.8f, -29.5f + 1.0f * sinf(wv) * (go > 0 && go < 1), wr), lerp(1.2f, -0.75f, wr), 0, 1); b->look = lerp(b->look, -0.8f + 0.5f * go, wr * (1 - k_ease(t, 9.3f, 9.5f))); } }
    if (t >= T_FIND - 0.15f) {                                     /* there they are: he takes them both in one hand, gives one to the other */
        float dn = k_ease(t, T_FIND - 0.12f, T_FIND + 0.10f), back = k_ease(t, T_FIND + 0.16f, T_FIND + 0.38f); int got = t >= T_FIND + 0.13f; hand51(b, 1, lerp(lerp(21.8f, 26.4f, dn), 18.2f, back), lerp(lerp(-11.8f, -12.6f, dn), -21.5f, back) - 1.6f * bump(t, T_FIND + 0.16f, 0.22f), lerp(lerp(1.9f, 2.6f, dn), -2.2f, back), got, 1); float mt = k_ease(t, T_FIND + 0.20f, T_FIND + 0.38f); hand51(b, 0, lerp(9.2f, 12.9f, mt), lerp(-11.8f, -21.5f, mt), lerp(1.2f, -0.9f, mt), t >= T_FIND + 0.40f, 1);
        /* two soft clacks on his collarbone, then up */
        if (t >= T_FIND + 0.40f) {
            float r = k_ease(t, T_FIND + 0.40f, T_C1 - 0.07f), h1 = k_ease(t, T_C1 - 0.07f, T_C1) * (1 - k_ease(t, T_C1 + 0.06f, T_C1 + 0.22f)), h2 = k_ease(t, T_C2 - 0.09f, T_C2) * (1 - k_ease(t, T_C2 + 0.06f, T_C2 + 0.20f));
            ball51(b, 1, lerp(lerp(15.0f, 25.4f, r), 17.6f, h1), lerp(lerp(-26.8f, -33.0f, r), -28.6f, h1), lerp(lerp(-2.2f, -1.2f, r), -2.55f, h1), 1); ball51(b, 0, lerp(lerp(17.0f, 5.6f, r), 13.4f, h2), lerp(lerp(-26.6f, -33.0f, r), -28.6f, h2), lerp(lerp(-0.9f, -1.94f, r), -0.59f, h2), 1); b->clack = bump(t, T_C1, 0.12f) * 0 + 0; b->skull_dy += 0.6f * (h1 + h2); b->look *= 1 - r;
        }
    }
    if (t >= T_HOOK - 0.16f) {                                     /* he plays, and he sings what he plays */
        float u = k_ease(t, T_HOOK - 0.16f, T_HOOK - 0.02f), beat = (t - T_HOOK) / BT, down = k_ease(t, 23.6f, 24.4f); int pn = beat >= 0 ? (int)beat : 0; b->hold[0] = b->hold[1] = 1 - u; if (beat >= 0 && beat < 26) bones_act_ribs(b, beat, 30 * BT, RIBS51); b->jaw = 0.08f + mouth51(t);
        float g = beat - pn, sway = beat < 20 ? sinf(beat * 1.5708f) : 0; b->skull_tilt = 0.09f * sway * seg(beat, 0, 1); b->lean = 0.022f * sway * seg(beat, 0, 1); b->squash = 1 - 0.022f * (beat > 0 && beat < 20) * fz_c01(1 - g * 2.4f); b->skull_dy = 0.7f * (beat > 0 && beat < 20) * fz_c01(1 - g * 2.6f); b->look = beat > 0 ? 0.55f * bump(t, 16.4f, 1.5f) + 0.8f * k_ease(t, 21.9f, 22.2f) : 0;
        if (beat >= 18.2f) {                                       /* pink: both of them, on the top bar; it is the pink one */
            float up = k_ease(t, T_PINK - 0.32f, T_PINK - 0.12f), hit = k_ease(t, T_PINK - 0.08f, T_PINK), off = k_ease(t, T_PINK + 0.05f, T_PINK + 0.42f), o = k_ease(t, T_PINK + 0.20f, T_PINK + 0.7f) * (1 - down); b->ribL = b->ribR = 0; b->hitL = b->hitR = 0; b->hold[0] = b->hold[1] = 0;
            for (int i = 0; i < 2; i++) { float k = i ? 1 : -1, bx = lerp(lerp(BX_ + k * 9.0f, BX_ + k * 3.1f, hit), BX_ + k * 11.0f, off), by = lerp(lerp(-35.5f - 3.5f * up, -27.6f, hit), -33.5f, off); ball51(b, i, bx, by, lerp(lerp(-1.5708f + k * 0.1f, -1.5708f - k * 1.02f, hit), -1.5708f + k * 0.35f, off), up); }
            if (t >= T_PINK) for (int i = 0; i < 6; i++) b->ring[i] = i ? 0 : t < T_PINK + 0.17f ? 1 : t < T_RING ? 0.54f * (1 - 0.9f * seg(t, T_PINK + 0.17f, T_RING)) : 0;
            b->skull_tilt = -0.14f * o; b->lean = -0.03f * o; b->skull_dy = 0.9f * bump(t, T_PINK, 0.22f); b->squash = 1 - 0.03f * bump(t, T_PINK, 0.2f);
        }
    }
    if (t >= 23.6f) { float u = k_ease(t, 23.6f, 24.4f), br = sinf(t * 1.45f); b->hitL = b->hitR = 0; b->ribL = b->ribR = 0; b->jaw = 0.10f; hand51(b, 0, 11.6f, -11.6f - 0.12f * br, 2.96f, 1, u); hand51(b, 1, 19.4f, -11.4f - 0.12f * br, 0.18f, 1, u); b->squash = 1 + 0.010f * br; b->skull_tilt = 0.03f * sinf(t * 0.8f); b->look = 0.8f; b->clack = 0; }
}
/* coming back: something pulls every bone up in its own place; then his legs carry him, before he is quite in charge of them */
static void wakes51(float t, Bones *b) {
    float u = k_back(t, T_RISE, 1.62f, 1.1f); gt_heap(b); b->eyes_out = 1 - seg(t, T_PIN, T_PIN + 0.10f) * (t > T_PIN + 0.13f && t < T_PIN + 0.20f ? 0.35f : 1); b->eye_c = PAL_PAINT(PAINT_HONEY, 2); b->eye_r = wd_z < 3 ? 1.15f : 0.9f; b->possess = 0; b->jaw = 0.22f + 0.95f * k_ease(t, T_JAW, T_JAW + 0.10f) * (1 - seg(t, T_CLICK - 0.03f, T_CLICK)) - 0.2f * (t >= T_CLICK); b->jaw_dx = 0.8f * bump(t, T_JAW + 0.05f, 0.18f); b->clack = bump(t, T_CLICK - 0.02f, 0.20f);
    b->skull_tilt = lerp(0.72f, -0.50f, u) - 0.06f * bump(t, T_CLICK, 0.12f); b->lean = lerp(1.0f, 0.74f, u); b->hip_dy = lerp(8.2f, 6.6f, u); b->squash = lerp(0.90f, 0.97f, u); b->look = lerp(0.3f, 0.6f, u); b->rib_dx = t > T_RISE ? 0.5f * k_spring(t * 30, T_RISE * 30, 1, 2.6f, 0.16f) : 0; b->rib_gap = -0.03f + 0.03f * u;
}
static void draw_wake(float t) { Bones b; wakes51(t, &b); bones_draw(&b); }
static void totters51(float t, Bones *b) {
    float g = seg(t, T_IN, T_SIT) , d = (t - T_IN) / (T_SIT - T_IN), ph = d * 3 * 3.14159f; (void)g; bones_default(b, lerp(-21, BX_, d), Y_STAGE, 1, 0); bones_lod = 1; b->open = 1; b->lean = 0.20f * sinf(ph + 0.6f) + 0.10f; b->skull_tilt = -0.24f * sinf(ph + 0.2f); b->hip_dy = 1.8f + 1.0f * fabsf(cosf(ph)); b->legL = 4.2f * cosf(ph); b->legR = -4.2f * cosf(ph); b->footL = 3.0f * fmaxf(0, -sinf(ph)); b->footR = 3.0f * fmaxf(0, sinf(ph)); b->rib_dx = 0.6f * sinf(ph * 2.3f); b->jaw = 0.30f + 0.25f * sinf(ph * 2); b->look = 0.4f;
    for (int i = 0; i < 2; i++) hand51(b, i, b->x + (i ? 11.0f : -10.0f) + 2 * sinf(ph + i * 2), -36 + 4 * sinf(ph * 1.3f + i * 2.4f), -1.5708f + (i ? 0.5f : -0.5f) + 0.4f * sinf(ph * 1.7f), 0, 1);
}

/* ------------------------------------------------ the two of them: they never let go. They look up when he lands, breathe out, and listen */
static void pair51(float t, float beat) {
    Pose fp, sp; Pet q; float up = k_ease(t, T_DOWN + 0.03f, T_DOWN + 0.13f), done = k_ease(t, 23.6f, 24.2f), eye = up * (1 - done), out = bump(t, T_OUT + 0.06f, 0.62f), sw = beat >= 4 && beat < 20 ? sinf(beat * 1.5708f) * seg(beat, 4, 5.5f) * (1 - seg(beat, 19, 20)) : 0;
    hg_fuzz(&fp, t, 1, 0, 1, 1, HG_OUTX, HG_OUTY); hg_sunny(&sp, t, HG_SX, 1); fp.look_x = lerp(fp.look_x, -0.95f, eye); fp.look_y = lerp(fp.look_y, -0.12f, eye); fp.blink = 1 - eye + bump(t, 4.9f, 0.13f) + bump(t, 8.0f, 0.13f) + bump(t, 12.2f, 0.13f) + bump(t, 17.1f, 0.13f); if (fp.blink > 1) fp.blink = 1; fp.browL = fp.browR = 0.34f + 0.24f * bump(t, T_DOWN, 0.6f); fp.head_tilt += 0.03f * sw; fp.head_dx += 0.5f * sw; fp.sq *= 1 + 0.030f * bump(t, T_OUT - 0.10f, 0.26f) - 0.045f * out; fp.shrugL -= 0.9f * out; fp.shrugR -= 0.9f * out; if (out > 0.05f) { fp.mshape = MO_SMILE; fp.smile = 0.5f; }
    sp.eyes = eye > 0.5f ? EY_DOT : EY_CLOSED; sp.look_x = -0.95f; sp.look_y = -0.18f * eye; sp.blink = eye > 0.5f ? bump(t, 5.6f, 0.13f) + bump(t, 9.2f, 0.13f) + bump(t, 15.8f, 0.13f) : 0; sp.head_dx += 0.6f * sw; sp.head_tilt += 0.03f * sw; sp.sq *= 1 + 0.030f * bump(t, T_OUT - 0.04f, 0.26f) - 0.045f * bump(t, T_OUT + 0.12f, 0.62f);
    memset(&q, 0, sizeof q); rig_pet_rest(&q, 0, 0, 0.66f, t * 30); q.mood = eye > 0.5f && t < T_HOOK ? 0 : 1; q.look_x = -0.9f; q.look_y = -0.1f; q.lean = -0.08f + 0.10f * sw; hg_draw(&fp, &sp, &q, t, 2.35f + 0.08f * sinf(t * 13), hg_lick(t) - 0.35f * bump(t, T_DOWN, 0.5f));
}
/* the others, on the grass beside the steps: they have been holding their breath since nine */
static void others51(float t) {
    static const float X[4] = { 84, 92.5f, 104, 119.5f }; static const int ORDER[4] = { 0, 3, 2, 1 }; if (wd_cx + 122 / wd_z < 76) return; pa_reset();
    for (int o = 0; o < 4; o++) {
        const int i = ORDER[o];
        float a = T_OUT + 0.10f + 0.07f * i, in = bump(t, a - 0.20f, 0.26f), out = seg(t, a, a + 0.24f), ot = bump(t, a, 0.6f); if (i == 3) { Mayor m; mayor_default(&m, X[3], 5, 0.90f, t * 30); m.flip = -1; m.expr = out > 0.5f ? MX_NEUTRAL : MX_WORRY; m.squash = 1 + 0.03f * in - 0.05f * ot; m.look_x = -0.8f; m.armL = m.armR = 0.5f; m.fan = 0.2f; mayor_draw(&m); continue; }
        Skin k = i == 0 ? sk_bloom() : i == 1 ? gn_pip_skin() : sk_nana(); Pose p; ca_pose(&p, X[i], i == 1 ? 6 : 4.4f, -0.42f, -0.9f, i == 1 ? -0.35f : -0.1f); p.sq = 1 + 0.035f * in - 0.06f * ot; p.shrugL = p.shrugR = 1.0f * in - 1.3f * ot; p.browL = p.browR = 0.35f; p.mshape = out > 0.4f ? MO_SMILE : MO_FLAT; p.smile = 0.4f * out; p.armL = 0.5f; p.armR = 0.5f; p.blink = bump(t, a + 0.10f, 0.22f); p.head_pitch = 0.10f * ot;
        if (i == 1) { p.pawL = p.pawR = PW_HOLD; rig_contact(&p, 0, X[1] - 1.7f, -1.4f, 1, 1); rig_contact(&p, 1, X[1] + 1.7f, -1.2f, 1, -1); rig_draw(&k, &p, NULL, t * 30); float x0 = rig_hand_x[0], y0 = rig_hand_y[0], x1 = rig_hand_x[1], y1 = rig_hand_y[1]; sp_flops(rig_body_x + 0.4f, rig_body_y + 1.9f, 0.62f, 0.35f, 0, 0, -1, 0); wd_blob_ol(x0, y0, 1.15f, 1.05f, 0, PAL_WHITE, INK, WB_OUT | WB_SHADE); wd_blob_ol(x1, y1, 1.15f, 1.05f, 0, PAL_WHITE, INK, WB_OUT | WB_SHADE); continue; }
        if (i == 2) { p.pawR = PW_HOLD; rig_contact(&p, 1, X[2] + 1.6f, -9.4f, 1, -1); p.pawL = PW_HOLD; } rig_draw(&k, &p, NULL, t * 30);
    }
}
static void tray51(float t) { ca_tray(); for (int k = 0; k < 2; k++) ca_candle(-7 + k * 7, -18, t, 0, -1); wd_blob_ol(7, -18, 2.05f, 0.70f, 0, PAL_PAINT(PAINT_HONEY, 1), INK, WB_SHADE); }
static void front51(float t) {
    pa_reset(); ca_stage(t); gt_glow(HG_OUTX, -21, 1); if (t >= T_PINK && t < T_RING) { float g = 1 - seg(t, T_PINK, T_RING); nf_halo(BX_, -30, 4 + 6 * g, 12 + 17 * g, PAL_RAMP(RAMP_PASTEL_PINK, 1), 0.75f * g); nf_halo(BX_, -30, 2 + 4 * g, 8 + 10 * g, PAL_RAMP(RAMP_PASTEL_PINK, 2), 0.6f * g); } fz_steps(); float beat = (t - T_HOOK) / BT; Bones b;
    if (t < T_IN) draw_wake(t); else if (t < T_SIT) { totters51(t, &b); bones_draw(&b); }
    tray51(t); if (t < T_FIND + 0.13f) gt_mallets_lie(); if (t >= T_SIT) { seated51(t, &b); if (t >= T_FIND + 0.13f && t < T_FIND + 0.40f) { bones_draw(&b); float a = b.hold_a[1] + 0.40f; wd_tube(bones_hand_x[1], bones_hand_y[1], bones_hand_x[1] + cosf(a) * 6.6f, bones_hand_y[1] + sinf(a) * 6.6f, 0.45f, 0.45f, INK, PAL_PAINT(PAINT_CARAMEL, 0), PAL_PAINT(PAINT_CARAMEL, 1), PAL_PAINT(PAINT_CARAMEL, 2)); wd_blob_ol(bones_hand_x[1] + cosf(a) * 6.6f, bones_hand_y[1] + sinf(a) * 6.6f, 1.7f, 1.7f, 0, PAL_PAINT(PAINT_CHERRY, 1), INK, WB_OUT | WB_SHADE); wd_blob_ol(bones_hand_x[1], bones_hand_y[1], 1.4f, 1.4f, 0, PAL_PAINT(PAINT_BONE, 2), INK, WB_OUT); } else bones_draw(&b); }
    pair51(t, beat); others51(t); pa_reset();
}
SHOT(a_heap, { wd_cam(7.5f, -22.5f, 2.06f); front51(ta); })
SHOT(b_jaw, { wd_cam(-17.0f, lerp(-19.5f, -26.5f, k_ease(ta, T_RISE + 0.02f, 1.42f)), 4.2f); front51(ta); if (ta >= T_CLICK && ta < T_CLICK + 0.3f) tk_text_outline(166, 36 - (int)((ta - T_CLICK) * 24), "click", PAL_WHITE, INK, 1); })
SHOT(c_step, { wd_cam(27.0f, -25.0f, 2.5f); front51(ta); words51(ta); if (ta >= T_DOWN && ta < T_DOWN + 0.1f) tk_post_shake(0, ((int)(ta * 30) & 1) ? 1 : -1); })
SHOT(d_out, { wd_cam(68.0f, -21.0f, 1.9f); front51(ta); })
SHOT(e_with, { wd_cam(24.0f, -26.0f, 3.7f); front51(ta); words51(ta); })
SHOT(f_poem, { wd_cam(33.5f, -22.5f, 2.95f); front51(ta); words51(ta); })
/* ------------------------------------------------ the gate, and what is waiting there */
static void wait51(float t, float *x, float *y) { *x = GT_X - 7.4f; *y = GT_KEY + 0.4f + 0.35f * sinf(t * 2.3f); }
static void at_gate(float cx, float cy, float z, float smudge) {
    static const uint8_t N[3] = { PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_NAVY, 0), PAL_PAINT(PAINT_NAVY, 0) }; tk_vgrad(0, 0, TW, TH, N, 3); wd_cam(cx, cy, z); gt_wall(112, 300, 0, 128, 1); gt_gate(GT_X, 0, 1, smudge); wd_rect(100, 0, 220, 40, PAL_RAMP(RAMP_GRASS, 0), 0); wd_quad(GT_X - 13, 0, GT_X + 13, 0, GT_X + 20, 30, GT_X - 26, 30, PAL_RAMP(RAMP_WOOD, 0), 0);
    for (int i = 0; i < 40; i++) { uint32_t h = tk_hash(i * 53u + 77); float gx = 150 + (h % 1000) * 0.095f; wd_line(gx, 0.6f, gx + (i & 1 ? 0.8f : -0.8f), -1.6f - (h >> 12) % 3, 0.35f, PAL_RAMP(RAMP_GRASS, 1)); }
}
SHOT(g_gate, {
    gt_far(ta, 128, 120, 1.42f, 92); wd_cam(120, 80, 1); gt_board(40, 134, 44, 0.10f, 4); gt_board(150, 142, 38, -0.24f, 4.6f); gt_puff(128 - 7.6f * 1.42f, 120 + (GT_KEY + 0.4f) * 1.42f + 0.5f * sinf(ta * 2.3f), 4.8f, 0.62f + 0.22f * sinf(ta * 2.3f), 0.05f, 1, 1, 0);
})
SHOT(h_count, { wd_cam(20.0f, -23.5f, 3.6f); front51(ta); })
SHOT(i_hook, { wd_cam(18.5f, -27.5f, 4.3f); front51(ta); })
SHOT(j_wall, { wd_cam(34.0f, -23.5f, 2.75f); front51(ta); words51(ta); })
SHOT(k_waits, { at_gate(GT_X - 3, -25.2f, 3.3f, 0); float x; float y; wait51(ta, &x, &y); float b = (ta - T_SONG) / BT; float s = sinf(b * 3.14159f); gt_dust(ta, 12, 60, 0.16f, 1.9f, 4.2f, 3, wait51); gt_puff(x, y - 0.35f * s, 3.3f, 0.62f + 0.16f * s, 0.10f * sinf(b * 1.5708f), 1, 1, 0); words51(ta); })
SHOT(l_pink, { wd_cam(20.5f, -26.5f, 3.9f); front51(ta); words51(ta); })
/* it waits until the note has quite finished. Then it goes in, a little at a time */
static const float T_GOES[5] = { 24.15f, 24.85f, 25.55f, 26.25f, 26.95f };
SHOT(m_home, {
    float left = 1; float go = 0; int done = 0; for (int k = 0; k < 5; k++) { left -= 0.2f * k_ease(ta, T_GOES[k] + 0.06f, T_GOES[k] + 0.46f); float a = (ta - T_GOES[k]) / 0.62f; if (a > 0 && a < 1) go = a; done += ta > T_GOES[k] + 0.50f; }
    at_gate(GT_X - 0.6f, -17.8f, 6.6f, done * 0.2f); float x; float y; wait51(ta, &x, &y); float cm = k_ease(ta, T_RING + 0.12f, 24.05f); float pk = ta < T_RING ? 1 - seg(ta, T_PINK + 1.0f, T_RING) : 0; float sg = 0.62f + 0.20f * sinf(ta * 2.3f);
    if (ta < T_RING + 0.12f) gt_dust(ta, 12, 60, 0.16f, 1.9f, 4.2f, 3, wait51);
    if (cm < 1) { float X = GT_X - (3.3f * 1.12f + 2.2f); gt_puff(lerp(x, X, cm), lerp(y, GT_KEY + 0.9f, cm) - 0.8f * bump(ta, T_RING + 0.12f, 0.45f), 3.3f, sg, 0.05f * (1 - cm) + 0.05f, 1 + 0.06f * bump(ta, T_RING + 0.12f, 0.4f), 1, pk); }
    else if (ta < 27.7f) gt_puff_in(GT_X, GT_KEY + 0.2f, GT_KEY + 0.9f, 3.3f, sg, left, go, 0);
    for (int k = 0; k < 3; k++) { float a = ta - (27.42f + k * 0.13f); if (a > 0 && a < 1.2f) tk_px((int)wd_sx(GT_X + (k - 1) * 1.3f - 0.3f), (int)wd_sy(GT_KEY + 3.2f + 3.6f * a * a), PAL_PAINT(PAINT_BONE, 1)); }      /* three grains that did not stay on the lip */
})
SHOT(n_seven, { at_gate(GT_X, -27.0f, 3.1f, 1); words51(ta); })

/* ------------------------------------------------ the hold: the gate, close; the three on the steps; behind them the town, thawed and breathing. Idle clocks only */
static const float TX[10] = { 104, 119, 135, 150, 167, 183, 198, 211, 225, 238 }, TY[10] = { 98, 95, 98.5f, 95.5f, 98, 95, 98.5f, 95.5f, 98, 96 };
static void town51(float f, Pose *p, void *ctx) {
    const int i = *(const int *)ctx; pose_rest(p, TX[i], TY[i]); p->plant = 1; float g = TX[i] < 150 ? 0.22f : -0.30f; act_focus(p, g, g * 1.6f, 0.35f, 1); p->mshape = i % 3 ? MO_FLAT : MO_SMILE; p->browL = p->browR = 0.25f; p->armL = p->armR = 0.45f; act_idle(p, f + i * 23, 30 + i * 7, 0.9f); p->sq *= 1 + 0.022f * sinf(f * 0.062f + i * 1.7f);
}
SHOT(o_hold, {
    const float t = ta; pa_reset(); wd_cam(-10, -4, 1); dk_fair(24.5f, -999); static const uint8_t G[3] = { PAL_RAMP(RAMP_GRASS, 0), PAL_RAMP(RAMP_GRASS, 0), PAL_PAINT(PAINT_JET, 1) }; tk_vgrad(0, 80, TW, TH - 80, G, 3);
    wd_cam(120, 80, 1); nf_halo(141, 84, 10, 62, PAL_RAMP(RAMP_WOOD, 0), 0.8f); fz_dim(1, 0); { static const uint8_t WHO[10] = { 18, 21, 7, 3, 30, 22, 12, 29, 2, 20 }; for (int q = 0; q < 10; q++) { int i = (q * 2 + 1) % 11; if (i > 9) i = 0; if (q == 5) i = 0; Skin k = sk_citizen(WHO[i]); k.s = 0.74f; rig_shadow = PAL_PAINT(PAINT_JET, 0); rig_play(&k, town51, &i, t * 30, NULL); } } fz_dim(0, 2); pa_reset();
    wd_cam(9.0f, -31.0f, 1.6f); wd_quad(3, -23, 150, -23, 150, -10, -4, -10, PAL_PAINT(PAINT_JET, 2), INK); for (int k = 0; k < 4; k++) wd_line(2.4f - k * 1.7f, -20 + k * 3, 150, -20 + k * 3, 0.3f, PAL_PAINT(PAINT_JET, 0)); wd_rect(-4, -10, 160, 10, PAL_PAINT(PAINT_JET, 1), INK);
    gt_gate_along(1); wd_cam(9.0f, -31.0f, 1.6f); { static uint8_t D[TH][TW]; memcpy(D, tk_fb, sizeof D); gt_glow(HG_OUTX, -13, 1.0f); int y0 = (int)wd_sy(-22); memcpy(tk_fb, D, (size_t)y0 * TW); } fz_steps();
    Bones b; seated51(t, &b); b.look = -0.9f; bones_draw(&b); pair51(t, 99); pa_reset();
})

/* ------------------------------------------------ sound */
static void ring_out(double t, int m, float len, int wave, float v) { static const float L[4] = { 0.28f, 0.52f, 0.76f, 1 }, V[4] = { 0.34f, 0.28f, 0.22f, 0.16f }; for (int k = 0; k < 4; k++) tk_note(t, len * L[k], m, wave, v * V[k]); }
static void swell(double t, float len, int m, float v) { tk_note(t, len, m, TKV_SINE, v * 0.30f); tk_note(t + 0.25, len - 0.45, m, TKV_SINE, v * 0.35f); tk_note(t + 0.55, len - 1.1, m, TKV_TRI, v * 0.35f); }
void tk_music(void) {
    line_at("a4_03_bone_01", L1); line_at("a4_03_bone_02", L2); line_at("a4_03_bone_03", T_SONG); line_at("a4_03_clink_01", T_SEVEN);
    ring_out(T_PIN, 76, 0.5f, TKV_SINE, 0.20f); ring_out(T_PIN + 0.2, 79, 0.6f, TKV_SINE, 0.22f); tk_slide(T_JAW, 0.12, 66, 54, TKV_TRI, 0.14f); tk_note(T_CLICK, 0.03, 88, TKV_SQ50, 0.20f); for (int k = 0; k < 6; k++) { tk_note(T_RISE + 0.03 + k * 0.065, 0.03, 74 + k * 3, TKV_SQ50, 0.17f); tk_note(T_RISE + 0.03 + k * 0.065, 0.04, 62 + k * 3, TKV_TRI, 0.14f); }      /* every bone in its own place */
    for (int k = 0; k < 4; k++) tk_note(T_IN + 0.06 + k * 0.14, 0.04, 60 + (k & 1) * 5, TKV_TRI, 0.30f);
    tk_note(T_DOWN, 0.09, 43, TKV_TRI, 0.24f); tk_note(T_DOWN, 0.05, 50, TKV_NOISE, 0.12f); { static const int C[8] = { 83, 76, 79, 71, 74, 67, 72, 64 }; for (int k = 0; k < 8; k++) tk_note(T_DOWN + 0.02 + k * 0.045 + 0.01 * (k * k % 3), 0.05, C[k], TKV_TRI, 0.17f - 0.014f * k); }      /* a soft clatter */
    babble_line(L1, 0.6f, 57, 0.18f); for (int k = 0; k < 6; k++) tk_slide(T_OUT + 0.08 + k * 0.06, 0.34, 74 - k * 2, 62 - k * 2, TKV_NOISE, 0.12f);                                       /* everybody breathes out */
    babble_line(L2, 1.2f, 53, 0.17f); babble_line(5.25, 1.2f, 53, 0.17f); babble_line(L3, 1.45f, 54, 0.17f); babble_line(8.55, 1.3f, 53, 0.17f);
    /* C, A minor, F, G, very soft; GOODBYE once over the poem. Then the music makes room for him */
    { static const int P[4][3] = { { 48, 55, 64 }, { 45, 52, 60 }, { 41, 53, 57 }, { 43, 50, 59 } }; for (int k = 0; k < 4; k++) for (int j = 0; j < 3; j++) swell(3.9 + k * 1.95, k == 3 ? 1.7f : 2.4f, P[k][j], 0.075f); }
    { static const struct { double t; float l; int m; } G[5] = { { 6.9, 1.3f, 76 }, { 7.9, 0.8f, 74 }, { 8.5, 0.8f, 72 }, { 9.1, 1.2f, 71 }, { 10.2, 1.5f, 69 } }; for (int i = 0; i < 5; i++) ring_out(G[i].t, G[i].m, G[i].l, TKV_SINE, 0.17f); }
    tk_note(T_FIND + 0.12, 0.03, 80, TKV_SQ50, 0.19f); tk_note(T_FIND + 0.40, 0.03, 84, TKV_SQ50, 0.17f); for (int k = 0; k < 2; k++) { double t = k ? T_C2 : T_C1; tk_note(t, 0.035, 86, TKV_SQ50, 0.17f); tk_note(t, 0.06, 74, TKV_TRI, 0.16f); }
    /* the hook on his ribs, one bar: E E G E C' G. The big note is C */
    { static const struct { float b, l; int m; } H[6] = { { 0, 0.5f, 76 }, { 0.5f, 0.5f, 76 }, { 1, 0.5f, 79 }, { 1.5f, 0.5f, 76 }, { 2, 1, 84 }, { 3, 1, 79 } }; for (int i = 0; i < 6; i++) { ring_out(T_HOOK + H[i].b * BT, H[i].m, 0.55f + 0.5f * H[i].l, TKV_SINE, i == 4 ? 0.52f : 0.44f); tk_note(T_HOOK + H[i].b * BT, 0.04, H[i].m + 12, TKV_TRI, 0.10f); } }
    static const int BASS[20] = { 48, 0, 43, 0,  48, 0, 52, 0,  43, 0, 48, 0,  45, 0, 43, 0,  41, 0, 43, 48 }; for (int i = 0; i < 20; i++) if (BASS[i]) tk_note(T_HOOK + i * BT, i == 19 ? 1.6 : 0.5, BASS[i], TKV_TRI, 0.13f);
    for (int i = 0; i <= 16; i++) {                                /* he sings what he plays: an octave down, one syllable to a note; his ribs double it */
        double t = T_SONG + (i < 16 ? SONG[i].b : 14) * BT; float len = (i < 16 ? SONG[i].len : 1) * BT; int m = i < 16 ? SONG[i].m : 83; ring_out(t, m, len + 0.35f, TKV_SINE, 0.36f); if (!lip_ready("a4_03_bone_03")) { tk_note(t, len * 0.86, m - 12, TKV_TRI, 0.20f); tk_note(t, len * 0.5, m, TKV_SQ12, 0.035f); }
    }
    ring_out(T_PINK, 84, T_RING - T_PINK, TKV_SINE, 0.50f); ring_out(T_PINK, 88, 1.9f, TKV_SINE, 0.14f); if (!lip_ready("a4_03_bone_03")) { tk_note(T_PINK, 0.55, 72, TKV_TRI, 0.20f); tk_note(T_PINK, 1.0, 72, TKV_TRI, 0.07f); } swell(T_PINK, 2.3f, 48, 0.10f); swell(T_PINK, 2.2f, 64, 0.07f); swell(T_PINK, 2.2f, 55, 0.07f);
    { static const int Bm[5] = { 55, 57, 60, 57, 52 }; for (int k = 0; k < 5; k++) { double t = T_GOES[k]; tk_slide(t, 0.52, 80, 74, TKV_NOISE, 0.085f); tk_note(t + 0.05, 0.42, Bm[k], TKV_SINE, 0.16f); tk_note(t + 0.10, 0.30, Bm[k], TKV_SINE, 0.13f); tk_note(t + 0.08, 0.36, Bm[k] + 12, TKV_SINE, 0.025f); } }      /* across the top of a bottle */
    babble_line(T_SEVEN, 0.8f, 66, 0.20f);                          /* small, and on time: late = 0 */
}

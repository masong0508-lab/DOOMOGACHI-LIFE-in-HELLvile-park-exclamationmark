/* rigsheet.c - a model sheet of the acting rig (rig.c): the cast, and one jump read frame by frame.
 * Pages (rigsheet --png PAGE FRAME out.png): cast, jump, run, and the motion pages of the mechanics pass:
 *   timing   the same wave three ways: eased on ones (the old way), a snap, a hold-then-pop
 *   overlap  a turn and an arm throw, without and with the overlap inside the body
 *   walk     planted feet on a floor with tick marks; the largest slide is measured and printed
 *   smear    a swipe, an ear whip and a dash, with the smear on (top row) and off (bottom row)
 *   idle     six characters standing: breath, weight shifts, eye darts, blinks; the feet do not move
 *   jump2    a jump, two hops and a heavy landing, frame by frame
 * The red dot under a character is filled on a frame where a new drawing starts (hollow = held). */
#include "act4_common.h"
#include "rig.h"
#include <stdlib.h>
#define SHOTS(X) X(cast, 2.0) X(jump, 2.0) X(run, 2.0) X(timing, 2.0) X(overlap, 2.0) X(walk, 3.0) X(smear, 2.0) X(idle, 4.0) X(jump2, 2.0)
#include "scene_tl.h"
static void stand(float t, Pose *p, void *ctx) { float *xy = ctx; pose_rest(p, xy[0], xy[1]); p->blink = k_blink(t, xy[0]); act_bob(p, t / 10.0f, 1); }
void scene_cast(int f, int n) {
    (void)n; tk_clear(PAL_UI_CREAM); wd_cam(0, -34, 1.45f); rig_shadow = PAL_PAINT(PAINT_BONE, 1);
    Skin sk[9] = { sk_sunny(), sk_pip(), sk_fuzz(), sk_bloom(), sk_nana(), sk_steamy(), sk_hattie(), sk_kevin(), sk_mascotty() };
    for (int i = 0; i < 9; i++) { float xy[2] = { -72 + (i % 5) * 36 + (i >= 5 ? 18 : 0), i >= 5 ? 0 : -44 }; rig_play(&sk[i], stand, xy, f, NULL); }
    for (int i = 0; i < 4; i++) { Skin c = sk_citizen(i + 3); Pose p; pose_rest(&p, -78 + i * 13, 0); p.y = 0; c.s *= 0.6f; p.eyes = i; p.mshape = i + 1; p.mouth = 0.6f; rig_draw(&c, &p, NULL, f); }
    for (int i = 0; i < 3; i++) { Skin c = sk_shade(i); Pose p; pose_rest(&p, 70 + i * 9, -44); c.s *= 0.6f; rig_draw(&c, &p, NULL, f); }
    rig_pet(-90, -44, 1.2f, f, 0, 1, f / 15 % 5, 0.5f);
}
static void jumper(float t, Pose *p, void *ctx) { pose_rest(p, *(float *)ctx, 0); p->eyes = t > 16 && t < 34 ? EY_HAPPY : EY_DOT; p->mshape = MO_OPEN; p->mouth = t > 16 && t < 36 ? 0.8f : 0; act_cheer(p, k_ease(t, 14, 22) - k_ease(t, 34, 42)); act_jump(p, t, 16, 16, 26); }
void scene_jump(int f, int n) {   /* the same jump at 8 moments, left to right: squat, launch, hang, land, settle */
    (void)n; (void)f; tk_clear(PAL_UI_CREAM); wd_cam(0, -30, 1.3f); rig_shadow = PAL_PAINT(PAINT_BONE, 1);
    wd_rect(-100, 0, 200, 40, PAL_PAINT(PAINT_BONE, 2), 0);
    Skin s = sk_sunny(); static const float T[8] = { 6, 13, 18, 24, 30, 33, 36, 44 };
    for (int i = 0; i < 8; i++) { float x = -80 + i * 23; rig_play(&s, jumper, &x, T[i], NULL); }
}
static void runner(float t, Pose *p, void *ctx) { float *c = ctx; pose_rest(p, c[0] + t * 2.4f * c[1], 0); p->turn = c[1]; act_run(p, t / 9.0f, 1); p->eyes = EY_HAPPY; p->mshape = MO_OPEN; p->mouth = 0.6f; }
void scene_run(int f, int n) {
    (void)n; tk_clear(PAL_UI_CREAM); wd_cam(0, -30, 1.3f); rig_shadow = PAL_PAINT(PAINT_BONE, 1);
    wd_rect(-100, 0, 200, 40, PAL_PAINT(PAINT_BONE, 2), 0);
    Skin s[4] = { sk_sunny(), sk_fuzz(), sk_pip(), sk_nana() };
    for (int i = 0; i < 4; i++) { float c[2] = { -150 + i * 30 - (f % 60) * 0.0f, 1 }; rig_play(&s[i], runner, c, f + i * 2, NULL); }
    float c[2] = { 150, -1 }; Skin h = sk_hattie(); rig_play(&h, runner, c, f, NULL);
}
void scene_cast_audio(double a, double b) { (void)a; (void)b; } void scene_jump_audio(double a, double b) { (void)a; (void)b; } void scene_run_audio(double a, double b) { (void)a; (void)b; }

/* ================================================================ the motion pages (mechanics pass) */
#define JET PAL_PAINT(PAINT_JET, 1)
static void label(float x, float y, const char *s) { tk_text((int)(wd_sx(x) - tk_text_w(s, 1) * 0.5f), (int)wd_sy(y), s, JET, 1); }   /* centred on a world point, crisp at any zoom */
static void page(float cy, float z) { tk_clear(PAL_UI_CREAM); wd_cam(0, cy, z); rig_shadow = PAL_PAINT(PAINT_BONE, 1); wd_rect(-200, 0, 400, 80, PAL_PAINT(PAINT_BONE, 2), 0); }
/* filled on the frame a new drawing starts, hollow while a drawing is held */
static void dot(const Skin *k, PoseFn fn, void *ctx, float t, float x, float y) {
    wd_blob_ol(x, y, 1.5f, 1.5f, 0, rig_time(k, fn, ctx, t) == t ? PAL_UI_RED : PAL_WHITE, JET, WB_OUT);
}

/* ---- timing: ctx = { x, way }: 0 eased on ones, no overlap (the rig before this pass); 1 a snap; 2 a hold then a pop */
static void waver(float t, Pose *p, void *ctx) {
    float *c = ctx; int way = (int)c[1]; pose_rest(p, c[0], 0);
    float up = way == 0 ? k_antic(t, 8, 20, 0.25f) - k_ease(t, 40, 52)
             : way == 1 ? k_snap(t, 12, 3, 0.16f) - k_snap(t, 42, 4, 0.1f)
             :            k_pop(t, 4, 11, 0.2f) - k_snap(t, 42, 4, 0.1f);
    p->armR = 0.35f + 1.75f * up; p->elbR = 0.9f * up; p->sq = 1 + 0.05f * up; p->head_tilt = -0.1f * up; p->lean = -0.05f * up;
    p->eyes = up > 0.6f ? EY_HAPPY : EY_DOT; p->mshape = MO_OPEN; p->mouth = 0.6f * (up > 0.6f);
    if (way == 0) { p->step = 1; p->drag = -1; }            /* the old rig: every frame, nothing drags */
    else { p->smear = 1; act_hold(p, t, 16, c[0]); }        /* a key that goes on living */
}
void scene_timing(int f, int n) {
    (void)n; page(-24, 1.9f);
    static const char *NAME[3] = { "EASE ON ONES", "SNAP", "HOLD + POP" };
    Skin s = sk_sunny();
    for (int i = 0; i < 3; i++) { float c[2] = { -42 + i * 42, (float)i }; rig_play(&s, waver, c, f, NULL); dot(&s, waver, c, f, c[0], 7); label(c[0], -62, NAME[i]); }
}
void scene_timing_audio(double a, double b) { (void)a; (void)b; }

/* ---- overlap: ctx = { x, drag }: a look to the other side, then both arms thrown up and dropped */
static void turner(float t, Pose *p, void *ctx) {
    float *c = ctx; pose_rest(p, c[0], 0);
    float tu = k_snap(t, 6, 5, 0.1f) - k_snap(t, 44, 5, 0.1f), th = k_snap(t, 20, 3, 0.14f) - k_snap(t, 34, 3, 0.1f);
    p->turn = -0.7f + 1.4f * tu; p->look_x = p->turn;
    p->armL = p->armR = 0.35f + 2.3f * th; p->elbL = p->elbR = 0.3f * th;
    p->mshape = MO_SMILE; p->step = 1; p->drag = c[1];
}
void scene_overlap(int f, int n) {
    (void)n; page(-24, 2.1f);
    Skin s = sk_sunny(), k = sk_kevin();
    float a[2] = { -42, -1 }, b[2] = { -12, 0 }, c[2] = { 18, -1 }, d[2] = { 46, 0 };
    rig_play(&s, turner, a, f, NULL); rig_play(&s, turner, b, f, NULL); rig_play(&k, turner, c, f, NULL); rig_play(&k, turner, d, f, NULL);
    label(-42, -58, "STIFF"); label(-12, -58, "OVERLAP"); label(18, -58, "STIFF"); label(46, -58, "OVERLAP");
}
void scene_overlap_audio(double a, double b) { (void)a; (void)b; }

/* ---- walk: planted feet. Three walkers on a floor with a tick every 5 units */
#define W_T0 6.0f
#define W_T1 78.0f
#define W_X0 -44.0f
#define W_X1 16.0f
#define W_STEPS 9
static void walker(float t, Pose *p, void *ctx) {          /* from W_X0 to W_X1 in nine steps, feet together at both ends */
    (void)ctx; pose_rest(p, W_X0, -46); p->turn = 0.9f;
    float u = act_walk_to(p, t, W_T0, W_T1, W_X0, W_X1, W_STEPS);
    p->eyes = EY_HAPPY; p->mshape = MO_SMILE; p->look_x = 1; if (u <= 0 || u >= 1) act_idle(p, t, 4, 1);
}
static void strider(float t, Pose *p, void *ctx) {         /* the body is given (it slows down and speeds up); the feet follow the distance */
    (void)ctx; pose_rest(p, 62 - t * 1.25f - 9 * sinf(t * 0.07f), 8); p->turn = -0.9f;
    act_stride(p, p->x, 11.0f, 0); p->mshape = MO_SMILE;
}
static void sprinter(float t, Pose *p, void *ctx) {        /* a run: the same call with run = 1 and a longer stride */
    (void)ctx; pose_rest(p, -100 + t * 3.4f, 8); p->turn = 0.9f; p->smear = 0.6f;
    act_stride(p, p->x, 21.0f, 1); p->eyes = EY_HAPPY; p->mshape = MO_OPEN; p->mouth = 0.6f;
}
static void ticks(float y) { for (int i = -20; i <= 20; i++) wd_rect(i * 5 - 0.25f, y, 0.5f, i % 2 ? 2.0f : 3.5f, PAL_PAINT(PAINT_BONE, 0), 0); }
/* the check: play every frame of a walk and see how far a foot moves between two frames while it is
 * down (its lift 0, the body on the ground). Returns the largest slide in world units */
static float slide_of(const Skin *k, PoseFn fn, int frames, int dump) {
    float worst = 0, px[2] = { 0, 0 }; int was[2] = { 0, 0 };
    for (int f = 0; f < frames; f++) {
        Pose o; rig_play_on(k, fn, NULL, (float)f, &o, 1);
        for (int i = 0; i < 2; i++) {
            int down = (i ? o.footR : o.footL) < 1e-4f && o.lift < 1e-4f;
            if (down && was[i]) worst = fmaxf(worst, fabsf(rig_foot_x[i] - px[i]));
            if (dump && i == 0) fprintf(stderr, "frame %2d  body x %8.3f  left foot x %8.3f  %s\n", f, o.x, rig_foot_x[0], down ? "down" : "up");
            was[i] = down; px[i] = rig_foot_x[i];
        }
    }
    return worst;
}
void scene_walk(int f, int n) {
    Skin s = sk_sunny(), z = sk_fuzz(), h = sk_hattie(); char txt[64];
    tk_clear(PAL_UI_CREAM); wd_cam(0, -34, 1.5f); rig_shadow = 0;
    float w1 = slide_of(&s, walker, n, getenv("RIG_DUMP") != NULL), w2 = slide_of(&z, strider, n, 0), w3 = slide_of(&h, sprinter, n, 0);
    tk_clear(PAL_UI_CREAM); wd_rect(-200, -46, 400, 9, PAL_PAINT(PAINT_BONE, 2), 0); wd_rect(-200, 8, 400, 40, PAL_PAINT(PAINT_BONE, 2), 0);
    ticks(-46); ticks(8);
    for (int k = 0; k < W_STEPS - 1; k++) {                 /* where the walker's feet will land: one mark a step */
        float fx = W_X0 + (W_X1 - W_X0) * (float)(k + 1) / (float)(W_STEPS - 1);
        wd_rect(fx - 1.2f, -41.5f, 2.4f, 1.0f, k & 1 ? PAL_PAINT(PAINT_SKY, 1) : PAL_PAINT(PAINT_ROSE, 1), 0);
    }
    rig_shadow = PAL_PAINT(PAINT_BONE, 1);
    rig_play(&s, walker, NULL, f, NULL); dot(&s, walker, NULL, f, -74, -33);
    rig_play(&z, strider, NULL, f, NULL); rig_play(&h, sprinter, NULL, f, NULL);
    snprintf(txt, sizeof txt, "ACT_WALK_TO: LARGEST SLIDE %.3f", w1); label(0, -34, txt);
    snprintf(txt, sizeof txt, "ACT_STRIDE: WALK %.3f  RUN %.3f", w2, w3); label(0, 13, txt);
}
void scene_walk_audio(double a, double b) { (void)a; (void)b; }

/* ---- smear: ctx = { x, y, smear, what }: 0 a swipe of the arm, 1 a head whip, 2 a dash */
static void smearer(float t, Pose *p, void *ctx) {
    float *c = ctx; int what = (int)c[3]; float tt = fmodf(t, 30); pose_rest(p, c[0], c[1]);
    float go = k_snap(tt, 8, 2, 0.12f) - k_snap(tt, 20, 2, 0.1f);
    if (what == 0) { p->armR = 0.2f + 2.7f * go; p->armL = 0.5f - 0.3f * go; p->lean = -0.08f * go; p->eyes = EY_HAPPY; }
    else if (what == 1) { p->lean = 0.3f * go; p->head_tilt = 0.25f * go; p->eyes = EY_WIDE; }
    else { p->x += 46 * go; p->turn = 0.9f; p->lean = 0.25f * k_pulse(tt, 8, 5) - 0.2f * k_pulse(tt, 20, 5); p->eyes = EY_HAPPY; p->mshape = MO_OPEN; p->mouth = 0.5f; }
    p->step = 1; p->smear = c[2];
}
void scene_smear(int f, int n) {
    (void)n; tk_clear(PAL_UI_CREAM); wd_cam(0, -38, 1.5f); rig_shadow = PAL_PAINT(PAINT_BONE, 1);
    wd_rect(-200, -44, 400, 6, PAL_PAINT(PAINT_BONE, 2), 0); wd_rect(-200, 8, 400, 40, PAL_PAINT(PAINT_BONE, 2), 0);
    Skin s = sk_sunny(), k = sk_fuzz(), b = sk_steamy();
    for (int row = 0; row < 2; row++) {
        float y = row ? 8.0f : -44.0f, sm = row ? 0.0f : 1.0f;
        float a[4] = { -62, y, sm, 0 }, c[4] = { -30, y, sm, 1 }, d[4] = { 0, y, sm, 2 };
        rig_play(&k, smearer, a, f, NULL); rig_play(&s, smearer, c, f, NULL); rig_play(&b, smearer, d, f, NULL);
        label(40, y - 43, row ? "SMEAR OFF" : "SMEAR ON");
    }
}
void scene_smear_audio(double a, double b) { (void)a; (void)b; }

/* ---- idle: one call in a pose function. ctx = { x, seed } */
static void idler(float t, Pose *p, void *ctx) { float *c = ctx; pose_rest(p, c[0], 0); p->mshape = MO_SMILE; act_idle(p, t, c[1], 1); }
void scene_idle(int f, int n) {
    (void)n; page(-24, 1.8f);
    Skin sk[6] = { sk_sunny(), sk_fuzz(), sk_bloom(), sk_nana(), sk_kevin(), sk_hattie() };
    for (int i = 0; i < 6; i++) {
        float c[2] = { -55 + i * 22, (float)(i + 1) }; Pose o;
        rig_play(&sk[i], idler, c, f, &o);
        for (int q = 0; q < 2; q++) wd_rect(rig_foot_x[q] - 0.25f, 3.0f, 0.5f, 2.5f, PAL_UI_RED, 0);     /* where each foot is: these marks must not move */
        dot(&sk[i], idler, c, f, c[0], 9);
    }
    label(0, -64, "ACT_IDLE, SIX SEEDS");
}
void scene_idle_audio(double a, double b) { (void)a; (void)b; }

/* ---- jump2: ctx = { x, what }: 0 the jump, 1 two hops, 2 a jump with a heavy landing */
static void leaper(float t, Pose *p, void *ctx) {
    float *c = ctx; int what = (int)c[1]; pose_rest(p, c[0], 0); p->smear = 0.7f; p->mshape = MO_OPEN;
    if (what == 0) { act_jump(p, t, 14, 16, 26); p->eyes = t > 14 && t < 31 ? EY_HAPPY : EY_DOT; p->mouth = t > 14 && t < 32 ? 0.8f : 0; }
    else if (what == 1) { act_hop(p, t, 8, 8, 7); act_hop(p, t, 26, 8, 9); p->eyes = EY_HAPPY; p->mouth = 0.4f; }
    else { act_jump(p, t, 12, 14, 20); act_land_heavy(p, t, 26, 1); p->eyes = t >= 26 && t < 34 ? EY_SQUINT : EY_DOT; p->mouth = t >= 26 && t < 40 ? 0 : 0.5f; p->mshape = t >= 26 && t < 40 ? MO_WOBBLE : MO_OPEN; }
}
void scene_jump2(int f, int n) {
    (void)n; page(-30, 1.7f);
    Skin s = sk_sunny(), k = sk_fuzz(), b = sk_nana();
    float a[2] = { -44, 0 }, c[2] = { 0, 1 }, d[2] = { 44, 2 };
    rig_play(&s, leaper, a, f, NULL); dot(&s, leaper, a, f, a[0], 8); rig_play(&k, leaper, c, f, NULL); dot(&k, leaper, c, f, c[0], 8); rig_play(&b, leaper, d, f, NULL); dot(&b, leaper, d, f, d[0], 8);
    label(-44, -76, "JUMP"); label(0, -76, "HOP, HOP"); label(44, -76, "HEAVY LANDING");
}
void scene_jump2_audio(double a, double b) { (void)a; (void)b; }
void tk_music(void) {}

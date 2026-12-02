/* rigsheet.c - a model sheet of the acting rig (rig.c): the cast, and one jump read frame by frame.
 * Pages (rigsheet --png PAGE FRAME out.png): cast, jump, run, and the motion pages of the mechanics pass:
 *   timing   the same wave three ways: eased on ones (the old way), a snap, a hold-then-pop
 *   overlap  a turn and an arm throw, without and with the overlap inside the body
 *   walk     planted feet on a floor with tick marks; the largest slide is measured and printed
 *   smear    a swipe, an ear whip and a dash, with the smear on (top row) and off (bottom row)
 *   idle     six characters standing: breath, weight shifts, eye darts, blinks; the feet do not move
 *   jump2    a jump, two hops and a heavy landing, frame by frame
 * The red dot under a character is filled on a frame where a new drawing starts (hollow = held).
 * and the drawing pages of the appeal pass (a new page of six every 20 frames):
 *   faces    frames 0.. eyes (lids, pupils, one brow), 20.. tears, anger, pout, 40.. the six spoken shapes,
 *            60.. the same face at three sizes (what each level of detail adds) and three materials
 *   paws     frames 0.. the mitten and the point, 20.. the spread and the fist, 40.. the hold round a stick, soles with pads
 *   pet      the six moods; below: a hop with the loose shell cap, a walk, the chomp, the horns popping in
 *   rim      a night page: the cast with a rim light from the right and from the left
 * and the fix pass (what the sceptics found, drawn at the sizes where it went wrong):
 *   fixes    frames 0..29: Mr. Flops held (front), held with the far arm (turned left), tucked (opt-in); 30..59: Steamy's
 *            towel at 2.0 and 2.5 px a unit, Fuzz's hem in a run; 60..89: a bead eye at lod 1 and lod 2, Kevin blinking
 *            (only the third eye shuts), MO_OPEN barely open, open, and open with a smile */
#include "act4_common.h"
#include "rig.h"
#include <stdlib.h>
#define SHOTS(X) X(cast, 2.0) X(jump, 2.0) X(run, 2.0) X(timing, 2.0) X(overlap, 2.0) X(walk, 3.0) X(smear, 2.0) X(idle, 4.0) X(jump2, 2.0) X(faces, 2.7) X(paws, 2.0) X(pet, 3.0) X(rim, 1.0) X(fixes, 3.0)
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

/* ================================================================ the drawing pages (appeal pass) */
/* one face of a page: a head and shoulders at (x, y) with a label under it */
typedef struct { Skin k; Pose p; const char *name; } Face;
static Face face(Skin k, const char *name) { Face f; f.k = k; pose_rest(&f.p, 0, 0); f.p.mshape = MO_SMILE; f.name = name; return f; }
static void faces_draw(Face *F, int n, float f) {
    for (int i = 0; i < n; i++) {
        float x = -20.5f + (i % 3) * 20.5f, y = i < 3 ? 2.5f : 23.0f;
        F[i].p.x = x; F[i].p.y = y + 21.5f * F[i].k.s;
        if (F[i].k.kind == SK_MASCOT) rig_lod = 2;         /* [fix] she is locked to lod 1 by her skin: the page shows her full detail */
        rig_draw(&F[i].k, &F[i].p, NULL, f);
        rig_lod = -1;
    }
    for (int i = 0; i < n; i++) {                           /* the names last, each on a strip of paper under its face */
        float x = -20.5f + (i % 3) * 20.5f, y = i < 3 ? 12.2f : 32.6f; int w = tk_text_w(F[i].name, 1);
        tk_rect((int)(wd_sx(x) - w * 0.5f) - 2, (int)wd_sy(y) - 1, w + 4, 10, PAL_UI_CREAM);
        label(x, y, F[i].name);
    }
}
void scene_faces(int f, int n) {
    (void)n; tk_clear(PAL_UI_CREAM); wd_cam(0, 14.3f, 3.9f); rig_shadow = 0;
    int pg = (f / 20) % 4; float u = (f % 20) / 19.0f, sw = sinf(f * 0.33f);
    Skin su = sk_sunny(), fz = sk_fuzz(); Face F[6];
    if (pg == 0) {            /* eyes */
        F[0] = face(su, "SLEEPY: LID 0.42"); F[0].p.lid = 0.42f; F[0].p.mshape = MO_FLAT;
        F[1] = face(su, "SUSPICIOUS"); F[1].p.lid = 0.5f; F[1].p.lidlo = 0.2f; F[1].p.look_x = sw; F[1].p.mshape = MO_FLAT; F[1].p.browL = -0.6f; F[1].p.browR = 0.5f; F[1].p.eyes = EY_WIDE;
        F[2] = face(su, "SMUG"); F[2].p.eyes = EY_SMUG; F[2].p.smile = 0.9f; F[2].p.browR = 0.7f; F[2].p.head_tilt = 0.1f;
        F[3] = face(fz, "SHOCK: PUPIL -1"); F[3].p.eyes = EY_SHOCK; F[3].p.brow = 1; F[3].p.mshape = MO_O; F[3].p.mouth = 0.8f; F[3].p.look_x = sw; F[3].p.look_y = 0.3f * sw;
        F[4] = face(fz, "DELIGHT: PUPIL +1"); F[4].p.eyes = EY_SPARKLE; F[4].p.pupil = 1; F[4].p.mshape = MO_OPEN; F[4].p.mouth = 0.8f; F[4].p.smile = 0.6f; F[4].p.blush = 1;
        F[5] = face(fz, "ONE BROW UP"); F[5].p.browR = 1.0f; F[5].p.browL = -0.3f; F[5].p.lid = 0.22f; F[5].p.mshape = MO_FLAT; F[5].p.smile = -0.3f; F[5].p.look_x = 0.6f;
    } else if (pg == 1) {     /* tears, anger, a pout */
        F[0] = face(su, "WELLING UP"); act_cry(&F[0].p, 0.3f + 0.35f * u);
        F[1] = face(su, "TEARS FALL"); act_cry(&F[1].p, 1);
        F[2] = face(su, "POUT"); F[2].p.mshape = MO_POUT; F[2].p.scowl = 0.5f; F[2].p.lid = 0.2f; F[2].p.look_x = -0.7f; F[2].p.blush = 0.8f;
        F[3] = face(fz, "SCOWL 1 + GRIMACE"); F[3].p.scowl = 1; F[3].p.mshape = MO_GRIN; F[3].p.smile = -1; F[3].p.mouth = 0.4f;
        F[4] = face(fz, "MO_WOBBLE"); F[4].p.mshape = MO_WOBBLE; F[4].p.scowl = -0.8f; F[4].p.tears = 0.3f;
        F[5] = face(fz, "A LID CLOSING"); F[5].p.lid = u; F[5].p.lidlo = 0.15f * u; F[5].p.smile = 0.5f;
    } else if (pg == 2) {     /* the six shapes of act_say, opening and closing */
        static const char *NM[6] = { "SAY_CLOSED", "SAY_SMALL", "SAY_WIDE", "SAY_ROUND", "SAY_EE", "SAY_F" };
        for (int i = 0; i < 6; i++) { F[i] = face(i < 3 ? su : fz, NM[i]); act_say(&F[i].p, i, 0.35f + 0.65f * fabsf(sw)); }
    } else {                  /* one face at three sizes; three materials */
        Skin a = su, b = su; a.s = 0.36f; b.s = 0.6f;
        F[0] = face(a, "1.4 PX: LOD 0"); F[1] = face(b, "2.3 PX: LOD 1"); F[2] = face(su, "3.5 PX: LOD 2");
        for (int i = 0; i < 3; i++) { F[i].p.mshape = MO_OPEN; F[i].p.mouth = 0.7f; F[i].p.brow = 0.5f; F[i].p.lid = 0.25f; }
        F[3] = face(sk_nana(), "KNIT, WOOL"); F[3].p.eyes = EY_HAPPY; F[3].p.mshape = MO_GRIN;
        F[4] = face(sk_mascotty(), "PLASTIC LOD 2"); F[5] = face(sk_hattie(), "PLUSH, PATCHED"); F[5].p.mshape = MO_OPEN; F[5].p.mouth = 0.5f;
    }
    faces_draw(F, 6, (float)f);
}
void scene_faces_audio(double a, double b) { (void)a; (void)b; }

void scene_paws(int f, int n) {
    (void)n; tk_clear(PAL_UI_CREAM); wd_cam(0, -13.5f, 3.9f); rig_shadow = PAL_PAINT(PAINT_BONE, 1);
    wd_rect(-200, 0, 400, 40, PAL_PAINT(PAINT_BONE, 2), 0);
    int pg = (f / 20) % 3; float sw = sinf(f * 0.33f);
    static const char *NM[3][2] = { { "PW_MITT", "PW_POINT" }, { "PW_SPREAD", "PW_FIST" }, { "PW_HOLD + RIG_GRIP", "SOLES" } };
    for (int i = 0; i < 2; i++) {
        int w = pg * 2 + i; Skin k = w == 0 || w == 3 ? sk_fuzz() : w == 2 || w == 5 ? sk_kevin() : sk_sunny();
        Pose p; pose_rest(&p, -15.0f + i * 30.0f, 0); Pose *q = &p;
        if (w == 0) { q->armR = 2.2f + 0.2f * sw; q->elbR = 0.5f; q->armL = 1.3f; q->elbL = -0.5f; }
        if (w == 1) { q->pawR = PW_POINT; q->armR = 1.75f; q->elbR = 0.15f; q->pawL = PW_POINT; q->armL = 2.7f; q->elbL = 0.2f; q->turn = 0.3f; q->look_x = 1; q->mshape = MO_OPEN; q->mouth = 0.5f; }
        if (w == 2) { q->pawL = q->pawR = PW_SPREAD; q->armL = q->armR = 2.0f; q->elbL = q->elbR = 0.5f; q->eyes = EY_SHOCK; q->brow = 1; q->mshape = MO_O; q->mouth = 0.9f; q->sq = 1.05f; }
        if (w == 3) { q->pawL = q->pawR = PW_FIST; q->armR = 2.4f; q->elbR = 1.0f; q->armL = 1.0f; q->elbL = -1.2f; q->scowl = 0.8f; q->mshape = MO_GRIN; q->smile = 0.4f; }
        if (w == 4) { q->pawR = PW_HOLD; q->gripR = 1.4f; q->armR = 1.5f; q->elbR = 0.9f; q->eyes = EY_HAPPY; q->mshape = MO_SMILE; }
        if (w == 5) { q->kneel = 0.3f; q->soleL = q->soleR = 1; q->footL = q->footR = 1.2f; q->lift = -1.2f; q->armL = q->armR = 0.9f; q->eyes = EY_CLOSED; q->mshape = MO_CAT; }
        rig_draw(&k, q, NULL, (float)f);
        if (w == 4) {                 /* a lollipop in the paw: the stick first, then the fingers close over it */
            float a = -1.35f, hx = rig_hand_x[1], hy = rig_hand_y[1];
            wd_line(hx - cosf(a) * 3.2f, hy - sinf(a) * 3.2f, hx + cosf(a) * 8.5f, hy + sinf(a) * 8.5f, 1.2f, PAL_WHITE);
            wd_blob_ol(hx + cosf(a) * 10.5f, hy + sinf(a) * 10.5f, 3.4f, 3.4f, 0, PAL_PAINT(PAINT_BUBBLEGUM, 1), JET, WB_OUT | WB_SHADE);
            rig_grip(1, a, 0);        /* [fix] 0 = the width the pose gave (q->gripR, design units) */
        }
        label(q->x, 5, NM[pg][i]);
    }
}
void scene_paws_audio(double a, double b) { (void)a; (void)b; }

/* ---- the pet. hopper: ctx = x. A pet pose function for rig_pet_play: the loose cap follows by itself */
static void hopper(float t, Pet *p, void *ctx) {
    float tt = fmodf(t, 45), up = tt >= 8 && tt < 22 ? (tt - 8) / 14 : -1;
    rig_pet_rest(p, *(float *)ctx, 0, 1.6f, t); p->mood = 1;
    p->sq = tt >= 3 && tt < 8 ? 1 - 0.22f * (tt - 3) / 5 : 1;
    if (up >= 0) { p->y -= 11 * 4 * up * (1 - up); p->sq = 1 + 0.2f * fabsf(1 - 2 * up); }
    if (tt >= 22) p->sq = 1 - 0.28f * expf(-(tt - 22) * 0.45f) * cosf((tt - 22) * 0.8f);
}
void scene_pet(int f, int n) {
    (void)n; tk_clear(PAL_UI_CREAM); wd_cam(0, -14, 3.0f); rig_shadow = PAL_PAINT(PAINT_BONE, 1);
    wd_rect(-200, -24, 400, 3, PAL_PAINT(PAINT_BONE, 2), 0); wd_rect(-200, 0, 400, 40, PAL_PAINT(PAINT_BONE, 2), 0);
    static const char *MOOD[6] = { "CALM", "HAPPY", "BEEP", "GLARE", "CHOMP", "ASLEEP" };
    for (int i = 0; i < 6; i++) {
        Pet p; rig_pet_rest(&p, -32.5f + i * 13, -24, 1.3f, (float)f); p.mood = i; p.look_x = i == 3 ? 0.5f : 0;
        if (i == 2) p.mouth = (f % 10) < 5;                       /* beep, beep */
        if (i == 4) p.mouth = k_snap(fmodf((float)f, 30), 4, 3, 0.15f) - k_ease(fmodf((float)f, 30), 20, 26);
        rig_pet_draw(&p);
    }
    float hx = -30; rig_pet_play(hopper, &hx, (float)f, NULL);
    Pet w; rig_pet_rest(&w, -10, 0, 1.6f, (float)f); w.walk = f / 12.0f; w.mood = 1; w.look_x = 1; rig_pet_draw(&w);
    Pet h; rig_pet_rest(&h, 10, 0, 1.6f, (float)f); h.mood = 3; h.horn = k_back(fmodf((float)f, 40), 8, 15, 2.6f); h.sq = 1 - 0.12f * k_pulse(fmodf((float)f, 40), 8, 6); rig_pet_draw(&h);
    rig_pet(30, 0, 1.6f, (float)f, -0.5f, 1 - 0.1f * k_pulse(fmodf((float)f, 30), 0, 6), 2, 0.5f);
    for (int i = 0; i < 6; i++) label(-32.5f + i * 13, -22.5f, MOOD[i]);       /* [fix] the labels last: the hop no longer covers CALM */
    label(hx, 2, "PET_PLAY"); label(w.x, 2, "WALK"); label(h.x, 2, "HORNS"); label(30, 2, "OLD CALL");
}
void scene_pet_audio(double a, double b) { (void)a; (void)b; }

/* ---- rim light: a colour and a side on the skin. Off (0) for every skin until a shot sets it */
void scene_rim(int f, int n) {
    (void)n; tk_clear(PAL_PAINT(PAINT_NAVY, 0)); wd_cam(0, -15, 3.0f); rig_shadow = 0;
    wd_rect(-200, 0, 400, 40, PAL_PAINT(PAINT_NAVY, 1), 0);
    Skin k[4] = { sk_fuzz(), sk_sunny(), sk_kevin(), sk_nana() };
    for (int i = 0; i < 4; i++) {
        Pose p; pose_rest(&p, -30 + i * 20, 0); p.mshape = MO_FLAT; p.look_x = i < 2 ? 0.8f : -0.8f;
        if (i == 0) p.brow = -0.7f;
        if (i != 1) { k[i].rim = i == 3 ? PAL_PAINT(PAINT_HELLFIRE, 2) : PAL_PAINT(PAINT_LAVENDER, 2); k[i].rim_side = i < 2 ? 1 : -1; }
        rig_draw(&k[i], &p, NULL, (float)f);
    }
    tk_text(4, 4, "RIM: RIGHT, OFF, LEFT, LEFT (RED)", PAL_WHITE, 1);
}
void scene_rim_audio(double a, double b) { (void)a; (void)b; }

/* ================================================================ the fix pass: each repaired item at the size where it went wrong (the API notes are in rig.h) */
/* Pip in her hug pose, Mr. Flops in the left paw. ctx = { x, y, turn } */
static void fx_pip(float t, Pose *p, void *ctx) {
    float *c = ctx; pose_rest(p, c[0], c[1]); p->turn = c[2];
    p->armL = 1.3f; p->elbL = -1.5f; p->armR = 1.2f; p->elbR = -1.6f; p->eyes = EY_CLOSED; p->mshape = MO_SMILE; p->blush = 1;
    p->head_tilt = -0.12f; p->sq = 1 - 0.05f * k_pulse(fmodf(t, 20), 2, 8);
}
static void fx_frog(float t, Pose *p, void *ctx) { float *c = ctx; pose_rest(p, c[0], c[1]); p->eyes = c[2] > 0 ? EY_HAPPY : EY_DOT; p->mshape = MO_OPEN; p->mouth = 0.5f; act_bob(p, t / 10.0f, 1); }
static void fx_run(float t, Pose *p, void *ctx) { float *c = ctx; pose_rest(p, c[0], c[1]); p->turn = 0.9f; act_run(p, t / 9.0f, 1); p->eyes = EY_HAPPY; p->mshape = MO_OPEN; p->mouth = 0.5f; }
void scene_fixes(int f, int n) {
    (void)n; int pg = (f / 30) % 3;
    if (pg == 0) {                     /* Mr. Flops: held in the left paw, held by the far arm, tucked (opt-in) */
        tk_clear(PAL_UI_CREAM); wd_cam(0, -24, 2.6f); rig_shadow = PAL_PAINT(PAINT_BONE, 1); wd_rect(-200, 0, 400, 40, PAL_PAINT(PAINT_BONE, 2), 0);
        Skin pip = sk_pip(), tuck = sk_pip(); pip.s = tuck.s = 0.95f; tuck.extras |= RX_FLOPS_TUCK;
        float a[3] = { -28, 0, 0 }, b[3] = { 0, 0, -0.7f }, c[3] = { 28, 0, 0 };
        rig_play(&pip, fx_pip, a, (float)f, NULL); rig_play(&pip, fx_pip, b, (float)f, NULL); rig_play(&tuck, fx_pip, c, (float)f, NULL);
        label(-28, 2, "HELD"); label(0, 2, "TURNED LEFT"); label(28, 2, "TUCK OPT-IN");
    } else if (pg == 1) {              /* Steamy's towel at 2.0 and 2.5 px a design unit; Fuzz's hem in a run */
        tk_clear(PAL_UI_CREAM); wd_cam(0, -20, 2.4f); rig_shadow = PAL_PAINT(PAINT_BONE, 1); wd_rect(-200, 8, 400, 40, PAL_PAINT(PAINT_BONE, 2), 0);
        Skin fr0 = sk_steamy(), fr1 = sk_steamy(), fz = sk_fuzz(); fr0.s = 2.0f / 2.4f; fr1.s = 2.5f / 2.4f; fz.s = 1.0f;
        float d[3] = { -32, 8, 1 }, e[3] = { -2, 8, 0 }, g[2] = { 30, 8 };
        rig_play(&fr0, fx_frog, d, (float)f, NULL); rig_play(&fr1, fx_frog, e, (float)f, NULL); rig_play(&fz, fx_run, g, (float)f, NULL);
        label(-32, 10, "2.0 PX"); label(-2, 10, "2.5 PX"); label(30, 10, "HEM, RUN");
    } else {                           /* mouths and eyes: MO_OPEN neutral unless smiling; bead eyes; Kevin's blink */
        tk_clear(PAL_UI_CREAM); wd_cam(0, 14.3f, 3.9f); rig_shadow = 0;
        Skin fz = sk_fuzz(), s1 = sk_sunny(), s2 = sk_sunny(), kv = sk_kevin(); fz.s = s1.s = 0.6f;    /* 2.3 px a unit: lod 1 */
        Face F[6];
        F[0] = face(s1, "BEAD LOD 1"); F[0].p.mshape = MO_FLAT;
        F[1] = face(s2, "BEAD LOD 2"); F[1].p.mshape = MO_FLAT;
        F[2] = face(kv, "KEVIN BLINKS"); F[2].p.blink = (f % 10) < 4; F[2].p.mshape = MO_CAT;
        F[3] = face(fz, "OPEN 0.1"); F[3].p.mshape = MO_OPEN; F[3].p.mouth = 0.1f;
        F[4] = face(fz, "OPEN 0.6"); F[4].p.mshape = MO_OPEN; F[4].p.mouth = 0.6f;
        F[5] = face(fz, "OPEN+SMILE"); F[5].p.mshape = MO_OPEN; F[5].p.mouth = 0.6f; F[5].p.smile = 0.6f;
        faces_draw(F, 6, (float)f);
    }
}
void scene_fixes_audio(double a, double b) { (void)a; (void)b; }
void tk_music(void) {}

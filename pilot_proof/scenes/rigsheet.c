/* rigsheet.c - a model sheet of the acting rig (rig.c): the cast, and one jump read frame by frame */
#include "act4_common.h"
#include "rig.h"
#define SHOTS(X) X(cast, 2.0) X(jump, 2.0) X(run, 2.0)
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
void tk_music(void) {}

/* rigsheet2.c - the model sheet of the two characters that are not on the plush rig: Mayor Giggs (mayor.c)
 * and Bonejangles (cast.c). Pages (rigsheet2 --png PAGE FRAME out.png):
 *   faces    the Mayor's ten faces at three zooms; the page changes every 30 frames: wide, medium, close a, close b
 *   play     one pose function twice: keyed only (left) and through mayor_play (right): a hop, a dash, a head snap
 *   walk     the strut and the hurry on a floor with tick marks; the largest foot slide is measured and printed
 *   turn     a turn through the front view and back
 *   hands    the near hand on a roller, the far hand on a balloon string, an umbrella, a clipboard in both hands
 *   extras   the grin, the guilty glance with the sweat bead, the wings that stop dead
 *   bones    Bonejangles: the rib cycle on the beat; a dash, a hard stop and its clack; a jump and its rattle
 *   bwalk    his walk; and the possessed variant, held on sixes with a twitch on ones
 *   detail   both at three zooms: what a close-up adds
 */
#include "fair_common.h"
#include "mayor.h"
#include <stdio.h>
#define SHOTS(X) X(faces, 4.0) X(play, 3.4) X(walk, 4.0) X(turn, 2.4) X(hands, 3.0) X(extras, 3.4) X(bones, 3.4) X(bwalk, 4.0) X(detail, 1.0)
#include "scene_tl.h"
#define PI 3.14159265f
#define JET PAL_PAINT(PAINT_JET, 1)

static float c01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static float e_ease(float t, float a, float b) { float u = c01((t - a) / (b - a)); return u * u * (3 - 2 * u); }
static float e_out(float t, float a, float b) { float v = 1 - c01((t - a) / (b - a)); return 1 - v * v * v; }
static float e_back(float t, float a, float b, float over) { float v = c01((t - a) / (b - a)) - 1; return 1 + (over + 1) * v * v * v + over * v * v; }
static float e_pulse(float t, float a, float len) { float u = (t - a) / len; return (u <= 0 || u >= 1) ? 0 : sinf(u * PI); }
/* the camera that puts the world point (wx, wy) on the screen pixel (sx, sy) at zoom z */
static void cam_put(float wx, float wy, float sx, float sy, float z) { wd_cam(wx - (sx - TW * 0.5f) / z, wy - (sy - TH * 0.5f) / z, z); }
static void label(float x, float y, const char *s) { tk_text((int)(wd_sx(x) - tk_text_w(s, 1) * 0.5f), (int)wd_sy(y), s, JET, 1); }
static void slabel(int sx, int sy, const char *s) { tk_text(sx - tk_text_w(s, 1) / 2, sy, s, JET, 1); }
static void floor_at(float y) {
    wd_rect(-400, y, 800, 60, PAL_PAINT(PAINT_BONE, 2), 0);
    for (int i = -60; i <= 60; i++) wd_rect(i * 5 - 0.25f, y, 0.5f, i % 2 ? 2.0f : 3.5f, PAL_PAINT(PAINT_BONE, 0), 0);
}
static void cross(float x, float y) { wd_line(x - 1.5f, y, x + 1.5f, y, 0.4f, PAL_UI_RED); wd_line(x, y - 1.5f, x, y + 1.5f, 0.4f, PAL_UI_RED); }
/* a cell of a model sheet: what is drawn between cell_begin and cell_end stays inside the rectangle */
static uint8_t cell_save[TH][TW];
static void cell_begin(void) { memcpy(cell_save, tk_fb, sizeof cell_save); }
static void cell_end(int x, int y, int w, int h) {
    for (int yy = 0; yy < TH; yy++) for (int xx = 0; xx < TW; xx++)
        if (xx < x || xx >= x + w || yy < y || yy >= y + h) tk_fb[yy][xx] = cell_save[yy][xx];
}
#define NO_AUDIO(name) void scene_##name##_audio(double a, double b) { (void)a; (void)b; }

/* ================================================================ faces */
static const char *FACE[MX_COUNT] = { "NEUTRAL", "HAPPY", "SHOCK", "SMUG", "SQUINT", "WORRY", "ANGRY", "GRIN", "GUILTY", "BLANK", "FIXED" };
static void face(Mayor *m, int i, float t) {
    mayor_default(m, 0, 0, 1.0f, t); m->blink = 0; m->flutter = 0.2f; m->expr = i;
    if (i == MX_HAPPY) m->mouth = 0.5f;
    if (i == MX_SHOCK) { m->eye_pop = 0.8f; m->mouth = 0.6f; m->brow_up = 1; m->fan = 1; }
    if (i == MX_SMUG) { m->look_x = 0.5f; m->head_tilt = 0.08f; }
    if (i == MX_WORRY) { m->look_x = -0.4f; m->brow_up = 0.5f; }
    if (i == MX_ANGRY) { m->mouth = 0.3f; m->fan = 0.8f; }
    if (i == MX_GRIN) { m->mouth = 0.8f; m->brow_up = 0.4f; m->fan = 0.7f; }
    if (i == MX_GUILTY) m->sweat = 1;
}
void scene_faces(int f, int n) {
    (void)n; tk_clear(PAL_UI_CREAM);
    int page = f / 30; Mayor m;
    if (page == 0) {                                    /* wide: the whole figure, as small as he is in a town shot */
        for (int i = 0; i < MX_COUNT; i++) { int sx = 26 + (i % 5) * 47, sy = 72 + (i / 5) * 78; cam_put(0, 0, sx, sy, 1.0f); face(&m, i, f); mayor_draw(&m); slabel(sx, sy + 1, FACE[i]); }
    } else if (page == 1) {                             /* medium: the bust */
        for (int i = 0; i < MX_COUNT; i++) { int sx = 24 + (i % 5) * 48, sy = 44 + (i / 5) * 80; cam_put(0, -36, sx, sy, 2.1f); face(&m, i, f);
            cell_begin(); mayor_draw(&m); cell_end(sx - 24, sy - 44, 48, 72); slabel(sx, sy + 28, FACE[i]); }
    } else {                                            /* close: the face fills a third of the frame */
        int i0 = page == 2 ? 0 : 6;
        for (int k = 0; k < 6; k++) {
            int i = i0 + k, sx = 40 + (k % 3) * 80, sy = 40 + (k / 3) * 80; if (i >= MX_COUNT + 2) break;
            cam_put(0, -36, sx, sy, 4.3f); face(&m, i < MX_COUNT ? i : MX_NEUTRAL, f);
            if (i == MX_COUNT) m.blink = 1;             /* two more: a blink, and a half lid */
            if (i == MX_COUNT + 1) m.blink = 0.5f;
            cell_begin(); mayor_draw(&m); cell_end(sx - 40, sy - 40, 80, 71);
            slabel(sx, sy + 31, i < MX_COUNT ? FACE[i] : i == MX_COUNT ? "BLINK" : "HALF LID");
        }
    }
}
NO_AUDIO(faces)

/* ================================================================ play: keyed only against mayor_play */
static void demo(float t, Mayor *m, void *ctx) {
    float x0 = *(float *)ctx;
    float tt = t < 0 ? 0 : t;
    mayor_default(m, x0, 0, 1.0f, t); m->flutter = 0.15f; m->blink = 0; m->expr = MX_NEUTRAL;
    /* a hop: squat 8-14, in the air 14-26, down at 26 */
    float air = c01((tt - 14) / 12.0f);
    m->squash = 1 - 0.2f * e_pulse(tt, 7, 8) + 0.12f * e_pulse(tt, 14, 12) - 0.18f * (tt >= 26 ? expf(-(tt - 26) * 0.5f) * cosf((tt - 26) * 0.9f) : 0);
    if (tt >= 14 && tt < 26) m->y -= 15 * 4 * air * (1 - air);
    /* a dash: 12 units in 5 frames, and a dead stop at 45 */
    m->x += 14 * e_out(tt, 40, 45); m->lean = 0.14f * e_pulse(tt, 38, 8);
    /* a look over the shoulder, snapped in two frames at 62; back at 80 */
    float lk = c01((tt - 62) / 2.0f) - c01((tt - 80) / 2.0f);
    m->look_x = 0.5f - 1.4f * lk; m->head_tilt = 0.06f - 0.2f * lk;
    m->expr = tt >= 14 && tt < 34 ? MX_HAPPY : lk > 0.5f ? MX_SQUINT : MX_NEUTRAL;
    m->armR = 0.4f + 1.9f * e_back(tt, 12, 17, 2) - 1.9f * e_ease(tt, 27, 33); m->armL = 0.35f + 1.6f * e_back(tt, 12, 17, 2) - 1.6f * e_ease(tt, 27, 33);
    m->fan = 0.25f + 0.6f * e_pulse(tt, 12, 20);
}
void scene_play(int f, int n) {
    (void)n; tk_clear(PAL_UI_CREAM); wd_cam(0, -34, 1.75f); floor_at(0);
    float xa = -42, xb = 22; Mayor m;
    demo(f, &m, &xa); mayor_draw(&m);
    mayor_play(demo, &xb, f, NULL);
    label(-36, -86, "KEYED ONLY"); label(28, -86, "MAYOR_PLAY");
}
NO_AUDIO(play)

/* ================================================================ walk: planted feet */
#define WK_T0 6.0f
#define WK_T1 84.0f
static void strutter(float t, Mayor *m, void *ctx) {    /* 76.5 units = nine strides, at an even pace, feet together at both ends */
    (void)ctx; mayor_default(m, -72, -46, 1.0f, t); m->flutter = 0.15f; m->expr = MX_SMUG; m->blink = 0; m->fan = 0.5f;
    float total = mayor_stride(m, 0) * 9, d = total * c01((t - WK_T0) / (WK_T1 - WK_T0));
    m->armL = 0.2f;
    mayor_act_walk(m, d, total);
    if (t > WK_T1 + 4) { m->expr = MX_HAPPY; m->mouth = 0.4f; }
}
static void hurrier(float t, Mayor *m, void *ctx) {     /* the other way, late: he never stops (total = 0), the pace eases in */
    (void)ctx; mayor_default(m, 100, 18, 1.0f, t); m->flip = -1; m->flutter = 0.2f; m->expr = MX_WORRY; m->blink = 0; m->sweat = 1;
    float tt = t < 4 ? 0 : t - 4, d = 1.25f * (tt - 6 * (1 - expf(-tt / 6.0f)));
    m->mouth = 0.4f;
    mayor_act_hurry(m, d, 0);
}
/* the check: play every frame and see how far a planted foot moves between two frames. World units */
static float slide_of(MayorFn fn, int frames) {
    float worst = 0, px[2] = { 0, 0 }; int was[2] = { 0, 0 };
    for (int f = 0; f < frames; f++) {
        Mayor o; mayor_play(fn, NULL, (float)f, &o);
        for (int i = 0; i < 2; i++) {
            int down = (i ? o.footR : o.footL) < 1e-4f;
            if (down && was[i]) worst = fmaxf(worst, fabsf(mayor_foot_x[i] - px[i]));
            was[i] = down; px[i] = mayor_foot_x[i];
        }
    }
    return worst;
}
void scene_walk(int f, int n) {
    char txt[64];
    tk_clear(PAL_UI_CREAM); wd_cam(0, -50, 1.1f);
    float w1 = slide_of(strutter, n), w2 = slide_of(hurrier, n);
    tk_clear(PAL_UI_CREAM);
    for (int r = 0; r < 2; r++) {
        float y = r ? 18.0f : -46.0f;
        wd_rect(-400, y, 800, 9, PAL_PAINT(PAINT_BONE, 2), 0);
        for (int i = -60; i <= 60; i++) wd_rect(i * 5 - 0.25f, y, 0.5f, i % 2 ? 2.0f : 3.5f, PAL_PAINT(PAINT_BONE, 0), 0);
    }
    for (int k = 1; k <= 9; k++) wd_rect(-72 + k * 8.5f - 1.2f, -41.0f, 2.4f, 1.0f, k & 1 ? PAL_PAINT(PAINT_SKY, 1) : PAL_PAINT(PAINT_ROSE, 1), 0);   /* where his feet will land */
    Mayor o;
    mayor_play(strutter, NULL, f, &o);
    /* the bird's head, on a ruler: the red mark is the head, the blue one the body. The red one stands still, then jumps */
    wd_rect(-100, -117, 200, 0.5f, PAL_PAINT(PAINT_BONE, 0), 0);
    for (int i = -20; i <= 20; i++) wd_rect(i * 5 - 0.25f, -117, 0.5f, 1.5f, PAL_PAINT(PAINT_BONE, 0), 0);
    wd_rect(mayor_head_x - 0.6f, -121, 1.2f, 4, PAL_UI_RED, 0); wd_rect(o.x - 0.6f, -116.5f, 1.2f, 3, PAL_PAINT(PAINT_SKY, 0), 0);
    mayor_play(hurrier, NULL, f, NULL);
    snprintf(txt, sizeof txt, "WALK: LARGEST SLIDE %.3f", w1); tk_text(2, (int)wd_sy(-36), txt, JET, 1);
    snprintf(txt, sizeof txt, "HURRY: LARGEST SLIDE %.3f", w2); tk_text(2, (int)wd_sy(-28), txt, JET, 1);
    if (f == 0) fprintf(stderr, "largest slide of a planted foot, world units: walk %.4f  hurry %.4f\n", w1, w2);
}
NO_AUDIO(walk)

/* ================================================================ turn */
static void turner(float t, Mayor *m, void *ctx) {
    float x0 = *(float *)ctx;
    mayor_default(m, x0, 0, 1.0f, t); m->flutter = 0.15f; m->blink = 0; m->expr = MX_NEUTRAL; m->armR = 1.2f; m->armL = 0.3f; m->fan = 0.4f;
    m->squash = 1 - 0.07f * e_pulse(t, 6, 6);                           /* a dip before he goes */
    if (t < 40) mayor_act_turn(m, (t - 10) / 8.0f, -1);                 /* to the left, 8 frames */
    else { m->flip = -1; mayor_act_turn(m, (t - 46) / 8.0f, 1); }       /* and back */
    if (t >= 18 && t < 40) { m->expr = MX_SQUINT; m->look_x = 0.6f; }
}
void scene_turn(int f, int n) {
    (void)n; tk_clear(PAL_UI_CREAM); wd_cam(0, -34, 1.9f); floor_at(0);
    float x = 0; mayor_play(turner, &x, f, NULL);
    label(0, -80, "MAYOR_ACT_TURN");
}
NO_AUDIO(turn)

/* ================================================================ hands */
static void bobber(Mayor *m, float x, float t) { mayor_default(m, x, 0, 0.8f, t); m->flutter = 0.1f; m->blink = 0; mayor_act_bob(m, t / 12.0f, 1.2f); }
static void h_roller(float t, Mayor *m, void *ctx) { (void)ctx; bobber(m, -70, t); m->expr = MX_HAPPY; m->lean = 0.05f * sinf(t * 0.2f); }
static void h_string(float t, Mayor *m, void *ctx) { (void)ctx; bobber(m, -22, t); m->expr = MX_SMUG; m->armR = 0.3f; }
static void h_brolly(float t, Mayor *m, void *ctx) { (void)ctx; bobber(m, 22, t); m->expr = MX_HAPPY; m->squash *= 1 - 0.1f * e_pulse(fmodf(t, 30), 0, 10); }
static void h_board(float t, Mayor *m, void *ctx) { (void)ctx; bobber(m, 72, t); m->expr = MX_WORRY; m->look_x = 0.7f * sinf(t * 0.15f); m->flip = -1; }
void scene_hands(int f, int n) {
    (void)n; tk_clear(PAL_UI_CREAM); wd_cam(0, -30, 1.25f); floor_at(0);
    float t = f, hx, hy; Mayor m;
    /* 1: the roller. Its head runs up and down a post; the near hand holds the end of the handle and goes where that goes */
    float rx = -50 + 9 * sinf(t * 0.21f), ry = -40 + 12 * sinf(t * 0.13f);
    wd_rect(-44, -60, 3, 44, PAL_PAINT(PAINT_ROSE, 2), PAL_PAINT(PAINT_ROSE, 1));
    mayor_solve(h_roller, NULL, t, &m); mayor_near_hand(&m, rx - 9, ry + 6, &hx, &hy); mayor_draw(&m);
    wd_tube(mayor_hand_x[1], mayor_hand_y[1], rx, ry, 0.8f, 0.6f, JET, PAL_PAINT(PAINT_HONEY, 0), PAL_PAINT(PAINT_HONEY, 1), PAL_PAINT(PAINT_HONEY, 2));
    wd_rect(rx - 1.5f, ry - 4, 3, 8, PAL_PAINT(PAINT_BUBBLEGUM, 1), PAL_PAINT(PAINT_ROSE, 0)); cross(rx - 9, ry + 6);
    /* 2: a balloon on a string in the FAR hand: the balloon drifts, the hand goes with the end of the string */
    float bx = -36 + 4 * sinf(t * 0.11f), by = -66 + 2 * sinf(t * 0.17f), sx = bx + 1.5f * sinf(t * 0.11f - 0.8f), sy = by + 32;
    mayor_solve(h_string, NULL, t, &m); mayor_far_hand(&m, sx, sy, &hx, &hy);
    wd_line(bx, by + 6, hx, hy, 0.4f, JET); wd_blob_ol(bx, by, 5.5f, 6.5f, 0, PAL_PAINT(PAINT_CHERRY, 1), JET, WB_OUT | WB_SHADE);
    mayor_draw(&m); cross(sx, sy);
    /* 3: the umbrella: the hand is a fixed point in the world, the body bounces under it */
    mayor_solve(h_brolly, NULL, t, &m); mayor_near_hand(&m, 32, -26, &hx, &hy); mayor_draw(&m);
    wd_line(hx, hy + 2, hx, hy - 30, 0.8f, PAL_PAINT(PAINT_CHOCOLATE, 1));
    wd_blob_ol(hx, hy - 30, 17, 6, 0, PAL_PAINT(PAINT_BUBBLEGUM, 1), JET, WB_OUT | WB_SHADE); wd_rect(hx - 17, hy - 30, 34, 7, PAL_UI_CREAM, 0); cross(32, -26);
    /* 4: the clipboard, held against the chest: a hand at each edge, the board drawn over the fingers */
    mayor_solve(h_board, NULL, t, &m);
    float cx = 67 + 0.6f * sinf(t * 0.3f), cy = -17;
    mayor_far_hand(&m, cx + 5.5f, cy + 1, NULL, NULL); mayor_near_hand(&m, cx - 5.5f, cy + 2, NULL, NULL); mayor_draw(&m);
    wd_rect(cx - 5, cy - 6, 10, 12, PAL_UI_CREAM, PAL_PAINT(PAINT_CARAMEL, 0)); wd_rect(cx - 2, cy - 7, 4, 2, PAL_GRAY, JET);
    for (int k = 0; k < 3; k++) wd_line(cx - 3, cy - 2 + k * 2.5f, cx + 3, cy - 2 + k * 2.5f, 0.3f, PAL_GRAY);
    label(-70, 5, "ROLLER"); label(-22, 5, "STRING, FAR"); label(22, 5, "UMBRELLA"); label(72, 5, "BOARD");
}
NO_AUDIO(hands)

/* ================================================================ extras: the grin, the guilty glance, the dead stop */
static void x_grin(float t, Mayor *m, void *ctx) {
    (void)ctx; mayor_default(m, -66, 0, 1.0f, t); m->blink = 0; m->flutter = 0.3f;
    float g = e_back(t, 8, 13, 2.5f) - e_ease(t, 70, 78);
    m->expr = g > 0.3f ? MX_GRIN : MX_NEUTRAL; m->mouth = 0.55f + 0.4f * fabsf(sinf(t * 0.5f)) * g; m->squash = 1 - 0.08f * e_pulse(t, 4, 6) + 0.05f * g;
    m->fan = 0.25f + 0.7f * g; m->armR = 0.4f + 2.0f * g; m->armL = 0.35f + 1.8f * g; m->brow_up = g;
}
static void x_guilt(float t, Mayor *m, void *ctx) {
    (void)ctx; mayor_default(m, 0, 0, 1.0f, t); m->blink = 0; m->flutter = 0.1f; m->fan = 0.1f;
    int caught = t >= 20;
    m->expr = caught ? MX_GUILTY : MX_HAPPY; m->sweat = caught ? c01((t - 24) / 6.0f) : 0;
    m->armR = caught ? 0.12f : 1.5f + 0.5f * sinf(t * 0.8f); m->armL = caught ? 0.1f : 0.35f;      /* the wave stops; the wings go to his sides */
    m->squash = 1 - 0.07f * e_pulse(t, 20, 5) - 0.03f * caught; m->head_dy = 1.0f * caught; m->head_tilt = -0.05f * caught; m->fan = caught ? 0.0f : 0.5f;
    m->mouth = caught ? 0 : 0.5f;
    if (t >= 56 && t < 62) { m->look_x = 0.9f; m->look_y = 0; }        /* he checks: are they still looking? */
}
static void x_freeze(float t, Mayor *m, void *ctx) {
    (void)ctx; mayor_default(m, 62, 0, 1.0f, t); m->blink = 0; m->flutter = 1; m->expr = MX_HAPPY; m->mouth = 0.5f; m->fan = 0.8f;
    m->armR = 1.7f + 0.8f * sinf(t * 0.9f); m->armL = 1.5f + 0.8f * cosf(t * 0.9f); m->squash = 1 + 0.04f * sinf(t * 0.9f);
    float fz = (t >= 30 && t < 76) ? 1.0f : 0;
    if (fz > 0) { m->armR = 2.1f; m->armL = 2.3f; m->squash = 1.03f; m->expr = MX_BLANK; m->mouth = 0.15f; mayor_act_freeze(m, 1); m->armL = 1.85f; m->armR = 1.15f; }
}
void scene_extras(int f, int n) {
    (void)n; tk_clear(PAL_UI_CREAM); wd_cam(0, -36, 1.4f); floor_at(0);
    mayor_play(x_grin, NULL, f, NULL); mayor_play(x_guilt, NULL, f, NULL); mayor_play(x_freeze, NULL, f, NULL);
    label(-66, -90, "MX_GRIN"); label(0, -90, "MX_GUILTY + SWEAT"); label(62, -90, "ACT_FREEZE");
}
NO_AUDIO(extras)

/* ================================================================ Bonejangles */
static void b_player(float t, Bones *b, void *ctx) {    /* the rib cycle: a bar of eight half-beats, 10 frames a beat */
    (void)ctx; bones_default(b, -44, 0, 1.0f, t);
    float beat = t / 10.0f;
    bones_act_ribs(b, beat, 10, "1.35.2x.");
    bones_act_bob(b, beat, 1);
    b->jaw = 0.3f + 0.3f * fabsf(sinf(beat * PI));
}
static void b_mover(float t, Bones *b, void *ctx) {     /* in from the right, a dead stop at 18 (the clack); a jump at 50, down at 62 */
    (void)ctx; float tt = t < 0 ? 0 : t;
    bones_default(b, 74 - 44 * c01((tt - 12) / 6.0f), 0, 1.0f, t);
    b->hitL = b->hitR = 0.25f; b->lean = -0.16f * e_pulse(tt, 10, 9);
    float air = c01((tt - 50) / 12.0f);
    if (tt >= 50 && tt < 62) b->y -= 14 * 4 * air * (1 - air);
    b->hip_dy = 2.2f * e_pulse(tt, 43, 8);
    b->squash = 1 + 0.08f * e_pulse(tt, 50, 12);
}
void scene_bones(int f, int n) {
    (void)n; tk_clear(PAL_UI_CREAM); wd_cam(0, -30, 1.55f); floor_at(0);
    bones_play(b_player, NULL, f, NULL);
    bones_play(b_mover, NULL, f, NULL);
    if (bones_clack_age >= 0 && bones_clack_age < 12) tk_text_outline((int)wd_sx(bones_jaw_x + 9), (int)(wd_sy(bones_jaw_y - 4) - bones_clack_age * 0.5f), "CLACK", PAL_WHITE, JET, 1);
    label(-44, -76, "BONES_ACT_RIBS 1.35.2x."); label(34, -76, "BONES_PLAY");
}
NO_AUDIO(bones)

static void b_walker(float t, Bones *b, void *ctx) {    /* eight strides at an even pace, then he stands */
    (void)ctx; bones_default(b, -78, -50, 1.0f, t);
    float total = bones_stride(b) * 8, d = total * c01((t - 6) / 72.0f);
    b->hitL = b->hitR = 0.3f; b->jaw = 0.2f;
    bones_act_walk(b, d, total);
}
static void b_held(float t, Bones *b, void *ctx) {      /* a slow sway and a raised arm: the possessed variant holds each drawing */
    float x0 = *(float *)ctx;
    bones_default(b, x0, 20, 1.0f, t); b->possess = 1;
    b->lean = 0.14f * sinf(t * 0.07f); b->hitL = 0.3f + 0.3f * sinf(t * 0.05f); b->hitR = 0.15f; b->look = sinf(t * 0.045f); b->jaw = 0.25f;
}
static float bslide_of(BonesFn fn, int frames) {
    float worst = 0, px[2] = { 0, 0 }; int was[2] = { 0, 0 };
    for (int f = 0; f < frames; f++) {
        Bones o; bones_solve(fn, NULL, (float)f, &o);
        float dir = o.flip >= 0 ? 1.0f : -1.0f;
        for (int i = 0; i < 2; i++) {
            int down = (i ? o.footR : o.footL) < 1e-4f; float fx = o.x + ((i ? 3.5f : -3.5f) + (i ? o.legR : o.legL) * dir) * o.s;
            if (down && was[i]) worst = fmaxf(worst, fabsf(fx - px[i]));
            was[i] = down; px[i] = fx;
        }
    }
    return worst;
}
void scene_bwalk(int f, int n) {
    char txt[64];
    tk_clear(PAL_UI_CREAM); wd_cam(0, -46, 1.15f);
    for (int r = 0; r < 2; r++) {
        float y = r ? 20.0f : -50.0f;
        wd_rect(-400, y, 800, 9, PAL_PAINT(PAINT_BONE, 2), 0);
        for (int i = -60; i <= 60; i++) wd_rect(i * 5 - 0.25f, y, 0.5f, i % 2 ? 2.0f : 3.5f, PAL_PAINT(PAINT_BONE, 0), 0);
    }
    bones_play(b_walker, NULL, f, NULL);
    float xa = -40, xb = 40;
    bones_play(b_held, &xa, f, NULL); bones_play_held(b_held, &xb, f, 6, NULL);
    snprintf(txt, sizeof txt, "BONES_ACT_WALK: LARGEST SLIDE %.3f", bslide_of(b_walker, n)); tk_text(2, (int)wd_sy(-40), txt, JET, 1);
    tk_text(2, (int)wd_sy(31), "LEFT: ON ONES   RIGHT: HELD ON SIXES + TWITCH", JET, 1);
}
NO_AUDIO(bwalk)

/* ================================================================ detail by zoom */
void scene_detail(int f, int n) {
    (void)n; tk_clear(PAL_UI_CREAM);
    static const float Z[3] = { 1.0f, 2.2f, 4.4f };
    static const int SX[3] = { 22, 70, 172 };
    Mayor m; Bones b;
    for (int i = 0; i < 3; i++) {
        int x0 = i == 2 ? 106 : SX[i] - 30 - 9 * i, w = i == 2 ? 134 : 60 + 18 * i;
        cell_begin();
        cam_put(0, i == 2 ? -36 : i == 1 ? -30 : 0, SX[i], i == 2 ? 42 : i == 1 ? 42 : 74, Z[i]);
        mayor_default(&m, 0, 0, 1.0f, f); m.blink = 0; m.flutter = 0.1f; m.expr = MX_SMUG; m.look_x = 0.4f; m.armR = 1.1f; mayor_draw(&m);
        cell_end(x0, 0, w, 80);
        cell_begin();
        cam_put(0, i == 2 ? -38 : i == 1 ? -30 : 0, SX[i], i == 2 ? 124 : i == 1 ? 118 : 154, Z[i]);
        bones_default(&b, 0, 0, 1.0f, f); b.hitL = 0.3f; b.hitR = 0.2f; b.jaw = 0.4f; b.open = 1; bones_draw(&b);
        cell_end(x0, 80, w, 80);
    }
    tk_text(2, 2, "X1.0", JET, 1); tk_text(48, 2, "X2.2", JET, 1); tk_text(108, 2, "X4.4: THE CLOSE-UP DETAIL IS ON", JET, 1);
}
NO_AUDIO(detail)
void tk_music(void) {}

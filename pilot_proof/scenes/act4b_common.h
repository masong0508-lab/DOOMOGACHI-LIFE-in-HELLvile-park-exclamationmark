/* act4b_common.h - the bandstand of Act Four on the acting rig (SC49, SC50).
 * The town is frozen: a frozen character is its pose function at one fixed time, with no springs.
 * Geography: the boards are screen left, the fair's ground and the Wall screen right. */
#include "act2_common.h"
#include "rig.h"
#include <stdio.h>
#define PI 3.14159265f
static float c01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
/* where everyone stands when the freeze begins */
#define X_BONES (-40.0f)
#define X_FUZZ  (-4.0f)
#define Y_STAGE (-8.0f)
#define X_BLOOM 27.0f
#define X_NANA  44.0f
#define X_SUNNY 68.0f
#define X_MAYOR 96.0f
#define Y_GROUND 20.0f
static float bead4 = 0;                      /* the last flame: 0 a blue bead .. 1 warm gold */
static void stage4(float ta, float poss) {
    glow_on = poss; glow_pulse = 0.5f + 0.5f * sinf(ta * 9); dark_stage(ta, 0, 0, 0);
    for (int i = 0; i < 3; i++) wd_rect(-13 + i * 6, -16, 2, 6, PAL_PAINT(PAINT_BONE, 2), INK);
    float s = lerp(0.6f, 1.7f, bead4) * (1 + 0.08f * sinf(ta * 17));
    wd_blob(-1 + 6, -17 - s, 0.8f * s, s, 0, bead4 > 0.5f ? PAL_PAINT(PAINT_LEMON, 2) : PAL_PAINT(PAINT_SKY, 1), WB_OUT);
    Bones bj; bones_default(&bj, X_BONES, -10, 1.0f, ta * 30); bj.possess = poss; bj.hitL = bj.hitR = 0.1f;
    if (poss > 0.5f) { bj.squash = 1 + 0.02f * ((int)(ta * 30) & 1); bj.look = 0.3f * sinf(ta * 23); } else { bj.jaw = 0.3f * (1 - poss); }
    bones_draw(&bj);
}
static void fuzz4(float t, Pose *p, void *ctx) {             /* kneeling, the sheet half raised; ctx = { holds sheet, thaw time (s) or <0 } */
    float *c = ctx; pose_rest(p, X_FUZZ, Y_STAGE); p->kneel = 1; p->turn = 0.5f;
    float gone = c[0] > 0 ? 0 : 1, th = c[1] >= 0 && t / 30 >= c[1] ? 1 : 0, spring = c[2] > 0 ? k_spring(t, c[2], 0.5f, 0.7f, 0.12f) : 0;
    p->armR = 1.45f - 0.35f * gone + spring; p->elbR = 0.3f; p->armL = 1.1f; p->elbL = -0.9f;
    p->mshape = MO_O; p->mouth = th ? 0 : 0.7f; p->eyes = EY_DOT; p->look_x = 0.4f; p->brow = 0.4f;
    if (th) { float a = t - c[1] * 30; p->sq = 1 + k_spring(a, 0, 0.08f, 0.9f, 0.14f); p->look_y = 0.7f * k_ease(a, 14, 24); p->head_tilt = 0.12f * k_ease(a, 14, 24); p->mshape = MO_FLAT; p->blink = a > 30 && a < 34; p->armR = 1.1f + 0.2f * k_spring(a, 0, 1, 0.8f, 0.1f); }
}
static void bloom4(float t, Pose *p, void *ctx) {
    float *c = ctx; pose_rest(p, X_BLOOM, -4); p->turn = -0.5f; p->armL = 1.2f; p->elbL = -0.6f; p->eyes = EY_WIDE; p->look_x = -1; p->mshape = MO_FLAT;
    if (c[0] >= 0 && t / 30 >= c[0]) { float a = t - c[0] * 30; p->sq = 1 + k_spring(a, 0, 0.08f, 0.9f, 0.14f); p->eyes = EY_DOT; p->armL = 0.5f + 0.7f * (1 - k_ease(a, 0, 12)); p->blink = a > 20 && a < 23; act_bob(p, a / 30.0f, 0.4f); }
}
static void nana4(float t, Pose *p, void *ctx) {
    float *c = ctx; pose_rest(p, X_NANA, Y_GROUND); p->turn = -0.4f; p->armL = 1.3f; p->armR = 1.3f; p->elbL = p->elbR = -1.2f;      /* paws clasped */
    p->mshape = MO_O; p->mouth = 0.35f; p->look_x = c[1]; p->eyes = EY_DOT; p->brow = 0.5f;
    if (c[0] >= 0 && t / 30 >= c[0]) { float a = t - c[0] * 30; p->sq = 1 + k_spring(a, 0, 0.08f, 0.9f, 0.14f); p->mshape = MO_SMILE; p->mouth = 0; p->eyes = a > 16 ? EY_CLOSED : EY_DOT; p->armL = p->armR = 1.3f - 0.5f * k_ease(a, 6, 18); p->look_x = -1; }
}
static void mayor4(float ta, float look_up, float thaw_s) {
    Mayor m; mayor_default(&m, X_MAYOR, Y_GROUND, 0.9f, thaw_s >= 0 && ta >= thaw_s ? ta * 30 : 0);
    m.flutter = 0; m.fan = 0.05f; m.flip = -1; m.expr = MX_WORRY; m.look_y = -look_up; m.look_x = 0.2f; m.head_tilt = -0.1f * look_up; m.armR = 0.9f;
    if (thaw_s >= 0 && ta >= thaw_s) { float a = (ta - thaw_s) * 30; m.squash = 1 + k_spring(a, 0, 0.08f, 0.9f, 0.14f); m.wattle = k_spring(a, 0, 0.5f, 0.55f, 0.11f); m.look_y = 0.6f; m.expr = MX_NEUTRAL; m.flutter = 0.3f * k_ease(a, 10, 40); }
    mayor_draw(&m);
}
/* the sheet from the tin: MIDSUMMER MINGLE, WHO'S BRINGING WHAT? */
static void sheet4(float ax, float ay, float bx, float by, float h, int read) {
    float nx = -(by - ay), ny = bx - ax, L = sqrtf(nx * nx + ny * ny); if (L < 0.01f) L = 1; nx = nx / L * h; ny = ny / L * h;
    wd_quad(ax, ay, bx, by, bx + nx, by + ny, ax + nx, ay + ny, PAL_UI_CREAM, PAL_PAINT(PAINT_CARAMEL, 0));
    int n = read ? 5 : 4;
    for (int i = 0; i < n; i++) { float u = (i + 1.0f) / (n + 1); wd_line(ax + nx * u + (bx - ax) * 0.12f, ay + ny * u + (by - ay) * 0.12f, ax + nx * u + (bx - ax) * (i == n - 1 ? 0.6f : 0.86f), ay + ny * u + (by - ay) * (i == n - 1 ? 0.6f : 0.86f), 0.35f, i == n - 1 && read ? PAL_UI_RED : PAL_PAINT(PAINT_NAVY, 1)); }
}

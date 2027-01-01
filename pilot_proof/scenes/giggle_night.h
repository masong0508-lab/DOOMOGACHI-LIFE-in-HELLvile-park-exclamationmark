/* giggle_night.h - THE WHOLE GIGGLE AT THE BANDSTAND: 20:00 (SC25) and 21:00 (SC26). Two pictures.
 * One: the stage of stand_set.h, with a microphone at its edge and the town's heads in front of us.
 * Two: the other way round, from the stage: everybody's face, and over them one string of lanterns that goes
 * away to the teacups. At its far end, pink and very small, hangs Sunny's "1".
 * Nothing here has a memory: a frame can be drawn alone. t is in seconds. */
#ifndef PILOT_GIGGLE_NIGHT_H
#define PILOT_GIGGLE_NIGHT_H
#include "night_set.h"
#include "mayor.h"

/* ================================================================ one: the stage */
#define GN_MX (-22.0f)                   /* the Mayor, behind the curb */
#define GN_MY ST_FLOOR
#define GN_SX 9.0f                       /* Sunny, below it */
#define GN_SY 13.0f
#define GN_MIC (-33.0f)                  /* the foot of the microphone; its head leans to his beak */
#define GN_HX (GN_MIC + 3.4f)
#define GN_HY (-39.6f)

/* a silver ball on a candy stick. jolt: something has just hit it */
static inline void gn_mic(float jolt) {
    const float hx = GN_HX + 1.0f * jolt, hy = GN_HY + 0.25f * fabsf(jolt), nx = hx - 1.0f, ny = hy + 3.0f; const uint8_t w = PAL_WHITE, r = PAL_PAINT(PAINT_ROSE, 1);
    wd_line(GN_MIC, ST_FLOOR, nx, ny, 1.9f, FS_INK); wd_line(GN_MIC, ST_FLOOR, nx, ny, 1.2f, w);
    for (int k = 0; k < 8; k++) { float u = (k + 0.3f) / 8, v = (k + 0.75f) / 8; wd_line(lerp(GN_MIC, nx, u), lerp(ST_FLOOR, ny, u), lerp(GN_MIC, nx, v), lerp(ST_FLOOR, ny, v), 1.2f, r); }
    wd_blob_ol(nx + 0.2f, ny - 0.3f, 1.5f, 1.2f, 0.3f, PAL_GRAY, FS_INK, WB_OUT | WB_SHADE);
    wd_blob_ol(hx, hy, 2.5f, 2.6f, 0, PAL_GRAY_L, FS_INK, WB_OUT | WB_SHADE);
    if (wd_z > 2.6f) { for (int k = -1; k <= 1; k++) { wd_line(hx - 1.9f, hy + k * 1.05f - 0.25f, hx + 1.9f, hy + k * 1.05f + 0.25f, 0.01f, PAL_GRAY); wd_line(hx + k * 1.05f - 0.2f, hy - 2.0f, hx + k * 1.05f + 0.2f, hy + 1.8f, 0.01f, PAL_GRAY); } }
    wd_line(hx - 2.3f, hy + 1.2f, hx + 2.3f, hy + 1.35f, 0.7f, PAL_PAINT(PAINT_BUBBLEGUM, 1)); wd_blob(hx - 0.9f, hy - 1.1f, 0.55f, 0.55f, 0, w, 0);
}
/* the town, from behind. up = the paws go up one after the other; laugh = everybody shakes a little */
static inline void gn_crowd(float t, float y, float s, float x0, float x1, int n, int seed, float up, float laugh, float look, float skip) {
    for (int i = 0; i < n; i++) {
        int id = i + seed; float k = 0.92f + 0.05f * ((id * 3) % 4), x = x0 + (x1 - x0) * (i + 0.5f) / n + ((id * 7) % 5 - 2) * 0.8f * s; if (fabsf(x - skip) < 11 * s) continue;
        float ha = wd_clamp01(laugh * 1.5f - 0.08f * ((id * 3) % 7));
        st_head(t, x + 0.4f * s * ha * sinf(t * 19 + id * 2), y + (((id * 5) % 4) * 1.3f - 1.7f * ha * fabsf(sinf(t * 12.5f + id * 1.3f))) * s, s * k, id, wd_clamp01(up * 1.6f - 0.09f * ((id * 3) % 7)), look, ST_NIGHT);
    }
}
/* one light, or two: inside an ellipse (screen pixels) the picture stays, outside both every colour goes one shade down */
static inline void gn_light(float ax, float ay, float arx, float ary, float bx, float by, float brx, float bry) {
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) {
        float a = (i - ax) / arx, b = (j - ay) / ary, c = brx > 1 ? (i - bx) / brx : 2, d = brx > 1 ? (j - by) / bry : 2;
        if (a * a + b * b > 1 && c * c + d * d > 1) tk_fb[j][i] = wd_dk(tk_fb[j][i]);
    }
}
static inline void gn_stage(float t, float cx, float cy, float z) { wd_cam(cx, cy, z); rig_lod = z >= 2 ? 1 : 0; st_stand(t, ST_NIGHT, 0); }

/* ================================================================ two: from the stage. The camera is wd_cam(0, -16, 1.75) */
#define GN_CUPS 52.0f                    /* the teacups */
#define GN_ONE 45.0f                     /* where on the string the "1" hangs */
static inline float gn_wire(float x) { float u = (x + 92) / 160; return -61.5f + 12.5f * u + 4 * 1.6f * u * (1 - u); }
/* lean = the wind: everything that hangs swings that way */
static inline void gn_string(float t, float lean) {
    static const float X[8] = { -66, -47, -30, -14, 0, 12.5f, 24, 34.5f }, R[8] = { 3.4f, 3.1f, 2.85f, 2.6f, 2.35f, 2.15f, 2.0f, 1.85f };
    for (int i = 0; i < 28; i++) { float a = -92 + 160 * i / 28.0f, b = -92 + 160 * (i + 1) / 28.0f; wd_line(a, gn_wire(a), b, gn_wire(b), lerp(0.62f, 0.34f, i / 27.0f), PAL_PAINT(PAINT_CARAMEL, 0)); }
    wd_line(68, gn_wire(68), 68.4f, -4, 1.3f, PAL_PAINT(PAINT_GRAPE, 1)); wd_blob(68, gn_wire(68) - 0.6f, 1.2f, 1.2f, 0, PAL_PAINT(PAINT_HONEY, 1), 0);
    for (int i = 0; i < 8; i++) { float a = 0.05f * sinf(t * 1.7f + i * 1.3f) + lean; nf_lamp(X[i] - sinf(a) * 2.4f * R[i], gn_wire(X[i]) + 2.5f * R[i], R[i], FS_COL[(i * 2 + 2) % 5], 1, a); }
}
/* what is behind them: tents, stalls, and nothing but sky where the "1" hangs. gn_wall = where the Wall ends, at the left (south); far
 * away unless a scene looks that way. gn_wall_dx = something has hit it from behind */
static float gn_wall = -999, gn_wall_dx = 0; static int gn_riders = 1;      /* gn_riders 0: nobody sits in the teacups */
static inline void gn_fair(float t) {
    static const float T[4] = { -72, -36, -2, 90 }, S[4] = { 1.45f, 1.2f, 1.35f, 1.3f }; const float y0 = NF_FAR;
    st_sky(t, ST_NIGHT);
    for (int k = -3; k <= 3; k++) wd_blob(k * 58 + 20, y0 + 3, 42, 19 + (k & 1) * 4, 0, PAL_PAINT(PAINT_NAVY, 1), 0);
    for (int k = -6; k <= 6; k++) { float x = k * 19 + (k * k) % 5, y = y0 - 3 - (k * k * 3) % 6; wd_line(x, y, x, y + 6, 0.6f, PAL_PAINT(PAINT_GRAPE, 1)); wd_blob(x, y - 1.5f, 3.0f, 3.3f, 0, wd_dk(wd_dk(FS_COL[(k + 20) % 5])), 0); }
    if (gn_wall > -900) {
        fs_wall(gn_wall - 140 + gn_wall_dx, gn_wall + gn_wall_dx, y0 + 1, 66, 1); float e = gn_wall + 2.5f; wd_rect(e - 1, y0 - 58, 2, 61, PAL_PAINT(PAINT_GRAPE, 1), PAL_PAINT(PAINT_GRAPE, 0));
        for (int k = 0; k < 11; k++) wd_quad(e - 0.9f, y0 - 1 - k * 5.4f, e + 0.9f, y0 - 2.4f - k * 5.4f, e + 0.9f, y0 - 4.6f - k * 5.4f, e - 0.9f, y0 - 3.2f - k * 5.4f, PAL_PAINT(PAINT_LAVENDER, 1), 0);
        wd_blob(e, y0 - 58.5f, 1.7f, 1.7f, 0, PAL_PAINT(PAINT_HONEY, 0), 0);      /* the last pole */
    }
    for (int k = 0; k < 4; k++) nf_tent(T[k], y0 + 0.5f, S[k], k * 2 + 11);
    for (int k = 0; k < 4; k++) nf_booth(-88 + k * 34 + (k & 1) * 4, y0 + 1.5f, 1.08f + 0.08f * (k & 1), k + 12);
    nf_boards(y0); for (int k = 0; k < 4; k++) wd_blob(-88 + k * 34, y0 + 4.5f, 12, 1.9f, 0, PAL_RAMP(RAMP_PEACH, 4), 0);
    nf_cups(t, GN_CUPS, y0 + 5.0f, 0.86f, 1, gn_riders);
}
/* who stands where: a row, a gap for the teacups, and a row in front of it. Sunny and Pip stand between the rows */
#define GN_N 11
static const uint8_t GN_WHO[GN_N] = { 18, 3, 21, 30, 2, 22, 32, 12, 20, 7, 29 };
static const float GN_X[GN_N] = { -63, -44, -25, 28, -72, -53, -34, 34.5f, 51, 68, 83 };
static inline float gn_y(int i) { return i < 4 ? 11.0f : i < 7 ? 27.0f : 29.0f; }
static inline void gn_rest(Pose *p, int i, float f) { pose_rest(p, GN_X[i], gn_y(i)); p->plant = 1; act_idle(p, f, 11 + i * 7, 0.3f); p->armL = 0.3f + 0.1f * (i % 3); p->armR = 0.4f - 0.1f * (i % 2); p->mshape = MO_SMILE; p->smile = 0.35f; p->eyes = EY_DOT; if (i == 3) rig_contact(p, 0, p->x + 2, p->y - 9, 1, 1); }
/* fn fills a pose for neighbour i = *(int *)ctx */
static inline void gn_faces(PoseFn fn, float t, int a, int b) { for (int i = a; i < b; i++) { Skin k = sk_citizen(GN_WHO[i]); rig_shadow = PAL_RAMP(RAMP_PEACH, 1); rig_play(&k, fn, &i, t * 30, NULL); } }

/* ================================================================ Pip, in both: a crayon behind one ear, Mr. Flops by the paw */
static inline Skin gn_pip_skin(void) { Skin k = sk_pip(); k.s = 0.55f; k.extras &= ~RX_FLOPS; return k; }
static inline void gn_pip(PoseFn fn, float t) {
    Skin k = gn_pip_skin(); sp_save(); rig_play(&k, fn, NULL, t * 30, NULL); float hx = rig_head_x, hy = rig_head_y; sp_only(0, 0, 0, 0);
    nf_wax(hx + 4.3f, hy - 3.7f, k.s, -0.42f); rig_play(&k, fn, NULL, t * 30, NULL);
}
/* he hangs from Pip's paw; a0 = when it last moved. sal: it flicks, and that's a salute */
static inline void gn_flops(float t, float a0, float sal) {
    float s = 0.66f, sw = k_spring(t * 30, a0 * 30, 0.8f, 0.6f, 0.13f) + 0.06f * sinf(t * 3), gx, gy, a = lerp(0.14f, -0.04f, sal) + 0.08f * sw;
    sp_flops_grip(s, a, sal, &gx, &gy); sp_flops(rig_hand_x[0] - gx, rig_hand_y[0] - gy, s, a, 1, sw, sal, 0); rig_grip(0, 0.5f, 0.7f);
}
#endif

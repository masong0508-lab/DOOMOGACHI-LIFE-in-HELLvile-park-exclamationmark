/* bake_set.h - THE BAKE TENT on Midsummer night (SC22, and SC36 when it comes back for the tin).
 * Striped canvas with lanterns, long tables of entries, a flap open to the night, and Nana's stall:
 * two of everything. The baker stands behind the counter at y = -12; the public stands in front, at y = 0
 * and below. Nothing here has a memory: a frame can be drawn alone. t is in seconds. */
#ifndef PILOT_BAKE_SET_H
#define PILOT_BAKE_SET_H
#include "fair_set.h"
#include "story_props.h"
#include "rig.h"
#define BK_EAVE (-60.0f)                 /* where the roof meets the walls   */
#define BK_FAR  (-6.0f)                  /* where the walls meet the ground  */
#define BK_BACK (-17.5f)                 /* the counter: its back edge       */
#define BK_EDGE (-12.5f)                 /* ... and its front edge           */
#define BK_ON   (-14.3f)                 /* what stands on it stands here    */
#define BK_X0   (-49.0f)
#define BK_X1   (57.0f)
enum { BK_NOFOLK = 1, BK_CLOSED = 2 };   /* BK_CLOSED: the fair has stopped: no neighbours, no lit lanterns (SC36) */

/* the canvas: stripes that run up to a ring in the middle of the roof, folds, a scalloped edge */
static inline void bk_canvas(float t, int o) {
    float p = wd_cx * 0.30f; int d = o & BK_CLOSED ? 1 : 0; (void)t;
    for (int k = -17; k < 17; k++) {
        float x = p + k * 14.0f; uint8_t c = PAL_RAMP(k & 1 ? RAMP_MINT : RAMP_PEACH, 6 - d), e = wd_dk(c);
        wd_quad(p + k * 14.0f * 0.2f, -150, p + (k + 1) * 14.0f * 0.2f, -150, x + 14.2f, BK_EAVE, x, BK_EAVE, e, 0); wd_line(p + k * 14.0f * 0.2f, -150, x, BK_EAVE, 0.4f, wd_dk(e));
        wd_rect(x, BK_EAVE, 14.2f, BK_FAR - BK_EAVE, c, 0); wd_rect(x, BK_EAVE, 14.2f, 5.5f, e, 0);
        wd_quad(x + 3.0f, BK_EAVE + 5, x + 4.4f, BK_EAVE + 5, x + 5.4f, BK_FAR, x + 1.6f, BK_FAR, e, 0); wd_line(x + 11.4f, BK_EAVE + 5, x + 12.0f, BK_FAR, 0.4f, e);
    }
    for (int k = -30; k < 30; k++) { float x = p + k * 8.0f; uint8_t c = k & 1 ? PAL_WHITE : PAL_PAINT(PAINT_ROSE, 2); wd_blob_ol(x + 4, BK_EAVE, 4.3f, 4.0f, 0, c, wd_dk(wd_dk(PAL_PAINT(PAINT_ROSE, 2))), WB_OUT | WB_SHADE); wd_rect(x, BK_EAVE - 4, 8.1f, 4, c, 0); }
    wd_rect(p - 260, BK_EAVE - 5, 520, 1.6f, PAL_PAINT(PAINT_ROSE, 1), 0);
}
/* the flap: tied back, and through it the fair at night */
static inline void bk_flap(float t, int o) {
    float p = wd_cx * 0.30f, a = p + 58, b = p + 84, m = (a + b) * 0.5f;
    static const uint8_t n[4] = { PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_GRAPE, 0), PAL_PAINT(PAINT_GRAPE, 1), PAL_PAINT(PAINT_GRAPE, 1) };
    for (int k = 0; k < 4; k++) wd_rect(a, -54 + k * 12, b - a, 12.2f, n[k], 0);
    float q = wd_cx * 0.12f;
    for (int k = 0; k < 14; k++) { uint32_t h = tk_hash(k * 91u + 7); float x = a + 1 + h % 24, y = -53 + (h >> 8) % 22; wd_rect(x, y, 0.01f, 0.01f, PAL_PAINT(PAINT_LAVENDER, 2), 0); }
    for (int k = 0; k < 3; k++) { float x = m + q - 14 + k * 11; uint8_t c = wd_dk(FS_COL[(k * 2 + 1) % 5]); if (x > a + 5 && x < b - 5) { wd_rect(x - 4, -17, 8, 11, c, 0); wd_tri(x - 5.5f, -16.5f, x + 5.5f, -16.5f, x, -26, c); wd_rect(x - 1.3f, -12, 2.6f, 6, PAL_PAINT(PAINT_HONEY, o & BK_CLOSED ? 0 : 2), 0); } }
    if (!(o & BK_CLOSED)) for (int k = 0; k < 6; k++) { float u = (k + 0.5f) / 6; fs_lantern(a + (b - a) * u, -36 + 14 * u * (1 - u) * 1.4f + 0.3f * sinf(t * 1.7f + k), 1.15f, FS_COL[(k * 2) % 5], 1); }
    for (int s = -1; s <= 1; s += 2) {                                   /* the two halves of the curtain */
        float e = s < 0 ? a : b, w = 9.0f * -s;
        for (int k = 0; k < 3; k++) { uint8_t c = k & 1 ? PAL_RAMP(RAMP_PEACH, 6) : PAL_RAMP(RAMP_MINT, 6); float x0 = e + s * 0.5f + w * k / 3.0f, x1 = e + s * 0.5f + w * (k + 1) / 3.0f, z0 = e + s * 2.0f + w * 0.35f * k / 3.0f, z1 = e + s * 2.0f + w * 0.35f * (k + 1) / 3.0f;
            wd_quad(x0, -55, x1, -55, z1, -27, z0, -27, c, 0); wd_quad(z0, -27, z1, -27, x1 - w * 0.25f, BK_FAR, x0 - w * 0.1f, BK_FAR, wd_dk(c), 0); }
        wd_blob_ol(e + s * 1.0f - s * 1.5f, -27, 2.6f, 1.5f, 0, PAL_PAINT(PAINT_HONEY, 1), PAL_PAINT(PAINT_HONEY, 0), WB_OUT);
    }
    wd_rect(a - 3, -56.5f, b - a + 6, 3, PAL_PAINT(PAINT_ROSE, 2), 0);
}
static inline void bk_floor(void) {
    wd_rect(-420, BK_FAR, 840, 200, PAL_RAMP(RAMP_WOOD, 5), 0);
    for (int k = 0; k < 9; k++) { float y = BK_FAR + k * 2.6f + k * k * 0.75f; wd_rect(-420, y, 840, 0.34f, PAL_RAMP(RAMP_WOOD, 4), 0); }
    for (int k = -20; k <= 20; k++) wd_line(wd_cx * 0.2f + k * 13, BK_FAR, k * 30 - wd_cx * 0.6f, 70, 0.3f, PAL_RAMP(RAMP_WOOD, 4));
}
/* ------------------------------------------------ things to eat. (x, y) = where they stand */
static inline void bk_loaf(float x, float y, float s) {
    wd_blob_ol(x, y - 3.2f * s, 5.4f * s, 3.4f * s, 0, PAL_PAINT(PAINT_CARAMEL, 1), SP_INK, WB_OUT | WB_SHADE); wd_blob(x - 1.2f * s, y - 5.0f * s, 2.6f * s, 0.9f * s, -0.15f, PAL_PAINT(PAINT_CARAMEL, 2), 0);
    for (int k = -1; k <= 1; k++) { wd_line(x + (k * 2.7f - 0.9f) * s, y - 3.4f * s, x + (k * 2.7f + 0.7f) * s, y - 5.8f * s, 0.8f * s, PAL_PAINT(PAINT_CARAMEL, 0)); wd_line(x + (k * 2.7f - 0.7f) * s, y - 3.5f * s, x + (k * 2.7f + 0.9f) * s, y - 5.7f * s, 0.4f * s, PAL_RAMP(RAMP_PEACH, 6)); }
}
static inline void bk_cake(float x, float y, float s) {
    wd_blob_ol(x, y - 0.4f * s, 6.2f * s, 1.1f * s, 0, PAL_WHITE, SP_INK, WB_OUT);                                                      /* its plate */
    wd_rect(x - 4.8f * s, y - 7.4f * s, 9.6f * s, 7.0f * s, PAL_RAMP(RAMP_PEACH, 6), SP_INK); wd_rect(x - 4.4f * s, y - 4.4f * s, 8.8f * s, 1.3f * s, PAL_PAINT(PAINT_CHERRY, 1), 0); wd_rect(x + 2.9f * s, y - 7.0f * s, 1.5f * s, 6.4f * s, PAL_RAMP(RAMP_PEACH, 5), 0); wd_rect(x + 2.9f * s, y - 4.4f * s, 1.5f * s, 1.3f * s, PAL_PAINT(PAINT_CHERRY, 0), 0);
    wd_blob_ol(x, y - 7.8f * s, 5.4f * s, 1.7f * s, 0, PAL_PAINT(PAINT_BUBBLEGUM, 2), SP_INK, WB_OUT | WB_SHADE);
    for (int k = 0; k < 4; k++) wd_blob(x + (-3.5f + k * 2.3f) * s, y - (6.6f - (k * 5) % 3 * 0.5f) * s, 1.1f * s, 1.5f * s, 0, PAL_PAINT(PAINT_BUBBLEGUM, 2), 0);      /* icing, on its way down */
    wd_blob_ol(x, y - 10.2f * s, 1.5f * s, 1.4f * s, 0, PAL_PAINT(PAINT_CHERRY, 1), SP_INK, WB_OUT | WB_SHADE); wd_blob(x - 0.4f * s, y - 10.7f * s, 0.4f * s, 0.35f * s, 0, PAL_WHITE, 0);
}
/* a pie in its dish. gone 0..1 = how much of the crimp at its left end has been broken off; steam = it is still warm */
static inline void bk_pie(float x, float y, float s, float gone, float t) {
    uint8_t c = PAL_PAINT(PAINT_CARAMEL, 1), l = PAL_PAINT(PAINT_CARAMEL, 2), d = PAL_PAINT(PAINT_CARAMEL, 0);
    wd_quad(x - 7.0f * s, y - 3.0f * s, x + 7.0f * s, y - 3.0f * s, x + 5.4f * s, y, x - 5.4f * s, y, PAL_PAINT(PAINT_SKY, 2), SP_INK); wd_quad(x + 2.6f * s, y - 2.8f * s, x + 6.6f * s, y - 2.8f * s, x + 5.0f * s, y - 0.2f * s, x + 2.4f * s, y - 0.2f * s, PAL_PAINT(PAINT_SKY, 1), 0);      /* the dish */
    wd_blob_ol(x, y - 4.2f * s, 6.6f * s, 3.0f * s, 0, c, SP_INK, WB_OUT | WB_SHADE);
    for (int k = -2; k <= 2; k++) { wd_line(x + (k * 2.3f - 1.4f) * s, y - (4.0f + (2 - (k < 0 ? -k : k)) * 0.75f) * s, x + (k * 2.3f + 0.7f) * s, y - 3.2f * s, 0.75f * s, l); }
    for (int k = -1; k <= 1; k++) { wd_blob(x + k * 2.9f * s, y - (5.2f - (k ? 0.7f : 0)) * s, 0.75f * s, 0.5f * s, 0, PAL_PAINT(PAINT_CHERRY, 1), 0); }                /* the cherries show through */
    for (int k = 0; k < 7; k++) { if (gone > 0 && k < 2) { if (k == 0) wd_blob(x - 6.6f * s, y - 3.0f * s, 1.5f * s, 1.0f * s, 0, PAL_PAINT(PAINT_CHERRY, 0), 0); continue; } wd_blob_ol(x + (-6.9f + k * 2.3f) * s, y - 3.0f * s, 1.45f * s, 1.15f * s, 0, l, d, WB_OUT); }      /* the crimp */
    if (t >= 0) for (int k = 0; k < 2; k++) { float u = fmodf(t * 0.45f + k * 0.5f, 1.0f), w = 0.7f * sinf(u * 6 + k * 2); if (u > 0.08f && u < 0.92f) wd_line(x + (k * 4 - 2 + w) * s, y - (8.4f + u * 5) * s, x + (k * 4 - 2 - w) * s, y - (10.0f + u * 5) * s, 0.5f * s, PAL_WHITE); }
}
/* a muffin with two chocolate chips. shut = both chips close: they look back (SC22) */
static inline void bk_muffin(float x, float y, float s, int cup, int shut, int bite) {
    static const uint8_t C[3] = { PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_ROSE, 1), PAL_PAINT(PAINT_LEMON, 0) }; uint8_t c = C[cup % 3]; const uint8_t choc = PAL_PAINT(PAINT_CHOCOLATE, 0);
    wd_quad(x - 1.75f * s, y - 1.9f * s, x + 1.75f * s, y - 1.9f * s, x + 1.25f * s, y, x - 1.25f * s, y, c, SP_INK); for (int k = -1; k <= 1; k++) wd_line(x + k * 0.95f * s, y - 1.7f * s, x + k * 0.7f * s, y - 0.2f * s, 0.01f, wd_lt(c));
    wd_blob_ol(x, y - 2.6f * s, 2.15f * s, 1.55f * s, 0, PAL_PAINT(PAINT_CARAMEL, 1), SP_INK, WB_OUT | WB_SHADE); if (wd_z * s > 5) wd_blob(x - 0.6f * s, y - 3.6f * s, 0.8f * s, 0.28f * s, -0.2f, PAL_PAINT(PAINT_CARAMEL, 2), 0);
    if (bite) { for (int k = 0; k < 3; k++) wd_blob(x + (-1.6f + k * 0.9f) * s, y - (3.7f - k * 0.1f) * s, 0.75f * s, 0.7f * s, 0, PAL_RAMP(RAMP_PEACH, 6), 0); return; }
    for (int k = -1; k <= 1; k += 2) {
        if (shut) wd_line(x + (k * 0.75f - 0.35f) * s, y - 2.6f * s, x + (k * 0.75f + 0.35f) * s, y - 2.6f * s, 0.2f * s, choc);
        else { wd_blob(x + k * 0.75f * s, y - 2.65f * s, 0.36f * s, 0.46f * s, 0, choc, 0); if (wd_z * s > 5) wd_blob(x + (k * 0.75f - 0.1f) * s, y - 2.85f * s, 0.12f * s, 0.12f * s, 0, PAL_WHITE, 0); }
    }
}
/* the tray: three rows of four. n = how many are left (they go from the right end of the front row) */
static inline void bk_tray(float x, float y, float s, int n, int shut) {
    for (int r = 0; r < 3; r++) {
        if (r == 2) { wd_rect(x - 8.2f * s, y - 1.2f * s, 16.4f * s, 1.2f * s, PAL_GRAY, SP_INK); wd_line(x - 7.8f * s, y - 0.9f * s, x + 7.8f * s, y - 0.9f * s, 0.01f, PAL_WHITE); }
        for (int k = 0; k < 4; k++) if (r * 4 + k < n) bk_muffin(x + (-5.7f + k * 3.8f) * s, y - (3.6f - r * 1.7f) * s, 1.0f * s, r + k, shut, 0);
    }
}
/* the entry's card, pinned to the cloth. name = 0: nobody has written on this one. age = frames since the stamp hit it, < 0 = no stamp */
static inline void bk_name(float x, float y, const char *name, float age) {
    float j = age >= 0 ? wd_spring(age, 0, 0.7f, 0.9f, 0.25f) : 0; y += j;
    wd_rect(x - 6.2f, y, 12.4f, 6.2f, PAL_WHITE, SP_INK); wd_line(x - 5.4f, y + 5.4f, x + 5.4f, y + 5.4f, 0.3f, PAL_PAINT(PAINT_ROSE, 2)); wd_blob(x, y + 0.5f, 0.5f, 0.5f, 0, PAL_PAINT(PAINT_CHERRY, 1), 0);
    if (name) {
        int px = wd_z >= 4.4f ? 2 : wd_z >= 2.6f ? 1 : 0, left = (int)wd_sx(x - 5.4f); if (px) tk_text(left, (int)(wd_sy(y + 3.1f) + 0.5f) - 4 * px, name, PAL_PAINT(PAINT_NAVY, 1), px);
        else sp_tiny(left, (int)wd_sy(y + 3.0f) - 2, name, PAL_PAINT(PAINT_NAVY, 1));
    }
}
/* the stamp it comes from */
static inline void bk_stamp(float x, float y, float s, float a) {                                         /* (x, y) = its red underside */
    float c = cosf(a) * s, d = sinf(a) * s;
#define RS(u, v) x + (u) * c - (v) * d, y + (u) * d + (v) * c
    wd_quad(RS(-0.75f, -5.0f), RS(0.75f, -5.0f), RS(0.95f, -1.9f), RS(-0.95f, -1.9f), PAL_RAMP(RAMP_WOOD, 4), SP_INK); wd_blob_ol(RS(0, -5.6f), 1.75f * s, 1.5f * s, a, PAL_RAMP(RAMP_WOOD, 5), SP_INK, WB_OUT | WB_SHADE);
    wd_quad(RS(-2.7f, -2.1f), RS(2.7f, -2.1f), RS(2.7f, -0.55f), RS(-2.7f, -0.55f), PAL_RAMP(RAMP_WOOD, 3), SP_INK); wd_quad(RS(-2.5f, -0.6f), RS(2.5f, -0.6f), RS(2.5f, 0), RS(-2.5f, 0), PAL_PAINT(PAINT_CHERRY, 1), SP_INK);
#undef RS
}
/* the Mayor's A+: a rosette of red ink */
static inline void bk_aplus(float x, float y, float s) {
    wd_blob_ol(x, y, 3.0f * s, 3.0f * s, 0, PAL_PAINT(PAINT_CHERRY, 1), PAL_PAINT(PAINT_CHERRY, 0), WB_OUT); wd_blob_ol(x, y, 2.4f * s, 2.4f * s, 0, PAL_PAINT(PAINT_CHERRY, 1), PAL_WHITE, WB_OUT);
    float a = 1.45f * s, q = 0.42f * s; uint8_t w = PAL_WHITE;                                                                           /* drawn, so that it leans and stays sharp */
    wd_line(x - a, y + a * 0.75f, x - a * 0.42f, y - a * 0.85f, q, w); wd_line(x - a * 0.42f, y - a * 0.85f, x + a * 0.2f, y + a * 0.6f, q, w); wd_line(x - a * 0.75f, y + a * 0.22f, x, y + a * 0.12f, q, w); wd_line(x + a * 0.55f, y - a * 0.35f, x + a * 1.2f, y - a * 0.42f, q, w); wd_line(x + a * 0.85f, y - a * 0.75f, x + a * 0.9f, y - 0.02f * a, q, w);
}
/* ------------------------------------------------ other people's tables, further back */
static inline void bk_table(float x, float w, int k, float t) {
    float p = wd_cx * 0.12f, a = p + x - w / 2; uint8_t trim = FS_COL[k % 5];
    wd_rect(a, -13, w, 9, PAL_PAINT(PAINT_BONE, 2), 0); wd_rect(a, -14.5f, w, 2, PAL_WHITE, wd_dk(wd_dk(trim))); int n = (int)(w / 6);
    for (int i = 0; i < n; i++) wd_blob(a + (i + 0.5f) * w / n, -12.4f, w / n * 0.52f, 2.6f, 0, trim, 0);
    for (int i = 0; i < 3; i++) {
        float q = a + (i + 0.5f) * w / 3; int e = (k + i) % 4;
        if (e == 0) { for (int j = 0; j < 3; j++) wd_rect(q - 5 + j * 1.3f, -18.5f - j * 4, 10 - j * 2.6f, 4.1f, FS_PALE[(k + j) % 5], wd_dk(wd_dk(FS_PALE[(k + j) % 5]))); wd_blob(q, -28.0f, 1.3f, 1.3f, 0, PAL_PAINT(PAINT_CHERRY, 1), WB_OUT); }
        else if (e == 1) { float wob = 0.35f * sinf(t * 7 + i); for (int j = 0; j < 3; j++) wd_blob_ol(q + wob * j, -16.4f - j * 2.4f, 4.8f - j * 1.1f, 2.4f, 0, PAL_PAINT(PAINT_LIME, 2), PAL_PAINT(PAINT_LIME, 0), WB_OUT); wd_rect(q - 5.6f, -15.0f, 11.2f, 0.9f, PAL_WHITE, 0); }      /* a jelly. It never quite stops */
        else if (e == 2) { for (int j = 0; j < 6; j++) wd_blob_ol(q + ((j < 3 ? j - 1 : j < 5 ? j - 3.5f : 0)) * 3.0f, -16.0f - (j < 3 ? 0 : j < 5 ? 2.7f : 5.3f), 1.8f, 1.7f, 0, PAL_PAINT(PAINT_HONEY, 2), PAL_PAINT(PAINT_HONEY, 0), WB_OUT); }
        else { wd_blob_ol(q, -16.4f, 5.4f, 2.2f, 0, PAL_PAINT(PAINT_CARAMEL, 2), PAL_PAINT(PAINT_CARAMEL, 0), WB_OUT); for (int j = -2; j <= 2; j++) wd_blob(q + j * 1.9f, -17.4f, 0.9f, 0.8f, 0, j & 1 ? PAL_PAINT(PAINT_SKY, 1) : PAL_PAINT(PAINT_CHERRY, 2), 0); }
    }
}
/* Nana's dresser, behind her: jars, jugs and plates, two of each. The middle is left calm: that is where she stands */
static inline void bk_dresser(void) {
    const uint8_t c = PAL_RAMP(RAMP_PEACH, 4), e = PAL_RAMP(RAMP_PEACH, 3), l = PAL_RAMP(RAMP_PEACH, 5), o = PAL_RAMP(RAMP_PEACH, 1);
    wd_rect(-46, -48, 100, 34, c, o); for (int k = 0; k < 12; k++) wd_line(-38 + k * 8.0f, -47.5f, -38 + k * 8.0f, -14, 0.35f, e);
    for (int k = 0; k < 13; k++) wd_blob_ol(-42 + k * 7.7f, -48.5f, 4.0f, 2.6f, 0, l, o, WB_OUT);
    wd_rect(-48, -51.5f, 104, 3, l, o);
    for (int q = 0; q < 2; q++) { float a = q ? 33 : -45, w = q ? 20 : 41; wd_rect(a, -33.5f, w, 1.8f, l, o); wd_rect(a + 0.5f, -31.5f, w - 1, 0.6f, e, 0); }
    for (int k = 0; k < 2; k++) {
        float x = -40.5f + k * 6.6f; wd_rect(x - 2.4f, -39.5f, 4.8f, 6.0f, PAL_PAINT(PAINT_CHERRY, 2), o); wd_rect(x - 1.8f, -38.8f, 1.0f, 4.6f, PAL_PAINT(PAINT_ROSE, 2), 0); wd_rect(x - 2.7f, -41.2f, 5.4f, 1.8f, PAL_WHITE, o); wd_rect(x - 1.5f, -37.2f, 3.0f, 2.0f, PAL_UI_CREAM, 0);      /* jam */
        x = -25.5f + k * 9.4f; wd_blob_ol(x, -38.0f, 4.3f, 4.3f, 0, PAL_WHITE, o, WB_OUT); wd_blob_ol(x, -38.0f, 2.8f, 2.8f, 0, PAL_PAINT(PAINT_SKY, 2), PAL_PAINT(PAINT_SKY, 1), WB_OUT);                                            /* plates */
        x = 38.6f + k * 9.2f; wd_blob_ol(x + 3.3f, -37.2f, 1.9f, 2.1f, 0, PAL_PAINT(PAINT_MINT, 1), o, WB_OUT); wd_blob_ol(x + 3.3f, -37.2f, 0.9f, 1.1f, 0, c, o, WB_OUT); wd_blob_ol(x, -36.6f, 3.2f, 3.1f, 0, PAL_PAINT(PAINT_MINT, 1), o, WB_OUT | WB_SHADE); wd_rect(x - 1.7f, -41.2f, 3.4f, 2.6f, PAL_PAINT(PAINT_MINT, 1), o); wd_rect(x - 1.3f, -39.2f, 2.6f, 1.4f, PAL_PAINT(PAINT_MINT, 1), 0);       /* jugs */
    }
    /* the sign over it */
    float w = 38, x = 4; wd_rect(x - w / 2, -63.5f, w, 10.5f, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 0)); wd_rect(x - w / 2 + 1.2f, -62.3f, w - 2.4f, 8.1f, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 1)); wd_text(x - 16.5f, -61.6f, "NANA'S", 0.93f, PAL_PAINT(PAINT_MAGENTA, 0), 0);
}
/* everything behind the baker */
static inline void bk_tent(float t, int o) {
    float p = wd_cx * 0.30f; bk_canvas(t, o);
    bk_flap(t, o); bk_floor();
    for (int k = -3; k <= 2; k++) fs_string(p + k * 52 - 16, -58.5f, p + k * 52 + 36, -58.5f, 3.6f, 5, 1.9f, t, k + 7, !(o & BK_CLOSED));
    if (!(o & (BK_NOFOLK | BK_CLOSED))) for (int k = -4; k <= 3; k++) { float x = p + k * 31 + 6 * sinf(k * 2.3f) + ((k & 1) ? 1 : -1) * 0.8f * t; if (fabsf(x - 4) < 48) continue; fs_folk(x, BK_FAR + 1.0f, 1.25f, k + 12, t); }
    if (!(o & (BK_NOFOLK | BK_CLOSED))) {                                  /* the other bakers. They have all brushed their fur */
        static const struct { uint8_t who; float x; } B[3] = { { 21, -133 }, { 30, -83 }, { 33, 104 } }; float q = wd_cx * 0.12f; uint8_t keep = rig_shadow; rig_shadow = 0;
        for (int k = 0; k < 3; k++) { if (fabsf(q + B[k].x - wd_cx) > TW / 2.0f / wd_z + 14) continue; Skin s = sk_citizen(B[k].who); s.extras |= RX_APRON; s.s = 0.82f; Pose b; pose_rest(&b, q + B[k].x, -9); act_idle(&b, t * 30, 40 + k * 7, 0.5f); act_focus(&b, k == 2 ? -0.5f : 0.5f, k == 2 ? -0.6f : 0.6f, 0, 1); b.smile = 0.4f; b.armL = b.armR = 0.7f; b.elbL = b.elbR = 0.9f; rig_draw(&s, &b, 0, t * 30); }
        rig_shadow = keep;
    }
    bk_table(-126, 46, 1, t); bk_table(-76, 40, 0, t); bk_table(112, 46, 2, t);
    bk_dresser();
}
/* the counter, in front of her: a checked cloth, seen a little from above, and its skirt */
static inline void bk_counter(void) {
    wd_blob((BK_X0 + BK_X1) / 2, 0, 55, 1.6f, 0, PAL_RAMP(RAMP_WOOD, 4), 0);
    wd_quad(BK_X0 + 2.5f, BK_BACK, BK_X1 - 2.5f, BK_BACK, BK_X1, BK_EDGE, BK_X0, BK_EDGE, PAL_WHITE, SP_INK);
    for (int r = 0; r < 2; r++) for (int k = 0; k < 27; k++) if ((k + r) & 1) { float y0 = BK_BACK + 0.2f + r * 2.4f, y1 = y0 + 2.4f, a = 0.953f + 0.0235f * r, b = a + 0.0235f, x0 = -53 + k * 3.926f, x1 = x0 + 3.926f; wd_quad(4 + x0 * a, y0, 4 + x1 * a, y0, 4 + x1 * b, y1, 4 + x0 * b, y1, PAL_PAINT(PAINT_ROSE, 2), 0); }
    wd_rect(BK_X0 + 2.5f, BK_BACK, BK_X1 - BK_X0 - 5, 0.42f, SP_INK, 0);
    wd_rect(BK_X0, BK_EDGE, BK_X1 - BK_X0, -BK_EDGE - 0.5f, PAL_WHITE, SP_INK); for (int k = 0; k < 13; k++) wd_rect(BK_X0 + 0.4f + k * 8.15f, BK_EDGE + 0.3f, 4.1f, -BK_EDGE - 1.1f, PAL_PAINT(PAINT_BUBBLEGUM, 2), 0);
    for (int k = 0; k < 13; k++) wd_blob_ol(BK_X0 + 4.1f + k * 8.15f, BK_EDGE + 0.8f, 4.2f, 2.2f, 0, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 1), WB_OUT);
    wd_rect(BK_X0 + 0.4f, BK_EDGE + 0.2f, BK_X1 - BK_X0 - 0.8f, 1.2f, PAL_WHITE, 0); wd_rect(BK_X0, BK_EDGE, BK_X1 - BK_X0, 0.36f, SP_INK, 0);
    wd_rect(BK_X0, -1.4f, BK_X1 - BK_X0, 0.9f, PAL_PAINT(PAINT_ROSE, 1), SP_INK);
}
#endif

/* dark_set.h - THE FUN FAIR WITH EVERY LAMP OUT, seen from the bandstand (SC36). The same tents, stalls and
 * teacups as night_set.h and giggle_night.h, in the same places; only what the ribs and Fuzz's candles still
 * throw off the stage lies on the boards. There is room for eyes under every counter.
 * Nothing here has a memory: a frame can be drawn alone. t is in seconds. */
#ifndef PILOT_DARK_SET_H
#define PILOT_DARK_SET_H
#include "night_set.h"
#define DK_INK PAL_PAINT(PAINT_JET, 0)
#define DK_CUPS 52.0f                    /* the teacups, as in giggle_night.h */
static inline float dk_wire(float x) { float u = (x + 92) / 160; return -61.5f + 12.5f * u + 4 * 1.6f * u * (1 - u); }      /* the lantern wire, as in giggle_night.h */
static const uint8_t DK_A[5] = { PAL_PAINT(PAINT_TEAL, 0), PAL_PAINT(PAINT_NAVY, 2), PAL_PAINT(PAINT_GRAPE, 1), PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_TEAL, 0) };
static const uint8_t DK_B[5] = { PAL_PAINT(PAINT_GRAPE, 0), PAL_PAINT(PAINT_GRAPE, 0), PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_GRAPE, 0), PAL_PAINT(PAINT_NAVY, 1) };

static inline void dk_sky(float t) {
    static const uint8_t N[4] = { PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_NAVY, 0), PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_GRAPE, 0) };
    tk_vgrad(0, 0, TW, TH, N, 4);
    for (int i = 0; i < 46; i++) { uint32_t h = tk_hash(211u + i * 97u); int x = (int)(h % TW), y = (int)((h >> 9) % 74), tw = ((int)(t * 3) + i) % 11 == 0; tk_px(x, y, tw ? PAL_PAINT(PAINT_NAVY, 2) : i % 7 == 0 ? PAL_UI_CREAM : PAL_PAINT(PAINT_LAVENDER, i & 1)); }
}
static inline void dk_tent(float x, float y, float s, int k) {
    const uint8_t c = DK_A[k % 5], w = DK_B[k % 5];
    for (int i = 0; i < 6; i++) wd_quad(x + (-9 + i * 3) * s, y - 14 * s, x + (-6 + i * 3) * s, y - 14 * s, x + (-6 + i * 3) * 1.1f * s, y, x + (-9 + i * 3) * 1.1f * s, y, i & 1 ? w : c, 0);
    wd_tri(x - 3.4f * s, y, x + 3.4f * s, y, x, y - 13 * s, DK_INK);
    for (int i = 0; i < 6; i++) wd_tri(x + (-11 + i * 3.67f) * s, y - 13.5f * s, x + (-7.33f + i * 3.67f) * s, y - 13.5f * s, x, y - 27 * s, i & 1 ? w : c);
    wd_line(x, y - 27 * s, x, y - 31 * s, 0.4f * s, DK_INK); wd_tri(x - 0.2f * s, y - 31 * s, x + 1.2f * s, y - 30.4f * s, x + 0.4f * s, y - 26.6f * s, c);      /* its flag hangs */
}
/* a stall with nobody in it: things on the counter as shapes, and the dark under the counter, between its legs */
static inline void dk_booth(float x, float y, float s, int k) {
    const uint8_t c = DK_A[k % 5], d = DK_B[(k + 1) % 5], in = PAL_PAINT(PAINT_CHOCOLATE, 0), e = PAL_PAINT(PAINT_LAVENDER, 0);
    wd_rect(x - 8 * s, y - 16 * s, 16 * s, 16 * s, in, 0); wd_rect(x - 8 * s, y - 6.4f * s, 16 * s, 6.4f * s, DK_INK, 0);
    if (wd_z * s > 0.9f) for (int i = 0; i < 4; i++) { float u = x + (-5.4f + i * 3.6f) * s; uint8_t p = PAL_PAINT(PAINT_JET, 1); if ((i + k) & 1) wd_blob(u, y - 8.4f * s, 1.3f * s, 1.5f * s, 0, p, 0); else wd_rect(u - 1.1f * s, y - 9.6f * s, 2.2f * s, 2.6f * s, p, 0); }
    wd_rect(x - 8.6f * s, y - 7.4f * s, 17.2f * s, 2.4f * s, d, DK_INK); wd_rect(x - 8.4f * s, y - 7.4f * s, 16.8f * s, 0.6f * s, e, 0);
    for (int i = 0; i < 2; i++) wd_rect(x + (i ? 7.2f : -8.3f) * s, y - 16 * s, 1.1f * s, 16 * s, d, 0);
    for (int i = 0; i < 6; i++) { uint8_t q = i & 1 ? e : c; wd_rect(x + (-9 + i * 3) * s, y - 20 * s, 3.1f * s, 5 * s, q, 0); wd_blob(x + (-7.5f + i * 3) * s, y - 15 * s, 1.5f * s, 1.2f * s, 0, q, 0); }
    wd_rect(x - 9 * s, y - 20.3f * s, 18 * s, 0.6f * s, DK_INK, 0);
}
/* the teacups, stopped. The red one is number 0 (SC32: somebody is in there; nobody draws who) */
static inline void dk_cups(float x, float y, float s, float *redx, float *redy) {
    static const uint8_t C[4] = { PAL_PAINT(PAINT_BLOOD, 0), PAL_PAINT(PAINT_NAVY, 2), PAL_PAINT(PAINT_TEAL, 0), PAL_PAINT(PAINT_GRAPE, 1) }; static const float A[4] = { 2.15f, 0.75f, -0.55f, -2.45f };
    const float R = 22 * s; const uint8_t rim = PAL_PAINT(PAINT_LAVENDER, 0);
    wd_blob_ol(x, y + 2.2f * s, R * 1.32f, 7.0f * s, 0, PAL_PAINT(PAINT_NAVY, 0), DK_INK, 0); wd_blob_ol(x, y, R * 1.32f, 6.6f * s, 0, PAL_PAINT(PAINT_GRAPE, 0), DK_INK, 0); wd_blob(x, y - 0.3f * s, R * 0.95f, 4.4f * s, 0, PAL_PAINT(PAINT_NAVY, 1), 0);
    static const int O[4] = { 3, 2, 1, 0 };
    for (int i = 0; i < 4; i++) {
        if (i == 2) wd_rect(x - 1.3f * s, y - 31 * s, 2.6f * s, 31 * s, PAL_PAINT(PAINT_SILVER, 0), DK_INK);
        int k = O[i]; float cx = x + cosf(A[k]) * R, d = sinf(A[k]), cy = y + d * 3.6f * s - 0.6f * s, q = s * (1 + 0.14f * d); uint8_t c = C[k];
        wd_blob_ol(cx, cy + 1.0f * q, 7.2f * q, 1.7f * q, 0, PAL_PAINT(PAINT_GRAPE, 0), DK_INK, 0); wd_blob_ol(cx + (k & 1 ? -6.4f : 6.4f) * q, cy - 4.4f * q, 2.2f * q, 2.3f * q, 0, c, DK_INK, 0); wd_blob(cx + (k & 1 ? -6.4f : 6.4f) * q, cy - 4.4f * q, 1.0f * q, 1.1f * q, 0, DK_INK, 0);
        wd_quad(cx - 6 * q, cy - 7.4f * q, cx + 6 * q, cy - 7.4f * q, cx + 4.2f * q, cy + 0.6f * q, cx - 4.2f * q, cy + 0.6f * q, c, DK_INK); wd_blob_ol(cx, cy - 7.6f * q, 6.2f * q, 1.7f * q, 0, DK_INK, rim, WB_OUT);
        if (k == 0) { if (redx) *redx = cx; if (redy) *redy = cy - 7.9f * q; }
    }
    wd_blob_ol(x, y - 32 * s, R * 1.22f, 5.6f * s, 0, PAL_PAINT(PAINT_GRAPE, 0), DK_INK, 0); wd_blob(x - 5 * s, y - 33.6f * s, R * 0.72f, 3.0f * s, 0, PAL_PAINT(PAINT_GRAPE, 1), 0); wd_blob_ol(x, y - 38 * s, 1.5f * s, 1.5f * s, 0, PAL_PAINT(PAINT_CARAMEL, 0), DK_INK, 0);
    for (int k = 0; k < 11; k++) { float a = SP_PI * (k + 0.5f) / 11; wd_blob(x + cosf(a) * R * 1.16f, y - 31.4f * s + sinf(a) * 5.4f * s, 1.0f * s, 1.0f * s, 0, PAL_PAINT(PAINT_CARAMEL, 0), 0); }
}
/* a lantern that is out: paper, two hoops, nothing in it */
static inline void dk_lamp(float x, float y, float r, int k) {
    wd_blob_ol(x, y, r, r * 1.22f, 0, DK_A[k % 5], DK_INK, 0); wd_blob(x - 0.35f * r, y - 0.3f * r, 0.35f * r, 0.6f * r, 0, k & 1 ? PAL_PAINT(PAINT_LAVENDER, 0) : PAL_PAINT(PAINT_NAVY, 2), 0); wd_rect(x - 0.45f * r, y - 1.4f * r, 0.9f * r, 0.35f * r, DK_INK, 0);
}
/* two red eyes. open 0..1; they open, and now and then they blink */
static inline void dk_eyes(float x, float y, float s, float open) {
    if (open < 0.05f) return;
    float ry = 1.05f * open * s;
    for (int e = -1; e <= 1; e += 2) { float u = x + e * 1.75f * s; if (wd_z * s > 1.3f) nf_halo(u, y, 0.8f * s, 2.3f * s * open, PAL_PAINT(PAINT_BLOOD, 0), 0.8f); wd_blob(u, y, 1.05f * s, ry, e * 0.25f, PAL_PAINT(PAINT_CHERRY, 1), 0); if (open > 0.5f) wd_blob(u - 0.15f * s, y - 0.2f * s, 0.48f * s, 0.5f * ry, 0, PAL_PAINT(PAINT_ROSE, 2), 0); }
}
static inline float dk_wake(float t, float t0, int seed) { float a = (t - t0) * 30; if (a < 0) return 0; float o = a < 2 ? 0.35f : a < 3 ? 0.7f : 1; float b = fmodf(a + seed * 13, 57); if (a > 16 && b < 4) o = b < 1 || b >= 3 ? 0.45f : 0.08f; return o; }
/* fog on the ground, between y0 and y1 of the screen, thickest at the bottom; it drifts */
static inline void dk_mist(float t, int y0, int y1, float full, float px, uint8_t c, uint8_t hi) {
    static const uint8_t B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    for (int j = y0 < 0 ? 0 : y0; j < y1 && j < TH; j++) for (int i = 0; i < TW; i++) {
        float x = (i + px) * 0.021f, v = (j - y0) / (float)(y1 - y0), w = 0.5f + 0.26f * sinf(x * 2.1f + t * 0.5f) + 0.17f * sinf(x * 4.7f - t * 0.8f + v * 2) + 0.1f * sinf(x * 9.1f + t * 1.1f); float top = 0.62f - 0.5f * w, a = (v - top) / 0.45f; if (a <= 0) continue; if (a > 1) a = 1; if (v > 0.82f) a *= (1 - v) / 0.18f;
        if (a * full * 16 > B[(j & 3) * 4 + (i & 3)] + 0.5f) tk_fb[j][i] = a < 0.42f && w > 0.55f ? hi : c;
    }
}
static inline void dk_boards(float y0) {
    wd_rect(-420, y0, 840, 220, PAL_RAMP(RAMP_WOOD, 1), 0);
    for (int k = 1; k < 8; k++) wd_rect(-420, y0 + k * 1.7f + k * k * 0.85f, 840, 0.34f, PAL_RAMP(RAMP_WOOD, 0), 0);
    for (int k = -18; k <= 18; k++) wd_line(wd_cx * 0.25f + k * 15, y0, k * 36 - wd_cx * 0.8f, y0 + 62, 0.26f, PAL_RAMP(RAMP_WOOD, 0));
}
/* everything behind the players, from the stage. wall = where the Wall ends, at the left (south); -999 = out of sight */
static inline void dk_fair(float t, float wall) {
    static const float T[4] = { -72, -36, -2, 90 }, S[4] = { 1.45f, 1.2f, 1.35f, 1.3f }; const float y0 = NF_FAR; dk_sky(t);
    for (int k = -3; k <= 3; k++) wd_blob(k * 58 + 20, y0 + 3, 42, 19 + (k & 1) * 4, 0, PAL_PAINT(PAINT_NAVY, 0), 0);
    if (wall > -900) { fs_wall(wall - 140, wall, y0 + 1, 66, 1); int a = (int)wd_sx(wall) + 1; for (int j = 0; j < TH; j++) for (int i = 0; i < a && i < TW; i++) if (j < (int)wd_sy(y0 + 1)) tk_fb[j][i] = wd_dk(tk_fb[j][i]); }
    for (int k = 0; k < 4; k++) dk_tent(T[k], y0 + 0.5f, S[k], k * 2 + 1);
    for (int k = 0; k < 4; k++) dk_booth(-88 + k * 34 + (k & 1) * 4, y0 + 1.5f, 1.08f + 0.08f * (k & 1), k + 2);
    dk_boards(y0); dk_cups(DK_CUPS, y0 + 5.0f, 0.86f, NULL, NULL);
}
static inline void dk_string(float t) {
    static const float X[8] = { -66, -47, -30, -14, 0, 12.5f, 24, 34.5f }, R[8] = { 3.4f, 3.1f, 2.85f, 2.6f, 2.35f, 2.15f, 2.0f, 1.85f }; (void)t;
    for (int i = 0; i < 28; i++) { float a = -92 + 160 * i / 28.0f, b = -92 + 160 * (i + 1) / 28.0f; wd_line(a, dk_wire(a), b, dk_wire(b), 0.5f, DK_INK); }
    for (int i = 0; i < 8; i++) dk_lamp(X[i], dk_wire(X[i]) + 2.5f * R[i], R[i], i);
}
#endif

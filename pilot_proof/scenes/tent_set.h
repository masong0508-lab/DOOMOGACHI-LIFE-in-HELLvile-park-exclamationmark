/* tent_set.h - THE CHILDREN'S TENT on Midsummer night: closed with a bow, a lamp inside, and a card in crayon. SC27, SC32.
 * It is the only warm light that is left in the park. Nothing of the other side comes into a picture where a child is.
 * Nothing here has a memory: a frame can be drawn alone. t is in seconds. Include lantern_set.h (or the sets it includes) first. */
#ifndef PILOT_TENT_SET_H
#define PILOT_TENT_SET_H
#include <stdlib.h>
#define CT_X 17.0f                       /* its middle. It stands on the grass, y = 0 */
static inline float ct_flick(float t) { return 1 + 0.030f * sinf(t * 7.3f) + 0.020f * sinf(t * 17.1f + 1); }
/* canvas with a lamp behind it: near the lamp it is the colour of the lamp */
static inline void ct_through(float x, float y, float r) {
    const float cx = wd_sx(x), cy = wd_sy(y), R = r * wd_z;
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) {
        const uint8_t c = tk_fb[j][i]; const int q = c == PAL_PAINT(PAINT_LAVENDER, 2) ? 2 : c == PAL_PAINT(PAINT_LAVENDER, 1) ? 1 : c == PAL_PAINT(PAINT_LAVENDER, 0) ? 0 : -1; if (q < 0) continue;
        const float dx = (i + 0.5f - cx) / R, dy = (j + 0.5f - cy) / (R * 0.86f), v = (1 - sqrtf(dx * dx + dy * dy)) * 4; if (v <= 0) continue; int n = (int)v; if (n < 3 && (v - n) * 16 > hl_dith(i, j) + 0.5f) n++;
        static const uint8_t M[3][4] = { { PAL_PAINT(PAINT_LAVENDER, 0), PAL_RAMP(RAMP_PEACH, 4), PAL_PAINT(PAINT_TANGERINE, 1), PAL_PAINT(PAINT_HONEY, 1) }, { PAL_PAINT(PAINT_LAVENDER, 1), PAL_RAMP(RAMP_PEACH, 6), PAL_PAINT(PAINT_HONEY, 2), PAL_PAINT(PAINT_LEMON, 2) }, { PAL_PAINT(PAINT_LAVENDER, 2), PAL_RAMP(RAMP_PEACH, 7), PAL_UI_CREAM, PAL_UI_CREAM } };
        tk_fb[j][i] = M[q][n > 3 ? 3 : n];
    }
}
/* what the lamp draws on the canvas from inside: the string of SC20, one friend many times over */
static inline void ct_papers(float t) {
    const uint8_t c = PAL_PAINT(PAINT_LAVENDER, 0); float px = 0, py = 0;
    for (int i = 0; i <= 14; i++) { float u = i / 14.0f, x = CT_X - 25 + 50 * u, y = -28.5f + 11 * u * (1 - u); if (i) wd_line(px, py, x, y, 0.35f, c); px = x; py = y; }
    for (int k = 0; k < 7; k++) { float u = (k + 0.5f) / 7, x = CT_X - 25 + 50 * u, y = -28.5f + 11 * u * (1 - u), a = 0.08f * sinf(t * 1.5f + k * 1.9f), cs = cosf(a), sn = sinf(a), h = 4.6f + 0.5f * (k & 1); wd_quad(x - 2.5f * cs, y - 2.5f * sn, x + 2.5f * cs, y + 2.5f * sn, x + 2.5f * cs - h * sn, y + 2.5f * sn + h * cs, x - 2.5f * cs - h * sn, y - 2.5f * sn + h * cs, c, 0); }
}
static inline void ct_tent(float t, int open) {
    const uint8_t a = PAL_PAINT(PAINT_LAVENDER, 2), b = PAL_PAINT(PAINT_LAVENDER, 1), d = PAL_PAINT(PAINT_LAVENDER, 0), ink = FS_INK, gr = PAL_PAINT(PAINT_GRAPE, 1);
    for (int k = 0; k < 10; k++) { float u = -30 + 6.0f * k, v = -27 + 5.4f * k; wd_quad(CT_X + v, -33, CT_X + v + 5.4f, -33, CT_X + u + 6, 0, CT_X + u, 0, k & 1 ? b : a, 0); }
    wd_line(CT_X - 27.2f, -33, CT_X - 30.3f, 0.2f, 0.9f, ink); wd_line(CT_X + 27.2f, -33, CT_X + 30.3f, 0.2f, 0.9f, ink); wd_line(CT_X - 30.3f, 0.1f, CT_X + 30.3f, 0.3f, 0.8f, ink);
    if (!open) {                                                         /* two flaps, one over the other, and a bow */
        ct_papers(t);
        wd_line(CT_X - 7.6f, 0, CT_X - 5.2f, -27, 0.9f, d); wd_line(CT_X + 7.6f, 0, CT_X + 5.2f, -27, 0.9f, d); for (int k = 0; k < 8; k++) { float u = k / 8.0f, v = (k + 1) / 8.0f; wd_line(CT_X - 5.2f * (1 - u) + 1.9f * sinf(u * 3.0f) + 1.6f * u, -27 + 27 * u, CT_X - 5.2f * (1 - v) + 1.9f * sinf(v * 3.0f) + 1.6f * v, -27 + 27 * v, 0.9f, gr); }
        for (int q = -1; q <= 1; q += 2) { wd_blob_ol(CT_X + q * 2.3f, -12.6f, 2.2f, 1.4f, q * 0.35f, PAL_PAINT(PAINT_ROSE, 2), PAL_PAINT(PAINT_ROSE, 0), WB_OUT); wd_line(CT_X + q * 0.5f, -12, CT_X + q * 1.9f, -8.4f, 0.9f, PAL_PAINT(PAINT_ROSE, 1)); } wd_blob_ol(CT_X, -12.6f, 1.0f, 1.0f, 0, PAL_PAINT(PAINT_ROSE, 1), PAL_PAINT(PAINT_ROSE, 0), WB_OUT);
    }
    for (int k = 0; k < 8; k++) { float u = CT_X - 34 + 8.5f * k; wd_tri(u, -33, u + 8.5f, -33, CT_X, -62, k & 1 ? d : b); }
    wd_line(CT_X - 34, -33, CT_X, -62, 0.9f, ink); wd_line(CT_X + 34, -33, CT_X, -62, 0.9f, ink); wd_line(CT_X, -62, CT_X + 0.1f, -69, 0.9f, ink); { float w = sinf(t * 3.1f); wd_tri(CT_X + 0.3f, -69, CT_X + 0.3f, -64.6f, CT_X + 7 + w, -66.9f + 0.5f * w, PAL_PAINT(PAINT_ROSE, 2)); }
    for (int k = 0; k < 10; k++) wd_blob_ol(CT_X - 30.6f + 6.8f * k, -32.6f, 3.4f, 2.7f, 0, k & 1 ? PAL_PAINT(PAINT_BUBBLEGUM, 2) : PAL_WHITE, PAL_PAINT(PAINT_GRAPE, 0), WB_OUT);
}
static inline void ct_sign(void) { const int w = tk_text_w("CRAFT TENT", 1), x = (int)wd_sx(CT_X) - w / 2, y = (int)wd_sy(-45.5f); tk_rect(x - 5, y - 3, w + 9, 13, FS_INK); tk_rect(x - 4, y - 2, w + 7, 11, PAL_UI_CREAM); tk_frame(x - 4, y - 2, w + 7, 11, PAL_PAINT(PAINT_ROSE, 1)); tk_text(x, y, "CRAFT TENT", PAL_PAINT(PAINT_GRAPE, 0), 1); }
/* somebody we know keeps watch in there tonight, and has said so in crayon */
static inline void ct_card(float t) {
    const int x = (int)wd_sx(CT_X + 16.9f), y = (int)wd_sy(-15.5f) + (sinf(t * 1.3f) > 0.5f ? 1 : 0); wd_line(CT_X + 16.9f, -24, CT_X + 10.1f, -19.5f, 0.35f, PAL_PAINT(PAINT_GRAPE, 1)); wd_line(CT_X + 16.9f, -24, CT_X + 23.7f, -19.5f, 0.35f, PAL_PAINT(PAINT_GRAPE, 1)); wd_blob(CT_X + 16.9f, -24, 0.7f, 0.7f, 0, PAL_PAINT(PAINT_ROSE, 1), 0);
    tk_rect(x - 17, y - 8, 35, 24, PAL_PAINT(PAINT_CARAMEL, 0)); tk_rect(x - 16, y - 7, 33, 22, PAL_WHITE); static const char *const W[2] = { "PIP", "IS IN" }; for (int l = 0; l < 2; l++) { const int n = (int)strlen(W[l]); for (int k = 0; k < n; k++) { char c[2] = { W[l][k], 0 }; if (c[0] != ' ') tk_text(x - n * 3 + k * 6 + 1, y - 5 + l * 10 + ((k * 5 + l) % 3 == 1), c, l ? PAL_PAINT(PAINT_COBALT, 1) : PAL_PAINT(PAINT_CHERRY, 1), 1); } }
}
static inline void ct_ropes(float t, float hum) {
    for (int q = -1; q <= 1; q += 2) for (int k = 0; k < 2; k++) {
        const float x0 = CT_X + q * 33, y0 = -33, x1 = CT_X + q * (k ? 43 : 53), y1 = k ? 11 : 3, v = q < 0 ? hum * sinf(t * 71 + k) : 0; float px = x0, py = y0; for (int i = 1; i <= 8; i++) { float u = i / 8.0f, x = lerp(x0, x1, u) + v * sinf(u * SP_PI), y = lerp(y0, y1, u) + 1.6f * sinf(u * SP_PI); wd_line(px, py, x, y, 0.6f, PAL_PAINT(PAINT_CARAMEL, 2)); px = x; py = y; }
        wd_line(x1 - q * 0.9f, y1 - 2.2f, x1 + q * 0.5f, y1 + 1.6f, 2.0f, FS_INK); wd_line(x1 - q * 0.8f, y1 - 2.0f, x1 + q * 0.4f, y1 + 1.4f, 1.1f, PAL_PAINT(PAINT_CARAMEL, 1));
    }
}
static float ct_lx, ct_ly, ct_lk;
static inline float ct_lamp(float x, float y) { const float dx = (x - ct_lx) / (58 * wd_z), dy = (y - ct_ly) / (47 * wd_z); return ct_lk * (1.22f - 1.15f * sqrtf(dx * dx + dy * dy)); }
static inline float ct_night(float x, float y) { (void)x; return 0.30f + 0.10f * seg(y, 150, 60); }
/* the whole place by night. hum = the ropes on the left shiver */
static inline void ct_place(float t, float cx, float cy, float z, int open, float hum) {
    wd_cam(cx, cy, z); ct_lx = wd_sx(CT_X + 1.5f); ct_ly = wd_sy(-15); ct_lk = ct_flick(t); st_sky(t, ST_NIGHT);
    for (int k = -3; k <= 3; k++) wd_blob(k * 47 + 8, 0, 34, 20 + (k & 1) * 5, 0, PAL_PAINT(PAINT_NAVY, 1), 0);
    for (int k = -5; k <= 5; k++) { float x = k * 21 + (k * k) % 5, y = -10 - (k * k * 3) % 7; wd_line(x, y, x, y + 10, 0.7f, PAL_PAINT(PAINT_GRAPE, 0)); wd_blob(x, y - 2, 3.6f, 4, 0, DK_A[(k + 20) % 5], 0); }
    dk_tent(-62, 0.5f, 1.25f, 3); dk_booth(-35, 1, 0.95f, 2); dk_booth(68, 1, 1.05f, 4);
    hl_begin(); wd_rect(-420, 0, 840, 200, PAL_RAMP(RAMP_GRASS, 4), 0); for (int k = 0; k < 60; k++) { uint32_t h = tk_hash(k * 131u + 7); float x = -90 + (h % 1700) * 0.1f, y = 2 + ((h >> 11) % 280) * 0.1f, r = 0.9f + 0.05f * y; for (int q = -1; q <= 1; q++) wd_line(x + q * 0.7f * r, y, x + q * 1.3f * r, y - (1.5f - 0.4f * abs(q)) * r, 0.35f, PAL_RAMP(RAMP_GRASS, h & 0x800000 ? 6 : 3)); }
    wd_quad(CT_X - 1, 0.5f, CT_X + 3, 0.5f, CT_X + 16, 30, CT_X - 7, 30, PAL_RAMP(RAMP_GRASS, 6), 0); ct_tent(t, open); if (!open) { ct_through(CT_X + 1.5f, -15, 27); ct_card(t); } ct_sign(); ct_ropes(t, hum); fg_light(HL_THINGS, ct_lamp, ct_night, 1);
}
#endif

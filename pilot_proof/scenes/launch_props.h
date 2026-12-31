/* launch_props.h - what the last climb needs (SC54, SC55, SC56): the smallest rocket and the dust on it, the crate with
 * its lid up, the light of the sparkler, and the boards the gust threw out on the grass. Everything is a pure function
 * of its arguments. World units unless a name says "screen". */
#ifndef LAUNCH_PROPS_H
#define LAUNCH_PROPS_H
#include "freeze_set.h"

/* the smallest one. (x, y) = the middle of its body, a = where the nose points; at s = 1 the body is 8 long and 3.4 thick, the stick
 * makes it 15. clean 0..1 = how much of the dust is off, from the nose backwards. Under the dust it is pink */
static inline void lp_rocket(float x, float y, float s, float a, float clean) {
    const float c = cosf(a) * s, d = sinf(a) * s, cut = 7.8f - 13.0f * clean; const int big = wd_z * s > 4.0f;
    const uint8_t dust[3] = { PAL_GRAY_D, PAL_GRAY, PAL_GRAY_L }, pink[3] = { PAL_PAINT(PAINT_ROSE, 1), PAL_PAINT(PAINT_ROSE, 2), PAL_PAINT(PAINT_BUBBLEGUM, 2) };
#define LP(u, v) x + (u) * c - (v) * d, y + (u) * d + (v) * c
#define LC(u, k) ((u) > cut ? pink[k] : dust[k])
    wd_line(LP(-3.6f, 0.9f), LP(-8.0f, 0.9f), 1.0f * s, INK); wd_line(LP(-3.6f, 0.9f), LP(-7.8f, 0.9f), 0.45f * s, clean > 0.9f ? PAL_PAINT(PAINT_CARAMEL, 2) : PAL_GRAY);      /* the stick */
    wd_line(LP(-4.0f, -0.5f), LP(-5.6f, -1.1f), 0.5f * s, INK); wd_line(LP(-5.6f, -1.1f), LP(-6.6f, -0.6f), 0.45f * s, INK);                                          /* the fuse */
    for (int q = -1; q <= 1; q += 2) wd_quad(LP(-4.0f, q * 1.5f), LP(-1.4f, q * 1.5f), LP(-3.0f, q * 3.3f), LP(-4.8f, q * 3.3f), LC(-3.4f, 0), INK);
    wd_quad(LP(-4, -1.9f), LP(4, -1.9f), LP(4, 1.9f), LP(-4, 1.9f), INK, INK);
    for (int k = 0; k < 16; k++) { float u = -3.8f + k * 0.475f, w = u + 0.5f; int band = (k == 2 || k == 13); wd_quad(LP(u, -1.6f), LP(w, -1.6f), LP(w, 1.6f), LP(u, 1.6f), band ? LC(u, 0) : LC(u, 1), 0); if (!band) wd_quad(LP(u, -1.3f), LP(w, -1.3f), LP(w, -0.4f), LP(u, -0.4f), LC(u, 2), 0); }
    wd_tri(LP(3.6f, -2.5f), LP(3.6f, 2.5f), LP(8.4f, 0), INK); wd_tri(LP(4.0f, -1.8f), LP(4.0f, 1.8f), LP(7.5f, 0), LC(5.2f, 0)); wd_tri(LP(4.0f, -1.5f), LP(4.0f, -0.2f), LP(6.6f, -0.2f), LC(5.2f, 1));
    if (big) {                                                          /* stencilled like the lid: the little rocket */
        const uint8_t st = clean > 0.6f ? PAL_PAINT(PAINT_MAGENTA, 0) : PAL_GRAY_D; wd_quad(LP(-1.6f, 0.05f), LP(0.9f, 0.05f), LP(0.9f, 0.95f), LP(-1.6f, 0.95f), st, 0); wd_tri(LP(0.9f, -0.25f), LP(0.9f, 1.25f), LP(2.2f, 0.5f), st); wd_quad(LP(-2.6f, 0.38f), LP(-1.9f, 0.38f), LP(-1.9f, 0.62f), LP(-2.6f, 0.62f), st, 0);
    }
#undef LC
#undef LP
}
/* the light of the sparkler, white and gold: under whoever stands in it. k = how big it is just now */
static inline void lp_light(float x, float y, float k) {
    nf_halo(x, y, 14 * k, 48 * k, PAL_RAMP(RAMP_WOOD, 1), 0.8f); nf_halo(x, y, 8 * k, 30 * k, PAL_RAMP(RAMP_WOOD, 3), 0.7f); nf_halo(x, y, 3 * k, 15 * k, PAL_PAINT(PAINT_HONEY, 0), 0.75f); nf_halo(x, y, 1.5f * k, 8 * k, PAL_PAINT(PAINT_HONEY, 1), 0.7f);
}
/* it never burns twice the same: the size of the light, from the clock */
static inline float lp_flick(float t) { float u = t * 7.5f, n = floorf(u), a = (float)(tk_hash((uint32_t)(int)n * 97u + 5u) % 100), b = (float)(tk_hash((uint32_t)((int)n + 1) * 97u + 5u) % 100); return 0.965f + 0.0007f * (a + (b - a) * (u - n)); }
/* sparks that fly off and fall. t0 = when it caught */
static inline void lp_sparks(float x, float y, float t, float t0, float s) {
    for (int k = 0; k < 14; k++) {
        float per = 0.42f, off = k * per / 14, a = t - t0 - off; if (a < 0) continue; int n = (int)floorf(a / per); float u = a / per - n; uint32_t h = tk_hash((uint32_t)(n * 41 + k * 13 + 7)); float b = (h % 628) * 0.01f, v = (5.0f + (h >> 10) % 60 * 0.1f) * s;
        float px = x + cosf(b) * v * u, py = y + sinf(b) * v * u + 5.0f * s * u * u; if (u > 0.92f) continue; wd_blob(px, py, 0.34f * s * (1.2f - u), 0.34f * s * (1.2f - u), 0, u < 0.35f ? PAL_WHITE : k & 1 ? PAL_PAINT(PAINT_LEMON, 2) : PAL_UI_GOLD, 0);
    }
}
/* where the gust threw them (SC32): out on the grass, on the side of the Wall */
static inline void lp_boards(void) { gt_board(92, 9, 34, 0.10f, 3.2f); gt_board(108, 2, 30, -0.30f, 3.0f); gt_board(86, 19, 25, -0.16f, 3.4f); }

/* the crate with its lid up. Before set_crate: lp_lid(open), lp_inside(open); after it: lp_straw_edge(). (x, y) = the middle of its foot as in
 * set_crate. open 0..1 = shut .. standing. We see the lid from below */
static inline float lp_lid_y(float y, float open) { return y - 20 - 21.0f * sinf(open * 1.72f) * (1 - 0.10f * open); }          /* where its front edge is: there a paw holds it */
static inline void lp_lid(float x, float y, float open) {
    if (open <= 0) return;
    const float a = open * 1.72f, fy = lp_lid_y(y, open), hy = y - 23.6f, w = 17 + 0.9f * sinf(a), hw = 15.4f; const uint8_t p0 = PAL_PAINT(PAINT_CHOCOLATE, 1), p1 = PAL_PAINT(PAINT_CHOCOLATE, 2), l = PAL_PAINT(PAINT_CARAMEL, 0);
    wd_quad(x - w, fy, x + w, fy, x + hw, hy, x - hw, hy, p1, INK); for (int k = 1; k < 4; k++) { float u = k / 4.0f; wd_line(x + lerp(-w, -hw, u), lerp(fy, hy, u), x + lerp(w, hw, u), lerp(fy, hy, u) + 0.01f, 0.35f, p0); }
    for (int q = -1; q <= 1; q += 2) wd_quad(x + q * w * 0.66f - 1.3f, fy, x + q * w * 0.66f + 1.3f, fy, x + q * hw * 0.66f + 1.2f, hy, x + q * hw * 0.66f - 1.2f, hy, l, INK);
    wd_quad(x - w, fy - 1.5f, x + w, fy - 1.5f, x + w, fy, x - w, fy, PAL_PAINT(PAINT_CARAMEL, 1), INK);
}
static inline void lp_inside(float x, float y, float open) {
    const int cut = open < 0.6f; if (cut) sp_save();
    wd_quad(x - 15.6f, y - 23.6f, x + 15.6f, y - 23.6f, x + 17, y - 19.6f, x - 17, y - 19.6f, PAL_PAINT(PAINT_JET, 1), INK);
    for (int k = 0; k < 46; k++) { uint32_t h = tk_hash(k * 71u + 9); float u = -15 + (h % 300) * 0.1f, v = y - 20.2f - (h >> 9) % 24 * 0.1f; wd_line(x + u, v, x + u + (int)((h >> 15) % 5) - 2, v - 1.2f - (h >> 19) % 12 * 0.1f, 0.4f, PAL_PAINT(k % 3 ? PAINT_HONEY : PAINT_CARAMEL, k % 3 == 1 ? 1 : 0)); }
    static const float R[5][3] = { { -10, -1.35f, 1.25f }, { -4, -1.75f, 1.0f }, { 3.4f, -1.45f, 1.35f }, { 8.6f, -1.1f, 1.1f }, { 12.4f, -1.8f, 0.9f } };       /* noses of the big ones */
    for (int k = 0; k < 5; k++) { float bx = x + R[k][0], by = y - 19.6f, c = cosf(R[k][1]), d = sinf(R[k][1]), L = 5.5f * R[k][2], w = 1.55f * R[k][2]; wd_tube(bx, by, bx + c * L, by + d * L, w, w, INK, PAL_GRAY_D, PAL_GRAY, PAL_GRAY_L); wd_tri(bx + c * L - d * w * 1.3f, by + d * L + c * w * 1.3f, bx + c * L + d * w * 1.3f, by + d * L - c * w * 1.3f, bx + c * (L + 3.0f), by + d * (L + 3.0f), INK); }
    if (cut) { int e = (int)wd_sy(lp_lid_y(y, open) + 0.6f); sp_only(0, e, TW, TH - e); }                        /* what the lid still covers */
}
static inline void lp_straw_edge(float x, float y) { for (int k = 0; k < 13; k++) { uint32_t h = tk_hash(k * 37u + 3); float u = -15.5f + k * 2.5f + (h % 10) * 0.1f; wd_line(x + u, y - 20.2f, x + u + ((int)(h >> 5) % 5 - 2) * 0.7f, y - 18.4f + (h >> 9) % 16 * 0.1f, 0.42f, PAL_PAINT(PAINT_HONEY, k & 1)); } }
/* old dust: a cloud that jumps up, rolls outwards, thins and is gone. age in seconds; wide = how far it goes to the sides, high = how far up */
static inline void lp_dust(float x, float y, float age, float wide, float high, int n) {
    if (age < 0 || age > 1.3f) return;
    for (int o = 0; o < 2; o++) for (int k = 0; k < n; k++) {
        uint32_t h = tk_hash(k * 83u + 29); float u = ((h % 1000) * 0.002f - 1) * 0.9f, v = (age - (h >> 10) % 100 * 0.0012f) / (0.62f + (h >> 17) % 100 * 0.005f); if (v <= 0 || v >= 1) continue;
        float e = 1 - (1 - v) * (1 - v) * (1 - v), q = 1 - 0.55f * fabsf(u), r = (0.9f + (h >> 24) % 60 * 0.03f) * (0.45f + 0.9f * e) * (1 - v * v * v), px = x + u * wide * (0.45f + 0.65f * e), py = y - high * q * (0.25f + (h >> 5) % 100 * 0.0085f) * e + 1.5f * v * v; if (r < 0.22f) continue;
        if (!o) nf_halo(px, py, 0.5f * r, 1.75f * r, PAL_GRAY_D, 0.85f * (1 - 0.6f * v)); else nf_halo(px - 0.2f * r, py - 0.3f * r, 0.2f * r, 1.15f * r, k & 1 ? PAL_GRAY_L : PAL_GRAY, 0.75f * (1 - 0.7f * v));      /* thin at the edges: it is dust, not stones */
    }
}
#endif

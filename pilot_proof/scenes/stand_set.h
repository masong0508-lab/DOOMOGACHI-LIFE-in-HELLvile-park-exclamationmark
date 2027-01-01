/* stand_set.h - THE BANDSTAND on Midsummer evening: SC21 (18:00, dusk), SC25 (20:00) and
 * SC26 (21:00). It is the stage of the cold open (sets.c): the posts, the banner and the
 * boards stand in the same places. What is new is the hour: lanterns on the north half,
 * and none on the south. The light stops at the middle post.
 * Nothing here has a memory: a frame can be drawn alone. t is in seconds. */
#ifndef PILOT_STAND_SET_H
#define PILOT_STAND_SET_H
#include "fair_set.h"
#include "sets.h"
#include <string.h>
enum { ST_DUSK, ST_NIGHT };
#define ST_FLOOR (-10.0f)                /* the stage                                  */
#define ST_CURB  (-14.0f)                /* the top of the striped curb along its edge */
static inline uint8_t st_c(int hour, uint8_t dusk, uint8_t night) { return hour ? night : dusk; }

/* the sky: lavender into rose, or stars. No moon, and nothing else up there */
static inline void st_sky(float t, int hour) {
    static const uint8_t d[] = { PAL_PAINT(PAINT_LAVENDER, 1), PAL_PAINT(PAINT_LAVENDER, 2), PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_RAMP(RAMP_PEACH, 6) };
    static const uint8_t n[] = { PAL_PAINT(PAINT_NAVY, 0), PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_GRAPE, 0), PAL_PAINT(PAINT_GRAPE, 0) };
    tk_vgrad(0, 0, TW, TH, hour ? n : d, 4);
    float p = wd_cx * 0.85f;
    if (!hour) for (int k = 0; k < 7; k++) { float x = p - 170 + k * 56, y = -92 + (k * 23) % 38; wd_blob(x, y, 19, 2.3f, 0, PAL_PAINT(PAINT_BUBBLEGUM, 2), 0); wd_blob(x + 9, y - 1.8f, 11, 2.3f, 0, PAL_PAINT(PAINT_BUBBLEGUM, 2), 0); }
    else for (int k = 0; k < 90; k++) {
        uint32_t h = tk_hash(k * 7919u + 11); int x = (int)(h % (TW + 40)) - 20 - (int)(wd_cx * wd_z * 0.06f), y = (int)((h >> 9) % 118) - (int)((wd_cy + 40) * wd_z * 0.06f);
        int on = (h >> 20) % 7 ? 1 : ((int)(t * 1.5f + (h >> 24)) & 3) != 0;
        if (on) tk_px(x, y, (h >> 17) % 4 ? PAL_PAINT(PAINT_LAVENDER, 1) : PAL_WHITE);
    }
}
/* hills, lollipop trees, the fair going on behind, and at the right the Wall */
static inline void st_far(float t, int hour) {
    float p8 = wd_cx * 0.55f, p6 = wd_cx * 0.35f; uint8_t h0 = st_c(hour, PAL_PAINT(PAINT_MINT, 2), PAL_PAINT(PAINT_NAVY, 1)), h1 = st_c(hour, PAL_RAMP(RAMP_MINT, 6), PAL_PAINT(PAINT_TEAL, 0));
    for (int k = -5; k <= 5; k++) wd_blob(p8 + k * 52 + 14, 2, 40, 34 + (k & 1) * 7, 0, h0, 0);
    for (int k = -9; k <= 9; k++) { float x = p8 + k * 19 + (k * k) % 5, y = -23 - (k * k * 3) % 7; wd_line(x, y, x, y + 9, 0.7f, st_c(hour, PAL_WHITE, PAL_PAINT(PAINT_GRAPE, 1))); wd_blob(x, y - 2.0f, 3.6f, 4.0f, 0, hour ? wd_dk(wd_dk(FS_COL[(k + 20) % 5])) : FS_PALE[(k + 20) % 5], 0); }
    fs_wall(p6 + 104, p6 + 330, -4, 62, hour);
    for (int k = -5; k <= 3; k++) wd_blob(p6 + k * 44, 2, 30, 23 + ((k * k) % 3) * 3, 0, h1, 0);
    /* the rest of the fair, off to the left: tents with their lanterns lit */
    for (int k = 0; k < 4; k++) { float x = p6 - 118 - k * 30; uint8_t c = hour ? wd_dk(FS_COL[(k * 2) % 5]) : FS_PALE[(k * 2) % 5]; fs_tent(x, -5, 1.35f + 0.15f * (k & 1), c); }
    fs_string(p6 - 230, -52, -74, -72, 7, 11, 1.9f, t, 3, 1);
}
/* the ground in front. The nearer it is, the wider the boards */
static inline void st_ground(int hour) {
    uint8_t a = st_c(hour, PAL_RAMP(RAMP_PEACH, 6), PAL_RAMP(RAMP_PEACH, 3)), b = st_c(hour, PAL_RAMP(RAMP_PEACH, 5), PAL_RAMP(RAMP_PEACH, 2));
    wd_rect(-420, -2, 840, 300, a, 0);
    for (int j = 1; j < 9; j++) wd_line(-420, j * 8.0f + j * j * 0.9f - 2, 420, j * 8.0f + j * j * 0.9f - 2, 0.35f, b);
    for (int i = -20; i <= 20; i++) wd_line(i * 20.0f, -2, i * 33.0f, 110, 0.3f, b);
}
static inline void st_post(float x, int lit, int hour) {
    uint8_t w = lit ? PAL_WHITE : hour ? PAL_PAINT(PAINT_LAVENDER, 0) : PAL_PAINT(PAINT_LAVENDER, 2), p = lit ? PAL_PAINT(PAINT_BUBBLEGUM, 1) : hour ? PAL_PAINT(PAINT_GRAPE, 1) : PAL_PAINT(PAINT_ROSE, 1);
    wd_rect(x - 2.6f, -78, 5.2f, 68, w, lit ? PAL_PAINT(PAINT_ROSE, 0) : PAL_PAINT(PAINT_GRAPE, 0));
    for (int k = 0; k < 9; k++) { float y = -76 + k * 7.4f; wd_quad(x - 2.4f, y + 2, x + 2.4f, y, x + 2.4f, y + 2.6f, x - 2.4f, y + 4.6f, p, 0); }
}
/* the south half: boarded up, all the way. Nobody has hung a lantern on it */
static inline void st_planks(int hour) {
    int d = hour ? 2 : 0; const uint8_t o = PAL_RAMP(RAMP_WOOD, hour ? 0 : 1);
    wd_rect(3, -74, 68, 64, o, 0);
    for (int k = 0; k < 8; k++) {
        float y = -73.4f + k * 8.0f, g = (k * 5) % 3 * 0.35f; uint8_t c = PAL_RAMP(RAMP_WOOD, (k & 1 ? 3 : 4) - d);
        wd_quad(4, y + g, 70, y, 70, y + 7.0f, 4, y + 7.0f + g * 0.4f, c, 0); wd_line(4, y + g + 0.4f, 70, y + 0.4f, 0.4f, wd_lt(c));
        for (int q = 0; q < 3; q++) { float gx = 14 + ((k * 23 + q * 19) % 46); wd_line(gx, y + 2.4f + q, gx + 7 + (k + q) % 4 * 2, y + 2.5f + q, 0.3f, wd_dk(c)); }      /* the grain */
        for (int q = 0; q < 2; q++) wd_blob(q ? 66.5f : 7.5f, y + 3.6f, 0.8f, 0.8f, 0, PAL_GRAY_D, 0);
    }
    for (int q = 0; q < 2; q++) {
        float xa = q ? 67 : 7, xb = q ? 7 : 67; uint8_t c = PAL_RAMP(RAMP_WOOD, 3 - (d ? 1 : 0));
        wd_line(xa, -71, xb, -13, 6.0f, o); wd_line(xa, -71, xb, -13, 4.6f, c); wd_line(xa, -72.2f, xb, -14.2f, 0.8f, wd_lt(c));
        for (int e = 0; e < 2; e++) wd_blob(e ? xb : xa, e ? -13.5f : -70.5f, 1.0f, 1.0f, 0, PAL_GRAY, 0);
    }
    /* the light runs out along it: a shade darker, and another, with a ragged edge on every plank */
    for (int e = 0; e < 2; e++) for (int k = 0; k < 8; k++) {
        int a = (int)wd_sx(24 + e * 22 + ((k * 7 + e * 3) % 5) * 1.6f), b = (int)wd_sx(70), y0 = (int)wd_sy(-73.4f + k * 8.0f), y1 = (int)wd_sy(-65.4f + k * 8.0f);
        for (int y = y0 < 0 ? 0 : y0; y < y1 && y < TH; y++) for (int x = a < 0 ? 0 : a; x < b && x < TW; x++) tk_fb[y][x] = wd_dk(tk_fb[y][x]);
    }
}
/* the platform, its skirt with bunting, and the steps of light along the edge */
static inline void st_platform(int hour) {
    uint8_t top = st_c(hour, PAL_RAMP(RAMP_WOOD, 6), PAL_RAMP(RAMP_WOOD, 5)), line = wd_dk(top), sk = st_c(hour, PAL_PAINT(PAINT_ROSE, 1), PAL_PAINT(PAINT_ROSE, 0));
    wd_rect(-93, ST_FLOOR, 186, 4.2f, top, FS_INK); for (int k = -11; k <= 11; k++) wd_line(k * 8.2f, ST_FLOOR, k * 8.6f, ST_FLOOR + 4.2f, 0.3f, line);
    wd_rect(2, ST_FLOOR, 91, 4.2f, PAL_RAMP(RAMP_WOOD, hour ? 2 : 4), FS_INK);
    wd_rect(-93, -5.8f, 186, 7.8f, sk, FS_INK); wd_rect(2, -5.8f, 91, 7.8f, wd_dk(wd_dk(PAL_RAMP(RAMP_WOOD, hour ? 3 : 4))), FS_INK);
    for (int k = 0; k < 14; k++) { float x = -92.4f + k * 6.75f; uint8_t c = FS_COL[k % 5]; wd_tri(x, -5.4f, x + 6.75f, -5.4f, x + 3.4f, 0.4f, hour ? wd_dk(c) : c); }
    wd_line(-93, -5.5f, 2, -5.5f, 0.7f, PAL_WHITE);
}
static inline void st_roof(float t, int hour) {
    uint8_t a = st_c(hour, PAL_UI_CREAM, PAL_PAINT(PAINT_LAVENDER, 1)), b = st_c(hour, PAL_PAINT(PAINT_BUBBLEGUM, 2), PAL_PAINT(PAINT_ROSE, 0));
    for (int i = 0; i < 12; i++) { float xa = -90 + i * 15.0f; int s = xa >= -1; uint8_t c = i & 1 ? a : b; if (s) c = wd_dk(wd_dk(c)); wd_tri(xa, -78, xa + 15, -78, 0, -116, c); }
    wd_line(0, -116, 0, -126, 0.8f, PAL_RAMP(RAMP_WOOD, 2)); wd_blob_ol(0, -117, 2.6f, 2.6f, 0, PAL_UI_GOLD, FS_INK, WB_OUT | WB_SHADE); { float fl = sinf(t * 4.5f); wd_tri(0, -126, 0, -121, 8 + fl * 1.5f, -123.5f + fl, PAL_PAINT(PAINT_BUBBLEGUM, 1)); }
    for (int i = 0; i < 18; i++) { float x = -87 + i * 10.25f; uint8_t c = i & 1 ? a : PAL_PAINT(PAINT_BUBBLEGUM, 1); if (x > 0) c = wd_dk(c); wd_blob_ol(x, -78, 5.2f, 3.6f, 0, c, PAL_PAINT(PAINT_ROSE, 0), WB_OUT | WB_SHADE); }
}
/* the lanterns: on the north half only. n = how many of the eight are lit */
static inline void st_lanterns(float t, int hour, float lean) {
    for (int i = 0; i < 16; i++) { float u = i / 16.0f, v = (i + 1) / 16.0f; wd_line(-72 + 72 * u, -72 + 20 * u * (1 - u), -72 + 72 * v, -72 + 20 * v * (1 - v), 0.35f, PAL_PAINT(PAINT_CHOCOLATE, 0)); }
    for (int i = 0; i < 7; i++) {
        float u = (i + 0.5f) / 7, x = -72 + 72 * u + 0.4f * sinf(t * 1.7f + i * 1.3f) + lean, y = -72 + 20 * u * (1 - u) + 4.2f; uint8_t c = FS_COL[(i * 2 + 2) % 5];
        if (hour) wd_blob(x, y, 4.7f, 5.1f, 0, PAL_PAINT(PAINT_HONEY, 1), 0);
        wd_blob(x, y, 4.0f, 4.3f, 0, PAL_PAINT(PAINT_LEMON, 2), 0); wd_blob_ol(x, y, 2.5f, 3.1f, 0, c, wd_dk(wd_dk(c)), WB_OUT | WB_SHADE); wd_rect(x - 1.0f, y - 3.9f, 2.0f, 0.9f, PAL_PAINT(PAINT_CHOCOLATE, 0), 0);
        wd_blob(x, y + 0.3f, 0.9f, 1.3f, 0, PAL_PAINT(PAINT_LEMON, 2), 0);
    }
}
/* ... and after the gust of SC32: what is left of each board at its two nails, one that still hangs, and the crate that was behind them. The night
 * goes right through the stage now */
static inline void st_gap(int hour) {
    static const float A[8] = { 7.5f, 3.0f, 0, 5.5f, 2.0f, 0, 9.0f, 4.0f }, B[8] = { 2.5f, 8.0f, 4.0f, 0, 6.5f, 3.0f, 0, 10.5f }; const int dn = hour ? 2 : 0; const uint8_t o = PAL_RAMP(RAMP_WOOD, hour ? 0 : 1);
    for (int k = 0; k < 8; k++) for (int q = 0; q < 2; q++) {
        const float n = q ? B[k] : A[k], y = -73.4f + k * 8.0f, d = q ? -1.0f : 1.0f, x = q ? 70.0f : 4.0f; const uint8_t c = PAL_RAMP(RAMP_WOOD, (k & 1 ? 3 : 4) - dn); if (n <= 0) continue;
        wd_quad(x, y, x + d * n, y + 1.0f, x + d * n * 0.8f, y + 7.0f, x, y + 7.0f, c, o); wd_tri(x + d * n * 0.9f, y + 1.2f, x + d * n * 0.9f, y + 3.6f, x + d * (n + 3.2f), y + 1.9f, c); wd_tri(x + d * n * 0.8f, y + 4.4f, x + d * n * 0.8f, y + 6.8f, x + d * (n + 1.9f), y + 6.4f, c); wd_blob(x + d * 3.5f, y + 3.6f, 0.8f, 0.8f, 0, PAL_GRAY_D, 0);
    }
    wd_quad(66.5f, -52.5f, 69.0f, -51.0f, 58.0f, -30.5f, 54.5f, -32.0f, PAL_RAMP(RAMP_WOOD, 4 - dn), o); set_crate(37, ST_FLOOR, 1, hour);
}
enum { ST_NOBALLOON = 1, ST_NOROOF = 2, ST_NOLAMPS = 4, ST_OPEN = 8 };
/* everything behind the people on the stage */
static inline void st_stand(float t, int hour, int o) {
    st_sky(t, hour); st_far(t, hour); st_ground(hour);
    if (!(o & ST_NOROOF)) st_roof(t, hour);
    if (o & ST_OPEN) { st_platform(hour); st_gap(hour); } else { st_planks(hour); st_platform(hour); } st_post(-74, 1, hour); st_post(74, 0, hour); st_post(0, 1, hour);
    Banner b = { 0 }; set_banner(t * 30, &b, 0);
    if (!(o & ST_NOLAMPS)) st_lanterns(t, hour, 0);
    if (!(o & ST_NOBALLOON)) set_balloon(BAL_X, N_CY - 2, -0.15f, 1 + 0.02f * sinf(t * 6), 0.02f * sinf(t * 3), BAL_X + 2.5f, BAN_Y1 - 1, t * 30);
}
/* the striped curb along the edge of the north half: in front of whoever stands on the stage */
static inline void st_curb(int hour) {
    wd_rect(-72, ST_CURB, 72, 6.2f, PAL_WHITE, FS_INK);
    for (int k = 0; k < 9; k++) wd_quad(-70.6f + k * 8, ST_CURB + 0.4f, -66.6f + k * 8, ST_CURB + 0.4f, -67.6f + k * 8, ST_CURB + 5.8f, -71.6f + k * 8, ST_CURB + 5.8f, PAL_PAINT(PAINT_ROSE, hour ? 0 : 1), 0);
    wd_line(-72, ST_CURB + 0.6f, 0, ST_CURB + 0.6f, 0.5f, PAL_WHITE);
    for (int k = 0; k < 9; k++) { float x = -68 + k * 8; if (hour) wd_blob(x, ST_CURB + 6.4f, 3.0f, 2.0f, 0, PAL_PAINT(PAINT_HONEY, 1), 0); wd_blob_ol(x, ST_CURB + 6.4f, 1.7f, 1.2f, 0, PAL_PAINT(PAINT_LEMON, 2), PAL_PAINT(PAINT_HONEY, 0), WB_OUT); }      /* footlights */
}
/* one neighbour in front of us, from behind: ears, a head, shoulders, and something on the head now and then.
 * c 0..1 = paws in the air; look = where the head turns, -1..1 */
static inline void st_head(float t, float x, float y, float s, int id, float c, float look, int hour) {
    static const uint8_t F[6] = { PAL_PAINT(PAINT_CARAMEL, 1), PAL_PAINT(PAINT_BONE, 1), PAL_PAINT(PAINT_HONEY, 1), PAL_PAINT(PAINT_LAVENDER, 1), PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_ROSE, 1) };
    static const uint8_t O[5] = { PAL_PAINT(PAINT_TEAL, 0), PAL_PAINT(PAINT_GRAPE, 1), PAL_PAINT(PAINT_ROSE, 0), PAL_PAINT(PAINT_HONEY, 0), PAL_PAINT(PAINT_MINT, 0) };
    uint8_t f = F[(id * 5) % 6], o = O[(id * 2) % 5], h1 = FS_COL[(id * 3 + 1) % 5], h2 = FS_COL[(id * 3 + 3) % 5]; if (hour) { f = wd_dk(f); o = wd_dk(o); h1 = wd_dk(h1); h2 = wd_dk(h2); }
    int kind = id % 4, on = (id * 7 + 2) % 6; float b = 1.5f * c * fabsf(sinf(t * 9 + id * 0.9f)), idle = 0.5f * sinf(t * 1.6f + id * 2.1f), a = 0.09f * look + 0.03f * idle, hx = x + (1.7f * look + 0.4f * idle) * s, hy = y - 14 * s - b * s;
#define HX(u, v) hx + ((u) * cosf(a) - (v) * sinf(a)) * s, hy + ((u) * sinf(a) + (v) * cosf(a)) * s
    for (int q = -1; q <= 1; q += 2) if (c > 0.02f && ((id + q) % 3)) { float px = x + q * (8.0f + 1.2f * sinf(t * 7 + id)) * s, py = y - (4 + 22 * c + b) * s; wd_line(x + q * 5 * s, y - 5 * s, px, py, 4.0f * s, FS_INK); wd_line(x + q * 5 * s, y - 5 * s, px, py, 3.2f * s, o); wd_blob_ol(px, py, 2.5f * s, 2.4f * s, 0, f, FS_INK, WB_OUT | WB_SHADE); }
    wd_blob_ol(x, y - (2.5f + b * 0.5f) * s, 7.0f * s, 9 * s, 0, o, FS_INK, WB_OUT | WB_SHADE);
    for (int q = -1; q <= 1; q += 2) {                                         /* bunny, bear, cat, or a floppy pup */
        if (kind == 0) wd_blob_ol(HX(q * 3.8f, -11.5f), 2.2f * s, 6.6f * s, a + q * 0.13f, f, FS_INK, WB_OUT | WB_SHADE);
        else if (kind == 1) wd_blob_ol(HX(q * 5.2f, -5.4f), 2.7f * s, 2.6f * s, a, f, FS_INK, WB_OUT | WB_SHADE);
        else if (kind == 2) { wd_tri(HX(q * 6.8f, -2.5f), HX(q * 1.6f, -6.4f), HX(q * 6.6f, -11.4f), FS_INK); wd_tri(HX(q * 6.0f, -3.2f), HX(q * 2.4f, -6.0f), HX(q * 6.0f, -10.0f), f); }
    }
    wd_blob_ol(hx, hy, 7.3f * s, 6.8f * s, a, f, FS_INK, WB_OUT | WB_SHADE);
    if (kind == 3) for (int q = -1; q <= 1; q += 2) wd_blob_ol(HX(q * 7.0f, 0.2f), 2.3f * s, 4.6f * s, a - q * 0.22f, wd_dk(f), FS_INK, WB_OUT | WB_SHADE);
    if (on == 0) { wd_tri(HX(-3.4f, -5.6f), HX(3.4f, -5.6f), HX(0.3f, -14.6f), FS_INK); wd_tri(HX(-2.7f, -6.0f), HX(2.7f, -6.0f), HX(0.3f, -13.4f), h1); wd_line(HX(-1.9f, -8.0f), HX(1.5f, -9.4f), 0.9f * s, h2); wd_blob_ol(HX(0.3f, -14.4f), 1.3f * s, 1.3f * s, 0, PAL_WHITE, FS_INK, WB_OUT); }      /* a party hat */
    else if (on == 1) { for (int q = -1; q <= 1; q += 2) wd_blob_ol(HX(q * 2.2f, -6.6f), 2.1f * s, 1.5f * s, a + q * 0.4f, h1, FS_INK, WB_OUT | WB_SHADE); wd_blob_ol(HX(0, -6.6f), 0.9f * s, 0.9f * s, 0, h1, FS_INK, WB_OUT); }                               /* a bow */
    else if (on == 2) { wd_blob_ol(HX(0, -5.0f), 7.0f * s, 2.0f * s, a, PAL_PAINT(PAINT_HONEY, hour ? 1 : 2), FS_INK, WB_OUT); wd_blob_ol(HX(0, -7.4f), 4.4f * s, 3.0f * s, a, PAL_PAINT(PAINT_HONEY, hour ? 1 : 2), FS_INK, WB_OUT | WB_SHADE); wd_line(HX(-4.2f, -6.0f), HX(4.2f, -6.0f), 1.1f * s, h2); }      /* a straw hat */
    else if (on == 3) for (int q = -1; q <= 1; q++) wd_blob_ol(HX(q * 1.7f, -6.7f - (q == 0)), 1.5f * s, 2.0f * s, a + q * 0.5f, f, FS_INK, WB_OUT | WB_SHADE);                                                       /* a tuft */
#undef HX
}
/* a row of them. up = how far the cheer has got, one after the other; skip = leave a gap at this x (or a number far off) */
static inline void st_heads(float t, float y, float s, float x0, float x1, int n, int seed, float up, float look, int hour, float skip) {
    for (int i = 0; i < n; i++) {
        int id = i + seed; float k = 0.92f + 0.05f * ((id * 3) % 4), x = x0 + (x1 - x0) * (i + 0.5f) / n + ((id * 7) % 5 - 2) * 0.8f * s; if (fabsf(x - skip) < 11 * s) continue;
        st_head(t, x, y + ((id * 5) % 4) * 1.3f * s, s * k, id, wd_clamp01(up * 1.6f - 0.09f * ((id * 3) % 7)), look, hour);
    }
}
/* a spotlight: inside the ellipse (screen pixels) the picture stays, outside every colour goes one shade down */
static inline void st_spot(float cx, float cy, float rx, float ry) {
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) { float a = (i - cx) / rx, b = (j - cy) / ry; if (a * a + b * b > 1) tk_fb[j][i] = wd_dk(tk_fb[j][i]); }
}
#endif

/* night_set.h - THE FUN FAIR AFTER DARK: SC23 (19:40) and SC24 (19:55). The tents and stalls of
 * fair_set.h with their lamps on, the teacups turning, and lantern strings; the light lies in pools on
 * the boards. At the right the Wall, where the lanterns stop.
 * The prop that matters lives here too: Sunny's pink "1" on a lantern, with a crayon tag that says
 * LOST PROPERTY. SC25 sees it from the bandstand, SC32 loses it, the last button of the show drops it.
 * Nothing here has a memory: a frame can be drawn alone. t is in seconds. */
#ifndef PILOT_NIGHT_SET_H
#define PILOT_NIGHT_SET_H
#include "arrival.h"
#include "stand_set.h"
#include "story_props.h"

#define NF_FAR (-8.0f)                   /* where the boards begin */
enum { NF_WALL = 1, NF_NOFOLK = 2, NF_NOCUPS = 4 };
static float nf_wall_x = 40;             /* where the Wall begins, right of the middle (its layer follows the camera at 0.6) */
static float nf_gap_a = 1, nf_gap_b = 0; /* no neighbour stands between these two x: a face or a prop is in front of that place */

/* lamplight in the air: a soft edge, dithered like the sky. r0 = where it starts to thin out, r1 = where it ends (world units) */
static inline void nf_halo(float x, float y, float r0, float r1, uint8_t c, float full) {
    static const uint8_t B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    float cx = wd_sx(x), cy = wd_sy(y), R0 = r0 * wd_z, R1 = r1 * wd_z; int a = (int)(cx - R1), b = (int)(cx + R1) + 1, y0 = (int)(cy - R1), y1 = (int)(cy + R1) + 1;
    for (int j = y0 < 0 ? 0 : y0; j <= y1 && j < TH; j++) for (int i = a < 0 ? 0 : a; i <= b && i < TW; i++) {
        float d = sqrtf((i + 0.5f - cx) * (i + 0.5f - cx) + (j + 0.5f - cy) * (j + 0.5f - cy)); if (d >= R1) continue;
        float u = d <= R0 ? 1 : 1 - (d - R0) / (R1 - R0); if (u * full * 16 > B[(j & 3) * 4 + (i & 3)] + 0.5f) tk_fb[j][i] = c;
    }
}

/* a tent with a lamp in it: the door shines, the canvas glows a little */
static inline void nf_tent(float x, float y, float s, int k) {
    const uint8_t c = wd_dk(FS_COL[k % 5]), w = PAL_PAINT(PAINT_LAVENDER, 1);
    for (int i = 0; i < 6; i++) wd_quad(x + (-9 + i * 3) * s, y - 14 * s, x + (-6 + i * 3) * s, y - 14 * s, x + (-6 + i * 3) * 1.1f * s, y, x + (-9 + i * 3) * 1.1f * s, y, i & 1 ? w : c, 0);
    wd_tri(x - 3.4f * s, y, x + 3.4f * s, y, x, y - 13 * s, PAL_PAINT(PAINT_HONEY, 1)); wd_tri(x - 1.8f * s, y, x + 1.8f * s, y, x, y - 9 * s, PAL_PAINT(PAINT_LEMON, 2));
    for (int i = 0; i < 6; i++) wd_tri(x + (-11 + i * 3.67f) * s, y - 13.5f * s, x + (-7.33f + i * 3.67f) * s, y - 13.5f * s, x, y - 27 * s, i & 1 ? w : c);
    wd_line(x, y - 27 * s, x, y - 31 * s, 0.5f, PAL_PAINT(PAINT_GRAPE, 0)); wd_tri(x, y - 31 * s, x, y - 28.4f * s, x + 4 * s, y - 29.7f * s, c);
}
/* a stall, lit from inside: what is on the counter stands dark against the lamp */
static inline void nf_booth(float x, float y, float s, int k) {
    const uint8_t c = FS_COL[k % 5], d = wd_dk(c), q = wd_dk(d), h = PAL_PAINT(PAINT_HONEY, 1);
    wd_rect(x - 8 * s, y - 16 * s, 16 * s, 16 * s, h, 0); wd_blob(x, y - 9.5f * s, 6.2f * s, 3.4f * s, 0, PAL_PAINT(PAINT_LEMON, 1), 0); wd_blob(x, y - 9.7f * s, 3.4f * s, 2.0f * s, 0, PAL_PAINT(PAINT_LEMON, 2), 0);
    if (wd_z * s > 1.6f) for (int i = 0; i < 4; i++) { float u = x + (-5.4f + i * 3.6f) * s; uint8_t p = wd_dk(FS_COL[(k + i + 1) % 5]); if ((i + k) & 1) wd_blob(u, y - 7.4f * s, 1.3f * s, 1.5f * s, 0, p, 0); else wd_rect(u - 1.1f * s, y - 8.6f * s, 2.2f * s, 2.8f * s, p, 0); }
    wd_rect(x - 8 * s, y - 6 * s, 16 * s, 6 * s, d, q); wd_rect(x - 8.4f * s, y - 6.4f * s, 16.8f * s, 1.2f * s, wd_lt(d), 0);
    for (int i = 0; i < 2; i++) wd_rect(x + (i ? 7.3f : -8.3f) * s, y - 16 * s, 1.0f * s, 16 * s, q, 0);
    for (int i = 0; i < 6; i++) { uint8_t e = i & 1 ? PAL_PAINT(PAINT_LAVENDER, 2) : d; wd_rect(x + (-9 + i * 3) * s, y - 20 * s, 3.1f * s, 5 * s, e, 0); wd_blob(x + (-7.5f + i * 3) * s, y - 15 * s, 1.5f * s, 1.2f * s, 0, e, 0); }
    wd_rect(x - 9 * s, y - 20.3f * s, 18 * s, 0.6f * s, q, 0);
}
/* THE TEACUPS. (x, y) = the middle of the turntable, s = its size, dir +1 = the way they should go. Four cups in the
 * four colours of SC32; the riders are neighbours */
static inline void nf_cups(float t, float x, float y, float s, float dir, int riders) {
    static const uint8_t C[4] = { PAL_PAINT(PAINT_MINT, 2), PAL_PAINT(PAINT_LEMON, 2), PAL_PAINT(PAINT_SKY, 2), PAL_PAINT(PAINT_BUBBLEGUM, 2) };
    static const uint8_t F[4] = { PAL_PAINT(PAINT_CARAMEL, 1), PAL_WHITE, PAL_PAINT(PAINT_HONEY, 2), PAL_PAINT(PAINT_LAVENDER, 1) };
    const float R = 22 * s, rot = dir * t * 1.15f; const uint8_t deck = PAL_PAINT(PAINT_LAVENDER, 1), ink = PAL_PAINT(PAINT_GRAPE, 0);
    int near = wd_z * s > 1.0f;
    wd_blob_ol(x, y + 2.2f * s, R * 1.32f, 7.0f * s, 0, PAL_PAINT(PAINT_GRAPE, 1), ink, 0); wd_blob_ol(x, y, R * 1.32f, 6.6f * s, 0, deck, ink, WB_OUT); wd_blob(x, y - 0.3f * s, R * 0.95f, 4.4f * s, 0, PAL_PAINT(PAINT_LAVENDER, 2), 0); wd_blob(x, y - 0.2f * s, R * 0.82f, 3.7f * s, 0, deck, 0);
    if (near) for (int k = 0; k < 13; k++) { float a = SP_PI * (k + 0.5f) / 13; wd_blob(x + cosf(a) * R * 1.28f, y + 1.6f * s + sinf(a) * 6.4f * s, 0.9f * s, 0.8f * s, 0, ((int)(t * 3) + k) & 1 ? PAL_PAINT(PAINT_LEMON, 2) : PAL_PAINT(PAINT_HONEY, 1), 0); }      /* bulbs that chase each other */
    int o[4] = { 0, 1, 2, 3 }; float dep[4]; for (int k = 0; k < 4; k++) dep[k] = sinf(rot + k * SP_PI / 2);
    for (int i = 1; i < 4; i++) for (int j = i; j > 0 && dep[o[j - 1]] > dep[o[j]]; j--) { int q = o[j]; o[j] = o[j - 1]; o[j - 1] = q; }
    int pole = 0;
    for (int i = 0; i <= 4; i++) {
        if (!pole && (i == 4 || dep[o[i]] > 0)) { pole = 1; wd_rect(x - 1.3f * s, y - 31 * s, 2.6f * s, 31 * s, PAL_PAINT(PAINT_BONE, 2), ink); for (int k = 0; k < 6; k++) wd_quad(x - 1.1f * s, y - (3.0f + k * 5) * s, x + 1.1f * s, y - (4.6f + k * 5) * s, x + 1.1f * s, y - (6.6f + k * 5) * s, x - 1.1f * s, y - (5.0f + k * 5) * s, PAL_PAINT(PAINT_ROSE, 2), 0); }
        if (i == 4) break;
        int k = o[i]; float a = rot + k * SP_PI / 2, cx = x + cosf(a) * R, d = dep[k], cy = y + d * 3.6f * s - 0.6f * s, q = s * (1 + 0.14f * d), spin = t * 2.3f * dir + k * 1.9f, hx = cosf(spin); uint8_t c = C[k];
        wd_blob_ol(cx, cy + 1.0f * q, 7.2f * q, 1.7f * q, 0, PAL_PAINT(PAINT_BONE, 1), ink, 0);
        if (hx < 0 ? 0 : 1) wd_blob_ol(cx + (5.4f + 1.4f * hx) * q, cy - 4.4f * q, 2.3f * q * (0.4f + 0.6f * hx), 2.3f * q, 0, c, ink, 0);
        if (riders) for (int r = 0; r < 2; r++) {                        /* two in a cup */
            float px = cx + (r ? 2.5f : -2.5f) * cosf(spin * 0.5f + 0.6f) * q, py = cy - (10.2f + 0.5f * sinf(t * 7 + k + r * 2)) * q; uint8_t f = F[(k * 2 + r) % 4], fo = wd_dk(wd_dk(f)); int bun = (k + r) % 3;
            for (int e = -1; e <= 1; e += 2) wd_blob_ol(px + e * 1.5f * q, py - (bun ? 2.2f : 3.6f) * q, 0.8f * q, (bun ? 0.9f : 2.2f) * q, 0, f, near ? fo : 0, near ? WB_OUT : 0);
            wd_blob_ol(px, py, 2.6f * q, 2.5f * q, 0, f, fo, near ? WB_OUT | WB_SHADE : 0); if (near) for (int e = -1; e <= 1; e += 2) wd_blob(px + (e * 1.0f + 0.3f * cosf(spin)) * q, py + 0.1f * q, 0.35f * q, 0.5f * q, 0, FS_INK, 0);
        }
        wd_quad(cx - 6 * q, cy - 7.4f * q, cx + 6 * q, cy - 7.4f * q, cx + 4.2f * q, cy + 0.6f * q, cx - 4.2f * q, cy + 0.6f * q, c, ink); wd_quad(cx + 2.2f * q, cy - 7.2f * q, cx + 5.7f * q, cy - 7.2f * q, cx + 4.0f * q, cy + 0.4f * q, cx + 1.6f * q, cy + 0.4f * q, wd_dk(c), 0);
        wd_rect(cx - 6.2f * q, cy - 8.0f * q, 12.4f * q, 1.3f * q, PAL_WHITE, near ? ink : 0); if (near) wd_blob(cx - 1.6f * q, cy - 3.4f * q, 1.5f * q, 1.5f * q, 0, PAL_WHITE, 0);
        if (hx < 0) { wd_blob_ol(cx + (5.4f * hx * 0.7f) * q, cy - 3.6f * q, 1.0f * q, 2.2f * q, 0, wd_dk(c), ink, 0); }
    }
    /* its roof: a big rose parasol with lamps along the edge */
    wd_blob_ol(x, y - 32 * s, R * 1.22f, 5.6f * s, 0, PAL_PAINT(PAINT_ROSE, 1), ink, WB_OUT); wd_blob(x - 5 * s, y - 33.6f * s, R * 0.72f, 3.0f * s, 0, PAL_PAINT(PAINT_ROSE, 2), 0); wd_blob_ol(x, y - 38 * s, 1.7f * s, 1.7f * s, 0, PAL_UI_GOLD, ink, WB_OUT);
    for (int k = 0; k < 11; k++) { float a = SP_PI * (k + 0.5f) / 11, bx = x + cosf(a) * R * 1.16f, by = y - 31.4f * s + sinf(a) * 5.4f * s; if (near) wd_blob(bx, by, 1.7f * s, 1.7f * s, 0, PAL_PAINT(PAINT_HONEY, 1), 0); wd_blob(bx, by, 1.0f * s, 1.0f * s, 0, PAL_PAINT(PAINT_LEMON, 2), 0); }
}
/* light that lies on the boards */
static inline void nf_pool(float x, float y, float w, float h) { wd_blob(x, y, w, h, 0, PAL_RAMP(RAMP_PEACH, 4), 0); wd_blob(x, y + h * 0.05f, w * 0.62f, h * 0.60f, 0, PAL_RAMP(RAMP_PEACH, 5), 0); }
static inline void nf_boards(float y0) {
    wd_rect(-420, y0, 840, 220, PAL_RAMP(RAMP_PEACH, 3), 0);
    for (int k = 1; k < 8; k++) wd_rect(-420, y0 + k * 1.7f + k * k * 0.85f, 840, 0.34f, PAL_RAMP(RAMP_PEACH, 2), 0);
    for (int k = -18; k <= 18; k++) wd_line(wd_cx * 0.25f + k * 15, y0, k * 36 - wd_cx * 0.8f, y0 + 62, 0.26f, PAL_RAMP(RAMP_PEACH, 2));
}
/* everything behind the players. cx = where the teacups stand */
static inline void nf_fair(float t, float cx, int o) {
    st_sky(t, ST_NIGHT); float y0 = NF_FAR, p8 = wd_cx * 0.8f, p6 = wd_cx * 0.6f, p4 = wd_cx * 0.4f;
    for (int k = -4; k <= 4; k++) wd_blob(p8 + k * 58 + 20, y0 + 3, 42, 21 + (k & 1) * 4, 0, PAL_PAINT(PAINT_NAVY, 1), 0);
    for (int k = -11; k <= 11; k++) { float x = p8 + k * 19 + (k * k) % 5, y = y0 - 3 - (k * k * 3) % 6; if ((o & NF_WALL) && x > p6 + nf_wall_x - 4) continue; wd_line(x, y, x, y + 6, 0.6f, PAL_PAINT(PAINT_GRAPE, 1)); wd_blob(x, y - 1.5f, 3.0f, 3.3f, 0, wd_dk(wd_dk(FS_COL[(k + 20) % 5])), 0); }
    if (o & NF_WALL) fs_wall(p6 + nf_wall_x, p6 + nf_wall_x + 220, y0 + 1, 34, 1);
    for (int k = -4; k <= 3; k++) { float x = p6 + k * 47 + ((k * k) % 3) * 6; if ((o & NF_WALL) && x > p6 + nf_wall_x - 14) continue; nf_tent(x, y0 + 0.5f, 1.25f + 0.16f * (k & 1), k + 10); }
    for (int r = 0; r < 2; r++) for (int k = -4; k <= 3; k++) {
        float x = p6 + k * 44 + r * 17, xb = x + 44; int n = 5; if (o & NF_WALL) { float e = p6 + nf_wall_x + 1; if (x > e - 6) continue; if (xb > e) { xb = e; n = (int)(5 * (xb - x) / 44 + 0.5f); if (n < 1) n = 1; } }
        fs_string(x, y0 - 33 - r * 8, xb, y0 - 33 - r * 8, 3.2f * (xb - x) / 44, n, 1.2f, t, k + 9 + r, 1);
    }
    if (o & NF_WALL) { float e = p6 + nf_wall_x + 1; wd_rect(e - 1, y0 - 44, 2, 47, PAL_PAINT(PAINT_GRAPE, 1), PAL_PAINT(PAINT_GRAPE, 0)); for (int k = 0; k < 8; k++) wd_quad(e - 0.9f, y0 - 1 - k * 5.4f, e + 0.9f, y0 - 2.4f - k * 5.4f, e + 0.9f, y0 - 4.6f - k * 5.4f, e - 0.9f, y0 - 3.2f - k * 5.4f, PAL_PAINT(PAINT_LAVENDER, 1), 0); wd_blob(e, y0 - 44.5f, 1.6f, 1.6f, 0, PAL_PAINT(PAINT_HONEY, 0), 0); }      /* the last pole: here the lanterns stop */
    for (int k = -5; k <= 4; k++) { float x = p4 + k * 33 + (k & 1) * 5; if ((o & NF_WALL) && x > p6 + nf_wall_x - 10) continue; if (!(o & NF_NOCUPS) && fabsf(x - cx) < 26) continue; nf_booth(x, y0 + 1.5f, 1.05f + 0.1f * (k & 1), k + 11); }
    nf_boards(y0);
    for (int k = -4; k <= 3; k++) { float x = p4 + k * 38 + 8; if ((o & NF_WALL) && x > p6 + nf_wall_x - 10) continue; wd_blob(x, y0 + 4.5f, 12, 1.9f, 0, PAL_RAMP(RAMP_PEACH, 4), 0); }      /* what falls out of the stalls */
    if (!(o & NF_NOFOLK)) for (int k = -5; k <= 5; k++) {
        float x = p4 + k * 21 + 5 * sinf(k * 2.3f) + ((k & 1) ? 1 : -1) * 0.9f * t; if (((o & NF_WALL) && x > p6 + nf_wall_x) || (!(o & NF_NOCUPS) && fabsf(x - cx) < 32) || (x > nf_gap_a && x < nf_gap_b)) continue;
        fs_folk(x, y0 + 2.5f + ((k * 7 + 40) % 5) * 0.5f, 1.05f, k + 12, t);
    }
    if (!(o & NF_NOCUPS)) nf_cups(t, cx, y0 + 5.5f, 0.86f, 1, 1);
}

/* ------------------------------------------------ the near string, and what hangs on it */
/* one lantern close to us: (x, y) = the middle of its paper, r = its half width; lit = there is a flame in it */
/* SC26: the flames lean, all of them the same way, while the lanterns hang quite still. -1 = to screen left, 0 = as flames do;
 * nf_gut(x) = how much is left of the flame at x, 0..1 */
static float nf_lean = 0, (*nf_gut)(float x) = 0;
static inline void nf_flame(float x, float y, float r) {
    float g = nf_gut ? nf_gut(x) : 1, L = nf_lean * (0.6f + 0.4f * g); if (g < 0.04f) return;
    static const float K[3] = { 1, 0.66f, 0.34f }; static const uint8_t C[3] = { PAL_PAINT(PAINT_HONEY, 1), PAL_PAINT(PAINT_LEMON, 2), PAL_WHITE };
    nf_halo(x + L * 1.7f * r, y - 0.1f * r, r * 0.5f, r * 1.5f * g, PAL_PAINT(PAINT_HONEY, 1), 1);
    for (int q = 0; q < 3; q++) for (int k = 0; k < 9; k++) { float u = k / 8.0f, w = (0.62f * (1 - u) * (1 - u) + 0.62f * u * (1 - u) + 0.05f) * r * K[q] * (0.5f + 0.5f * g); wd_blob(x + L * r * (0.1f + 2.7f * u * (0.45f + 0.55f * K[q]) * g), y + (0.35f - 0.75f * u * u) * r, w * 1.25f, w, 0, C[q], 0); }
}
static inline void nf_lamp(float x, float y, float r, uint8_t c, int lit, float a) {
    const uint8_t dk = wd_dk(wd_dk(c)), w = PAL_PAINT(PAINT_CHOCOLATE, 0); float s = sinf(a), k = cosf(a);
#define LP(u, v) x + ((u) * k - (v) * s) * r, y + ((u) * s + (v) * k) * r
    if (lit) { nf_halo(x, y, r * 1.35f, r * 2.45f, PAL_PAINT(PAINT_HONEY, 0), 0.72f); nf_halo(x, y, r * 1.20f, r * 1.95f, PAL_PAINT(PAINT_HONEY, 1), 1); nf_halo(x, y, r * 1.05f, r * 1.50f, PAL_PAINT(PAINT_LEMON, 1), 1); }
    wd_line(LP(0, -2.6f), LP(0, -1.2f), 0.10f * r, w); wd_blob_ol(LP(0, 0), r, r * 1.22f, a, c, dk, WB_OUT | WB_SHADE);
    if (wd_z * r > 6) for (int q = -1; q <= 1; q++) wd_line(LP(q * 0.05f - 0.93f * (q ? 0.86f : 1), q * 0.58f), LP(0.93f * (q ? 0.86f : 1), q * 0.58f), 0.01f, wd_dk(c));
    if (lit && nf_lean == 0) { wd_blob(LP(0, 0.12f), 0.52f * r, 0.66f * r, a, PAL_PAINT(PAINT_LEMON, 2), 0); wd_blob(LP(0, 0.28f), 0.24f * r, 0.38f * r, a, PAL_WHITE, 0); }
    wd_line(LP(-0.42f, -1.18f), LP(0.42f, -1.18f), 0.34f * r, w); wd_line(LP(-0.34f, 1.20f), LP(0.34f, 1.20f), 0.28f * r, w);
    if (lit && nf_lean != 0) nf_flame(x, y, r);
#undef LP
}
/* the wire: x0..x1 at height y, with a dip; the other lanterns on it, coloured, and a gap at `gap` */
static inline void nf_near_string(float t, float x0, float x1, float y, float sag, float step, float r, float gap) {
    float w = x1 - x0, px = x0, py = y; for (int i = 1; i <= 28; i++) { float u = i / 28.0f, x = x0 + w * u, q = y + 4 * sag * u * (1 - u); wd_line(px, py, x, q, 0.5f, PAL_PAINT(PAINT_CHOCOLATE, 0)); px = x; py = q; }
    int k = 0; for (float x = gap - step * floorf((gap - x0) / step); x < x1; x += step, k++) { if (fabsf(x - gap) < 0.5f) continue; float u = (x - x0) / w; int i = (int)lroundf((x - gap) / step); nf_lamp(x + 0.3f * sinf(t * 1.7f + i * 1.3f), y + 4 * sag * u * (1 - u) + 2.3f * r, r, FS_COL[(i * 2 + 41) % 5], 1, 0.05f * sinf(t * 1.7f + i * 1.3f)); }
}
/* the patrol's crayon */
static inline void nf_wax(float x, float y, float s, float a) {                  /* (x, y) = its middle, a = where its point is */
    const float c = cosf(a) * s, d = sinf(a) * s; const uint8_t k = PAL_PAINT(PAINT_COBALT, 1);
#define CY(u, v) x + (u) * c - (v) * d, y + (u) * d + (v) * c
    wd_line(CY(-3.0f, 0), CY(2.6f, 0), 1.9f * s, FS_INK); wd_tri(CY(2.2f, -0.95f), CY(2.2f, 0.95f), CY(4.3f, 0), FS_INK); wd_line(CY(-2.7f, 0), CY(2.3f, 0), 1.2f * s, k); wd_tri(CY(2.3f, -0.6f), CY(2.3f, 0.6f), CY(3.6f, 0), PAL_PAINT(PAINT_COBALT, 0)); wd_line(CY(-1.7f, 0), CY(1.4f, 0), 1.2f * s, PAL_PAINT(PAINT_COBALT, 2));
#undef CY
}
/* crayon: a child's capitals, stroke by stroke. (x, y) = top left of the line, s = height of a letter; returns the width */
static inline float nf_crayon(float x, float y, float s, const char *txt, uint8_t c, uint8_t wax) {
    static const char L[] = "LOSTPREY"; static const int8_t G[8][20] = {                       /* pairs in tenths; 99 = pen up, 100 = done */
        { 1, 0, 0, 10, 6, 9, 100 }, { 3, 0, 0, 4, 1, 9, 5, 10, 7, 6, 6, 1, 2, 0, 100 }, { 6, 1, 3, 0, 0, 2, 1, 5, 6, 6, 6, 9, 3, 10, 0, 9, 100 }, { 0, 1, 7, 0, 99, 4, 0, 3, 10, 100 },
        { 1, 10, 0, 0, 5, 0, 6, 3, 5, 5, 1, 6, 100 }, { 0, 10, 1, 0, 5, 1, 6, 3, 4, 5, 1, 5, 6, 10, 100 }, { 6, 0, 0, 1, 1, 10, 7, 9, 99, 1, 5, 5, 5, 100 }, { 0, 0, 3, 5, 99, 7, 0, 3, 5, 3, 10, 100 } };
    float x0 = x; int n = 0;
    for (; *txt; txt++, n++) {
        const char *q = strchr(L, *txt); if (!q || !*q) { x += 0.5f * s; continue; }
        const int8_t *g = G[q - L]; float tilt = 0.07f * sinf(n * 2.4f + 1), up = 0.07f * s * sinf(n * 1.7f), k = 1 + 0.07f * sinf(n * 3.1f); int have = 0; float lx = 0, ly = 0;
        for (int i = 0; g[i] != 100;) {
            if (g[i] == 99) { have = 0; i++; continue; }
            float u = g[i] * 0.1f * s * k, v = g[i + 1] * 0.1f * s * k, gx = x + u - v * tilt, gy = y + up + v + u * tilt; i += 2;
            if (have) { wd_line(lx, ly, gx, gy, 0.17f * s, c); wd_line(lx + 0.03f * s, ly - 0.04f * s, (lx + gx) * 0.5f, (ly + gy) * 0.5f - 0.04f * s, 0.06f * s, wax); }
            lx = gx; ly = gy; have = 1;
        }
        x += (*txt == 'L' || *txt == 'T' ? 0.84f : 0.92f) * s;
    }
    return x - x0;
}
/* the tag: a luggage label with a hole. (x, y) = the hole, a = its angle, open = how far it has turned to face us (0..1) */
static inline void nf_tag(float x, float y, float s, float a, float open) {
    const float c = cosf(a) * s, d = sinf(a) * s; const uint8_t p = PAL_UI_CREAM, o = PAL_PAINT(PAINT_CARAMEL, 0);
#define TGX(u, v) (x + (u) * open * c - (v) * d)
#define TGY(u, v) (y + (u) * open * d + (v) * c)
#define TG(u, v) TGX(u, v), TGY(u, v)
    wd_quad(TG(-4.2f, -1.2f), TG(4.2f, -1.2f), TG(7.6f, 1.6f), TG(-7.6f, 1.6f), p, o); wd_quad(TG(-7.6f, 1.4f), TG(7.6f, 1.4f), TG(7.6f, 9.0f), TG(-7.6f, 9.0f), p, o); wd_quad(TG(-6.6f, 1.0f), TG(6.6f, 1.0f), TG(7.1f, 2.0f), TG(-7.1f, 2.0f), p, 0);
    wd_blob_ol(TG(0, 0.2f), 0.75f * s * open, 0.75f * s, a, PAL_PAINT(PAINT_CHERRY, 1), o, 0);
    if (open > 0.55f) {
        float w = 15.2f * s * wd_z; uint8_t k = PAL_PAINT(PAINT_COBALT, 0), l = PAL_PAINT(PAINT_COBALT, 2); int px = (int)(wd_sx(TGX(0, 5.3f)) + 0.5f), py = (int)(wd_sy(TGY(0, 5.3f)) + 0.5f);
        if (w > 60) { nf_crayon(TG(-6.4f, 2.3f), 2.9f * s * open, "LOST", k, l); nf_crayon(TG(-6.7f, 5.8f), 1.86f * s * open, "PROPERTY", k, l); }
        else if (w > 36) { sp_tiny(px - 7, py - 6, "LOST", k); sp_tiny(px - 15, py + 1, "PROPERTY", k); }
        else { sp_tiny(px - 7, py - 5, "LOST", k); for (int i = 0; i < 6; i++) tk_rect(px - 9 + i * 3, py + 2, 2, 2, k); }
    }
#undef TGX
#undef TGY
#undef TG
}
/* the lantern with Sunny's "1" on it. (x, y) = where its hook sits on the wire; sw = how it swings; tag = how far the label has
 * turned to us; tied 0..1 = the string is drawn up (0: the "1" still hangs low). Needs about 26 units under the wire */
static float nf_one_x, nf_one_y, nf_knot_x, nf_knot_y;
static inline void nf_lost(float t, float x, float y, float s, float sw, float tag, float tied, int lit) {
    float a = 0.05f * sinf(t * 1.6f) + sw * 0.5f, lx = x + sinf(-a) * -5.6f * s, ly = y + 6.2f * s, kx = lx + sinf(a) * -5.4f * s, ky = ly + 5.6f * s;
    wd_line(x, y, lx, ly - 4.6f * s, 0.4f * s, PAL_PAINT(PAINT_CHOCOLATE, 0)); nf_lamp(lx, ly, 3.9f * s, PAL_PAINT(PAINT_BONE, 2), lit, -a * 0.6f);
    float b = 0.09f * sinf(t * 2.3f + 1) + sw, ox = kx - sinf(b) * 6.0f * s, oy = ky + (6.0f + 6 * (1 - tied)) * cosf(b) * s, e = 0.07f * sinf(t * 1.9f) + sw * 0.7f, gx = kx + 7.6f * s - sinf(e) * 2 * s, gy = ky + 2.2f * s;
    wd_line(kx, ky, ox, oy - 2.8f * s, 0.36f * s, PAL_PAINT(PAINT_CHERRY, 1)); wd_line(kx, ky, gx, gy, 0.36f * s, PAL_PAINT(PAINT_CHERRY, 1));
    nf_tag(gx + 1.5f * s, gy, 0.82f * s, -0.04f - e, tag); arrival_one(ox, oy, b * 0.8f, s);
    if (tied > 0.9f) { for (int q = -1; q <= 1; q += 2) wd_blob_ol(kx + q * 1.0f * s, ky - 0.1f * s, 1.0f * s, 0.6f * s, q * 0.5f, PAL_PAINT(PAINT_CHERRY, 1), PAL_PAINT(PAINT_CHERRY, 0), WB_OUT); wd_blob(kx, ky, 0.5f * s, 0.5f * s, 0, PAL_PAINT(PAINT_CHERRY, 0), 0); }      /* a bow, tied by somebody small */
    nf_one_x = ox; nf_one_y = oy; nf_knot_x = kx; nf_knot_y = ky;
}
#endif

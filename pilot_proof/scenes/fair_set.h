/* fair_set.h - THE MIDSUMMER GIGGLE as a place (SC16 to SC26): what stands behind
 * the stage of each scene. Rows of tents and booths, soft and far off, neighbours
 * strolling, lantern strings that glow, the boards, and at the right the Wall,
 * where the lanterns stop. Layers follow the camera more slowly the further off
 * they are. Nothing here has a memory: a frame can be drawn alone. */
#ifndef PILOT_FAIR_SET_H
#define PILOT_FAIR_SET_H
#include "tk.h"
#include "wd.h"
#include <math.h>

#define FS_INK PAL_PAINT(PAINT_JET, 1)
#define FS_STONE(n) PAL_RAMP(RAMP_STONE, n)
static const uint8_t FS_COL[5] = { PAL_PAINT(PAINT_ROSE, 2), PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_LEMON, 1), PAL_PAINT(PAINT_MINT, 1), PAL_PAINT(PAINT_LAVENDER, 1) };
static const uint8_t FS_PALE[5] = { PAL_RAMP(RAMP_PASTEL_PINK, 5), PAL_PAINT(PAINT_SKY, 2), PAL_PAINT(PAINT_LEMON, 2), PAL_PAINT(PAINT_MINT, 2), PAL_PAINT(PAINT_LAVENDER, 1) };

static inline void fs_booth(float x, float y, float s, int k) {
    uint8_t c = FS_COL[k % 5];
    wd_rect(x - 8 * s, y - 15 * s, 16 * s, 15 * s, PAL_PAINT(PAINT_BONE, 1), 0); wd_rect(x - 8 * s, y - 6 * s, 16 * s, 6 * s, c, wd_dk(wd_dk(c)));
    if (wd_z * s > 1.6f) for (int i = 0; i < 4; i++) wd_blob(x + (-5.4f + i * 3.6f) * s, y - 7.4f * s, 1.3f * s, 1.5f * s, 0, FS_COL[(k + i + 1) % 5], 0);      /* things on the counter */
    for (int i = 0; i < 6; i++) { uint8_t q = i & 1 ? PAL_WHITE : c; wd_rect(x + (-9 + i * 3) * s, y - 19 * s, 3.1f * s, 5 * s, q, 0); wd_blob(x + (-7.5f + i * 3) * s, y - 14 * s, 1.5f * s, 1.2f * s, 0, q, 0); }
    wd_line(x - 9 * s, y - 19 * s, x + 9 * s, y - 19 * s, 0.01f, wd_dk(wd_dk(c)));
}
static inline void fs_tent(float x, float y, float s, uint8_t c) {
    for (int i = 0; i < 6; i++) wd_quad(x + (-9 + i * 3) * s, y - 14 * s, x + (-6 + i * 3) * s, y - 14 * s, x + (-6 + i * 3) * 1.1f * s, y, x + (-9 + i * 3) * 1.1f * s, y, i & 1 ? PAL_WHITE : c, 0);
    for (int i = 0; i < 6; i++) wd_tri(x + (-11 + i * 3.67f) * s, y - 13.5f * s, x + (-7.33f + i * 3.67f) * s, y - 13.5f * s, x, y - 27 * s, i & 1 ? PAL_WHITE : c);
    wd_line(x, y - 27 * s, x, y - 31 * s, 0.5f, PAL_PAINT(PAINT_CHOCOLATE, 1)); wd_tri(x, y - 31 * s, x, y - 28.4f * s, x + 4 * s, y - 29.7f * s, c);
}
static inline void fs_folk(float x, float y, float s, int k, float t) {        /* neighbours, far off: a body and a head */
    static const uint8_t F[4] = { PAL_PAINT(PAINT_CARAMEL, 1), PAL_WHITE, PAL_PAINT(PAINT_HONEY, 2), PAL_PAINT(PAINT_SKY, 2) };
    float b = 0.5f * fabsf(sinf(t * 2.6f + k * 1.7f)); uint8_t f = F[k % 4], o = FS_COL[(k * 2 + 1) % 5];
    int near = wd_z * s > 1.7f;
    if (near) for (int q = -1; q <= 1; q += 2) wd_blob(x + q * 1.0f * s, y - 0.4f * s - (q > 0 ? b : 0.5f - b) * 0.6f * s, 0.9f * s, 0.7f * s, 0, wd_dk(f), 0);
    wd_blob_ol(x, y - 2.4f * s, 1.9f * s, 2.5f * s, 0, o, near ? wd_dk(wd_dk(o)) : FS_INK, near ? WB_OUT | WB_SHADE : 0);
    for (int q = -1; q <= 1; q += 2) wd_blob_ol(x + q * 1.6f * s, y - (8.8f + b) * s, 0.8f * s, (k & 1 ? 2.0f : 0.9f) * s, 0, f, wd_dk(wd_dk(f)), near ? WB_OUT : 0);
    wd_blob_ol(x, y - (6.3f + b) * s, 2.5f * s, 2.4f * s, 0, f, near ? wd_dk(wd_dk(f)) : FS_INK, near ? WB_OUT | WB_SHADE : 0);
    if (near) for (int q = -1; q <= 1; q += 2) wd_blob(x + (q * 0.9f + 0.4f * sinf(k * 2.1f)) * s, y - (6.4f + b) * s, 0.32f * s, 0.45f * s, 0, FS_INK, 0);
}
static inline void fs_lantern(float x, float y, float r, uint8_t c, int glow) {
    if (glow) wd_blob(x, y, r * 1.9f, r * 1.9f, 0, PAL_PAINT(PAINT_LEMON, 2), 0);
    wd_blob_ol(x, y, r, r * 1.2f, 0, c, wd_dk(wd_dk(c)), wd_z * r > 3 ? WB_OUT | WB_SHADE : 0);
}
static inline void fs_string(float xa, float ya, float xb, float yb, float sag, int n, float r, float t, int seed, int glow) {
    for (int i = 0; i < n * 2; i++) {
        float u = i / (n * 2.0f), v = (i + 1) / (n * 2.0f);
        wd_line(xa + (xb - xa) * u, ya + (yb - ya) * u + 4 * sag * u * (1 - u), xa + (xb - xa) * v, ya + (yb - ya) * v + 4 * sag * v * (1 - v), 0.3f, PAL_PAINT(PAINT_CHOCOLATE, 1));
    }
    for (int i = 0; i < n; i++) {
        float u = (i + 0.5f) / n, sw = 0.35f * sinf(t * 1.7f + i * 1.3f + seed);
        fs_lantern(xa + (xb - xa) * u + sw, ya + (yb - ya) * u + 4 * sag * u * (1 - u) + r * 1.5f, r, FS_COL[(i * 2 + seed) % 5], glow);
    }
}
/* the Wall, a good way off: grey brick, spikes, and nothing lit on it */
/* near = 1: close enough to be dark */
static inline void fs_wall(float x0, float x1, float y, float h, int near) {
    int q = near ? 3 : 5;
    wd_rect(x0, y - h, x1 - x0, h, FS_STONE(q - 1), 0);
    int nc = (int)((x1 - x0) / 5) + 1;
    for (int r = 0; r * 3.2f < h; r++) for (int c = -1; c < nc; c++) {
        float bx = x0 + c * 5 + (r & 1) * 2.5f, by = y - h + r * 3.2f, a = bx < x0 ? x0 : bx, b = bx + 4.6f > x1 ? x1 : bx + 4.6f;
        if (b > a) wd_rect(a, by + 0.3f, b - a, 2.7f, FS_STONE((c * 7 + r * 3) % 5 == 0 ? q - 1 : q + ((c * 3 + r) % 4 == 0)), 0);
    }
    for (int c = 0; c * 3.4f < x1 - x0; c++) wd_tri(x0 + c * 3.4f, y - h, x0 + (c + 1) * 3.4f, y - h, x0 + (c + 0.5f) * 3.4f, y - h - 3, FS_STONE(q - 1));
}
/* the boards: a floor in perspective. y0 = the far edge */
static inline void fs_boards(float y0) {
    wd_rect(-400, y0, 800, 200, PAL_RAMP(RAMP_PEACH, 6), 0);
    for (int k = 0; k < 8; k++) wd_line(-400, y0 + k * 1.6f + k * k * 0.85f, 400, y0 + k * 1.6f + k * k * 0.85f, 0.32f, PAL_RAMP(RAMP_PEACH, 5));
    for (int k = -16; k <= 16; k++) wd_line(wd_cx * 0.25f + k * 15, y0, k * 36 - wd_cx * 0.8f, y0 + 62, 0.24f, PAL_RAMP(RAMP_PEACH, 5));
}
enum { FS_WALL = 1, FS_NOFOLK = 2 };
/* everything behind the stage. y0 = where the boards begin */
static inline void fs_fair(float t, float y0, int o) {
    static const uint8_t c[] = { PAL_PAINT(PAINT_LAVENDER, 1), PAL_PAINT(PAINT_LAVENDER, 2), PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_RAMP(RAMP_PEACH, 6) };
    tk_vgrad(0, 0, TW, TH, c, 4);
    float p8 = wd_cx * 0.8f, p6 = wd_cx * 0.6f, p4 = wd_cx * 0.4f;
    for (int k = 0; k < 7; k++) { float x = p8 - 170 + k * 56, y = y0 - 62 + (k * 23) % 26; wd_blob(x, y, 19, 2.3f, 0, PAL_PAINT(PAINT_BUBBLEGUM, 2), 0); wd_blob(x + 9, y - 1.8f, 11, 2.3f, 0, PAL_PAINT(PAINT_BUBBLEGUM, 2), 0); }
    for (int k = -4; k <= 4; k++) wd_blob(p8 + k * 58 + 20, y0 + 3, 42, 20 + (k & 1) * 4, 0, PAL_PAINT(PAINT_MINT, 2), 0);
    for (int k = -12; k <= 12; k++) { float x = p8 + k * 17 + (k * k) % 5, y = y0 - 1 - (k * k * 3) % 6; wd_line(x, y, x, y + 5, 0.6f, PAL_WHITE); wd_blob_ol(x, y - 1.5f, 2.9f, 3.2f, 0, FS_PALE[(k + 20) % 5], PAL_WHITE, 0); }      /* lollipop trees on the hill */
    if (o & FS_WALL) fs_wall(p6 + 34, p6 + 260, y0 + 1, 25, 0);
    for (int k = -4; k <= 3; k++) { float x = p6 + k * 47 + ((k * k) % 3) * 6; if ((o & FS_WALL) && x > p6 + 26) continue; fs_tent(x, y0 + 0.5f, 1.25f + 0.16f * (k & 1), FS_PALE[(k + 10) % 5]); }
    for (int r = 0; r < 2; r++) for (int k = -4; k <= 3; k++) {
        float x = p6 + k * 44 + r * 17, xb = x + 44; if ((o & FS_WALL) && xb > p6 + 44) continue;
        fs_string(x, y0 - 32 - r * 7, xb, y0 - 32 - r * 7, 3.2f, 5, 1.15f, t, k + 9 + r, 1);
    }
    for (int k = -5; k <= 4; k++) { float x = p4 + k * 33 + (k & 1) * 5; if ((o & FS_WALL) && x > p4 + 48) continue; fs_booth(x, y0 + 1.5f, 1.0f + 0.1f * (k & 1), k + 11); }
    fs_boards(y0);
    if (!(o & FS_NOFOLK)) for (int k = -5; k <= 5; k++) {
        float x = p4 + k * 21 + 5 * sinf(k * 2.3f) + ((k & 1) ? 1 : -1) * 0.9f * t; if ((o & FS_WALL) && x > p4 + 58) continue;
        fs_folk(x, y0 + 2.5f + ((k * 7 + 40) % 5) * 0.5f, 1.05f, k + 12, t);
    }
}
/* the front of a stall: posts, a low counter with a valance, an awning. Open at the back */
static inline void fs_stall(float x, float w, float top, uint8_t c, const char *label, int px) {
    float a = x - w / 2, b = x + w / 2; int n = (int)(w / 6.5f + 0.5f); float q = w / n; uint8_t dk = wd_dk(wd_dk(c));
    wd_rect(a, -13, w, 12, PAL_PAINT(PAINT_BONE, 2), FS_INK); wd_rect(a, -13, w, 2.2f, PAL_PAINT(PAINT_CARAMEL, 1), FS_INK);
    for (int k = 0; k < n; k++) wd_tri(a + k * q, -10.6f, a + (k + 1) * q, -10.6f, a + (k + 0.5f) * q, -5.6f, FS_COL[k % 5]);
    for (int k = 0; k < 2; k++) { float p = k ? b : a; wd_rect(p - 1.1f, top, 2.2f, -top, PAL_PAINT(PAINT_CARAMEL, 1), FS_INK); }
    for (int k = 0; k < n; k++) { uint8_t s = k & 1 ? PAL_WHITE : c; wd_quad(a + 2 + k * (w - 4) / n, top - 7, a + 2 + (k + 1) * (w - 4) / n, top - 7, a + (k + 1) * q, top + 4, a + k * q, top + 4, s, 0); wd_blob(a + (k + 0.5f) * q, top + 4, q / 2, 2.4f, 0, s, 0); }
    wd_line(a + 2, top - 7, b - 2, top - 7, 0.8f, dk); wd_line(a, top + 1, b, top + 1, 0.3f, wd_dk(c));
    if (!label) return;
    float tw = tk_text_w(label, px) / wd_z, h = 13 * px / wd_z, y = top - 9 - h;
    for (int k = -1; k <= 1; k += 2) wd_line(x + k * tw * 0.35f, y + h, x + k * tw * 0.35f, top - 6, 0.7f, PAL_PAINT(PAINT_CARAMEL, 0));
    wd_rect(x - tw / 2 - 5 * px / wd_z, y, tw + 10 * px / wd_z, h, PAL_WHITE, dk); wd_rect(x - tw / 2 - 3.5f * px / wd_z, y + 1.5f * px / wd_z, tw + 7 * px / wd_z, h - 3 * px / wd_z, PAL_WHITE, c);
    tk_text((int)wd_sx(x - tw / 2) + px / 2, (int)wd_sy(y) + 3 * px, label, PAL_PAINT(PAINT_MAGENTA, 0), px);
}
/* small prizes on strings under an awning */
static inline void fs_prizes(float a, float b, float y, int n, float t) {
    for (int k = 0; k < n; k++) {
        float x = a + (b - a) * (k + 0.5f) / n, sw = 0.05f * sinf(t * 1.5f + k * 1.9f), len = 4 + (k * 5) % 4, px = x + sw * len, py = y + len; uint8_t c = FS_COL[(k * 3 + 1) % 5];
        wd_line(x, y, px, py, 0.25f, PAL_PAINT(PAINT_CHOCOLATE, 1));
        if (k % 3 == 0) { for (int q = -1; q <= 1; q += 2) wd_blob_ol(px + q * 1.2f, py + 0.4f, 0.8f, 2.2f, q * 0.15f, c, wd_dk(wd_dk(c)), WB_OUT); wd_blob_ol(px, py + 3.4f, 2.4f, 2.2f, 0, c, wd_dk(wd_dk(c)), WB_OUT | WB_SHADE); for (int q = -1; q <= 1; q += 2) wd_blob(px + q * 0.8f, py + 3.2f, 0.3f, 0.4f, 0, FS_INK, 0); }
        else if (k % 3 == 1) { wd_blob_ol(px, py + 2.6f, 2.6f, 2.6f, 0, c, wd_dk(wd_dk(c)), WB_OUT | WB_SHADE); wd_blob(px, py + 2.6f, 1.0f, 1.0f, 0, PAL_PAINT(PAINT_LAVENDER, 2), 0); }
        else for (int q = 0; q < 5; q++) { float r = q * 1.2566f - 1.5708f; wd_tri(px + cosf(r) * 3, py + 3 + sinf(r) * 3, px + cosf(r + 1.9f) * 1.5f, py + 3 + sinf(r + 1.9f) * 1.5f, px + cosf(r - 1.9f) * 1.5f, py + 3 + sinf(r - 1.9f) * 1.5f, c); }
    }
}
#endif

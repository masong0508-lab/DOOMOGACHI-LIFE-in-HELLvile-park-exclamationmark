/* chalk.h - THE POEM ON THE BOARDS. SC36 writes it, SC52's puff drifts over it, SC51 ends it aloud and smudges it.
 * Whatever writes it has no curves and no easing: straight strokes, and one speed for everything, the way back
 * to the next board included. So the hand is a pure function of how far the chalk has gone.
 * Text units: a small letter is 5 high, a tall one 8. A board (row) is CH_ROW apart. A map turns text units
 * into world units, so the boards can lie in any perspective. Nothing here has a memory. */
#ifndef PILOT_CHALK_H
#define PILOT_CHALK_H
#include "fair_common.h"
#define CH_ROW 20.0f
typedef void (*ChMap)(float u, float v, float *x, float *y);             /* v grows downwards; the letters of row r stand on v = r * CH_ROW */

static const char *const CH_POEM[4] = { "Down by the Wall", "where the pumps go clink,", "we work all night, and we-", "dream in pink." };
enum { CH_ROWS_36 = 3 };                                                  /* as far as it got that night */

/* one letter: pairs (x digit, y letter: a = 3 under the line, d = on it, i = top of a small letter, l = top of a tall one); a space lifts the chalk */
static inline const char *ch_glyph(char c, float *w) {
    static const struct { char c; float w; const char *g; } G[] = {
        { 'D', 5, "0d0l 0l3k5i5g3d0d" }, { 'W', 6, "0l1d3i5d6l" }, { 'a', 4, "4h3i1i0g0f1d3d4f 4i4d" }, { 'b', 4, "0l0d 0e1d3d4f4g3i1i0h" }, { 'c', 4, "4h3i1i0g0f1d3d4e" },
        { 'd', 4, "4h3i1i0g0f1d3d4e 4l4d" }, { 'e', 4, "0g4g4h3i1i0g0f1d3d4e" }, { 'g', 4, "4h3i1i0g0f1d3d4e 4i4b3a1a0b" }, { 'h', 4, "0l0d 0h1i3i4h4d" }, { 'i', 1, "0i0d 0k0l" },
        { 'k', 4, "0l0d 4i0f 1g4d" }, { 'l', 1, "0l0d" }, { 'm', 6, "0i0d 0h1i2i3h3d 3h4i5i6h6d" }, { 'n', 4, "0i0d 0h1i3i4h4d" }, { 'o', 4, "1d0f0g1i3i4g4f3d1d" },
        { 'p', 4, "0i0a 0h1i3i4g4f3d1d0e" }, { 'r', 3, "0i0d 0g1i3i" }, { 's', 4, "4h3i1i0h1g3f4e3d1d0e" }, { 't', 3, "1k1e2d3d 0i3i" }, { 'u', 4, "0i0e1d3d4e 4i4d" }, { 'w', 4, "0i1d2h3d4i" },
        { 'y', 4, "0i2d 4i1a" }, { ',', 1, "1e0b" }, { '-', 4, "0g4g" }, { '.', 1, "0d0e" },
        { 'C', 5, "5j4l1l0j0f1d4d5f" }, { 'Y', 4, "0l2h4l 2h2d" }, { 'v', 4, "0i2d4i" }, { ':', 1, "0d0e 0h0i" }, { '(', 2, "2m0k0e2c" }, { ')', 2, "0m2k2e0c" } };
    for (unsigned i = 0; i < sizeof G / sizeof *G; i++) if (G[i].c == c) { *w = G[i].w; return G[i].g; }
    *w = 1.6f; return "";
}
/* a stroke of chalk between two points of the screen: full in the middle, crumbs at the edge */
static inline void ch_stroke(float x0, float y0, float x1, float y1, float w, uint8_t c, uint8_t e, int ox, int oy) {
    float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy; int a = (int)floorf(fminf(x0, x1) - w), b = (int)ceilf(fmaxf(x0, x1) + w), p = (int)floorf(fminf(y0, y1) - w), q = (int)ceilf(fmaxf(y0, y1) + w);
    for (int j = p < 0 ? 0 : p; j <= q && j < TH; j++) for (int i = a < 0 ? 0 : a; i <= b && i < TW; i++) {
        float px = i + 0.5f - x0, py = j + 0.5f - y0, u = l2 > 0.0001f ? (px * dx + py * dy) / l2 : 0; u = u < 0 ? 0 : u > 1 ? 1 : u; px -= dx * u; py -= dy * u;
        float d = sqrtf(px * px + py * py); uint32_t h = tk_hash((uint32_t)((i - ox) * 7349 + (j - oy) * 9151 + 40961)) & 255;
        if (d < 0.42f * w) { if (h < 238) tk_fb[j][i] = c; else tk_fb[j][i] = e; } else if (e && d < 0.70f * w) { if (h < 120) tk_fb[j][i] = e; }
    }
}
/* one line in the same hand, anywhere: it stands on y, k = pixels for a text unit (a small letter is 5 high), w = the stroke. Returns where it ends */
static inline float ch_line(const char *s, float x, float y, float k, float w, uint8_t c, uint8_t e) {
    for (; *s; s++) { float gw, lx = 0, ly = 0; const char *g = ch_glyph(*s, &gw); int pen = 0; while (*g) { if (*g == ' ') { pen = 0; g++; continue; } float px = x + (g[0] - '0') * k, py = y - (g[1] - 'd') * k; g += 2; if (pen) ch_stroke(lx, ly, px, py, w, c, e, 0, 0); lx = px; ly = py; pen = 1; } x += (gw + 1.8f) * k; }
    return x;
}
/* walk the poem. len = how far the chalk has gone (text units, lifted or not); everything before it is drawn if w > 0
 * (w = how thick a stroke is, pixels). Returns the length walked: with len = 1e9 that is the whole of rows a..b-1.
 * *pu, *pv = where the chalk is, *down = it is writing */
static inline float ch_walk(int ra, int rb, float len, ChMap map, float w, uint8_t c, uint8_t e, float *pu, float *pv, int *down) {
    float at = 0, lu = 0, lv = ra * CH_ROW, ox = 0, oy = 0; int first = 1; if (down) *down = 0;
    if (map) { map(0, 0, &ox, &oy); ox = floorf(wd_sx(ox)); oy = floorf(wd_sy(oy)); }
    for (int r = ra; r < rb; r++) {
        float x = 0;
        for (const char *s = CH_POEM[r]; *s; s++) {
            float gw; const char *g = ch_glyph(*s, &gw); int pen = 0;
            for (; *g;) {
                if (*g == ' ') { pen = 0; g++; continue; }
                float u = x + (g[0] - '0'), v = r * CH_ROW - (g[1] - 'd'); g += 2;
                if (first) { lu = u; lv = v; first = 0; }
                float du = u - lu, dv = v - lv, d = sqrtf(du * du + dv * dv), k = d > 0 && at + d > len ? (len - at) / d : 1;
                if (pen && w > 0 && map) { float x0, y0, x1, y1; map(lu, lv, &x0, &y0); map(lu + du * k, lv + dv * k, &x1, &y1); ch_stroke(wd_sx(x0), wd_sy(y0), wd_sx(x1), wd_sy(y1), w, c, e, (int)ox, (int)oy); }
                if (k < 1) { if (pu) *pu = lu + du * k; if (pv) *pv = lv + dv * k; if (down) *down = pen; return len; }
                at += d; lu = u; lv = v; pen = 1;
            }
            x += gw + 1.8f;
        }
    }
    if (pu) *pu = lu;
    if (pv) *pv = lv;
    return at;
}
#endif

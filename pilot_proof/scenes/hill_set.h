/* hill_set.h - Launch Hill at night, and what the light of a firework does to it (SC56).
 * Everything here is drawn in its day colours. Then the light engine decides, pixel by pixel, how much light gets there and of which colour: there
 * is a table for every step from dark to lit, made from the palette, and an ordered dither between two steps. So one heart lights both
 * sides of the Wall, and the light comes and goes softly. Everything is a pure function of its arguments. */
#ifndef HILL_SET_H
#define HILL_SET_H
#include "launch_props.h"
#include "pal.h"
#define HL_N 7
enum { HL_PINK, HL_PURPLE, HL_GOLD, HL_KINDS };
enum { HL_THINGS, HL_FACES };                                          /* a face never goes quite as dark as a hill */
static uint8_t hl_lut[2][HL_KINDS][HL_N][256];
/* the nearest colour we have. A colour may get darker, but it must not lose what it is: a skin that turns grey is worse than one that is a shade too light */
static uint8_t hl_near(float r, float g, float b, float keep) {
    int best = 1; float bd = 1e30f; const float Y = 0.30f * r + 0.59f * g + 0.11f * b, U = (b - Y) * keep, V = (r - Y) * keep;
    for (int i = 1; i < 256; i++) { float q = 0.30f * TK_PAL[i][0] + 0.59f * TK_PAL[i][1] + 0.11f * TK_PAL[i][2], dy = q - Y, du = TK_PAL[i][2] - q - U, dv = TK_PAL[i][0] - q - V, d = dy * dy + 1.1f * du * du + 1.7f * dv * dv; if (d < bd) { bd = d; best = i; } } return (uint8_t)best;
}
static inline void hl_init(void) {
    static int done; if (done) return; done = 1;
    static const float AMB[2][3] = { { 0.17f, 0.20f, 0.35f }, { 0.42f, 0.43f, 0.62f } }, COL[HL_KINDS][3] = { { 1.12f, 0.66f, 0.86f }, { 0.78f, 0.58f, 1.14f }, { 1.04f, 0.99f, 0.86f } };
    for (int s = 0; s < 2; s++) for (int k = 0; k < HL_KINDS; k++) for (int l = 0; l < HL_N; l++) for (int i = 0; i < 256; i++) {
        float v[3]; const float u = l / (HL_N - 1.0f);
        for (int q = 0; q < 3; q++) { v[q] = TK_PAL[i][q] * (AMB[s][q] + (COL[k][q] - AMB[s][q]) * u); if (v[q] > 255) v[q] = 255; }
        if (s && k == HL_PINK) { static const float M[3] = { 1.05f, 0.85f, 1.02f }, W[3] = { 1.16f, 0.62f, 0.86f }; const float Y = 0.30f * TK_PAL[i][0] + 0.59f * TK_PAL[i][1] + 0.11f * TK_PAL[i][2]; float ov = (TK_PAL[i][0] - 0.5f * (TK_PAL[i][1] + TK_PAL[i][2])) / 80 + 1; ov = 0.30f * (ov < 0 ? 0 : ov > 1 ? 1 : ov); for (int q = 0; q < 3; q++) { float c = TK_PAL[i][q] * M[q] * (1 - ov) + Y * W[q] * ov; v[q] = TK_PAL[i][q] * AMB[s][q] * (1 - u) + c * u; if (v[q] > 255) v[q] = 255; } }      /* pink light, not a red one: part of it is laid on top. Not on a teal coat: that would only make it grey */
        hl_lut[s][k][l][i] = k == HL_GOLD && l == HL_N - 1 ? (uint8_t)i : hl_near(v[0], v[1], v[2], !s ? 1.08f : k == HL_PURPLE ? 1.75f - 0.65f * u : 1.22f - 0.20f * u);
    }
}
static int hl_dith(int i, int j) { static const uint8_t M[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; return M[(j & 3) * 4 + (i & 3)]; }
/* a light: where on the screen, how far it reaches to the side and up, how strong 0..1. all = light that is everywhere */
typedef struct { float x, y, rx, ry, k; } Hl;
static uint8_t hl_key = PAL_RAMP(RAMP_SICK, 3), hl_bg[TH][TW];         /* the colour nobody wears */
static float hl_at(float all, const Hl *g, int n, float x, float y) { float v = all; for (int k = 0; k < n; k++) { float dx = (x - g[k].x) / g[k].rx, dy = (y - g[k].y) / g[k].ry, d = 1 - sqrtf(dx * dx + dy * dy); if (d > 0) v += g[k].k * d; } return v < 0 ? 0 : v > 1 ? 1 : v; }
static uint8_t hl_c(int set, int kind, float v, int i, int j, uint8_t c) { v *= HL_N - 1; int b = (int)v; if (b < HL_N - 1 && (v - b) * 16 > hl_dith(i, j) + 0.5f) b++; return hl_lut[set][kind][b][c]; }
/* people: draw them between hl_begin() and one of the two ends */
static inline void hl_begin(void) { memcpy(hl_bg, tk_fb, sizeof hl_bg); memset(tk_fb, hl_key, sizeof hl_bg); rig_shadow = 0; }
static inline void hl_over(int set, int kind, float all, const Hl *g, int n, const uint8_t src[TH][TW]) { hl_init(); for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) { uint8_t c = src[j][i]; if (c != hl_key) tk_fb[j][i] = hl_c(set, kind, hl_at(all, g, n, i + 0.5f, j + 0.5f), i, j, c); } }      /* a picture that is kept, over whatever is there */
static uint8_t hl_lay[TH][TW];                                         /* the last people, as they were drawn */
static inline void hl_end(int set, int kind, float all, const Hl *g, int n) { hl_init(); memcpy(hl_lay, tk_fb, sizeof hl_lay); for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) { uint8_t c = tk_fb[j][i]; tk_fb[j][i] = c == hl_key ? hl_bg[j][i] : hl_c(set, kind, hl_at(all, g, n, i + 0.5f, j + 0.5f), i, j, c); } }
/* ... and then an edge of light on them, on the side of (lx, ly). w = how many lines; v 0..1 = how much of the edge is there */
static inline void hl_edge(float lx, float ly, int w, float v, uint8_t c) {
    if (v <= 0) return;
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) { if (hl_lay[j][i] == hl_key || v * 16 <= hl_dith(i, j) + 0.5f) continue; float dx = lx - i, dy = ly - j, d = sqrtf(dx * dx + dy * dy) + 0.01f; dx /= d; dy /= d; for (int q = 1; q <= w + 1; q++) { int x = i + (int)floorf(dx * q * 1.2f + 0.5f), y = j + (int)floorf(dy * q * 1.2f + 0.5f); if (x < 0 || y < 0 || x >= TW || y >= TH) break; if (hl_lay[y][x] == hl_key) { if (q > 1) tk_fb[j][i] = c; break; } } }      /* the ink line stays: the light is just inside it */
}
/* ... or seen from behind, against the light: a dark shape, and an edge of light on the side of (lx, ly). How strong it is, 0..2: one line, then two.
 * Without any light there is still the night sky: a thin blue line on top of every head */
static inline void hl_shape(uint8_t body, uint8_t sky, float lx, float ly, float edge, uint8_t c0, uint8_t c1) {
    static uint8_t m[TH][TW]; memcpy(m, tk_fb, sizeof m); memcpy(tk_fb, hl_bg, sizeof m);
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) {
        if (m[j][i] == hl_key) continue;
        float dx = lx - i, dy = ly - j, d = sqrtf(dx * dx + dy * dy) + 0.01f; int out = 3; dx /= d; dy /= d;
        for (int q = 1; q <= 2 && out == 3; q++) { int x = i + (int)floorf(dx * q * 1.2f + 0.5f), y = j + (int)floorf(dy * q * 1.2f + 0.5f); if (x < 0 || y < 0 || x >= TW || y >= TH) break; if (m[y][x] == hl_key) out = q; }
        const uint8_t top = sky && j && m[j - 1][i] == hl_key ? sky : body;
        tk_fb[j][i] = out == 1 ? (edge > 1.15f ? c0 : edge > 0.55f ? c1 : edge > 0.2f && top != sky && ((i + j) & 1) ? c1 : top) : out == 2 && edge > 1.55f ? c1 : top;
    }
}

/* ------------------------------------------------ the whole park from above, along the Wall. Hillvile on the left, the other side on the right.
 * Of the other side there is only darkness, the outline of roofs and a few embers: nobody is shown that town before its time (GAG_BIBLE 8.2).
 * X = to the side of the Wall, k = how near: 1 = at the foot of the hill, 0 = the horizon. The picture is drawn once and kept */
#define HP_H 46.0f
static float hp_vx = 120, hp_vy = 80, hp_s = 1;                        /* where the Wall vanishes, and how big everything is */
static float hp_x(float X, float k) { return hp_vx + X * k * hp_s; }
static float hp_y(float k, float h) { return hp_vy + (HP_H - h) * k * hp_s; }
static inline void hp_house(float X, float k, float w, float h, uint8_t wall, uint8_t roof) {
    const float K = k * hp_s, x = hp_x(X, k), y = hp_y(k, 0), a = w * K * 0.5f, b = h * K, r = w * K * 0.55f; wd_quad(x - a, y, x + a, y, x + a, y - b, x - a, y - b, wall, INK); wd_quad(x - a * 1.25f, y - b, x + a * 1.25f, y - b, x + a * 0.55f, y - b - r, x - a * 0.55f, y - b - r, roof, INK);
    if (a > 3) { int v = a > 6 ? 2 : 1; for (int q = -1; q <= 1; q += 2) tk_rect((int)(x + q * a * 0.5f), (int)(y - b * 0.62f), v, v, INK); tk_rect((int)(x - v * 0.5f), (int)(y - b * 0.42f), v, (int)(b * 0.42f) + 1, INK); tk_rect((int)(x + a * 0.5f), (int)(y - b - r * 1.15f), v, (int)(r * 0.5f) + 1, INK); }
}
static inline void hp_tree(float X, float k, float r) {
    const float K = k * hp_s, x = hp_x(X, k), y = hp_y(k, 0), R = r * K; wd_line(x, y, x + 0.1f, y - R * 0.6f, 1.4f, PAL_RAMP(RAMP_WOOD, 2)); wd_blob_ol(x, y - R * 1.25f, R, R * 0.95f, 0, PAL_RAMP(RAMP_GRASS, 4), INK, WB_OUT); wd_blob(x + R * 0.28f, y - R * 1.5f, R * 0.5f, R * 0.38f, 0, PAL_RAMP(RAMP_GRASS, 6), 0);
}
static inline void hp_tent(float X, float k, float w, float h, uint8_t c) {
    const float K = k * hp_s, x = hp_x(X, k), y = hp_y(k, 0), a = w * K * 0.5f, b = h * K; wd_quad(x - a, y, x + a, y, x + a * 0.9f, y - b * 0.5f, x - a * 0.9f, y - b * 0.5f, PAL_UI_CREAM, INK); wd_tri(x - a * 1.15f, y - b * 0.5f, x + a * 1.15f, y - b * 0.5f, x, y - b - 0.01f, INK); wd_tri(x - a * 0.98f, y - b * 0.53f, x + a * 0.98f, y - b * 0.53f, x, y - b + 1, c);
    for (int q = -1; q <= 1; q += 2) wd_tri(x + q * a * 0.25f, y - b * 0.53f, x + q * a * 0.62f, y - b * 0.53f, x, y - b + 1.2f, PAL_WHITE);
    wd_line(x, y - b, x + 0.1f, y - b - 2.2f, 0.01f, INK); tk_px((int)x + 1, (int)(y - b - 2.2f), c);
}
static inline void hp_stage(float X, float k) {                               /* the bandstand, from the back of it: five hours ago everybody was there */
    const float K = k * hp_s, x = hp_x(X, k), y = hp_y(k, 0), a = 14 * K; wd_quad(x - a, y, x + a, y, x + a, y - 3.4f * K, x - a, y - 3.4f * K, PAL_RAMP(RAMP_PEACH, 3), INK); for (int q = 0; q < 4; q++) { float u = x - a * 0.88f + q * a * 0.587f; wd_line(u, y - 3 * K, u + 0.1f, y - 15 * K, 1.2f, PAL_WHITE); }
    wd_quad(x - a * 1.15f, y - 14 * K, x + a * 1.15f, y - 14 * K, x + a * 0.3f, y - 23 * K, x - a * 0.3f, y - 23 * K, PAL_PAINT(PAINT_BUBBLEGUM, 1), INK); for (int q = -1; q <= 1; q++) wd_quad(x + a * (q * 0.72f - 0.13f), y - 14.6f * K, x + a * (q * 0.72f + 0.13f), y - 14.6f * K, x + a * (q * 0.2f + 0.05f), y - 22.4f * K, x + a * (q * 0.2f - 0.05f), y - 22.4f * K, PAL_WHITE, 0);
}
/* over there: a black roof, and an edge where light from this side would catch it. kind 0 = a house that leans, 1 = a tower, 2 = a dead tree */
static inline void hp_shade(float X, float k, float w, float h, float crook, int kind) {
    const float K = k * hp_s, x = hp_x(X, k), y = hp_y(k, 0), a = w * K * 0.5f, b = h * K, c = crook * K; const uint8_t d = PAL_PAINT(PAINT_JET, 0), e = PAL_RAMP(RAMP_STONE, 5);
    if (kind == 2) { for (int q = -1; q <= 1; q++) wd_line(x, y - b * 0.4f, x + q * a + c * 0.3f, y - b * (q ? 0.8f : 1.0f), 0.9f, d); wd_line(x, y, x + 0.1f, y - b * 0.5f, 1.3f, d); wd_line(x - a, y - b * 0.8f, x - a * 0.5f, y - b * 0.62f, 0.01f, e); return; }
    wd_quad(x - a, y + 1, x + a, y + 1, x + a + c, y - b, x - a + c, y - b, d, 0); const float r = kind ? w * K * 1.5f : w * K * 0.7f, px = x + c * 1.7f; wd_tri(x - a * 1.35f + c, y - b, x + a * 1.35f + c, y - b, px, y - b - r, d);
    if (!kind) { float cx = x + a * 0.55f + c * 1.3f, cy = y - b - r * 0.45f; wd_quad(cx - a * 0.14f, cy, cx + a * 0.14f, cy, cx + a * 0.24f, cy - r * 0.75f, cx - a * 0.06f, cy - r * 0.75f, d, 0); if (a > 8) { wd_line(cx - a * 0.14f, cy, cx - a * 0.06f, cy - r * 0.75f, 0.01f, e); for (int q = -1; q <= 1; q += 2) wd_quad(x + q * a * 0.45f - a * 0.14f + c * 0.5f, y - b * 0.72f, x + q * a * 0.45f + a * 0.14f + c * 0.5f, y - b * 0.66f, x + q * a * 0.45f + a * 0.12f + c * 0.4f, y - b * 0.42f, x + q * a * 0.45f - a * 0.12f + c * 0.4f, y - b * 0.46f, PAL_RAMP(RAMP_STONE, 1), 0); } }
    wd_line(x - a * 1.35f + c, y - b, px, y - b - r, 0.01f, e); wd_line(x - a + 0.5f, y, x - a + c + 0.5f, y - b, 0.01f, PAL_RAMP(RAMP_STONE, 3));
}
/* the Wall. Seen from above its middle we see the top and, because it is built like a dam, both of its sides. All of it in true perspective */
static inline void hp_wall(void) {
    const float h = 25, w = 3.5f, wb = 16.5f, Hc = HP_H, a = w / (Hc - h), b = wb / Hc;
    static int16_t id[2][TW];
    for (int j = 0; j < TH; j++) {
        const float y = (j + 0.5f - hp_vy) / hp_s;
        for (int i = 0; i < TW; i++) {
            int16_t *I = &id[j & 1][i]; *I = -1; if (y <= 1.0f) continue; const float sx = (i + 0.5f - hp_vx) / hp_s, u = fabsf(sx) / y; if (u > b) continue;
            const int side = sx > 0, top = u <= a; const float q = top ? 0 : (w - u * (Hc - h)) / (u * h - (wb - w)), Z = (Hc - h + h * q) / y; const int row = top ? 20 : (int)(q * 6), col = (int)floorf(Z * 7.0f + (top ? 0 : 0.5f * (row & 1)));
            *I = (int16_t)((col & 255) * 64 + row * 2 + (top ? 0 : side)); uint32_t h2 = tk_hash((uint32_t)*I * 13u + 7);
            uint8_t c = top ? PAL_RAMP(RAMP_STONE, h2 % 4 == 0 ? 5 : 6) : side ? PAL_RAMP(RAMP_STONE, h2 % 4 == 0 ? 1 : 2) : PAL_RAMP(RAMP_STONE, h2 % 4 == 0 ? 3 : 4);
            if (y > 20 && ((i && id[j & 1][i - 1] >= 0 && id[j & 1][i - 1] != *I && y > 34) || (j && id[(j + 1) & 1][i] >= 0 && id[(j + 1) & 1][i] != *I))) c = top ? PAL_RAMP(RAMP_STONE, 3) : side ? PAL_RAMP(RAMP_STONE, 0) : PAL_RAMP(RAMP_STONE, 2);
            if (top && a - u < 0.9f / y) c = side ? PAL_RAMP(RAMP_STONE, 4) : PAL_RAMP(RAMP_STONE, 7);
            tk_fb[j][i] = c;
        }
    }
    for (int n = 92; n >= 0; n--) {                                       /* the teeth along both edges, the far ones first */
        const float Z = 0.235f + n * 0.095f, y = (Hc - h) / Z, k = 1 / Z * hp_s, tall = 5.2f * k; if (y < 5) continue;
        for (int q = -1; q <= 1; q += 2) { const float x = hp_vx + q * a * y * hp_s, Y = hp_vy + y * hp_s, r = 1.6f * k; if (r < 0.5f) { tk_px((int)x, (int)(Y - 1), PAL_RAMP(RAMP_STONE, q < 0 ? 4 : 1)); continue; } wd_tri(x - r * 1.25f, Y + 0.5f, x + r * 1.25f, Y + 0.5f, x + q * 0.35f * r, Y - tall - 0.8f, INK); wd_tri(x - r * 0.75f, Y, x + r * 0.75f, Y, x + q * 0.35f * r, Y - tall * 0.8f, PAL_RAMP(RAMP_STONE, q < 0 ? 5 : 3)); }
    }
}
static inline void hp_park(void) {
    wd_cam(120, 80, 1);
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) {
        const int west = i < hp_vx; const float X0 = (i - hp_vx) / hp_s, ridge = hp_vy - 1.5f - hp_s * (west ? 1.6f + 2.4f * sinf(X0 * 0.052f + 1) + 1.2f * sinf(X0 * 0.13f) : 1.5f + 2.4f * fabsf(sinf(X0 * 0.085f)) + 1.8f * fabsf(sinf(X0 * 0.21f + 1)));
        if (j < hp_vy) { tk_fb[j][i] = j >= ridge ? (west ? PAL_RAMP(RAMP_GRASS, 2) : PAL_PAINT(PAINT_JET, 0)) : hl_key; continue; }
        const float k = (j - hp_vy + 0.5f) / HP_H / hp_s, X = X0 / k, Z = 1 / k; const int row = (int)floorf(Z * 2.3f + 0.25f * sinf(X * 0.021f)), patch = (int)floorf(X / 47 + row * 0.37f); uint32_t h = tk_hash((uint32_t)(row * 57 + patch * 911 + 5000));
        tk_fb[j][i] = west ? PAL_RAMP(RAMP_GRASS, k < 0.42f ? 3 + (int)(h % 3) : 4) : PAL_RAMP(RAMP_STONE, k < 0.5f ? (int)(h % 2) : 1);
    }
    for (int n = 0; n < 420; n++) {                                       /* grass, and on the other side what is left of it */
        uint32_t h = tk_hash(n * 73u + 11); const float Z = 0.55f + (h % 1000) * 0.0022f, k = 1 / Z, x = ((h >> 10) % 2400) * 0.1f, y = hp_y(k, 0); const int west = x < hp_vx; if (y > TH + 2) continue; const int l = k > 0.75f ? 2 : 1;
        for (int q = -1; q <= 1; q++) for (int r = 0; r < l + (q == 0); r++) tk_px((int)(x + q * (1 + r * 0.5f)), (int)y - r, west ? PAL_RAMP(RAMP_GRASS, h & 1024 ? 5 : 2) : PAL_RAMP(RAMP_STONE, h & 1024 ? 2 : 0));
    }
    /* the river comes from the left, goes under the Wall and out on the other side: the same water */
    for (int i = 0; i < TW; i++) { float u = (i - hp_vx) / 120.0f / hp_s, y = hp_vy + hp_s * (13.5f - 2.4f * u + 1.3f * sinf(u * 7.2f)), w = hp_s * (2.4f + 0.8f * fabsf(u)); const int west = i < hp_vx; for (int j = (int)(y - w); j <= (int)(y + w); j++) if (j >= 0 && j < TH) tk_fb[j][i] = j == (int)(y - w) ? PAL_RAMP(RAMP_WOOD, 1) : tk_hash((uint32_t)(i / 5 * 31 + j * 7)) % 4 == 0 ? (west ? PAL_WHITE : PAL_RAMP(RAMP_STONE, 6)) : west ? PAL_RAMP(RAMP_SKY, 5) : PAL_RAMP(RAMP_STONE, 3); }
    for (int j = (int)hp_vy + 20; j < TH; j++) { float k = (j - hp_vy) / HP_H / hp_s, x = hp_x(-40 - 16 * sinf(k * 3.0f), k); for (int i = (int)(x - 3.0f * k * hp_s); i <= (int)(x + 3.0f * k * hp_s); i++) if (i >= 0 && i < hp_vx - 2) tk_fb[j][i] = PAL_RAMP(RAMP_PEACH, 4); }      /* a path from the hill to the stage */
    static const float FT[10][3] = { { -330, 0.13f, 21 }, { -240, 0.14f, 19 }, { -150, 0.13f, 21 }, { -75, 0.14f, 18 }, { -300, 0.20f, 14 }, { -36, 0.19f, 14 }, { -430, 0.16f, 18 }, { -200, 0.20f, 14 }, { -500, 0.15f, 20 }, { -600, 0.14f, 20 } }; for (int k = 0; k < 10; k++) hp_tree(FT[k][0], FT[k][1], FT[k][2]);
    hp_house(-268, 0.22f, 36, 22, PAL_RAMP(RAMP_PEACH, 6), PAL_PAINT(PAINT_TANGERINE, 1)); hp_house(-214, 0.21f, 34, 20, PAL_RAMP(RAMP_SKY, 6), PAL_PAINT(PAINT_LAVENDER, 1)); hp_house(-160, 0.23f, 34, 22, PAL_UI_CREAM, PAL_PAINT(PAINT_ROSE, 1)); hp_house(-96, 0.22f, 32, 20, PAL_RAMP(RAMP_MINT, 6), PAL_PAINT(PAINT_TEAL, 1)); hp_house(-56, 0.21f, 30, 20, PAL_UI_CREAM, PAL_PAINT(PAINT_HONEY, 1)); hp_house(-380, 0.22f, 34, 20, PAL_UI_CREAM, PAL_PAINT(PAINT_TEAL, 1)); hp_house(-440, 0.21f, 34, 22, PAL_RAMP(RAMP_PEACH, 6), PAL_PAINT(PAINT_ROSE, 1));
    hp_tree(-190, 0.44f, 11); hp_house(-232, 0.46f, 30, 20, PAL_UI_CREAM, PAL_PAINT(PAINT_ROSE, 1)); hp_house(-160, 0.45f, 30, 18, PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_PAINT(PAINT_GRAPE, 1)); hp_house(-290, 0.45f, 30, 19, PAL_RAMP(RAMP_MINT, 6), PAL_PAINT(PAINT_HONEY, 1)); hp_tent(-104, 0.50f, 28, 26, PAL_PAINT(PAINT_CHERRY, 1)); hp_tent(-72, 0.46f, 22, 21, PAL_PAINT(PAINT_TEAL, 1)); hp_tree(-34, 0.42f, 9);
    hp_tree(-150, 0.70f, 12); hp_house(-124, 0.76f, 30, 19, PAL_RAMP(RAMP_SKY, 6), PAL_PAINT(PAINT_TANGERINE, 1)); hp_stage(-58, 0.80f); hp_tree(-31, 0.70f, 7); hp_tree(-94, 0.92f, 11); hp_tree(-116, 1.02f, 10); hp_tree(-190, 0.80f, 12);
    static const float SH[19][6] = { { 60, 0.15f, 20, 60, 0, 2 }, { 96, 0.17f, 30, 40, 6, 0 }, { 150, 0.18f, 16, 74, 8, 1 }, { 190, 0.17f, 34, 36, -6, 0 }, { 250, 0.18f, 32, 48, 7, 0 }, { 320, 0.17f, 15, 84, -8, 1 }, { 370, 0.18f, 34, 38, 6, 0 }, { 440, 0.17f, 30, 50, -6, 0 }, { 540, 0.17f, 32, 42, 5, 0 }, { 640, 0.17f, 18, 70, 5, 1 },
        { 56, 0.40f, 16, 30, 0, 2 }, { 92, 0.42f, 28, 24, -4, 0 }, { 136, 0.44f, 13, 42, 5, 1 }, { 178, 0.43f, 32, 20, 5, 0 }, { 226, 0.45f, 16, 30, 0, 2 }, { 262, 0.44f, 28, 26, -5, 0 }, { 84, 0.78f, 15, 26, 0, 2 }, { 124, 0.80f, 30, 21, 4, 0 }, { 168, 0.84f, 14, 24, 0, 2 } };
    for (int k = 0; k < 19; k++) hp_shade(SH[k][0], SH[k][1], SH[k][2], SH[k][3], SH[k][4], (int)SH[k][5]);
    hp_wall();
}
/* view 0: from behind them. view 1: from beside them, nearer, and the Wall further to the right */
static inline void hp_draw(int view, int dy, int kind, float all, const Hl *g, int n) {
    static uint8_t kept[2][TH][TW], moved[TH][TW]; static int have[2]; static uint8_t back[TH][TW];
    if (!have[view]) { memcpy(back, tk_fb, sizeof back); float cx = wd_cx, cy = wd_cy, cz = wd_z; hp_vx = view ? 196 : 120; hp_vy = view ? 74 : 80; hp_s = view ? 1.25f : 1; hp_park(); memcpy(kept[view], tk_fb, sizeof back); memcpy(tk_fb, back, sizeof back); wd_cam(cx, cy, cz); have[view] = 1; }
    if (!dy) { hl_over(HL_THINGS, kind, all, g, n, kept[view]); return; }
    for (int j = 0; j < TH; j++) { int q = j - dy; if (q < 0) memset(moved[j], hl_key, TW); else memcpy(moved[j], kept[view][q < TH ? q : TH - 1], TW); } hl_over(HL_THINGS, kind, all, g, n, moved);
}
/* fires on the other side, far off. They burn by themselves: draw them after the light */
static inline void hp_embers(float t, int dy, float v) {
    static const int16_t E[9][2] = { { 138, 88 }, { 151, 99 }, { 166, 86 }, { 181, 104 }, { 196, 90 }, { 209, 112 }, { 221, 97 }, { 234, 88 }, { 172, 120 } };
    for (int k = 0; k < 9; k++) { float w = sinf(t * (1.7f + 0.31f * k) + k * 2.1f); if (w < -0.55f || (k * 37 % 100) * 0.01f > v) continue; tk_px(E[k][0], E[k][1] + dy, w > 0.4f ? PAL_PAINT(PAINT_HELLFIRE, 2) : PAL_PAINT(PAINT_RUST, 1)); }
}

/* ------------------------------------------------ the top of the hill, seen from behind them (view 0). Screen pixels; dy = the camera is not up here yet */
static float hl_crest(float x) { float a = (x - 45) / 50, r = x > 95 ? x - 95 : 0; return 119 + 2.8f * a * a * (x < 95 ? 1 : 1) + 0.0125f * r * r + 0.5f * sinf(x * 0.33f) + 0.35f * sinf(x * 0.81f + 1); }
/* the way up, from the feet of the one who is there first: d = how many units he still has to go */
static inline void hl_way(float d, float *x, float *y, float *z) { float u = d / 80; *x = 111 - 55 * u; *y = 126.5f + 30 * u * fabsf(u) - 5 * u * (u < 0 ? 0 : 1) * (1 - fminf(1, u)); *z = 0.62f + 0.16f * fmaxf(0, u); }
static inline void hl_hill(int dy) {
    for (int i = 0; i < TW; i++) { int c = (int)(hl_crest(i + 0.5f) + 0.5f); for (int j = c < 0 ? 0 : c; j + dy < TH; j++) { if (j + dy < 0) continue; float u = 1 - (j - c) / 26.0f; tk_fb[j + dy][i] = j < c + 1 ? PAL_RAMP(RAMP_GRASS, 5) : PAL_RAMP(RAMP_GRASS, u * 16 > hl_dith(i, j) + 0.5f ? 4 : 3); } }
    for (int k = 0; k <= 130; k++) { float x, y, z, d = 14 + k * 0.75f; hl_way(d, &x, &y, &z); y += dy + 0.8f; float w = 2.3f + 5.5f * (d - 14) / 90; for (int i = (int)(x - w * 1.4f); i <= (int)(x + w * 1.4f); i++) for (int j = (int)(y - w * 0.45f); j <= (int)(y + w * 0.45f); j++) if (i >= 0 && i < TW && j >= 0 && j < TH && j - dy > hl_crest(i + 0.5f) + 1) tk_fb[j][i] = PAL_RAMP(RAMP_WOOD, tk_hash((uint32_t)(i / 3 * 37 + j * 11)) % 6 ? 4 : 3); }
    for (int k = 0; k < 150; k++) { uint32_t h = tk_hash((uint32_t)(k * 91 + 3)); int x = (int)(h % TW), up = (int)((h >> 9) % 46); float y = hl_crest((float)x) + up * up * 0.021f + dy; int l = 1 + up / 20 + (int)(h >> 20) % 2; if (x > 92 && x < 102) l += 1; for (int q = -1; q <= 1; q++) for (int r = 0; r < l + (q == 0); r++) { int X = (int)(x + q * (1 + r * 0.55f)), Y = (int)y - r; tk_px(X, Y, PAL_RAMP(RAMP_GRASS, h & 4096 ? 5 : up > 26 ? 2 : 4)); } }
}

/* ------------------------------------------------ the old iron launch stand. (x, y) = the ground between its feet. A rocket in it has its middle at hs_at(14) */
#define HS_A (-1.23f)
static inline void hs_at(float x, float y, float s, float d, float *px, float *py) { *px = x + s * (1 + d * cosf(HS_A)); *py = y + s * (-12 + d * sinf(HS_A)); }
static inline void hs_stand(float x, float y, float s, float shake) {
    const uint8_t r0 = PAL_PAINT(PAINT_RUST, 0), r1 = PAL_PAINT(PAINT_RUST, 1), r2 = PAL_PAINT(PAINT_RUST, 2), g0 = PAL_RAMP(RAMP_STEEL, 2), g1 = PAL_RAMP(RAMP_STEEL, 4); const float c = cosf(HS_A + shake), d = sinf(HS_A + shake); const int big = wd_z * s > 1.6f;
    if (wd_z * s < 1.1f) {                                             /* far off there is no room for ink */
        float X0, Y0, X1, Y1; hs_at(x, y, s, -9, &X0, &Y0); hs_at(x, y, s, 9, &X1, &Y1); for (int q = -1; q <= 1; q += 2) wd_line(x + s, y - 12.5f * s, x + s * (q < 0 ? -8.4f : 9.6f), y, 1.15f / wd_z, q < 0 ? r1 : r0); wd_line(x - 4.6f * s, y - 5 * s, x + 6.2f * s, y - 5.01f * s, 0.9f / wd_z, r0); wd_line(X0, Y0, X1, Y1, 2.4f / wd_z, r1); wd_line(X0 - 0.7f / wd_z, Y0, X1 - 0.7f / wd_z, Y1, 0.8f / wd_z, r2); return;
    }
#define HS(u, v) x + s * (u), y + s * (v)
#define HR(u, v) x + s * (1 + (u) * c - (v) * d), y + s * (-12 + (u) * d + (v) * c)
    wd_line(HS(1, -12), HS(3.6f, -1.2f), 1.5f * s, INK); wd_line(HS(1, -12), HS(3.6f, -1.2f), 0.6f * s, r0);                                         /* the leg behind */
    for (int q = -1; q <= 1; q += 2) { float fx = q < 0 ? -8.4f : 9.6f; wd_line(HS(1, -12.6f), HS(fx, -0.4f), 2.1f * s, INK); wd_line(HS(1, -12.6f), HS(fx, -0.6f), 1.15f * s, r1); if (big) wd_line(HS(0.6f, -12.4f), HS(fx - 0.35f, -0.8f), 0.35f * s, r2); wd_quad(HS(fx - 2.5f, -0.7f), HS(fx + 2.5f, -0.7f), HS(fx + 2.5f, 0.7f), HS(fx - 2.5f, 0.7f), r0, INK); if (big) { wd_blob(HS(fx - 1.5f, -0.1f), 0.4f * s, 0.4f * s, 0, g1, 0); wd_blob(HS(fx + 1.5f, -0.1f), 0.4f * s, 0.4f * s, 0, g1, 0); } }
    wd_line(HS(-4.6f, -5.0f), HS(6.2f, -5.01f), 1.5f * s, INK); wd_line(HS(-4.6f, -5.0f), HS(6.2f, -5.01f), 0.7f * s, r1);
    if (big) for (int k = 0; k <= 7; k++) { float a0 = HS_A + SP_PI + (k - 3.5f) * 0.16f, a1 = a0 + 0.16f; if (k < 7) { wd_line(HS(1 + 7.6f * cosf(a0), -12 + 7.6f * sinf(a0)), HS(1 + 7.6f * cosf(a1), -12 + 7.6f * sinf(a1)), 1.3f * s, INK); wd_line(HS(1 + 7.6f * cosf(a0), -12 + 7.6f * sinf(a0)), HS(1 + 7.6f * cosf(a1), -12 + 7.6f * sinf(a1)), 0.6f * s, g0); } wd_line(HS(1 + 7.2f * cosf(a0), -12 + 7.2f * sinf(a0)), HS(1 + 8.2f * cosf(a0), -12 + 8.2f * sinf(a0)), 0.35f * s, INK); }      /* how far it can be tipped */
    wd_quad(HR(-9.4f, -1.6f), HR(9.0f, -1.6f), HR(9.0f, 1.6f), HR(-9.4f, 1.6f), r1, INK); wd_quad(HR(-9.0f, -1.2f), HR(8.6f, -1.2f), HR(8.6f, -0.5f), HR(-9.0f, -0.5f), r2, 0); wd_quad(HR(-9.0f, 0.5f), HR(8.6f, 0.5f), HR(8.6f, 1.2f), HR(-9.0f, 1.2f), r0, 0);
    if (big) { static const float W[7][3] = { { -7.6f, 0.4f, 1.6f }, { -3.4f, -0.7f, 1.2f }, { -0.6f, 0.7f, 2.0f }, { 2.7f, -0.3f, 1.1f }, { 5.1f, 0.5f, 1.5f }, { 6.9f, -0.8f, 0.9f }, { -5.4f, 0.0f, 0.9f } }; for (int k = 0; k < 7; k++) wd_blob(HR(W[k][0], W[k][1]), 0.5f * W[k][2] * s, 0.34f * W[k][2] * s, HS_A, k & 1 ? r0 : PAL_PAINT(PAINT_TANGERINE, 0), 0); }
    wd_blob_ol(HS(1, -12), 2.0f * s, 2.0f * s, 0, g0, INK, WB_OUT | WB_SHADE); if (big) { wd_line(HS(-0.6f, -13.4f), HS(2.6f, -10.6f), 1.3f * s, INK); wd_line(HS(-0.4f, -13.2f), HS(2.4f, -10.8f), 0.6f * s, g1); }      /* the wing nut */
#undef HR
#undef HS
}
/* the two rings that hold the stick, in front of the rocket */
static inline void hs_rings(float x, float y, float s, float shake) {
    if (wd_z * s < 1.1f) return;
    const float c = cosf(HS_A + shake), d = sinf(HS_A + shake);
#define HR(u, v) x + s * (1 + (u) * c - (v) * d), y + s * (-12 + (u) * d + (v) * c)
    for (int k = 0; k < 2; k++) { float u = k ? 7.2f : 2.4f; wd_quad(HR(u - 0.8f, -2.2f), HR(u + 0.8f, -2.2f), HR(u + 0.8f, 2.2f), HR(u - 0.8f, 2.2f), PAL_RAMP(RAMP_STEEL, 3), INK); wd_quad(HR(u + 0.1f, -1.8f), HR(u + 0.6f, -1.8f), HR(u + 0.6f, 1.0f), HR(u + 0.1f, 1.0f), PAL_RAMP(RAMP_STEEL, 5), 0); }
#undef HR
}

/* ------------------------------------------------ the heart. Screen pixels; (x, y) = its middle, R = half as wide as it is. a = seconds since it opened, v = how bright it still is,
 * gone = seconds since it began to let go (less than 0: not yet) */
static inline void hf_curve(float u, float *x, float *y) { float s = sinf(u); *x = s * s * s; *y = -(13 * cosf(u) - 5 * cosf(2 * u) - 2 * cosf(3 * u) - cosf(4 * u)) / 16; }
static inline void hf_even(float w, float *x, float *y) {                     /* w 0..1, in steps of the same length */
    static float L[513]; static int have; if (!have) { have = 1; float px, py; hf_curve(0, &px, &py); for (int k = 1; k <= 512; k++) { float qx, qy; hf_curve(k * 2 * SP_PI / 512, &qx, &qy); L[k] = L[k - 1] + sqrtf((qx - px) * (qx - px) + (qy - py) * (qy - py)); px = qx; py = qy; } }
    w -= floorf(w); int k = 0; while (k < 511 && L[k + 1] < w * L[512]) k++; float d = L[k + 1] - L[k]; hf_curve((k + (d > 0 ? (w * L[512] - L[k]) / d : 0)) * 2 * SP_PI / 512, x, y);
}
static inline void hf_glow(float x, float y, float R, float a, float v) {       /* in the sky, and it has the same shape */
    static float far_[256]; static int have; if (!have) { have = 1; for (int k = 0; k < 2048; k++) { float hx, hy; hf_curve(k * 2 * SP_PI / 2048, &hx, &hy); int q = (int)((atan2f(hy, hx) + SP_PI) * 255.99f / (2 * SP_PI)); float r = sqrtf(hx * hx + hy * hy); if (r > far_[q & 255]) far_[q & 255] = r; } for (int p = 0; p < 2; p++) for (int k = 0; k < 256; k++) if (far_[k] < 0.05f) far_[k] = far_[(k + 255) & 255]; }
    if (v <= 0) return;
    const float e = 1 - expf(-7 * a); R *= e; if (R < 2) return;
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) {
        float dx = (i + 0.5f - x) / R, dy = (j + 0.5f - y) / R, r = sqrtf(dx * dx + dy * dy); if (r > 4.2f) continue; float q = (atan2f(dy, dx) + SP_PI) * 255.99f / (2 * SP_PI); int k = (int)q; float h = far_[k & 255] + (far_[(k + 1) & 255] - far_[k & 255]) * (q - k), g = r / h;
        float w = g < 1 ? 0.50f + 0.42f * g * g : 0.92f * expf(-(r - h) * 1.35f); w *= 3.1f * v; int b = (int)w; if ((w - b) * 16 > hl_dith(i, j) + 0.5f) b++; if (b <= 0) continue; static const uint8_t C[4] = { 0, PAL_PAINT(PAINT_GRAPE, 0), PAL_PAINT(PAINT_MAGENTA, 0), PAL_PAINT(PAINT_MAGENTA, 1) }; tk_fb[j][i] = C[b > 3 ? 3 : b];
    }
}
static inline void hf_dot(float x, float y, int big, uint8_t c, uint8_t edge) { int X = (int)floorf(x), Y = (int)floorf(y); if (big >= 2) { tk_px(X - 1, Y, edge); tk_px(X + 2, Y, edge); tk_px(X - 1, Y + 1, edge); tk_px(X + 2, Y + 1, edge); tk_px(X, Y - 1, edge); tk_px(X + 1, Y - 1, edge); tk_px(X, Y + 2, edge); tk_px(X + 1, Y + 2, edge); } tk_px(X, Y, c); if (big >= 1) { tk_px(X + 1, Y, c); tk_px(X, Y + 1, c); tk_px(X + 1, Y + 1, c); } }
static inline void hf_heart(float x, float y, float R, float a, float v, float gone) {
    if (a < 0) return;
    static const int N[4] = { 36, 24, 14, 6 }; static const float F[4] = { 1, 0.74f, 0.47f, 0.2f };
    for (int o = 3; o >= 0; o--) for (int k = 0; k < N[o]; k++) {
        uint32_t h = tk_hash((uint32_t)(k * 97 + o * 1013 + 5)); float hx, hy; hf_even((k + 0.5f * (o & 1)) / N[o], &hx, &hy); const float jit = o ? 0.0009f * R : 0, jx = ((h % 100) - 50.0f) * jit, jy = ((h >> 8) % 100 - 50.0f) * jit, f = F[o] * R, w = 0.35f * sinf(a * 1.7f + k);
        float e = 1 - expf(-7 * a), e0 = 1 - expf(-7 * fmaxf(0, a - 0.09f)), px = x + hx * f * e + jx * e, py = y + hy * f * e + jy * e + w * fminf(1, a), life = v;
        if (gone >= 0) { float g = gone - (h >> 16) % 100 * 0.014f * (1.15f - 0.5f * hy); if (g > 0) { py += 7.5f * g * g + 2 * g; px += ((h >> 12) % 100 - 50) * 0.03f * g; life = v * (1 - g / (0.9f + (h >> 22) % 60 * 0.012f)); if (life <= 0) continue; } }
        float tw = 0.5f + 0.5f * sinf(a * (5 + (h >> 5) % 50 * 0.1f) + (h % 628) * 0.01f); if (a < 0.5f) for (int q = 0; q < 7; q++) { float u = q / 7.0f, lx = x + (hx * f + jx) * (e0 + (e - e0) * u) * (0.55f + 0.45f * u), ly = y + (hy * f + jy) * (e0 + (e - e0) * u) * (0.55f + 0.45f * u); tk_px((int)lx, (int)ly, q > 4 ? PAL_PAINT(PAINT_ROSE, 2) : PAL_PAINT(PAINT_ROSE, 1)); }
        float b = life * ((o ? 0.66f : 0.80f) + (o ? 0.5f : 0.34f) * tw) + (a < 0.3f ? 0.5f : 0); if (b < 0.12f) continue;
        uint8_t c = b > 0.95f ? PAL_WHITE : b > 0.68f ? PAL_PAINT(PAINT_BUBBLEGUM, 2) : b > 0.42f ? PAL_PAINT(PAINT_BUBBLEGUM, 1) : b > 0.25f ? PAL_PAINT(PAINT_ROSE, 1) : PAL_PAINT(PAINT_ROSE, 0); int big = o == 0 ? (b > 0.5f ? 2 : b > 0.3f ? 1 : 0) : o < 3 && b > 0.62f ? 1 : 0; hf_dot(px, py, big, c, b > 0.68f ? PAL_PAINT(PAINT_ROSE, 2) : PAL_PAINT(PAINT_ROSE, 0));
    }
}
/* it goes up: thin, and nobody hears much. u 0..1 */
static inline void hf_climb(float x0, float y0, float x1, float y1, float u, int purple) {
    const uint8_t hot = purple ? PAL_PAINT(PAINT_LAVENDER, 2) : PAL_WHITE, mid = purple ? PAL_PAINT(PAINT_VAPE_PURPLE, 1) : PAL_PAINT(PAINT_HONEY, 2), old = purple ? PAL_PAINT(PAINT_GRAPE, 0) : PAL_PAINT(PAINT_RUST, 1);
    for (int k = 26; k >= 0; k--) { float w = u - k * 0.021f; if (w < 0) continue; float e = 1 - powf(1 - w, 1.75f), px = x0 + (x1 - x0) * powf(e, 1.3f) + 0.5f * sinf(w * 21), py = y0 + (y1 - y0) * e; uint32_t h = tk_hash((uint32_t)(k * 31 + (int)(u * 30))); if (k > 9 && h % 3 == 0) continue; if (k > 15) { px += (int)(h >> 4) % 3 - 1; py += k * 0.12f; } if (!k) { hf_dot(px, py, purple ? 0 : 1, hot, mid); continue; } tk_px((int)px, (int)py, k < 5 ? (k < 2 ? hot : mid) : k < 14 ? mid : old); }
}
/* the answer: small and round, and whoever made it made it at home. a = seconds since it opened */
static inline void hf_small(float x, float y, float R, float a) {
    if (a < 0 || a > 4.2f) return;
    const float e = 1 - expf(-6 * a), v = 1 - a / 4.2f;
    if (a < 3) { wd_cam(120, 80, 1); nf_halo(x, y, R * 0.5f * e, R * 2.4f * e, PAL_PAINT(PAINT_GRAPE, 0), 0.7f * (1 - a / 3)); nf_halo(x, y, R * 0.2f * e, R * 1.2f * e, PAL_PAINT(PAINT_VAPE_PURPLE, 0), 0.7f * (1 - a / 3)); }
    for (int k = 0; k < 22; k++) {
        uint32_t h = tk_hash((uint32_t)(k * 53 + 900)); const int in = k >= 14; float b = in ? (k - 14) * 0.785f + 0.3f : k * 0.4488f + ((h % 100) - 50) * 0.002f, r = R * (in ? 0.5f : 0.9f + (h >> 8) % 100 * 0.0026f), px = x + cosf(b) * r * e, py = y + sinf(b) * r * e + 1.1f * a * a, life = v - (h >> 14) % 100 * 0.0035f; if (life <= 0.05f) continue;
        if (a < 0.6f) for (int q = 1; q < 6; q++) { float u = e * (1 - q * 0.11f); tk_px((int)(x + cosf(b) * r * u), (int)(y + sinf(b) * r * u), PAL_PAINT(PAINT_VAPE_PURPLE, 1)); }
        float tw = 0.5f + 0.5f * sinf(a * 9 + h % 7), z = life * (0.75f + 0.4f * tw); hf_dot(px, py, z > 0.55f ? 1 : 0, z > 0.85f ? PAL_WHITE : z > 0.55f ? PAL_PAINT(PAINT_LAVENDER, 2) : z > 0.3f ? PAL_PAINT(PAINT_VAPE_PURPLE, 2) : PAL_PAINT(PAINT_GRAPE, 1), 0);
    }
}
#endif

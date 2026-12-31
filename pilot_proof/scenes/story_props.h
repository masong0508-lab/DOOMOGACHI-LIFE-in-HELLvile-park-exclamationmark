/* story_props.h - the props that carry the pilot's story from scene to scene.
 * One drawing for each, so a thing that comes back is the same thing: the
 * Mayor's festival clipboard, the pink ticket (front and back), page one with
 * its wet ink. Small ones live in the world and hang on a paw; big ones fill
 * the frame for reading. Everything is a pure function of its arguments. */
#ifndef STORY_PROPS_H
#define STORY_PROPS_H
#include "tk.h"
#include "wd.h"
#include "rig.h"
#include "show.h"
#include <math.h>
#include <string.h>
#define SP_INK PAL_PAINT(PAINT_JET, 1)
#define SP_PI 3.14159265f

/* ---- draw into one box only: sp_save(), draw, sp_only(box) ---- */
static uint8_t sp_keep[TH][TW];
static inline void sp_save(void) { memcpy(sp_keep, tk_fb, sizeof sp_keep); }
static inline void sp_only(int x, int y, int w, int h) {
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++)
        if (i < x || i >= x + w || j < y || j >= y + h) tk_fb[j][i] = sp_keep[j][i];
}
static inline float sp_mix(float a, float b, float u) { return a + (b - a) * u; }
/* Something flat that turns: sp_save(), draw it in the box, then sp_turn(). What lay under the box comes back, and
 * the drawing with it, `u` (0..1) as wide about its middle, or (up = 1) as tall, hanging from its top edge */
static uint8_t sp_cut[TH][TW];
static inline void sp_turn(int x0, int y0, int w, int h, float u, int up) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) if (y0 + j >= 0 && y0 + j < TH && x0 + i >= 0 && x0 + i < TW) { sp_cut[y0 + j][x0 + i] = tk_fb[y0 + j][x0 + i]; }
    memcpy(tk_fb, sp_keep, sizeof sp_keep);
    int hh = up ? (int)(h * u + 0.5f) : h, hw = up ? w : (int)(w * u + 0.5f), xl = up ? x0 : x0 + (w - hw) / 2; if (hh < 1 || hw < 1) return;
    for (int j = 0; j < hh; j++) for (int i = 0; i < hw; i++) {
        int X = xl + i, Y = y0 + j, sx = x0 + i * w / hw, sy = y0 + j * h / hh;
        if (X >= 0 && X < TW && Y >= 0 && Y < TH && sx >= 0 && sx < TW && sy >= 0 && sy < TH) tk_fb[Y][X] = sp_cut[sy][sx];
    }
}
/* a small pop: 0 before, one step past the mark, then on it (n = frames since) */
static inline int sp_pop(float n) { return n < 1 ? 3 : n < 2 ? 1 : n < 3 ? -1 : 0; }

/* ------------------------------------------------ the Mayor's festival clipboard
 * lines = how many of the five are written; age = frames since the newest one was;
 * ticks = lines already ticked; tick 0..1 = the next tick being drawn. Times never change. */
static const char *const SP_CARD[5] = { "18:00 Welcome!", "19:00 Bake-Off!", "20:00 Bandstand!", "21:00 (we don't do that)", "22:00 Bedtime!" };
static inline void sp_tick(int x, int y, float u, uint8_t c) {           /* two strokes: down, then up and past */
    float a = wd_clamp01(u / 0.35f), b = wd_clamp01((u - 0.35f) / 0.65f);
    for (int k = 0; k < 2; k++) {
        if (a > 0) tk_line(x, y + k, x + (int)(4 * a), y + k + (int)(4 * a), c);
        if (b > 0) tk_line(x + 4, y + 4 + k, x + 4 + (int)(8 * b), y + 4 + k - (int)(12 * b), c);
    }
}
/* the bare board and its clip. desk = 1: lying on his desk; 0: held up, over whatever is in the frame already */
static inline void sp_board(int hop, int desk) {
    const uint8_t grain = PAL_PAINT(PAINT_CARAMEL, 0), board = PAL_PAINT(PAINT_CHOCOLATE, 2), edge = PAL_PAINT(PAINT_CHOCOLATE, 0);
    if (desk) {
        tk_clear(PAL_PAINT(PAINT_CARAMEL, 1));
        for (int i = 0; i < 9; i++) { uint32_t h = tk_hash(i * 13u + 5); int y = 6 + i * 18; tk_rect(0, y, TW, 1, grain); tk_rect((int)(h % 200), y + 7, 30 + (h >> 8) % 40, 1, grain); }
        tk_rect(26, 12 + hop, 192, 148, grain);                           /* its shadow on the desk */
    }
    tk_rect(22, 8 + hop, 192, 152, board); tk_frame(22, 8 + hop, 192, 160, edge); tk_rect(23, 9 + hop, 190, 1, PAL_PAINT(PAINT_CARAMEL, 1));
}
static inline void sp_board_clip(int hop) {
    tk_rect(96, 3 + hop, 44, 16, PAL_GRAY_L); tk_frame(96, 3 + hop, 44, 16, PAL_GRAY_D); tk_rect(98, 5 + hop, 40, 2, PAL_WHITE);
    tk_circle(118, 6 + hop, 5, PAL_GRAY_L); tk_ring(118, 6 + hop, 5, PAL_GRAY_D); tk_circle(118, 6 + hop, 2, PAL_PAINT(PAINT_CHOCOLATE, 2));
}
static inline void sp_card(int lines, float age, int ticks, float tick, int desk) {
    const uint8_t ink = PAL_PAINT(PAINT_NAVY, 1);
    int hop = tick > 0.35f && tick < 0.75f ? 1 : 0;                       /* the pen pushes the board */
    sp_board(hop, desk);
    tk_rect(31, 18 + hop, 176, 142, PAL_PAINT(PAINT_BONE, 1)); tk_rect(29, 16 + hop, 176, 144, PAL_UI_CREAM); tk_frame(29, 16 + hop, 176, 150, PAL_PAINT(PAINT_CHOCOLATE, 1));
    for (int i = 0; i < 5; i++) tk_rect(52, 47 + hop + i * 22, 144, 1, PAL_PAINT(PAINT_BONE, 1));
    sp_board_clip(hop);
    /* his own drawing of the sun, smiling, in the corner */
    { int x = 186, y = 34 + hop; for (int k = 0; k < 8; k++) { float a = k * SP_PI / 4; tk_line(x + (int)(7 * cosf(a)), y + (int)(7 * sinf(a)), x + (int)(10 * cosf(a)), y + (int)(10 * sinf(a)), PAL_PAINT(PAINT_HONEY, 1)); }
      tk_circle(x, y, 5, PAL_PAINT(PAINT_LEMON, 1)); tk_ring(x, y, 5, PAL_PAINT(PAINT_HONEY, 0)); tk_px(x - 2, y - 1, SP_INK); tk_px(x + 2, y - 1, SP_INK); tk_line(x - 1, y + 2, x + 1, y + 2, SP_INK); }
    for (int i = 0; i < 5 && i < lines; i++) tk_text(54, 37 + hop + i * 22 + (i == lines - 1 ? sp_pop(age) : 0), SP_CARD[i], ink, 1);
    for (int i = 0; i < ticks; i++) sp_tick(36, 40 + hop + i * 22, 1, PAL_PAINT(PAINT_CHERRY, 1));
    if (tick > 0) sp_tick(36, 40 + hop + ticks * 22, tick, PAL_PAINT(PAINT_CHERRY, 1));
}
static inline void sp_festival_card(int lines, float age, int ticks, float tick) { sp_card(lines, age, ticks, tick, 1); }
/* the same clipboard, small, in the world: its middle at (x, y), leaning a. up 0..1 = the schedule flips over the
 * clip (from the front to its blank back); pages = how many pages of the speech are clipped under it; grey = the
 * folded sheet behind the last page (SC25). ticks as above */
static inline void sp_clipboard(float x, float y, float s, float a, float up, int pages, int ticks) {
    const float c = cosf(a) * s, d = sinf(a) * s; const uint8_t line = PAL_PAINT(PAINT_NAVY, 2);
#define CB(u, v) x + (u) * c - (v) * d, y + (u) * d + (v) * c
    wd_quad(CB(-5.2f, -6.8f), CB(5.2f, -6.8f), CB(5.2f, 6.8f), CB(-5.2f, 6.8f), PAL_PAINT(PAINT_CHOCOLATE, 2), SP_INK);
    if (up > 0.02f && !pages) wd_quad(CB(-4.0f, -5.0f), CB(4.0f, -5.0f), CB(4.0f, 5.6f), CB(-4.0f, 5.6f), PAL_PAINT(PAINT_CARAMEL, 0), 0);      /* a paler place: something used to be here */
    for (int k = pages - 1; k >= 0; k--) {
        float o = 0.45f * k; wd_quad(CB(-4.1f + o, -5.4f), CB(4.1f + o, -5.4f), CB(4.1f + o, 5.4f + o), CB(-4.1f + o, 5.4f + o), PAL_UI_CREAM, PAL_PAINT(PAINT_SKY, 0));
        if (k == 0) for (int q = 0; q < 4; q++) wd_line(CB(-2.9f, -2.8f + q * 2.0f), CB(2.6f - (q * 3) % 4 * 0.6f, -2.8f + q * 2.0f), 0.01f, PAL_PAINT(PAINT_SKY, 1));
    }
    float h = cosf(up * SP_PI);                                          /* 1 = lying on the board, -1 = over the top */
    if (h > 0.04f) {
        wd_quad(CB(-4.3f, -5.6f), CB(4.3f, -5.6f), CB(4.3f + 0.5f * up, -5.6f + 11.4f * h), CB(-4.3f - 0.5f * up, -5.6f + 11.4f * h), PAL_UI_CREAM, PAL_PAINT(PAINT_CHOCOLATE, 1));
        for (int q = 0; q < 5; q++) { float v = -5.6f + (2.2f + q * 1.95f) * h; wd_line(CB(-2.2f, v), CB(3.0f - (q * 5) % 3 * 0.7f, v), 0.01f, line); if (q < ticks) wd_line(CB(-3.4f, v), CB(-2.7f, v - 0.7f), 0.3f, PAL_PAINT(PAINT_CHERRY, 1)); }
    }
    wd_quad(CB(-2.4f, -7.6f), CB(2.4f, -7.6f), CB(2.4f, -5.0f), CB(-2.4f, -5.0f), PAL_GRAY_L, SP_INK);
    if (h < -0.04f) { float v = -7.2f + 9.6f * h; wd_quad(CB(-4.3f, -7.2f), CB(4.3f, -7.2f), CB(4.6f, v), CB(-3.8f, v + 0.8f), PAL_UI_CREAM, PAL_PAINT(PAINT_CHOCOLATE, 1)); }      /* over the top: its blank back */
#undef CB
}

/* ------------------------------------------------ the pink ticket */
/* small, in the world: its middle at (x, y), lying at angle a. back = the plain side, written on */
static inline void sp_ticket(float x, float y, float s, float a, int back) {
    float c = cosf(a) * s, d = sinf(a) * s, w = 4.6f, h = 1.9f;
#define TP(u, v) x + (u) * c - (v) * d, y + (u) * d + (v) * c
    wd_quad(TP(-w, -h), TP(w, -h), TP(w, h), TP(-w, h), back ? PAL_RAMP(RAMP_PASTEL_PINK, 6) : PAL_PAINT(PAINT_BUBBLEGUM, 2), PAL_PAINT(PAINT_ROSE, 0));
    wd_line(TP(-w + 1.9f, -h + 0.3f), TP(-w + 1.9f, h - 0.3f), 0.01f, PAL_PAINT(PAINT_ROSE, 1));
    if (wd_z * s >= 1.8f) for (int k = 0; k < 2; k++) wd_line(TP(-1.7f, -0.7f + k * 1.4f), TP(3.4f - k * 1.2f, -0.7f + k * 1.4f), 0.01f, PAL_PAINT(PAINT_MAGENTA, 0));
#undef TP
}
/* a paw close to the lens, in screen pixels: its palm at (x, y), fingers along ang, the arm coming from (ax, ay).
 * spread 0 = fingers together .. 1 = fanned; thumb = -1 / +1 the side it is on, 0 = hidden */
static inline void sp_mitt_c(float x, float y, float ang, float ax, float ay, float s, float spread, int thumb, uint8_t fur, uint8_t sleeve) {
    float ox = wd_cx, oy = wd_cy, oz = wd_z;
    wd_cam(TW / 2.0f, TH / 2.0f, 1);
    float dx = ax - x, dy = ay - y, L = sqrtf(dx * dx + dy * dy) + 1e-3f, fa = atan2f(dy, dx); dx /= L; dy /= L;
    wd_line(x + dx * 17 * s, y + dy * 17 * s, ax, ay, 33 * s, SP_INK); wd_line(x + dx * 17 * s, y + dy * 17 * s, ax, ay, 31 * s, sleeve);
    wd_blob_ol(x + dx * 15 * s, y + dy * 15 * s, 6 * s, 17.5f * s, fa, wd_lt(sleeve), SP_INK, WB_OUT);
    if (thumb) { float a = ang + thumb * (1.15f + 0.25f * spread); wd_blob_ol(x + cosf(a) * 14 * s, y + sinf(a) * 14 * s, 9 * s, 5.8f * s, a, fur, SP_INK, WB_OUT); }
    for (int k = -1; k <= 1; k++) {
        float a = ang + k * (0.34f + 0.20f * spread), r = 14.5f * s;
        wd_blob_ol(x + cosf(a) * r, y + sinf(a) * r, 8.4f * s, 5.9f * s, a, fur, SP_INK, WB_OUT);
    }
    wd_blob_ol(x, y, 14 * s, 14 * s, 0, fur, SP_INK, WB_OUT | WB_SHADE);
    for (int k = -1; k <= 1; k++) { float a = ang + k * (0.34f + 0.20f * spread); wd_blob(x + cosf(a) * 11 * s, y + sinf(a) * 11 * s, 6.4f * s, 4.9f * s, a, fur, 0); }   /* the fingers grow out of the palm */
    wd_cam(ox, oy, oz);
}
static inline void sp_mitt(float x, float y, float ang, float ax, float ay, float s, float spread, int thumb) {      /* Sunny's */
    sp_mitt_c(x, y, ang, ax, ay, s, spread, thumb, PAL_PAINT(PAINT_BONE, 2), PAL_PAINT(PAINT_SKY, 1));
}
/* a beam of light over what is drawn already: from (xt, yt) down to xa..xb at y (world); every colour in it goes one shade up */
static inline void sp_beam(float xt, float yt, float wt, float xa, float xb, float y) {
    int j0 = (int)wd_sy(yt), j1 = (int)wd_sy(y); if (j1 <= j0) return;
    for (int j = j0 < 0 ? 0 : j0; j < j1 && j < TH; j++) {
        float u = (float)(j - j0) / (j1 - j0); int a = (int)wd_sx(sp_mix(xt - wt, xa, u)), b = (int)wd_sx(sp_mix(xt + wt, xb, u));
        for (int i = a < 0 ? 0 : a; i < b && i < TW; i++) tk_fb[j][i] = wd_lt(tk_fb[j][i]);
    }
}
/* a thumb over the edge of something held up to the lens (screen pixels) */
static inline void sp_big_thumb(float x, float y, float a, float s, float len) {
    float ox = wd_cx, oy = wd_cy, oz = wd_z; wd_cam(TW / 2.0f, TH / 2.0f, 1);
    wd_blob_ol(x, y, len * s, 7.5f * s, a, PAL_PAINT(PAINT_BONE, 2), SP_INK, WB_OUT | WB_SHADE);
    wd_cam(ox, oy, oz);
}
/* the ticket held up for reading, over whatever is already in the frame.
 * turn 0 = the front .. 1 = the back; cy = its middle; small 0..1 uncovers the small print */
static inline void sp_ticket_flat(int x0, int y0, int w, int h, int back) {
    const uint8_t pink = back ? PAL_RAMP(RAMP_PASTEL_PINK, 6) : PAL_PAINT(PAINT_BUBBLEGUM, 2), edge = PAL_PAINT(PAINT_ROSE, 0), mag = PAL_PAINT(PAINT_MAGENTA, 0), navy = PAL_PAINT(PAINT_NAVY, 1);
    tk_rect(x0, y0, w, h, pink); tk_frame(x0, y0, w, h, edge); tk_frame(x0 + 1, y0 + 1, w - 2, h - 2, edge);
    if (!back) {
        tk_frame(x0 + 5, y0 + 5, w - 10, h - 10, PAL_PAINT(PAINT_ROSE, 1));
        for (int j = y0 + 8; j < y0 + h - 8; j += 5) tk_rect(x0 + 32, j, 1, 3, edge);                      /* tear here */
        tk_heart(x0 + 18, y0 + h / 2 - 6, 2, PAL_PAINT(PAINT_CHERRY, 1));
        tk_text(x0 + 46, y0 + 14, "MIDSUMMER", mag, 2); tk_text(x0 + 46, y0 + 33, "GIGGLE", mag, 3);
        tk_text(x0 + 46, y0 + 66, "ADMIT ONE", navy, 2); tk_text(x0 + 46, y0 + 86, "(NEW)", navy, 1);
    } else {
        tk_text(x0 + 13, y0 + 8, "NEW?", mag, 2); tk_text(x0 + 67, y0 + 8, "You count", navy, 2);
        tk_text(x0 + 13, y0 + 26, "once you have", navy, 2); tk_text(x0 + 13, y0 + 44, "been welcomed.", navy, 2);
        tk_text(x0 + 13, y0 + 62, "See the Mayor.", mag, 2);
        tk_text(x0 + 14, y0 + 82, "(One speech, one neighbour.)", PAL_PAINT(PAINT_ROSE, 0), 1);
    }
}
static inline void sp_ticket_card(float turn, int cy, float small) {
    const int W = 196, H = 104; const int x0 = (TW - W) / 2, y0 = cy - H / 2;
    static uint8_t flat[104][196];
    float c = cosf(turn * SP_PI); int back = c < 0, hw = (int)(W * 0.5f * fabsf(c) + 0.5f);
    sp_save(); sp_ticket_flat(x0, 28, W, H, back);
    for (int j = 0; j < H; j++) memcpy(flat[j], &tk_fb[28 + j][x0], (size_t)W);
    memcpy(tk_fb, sp_keep, sizeof sp_keep);
    if (hw < 2) tk_rect(TW / 2 - 1, y0, 2, H, PAL_PAINT(PAINT_ROSE, 0));
    else for (int j = 0; j < H; j++) for (int i = -hw; i < hw; i++) {
        int sx = (int)((i + hw) * (float)W / (2 * hw)), y = y0 + j; if (sx >= W) sx = W - 1;
        if (y >= 0 && y < TH) tk_px(TW / 2 + i, y, flat[j][sx]);
    }
    float lx = TW / 2 - hw * 0.93f, rx = TW / 2 + hw * 0.93f, py = cy + H * 0.44f;
    sp_mitt(lx - 10, py + 10, -0.55f, lx - 44, TH + 30, 0.92f, 0, 0); sp_mitt(rx + 10, py + 10, -2.59f, rx + 44, TH + 30, 0.92f, 0, 0);
    /* the left thumb lies on the small print, then slides off it */
    float cover = back ? 1 - small : 0;
    sp_big_thumb(lx + 7 + 7 * cover, py + 3 - 6 * cover, -0.35f - 0.15f * cover, 0.9f, 13 + 11 * cover); sp_big_thumb(rx - 7, py + 3, 0.35f, 0.9f, 13);
}

/* ------------------------------------------------ a page of the speech, big enough to read
 * n = 1..3; its top-left corner at (x0, y0), w x h screen pixels (w from 100). ink 0 = the back: blank, two folds.
 * Handwriting, once: it has run down the page, and the only word left in the margin is the one he always says. */
static inline void sp_speech_page(int x0, int y0, int w, int h, int n, int ink) {
    const uint8_t navy = PAL_PAINT(PAINT_NAVY, 1); int big = w >= 150, hx = big ? x0 + 32 : x0 + (w - 84) / 2, lx = big ? x0 + 40 : x0 + 11; char sub[16] = "SPEECH, p.0"; sub[10] = (char)('0' + n);
    tk_rect(x0, y0, w, h, PAL_UI_CREAM); tk_frame(x0, y0, w, h, PAL_PAINT(PAINT_SKY, 0));
    if (!ink) { for (int k = 1; k < 3; k++) tk_rect(x0 + 2, y0 + k * h / 3, w - 4, 1, PAL_PAINT(PAINT_BONE, 1)); return; }
    if (big) for (int k = 0; k < 7; k++) tk_ellipse(x0 + 30 + (k * 53) % 140, y0 + 41 + (k * 31) % 104, 13 + k % 4 * 3, 7 + k % 3 * 2, PAL_RAMP(RAMP_PEACH, 7));
    tk_text(hx, y0 + 7, "WELCOME", navy, 2); tk_text(hx, y0 + 25, sub, navy, 1);
    for (int i = 0; i < 8 && 41 + i * 14 < h - 7; i++) {
        int y = y0 + 41 + i * 14, m = 34 + (i * 23) % 9;
        for (int k = 0; k < m; k++) {
            uint32_t q = tk_hash(k * 7u + i * 131u + (n - 1) * 977u); int x = lx + k * 3; if (q % 6 == 0 || x > x0 + w - 11) continue;
            int len = 2 + (q >> 3) % 4 + ((q >> 9) % 5 == 0 ? 5 : 0); tk_rect(x, y + (q >> 6) % 3, 2, len, PAL_PAINT(PAINT_SKY, (q >> 7) & 1));
        }
        if (big) tk_text(x0 + 8, y, "Hee.", navy, 1);
    }
}

/* ------------------------------------------------ page one, wet
 * One sheet that bends. Held near its bottom edge at (x, y). a = lean, flop = how far the wet top
 * hangs over (radians), t = seconds, for the drips; ground = how far below the paw the drops land
 * (0 = no drops). face 0 = the front, every line run; 1 = the back, blank. wide = 1, less while it turns. */
enum { SP_BEND = 6 };
typedef struct SpSheet { float x[SP_BEND + 1], y[SP_BEND + 1], ux[SP_BEND + 1], uy[SP_BEND + 1], at[SP_BEND + 1]; } SpSheet;
/* a point on the sheet: v = how far up from the bottom edge, u = across from the middle */
static inline void sp_on(const SpSheet *q, float v, float u, float *ox, float *oy) {
    int i = 0; while (i < SP_BEND - 1 && v > q->at[i + 1]) i++;
    float k = (v - q->at[i]) / (q->at[i + 1] - q->at[i]);
    *ox = sp_mix(q->x[i], q->x[i + 1], k) + u * sp_mix(q->ux[i], q->ux[i + 1], k); *oy = sp_mix(q->y[i], q->y[i + 1], k) + u * sp_mix(q->uy[i], q->uy[i + 1], k);
}
static inline void sp_on_line(const SpSheet *q, float v0, float u0, float v1, float u1, float w, uint8_t c) {
    float x0, y0, x1, y1; sp_on(q, v0, u0, &x0, &y0); sp_on(q, v1, u1, &x1, &y1); wd_line(x0, y0, x1, y1, w, c);
}
static inline void sp_page(float x, float y, float s, float a, float flop, float t, float ground, int face, float wide) {
    const uint8_t paper = PAL_UI_CREAM, edge = PAL_PAINT(PAINT_SKY, 0), run = PAL_PAINT(PAINT_SKY, 1); const float W = 4.1f * wide;
    static const float LEN[SP_BEND] = { 5.0f, 1.3f, 1.3f, 1.3f, 1.3f, 1.3f };
    SpSheet q; q.x[0] = x - 1.2f * s * sinf(a); q.y[0] = y + 1.2f * s * cosf(a); q.ux[0] = s * cosf(a); q.uy[0] = s * sinf(a); q.at[0] = 0;
    for (int i = 0; i < SP_BEND; i++) {
        float d = a + flop * 0.75f * i / (SP_BEND - 1), e = a + flop * 0.75f * (i + 0.5f) / (SP_BEND - 1);
        q.x[i + 1] = q.x[i] + LEN[i] * s * sinf(d); q.y[i + 1] = q.y[i] - LEN[i] * s * cosf(d); q.ux[i + 1] = s * cosf(e); q.uy[i + 1] = s * sinf(e); q.at[i + 1] = q.at[i] + LEN[i];
    }
#define SX(i, u) q.x[i] + (u) * q.ux[i], q.y[i] + (u) * q.uy[i]
    /* the corner it leans to has gone soft and hangs over (cut = how much of the top edge it takes) */
    const float cut = wide > 0.6f ? 2.5f * wd_clamp01(flop * 3) : 0; const int T = SP_BEND, B = SP_BEND - 1;
    for (int i = 0; i < B; i++) wd_quad(SX(i, -W), SX(i, W), SX(i + 1, W), SX(i + 1, -W), paper, 0);
    wd_quad(SX(B, -W), SX(B, W), SX(T, W - cut), SX(T, -W), paper, 0);
    for (int i = 0; i < SP_BEND; i++) { wd_line(SX(i, -W), SX(i + 1, -W), 0.01f, edge); if (i < B) wd_line(SX(i, W), SX(i + 1, W), 0.01f, edge); }
    wd_line(SX(0, -W), SX(0, W), 0.01f, edge); wd_line(SX(T, -W), SX(T, W - cut), 0.01f, edge); wd_line(SX(B, W), SX(T, W - cut), 0.01f, edge);
    if (cut > 0.8f && wd_z * s >= 1.3f) { wd_tri(SX(T, W - cut), SX(B, W), SX(B - 1, W - cut * 1.05f), PAL_PAINT(PAINT_BONE, 1)); wd_line(SX(T, W - cut), SX(B - 1, W - cut * 1.05f), 0.01f, edge); wd_line(SX(B, W), SX(B - 1, W - cut * 1.05f), 0.01f, edge); }
#undef SX
    if (wd_z * s >= 1.3f && !face && wide > 0.3f) {
        sp_on_line(&q, 9.9f, -2.9f * wide, 9.9f, 0.9f * wide, 0.55f * s, PAL_PAINT(PAINT_NAVY, 1));                          /* the title */
        for (int k = 0; k < 4; k++) {
            float v = 7.9f - k * 1.75f, r = (k ? 1.7f + 0.7f * ((k * 7) % 3) : 0.8f) * wide;
            sp_on_line(&q, v, -2.9f * wide, v, r, 0.01f, run);
            sp_on_line(&q, v, (-2.2f + k * 1.2f) * wide, v - 1.1f, (-2.2f + k * 1.2f) * wide, 0.01f, PAL_PAINT(PAINT_SKY, 2));      /* it ran */
        }
    }
    const float c = cosf(a) * s;
    if (ground > 0) for (int k = 0; k < 2; k++) {
        float u = fmodf(fmaxf(t, 0) * 0.92f + k * 0.55f, 1.0f), px = x + (k ? 3.3f : -3.6f) * c, py = y + 1.1f * s;
        if (u < 0.42f) wd_blob(px, py + 0.35f * s * u / 0.42f, 0.42f * s, 0.62f * s * (0.5f + u), 0, run, 0);             /* it gathers */
        else if (u < 0.72f) { float v = (u - 0.42f) / 0.30f; wd_blob(px, py + (ground - 1.1f * s) * v * v, 0.42f * s, 0.75f * s, 0, run, 0); }
        else { float v = (u - 0.72f) / 0.28f; if (v < 0.75f) for (int q = -1; q <= 1; q += 2) wd_blob(px + q * (0.5f + 1.7f * v) * s, y + ground - 1.1f * v * (1 - v) * 4 * s, 0.32f * s, 0.32f * s, 0, run, 0); }
    }
}
static inline void sp_page_one(float x, float y, float s, float a, float flop, float t, float ground) { sp_page(x, y, s, a, flop, t, ground, 0, 1); }
#endif

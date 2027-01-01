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

/* ------------------------------------------------ letters three pixels wide, for things that are read from a distance:
 * the tin, the name cards. Only the letters that are needed. (x, y) = the top left corner, screen pixels */
static inline int sp_tiny_w(const char *s) { return (int)strlen(s) * 4 - 1; }
static inline void sp_tiny(int x, int y, const char *s, uint8_t c) {
    static const char L[] = "NASRECIP'LOTYKU.FVMGDHWBX89";
    static const uint16_t G[] = { 066555, 025755, 034216, 065655, 074647, 034443, 072227, 065644, 022000, 044447, 075557, 072222, 055222, 056465, 055557, 000002, 074644, 055552, 057755, 034553, 065556, 055755, 055775, 065656, 055255, 075757, 075717 };      /* five rows of three, octal */
    for (; *s; s++, x += 4) { const char *q = strchr(L, *s); if (!q || !*q) continue; uint16_t g = G[q - L]; for (int r = 0; r < 5; r++) for (int k = 0; k < 3; k++) if (g >> ((4 - r) * 3 + 2 - k) & 1) tk_px(x + k, y + r, c); }
}
/* ------------------------------------------------ NANA'S RECIPES
 * The big square tin. (x, y) = the middle of its foot; 17 wide, 10 high, and a deep lid. On the lid it says MINGLE, and
 * a pie is stuck over most of it: only the M and the E show. Lift the lid by giving it a smaller y. */
#define SP_TIN_H 10.0f
#define SP_LID_H 4.6f
static inline void sp_big_letter(char k, float x, float y, float w, float h, float t, uint8_t c) {      /* M and E, drawn: they lean and grow with the tin */
    if (k == 'M') { wd_line(x, y, x, y + h, t, c); wd_line(x + w, y, x + w, y + h, t, c); wd_line(x, y, x + w * 0.5f, y + h * 0.62f, t, c); wd_line(x + w * 0.5f, y + h * 0.62f, x + w, y, t, c); }
    else { wd_line(x, y, x, y + h, t, c); for (int i = 0; i < 3; i++) wd_line(x, y + h * i * 0.5f, x + w * (i == 1 ? 0.8f : 1), y + h * i * 0.5f, t, c); }
}
static inline void sp_tin_lid(float x, float y, float s) {
    const uint8_t c = PAL_PAINT(PAINT_SKY, 2), mag = PAL_PAINT(PAINT_MAGENTA, 0); float w = 9.0f * s, h = SP_LID_H * s, b = 1.6f * s, cy = y - h * 0.5f;
    wd_quad(x - w + b, y - h - b, x + w - b, y - h - b, x + w, y - h, x - w, y - h, PAL_PAINT(PAINT_CYAN, 2), SP_INK); wd_rect(x - w, y - h, 2 * w, h, c, SP_INK);
    wd_line(x - w + 0.6f * s, y - h + 0.7f * s, x + w - 0.6f * s, y - h + 0.7f * s, 0.5f * s, PAL_WHITE); wd_rect(x - w + 0.2f * s, y - 0.8f * s, 2 * w - 0.4f * s, 0.7f * s, PAL_PAINT(PAINT_SKY, 1), 0);
    sp_big_letter('M', x - 7.7f * s, cy - 1.15f * s, 2.3f * s, 2.5f * s, 0.62f * s, mag); sp_big_letter('E', x + 5.7f * s, cy - 1.15f * s, 1.9f * s, 2.5f * s, 0.62f * s, mag);
    wd_blob_ol(x, cy + 0.2f * s, 4.8f * s, 2.75f * s, 0, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 0), WB_OUT);                                   /* the sticker, a little too big for it */
    wd_quad(x - 2.9f * s, cy + 0.5f * s, x + 2.9f * s, cy + 0.5f * s, x + 2.0f * s, cy + 2.0f * s, x - 2.0f * s, cy + 2.0f * s, PAL_PAINT(PAINT_ROSE, 1), 0);      /* its dish, its lid, its crimp, two cuts */
    wd_blob(x, cy + 0.3f * s, 2.9f * s, 1.75f * s, 0, PAL_PAINT(PAINT_CARAMEL, 2), 0); wd_quad(x - 2.9f * s, cy + 0.6f * s, x + 2.9f * s, cy + 0.6f * s, x + 2.0f * s, cy + 2.1f * s, x - 2.0f * s, cy + 2.1f * s, PAL_PAINT(PAINT_ROSE, 1), 0);
    for (int k = -2; k <= 2; k++) wd_blob(x + k * 1.4f * s, cy + 0.6f * s, 0.85f * s, 0.6f * s, 0, PAL_PAINT(PAINT_CARAMEL, 0), 0);
    for (int k = -1; k <= 1; k++) wd_line(x + k * 1.1f * s, cy - 1.0f * s + (k ? 0.25f : 0) * s, x + k * 0.8f * s, cy - 0.3f * s, 0.35f * s, PAL_PAINT(PAINT_CHERRY, 1));
}
static inline void sp_tin_back(float x, float y, float s) {              /* open: the dark inside. Draw what stands in it, then the front */
    float w = 8.5f * s, h = SP_TIN_H * s, b = 1.6f * s; wd_quad(x - w + b, y - h - b, x + w - b, y - h - b, x + w, y - h, x - w, y - h, PAL_PAINT(PAINT_NAVY, 1), SP_INK);
}
static inline void sp_tin_front(float x, float y, float s) {
    const uint8_t c = PAL_PAINT(PAINT_SKY, 1), navy = PAL_PAINT(PAINT_NAVY, 1); float w = 8.5f * s, h = SP_TIN_H * s;
    wd_rect(x - w, y - h, 2 * w, h, c, SP_INK); wd_rect(x - w + 0.5f * s, y - h + 0.5f * s, 1.0f * s, h - 1.0f * s, PAL_PAINT(PAINT_SKY, 2), 0); wd_rect(x + w - 1.6f * s, y - h + 0.5f * s, 1.2f * s, h - 1.0f * s, PAL_PAINT(PAINT_SKY, 0), 0); wd_line(x - w + 0.4f * s, y - 0.7f * s, x + w - 0.4f * s, y - 0.7f * s, 0.6f * s, PAL_PAINT(PAINT_SKY, 0));
    wd_rect(x - 6.9f * s, y - 8.6f * s, 13.8f * s, 7.0f * s, PAL_UI_CREAM, PAL_PAINT(PAINT_ROSE, 0));
    int px = (int)(13.4f * s * wd_z / 42);                                /* RECIPES is 42 pixels wide */
    if (px >= 1) { int cx = (int)(wd_sx(x) + 0.5f), top = (int)(wd_sy(y - 5.1f * s) - 8.5f * px); tk_text(cx - 18 * px, top, "NANA'S", navy, px); tk_text(cx - 21 * px, top + 9 * px, "RECIPES", navy, px); }
    else if (13.4f * s * wd_z >= 27) { int cx = (int)(wd_sx(x) + 0.5f), cy = (int)(wd_sy(y - 5.1f * s) + 0.5f); sp_tiny(cx - 11, cy - 6, "NANA'S", navy); sp_tiny(cx - 13, cy + 1, "RECIPES", navy); }
    else for (int r = 0; r < 2; r++) for (int k = 0; k < 6 + r; k++) wd_rect(x + (-5.4f + r * -0.5f + k * 1.75f) * s, y - (7.4f - r * 3.0f) * s, 1.15f * s, 1.7f * s, PAL_PAINT(PAINT_NAVY, 2), 0);
}
static inline void sp_tin(float x, float y, float s) { sp_tin_front(x, y, s); sp_tin_lid(x, y - SP_TIN_H * s + 0.6f * s, s); }
/* ------------------------------------------------ the house key: small, pink and perfectly ordinary
 * (x, y) = the middle of its bow, a = where the shaft points. horns = only in the x-ray, and once in a shadow */
static inline void sp_key(float x, float y, float s, float a, int horns, uint8_t c, uint8_t ink) {
    float d = cosf(a) * s, e = sinf(a) * s;
#define KY(u, v) x + (u) * d - (v) * e, y + (u) * e + (v) * d
    for (int q = 0; q < 2; q++) {
        uint8_t k = q ? c : ink; float g = q ? 0 : 0.7f * s;
        if (horns) for (int i = -1; i <= 1; i += 2) wd_quad(KY(-1.3f - (q ? 0 : 0.3f), i * 0.7f - (q ? 0 : 0.35f)), KY(-1.3f - (q ? 0 : 0.3f), i * 1.9f + (q ? 0 : 0.35f)), KY(-3.6f - (q ? 0 : 0.6f), i * 2.3f + (q ? 0 : 0.35f)), KY(-3.6f - (q ? 0 : 0.6f), i * 2.2f - (q ? 0 : 0.35f)), k, 0);
        wd_line(KY(1.8f, 0), KY(7.2f, 0), 1.05f * s + g, k); wd_line(KY(4.9f, 0), KY(4.9f, 1.9f), 0.95f * s + g, k); wd_line(KY(6.9f, 0), KY(6.9f, 2.2f), 0.95f * s + g, k);
        for (int i = 0; i < 12; i++) { float b = i * SP_PI / 6, b1 = b + SP_PI / 6; wd_line(KY(1.75f * cosf(b), 1.75f * sinf(b)), KY(1.75f * cosf(b1), 1.75f * sinf(b1)), 1.05f * s + g, k); }
    }
#undef KY
}
/* ------------------------------------------------ the basket from the bakery window
 * (x, y) = the middle of its foot; 17 wide, 16 high with its handle. The egg in its tea towel, the little lamp, the tag.
 * rock = the egg leans in its towel, radians; tuck 0..1 = the towel is drawn up round it; tag 0 none, 1 small, 2 near enough to read */
static inline void sp_basket(float x, float y, float s, float t, float rock, float tuck, int tag) {
    const uint8_t c = PAL_PAINT(PAINT_CARAMEL, 1), d = PAL_PAINT(PAINT_CARAMEL, 0), l = PAL_PAINT(PAINT_CARAMEL, 2), rose = PAL_PAINT(PAINT_ROSE, 2);
    float rim = y - 5.2f * s, lx = x - 5.3f * s, ly = rim - 4.3f * s, glow = 3.3f + 0.2f * sinf(t * 3.1f);
    wd_blob(lx, ly, glow * s, glow * s, 0, PAL_RAMP(RAMP_CANDY, 6), 0);
    for (int q = 0; q < 2; q++) for (int k = 0; k < 12; k++) { float a0 = SP_PI * (1 + k / 12.0f), a1 = SP_PI * (1 + (k + 1) / 12.0f); wd_line(x + cosf(a0) * 7.7f * s, rim + sinf(a0) * 10.6f * s, x + cosf(a1) * 7.7f * s, rim + sinf(a1) * 10.6f * s, (q ? 0.9f : 1.6f) * s, q ? c : SP_INK); }
    wd_line(lx, rim, lx, ly, 0.8f * s, PAL_PAINT(PAINT_HONEY, 1)); wd_blob_ol(lx, ly + 0.2f * s, 1.7f * s, 1.6f * s, 0, PAL_RAMP(RAMP_CANDY, 7), PAL_PAINT(PAINT_ROSE, 0), WB_OUT);      /* the lamp */
    wd_quad(lx - 2.5f * s, ly - 0.4f * s, lx + 2.5f * s, ly - 0.4f * s, lx + 1.4f * s, ly - 2.7f * s, lx - 1.4f * s, ly - 2.7f * s, PAL_PAINT(PAINT_MINT, 1), SP_INK);
    { float a = sinf(rock), b = cosf(rock), ex = x + 1.2f * s + a * 3.4f * s, ey = rim + 0.4f * s - b * 3.4f * s;       /* the egg leans about its foot */
      wd_blob_ol(ex, ey, 4.0f * s, 5.2f * s, rock, PAL_PAINT(PAINT_BONE, 2), SP_INK, WB_OUT | WB_SHADE);
      wd_blob(ex + (1.4f * b + 2.6f * a) * s, ey + (1.4f * a - 2.6f * b) * s, 0.9f * s, 1.1f * s, 0, PAL_PAINT(PAINT_MINT, 2), 0); wd_blob(ex + (-1.7f * b + 0.8f * a) * s, ey + (-1.7f * a - 0.8f * b) * s, 0.8f * s, 1.0f * s, 0, rose, 0); wd_blob(ex + (-0.6f * b + 3.4f * a) * s, ey + (-0.6f * a - 3.4f * b) * s, 0.5f * s, 0.6f * s, 0, rose, 0); }
    /* the towel: striped, all round the egg, higher when it is tucked in, one corner over the rim */
    { float h = 2.2f + 2.9f * tuck, in = 1.1f * tuck; const float px[6] = { -6.6f, -4.0f, -1.2f, 1.9f, 4.8f, 7.6f }, up[6] = { 0.62f, 1.0f, 0.70f, 0.74f, 1.0f, 0.66f };
      for (int q = 0; q < 2; q++) for (int k = 0; k < 5; k++) {
          float m = 0.5f, ax = x + (px[k] + (px[k] < 1.2f ? in : -in) * m) * s, bx = x + (px[k + 1] + (px[k + 1] < 1.2f ? in : -in) * m) * s, ay = rim - h * up[k] * s, by = rim - h * up[k + 1] * s, o = q ? 0 : 0.45f * s;
          if (!q) { wd_line(ax, ay, bx, by, 2 * o, SP_INK); wd_line(ax, ay, ax, rim, 2 * o, SP_INK); if (k == 4) wd_line(bx, by, bx, rim, 2 * o, SP_INK); }
          else { wd_quad(ax, ay, bx, by, bx, rim + 0.4f * s, ax, rim + 0.4f * s, k & 1 ? PAL_GRAY_L : PAL_WHITE, 0); float u = (ax + bx) * 0.5f, v = (ay + by) * 0.5f; wd_quad(u - 0.45f * s, v, u + 0.45f * s, v, u + 0.45f * s, rim + 0.4f * s, u - 0.45f * s, rim + 0.4f * s, rose, 0); }
      } }
    wd_quad(x - 8.2f * s, rim, x + 8.2f * s, rim, x + 6.4f * s, y, x - 6.4f * s, y, c, SP_INK);
    for (int k = -4; k <= 4; k++) wd_line(x + k * 1.75f * s, rim + 0.9f * s, x + k * 1.42f * s, y - 0.3f * s, 0.4f * s, d);
    wd_line(x - 7.2f * s, rim + 3.0f * s, x + 7.2f * s, rim + 3.0f * s, 0.4f * s, d);
    wd_rect(x - 9.1f * s, rim - 0.7f * s, 18.2f * s, 1.6f * s, l, SP_INK); wd_line(x - 8.6f * s, rim + 0.6f * s, x + 8.6f * s, rim + 0.6f * s, 0.01f, d);
    wd_tri(x - 6.4f * s, rim - 1.0f * s, x - 1.0f * s, rim - 1.0f * s, x - 4.6f * s, rim + 3.7f * s, SP_INK); wd_tri(x - 5.7f * s, rim - 0.9f * s, x - 1.7f * s, rim - 0.9f * s, x - 4.4f * s, rim + 2.8f * s, PAL_WHITE); wd_line(x - 4.6f * s, rim - 0.6f * s, x - 4.3f * s, rim + 1.6f * s, 0.6f * s, rose);      /* its corner */
    if (tag == 1) { float gx = x + 6.6f * s, gy = rim + 1.0f * s; wd_line(gx, rim - 0.4f * s, gx, gy, 0.01f, SP_INK); wd_rect(gx - 2.4f * s, gy, 5.6f * s, 3.4f * s, PAL_PAINT(PAINT_BONE, 2), SP_INK); for (int k = 0; k < 2; k++) wd_line(gx - 1.5f * s, gy + (1.1f + k * 1.2f) * s, gx + (2.2f - k) * s, gy + (1.1f + k * 1.2f) * s, 0.01f, PAL_PAINT(PAINT_NAVY, 1)); }
    if (tag == 2) {                                                                                                        /* turning a little on its string */
        int w = 86, h = 26, x0 = (int)wd_sx(x + 1.9f * s) + (int)lroundf(1.5f * sinf(t * 1.9f)), y0 = (int)wd_sy(rim + 1.3f * s); tk_line((int)wd_sx(x + 5.6f * s), (int)wd_sy(rim - 0.6f * s), x0 + w / 2, y0 + 3, SP_INK);
        tk_rect(x0, y0, w, h, PAL_PAINT(PAINT_BONE, 2)); tk_frame(x0, y0, w, h, SP_INK); tk_px(x0, y0, c); tk_px(x0 + w - 1, y0, c); tk_circle(x0 + w / 2, y0 + 3, 1, SP_INK);
        tk_text(x0 + 4, y0 + 7, "for whoever's", PAL_PAINT(PAINT_NAVY, 1), 1); tk_text(x0 + w - 6 - tk_text_w("next.", 1), y0 + 16, "next.", PAL_PAINT(PAINT_NAVY, 1), 1);
    }
}
/* the suitcase standing on the ground, its bottom edge at (x, y); the ticket is under the handle */
static inline void sp_ticket(float x, float y, float s, float a, int back);
static inline void sp_case_on(float x, float y, float s, float a) {
    float c = cosf(a) * s, d = sinf(a) * s;
#define CS(u, v) x + (u) * c - (v) * d, y + (u) * d + (v) * c
    wd_quad(CS(-4.8f, -7), CS(4.8f, -7), CS(4.8f, 0), CS(-4.8f, 0), PAL_PAINT(PAINT_CARAMEL, 1), SP_INK); wd_line(CS(-4.7f, -4.8f), CS(4.7f, -4.8f), 0.35f * s, PAL_PAINT(PAINT_CARAMEL, 0));
    wd_blob(CS(2.1f, -2.5f), 1.25f * s, 1.2f * s, 0, PAL_PAINT(PAINT_ROSE, 2), 0); wd_line(CS(-2, -8), CS(2, -8), 0.7f * s, PAL_PAINT(PAINT_CHOCOLATE, 1)); wd_line(CS(-2, -8), CS(-2, -7), 0.7f * s, PAL_PAINT(PAINT_CHOCOLATE, 1)); wd_line(CS(2, -8), CS(2, -7), 0.7f * s, PAL_PAINT(PAINT_CHOCOLATE, 1));
    { float tx = x + 3.4f * c + 6.6f * d, ty = y + 3.4f * d - 6.6f * c; sp_ticket(tx, ty, 0.68f * s, a + 0.12f, 1); }
#undef CS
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
/* ------------------------------------------------ the one sparkler (SC23; SC54 to SC56)
 * (x, y) = where a paw holds it, a = where its tip points, about 11 long at s = 1. In its paper wrapper: a wire handle,
 * a long slim paper with a burst printed on it, a twist at the end. Bare: a wire with a grey tip. Lit: sparks. t in seconds */
enum { SPK_WRAPPED, SPK_BARE, SPK_LIT, SPK_OUT };
static inline void sp_sparkler(float x, float y, float s, float a, int state, float t) {
    const float c = cosf(a) * s, d = sinf(a) * s; const uint8_t ink = SP_INK, red = PAL_PAINT(PAINT_CHERRY, 1);
#define SPX(u, v) (x + (u) * c - (v) * d)
#define SPY(u, v) (y + (u) * d + (v) * c)
#define SPK(u, v) SPX(u, v), SPY(u, v)
    wd_line(SPK(-3.6f, 0), SPK(2.5f, 0), 1.15f * s, ink); wd_line(SPK(-3.4f, 0), SPK(2.5f, 0), 0.5f * s, PAL_GRAY_L);
    if (state == SPK_WRAPPED) {
        wd_tri(SPK(9.0f, 0), SPK(11.4f, -1.7f), SPK(11.6f, 0.3f), ink); wd_tri(SPK(9.0f, 0), SPK(11.6f, -0.3f), SPK(11.2f, 1.7f), ink);      /* the twist at the end */
        wd_tri(SPK(9.3f, 0), SPK(11.0f, -1.1f), SPK(11.1f, 0), PAL_UI_CREAM); wd_tri(SPK(9.3f, 0), SPK(11.1f, 0), SPK(10.9f, 1.1f), PAL_PAINT(PAINT_BONE, 1));
        wd_quad(SPK(1.4f, -1.15f), SPK(9.6f, -1.15f), SPK(9.6f, 1.15f), SPK(1.4f, 1.15f), PAL_UI_CREAM, ink);
        for (int k = 0; k < 2; k++) wd_quad(SPK(k ? 8.4f : 1.9f, -0.9f), SPK(k ? 9.2f : 2.7f, -0.9f), SPK(k ? 9.2f : 2.7f, 0.9f), SPK(k ? 8.4f : 1.9f, 0.9f), PAL_PAINT(PAINT_ROSE, 1), 0);
        if (wd_z * s > 3.6f) {                                           /* the picture on it: a star, and its sparks */
            for (int k = 0; k < 5; k++) { float b = k * SP_PI * 0.4f, q = 0.55f, r = 1.15f; wd_tri(SPK(5.5f + r * cosf(b), r * sinf(b)), SPK(5.5f + q * cosf(b + 1.0f), q * sinf(b + 1.0f)), SPK(5.5f + q * cosf(b - 1.0f), q * sinf(b - 1.0f)), red); } wd_blob(SPK(5.5f, 0), 0.5f * s, 0.5f * s, 0, red, 0);
            for (int k = -1; k <= 1; k += 2) wd_blob(SPK(5.5f + k * 2.0f, k * 0.35f), 0.22f * s, 0.22f * s, 0, PAL_PAINT(PAINT_HONEY, 1), 0);
        } else wd_line(SPK(4.6f, 0), SPK(6.6f, 0), 0.9f * s, red);
    } else {
        wd_line(SPK(2.2f, 0), SPK(9.4f, 0), 1.7f * s, ink); wd_line(SPK(2.4f, 0), SPK(9.2f, 0), 0.9f * s, state == SPK_OUT ? PAL_GRAY_D : PAL_GRAY);
        if (state == SPK_LIT) {
            float hx = SPX(9.4f, 0), hy = SPY(9.4f, 0); int fr = (int)(t * 15);
            for (int k = 0; k < 10; k++) { uint32_t h = tk_hash((uint32_t)(fr * 31 + k * 7 + 3)); float b = k * SP_PI / 5 + (h % 60) * 0.01f, r = (1.6f + (h >> 8) % 30 * 0.1f) * s; wd_line(hx + cosf(b) * 0.8f * s, hy + sinf(b) * 0.8f * s, hx + cosf(b) * r, hy + sinf(b) * r, 0.3f * s, k & 1 ? PAL_PAINT(PAINT_LEMON, 2) : PAL_UI_GOLD); if ((h >> 4) % 3 == 0) wd_blob(hx + cosf(b) * (r + 1.0f * s), hy + sinf(b) * (r + 1.0f * s), 0.35f * s, 0.35f * s, 0, PAL_WHITE, 0); }
            wd_blob(hx, hy, 1.0f * s, 1.0f * s, 0, PAL_WHITE, 0);
        }
    }
#undef SPX
#undef SPY
#undef SPK
}
/* ------------------------------------------------ MR. FLOPS, when he has to act (the rig draws him when he is only held)
 * (x, y) = the middle of his body, s = world units per design unit (Pip's), a = how he leans. good 1 = the good ear
 * stands .. 0 = it has flopped; sway = both ears drag. up: -1 his arms hang; 0 = he dangles by his screen-right arm ..
 * 1 = that arm salutes. sp_flops_grip gives the place where somebody holds that arm. near = a close-up: the sewn smile */
static inline void sp_flops_grip(float s, float a, float up, float *gx, float *gy) { float c = cosf(a) * s, d = sinf(a) * s, u = sp_mix(3.1f, 4.4f, up), v = sp_mix(-6.7f, -2.7f, up); *gx = u * c - v * d; *gy = u * d + v * c; }
static inline void sp_flops(float x, float y, float s, float a, float good, float sway, float up, int near) {
    const float c = cosf(a) * s, d = sinf(a) * s; const uint8_t p = PAL_PAINT(PAINT_ROSE, 2), q = PAL_PAINT(PAINT_ROSE, 1), ink = SP_INK;
#define FL(u, v) x + (u) * c - (v) * d, y + (u) * d + (v) * c
    float gx[3], gy[3], fx[3], fy[3];                                    /* the two ears, from the root */
    { float a1 = sp_mix(-2.05f, -1.70f, good) + 0.30f * sway, a2 = sp_mix(-4.05f, -1.75f, good) + 0.55f * sway; gx[0] = -1.0f; gy[0] = -5.6f; gx[1] = gx[0] + 2.6f * cosf(a1); gy[1] = gy[0] + 2.6f * sinf(a1); gx[2] = gx[1] + 2.7f * cosf(a2); gy[2] = gy[1] + 2.7f * sinf(a2); }
    fx[0] = 1.0f; fy[0] = -5.6f; fx[1] = 2.7f + 0.4f * sway; fy[1] = -6.6f; fx[2] = 4.6f + 0.8f * sway; fy[2] = -4.4f - 0.5f * sway;
    for (int o = 1; o >= 0; o--) for (int e = 0; e < 2; e++) { const float *u = e ? fx : gx, *v = e ? fy : gy; for (int k = 0; k < 2; k++) wd_line(FL(u[k], v[k]), FL(u[k + 1], v[k + 1]), (o ? 2.7f : 1.8f) * s, o ? ink : p); wd_blob(FL(u[1], v[1]), (o ? 1.35f : 0.9f) * s, (o ? 1.35f : 0.9f) * s, 0, o ? ink : p, 0); }
    for (int e = -1; e <= 1; e += 2) wd_blob_ol(FL(e * 1.5f, 3.2f), 1.3f * s, 1.1f * s, a, p, ink, WB_OUT);
    for (int e = -1; e <= 1; e += 2) { if (e > 0 && up >= 0) continue; for (int o = 1; o >= 0; o--) { wd_line(FL(e * 2.1f, -1.3f), FL(e * 3.3f, 1.5f), (o ? 2.5f : 1.6f) * s, o ? ink : p); wd_blob(FL(e * 3.3f, 1.5f), (o ? 1.4f : 0.95f) * s, (o ? 1.4f : 0.95f) * s, 0, o ? ink : p, 0); } }
    wd_blob_ol(FL(0, 0), 3.0f * s, 3.4f * s, a, q, ink, WB_OUT); wd_blob(FL(-0.35f, -0.3f), 2.55f * s, 3.0f * s, a, p, 0);
    wd_quad(FL(-1.7f, -0.6f), FL(0.1f, -0.7f), FL(0.2f, 1.0f), FL(-1.6f, 1.1f), PAL_PAINT(PAINT_SKY, 2), PAL_PAINT(PAINT_SKY, 0));
    wd_blob_ol(FL(0, -4), 2.7f * s, 2.45f * s, a, q, ink, WB_OUT); wd_blob(FL(-0.3f, -4.2f), 2.35f * s, 2.15f * s, a, p, 0);
    wd_blob(FL(0, -3.2f), (near ? 1.5f : 1.15f) * s, (near ? 1.0f : 0.85f) * s, a, PAL_WHITE, 0);
    for (int e = -1; e <= 1; e += 2) { wd_blob(FL(e * 1.05f, -4.55f), 0.45f * s, 0.55f * s, 0, ink, 0); if (near) { wd_blob(FL(e * 1.05f - 0.12f, -4.75f), 0.17f * s, 0.17f * s, 0, PAL_WHITE, 0); wd_blob(FL(e * 1.9f, -3.6f), 0.45f * s, 0.3f * s, 0, q, 0); } }
    if (up >= 0) {                                                       /* the arm somebody holds: straight up, or bent at the brow */
        float ex = sp_mix(2.7f, 4.4f, up), ey = sp_mix(-4.2f, -2.7f, up), hx = sp_mix(3.1f, 2.3f, up), hy = sp_mix(-6.7f, -5.5f, up);
        for (int o = 1; o >= 0; o--) { wd_line(FL(2.2f, -1.2f), FL(ex, ey), (o ? 2.4f : 1.5f) * s, o ? ink : p); wd_line(FL(ex, ey), FL(hx, hy), (o ? 2.4f : 1.5f) * s, o ? ink : p); wd_blob(FL(ex, ey), (o ? 1.2f : 0.75f) * s, (o ? 1.2f : 0.75f) * s, 0, o ? ink : p, 0); wd_blob(FL(hx, hy), (o ? 1.45f : 1.0f) * s, (o ? 1.35f : 0.9f) * s, 0, o ? ink : p, 0); }
    }
    if (near) {                                                          /* a smile somebody has sewn on */
        wd_blob(FL(0, -3.75f), 0.34f * s, 0.24f * s, 0, PAL_PAINT(PAINT_CHERRY, 1), 0); float lx = 0, ly = 0; for (int k = 0; k <= 8; k++) { float u = -0.95f + k * 0.2375f, v = -3.25f + 0.62f * (1 - (u / 0.95f) * (u / 0.95f)); if (k) wd_line(FL(lx, ly), FL(u, v), 0.01f, ink); lx = u; ly = v; }
        for (int e = -1; e <= 1; e += 2) wd_line(FL(e * 0.75f, -3.35f), FL(e * 1.15f, -3.1f), 0.01f, ink);      /* the thread is knotted at both ends */
        for (int k = 0; k < 3; k++) wd_line(FL(-2.0f, -0.2f + k * 0.5f), FL(-1.4f, -0.2f + k * 0.5f), 0.01f, q);
    } else wd_line(FL(-0.55f, -3.05f), FL(0.55f, -3.05f), 0.01f, ink);
#undef FL
}
/* a small open hand, palm up, four fingers: the one in the storybook. ang = where the fingers point */
static inline void sp_open_hand(float x, float y, float s, float ang, uint8_t fur) {
    const float c = cosf(ang), d = sinf(ang);
    for (int o = 1; o >= 0; o--) {
        for (int k = 0; k < 4; k++) { float q = k - 1.5f, a = ang + q * 0.17f, bx = x - d * q * 0.86f * s + c * 0.7f * s, by = y + c * q * 0.86f * s + d * 0.7f * s, ex = bx + cosf(a) * 2.0f * s, ey = by + sinf(a) * 2.0f * s; wd_line(bx, by, ex, ey, (o ? 1.5f : 0.86f) * s, o ? SP_INK : fur); wd_blob(ex, ey, (o ? 0.75f : 0.43f) * s, (o ? 0.75f : 0.43f) * s, 0, o ? SP_INK : fur, 0); }
        wd_blob(x, y, (o ? 2.15f : 1.85f) * s, (o ? 1.95f : 1.65f) * s, ang + SP_PI / 2, o ? SP_INK : fur, 0);
    }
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
static inline void sp_wing_s(float x, float y, float a, float s, float len) {                      /* the Mayor's wing close to the lens, in screen pixels: feather fingers and a cuff. len = how long the sleeve is */
    float ox = wd_cx, oy = wd_cy, oz = wd_z; wd_cam(TW / 2.0f, TH / 2.0f, 1); float c = cosf(a) * s, d = sinf(a) * s;
    wd_line(x - c * 26, y - d * 26, x - c * len, y - d * len, 36 * s, SP_INK); wd_line(x - c * 26, y - d * 26, x - c * len, y - d * len, 36 * s - 3, PAL_PAINT(PAINT_TEAL, 1));
    if (s > 1) { float q = c < 0 ? -1 : 1; wd_line(x - c * 34 + q * d * 11, y - d * 34 - q * c * 11, x - c * len + q * d * 11, y - d * len - q * c * 11, 4 * s, PAL_PAINT(PAINT_TEAL, 2)); wd_line(x - c * 34 - q * d * 13, y - d * 34 + q * c * 13, x - c * len - q * d * 13, y - d * len + q * c * 13, 6 * s, PAL_PAINT(PAINT_TEAL, 0)); }
    wd_blob_ol(x - c * 25, y - d * 25, 7 * s, 18 * s, a, PAL_WHITE, SP_INK, WB_OUT | WB_SHADE);
    for (int k = -1; k <= 1; k++) wd_blob_ol(x + c * 9 - d * k * 8, y + d * 9 + c * k * 8, 15 * s, 6.2f * s, a + k * 0.20f, k ? PAL_PAINT(PAINT_RUST, 2) : PAL_PAINT(PAINT_CARAMEL, 1), SP_INK, WB_OUT | WB_SHADE);
    wd_blob_ol(x - c * 8, y - d * 8, 14 * s, 13 * s, a, PAL_PAINT(PAINT_CARAMEL, 1), SP_INK, WB_OUT | WB_SHADE); wd_cam(ox, oy, oz);
}
static inline void sp_wing(float x, float y, float a) { sp_wing_s(x, y, a, 1, 90); }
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
/* ------------------------------------------------ the sheet that isn't his (SC25, SC53), in screen pixels: pale grey, ruled, folded in
 * four once. words = the side with the line on it, in somebody else's hand; 0 = the side the clip shows */
static inline void sp_other_hand(int x, int y, const char *s, uint8_t c) {      /* the same small letters, leaning, and joined to nobody */
    uint8_t keep[12][TW]; int w = tk_text_w(s, 1) + 6; if (x < 0 || y < 0 || x + w >= TW || y + 12 > TH) return;
    for (int j = 0; j < 12; j++) memcpy(keep[j], tk_fb[y + j], TW);
    const uint8_t mark = PAL_PAINT(PAINT_LIME, 1); for (int j = 0; j < 12; j++) for (int i = 0; i < w; i++) tk_fb[y + j][x + i] = 0;
    tk_text(x, y + 1, s, mark, 1); uint8_t ink[12][TW]; for (int j = 0; j < 12; j++) for (int i = 0; i < w; i++) ink[j][i] = tk_fb[y + j][x + i] == mark;
    for (int j = 0; j < 12; j++) memcpy(tk_fb[y + j], keep[j], TW);
    for (int j = 0; j < 12; j++) for (int i = 0; i < w; i++) if (ink[j][i]) tk_px(x + i + (9 - j) / 3, y + j, c);
}
/* his hand when it shakes: every letter sits a little higher or lower than the last. n = how many letters are there yet */
static inline void sp_shaky(int x, int y, const char *s, float n, uint8_t c) {
    static const signed char J[7] = { 0, -1, 0, 1, 0, -1, 1 }; char l[2] = { 0, 0 };
    for (int i = 0; s[i] && i < n; i++) { l[0] = s[i]; tk_text(x + i * 6, y + J[i % 7], l, c, 1); }
}
/* the same card after the lights went out (SC30, SC40, SC49, SC53). What the night has done to it: under 0..2 = 21:00 is underlined, twice; cross
 * 0..3 = "Bedtime!" is crossed out; word 0..7 = "weather" stands beside it. ghost = the sheet clipped behind it shines through, back to front,
 * between his lines. up = the whole board is pushed this many pixels up, to see the last row */
static inline void sp_schedule_at(int ghost, int up, float under, float cross, float word) {
    const uint8_t ink = PAL_PAINT(PAINT_NAVY, 1), red = PAL_PAINT(PAINT_CHERRY, 1), faint = PAL_PAINT(PAINT_BONE, 2); const int o = -up;
    sp_board(o, 1); if (up) { tk_rect(22, 158 + o, 192, 4 + up, PAL_PAINT(PAINT_CHOCOLATE, 2)); tk_rect(214, 158 + o, 4, 4 + up, PAL_PAINT(PAINT_CARAMEL, 0)); }
    tk_rect(31, 18 + o, 176, 142 + up, PAL_PAINT(PAINT_BONE, 1)); tk_rect(29, 16 + o, 176, 144 + up, PAL_UI_CREAM); tk_frame(29, 16 + o, 176, 150 + up, PAL_PAINT(PAINT_CHOCOLATE, 1));
    if (ghost) {
        static uint8_t K[12][TW]; static const char *W[2] = { "You never asked", "where it went." };
        for (int l = 0; l < 2; l++) { int y = 72 + l * 22 + o, w = tk_text_w(W[l], 1) + 8, x0 = 184 - w; for (int j = 0; j < 12; j++) memcpy(K[j], tk_fb[y + j], TW); sp_other_hand(x0, y, W[l], faint); for (int j = 0; j < 12; j++) { uint8_t r[TW]; memcpy(r, tk_fb[y + j], TW); memcpy(tk_fb[y + j], K[j], TW); for (int i = 0; i < w; i++) if (r[x0 + i] == faint) tk_px(x0 + w - 1 - i, y + j, faint); } }
    }
    for (int i = 0; i < 6; i++) tk_rect(52, 47 + i * 21 + o, 144, 1, PAL_PAINT(PAINT_BONE, 1));
    sp_board_clip(o);
    { int x = 186, y = 34 + o; for (int k = 0; k < 8; k++) { float a = k * SP_PI / 4; tk_line(x + (int)(7 * cosf(a)), y + (int)(7 * sinf(a)), x + (int)(10 * cosf(a)), y + (int)(10 * sinf(a)), PAL_PAINT(PAINT_HONEY, 1)); } tk_circle(x, y, 5, PAL_PAINT(PAINT_LEMON, 1)); tk_ring(x, y, 5, PAL_PAINT(PAINT_HONEY, 0)); tk_px(x - 2, y - 1, SP_INK); tk_px(x + 2, y - 1, SP_INK); tk_line(x - 1, y + 2, x + 1, y + 2, SP_INK); }
    static const char *L[5] = { "18:00 Welcome!", "19:00 Bake-Off!", "20:00 Bandstand!", "21:00 (we don't do that)", "22:00 Bedtime!" };
    for (int i = 0; i < 5; i++) tk_text(54, 37 + i * 21 + o, L[i], ink, 1);
    for (int i = 0; i < 3; i++) sp_tick(36, 40 + i * 21 + o, 1, red);
    for (int k = 0; k < 2; k++) for (int i = 0, w = (int)((144 + 4 * k) * wd_clamp01(under - k)); i < w; i++) {      /* underlined, twice: the second one shakes more and goes past the end */
        const int y = 109 + 3 * k + o + (int)floorf(0.5f + (0.55f + 0.5f * k) * sinf(i * (0.31f + 0.10f * k) + k)); tk_px(53 + i, y, red); if (!k) tk_px(53 + i, y + 1, red);
    }
    for (int k = 0; k < 3; k++) { const float q = wd_clamp01(cross - k); if (q > 0) { const int y0 = 126 + (k & 1) - (k == 2) + o, y1 = 123 + k + o; tk_line(88, y0, 88 + (int)(51 * q), y0 + (int)((y1 - y0) * q), ink); } }      /* Bedtime! goes */
    sp_shaky(144, 121 + o, "weather", word, ink);
}
static inline void sp_schedule(int ghost, int up) { sp_schedule_at(ghost, up, 2, 3, 7); }
/* the same sheet, lying crooked under something: a = the angle, about the middle of its top edge */
static inline void sp_grey_crooked(float x0, float y0, float w, float h, float a) {
    const float c = cosf(a), d = sinf(a), mx = x0 + w * 0.5f;
#define GS(u, v) mx + ((u) - w * 0.5f) * c - (v) * d, y0 + ((u) - w * 0.5f) * d + (v) * c
    wd_quad(GS(0, 0), GS(w, 0), GS(w, h), GS(0, h), PAL_GRAY_L, PAL_GRAY_D);
    for (int y = 14; y < h - 3; y += 12) wd_line(GS(3, y), GS(w - 3, y), 0.01f, PAL_PAINT(PAINT_SILVER, 0));
    wd_line(GS(2, h * 0.5f), GS(w - 2, h * 0.5f), 0.01f, PAL_GRAY); wd_line(GS(2, h * 0.5f + 1), GS(w - 2, h * 0.5f + 1), 0.01f, PAL_WHITE);
#undef GS
}
static inline void sp_grey(int x0, int y0, int w, int h, int words) {
    const uint8_t g = PAL_GRAY_L, l = PAL_PAINT(PAINT_SILVER, 0);
    tk_rect(x0, y0, w, h, g); for (int y = 14; y < h - 3; y += 12) tk_rect(x0 + 3, y0 + y, w - 6, 1, l);
    tk_rect(x0 + w / 2, y0, 1, h, PAL_GRAY); tk_rect(x0 + w / 2 + 1, y0, 1, h, PAL_WHITE); tk_rect(x0, y0 + h / 2, w, 1, PAL_GRAY); tk_rect(x0, y0 + h / 2 + 1, w, 1, PAL_WHITE);
    tk_frame(x0, y0, w, h, PAL_GRAY_D);
    if (words) { sp_other_hand(x0 + 26, y0 + 41, "You never asked", PAL_PAINT(PAINT_CHARCOAL, 0)); sp_other_hand(x0 + 26, y0 + 65, "where it went.", PAL_PAINT(PAINT_CHARCOAL, 0)); }
}
#endif

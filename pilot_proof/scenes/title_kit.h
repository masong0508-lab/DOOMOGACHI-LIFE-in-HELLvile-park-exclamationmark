/* title_kit.h - sets, props and effects for the main title "Huggle Up!" (scenes/title.c).
 * Time: the song is 180 BPM, so a beat is 10 frames and a bar is 40 frames. */
#include "fair_common.h"
#include "mayor.h"
#include "fp.h"
#include "rig.h"
#include <stdio.h>

#define PI 3.14159265f
/* first frame of every section (the song: pilot_proof/song/huggle_up.py; the huggle motif is sung twice) */
enum { F_INTRO = 0, F_VERSE = 320, F_PRE = 960, F_CHORUS = 1280, F_HUG = 1920, F_HUG2 = 2160, F_TURN = 2400,
       F_BRIDGE = 2480, F_FLASH = 2720, F_END = 2800, F_POSE = 2840, F_TOTAL = 2940 };
static float G0;                                   /* first frame of the shot being drawn  */
static float gbeat(float t) { return (G0 + t) / 10.0f; }   /* song beats at local frame t  */
static float c01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static float hashf(uint32_t i) { return (tk_hash(i) % 10000) / 10000.0f; }

/* ---------------------------------------------------------------- skies and backdrops */
static void sky3(uint8_t a, uint8_t b, uint8_t c) { const uint8_t g[3] = { a, b, c }; tk_vgrad(0, 0, TW, TH, g, 3); }
static void sky_day(void) { sky3(PAL_PAINT(PAINT_SKY, 2), PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_RAMP(RAMP_PEACH, 6)); }
static void sky_dawn(void) { sky3(PAL_PAINT(PAINT_GRAPE, 1), PAL_PAINT(PAINT_ROSE, 1), PAL_PAINT(PAINT_PEACH, 2)); }
static void sky_dusk(void) { sky3(PAL_PAINT(PAINT_LAVENDER, 1), PAL_PAINT(PAINT_ROSE, 2), PAL_PAINT(PAINT_PEACH, 2)); }
static void sky_night(float tw) {
    sky3(PAL_PAINT(PAINT_NAVY, 0), PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_GRAPE, 0));
    for (uint32_t i = 0; i < 70; i++) {
        int x = tk_hash(i * 3 + 1) % TW, y = tk_hash(i * 3 + 2) % 110;
        if (sinf(tw * 0.07f + i) > -0.6f) tk_px(x, y, i % 5 ? PAL_PAINT(PAINT_LAVENDER, 2) : PAL_WHITE);
    }
}
static void cloud(float x, float y, float s, uint8_t c) {      /* screen space */
    tk_ellipse((int)x, (int)y, (int)(14 * s), (int)(6 * s), c); tk_ellipse((int)(x - 9 * s), (int)(y + 2 * s), (int)(9 * s), (int)(5 * s), c);
    tk_ellipse((int)(x + 10 * s), (int)(y + 2 * s), (int)(10 * s), (int)(5 * s), c); tk_ellipse((int)(x + 2 * s), (int)(y - 4 * s), (int)(8 * s), (int)(5 * s), c);
}
static void clouds(float t, float par) {
    for (int i = 0; i < 5; i++) { float x = fmodf(i * 67 + t * par * (0.6f + 0.2f * i) + 400, 320) - 40; cloud(x, 18 + (i * 23) % 50, 0.8f + 0.25f * (i % 3), PAL_WHITE); }
}
/* radial rays behind a pose: the anime "impact" backdrop */
static void burst(float cx, float cy, uint8_t c0, uint8_t c1, float rot, int n) {
    for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) {
        float a = atan2f(y + 0.5f - cy, x + 0.5f - cx) + rot + 20 * PI;
        tk_fb[y][x] = ((int)(a / (PI / n)) & 1) ? c0 : c1;
    }
}
/* speed lines that streak past: dir +1 = the world rushes to the left */
static void speedlines(uint8_t c, float t, float dir, int n, uint32_t seed, int y0, int y1) {
    for (int i = 0; i < n; i++) {
        uint32_t h = tk_hash(seed + i * 17);
        int y = y0 + h % (y1 - y0), len = 14 + (h >> 8) % 40;
        float sp = 9 + (h >> 16) % 12;
        float x = fmodf((h >> 4) % 300 - t * sp * dir + 6000 * 300, 300 + len) - len;
        tk_rect((int)x, y, len, 1 + ((h >> 20) & 1), c);
    }
}
static void ground(uint8_t c, float y) { wd_rect(-3000, y, 6000, 400, c, 0); }
static void cottage(float x, float w, float h, uint8_t wall, uint8_t roof, int door) {
    wd_rect(x, -h, w, h, wall, wd_ol(wall));
    wd_tri(x - 3, -h, x + w + 3, -h, x + w * 0.5f, -h - w * 0.42f, roof);
    wd_rect(x + w * 0.72f, -h - w * 0.36f, w * 0.1f, w * 0.2f, wd_dk(roof), 0);
    for (int i = 0; i < 2; i++) { wd_rect(x + w * (0.16f + 0.48f * i), -h * 0.78f, w * 0.2f, h * 0.24f, PAL_PAINT(PAINT_SKY, 2), wd_ol(wall)); }
    if (door) wd_rect(x + w * 0.4f, -h * 0.4f, w * 0.2f, h * 0.4f, door == 2 ? PAL_PAINT(PAINT_BUBBLEGUM, 1) : wd_dk(roof), wd_ol(wall));
}
static void town_row(float x0, int n, float sc) {
    static const uint8_t W[5] = { PAINT_LEMON, PAINT_MINT, PAINT_PEACH, PAINT_LAVENDER, PAINT_SKY }, R[5] = { PAINT_ROSE, PAINT_TEAL, PAINT_GRAPE, PAINT_CHERRY, PAINT_TANGERINE };
    for (int i = 0; i < n; i++) cottage(x0 + i * 46 * sc, 38 * sc, (30 + (i * 7) % 12) * sc, PAL_PAINT(W[i % 5], 2), PAL_PAINT(R[(i * 3) % 5], 1), 1 + (i % 3 == 0));
}
static void hills(float x0, int n, uint8_t c, float r) { for (int i = 0; i < n; i++) wd_blob_ol(x0 + i * r * 1.5f, 6, r * (0.9f + 0.2f * (i & 1)), r * (0.55f + 0.1f * ((i * 3) % 4)), 0, c, c, 0); }
/* a string of paper lanterns; lit[i] 0..1; out colours stay dark */
static float lant_x[12], lant_y[12];
static void lanterns(float x0, float x1, float y, int n, float sag, const float *lit, float t) {
    float px = x0, py = y;
    for (int i = 0; i <= 24; i++) { float u = i / 24.0f, xx = lerp(x0, x1, u), yy = y + sag * 4 * u * (1 - u) + 0.6f * sinf(t * 0.05f + u * 6); wd_line(px, py, xx, yy, 0.5f, PAL_PAINT(PAINT_CHOCOLATE, 1)); px = xx; py = yy; }
    static const uint8_t LC[6] = { PAINT_ROSE, PAINT_LEMON, PAINT_MINT, PAINT_SKY, PAINT_TANGERINE, PAINT_LAVENDER };
    for (int i = 0; i < n && i < 12; i++) {
        float u = (i + 0.5f) / n, sw = 0.12f * sinf(t * 0.07f + i * 1.7f);
        float xx = lerp(x0, x1, u), yy = y + sag * 4 * u * (1 - u) + 0.6f * sinf(t * 0.05f + u * 6);
        float l = lit ? lit[i] : 1;
        lant_x[i] = xx + sw * 4; lant_y[i] = yy + 5;
        if (l > 0.5f) wd_blob_ol(lant_x[i], lant_y[i], 5.5f, 6.0f, 0, PAL_PAINT(PAINT_LEMON, 2), PAL_PAINT(PAINT_LEMON, 2), 0);
        wd_blob_ol(lant_x[i], lant_y[i], 3.2f, 3.8f, sw, l > 0.5f ? PAL_PAINT(LC[i % 6], 2) : PAL_PAINT(PAINT_CHARCOAL, 1), INK, WB_OUT | (l > 0.5f ? WB_SHADE : 0));
        wd_rect(lant_x[i] - 1.2f, lant_y[i] - 4.6f, 2.4f, 1.2f, PAL_PAINT(PAINT_CHOCOLATE, 1), 0);
        if (l > 0.5f) wd_blob_ol(lant_x[i], lant_y[i] + 0.4f, 1.1f, 1.5f, 0, PAL_WHITE, PAL_WHITE, 0);
    }
}
/* the sealed gate in the Wall: seven padlocks, a sign, a grille with its shutter shut */
static void gate(float cx, float s, const float *bump, float bulge) {
    uint8_t iron = PAL_PAINT(PAINT_CHARCOAL, 1), dark = PAL_PAINT(PAINT_JET, 2);
    wd_blob_ol(cx, -52 * s, (17 + bulge) * s, 15 * s, 0, iron, INK, WB_OUT);
    wd_rect(cx - (17 + bulge) * s, -52 * s, (34 + 2 * bulge) * s, 52 * s, iron, INK);
    for (int k = -2; k <= 2; k++) wd_line(cx + k * 7 * s, -60 * s, cx + k * 7 * s, 0, 0.8f * s, dark);
    wd_rect(cx - 9 * s, -47 * s, 18 * s, 9 * s, PAL_UI_CREAM, INK);
    wd_text(cx - 7.8f * s, -46 * s, "KEEP OUT.", 0.3f * s, PAL_UI_RED, 0);
    wd_text(cx - 7.2f * s, -42.4f * s, "FOREVER.", 0.3f * s, PAL_UI_RED, 0);
    wd_rect(cx - 5 * s, -30 * s, 10 * s, 6 * s, dark, PAL_GRAY);
    for (int k = 0; k < 7; k++) {
        float b = bump ? bump[k] : 0;
        float px = cx + (k % 2 ? 9.5f : -9.5f) * s, py = (-50 + k * 6.6f) * s - b * s;
        wd_blob_ol(px, py - 2.2f * s, 1.6f * s, 1.9f * s, 0, dark, PAL_GRAY_L, WB_OUT);
        wd_rect(px - 2.2f * s, py - 1.8f * s, 4.4f * s, 3.8f * s, PAL_UI_GOLD, INK);
        wd_blob_ol(px, py, 0.6f * s, 0.6f * s, 0, INK, INK, 0);
    }
}
/* the pink bus that brings the newcomer */
static void bus(float x, float y, float sq, float tilt) {
    float w = 62, h = 30 * sq, c = cosf(tilt), s = sinf(tilt);
#define BX(lx, ly) (x + (lx) * c - (ly) * s), (y + (lx) * s + (ly) * c)
    wd_quad(BX(-w / 2, -h - 6), BX(w / 2, -h - 6), BX(w / 2, -6), BX(-w / 2, -6), PAL_PAINT(PAINT_BUBBLEGUM, 1), INK);
    wd_quad(BX(-w / 2, -h - 6), BX(w / 2, -h - 6), BX(w / 2 - 3, -h - 10), BX(-w / 2 + 3, -h - 10), PAL_PAINT(PAINT_BUBBLEGUM, 2), INK);
    wd_quad(BX(-w / 2, -12), BX(w / 2, -12), BX(w / 2, -9), BX(-w / 2, -9), PAL_WHITE, 0);
    for (int i = 0; i < 4; i++) wd_quad(BX(-w / 2 + 5 + i * 13, -h - 2), BX(-w / 2 + 15 + i * 13, -h - 2), BX(-w / 2 + 15 + i * 13, -h + 9 * sq), BX(-w / 2 + 5 + i * 13, -h + 9 * sq), PAL_PAINT(PAINT_SKY, 2), INK);
    wd_quad(BX(w / 2 - 9, -h + 12 * sq), BX(w / 2 - 2, -h + 12 * sq), BX(w / 2 - 2, -7), BX(w / 2 - 9, -7), PAL_PAINT(PAINT_ROSE, 0), INK);
    for (int i = -1; i <= 1; i += 2) { wd_blob_ol(x + i * 19, y - 5, 6.5f, 6.5f / sq, 0, PAL_PAINT(PAINT_JET, 2), INK, WB_OUT); wd_blob_ol(x + i * 19, y - 5, 2.6f, 2.6f, 0, PAL_GRAY_L, INK, WB_OUT); }
    wd_blob_ol(x + w / 2 - 1, y - 14, 1.6f, 1.6f, 0, PAL_PAINT(PAINT_LEMON, 2), INK, WB_OUT);
#undef BX
}
static void heart_w(float x, float y, float r, uint8_t c) {
    wd_blob_ol(x - r * 0.5f, y - r * 0.3f, r * 0.6f, r * 0.6f, 0, c, c, 0); wd_blob_ol(x + r * 0.5f, y - r * 0.3f, r * 0.6f, r * 0.6f, 0, c, c, 0);
    wd_tri(x - r * 1.05f, y - r * 0.05f, x + r * 1.05f, y - r * 0.05f, x, y + r * 1.1f, c);
}
/* hearts and plush stuffing puffing out of a point: what a hugged demon turns into (the filter) */
static void hug_puff(float x, float y, float age, uint32_t seed) {
    if (age < 0) return;
    for (uint32_t i = 0; i < 9; i++) {
        float a = hashf(seed + i) * 2 * PI, sp = 1.2f + hashf(seed + i + 50) * 1.6f;
        float r = sp * age * (1 - 0.012f * age), px = x + cosf(a) * r, py = y + sinf(a) * r - age * 0.25f;
        float sz = (2.6f - age * 0.07f); if (sz < 0.4f) continue;
        if (i % 3) heart_w(px, py, sz, i % 2 ? PAL_UI_PINK : PAL_PAINT(PAINT_CHERRY, 1)); else wd_blob_ol(px, py, sz, sz * 0.8f, 0, PAL_WHITE, PAL_PAINT(PAINT_BONE, 1), WB_OUT);
    }
}
/* a firework: a ring of sparks that hangs and falls; heart = a heart-shaped ring */
static void firework(float x, float y, float age, int heart, uint8_t c1, uint8_t c2, float size) {
    if (age < 0 || age > 70) return;
    float u = 1 - expf(-age * 0.12f), fade = age > 34 ? (age - 34) / 36.0f : 0;
    for (int i = 0; i < 28; i++) {
        float a = i * 2 * PI / 28, rx, ry;
        if (heart) { float st = sinf(a), ct = cosf(a); rx = 16 * st * st * st / 16.0f; ry = -(13 * ct - 5 * cosf(2 * a) - 2 * cosf(3 * a) - cosf(4 * a)) / 16.0f; }
        else { rx = cosf(a); ry = sinf(a); }
        float px = x + rx * size * u, py = y + ry * size * u + fade * fade * 14;
        if (hashf(i * 31 + (int)age) < fade) continue;
        wd_blob_ol(px, py, 1.3f, 1.3f, 0, i & 1 ? c1 : c2, i & 1 ? c1 : c2, 0);
        if (age < 30) wd_line(x + rx * size * u * 0.8f, y + ry * size * u * 0.8f, px, py, 0.4f, c2);
    }
}
/* the brick wipe on the Wall line: u 0..1 covers a centre strip of half-width hw (screen px) */
static void brick_strip(float u, int hw) {
    int rows = (int)(u * 17);
    for (int r = 0; r < rows && r < 17; r++) for (int c = -1; c <= 1; c++) {
        int x = TW / 2 - hw + (c + 1) * (2 * hw / 3) - ((r & 1) ? hw / 3 : 0), y = r * 10;
        tk_rect(x, y, 2 * hw / 3 + ((r & 1) ? 0 : 0), 10, PAL_RAMP(RAMP_STONE, 4)); tk_frame(x, y, 2 * hw / 3, 10, PAL_RAMP(RAMP_STONE, 1));
    }
    if (rows > 0) { tk_rect(TW / 2 - hw - 1, 0, 1, rows * 10, PAL_RAMP(RAMP_STONE, 1)); tk_rect(TW / 2 + hw - hw / 3, 0, hw / 3 + 1, rows * 10, PAL_RAMP(RAMP_STONE, 3)); }
}
/* purple fog rolling in from one side, with eyes in it */
static void fog(float amount, float t, int from_left, int eyes) {
    for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) {
        float u = from_left ? x / (float)TW : 1 - x / (float)TW;
        float edge = amount * 1.25f - u + 0.1f * sinf(y * 0.11f + t * 0.06f) + 0.05f * sinf(y * 0.37f - t * 0.11f);
        int lvl = (int)(edge * 34); if (lvl <= 0) continue;
        static const uint8_t B4[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
        if (lvl > 15 || B4[y & 3][x & 3] < lvl) tk_fb[y][x] = lvl > 22 ? PAL_PAINT(PAINT_GRAPE, 0) : PAL_PAINT(PAINT_GRAPE, 1);
    }
    for (int i = 0; i < eyes; i++) {
        uint32_t h = tk_hash(900 + i * 7);
        float u = 0.06f + (h % 100) / 100.0f * amount * 0.8f;
        int x = from_left ? (int)(u * TW) : (int)((1 - u) * TW), y = 30 + (h >> 8) % 90;
        if (fmodf(t + (h >> 4) % 80, 80) < 3) continue;
        tk_rect(x - 3, y, 2, 2, PAL_UI_RED); tk_rect(x + 2, y, 2, 2, PAL_UI_RED);
    }
}
/* the sticker: a yellow star badge with a rim */
static void sticker(float cx, float cy, float sc, float rot, int wink) {
    int n = 12;
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n * 2; i++) {
        float a0 = rot + i * PI / n, a1 = rot + (i + 1) * PI / n;
        float r0 = ((i & 1) ? 39 : 46) * sc + (pass ? 0 : 3), r1 = (((i + 1) & 1) ? 39 : 46) * sc + (pass ? 0 : 3);
        float x0 = cx + cosf(a0) * r0 * 1.5f, y0 = cy + sinf(a0) * r0, x1 = cx + cosf(a1) * r1 * 1.5f, y1 = cy + sinf(a1) * r1;
        tk_tri((int)cx, (int)cy, (int)x0, (int)y0, (int)x1, (int)y1, pass ? PAL_PAINT(PAINT_LEMON, 2) : PAL_WHITE);
    }
    if (sc > 0.8f) {
        tk_caption((int)cy - 12, "nothing to", PAL_PAINT(PAINT_MAGENTA, 0), PAL_WHITE, 1);
        tk_caption((int)cy, "see here!", PAL_PAINT(PAINT_MAGENTA, 0), PAL_WHITE, 1);
        tk_heart((int)cx - (wink ? 0 : 0), (int)cy + 19, wink ? 4 : 3, PAL_UI_RED);
        if (wink) tk_star((int)cx + 44, (int)cy - 22, 5, PAL_WHITE);
    }
}
/* the logo: every letter lands on its own beat. age = frames since letter 0 started; step = frames a letter */
static const char *LOGO = "BOREagotchi TIME!";
static void logo(float age, float step, int y, int split, float bounce) {
    int n = (int)strlen(LOGO), w = n * 12;
    for (int i = 0; i < n; i++) {
        float a = age - i * step; if (a < 0 || LOGO[i] == ' ') continue;
        float d = k_out(a, 0, 5), land = a >= 5 ? k_spring(a, 5, 3.5f, 0.9f, 0.3f) : 0;
        char ch[2] = { LOGO[i], 0 };
        int x = (TW - w) / 2 + i * 12, yy = (int)(lerp(-26, y, d) - land - bounce * fabsf(sinf(i * 0.9f + bounce)));
        uint8_t fill = i < 11 ? PAL_PAINT(PAINT_BUBBLEGUM, 2) : PAL_PAINT(PAINT_LEMON, 2);
        if (split && x + 6 < TW / 2) fill = PAL_UI_RED;
        tk_text_outline(x + 1, yy + 2, ch, PAL_PAINT(PAINT_MAGENTA, 0), PAL_PAINT(PAINT_MAGENTA, 0), 2);
        tk_text_outline(x, yy, ch, fill, PAL_PAINT(PAINT_MAGENTA, 0), 2);
        tk_rect(x + 2, yy + 2, 3, 1, PAL_WHITE);
    }
}
/* a little pop-in sound word, the trailer way */
static void word(const char *w, float sx, float sy, float age, uint8_t c) {
    if (age < 0 || age > 16) return;
    float s = k_back(age, 0, 5, 2.2f);
    tk_text_outline((int)(sx - tk_text_w(w, 1) * 0.5f), (int)(sy - 4 * s - age * 0.3f), w, c, PAL_PAINT(PAINT_JET, 1), 1);
}
/* Opt in only in the title; prior scenes retain their authored silhouettes. */
static void title_mayor_default(Mayor *m,float x,float y,float s,float t){
    mayor_default(m,x,y,s,t);m->articulated=1;
}
#define mayor_default title_mayor_default
/* Mayor Giggs, with the springs he needs: hit = the frame of his last accent */
static void giggs(Mayor *m, float x, float y, float s, float t, float hit) {
    mayor_default(m, x, y, s, G0 + t);
    m->wattle = k_spring(t, hit, 0.5f, 0.55f, 0.11f);
    m->hat_stretch = k_spring(t, hit, 1.6f, 0.55f, 0.12f);
    m->hair_kick = k_spring(t, hit, 0.5f, 0.5f, 0.1f);
    m->blink = k_blink(G0 + t, 7);
}
static float aim_arm(const Mayor *m, float tx, float ty) {
    float shx = m->x + 6.5f * m->s * m->flip, shy = m->y - 23.5f * m->s;
    return 1.5708f - atan2f(ty - shy, (tx - shx) * m->flip);
}
static void roller(float hx, float hy, float rx, float ry) {
    float ang = atan2f(ry - hy, rx - hx), ex = rx - cosf(ang) * 2.5f, ey = ry - sinf(ang) * 2.5f, mx = hx + (ex - hx) * 0.7f, my = hy + (ey - hy) * 0.7f;
    wd_tube(mx, my, rx, ry, 0.55f, 0.55f, PAL_GRAY_D, PAL_GRAY, PAL_GRAY_L, PAL_WHITE);
    wd_tube(hx, hy, mx, my, 1.25f, 1.05f, PAL_PAINT(PAINT_CHOCOLATE, 1), PAL_PAINT(PAINT_HONEY, 0), PAL_PAINT(PAINT_HONEY, 1), PAL_PAINT(PAINT_HONEY, 2));
    wd_rect(rx - 6, ry - 2.2f, 12, 4.4f, PAL_PAINT(PAINT_BUBBLEGUM, 1), PAL_PAINT(PAINT_ROSE, 0));
    for (int k = 0; k < 6; k++) wd_line(rx - 5 + k * 2, ry - 1.6f, rx - 5.6f + k * 2, ry + 1.6f, 0.35f, PAL_PAINT(PAINT_ROSE, 1));
    wd_rect(rx - 7, ry - 1.4f, 1.2f, 2.8f, PAL_GRAY_L, PAL_GRAY_D); wd_rect(rx + 5.8f, ry - 1.4f, 1.2f, 2.8f, PAL_GRAY_L, PAL_GRAY_D);
}
/* a bobbing crowd of citizens on the beat, in a band of the world; Mascotty can stand in it, still */
typedef struct { float x, y, turn, amp, seed; } Bobber;
static void bobber(float t, Pose *p, void *ctx) {
    Bobber *b = ctx; pose_rest(p, b->x, b->y); p->turn = b->turn; p->blink = k_blink(G0 + t, b->seed);
    act_bob(p, gbeat(t) + 0.03f * b->seed, b->amp); p->eyes = EY_HAPPY; p->mshape = MO_OPEN; p->mouth = 0.5f * k_beat(gbeat(t));
}
static void crowd(float x0, float x1, float y, int n, float t, uint32_t seed, float sc, float turn, int shade) {
    for (int i = 0; i < n; i++) {
        float u = (i + 0.5f) / n + (hashf(seed + i) - 0.5f) * 0.5f / n;
        Skin s = shade ? sk_shade(seed + i) : sk_citizen(seed + i); s.s *= sc;
        Bobber b = { lerp(x0, x1, u), y + (i & 1) * 3 * sc, turn, 1, (float)(seed + i) };
        rig_play(&s, bobber, &b, t, NULL);
    }
}
static void mascotty(float x, float y, float sc) {      /* she never moves: no clock at all */
    Skin s = sk_mascotty(); s.s *= sc; Pose p; pose_rest(&p, x, y); rig_draw(&s, &p, NULL, 0);
}

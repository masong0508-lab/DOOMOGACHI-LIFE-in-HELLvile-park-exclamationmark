/* skies.c - 256x96 panoramic skies, seamless horizontally (one full turn).
 *
 *   pastel_day   glasshouse, big wheel and station clock against mint hills
 *   sunset       purple-to-gold bands, a setting sun and gilded
 *                ash-pink clouds over the evening fairground
 *   night_stars  deep navy, twinkling stars, a milky way, crescent moon and
 *                cosy lit windows on the hills
 *   hell         ash banks, an eclipse and an iron-spired caldera
 *   vape_storm   churning violet vapour over the town skyline, with
 *                distant lightning forks
 */
#include "art.h"

#define PX(x, y, c) img_put(im, (x), (y), (uint8_t)(c))
#define GX(x, y) img_get(im, (x), (y))

/* vertical gradient through a list of colours with a short ordered-dither
 * blend at each band edge (looks smooth, never noisy) */
static void gradient(ArtImg *im, const uint8_t *cols, const int *ys, int n)
{
    int x, y, k;
    for (y = 0; y < SKY_H; y++) {
        for (k = 0; k + 1 < n && y >= ys[k + 1]; k++) {}
        for (x = 0; x < SKY_W; x++) {
            uint8_t c = cols[k];
            if (k + 1 < n) {
                int to = ys[k + 1] - y;          /* rows until the next band */
                if (to <= 3) {
                    int th = (4 - to) * 4;       /* 4..16 of 16 */
                    if (art_bayer(x, y) < th - 2) c = cols[k + 1];
                }
            }
            PX(x, y, c);
        }
    }
}

/* A low bank of clouds seen side-on. Large lit lobes have a common
 * lavender underside. Sparse inner strokes pick out overlapping lobes. */
static void cloudbank(ArtImg *im, int x, int y, int w, int h, uint8_t lit, uint8_t body, uint8_t shade)
{
    img_ellipse(im, x, y, w, h / 2, shade);
    img_ellipse(im, x - w / 4, y - 1, w * 3 / 4, h / 2, body);
    img_ellipse(im, x - w / 3, y - h / 3, w / 3, 2 * h / 3, lit);
    img_ellipse(im, x + 2, y - h / 2, w / 3, h, body);
    img_ellipse(im, x + 1, y - h / 2 - 2, w / 3, h - 1, lit);
    img_ellipse(im, x + w / 2, y - 1, w / 3, h / 2, lit);
    img_hline(im, x - w / 2, y + h / 2 + 2, w / 2, shade);
}

static void hills(ArtImg *im, int base, int amp, int period_cnt, uint32_t seed, uint8_t fill, uint8_t rim,
                  uint8_t shade)
{
    int x, y;
    for (x = 0; x < SKY_W; x++) {
        int h = base - (amp * (art_sin(x * ART_TURN * period_cnt / SKY_W + (int)(seed & 4095u)) + Q12)) / (2 * Q12) -
                (art_noise2(x, 0, 32, SKY_W, 256, seed) * amp) / 512;
        for (y = h; y < SKY_H; y++) {
            uint8_t c = fill;
            if (y == h) c = rim;
            else if (y > h + 3 && ((x + y) & 7) == 0 && shade) c = shade;
            PX(x, y, c);
        }
    }
}

static int hill_top(const ArtImg *im, int x, uint8_t fill)
{
    /* walk up from the bottom through the hill body */
    int y = SKY_H - 1;
    while (y > 0 && img_get(im, x, y - 1) == fill) y--;
    return y - 1;
}

/* The same landmarks mark the compass at different times of day. The
 * horizontal sky covers an entire turn, so structures are deliberately
 * narrow on the cylinder: a single texel projects across several columns. */
static void park_silhouette(ArtImg *im, uint8_t iron, uint8_t glass, uint8_t trim, uint8_t lamp)
{
    int k, x, y, cx = 32, cy = 51, rx = 6, ry = 21;
    int last_x = cx + rx, last_y = cy;
    /* Ferris wheel: open spokes, hanging cars and a separate A-frame. */
    for (k = 1; k <= 32; k++) {
        int a = k * ART_TURN / 32;
        x = cx + rx * art_cos(a) / Q12;
        y = cy + ry * art_sin(a) / Q12;
        img_line(im, last_x, last_y, x, y, iron);
        if (k % 4 == 0) img_line(im, cx, cy, x, y, trim);
        last_x = x; last_y = y;
    }
    for (k = 0; k < 8; k++) {
        x = cx + rx * art_cos(k * 512) / Q12;
        y = cy + ry * art_sin(k * 512) / Q12;
        img_rect(im, x - 1, y + 1, 2, 3, iron);
        PX(x - 1, y + 1, lamp);
    }
    img_line(im, cx, cy, cx - 3, 84, iron);
    img_line(im, cx, cy, cx + 4, 84, iron);
    img_rect(im, cx - 1, cy - 1, 2, 3, lamp);
    /* Victorian glasshouse: iron mullions are visible against the glazing. */
    img_rect(im, 96, 69, 32, 12, glass);
    img_ellipse(im, 112, 69, 9, 13, glass);
    for (x = 103; x <= 121; x++) {
        for (y = 53; y < 69 && img_get(im, x, y) != glass; y++) {}
        PX(x, y, trim);
        if (x % 4 == 0) img_vline(im, x, y + 1, 80 - y, iron);
    }
    img_vline(im, 112, 51, 5, iron);
    img_hline(im, 95, 68, 34, iron);
    img_hline(im, 96, 72, 32, trim);
    for (x = 97; x < 128; x += 4) img_vline(im, x, 73, 9, iron);
    /* Twin-stage bell tower and the gabled roof of the station. */
    img_rect(im, 197, 47, 6, 37, iron);
    for (y = 0; y < 13; y++) img_hline(im, 200 - y / 4, 33 + y, 1 + 2 * (y / 4), trim);
    img_vline(im, 200, 28, 6, iron);
    img_hline(im, 196, 46, 8, iron);
    img_rect(im, 199, 51, 2, 5, lamp);
    img_hline(im, 197, 60, 6, trim);
    for (x = 201; x < 221; x++) {
        y = 65 + art_abs(x - 209) / 2;
        img_vline(im, x, y, 84 - y, iron);
        PX(x, y, trim);
    }
    for (x = 206; x < 220; x += 4) img_rect(im, x, 71, 1, 3, lamp);
}

/* ---- pastel day ------------------------------------------------------------ */
static void s_pastel_day(ArtImg *im, int f, int n)
{
    uint8_t cols[] = {RP(RAMP_SKY, 4), RP(RAMP_SKY, 5), RP(RAMP_SKY, 6), RP(RAMP_SKY, 7), RP(RAMP_PEACH, 7)};
    int ys[] = {0, 18, 39, 60, 77};
    int i;
    (void)f; (void)n;
    gradient(im, cols, ys, 5);
    img_ellipse(im, 80, 36, 4, 14, RP(RAMP_CANDY, 6));
    img_ellipse(im, 80, 36, 3, 11, RP(RAMP_CANDY, 7));
    cloudbank(im, 5, 38, 12, 7, PAL_WHITE, RP(RAMP_SKY, 7), RP(RAMP_SKY, 6));
    cloudbank(im, 67, 44, 10, 5, PAL_WHITE, RP(RAMP_SKY, 7), RP(RAMP_SKY, 6));
    cloudbank(im, 139, 29, 16, 9, PAL_WHITE, RP(RAMP_SKY, 7), RP(RAMP_SKY, 6));
    cloudbank(im, 231, 47, 17, 6, PAL_WHITE, RP(RAMP_SKY, 7), RP(RAMP_SKY, 6));
    hills(im, 80, 8, 3, 0x111u, RP(RAMP_MINT, 5), RP(RAMP_MINT, 6), 0);
    park_silhouette(im, RP(RAMP_MINT, 2), RP(RAMP_MINT, 5), RP(RAMP_MINT, 3), RP(RAMP_CANDY, 6));
    hills(im, 90, 8, 4, 0x222u, RP(RAMP_MINT, 3), RP(RAMP_MINT, 4), 0);
    for (i = 0; i < 24; i++) {
        uint32_t h = art_hash((uint32_t)i, 0, 0xDA73u);
        int x = i * 11 + (int)(h % 5u), y = hill_top(im, x, RP(RAMP_MINT, 3)) + 2;
        img_ellipse(im, x, y - 2, 2, 4, RP(RAMP_MINT, 3));
        img_ellipse(im, x - 1, y - 3, 1, 3, RP(RAMP_MINT, 4));
    }
}

/* ---- sunset ---------------------------------------------------------------- */
static void s_sunset(ArtImg *im, int f, int n)
{
    uint8_t cols[] = {RP(RAMP_SKY, 2), RP(RAMP_VAPE, 3), RP(RAMP_PASTEL_PINK, 3),
                      RP(RAMP_PEACH, 4), RP(RAMP_PEACH, 5), RP(RAMP_CANDY, 6)};
    int ys[] = {0, 20, 39, 57, 68, 82};
    int i;
    (void)f; (void)n;
    gradient(im, cols, ys, 6);
    img_ellipse(im, 153, 58, 5, 19, RP(RAMP_CANDY, 6));
    img_ellipse(im, 153, 58, 4, 16, RP(RAMP_CANDY, 7));
    for (i = 0; i < 5; i++) {
        int x = i * 51 + 9, y = 27 + ((i * 19) % 32);
        cloudbank(im, x, y, 11 + (i & 3), 4, RP(RAMP_PASTEL_PINK, 4), RP(RAMP_VAPE, 3), RP(RAMP_CANDY, 5));
    }
    hills(im, 83, 9, 3, 0x111u, RP(RAMP_FLESH, 4), RP(RAMP_PEACH, 4), 0);
    park_silhouette(im, RP(RAMP_STONE, 1), RP(RAMP_FLESH, 5), RP(RAMP_FLESH, 2), RP(RAMP_CANDY, 6));
    hills(im, 90, 8, 4, 0x222u, RP(RAMP_STONE, 1), RP(RAMP_STONE, 2), 0);
}

/* ---- night ------------------------------------------------------------------------ */
static void s_night(ArtImg *im, int f, int n)
{
    uint8_t cols[5];
    int ys[5] = {0, 26, 50, 68, 80};
    int x, y, i;
    (void)f; (void)n;
    cols[0] = RP(RAMP_SKY, 0); cols[1] = RP(RAMP_SKY, 1); cols[2] = RP(RAMP_SKY, 2);
    cols[3] = RP(RAMP_VAPE, 2); cols[4] = RP(RAMP_VAPE, 3);
    gradient(im, cols, ys, 5);
    /* milky way: a soft wavy band of faint dust across the whole sky */
    for (y = 0; y < 72; y++)
        for (x = 0; x < SKY_W; x++) {
            int cyb = 30 + 14 * art_sin(x * ART_TURN / SKY_W + 600) / Q12;
            int band = art_abs(y - cyb);
            int dust = art_fbm2(x, y, 16, 3, SKY_W, 256, 0x9172u);
            if (band < 12 && dust > 128 + band * 5) PX(x, y, dust > 170 ? RP(RAMP_SKY, 3) : RP(RAMP_SKY, 2));
            else if (band < 16 && dust > 175 + band * 3 && ((x + y) & 1)) PX(x, y, RP(RAMP_VAPE, 2));
        }
    /* stars */
    for (i = 0; i < 110; i++) {
        uint32_t h = art_hash((uint32_t)i, 0u, 0x9173u);
        int sx = (int)(h % 256u), sy = (int)((h >> 8) % 72u), k = (int)((h >> 16) % 16u);
        if (k == 0) {
            PX(sx, sy, PAL_WHITE);
            PX(sx - 1, sy, RP(RAMP_SKY, 6)); PX(sx + 1, sy, RP(RAMP_SKY, 6));
            PX(sx, sy - 1, RP(RAMP_SKY, 6)); PX(sx, sy + 1, RP(RAMP_SKY, 6));
        } else if (k < 3) PX(sx, sy, RP(RAMP_CANDY, 7));
        else if (k < 8) PX(sx, sy, RP(RAMP_SKY, 6));
        else PX(sx, sy, RP(RAMP_SKY, 4));
    }
    /* One turn is just 256 columns. Compensate for the projection
     * here so the edge of the moon reads as a circle in the game. */
    for (y = -21; y <= 21; y++)
        for (x = -6; x <= 6; x++) {
            int d = art_dist(x * 7, y * 2);
            int notch = art_dist(x * 7 - 9, y * 2 + 6);
            uint8_t ink = GX(184 + x, 48 + y);
            if (d <= 28 && notch > 24) ink = RP(RAMP_CANDY, d > 24 ? 6 : 7);
            else if (d <= 34) ink = RP(RAMP_SKY, 3);
            else if (d <= 40 && ink < RP(RAMP_SKY, 3)) ink = RP(RAMP_SKY, 2);
            PX(184 + x, 48 + y, ink);
        }
    /* shooting star */
    for (i = 0; i < 9; i++) PX(80 + i, 12 + i / 2, i < 6 ? RP(RAMP_SKY, 4 + i / 2) : PAL_WHITE);
    /* dark hills with cosy windows */
    hills(im, 84, 10, 3, 0x444u, RP(RAMP_SKY, 1), RP(RAMP_SKY, 2), 0);
    park_silhouette(im, RP(RAMP_SKY, 0), RP(RAMP_SKY, 3), RP(RAMP_VAPE, 3), RP(RAMP_CANDY, 5));
    hills(im, 91, 6, 6, 0x555u, RP(RAMP_SKY, 0), RP(RAMP_SKY, 1), 0);
    for (i = 0; i < 12; i++) {
        uint32_t h = art_hash((uint32_t)i, 1u, 0x9174u);
        int hx = (int)(h % 256u), ty = hill_top(im, hx, RP(RAMP_SKY, 0)) + 2;
        if (ty > 92) continue;
        img_rect(im, hx, ty - 4, 6, 5, RP(RAMP_SKY, 0));
        PX(hx + 1, ty - 5, RP(RAMP_SKY, 0)); PX(hx + 4, ty - 5, RP(RAMP_SKY, 0));
        PX(hx + 2, ty - 6, RP(RAMP_SKY, 0)); PX(hx + 3, ty - 6, RP(RAMP_SKY, 0));
        PX(hx + 2, ty - 3, RP(RAMP_CANDY, 5));
        if (h & 16u) PX(hx + 4, ty - 2, RP(RAMP_CANDY, 6));
    }
}

/* ---- hell ------------------------------------------------------------------ */
static void s_hell(ArtImg *im, int f, int n)
{
    static const int spires[][3] = {
        {5, 69, 17}, {19, 65, 21}, {37, 72, 12}, {62, 60, 32}, {68, 61, 21},
        {115, 70, 17}, {132, 64, 23}, {169, 67, 32}, {177, 68, 24}, {213, 72, 19}, {236, 70, 20}
    };
    int i, x, y;
    (void)f; (void)n;
    /* Ash strata undulate across the cylinder. Curl the sunlit lip down
     * into each plume and leave openings between banks to reveal the glow. */
    for (x = 0; x < SKY_W; x++) {
        int a = x * ART_TURN / SKY_W;
        int roll = (7 * art_sin(a * 3) + 3 * art_sin(a * 7 + 900)) / Q12;
        int plume = art_noise2(x, 0, 16, SKY_W, 256, 0xE611u) / 15;
        int rim = 29 + roll + plume;
        for (y = 0; y < SKY_H; y++) {
            int altitude = y - roll / 2;
            uint8_t colour = RP(RAMP_STONE, 0);
            if (altitude > 14) colour = RP(RAMP_VAPE, 1);
            if (altitude > 30) colour = RP(RAMP_FLESH, 2);
            if (altitude > 45) colour = RP(RAMP_FLESH, 3);
            if (altitude > 58) colour = RP(RAMP_PEACH, 2);
            if (altitude > 69) colour = RP(RAMP_PEACH, 3);
            if (altitude > 80) colour = RP(RAMP_LAVA, 5);
            if (plume > 3 && y >= rim - plume && y < rim) {
                colour = y < rim - 4 ? RP(RAMP_STONE, 1) : RP(RAMP_FLESH, 2);
                if (y >= rim - 2 && plume > 8) colour = RP(RAMP_FLESH, 4);
            }
            PX(x, y, colour);
        }
    }
    /* The Capital gate faces north (270 degrees). Place the eclipse on
     * that bearing so it appears over the gate on first arrival. */
    img_ellipse(im, 192, 44, 5, 17, RP(RAMP_FLESH, 4));
    img_ellipse(im, 192, 44, 4, 15, RP(RAMP_LAVA, 5));
    img_ellipse(im, 192, 44, 3, 13, RP(RAMP_CANDY, 6));
    img_ellipse(im, 192, 43, 3, 11, RP(RAMP_STONE, 0));
    for (i = 0; i < 6; i++) {
        int cx = i * 43 - 12, cy = 58 + (i * 13 % 7);
        for (x = -9; x <= 9; x++) {
            int crest = cy + (x + 8) * (x + 8) / 49;
            int thick = (9 - art_abs(x)) / 2;
            img_vline(im, cx + x, crest - thick, thick + 1, RP(RAMP_FLESH, 2));
            if (x < 4 && x > -6) PX(cx + x, crest + 1, RP(RAMP_PEACH, 4));
        }
    }
    hills(im, 85, 12, 3, 0x444u, RP(RAMP_FLESH, 3), RP(RAMP_PEACH, 3), 0);
    for (i = 0; i < (int)(sizeof spires / sizeof spires[0]); i++) {
        int cx = spires[i][0], foot = spires[i][1], height = spires[i][2];
        int top = foot - height, shoulder = top + height / 2;
        for (y = top; y < 91; y++) {
            int w = art_clamp((y - top) / 5, 0, 3);
            if (y == shoulder || y == shoulder + 1) w++;
            img_hline(im, cx - w, y, 2 * w + 1, RP(RAMP_STONE, 1));
            if (w > 1) PX(cx - w, y, RP(RAMP_FLESH, 3));
        }
        img_vline(im, cx, shoulder + 3, 4, RP(RAMP_LAVA, 5));
    }
    for (x = 0; x < SKY_W; x++) {
        int ridge = 82 - (art_noise2(x, 0, 16, SKY_W, 256, 0x4E12u) / 16);
        img_vline(im, x, ridge, SKY_H - ridge, RP(RAMP_STONE, 0));
        if (x % 13 < 7) PX(x, ridge, RP(RAMP_BLOOD, 2));
    }
}

/* ---- vape storm ------------------------------------------------------------------------- */
static void bolt(ArtImg *im, int x, int y, int len, uint32_t seed)
{
    ArtRng r;
    int k;
    art_seed(&r, seed);
    for (k = 0; k < len; k++) {
        PX(x, y, PAL_WHITE);
        PX(x + 1, y, PP(PAINT_CYAN, 2));
        PX(x - 1, y, PP(PAINT_MAGENTA, 1));
        y++;
        x += art_range(&r, -1, 1) + ((k % 7 == 3) ? art_range(&r, -2, 2) : 0);
        if (k == len / 2) {
            int bx = x, by = y, j;
            for (j = 0; j < len / 3; j++) {
                PX(bx, by, PP(PAINT_CYAN, 2));
                by++;
                bx += art_range(&r, 0, 2);
            }
        }
    }
}

static void s_vape_storm(ArtImg *im, int f, int n)
{
    uint8_t cols[5];
    int ys[5] = {0, 20, 44, 64, 78};
    int x, y, i;
    (void)n;
    cols[0] = RP(RAMP_VAPE, 0); cols[1] = RP(RAMP_VAPE, 1); cols[2] = RP(RAMP_VAPE, 2);
    cols[3] = RP(RAMP_VAPE, 3); cols[4] = PP(PAINT_MAGENTA, 0);
    gradient(im, cols, ys, 5);
    /* churning swirls */
    for (y = 0; y < 80; y++)
        for (x = 0; x < SKY_W; x++) {
            int v = art_fbm2(x, y, 32, 4, SKY_W, 256, 0x7A90u);
            int sw = art_sin(x * ART_TURN / 64 + y * ART_TURN / 24 + v * 20);
            int s = -1;
            if (v > 150) s = (sw > 2000) ? 4 : 3;
            else if (v > 128 && sw > 3000) s = 3;
            if (v > 175) s = (sw > 0) ? 5 : 4;
            if (s >= 0) {
                if (f == 1) s++;
                PX(x, y, RP(RAMP_VAPE, s));
            }
        }
    /* magenta rims on the cloud undersides */
    for (y = 1; y < 80; y++)
        for (x = 0; x < SKY_W; x++) {
            uint8_t c = GX(x, y), up = GX(x, y - 1);
            if (up >= RP(RAMP_VAPE, 3) && up <= RP(RAMP_VAPE, 6) && c < RP(RAMP_VAPE, 3) && c >= PAL_RAMP(RAMP_VAPE, 0))
                PX(x, y, f == 1 ? PP(PAINT_MAGENTA, 2) : PP(PAINT_MAGENTA, 0));
        }
    /* the town skyline under the storm */
    for (x = 0; x < SKY_W; x++) {
        int bx = x % 32;
        int h = 84 - ((bx < 14) ? 8 + (x / 32 % 3) * 2 : (bx < 24 ? 4 : 0));
        if (bx < 14) h -= 7 - art_abs(bx - 7);          /* pointy roofs */
        for (y = h; y < SKY_H; y++) PX(x, y, RP(RAMP_VAPE, 0));
        if (bx > 3 && bx < 11 && (bx & 1) && x / 32 % 2 == 0) PX(x, 86, f == 1 ? RP(RAMP_CANDY, 7) : RP(RAMP_CANDY, 4));
    }
    for (x = 0; x < SKY_W; x++) PX(x, 88, RP(RAMP_VAPE, 1));
    /* far-off forks of lightning frozen in the clouds (a full-screen flash
     * is left to the renderer: TINT_PURPLE / TINT_NONE pulses) */
    bolt(im, 70, 6, 14, 0xB017u);
    bolt(im, 196, 10, 10, 0xB018u);
    /* glitter in the vapour */
    for (i = 0; i < 24; i++) {
        uint32_t h = art_hash((uint32_t)i, (uint32_t)f, 0x7A91u);
        PX((int)(h % 256u), (int)((h >> 8) % 70u), (i & 1) ? PP(PAINT_MAGENTA, 2) : PP(PAINT_CYAN, 1));
    }
}

/* ---- LV7 skies --------------------------------------------------------------------------- */
/* overcast: a low grey lid in slow bands, a pale seam at the horizon and a row of far dark
 * roofs; the outdoor window of the dark levels */
static void s_overcast(ArtImg *im, int f, int n)
{
    int x, y;
    (void)f; (void)n;
    for (y = 0; y < SKY_H; y++)
        for (x = 0; x < SKY_W; x++) {
            int v = art_fbm2(x, y * 2, 32, 3, SKY_W, 256, 0x0CA57u);
            int base = 255 - y * 130 / SKY_H;          /* lighter toward the horizon */
            PX(x, y, art_ramp_v(RAMP_STEEL, 1, 5, (v * 2 + base) / 3, x, y, 1));
        }
    for (x = 0; x < SKY_W; x++) {
        int bx = x % 24;
        int h = 80 - ((bx < 12) ? 4 + (x / 24 % 4) * 2 - art_abs(bx - 6) / 2 : 0);
        for (y = h; y < SKY_H; y++) PX(x, y, RP(RAMP_STEEL, 0));
    }
}

/* ink: black-blue paper with faint ledger rules, ink drips running down from the top and a
 * pale round stamp seal for a moon; the Ledger's sky */
static void s_ink(ArtImg *im, int f, int n)
{
    int x, y, i;
    (void)f; (void)n;
    for (y = 0; y < SKY_H; y++)
        for (x = 0; x < SKY_W; x++) {
            int v = art_fbm2(x, y, 16, 3, SKY_W, 128, 0x1A2Bu);
            PX(x, y, art_ramp_v(RAMP_STEEL, 0, 2, v * (y + 40) / 140, x, y, 1));
        }
    for (y = 9; y < SKY_H; y += 12)
        for (x = 0; x < SKY_W; x++) if (x & 1) PX(x, y, RP(RAMP_STEEL, 2));
    for (x = 0; x < SKY_W; x += 32) for (y = 0; y < SKY_H; y++) if (y & 1) PX(x, y, RP(RAMP_STEEL, 2));
    for (i = 0; i < 12; i++) {
        uint32_t h = art_hash((uint32_t)i, 1u, 0x1A2Cu);
        int dx = (int)(h % (uint32_t)SKY_W), len = 14 + (int)((h >> 8) % 40u);
        for (y = 0; y < len; y++) PX(dx, y, RP(RAMP_STEEL, 0));
        PX(dx - 1, len, RP(RAMP_STEEL, 0)); PX(dx, len + 1, RP(RAMP_STEEL, 0)); PX(dx + 1, len, RP(RAMP_STEEL, 0));
    }
    /* the seal */
    {
        ArtMat m = art_mat_ramp(RAMP_BONE, 4, 7);
        img_ball(im, 168, 30, 15, 15, &m, 1);
        img_ring(im, 168, 30, 10, 11, RP(RAMP_BONE, 3));
    }
    for (i = 0; i < 30; i++) {
        uint32_t h = art_hash((uint32_t)i, 2u, 0x1A2Du);
        PX((int)(h % (uint32_t)SKY_W), (int)((h >> 8) % 60u), RP(RAMP_BONE, 2 + (int)(i & 1)));
    }
}

/* dusk_lanterns: violet to amber dusk, rows of floating paper lanterns on their strings over a
 * low roofline; the Mingle's sky */
static void s_dusk_lanterns(ArtImg *im, int f, int n)
{
    uint8_t cols[4];
    int ys[4] = {0, 30, 58, 78};
    int x, y, i;
    (void)f; (void)n;
    cols[0] = RP(RAMP_VAPE, 1); cols[1] = RP(RAMP_VAPE, 3); cols[2] = RP(RAMP_PEACH, 4); cols[3] = RP(RAMP_CANDY, 4);
    gradient(im, cols, ys, 4);
    for (y = 0; y < 70; y++)
        for (x = 0; x < SKY_W; x++)
            if (art_fbm2(x, y, 24, 3, SKY_W, 256, 0xD05Cu) > 178) PX(x, y, RP(RAMP_VAPE, 2 + y / 24));
    for (i = 0; i < 26; i++) {
        uint32_t h = art_hash((uint32_t)i, 3u, 0xD05Du);
        int lx = (i * 10 + (int)(h % 7u)) % SKY_W, ly = 14 + (int)((h >> 8) % 44u);
        int r = 3 + (int)((h >> 16) % 3u);
        ArtMat m = (i & 1) ? art_mat_ramp(RAMP_CANDY, 3, 7) : art_mat_ramp(RAMP_BLOOD, 3, 7);
        for (y = 0; y < ly - r; y += 2) PX(lx, y, RP(RAMP_VAPE, 0));
        img_ball(im, lx, ly, r, r + 1, &m, 0);
        PX(lx, ly - r - 1, RP(RAMP_VAPE, 0));
        PX(lx, ly + r + 2, RP(RAMP_CANDY, 6));
    }
    for (x = 0; x < SKY_W; x++) {
        int bx = x % 20;
        int h = 82 - ((bx < 14) ? 5 - art_abs(bx - 7) / 2 : 0) - (x / 20 % 3);
        for (y = h; y < SKY_H; y++) PX(x, y, RP(RAMP_VAPE, 0));
        if (bx > 2 && bx < 6 && ((x / 20) & 1)) PX(x, h + 5, RP(RAMP_CANDY, 6));
    }
}

const ArtSkyDef art_skies[] = {
    {SKY_PASTEL_DAY, "pastel_day", 1, 1, DOOMO_ANIM_LOOP, s_pastel_day},
    {SKY_SUNSET, "sunset", 1, 1, DOOMO_ANIM_LOOP, s_sunset},
    {SKY_NIGHT_STARS, "night_stars", 1, 1, DOOMO_ANIM_LOOP, s_night},
    {SKY_HELL, "hell", 1, 1, DOOMO_ANIM_LOOP, s_hell},
    {SKY_VAPE_STORM, "vape_storm", 1, 1, DOOMO_ANIM_LOOP, s_vape_storm},
    {SKY_OVERCAST, "overcast", 1, 1, DOOMO_ANIM_LOOP, s_overcast},
    {SKY_INK, "ink", 1, 1, DOOMO_ANIM_LOOP, s_ink},
    {SKY_DUSK_LANTERNS, "dusk_lanterns", 1, 1, DOOMO_ANIM_LOOP, s_dusk_lanterns},
};
const int art_skies_n = (int)(sizeof art_skies / sizeof art_skies[0]);

/* Field textures, generated once at boot from the game palette so the
 * GS field keeps the art direction of the indexed field. Terrain uses the
 * palette colours directly. Building materials are light neutral detail
 * (0x80 = no change) that the vertex colour tints with a palette paint. */
#include <string.h>
#include "f3_tex.h"
#include "doomo/palette.h"
#include "doomo/font.h"

static uint32_t buf[128*128];

static uint32_t hash(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x;
}
static int noise(int x, int y, int seed) { return (int)(hash((uint32_t)x*73856093u ^ (uint32_t)y*19349663u ^ (uint32_t)seed) & 255); }
/* Smooth value noise with a wrapping period. */
static int vnoise(int x, int y, int cell, int period, int seed)
{
    int cx = x / cell, cy = y / cell, fx = x % cell, fy = y % cell, n = period / cell;
    int a = noise(cx % n, cy % n, seed), b = noise((cx+1) % n, cy % n, seed);
    int c = noise(cx % n, (cy+1) % n, seed), d = noise((cx+1) % n, (cy+1) % n, seed);
    int top = a*(cell-fx) + b*fx, bot = c*(cell-fx) + d*fx;
    return (top*(cell-fy) + bot*fy) / (cell*cell);
}

void f3_rgb(uint8_t index, int out[3])
{
    uint16_t c = doomo_palette[index];
    out[0] = (c & 31) << 3 | (c & 31) >> 2;
    out[1] = ((c >> 5) & 31) << 3 | ((c >> 5) & 31) >> 2;
    out[2] = ((c >> 10) & 31) << 3 | ((c >> 10) & 31) >> 2;
}
static uint32_t pack(int r, int g, int b, int a)
{
    r = r < 0 ? 0 : r > 255 ? 255 : r;
    g = g < 0 ? 0 : g > 255 ? 255 : g;
    b = b < 0 ? 0 : b > 255 ? 255 : b;
    a = a < 0 ? 0 : a > 128 ? 128 : a;
    return (uint32_t)r | (uint32_t)g << 8 | (uint32_t)b << 16 | (uint32_t)a << 24;
}
/* Blend two palette entries by t/256, then scale (128 = as is). */
static uint32_t mix(uint8_t p, uint8_t q, int t, int light, int a)
{
    int x[3], y[3];
    f3_rgb(p, x); f3_rgb(q, y);
    return pack(((x[0]*(256-t) + y[0]*t) >> 8) * light >> 7,
                ((x[1]*(256-t) + y[1]*t) >> 8) * light >> 7,
                ((x[2]*(256-t) + y[2]*t) >> 8) * light >> 7, a);
}
#define R(r,s) PAL_RAMP(RAMP_##r, s)

static void grass(int w)
{
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int big = vnoise(x, y, 16, w, 1), fine = noise(x, y, 2);
        /* Keep the ground calmer than the sprites. Broad, tiled colour
         * patches survive minification, with blades only a shade apart. */
        int blade = noise(x, y/3, 3) > 241;
        int t = 40 + big/2 + vnoise(x,y,8,w,27)/5 + fine/10;
        uint32_t c = mix(R(GRASS,3), R(GRASS,5), t, 109 + (fine & 7), 128);
        if (blade) c = mix(R(GRASS,4), R(GRASS,5), fine, 118, 128);
        buf[y*w+x] = c;
    }
}
static void paving(int w)
{
    /* Staggered slabs, two courses per tile, with worn joints. */
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int row = y / (w/4), sx = (x + (row & 1) * (w/4)) % w;
        int joint = (y % (w/4)) == 0 || (sx % (w/2)) == 0;
        int slab = noise(sx / (w/2), row, 4);
        int fine = noise(x, y, 5);
        uint32_t c = mix(R(PEACH,5), R(PEACH,6), 120 + slab/3 + fine/8, 124, 128);
        if (joint) c = mix(R(PEACH,3), R(PEACH,4), 112 + fine/3, 118, 128);
        else if (y % (w/4)==1 || sx % (w/2)==1)
            c = mix(R(PEACH,6), R(BONE,7), 92, 128, 128);
        else if (y % (w/4)==w/4-1 || sx % (w/2)==w/2-1)
            c = mix(R(PEACH,4), R(PEACH,5), 164, 125, 128);
        buf[y*w+x] = c;
    }
}
static void gravel(int w)
{
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int n = noise(x, y, 6), m = vnoise(x, y, 4, w, 7);
        uint32_t c = mix(R(STONE,4), R(STONE,6), m, 128, 128);
        if (n > 200) c = mix(R(STONE,6), R(BONE,7), n - 200, 128, 128);
        if (n < 40) c = mix(R(STONE,3), R(STONE,4), n * 4, 128, 128);
        buf[y*w+x] = c;
    }
}
static void soil(int w)
{
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int n = noise(x, y, 8), m = vnoise(x, y, 8, w, 9);
        uint32_t c = mix(R(PEACH,5), R(WOOD,6), m, 120 + (n & 15), 128);
        if (n > 240) c = mix(R(BONE,6), R(BONE,6), 0, 120, 128);
        buf[y*w+x] = c;
    }
}
static void sand(int w)
{
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int n = noise(x, y, 10), m = vnoise(x, y, 8, w, 11);
        buf[y*w+x] = mix(R(PEACH,5), R(BONE,6), m, 122 + (n & 7), 128);
    }
}
static void water(int w)
{
    /* Soft highlights on alpha; the colour is mostly from the vertex. */
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int m = vnoise(x, y, 8, w, 12), n = vnoise(x*2 % w, y, 4, w, 13);
        int crest = (m > 170 && n > 120) ? 60 : 0;
        int v = 112 + m / 8 + crest;
        buf[y*w+x] = pack(v, v + 4, v + 8, 52 + m / 6 + crest / 2);
    }
}
static void neutral(int w, int seed, int amount)
{
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int v = 128 + ((vnoise(x, y, 8, w, seed) - 128) * amount >> 8) + ((noise(x, y, seed) - 128) * amount >> 9);
        buf[y*w+x] = pack(v, v, v, 128);
    }
}
static void planks(int w)
{
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int board = y / (w/8), grain = noise(x/6, y, 14) / 10 + vnoise(x, board*8, 16, w, 15) / 8;
        int v = 112 + grain;
        if (y % (w/8) == 0) v = 84;
        if ((x + board*23) % w == 0) v = 90;
        buf[y*w+x] = pack(v, v, v, 128);
    }
}
static void shingles(int w)
{
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int row = y / (w/8), sx = (x + (row & 1) * (w/16)) % w;
        int fy = y % (w/8), v = 124 + (noise(sx / (w/8), row, 16) & 15) - fy;
        if (sx % (w/8) == 0) v -= 21;
        if (fy == w/8 - 1) v -= 34;
        else if (!fy) v -= 12;
        else if (fy == w/8-2) v += 14;
        buf[y*w+x] = pack(v, v, v, 128);
    }
}
static void stone_wall(int w)
{
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int row = y / (w/4), sx = (x + (row & 1) * (w/6)) % w;
        int v = 118 + (noise(sx / (w/3), row, 17) & 31) - 8 + (noise(x, y, 18) & 7);
        if (y % (w/4) < 2 || sx % (w/3) < 2) v = 78;
        buf[y*w+x] = pack(v, v, v, 128);
    }
}
static void leaves(int w)
{
    /* Clumps of round leaves; alpha 0 between them for cut-out cards. */
    /* Only the cutout edges test alpha. The same texture wraps on solid
     * crowns and hedges, where zero RGB used to leave black holes. Give
     * those transparent texels a continuous, shadowed green underlayer. */
    for (int y=0; y<w; ++y) for (int x=0; x<w; ++x)
        buf[y*w+x] = mix(R(MINT,3), R(GRASS,5), vnoise(x,y,8,w,42), 108, 0);
    for (int i = 0; i < 260; ++i) {
        int cx = noise(i, 0, 19) % w, cy = noise(i, 1, 19) % w, r = 3 + noise(i, 2, 19) % 4;
        int shade = noise(i, 3, 19);
        int d2 = (cx - w/2)*(cx - w/2) + (cy - w/2)*(cy - w/2);
        if (d2 > (w/2 - 4)*(w/2 - 4)) continue;
        for (int y = -r; y <= r; ++y) for (int x = -r; x <= r; ++x) {
            if (x*x + y*y > r*r) continue;
            int px = (cx + x + w) % w, py = (cy + y + w) % w;
            int lit = 109 - (y * 4) + (shade & 15);
            buf[py*w+px] = mix(R(GRASS,4), R(GRASS,5), shade, lit, 128);
        }
    }
}
static void bark(int w)
{
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int v = 104 + vnoise(x*3 % w, y, 4, w, 20) / 6 + (noise(x, y/4, 21) & 15);
        buf[y*w+x] = pack(v, v, v, 128);
    }
}
static void glass(int w)
{
    /* Sky reflection, a bright diagonal streak and a white glazing bar. */
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        uint32_t c = mix(R(SKY,6), R(SKY,3), y * 256 / w, 128, 128);
        if (((x + y) % w) > w/2 && ((x + y) % w) < w/2 + w/8) c = mix(R(SKY,7), R(BONE,7), 128, 132, 128);
        if (x < 2 || y < 2 || x >= w-2 || y >= w-2 || (x >= w/2-1 && x <= w/2) || (y >= w/2-1 && y <= w/2))
            c = mix(R(BONE,7), R(BONE,7), 0, 128, 128);
        buf[y*w+x] = c;
    }
}
static void radial(int w, int soft, int white)
{
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int dx = 2*x - w + 1, dy = 2*y - w + 1;
        int d = dx*dx + dy*dy, r2 = w*w;
        int a = d >= r2 ? 0 : 128 * (r2 - d) / r2;
        if (!soft && a > 0) a = a > 40 ? 128 : a * 3;
        buf[y*w+x] = white ? pack(255, 255, 255, a) : pack(a, a, a, a);
    }
}
static void cloud(int w)
{
    for (int y = 0; y < w/2; ++y) for (int x = 0; x < w; ++x) {
        int dx = 2*x - w, dy = 4*y - w;
        int d = 256 - (dx*dx + dy*dy) * 256 / (w*w);
        int n = vnoise(x, y, 8, w, 22);
        int a = d + n - 190;
        a = a < 0 ? 0 : a > 128 ? 128 : a;
        int v = 220 + n / 8 - y * 40 / w;
        buf[y*w+x] = pack(v, v, v + 6, a);
    }
}
/* The sign atlas (128x128): the park's four words in 2x text, one
 * 16-texel row each (rows 0-63, as before), then the town's kit signs
 * in 1x text, two 64-texel columns of 8-texel rows (rows 64-127). */
static const char *const sign_words[F3_SIGN_WORDS] = {
    "HOME", "LAB", "MARKET", "MUSIC",
    "BAKERY", "CLINIC", "PARKS", "STORES", "TOWN HALL", "TEA ROOM", "BOATHOUSE", "LAUNDRY",
    "CAFE", "FERRY", "ST CUDDLES", "FARM", "SURVEY HUT", "WASH HOUSE", "MILL", "BOAT SHED"
};
int f3_sign_word(const char *name)
{
    for (int k = 0; k < F3_SIGN_WORDS; ++k) if (name && *name && !strcmp(name, sign_words[k])) return k;
    return -1;
}
/* Texel box of a word: x0, y0, x1, y1 (exclusive). */
void f3_sign_box(int word, int box[4])
{
    int len = word >= 0 && word < F3_SIGN_WORDS ? (int)strlen(sign_words[word]) : 0;
    if (word < 4) {
        box[0] = (128 - len * 12) / 2; box[1] = word * 16; box[2] = 128 - box[0]; box[3] = box[1] + 16;
    } else {
        int i = word - 4, cx = (i & 1) * 64;
        box[0] = cx + (64 - len * 6) / 2; box[1] = 64 + (i >> 1) * 8; box[2] = cx + 64 - (64 - len * 6) / 2; box[3] = box[1] + 8;
    }
}
static void signs(int w, int h)
{
    for (int i = 0; i < w*h; ++i) buf[i] = mix(R(MINT,1), R(MINT,1), 0, 128, 128);
    for (int k = 0; k < F3_SIGN_WORDS; ++k) {
        const char *s = sign_words[k];
        int box[4], scale = k < 4 ? 2 : 1;
        f3_sign_box(k, box);
        for (int i = 0; s[i]; ++i) {
            const uint8_t *g = doomo_font[s[i] - FONT_FIRST];
            for (int col = 0; col < 5; ++col) for (int row = 0; row < 8; ++row)
                if (g[col] & (1u << row))
                    for (int a = 0; a < scale * scale; ++a) {
                        int px = box[0] + i*6*scale + col*scale + a % scale, py = box[1] + row*scale + a / scale;
                        if (px >= 0 && px < w && py < h) buf[py*w+px] = mix(R(BONE,7), R(BONE,7), 0, 128, 128);
                    }
        }
    }
}

static void tuft(int w)
{
    /* A clump of blades rising from the bottom edge, with a few clover
     * flowers, for camera-facing cards near the walker. */
    memset(buf, 0, (size_t)w*w*4);
    for (int b = 0; b < 14; ++b) {
        int x0 = 4 + noise(b, 0, 30) % (w - 8), h = w/2 + noise(b, 1, 30) % (w/2 - 2);
        int lean = (noise(b, 2, 30) % 9) - 4, shade = noise(b, 3, 30);
        for (int y = 0; y < h; ++y) {
            int x = x0 + lean * y / h, py = w - 1 - y;
            int width = y < h/2 ? 2 : 1;
            for (int k = 0; k < width; ++k) if (x + k >= 0 && x + k < w)
                buf[py*w + x + k] = mix(R(GRASS,4), R(GRASS,7), y * 200 / h + (shade & 31), 128, 128);
        }
    }
    if (noise(0, 9, 31) & 1) for (int k = 0; k < 2; ++k) {
        int cx = 8 + k * 14, cy = w/3 + k * 3;
        for (int y = -2; y <= 2; ++y) for (int x = -2; x <= 2; ++x)
            if (x*x + y*y <= 4) buf[(cy+y)*w + cx + x] = mix(R(BONE,7), R(CANDY,6), (x+y+4)*20, 128, 128);
    }
}

typedef void (*Gen)(int);
void f3_tex_init(void)
{
    static const struct { int w, h; Gen gen; } spec[F3T_COUNT] = {
        [F3T_GRASS] = {64, 64, grass}, [F3T_PAVE] = {64, 64, paving},
        [F3T_GRAVEL] = {32, 32, gravel}, [F3T_SOIL] = {32, 32, soil},
        [F3T_SAND] = {32, 32, sand}, [F3T_WATER] = {64, 64, water},
        [F3T_PLASTER] = {32, 32, 0}, [F3T_WOOD] = {64, 64, planks},
        [F3T_ROOF] = {64, 64, shingles}, [F3T_STONE] = {64, 64, stone_wall},
        [F3T_LEAF] = {64, 64, leaves}, [F3T_BARK] = {32, 32, bark},
        [F3T_GLASS] = {32, 32, glass}, [F3T_BLOB] = {32, 32, 0},
        [F3T_GLOW] = {32, 32, 0}, [F3T_CLOUD] = {64, 32, 0},
        [F3T_SIGN] = {128, 128, 0}, [F3T_RES0] = {32, 64, 0}, [F3T_RES1] = {32, 64, 0}, [F3T_TUFT] = {32, 32, tuft},
        [F3T_CROWD] = {F3_CROWD_W, F3_CROWD_H, 0},
    };
    for (int i = 0; i < F3T_COUNT; ++i) {
        int w = spec[i].w, h = spec[i].h;
        memset(buf, 0, sizeof buf);
        if (spec[i].gen) spec[i].gen(w);
        else if (i == F3T_PLASTER) neutral(w, 23, 40);
        else if (i == F3T_BLOB) radial(w, 1, 0);
        else if (i == F3T_GLOW) radial(w, 1, 1);
        else if (i == F3T_CLOUD) cloud(w);
        else if (i == F3T_SIGN) signs(w, h);
        f3b_upload(i, (unsigned)w, (unsigned)h, buf);
    }
}

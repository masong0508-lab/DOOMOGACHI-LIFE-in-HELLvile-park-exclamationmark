/* Field textures, generated once at boot from the game palette so the
 * GS field keeps the art direction of the indexed field. Terrain uses the
 * palette colours directly. Building materials are neutral detail that the
 * vertex colour tints with a palette paint: 0x80 shows the paint at half
 * its brightness, so a sunlit wall sits near 0xd0 (Dec 24, 2026; the
 * designs follow the PS1 field's, at twice the detail). */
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

static int iabs(int v) { return v < 0 ? -v : v; }
/* Building detail: 128 = the paint as it is under full light. */
static uint32_t grey(int v) { v = v * 7 / 4; return pack(v, v, v, 128); }
/* One mason's unit (a slab, brick or tile) of wx x wy texels: the shade of
 * a texel by its place. Lit along the top and left edge, dark along the
 * bottom and right, and a joint round it. e = the edge's width. */
static int bevel(int fx, int fy, int wx, int wy, int e, int lit, int shade, int joint)
{
    if (fx >= wx - e || fy >= wy - e) return -joint;
    if (fx < e || fy < e) return lit;
    if (fx >= wx - 2*e || fy >= wy - 2*e) return -shade;
    return 0;
}

static void grass(int w)
{
    /* Broad patches (they survive the small mip levels), then blades in
     * layers, dark at the foot and pale at the tip, and a few clovers. */
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int big = vnoise(x, y, w/2, w, 1) * 5 + vnoise(x, y, w/8, w, 31) * 3, fine = noise(x, y, 2);
        uint32_t c = mix(R(GRASS,4), R(GRASS,6), 24 + big / 12, 94 + (fine >> 5) + vnoise(x, y, 4, w, 32) / 28, 128);
        for (int k = 0; k < 7; ++k) {
            int by = (y + k) & (w - 1), bx = (x + ((k * (noise(by, k, 6) & 1)) >> 1)) & (w - 1);
            int h = noise(bx, by, 3);
            if (h > 232 && k <= 3 + (h & 3))
                c = mix(R(GRASS,4), R(GRASS,6), 40 + k * 34, k ? 92 + k * 4 : 80, 128);
        }
        buf[y*w+x] = c;
    }
    for (int i = 0; i < 9; ++i) {
        int cx = noise(i, 1, 9) % w, cy = noise(i, 2, 9) % w;
        for (int k = 0; k < 4; ++k)
            buf[((cy + (k >> 1)) % w) * w + (cx + (k & 1)) % w] = mix(R(BONE,7), R(PEACH,6), k * 60, 112, 128);
    }
}
static void paving(int w)
{
    /* Flagstones in four courses of three widths, worn and pitted. */
    static const uint8_t at[4][4] = {{0, 20, 44, 64}, {10, 32, 52, 74}, {0, 26, 42, 64}, {14, 36, 58, 78}};
    int f = w / 64, course = w / 4;
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int row = y / course, xx = x < at[row][0] * f ? x + w : x, k = 0;
        while (k < 2 && xx >= at[row][k + 1] * f) ++k;
        int slab = noise(k, row, 4), wear = vnoise(x, y, w/8, w, 5), fine = noise(x, y, 7);
        int v = 96 + slab / 14 + wear / 16 + vnoise(x, y, 4, w, 28) / 32 + (fine >> 6)
                + bevel(xx - at[row][k] * f, y % course, (at[row][k + 1] - at[row][k]) * f, course, 1, 9, 5, 34);
        if (fine > 250) v -= 10;
        buf[y*w+x] = mix(R(BONE,5), R(BONE,7), 60 + slab / 2, v, 128);
    }
}
static void setts(int w)
{
    /* Rounded stones in staggered courses. */
    int u = w / 8;
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int row = y / u, sx = (x + (row & 1) * u / 2 + (row * 3 & 7)) % w, fx = sx % u, fy = y % u;
        int stone = noise(sx / u, row, 6), ex = iabs(2 * fx - u + 2) * 16 / u, ey = iabs(2 * fy - u + 2) * 16 / u;
        int round = ex * ex * ex / 160 + ey * ey * ey / 160, fine = noise(x, y, 8);
        int v = 106 + stone / 12 - round - (fx + fy) * 12 / u + (fine >> 5);
        if (round > 28) v = 56 + (fine >> 5);
        buf[y*w+x] = mix(R(STONE,6), R(BONE,6), stone / 2, v, 128);
    }
}
static void soil(int w)
{
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int m = vnoise(x, y, 8, w, 9), clod = vnoise(x, y, 4, w, 8), fine = noise(x, y, 12);
        uint32_t c = mix(R(PEACH,5), R(WOOD,6), m, 92 + clod / 9 + (fine >> 6), 128);
        if (fine > 250) c = mix(R(BONE,5), R(BONE,6), fine, 108, 128);
        buf[y*w+x] = c;
    }
}
static void sand(int w)
{
    /* Low ripples running across, bent by slow noise. */
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int m = vnoise(x, y, 16, w, 11), r = (y * 8 + (vnoise(x, y, 32, w, 10) >> 1)) & 63;
        buf[y*w+x] = mix(R(BONE,5), R(BONE,7), 60 + m / 2, 98 + (r < 32 ? r : 63 - r) / 4 + (noise(x, y, 13) >> 5), 128);
    }
}
static void water(int w)
{
    /* Long swells with thin bright crests, broken along their length; the
     * crests cover more, so the floor shows between them. */
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int bend = vnoise(x, y, w/2, w, 12) / 8 + vnoise(x, y, w/4, w, 34) / 12;
        int r = (y + bend) % (w/4) * 64 / w, broken = vnoise(x, y, w/8, w, 13), low = vnoise(x, y, w/4, w, 35);
        int crest = r == 7 || r == 8 ? 110 : r == 6 || r == 9 ? 50 : 0;
        crest = broken > 124 ? crest * (broken > 174 ? 50 : broken - 124) / 50 : 0;
        int v = 92 + low / 8 + crest;
        buf[y*w+x] = pack(v * 13 / 16 + crest / 4, v + 4, v, 66 + low / 14 + crest / 2);
    }
}
static void plaster(int w)
{
    /* Trowelled lime: slow clouds, fine strokes, a hairline crack. */
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int v = 117 + vnoise(x, y, w/2, w, 23) / 24 + vnoise(x, y, 8, w, 24) / 40 + (noise(x >> 2, y, 25) >> 6);
        if (iabs(vnoise(x, y, w/4, w, 26) - 128) < 2 && vnoise(x, y, w/2, w, 27) > 158) v -= 10;
        buf[y*w+x] = grey(v);
    }
}
static void planks(int w)
{
    /* Lapped boards: a lit upper edge, the lap's shadow below, butt
     * joints with nails, and grain that runs along the board. */
    int u = w / 8;
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int board = y / u, fy = y % u, xs = (x + board * 41) % w;
        int grain = (vnoise(x, board * u, w/4, w, 14) >> 5) + (noise((x + noise(y, 1, 29) % 16) >> 4, y, 15) >> 4) - 10;
        int v = 114 + (noise(board, 0, 13) >> 5) + grain;
        if (fy < u/8) v += 8;
        else if (fy >= u - u/8) v = 66;
        else if (fy >= u - u/4) v -= 14;
        if (xs == 0 && fy < u - u/8) v -= 34;
        if ((xs == 3 || xs == w - 4) && (fy == u/3 || fy == u*2/3)) v -= 30;
        buf[y*w+x] = grey(v);
    }
}
static void tiles(int w)
{
    /* Plain tiles: rounded tails, each lapping the next course. */
    int u = w / 8;
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int row = y / u, sx = (x + (row & 1) * u/2) % w, fx = sx % u, fy = y % u;
        int tone = noise(sx / u, row, 16) >> 3, side = iabs(2 * fx - u + 1), v = 98 + tone + fy * 18 / u + (noise(x, y, 30) >> 6);
        if (fx == u - 1) v -= 30;
        if (fx == 0) v += 5;
        if (fy < u/8) v = 66 + (tone >> 1);                 /* under the course above */
        else if (fy < u/4) v -= 14;
        if (fy >= u - 1 - side * side / (3 * u)) v -= 4;
        if (fy + side * side * 2 / (3 * u) >= u + u/3) v = 68;   /* the tail's round corners */
        buf[y*w+x] = grey(v);
    }
}
static void stone_wall(int w)
{
    /* Coursed blocks, twice as long as they are high. */
    int u = w / 8;
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int row = y / u, sx = (x + (row & 1) * u) % w, k = sx / (2 * u);
        int v = 104 + (noise(k, row, 17) >> 3) + (noise(x, y, 18) >> 5) + vnoise(x, y, 4, w, 33) / 32
                + bevel(sx % (2 * u), y % u, 2 * u, u, 1, 9, 6, 42);
        buf[y*w+x] = grey(v);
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
    /* Dark clumps first, then smaller, paler leaves over them, each lit at
     * the top left with a dark lower rim. */
    for (int i = 0; i < 620; ++i) {
        int cx = noise(i, 0, 19) % w, cy = noise(i, 1, 19) % w;
        int r = i < 150 ? 7 + (noise(i, 2, 19) & 3) : 3 + (noise(i, 2, 19) & 3), shade = i * 210 / 620 + (noise(i, 3, 19) >> 3);
        int d2 = (cx - w/2)*(cx - w/2) + (cy - w/2)*(cy - w/2);
        if (d2 > (w/2 - 9)*(w/2 - 9)) continue;
        for (int y = -r; y <= r; ++y) for (int x = -r; x <= r; ++x) {
            int e = x*x + y*y;
            if (e > r*r + 1) continue;
            int v = 88 + i / 26 - (x + y) * 18 / r;
            if (e > (r-1)*(r-1) && x + y > 0) v -= 20;
            buf[((cy + y + w) % w) * w + (cx + x + w) % w] = mix(R(GRASS,3), R(GRASS,6), shade, v, 128);
        }
    }
}
static void bark(int w)
{
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x)
        buf[y*w+x] = grey(88 + vnoise(x*4 % w, y >> 1, 4, w, 20) / 5 + (noise(x, y >> 2, 21) >> 4) - ((x & 7) == 0 ? 20 : 0));
}
/* A sash: a cream frame, four panes that hold the sky above and a dim
 * room below, one slanting glint. lit: the room's lamp in the evening, a
 * curtain at each side and dark bars. A lit pane is drawn at twice its
 * brightness (light()'s emitters), so its texels are half. */
static void glass_pane(int w, int lit)
{
    int h = w / 2, f = w / 16, bar = w / 32;
    for (int y = 0; y < w; ++y) for (int x = 0; x < w; ++x) {
        int fx = x % h, fy = y % h, frame = x < f || y < f || x >= w - f || y >= w - f ||
                 fx < bar || fx >= h - bar || fy < bar || fy >= h - bar;
        uint32_t c;
        if (lit) {
            int d = iabs(2 * x - w) * 24 / w + iabs(2 * y - w) * 16 / w, fold = (x < w/4 || x >= w - w/4) ? 14 + (x / 2 % 3) * 7 : 0;
            c = pack(128 - d / 3 - fold / 2, 104 - d - fold, 58 - d - fold / 2, 128);
            if (frame) c = pack(52, 38, 34, 128);
        } else {
            c = mix(R(SKY,5), R(SKY,1), y * 280 / w, 100, 128);
            if (x + y > w * 5 / 8 && x + y < w * 7 / 8) c = mix(R(SKY,7), R(SKY,4), y * 256 / w, 106, 128);
            if (frame) c = mix(R(BONE,6), R(BONE,7), 160, 104 + (x < f / 2 || y < f / 2 ? 6 : 0), 128);
            else if (y < f + f / 2) c = mix(R(SKY,2), R(SKY,1), 128, 92, 128);
        }
        buf[y*w+x] = c;
    }
}
static void glass(int w) { glass_pane(w, 0); }
/* The windows' other picture, sent when the evening starts or ends. */
static int glass_lit;
void f3_tex_evening(int lit)
{
    if (lit == glass_lit) return;
    glass_lit = lit;
    glass_pane(64, lit);
    f3b_upload(F3T_GLASS, 64, 64, buf);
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
    glass_lit = 0;
    static const struct { int w, h; Gen gen; } spec[F3T_COUNT] = {
        [F3T_GRASS] = {128, 128, grass}, [F3T_PAVE] = {128, 128, paving},
        [F3T_GRAVEL] = {128, 128, setts}, [F3T_SOIL] = {64, 64, soil},
        [F3T_SAND] = {64, 64, sand}, [F3T_WATER] = {64, 64, water},
        [F3T_PLASTER] = {64, 64, plaster}, [F3T_WOOD] = {128, 128, planks},
        [F3T_ROOF] = {128, 128, tiles}, [F3T_STONE] = {128, 128, stone_wall},
        [F3T_LEAF] = {128, 128, leaves}, [F3T_BARK] = {64, 64, bark},
        [F3T_GLASS] = {64, 64, glass}, [F3T_BLOB] = {32, 32, 0},
        [F3T_GLOW] = {32, 32, 0}, [F3T_CLOUD] = {64, 32, 0},
        [F3T_SIGN] = {128, 128, 0}, [F3T_RES0] = {32, 64, 0}, [F3T_RES1] = {32, 64, 0}, [F3T_TUFT] = {32, 32, tuft},
        [F3T_CROWD] = {F3_CROWD_W, F3_CROWD_H, 0},
    };
    for (int i = 0; i < F3T_COUNT; ++i) {
        int w = spec[i].w, h = spec[i].h;
        memset(buf, 0, sizeof buf);
        if (spec[i].gen) spec[i].gen(w);
        else if (i == F3T_BLOB) radial(w, 1, 0);
        else if (i == F3T_GLOW) radial(w, 1, 1);
        else if (i == F3T_CLOUD) cloud(w);
        else if (i == F3T_SIGN) signs(w, h);
        f3b_upload(i, (unsigned)w, (unsigned)h, buf);
    }
}

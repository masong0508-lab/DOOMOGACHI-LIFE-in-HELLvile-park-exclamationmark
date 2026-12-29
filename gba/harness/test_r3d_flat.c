/* Run the cartridge's floors and ceilings (r3d_loops.s r3d_boundary_flat and
 * both pixel kernels of r3d_px.s) in mGBA. Every byte of the page is compared
 * with a scalar oracle, for whole frames of runs: planes seen for the first
 * time and again, more planes than there are records, moving planes between
 * two height steps, odd and even horizons, runs of every length that start on
 * either row of a sample, average-colour blocks and rows under the display's
 * panels or behind a near character. A second part measures how far any sharp sample lies from the exact
 * perspective of its place.
 *
 * cc -std=gnu99 -O2 -Wall -Wextra test_r3d_flat.c -lmgba -lm -o test_r3d_flat
 * test_r3d_flat BASE.gba BASE.nm NEW.gba NEW.nm [--require-faster]
 * The same ROM twice runs the pixel checks without a speed comparison. */
#include "test_r3d.h"
#include <math.h>

#define TEX    0x06014000u
#define CM     (TEX + 4096u)
#define ROWTAB (CM + 4096u)                 /* 32 pointers: light -16..15 */
#define ROWS   (ROWTAB + 64u)
#define CTX    0x02001000u
#define TABLE  0x02002000u                  /* 288 records' addresses */
#define RECORDS_A (TABLE + 288u * 4u)
#define PLANE_BYTES 176u
#define RECORDS_B (RECORDS_A + 5u * PLANE_BYTES + 64u)
#define RECORDS_END (RECORDS_B + 12u * PLANE_BYTES)
#define KROWS 256

typedef struct Frame {
    int ez4, hor;
    uint32_t far, k[KROWS + 16];            /* k[8 + m]: distance factor of row m from the horizon */
    int32_t latx, laty;
    uint8_t fade[128];
} Frame;
typedef struct Run {
    int z4, y0, y1, light, cover0, cover1, hole0, hole1;
    uint32_t u0, v0;
    int32_t rdx, rdy;
    unsigned x, page, tex;
} Run;
typedef struct Syms { uint32_t flat, fl, rowk, plane; } Syms;

static uint32_t seed = 0x26318f51u;
static uint32_t rnd(void)
{ seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
static int range(int lo, int hi) { return lo + (int)(rnd() % (unsigned)(hi - lo + 1)); }
static int32_t asr(uint32_t v, int n) { return (int32_t)v >> n; }
static uint8_t average(unsigned id) { return (uint8_t)(17u + id * 5u); }
static unsigned lit(int light) { return (unsigned)(light < 1 ? 1 : light); }

static void put(uint8_t *out, unsigned x, int y, unsigned px, unsigned left, unsigned right)
{
    for (unsigned i = 0; i < px; ++i) out[(unsigned)y * W + x + i] = (uint8_t)(i < px / 2u ? left : right);
}

/* The full kernel: light and distance every 16 rows counted from the run's
 * far end, texture coordinates exact every fourth row and linear between. */
static void oracle_full(uint8_t *out, const Frame *f, const Run *r, int y0, int y1)
{
    int e = f->ez4 - r->z4, up = e < 0, n = y1 - y0, y = y0;
    int m = up ? f->hor - y0 - 1 : y0 - f->hor, step = up ? -1 : 1;
    uint32_t hd4 = (uint32_t)(up ? -e : e), a, b, hd;
    const uint32_t *k = f->k + 8;
    if (hd4 > 0x3fffu) hd4 = 0x3fffu;
    if (m < 0) m = 0;
    if (m > 255) m = 255;
    a = (uint32_t)asr((uint32_t)r->rdx * hd4, 10);
    b = (uint32_t)asr((uint32_t)r->rdy * hd4, 10);
    hd = (hd4 >> 4) + 1u;
    while (n) {
        int group = (n - 1) % 16 + 1, done = 0;
        uint32_t d = (k[m] >> 8) * hd, u = r->u0 + k[m] * a, v = r->v0 + k[m] * b;
        unsigned light = lit(r->light - f->fade[d >> 13 > 127u ? 127u : d >> 13]);
        while (done < group) {
            int block = d <= f->far && (n & 3) == 0 ? 4 : 1;
            int32_t du = 0, dv = 0;
            if (block == 4) {
                uint32_t dk = (uint32_t)asr(k[m + 4 * step] - k[m], 2);
                du = (int32_t)(dk * a);
                dv = (int32_t)(dk * b);
            }
            for (int j = 0; j < block; ++j) {
                unsigned p = d > f->far ? average(r->tex) : texel((v >> 26) * 64u + (u >> 26));
                put(out, r->x, y, 2, mapped(p, light), mapped(p, light));
                ++y; ++done; --n; m += step;
                if (block == 4) { u += (uint32_t)du; v += (uint32_t)dv; }
                else if (n && done < group) { u = r->u0 + k[m] * a; v = r->v0 + k[m] * b; }
            }
        }
    }
}

/* What the sharp kernel knows of eight rows of a plane. */
typedef struct Block { uint32_t kh, next, side; int fade, plain; } Block;
static Block plane_block(const Frame *f, int e, int b)
{
    const uint32_t *k = f->k + 8 - (f->hor & 1);
    uint32_t hd4 = (uint32_t)(e < 0 ? -e : e), d;
    Block r;
    if (hd4 > 0x3fffu) hd4 = 0x3fffu;
    r.kh = ((k[b * 8] >> 3) * hd4) >> 7;
    r.next = ((k[b * 8 + 8] >> 3) * hd4) >> 7;
    d = (k[b * 8 + 4] >> 8) * ((hd4 >> 4) + 1u);
    r.fade = f->fade[d >> 13 > 127u ? 127u : d >> 13];
    r.plain = b == 0 || d > f->far;
    r.side = ((uint32_t)(asr(d * (uint32_t)f->latx, 13) & ~1) << 16) + (uint32_t)asr(d * (uint32_t)f->laty, 13);
    r.side = (r.side & ~31u) | (unsigned)r.fade | (r.plain ? 16u : 0u);
    return r;
}
/* u in the top half, v in the bottom half */
static uint32_t pack(uint32_t u, uint32_t v) { return (u >> 18) << 18 | v >> 16; }

static uint32_t pack_step(const Block *b, int32_t rdx, int32_t rdy)
{
    uint32_t dk = (uint32_t)asr(b->next - b->kh, 2);
    return (dk * (uint32_t)rdx >> 16 << 16) + (uint32_t)asr(dk * (uint32_t)rdy, 16);
}
/* u and v of the left sample in row m (from the horizon) of a run whose
 * first row, the nearest to the horizon, is m0 */
static uint32_t sharp_left(const Frame *f, int e, const Run *r, int m0, int m)
{
    Block b = plane_block(f, e, m0 >> 3);
    uint32_t at = pack(r->u0 + b.kh * (uint32_t)r->rdx, r->v0 + b.kh * (uint32_t)r->rdy);
    for (int i = m0 >> 3; i < m >> 3; ++i) {
        at += pack_step(&b, r->rdx, r->rdy) << 2;
        b = plane_block(f, e, i + 1);
    }
    return at - (uint32_t)asr(b.side, 1) + (uint32_t)((m & 7) / 2) * pack_step(&b, r->rdx, r->rdy);
}

/* Two samples of 2x2 pixels every other row, on even rows of the screen. */
static void oracle_sharp(uint8_t *out, const Frame *f, const Run *r, int y0, int y1)
{
    int e = f->ez4 - r->z4, m0 = (e < 0 ? f->hor - y1 : y0 - f->hor) + (f->hor & 1);
    for (int y = y0; y < y1; ++y) {
        int m = (e < 0 ? f->hor - 1 - y : y - f->hor) + (f->hor & 1);
        Block b = plane_block(f, e, m >> 3);
        unsigned light = lit(r->light - b.fade), left, right;
        if (b.plain) left = right = average(r->tex);
        else {
            uint32_t p = sharp_left(f, e, r, m0, m), q = p + b.side;
            left = texel((p >> 10 & 63u) * 64u + (p >> 26));
            right = texel((q >> 10 & 63u) * 64u + (q >> 26));
        }
        put(out, r->x, y, 4, mapped(left, light), mapped(right, light));
    }
}

static void begin_frame(Game *g, const Syms *s, const Frame *f)
{
    struct mCore *c = g->core;
    const uint32_t fl[] = { ROWS, 0, 0, g->fade, f->far, 0, (uint32_t)f->latx, (uint32_t)f->laty };
    const uint32_t plane[] = { RECORDS_A, RECORDS_A + 5u * PLANE_BYTES, RECORDS_B, RECORDS_END,
                               s->plane + 20u, 0, H, 0 };
    for (unsigned i = 0; i < KROWS + 16; ++i) c->busWrite32(c, s->rowk + i * 4u, f->k[i]);
    for (unsigned i = 0; i < 128; ++i) c->busWrite8(c, g->fade + i, f->fade[i]);
    for (unsigned i = 0; i < 8; ++i) {
        c->busWrite32(c, s->fl + i * 4u, fl[i]);
        c->busWrite32(c, s->plane + i * 4u, plane[i]);
    }
    for (unsigned i = 0; i < 288; ++i) c->busWrite32(c, TABLE + i * 4u, 0);
    for (unsigned i = 0; i < GUARD; i += 4) {
        c->busWrite32(c, RECORDS_A + 5u * PLANE_BYTES + i, 0xd7d7d7d7u);
        c->busWrite32(c, RECORDS_END + i, 0xd7d7d7d7u);
    }
}

static uint64_t do_run(Game *g, const Syms *s, const Frame *f, const Run *r, int which, unsigned t)
{
    struct mCore *c = g->core;
    uint32_t st[S_WORDS], page = PAGE + r->page * 0xa000u;
    static uint8_t want[W * H];
    int shown = 0, y0 = r->y0, y1 = r->y1;
    memset(want, 0xa5, sizeof want);
    for (unsigned i = 0; i < W * H; i += 4) c->busWrite32(c, page + i, 0xa5a5a5a5u);
    for (unsigned i = 0; i < S_WORDS; ++i) st[i] = 0x51510000u + i;
    st[S_U0] = r->u0; st[S_V0] = r->v0;
    st[S_RDX] = (uint32_t)r->rdx; st[S_RDY] = (uint32_t)r->rdy;
    st[S_ROWS] = st[S_CM] = ROWS;
    st[S_EZ4] = (uint32_t)f->ez4; st[S_HOR] = (uint32_t)f->hor;
    st[S_COL] = page + r->x; st[S_PLANES] = TABLE + 128u * 4u;
    hide_rows(st, (unsigned)r->cover0, (unsigned)r->cover1, (unsigned)r->hole0, (unsigned)r->hole1);
    for (unsigned i = 0; i < S_WORDS; ++i) c->busWrite32(c, CTX + i * 4u, st[i]);
    c->busWrite16(c, g->tex + T_COUNT + r->tex * 2u, 0xfff0u);
    {
        const uint32_t args[] = { (uint32_t)r->y1, CTX };
        if (!call_args(g, s->flat, 0, (uint32_t)r->z4, r->tex, (uint32_t)r->light, (uint32_t)r->y0, args, 2)) return 0;
    }
    {
        uint64_t cycles = g->last_cycles;
        /* each piece that shows is a run of its own */
        for (int a = y0, b; a < y1; a = b + 1) {
            for (b = a; b < y1 && !hidden_row(st, (unsigned)b); ++b) ;
            if (a == b) continue;
            shown += b - a;
            (which == FULL ? oracle_full : oracle_sharp)(want, f, r, a, b);
        }
        for (unsigned i = 0; i < W * H; ++i) if (c->busRead8(c, page + i) != want[i]) {
            fprintf(stderr, "%s flat run %u (z %d eye %d hor %d rows %d-%d cover %d-%d %d-%d): pixel %u,%u is %u, expected %u\n",
                    kernel_name[which], t, r->z4, f->ez4, f->hor, y0, y1, r->cover0, r->cover1, r->hole0, r->hole1, i % W, i / W,
                    c->busRead8(c, page + i), want[i]);
            ++failures; return 0;
        }
        for (unsigned i = 0; i < S_WORDS; ++i) if (c->busRead32(c, CTX + i * 4u) != st[i]) {
            fprintf(stderr, "%s flat run %u changed ray word %u\n", kernel_name[which], t, i); ++failures; return 0;
        }
        if (c->busRead16(c, g->tex + T_COUNT + r->tex * 2u) != (uint16_t)(0xfff0u + (unsigned)shown)) {
            fprintf(stderr, "%s flat run %u: texture counter\n", kernel_name[which], t); ++failures; return 0;
        }
        for (unsigned i = 0; i < GUARD; ++i)
            if (c->busRead8(c, RECORDS_A + 5u * PLANE_BYTES + i) != 0xd7 || c->busRead8(c, RECORDS_END + i) != 0xd7) {
                fprintf(stderr, "%s flat run %u: records overran\n", kernel_name[which], t); ++failures; return 0;
            }
        return cycles;
    }
}

static void prepare(Game *g)
{
    struct mCore *c = g->core;
    uint8_t b[4096];
    for (unsigned i = 0; i < 4096; ++i) b[i] = texel(i);
    write_bytes(c, TEX, b, 4096);
    for (unsigned i = 0; i < 4096; ++i) b[i] = mapped(i % 256u, i / 256u);
    write_bytes(c, CM, b, 4096);
    for (int l = -16; l < 16; ++l) c->busWrite32(c, ROWS + (uint32_t)(l * 4), CM + lit(l) * 256u);
    for (unsigned i = 0; i < 64; ++i) {
        c->busWrite32(c, g->tex + i * 4u, TEX);
        c->busWrite8(c, g->tex + T_AVG + i, average(i));
        c->busWrite8(c, g->tex + T_PLANE + i, (uint8_t)i);
    }
}

/* mode 0: a frame as the game sets one up; 1: any numbers at all */
static Frame make_frame(unsigned t, int which)
{
    static const int planes[] = { 36000, 43250, 52000 };
    Frame f;
    int wild = t % 4u == 3u, proj = (120 << 16) / planes[t % 3u];
    f.ez4 = range(-40, 60) * 128 + range(1, 127);
    f.hor = range(-20, 180);
    if (t % 5u == 0) f.hor = 80 + (int)(t / 5u % 2u);
    for (int m = 0; m < KROWS; ++m)
        f.k[8 + m] = wild ? rnd() >> 4 : ((uint32_t)proj << 17) / (uint32_t)(2 * m + 1);
    for (int i = 0; i < 8; ++i) { f.k[i] = f.k[8]; f.k[8 + KROWS + i] = f.k[7 + KROWS]; }
    f.latx = wild ? (int32_t)rnd() : range(-600, 600);
    f.laty = wild ? (int32_t)rnd() : range(-600, 600);
    f.far = t % 7u == 0 ? 0u : t % 3u == 0 ? 768u << 8 : 0xffffffffu;
    for (int i = 0; i < 128; ++i) f.fade[i] = (uint8_t)(t % 2u ? i / 8 : i / 4 > 5 ? 5 : i / 4);
    (void)which;
    return f;
}

static int make_run(const Frame *f, unsigned t, int which, Run *r)
{
    int below, lo, hi;
    memset(r, 0, sizeof *r);
    r->z4 = range(-128, 159) * 128;
    if (t % 6u == 0) r->z4 = f->ez4 / 128 * 128 + range(-3, 3) * 128;       /* planes near the eye: seen often */
    if (t % 11u == 0) r->z4 += range(1, 127);                               /* a door or lift on its way */
    if (r->z4 == f->ez4) r->z4 += 128;
    below = r->z4 < f->ez4;
    lo = below ? (f->hor > 0 ? f->hor : 0) : 0;
    hi = below ? (int)H : (f->hor < (int)H ? f->hor : (int)H);
    if (lo >= hi) return 0;
    r->y0 = range(lo, hi - 1);
    r->y1 = t % 3u ? range(r->y0 + 1, hi) : r->y0 + 1 + range(0, 18);
    if (r->y1 > hi) r->y1 = hi;
    r->light = range(1, 15);
    r->cover0 = r->cover1 = r->hole0 = r->hole1 = NO_COVER;
    if (t % 5u == 1u) { r->cover0 = range(0, 159); r->cover1 = range(r->cover0, 160); }
    if (t % 4u == 2u) { r->hole0 = range(0, 150); r->hole1 = range(r->hole0, 160); }
    r->u0 = rnd(); r->v0 = rnd();
    r->rdx = range(-0x18000, 0x18000); r->rdy = range(-0x18000, 0x18000);
    r->x = (unsigned)range(0, (int)(W / ray_px[which]) - 1) * ray_px[which];
    r->page = t & 1u; r->tex = 1u + t % 63u;
    return 1;
}

/* How far from the exact perspective does the picture sample its floors?
 * In pixels of the screen: the error on the floor along the view divided by
 * what one row covers there, and the error across the ray divided by what one
 * column does (never less than a texel). The two samples of a pair stand at a
 * quarter and three quarters of the ray, between its two rows. */
static void measure(void)
{
    double worst = 0, sum = 0;
    unsigned count = 0;
    const double pi = 3.14159265358979323846;
    for (int hor = 60; hor <= 101; hor += 41)
        for (int h = 4 * 16; h <= 40 * 16; h += 44)  /* eye above the floor, 1/16 units (higher: errors pass half a texture) */
            for (int turn = 0; turn < 32; ++turn) {
                Frame f;
                double proj = (120 << 16) / 43250, a = turn * pi / 16 + 0.1;
                double fx = cos(a), fy = sin(a), rx = -fy, ry = fx;
                f.hor = hor; f.ez4 = h; f.far = 0xffffffffu;
                memset(f.fade, 0, sizeof f.fade);
                for (int m = 0; m < KROWS; ++m) f.k[8 + m] = ((uint32_t)proj << 17) / (uint32_t)(2 * m + 1);
                for (int i = 0; i < 8; ++i) { f.k[i] = f.k[8]; f.k[8 + KROWS + i] = f.k[7 + KROWS]; }
                f.latx = (int32_t)(rx / proj * 65536); f.laty = (int32_t)(ry / proj * 65536);
                for (int ray = 2; ray < 60; ray += 11) {
                    double cx = ray * 4 + 2 - 120;                          /* pixels from the middle */
                    double dx = fx + rx * cx / proj, dy = fy + ry * cx / proj;
                    Run r;
                    memset(&r, 0, sizeof r);
                    r.rdx = (int32_t)(dx * 65536); r.rdy = (int32_t)(dy * 65536);
                    for (int y = hor + 16; y < 160; ++y) {
                        int m = y - hor + (hor & 1);
                        Block b = plane_block(&f, h, m >> 3);
                        double row = (m & ~1) - (hor & 1) + 1, dist = h / 16.0 * proj / row;
                        /* one texel = one world unit; the kernel's coordinates have 16 bits below 64 texels */
                        for (int side = 0; side < 2; ++side) {
                            double sx = cx + (side ? 1 : -1);
                            double wu = dist * (fx + rx * sx / proj), wv = dist * (fy + ry * sx / proj);
                            uint32_t p = sharp_left(&f, h, &r, 16 + (hor & 1), m);
                            double eu, ev, along, across;
                            if (side) p += b.side;
                            eu = remainder((p >> 16) / 1024.0 - wu, 64); ev = remainder((p & 65535u) / 1024.0 - wv, 64);
                            along = eu * fx + ev * fy;
                            across = fabs(eu * rx + ev * ry - along * sx / proj) / (dist / proj > 1 ? dist / proj : 1);
                            along = fabs(along) / (dist / row > 1 ? dist / row : 1);
                            eu = along > across ? along : across;
                            if (eu > worst) worst = eu;
                            sum += eu; ++count;
                        }
                    }
                }
            }
    printf("r3d flat: sharp samples lie %.3f pixels from the exact perspective on average, %.3f at worst (%u)\n",
           sum / count, worst, count);
    if (worst > 1.75 || sum / count > 0.8) { fprintf(stderr, "floors swim: samples too far from their place\n"); ++failures; }
}

int main(int argc, char **argv)
{
    int require_faster = argc == 6 && !strcmp(argv[5], "--require-faster");
    struct mLogger log = { .log = quiet_log };
    if (argc != 5 && !require_faster) {
        fprintf(stderr, "usage: test_r3d_flat BASE.gba BASE.nm NEW.gba NEW.nm [--require-faster]\n"); return 2;
    }
    mLogSetDefaultLogger(&log);
    {
        Game g[2] = { load_game(argv[1], argv[2]), load_game(argv[3], argv[4]) };
        int roms = strcmp(argv[1], argv[3]) ? 2 : 1;
        measure();
        for (int which = 0; which < KERNELS && !failures; ++which) {
            uint64_t cycles[2] = { 0, 0 };
            unsigned runs = 0, rows = 0;
            for (int i = 2 - roms; i < 2 && !failures; ++i) {
                Syms s = { symbol(g[i].nm, "r3d_boundary_flat"), symbol(g[i].nm, "FL"),
                           symbol(g[i].nm, "r3d_rowk_buf"), symbol(g[i].nm, "r3d_plane") };
                prepare(&g[i]);
                use_kernel(&g[i], which);
                seed = 0x26318f51u; runs = rows = 0;
                for (unsigned t = 0; t < 40u && !failures; ++t) {
                    Frame f = make_frame(t, which);
                    begin_frame(&g[i], &s, &f);
                    for (unsigned k = 0; k < 70u && !failures; ++k) {
                        Run r;
                        if (!make_run(&f, t * 70u + k, which, &r)) continue;
                        cycles[i] += do_run(&g[i], &s, &f, &r, which, t * 70u + k);
                        ++runs; rows += (unsigned)(r.y1 - r.y0);
                    }
                }
            }
            printf("r3d flat, %s kernel: %u whole-page runs, %u rows; %llu -> %llu cycles\n", kernel_name[which], runs, rows,
                   (unsigned long long)(roms == 2 ? cycles[0] : cycles[1]), (unsigned long long)cycles[1]);
            if (require_faster && cycles[1] >= cycles[0]) { fprintf(stderr, "the runs must get faster\n"); ++failures; }
        }
        printf("r3d flat: %u failures\n", failures);
        close_game(&g[0]); close_game(&g[1]);
    }
    return failures ? 1 : 0;
}

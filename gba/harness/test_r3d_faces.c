/* Execute the cartridge's ARM wall-face renderer, including its shared and
 * split texture lanes. The scalar oracle computes every texel independently;
 * it does not reproduce the renderer's magnified bursts or unrolled loops.
 * Check both framebuffer pages, source/context guards, texture counters,
 * real ROM texture-cache misses and the ARM callee ABI. An optional baseline
 * comparison measures kernel cycles, not ordinary game FPS. Additional
 * scalar outdoor-column fixtures check floor/riser clipping, sprite
 * checkpoints and the exact DDA state handed to the next C boundary.
 * Terminal columns independently cover walls, map edges, fully closed
 * floor/ceiling windows and a full checkpoint buffer's final-slot overwrite.
 * Whole rays (r3d_rays) are cast through a room, some with rows hidden by
 * the display's panels and by near characters.
 *
 * cc -std=gnu99 -O2 -Wall -Wextra -Werror test_r3d_faces.c -lmgba -o test_r3d_faces
 * test_r3d_faces BASE.gba BASE.nm NEW.gba NEW.nm [--require-faster]
 */
#include "test_r3d.h"

#define TEX 0x06014000u
#define CM (TEX + 4096u)
#define ROWTAB (CM + 4096u)          /* 32 pointers: light -16..15 */
#define ROWS (ROWTAB + 64u)
#define CTX 0x02000040u
#define CALL_FACE 0x02000800u
#define CTX_WORDS S_WORDS
#define RAY_X 12u                    /* pixel column of the ray, a word's first */

typedef struct Fixture {
    uint32_t words[CTX_WORDS];
    uint32_t page, n, y0, dv, left, right;
    uint32_t drawn;
    int tex, light, cache_miss;
} Fixture;

typedef struct Timing { unsigned count; uint64_t base, next; } Timing;
static void add_time(Timing *t, int rom, uint64_t cycles)
{
    if (rom) { t->next += cycles; ++t->count; }
    else t->base += cycles;
}
static void report(const char *what, const char *which, const Timing *t, int roms)
{
    printf("r3d %s%s%s: %u cases, ", what, *which ? " " : "", which, t->count);
    if (roms == 2) printf("%llu -> ", (unsigned long long)t->base);
    printf("%llu cycles, mean %.1f\n", (unsigned long long)t->next, t->count ? (double)t->next / t->count : 0.0);
}

static uint8_t fade(unsigned i)
{ return (uint8_t)(i / 8u); }
static uint16_t counter(unsigned i)
{ return (uint16_t)(0xffb0u + i * 29u); }

static void prepare(Game *g)
{
    uint32_t texture = symbol(g->nm, "r3d_texture");
    /* the walls' routine takes its ColState in r11: call it by way of a few instructions here */
    const uint32_t call_face[] = { 0xe92d4800,      /* push {r11, lr}     */
                                   0xe59db008,      /* ldr  r11, [sp, #8] */
                                   0xe59fc00c,      /* ldr  r12, [pc, #12]: the last word */
                                   0xe1a0e00f,      /* mov  lr, pc        */
                                   0xe12fff1c,      /* bx   r12           */
                                   0xe8bd4800,      /* pop  {r11, lr}     */
                                   0xe12fff1e,      /* bx   lr            */
                                   symbol(g->nm, "ba_face") };
    g->face = CALL_FACE;
    for (unsigned i = 0; i < sizeof call_face / sizeof *call_face; ++i)
        g->core->busWrite32(g->core, CALL_FACE + i * 4u, call_face[i]);
    for (unsigned i = 0; i < 4096; i += 2)
        g->core->busWrite16(g->core, TEX + i,
                          (uint16_t)(texel(i) | (unsigned)texel(i + 1) << 8));
    for (unsigned l = 0; l < 16; ++l) {
        for (unsigned i = 0; i < 256; i += 2)
            g->core->busWrite16(g->core, CM + l * 256 + i,
                              (uint16_t)(mapped(i, l) | (unsigned)mapped(i + 1, l) << 8));
    }
    for (int l = -16; l < 16; ++l) g->core->busWrite32(g->core, ROWS + (uint32_t)(l * 4), CM + (l < 1 ? 1u : (uint32_t)l) * 256u);
    for (unsigned i = 0; i < 128; ++i) g->core->busWrite8(g->core, g->fade + i, fade(i));
    for (unsigned i = 0; i < 64; ++i) g->core->busWrite32(g->core, g->tex + i * 4, TEX);
    for (unsigned i = 0; i < GUARD; i += 2) {
        g->core->busWrite16(g->core, TEX - GUARD + i, 0xd7d7);
        g->core->busWrite16(g->core, ROWS + 64u + i, 0xd7d7);
    }
    /* Read each real cartridge texture through the public resolver once.
     * The scalar oracle then samples its bytes independently. Each miss
     * fixture clears the cache again before entering the ARM face path. */
    free(g->pixels);
    g->pixels = malloc(64u * 4096u);
    if (!g->pixels) { fprintf(stderr, "cannot allocate texture oracle\n"); exit(2); }
    for (unsigned i = 0; i < 64u; ++i) {
        if (!call5(g, texture, 1, i, 0, 0, 0, 0)) exit(2);
        g->resolved[i] = g->core->busRead32(g->core, g->tex + i * 4u);
        if (!g->resolved[i]) { fprintf(stderr, "texture %u did not resolve\n", i); exit(2); }
        for (unsigned p = 0; p < 4096u; ++p)
            g->pixels[i * 4096u + p] = g->core->busRead8(g->core, g->resolved[i] + p);
    }
}

/* The public helper consumes a ColState (test_r3d.h, S_*). */
static Fixture make_fixture(unsigned t, int which)
{
    static const unsigned lengths[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 15, 16, 31, 63, 80, 127, 158 };
    static const uint32_t steps[] = {
        0, 1, 0x100, 0x1000, 0x1fff, 0x2000, 0x3fff, 0x4000,
        0x8000, 0xffff, 0x10000, 0x18000, 0x20000, 0x40000, 0x80000, 0x123456
    };
    static const uint32_t centers[] = { 0, 1, 0xffff, 0x10000, 0x1fffff, 0x200000, 0x3effff, 0x3fffff };
    static const uint32_t phases[] = { 0, 1, 0x1fff, 0x7fff, 0xc001, 0xfffe, 0x3fffffff, 0x80000001 };
    static const int lights[] = { -4, 0, 1, 8, 15, 19, 31, 255 };
    static const int textures[] = { 0, 1, 63, 64, 127, 255, -1, -64 };
    unsigned ni = t % 16u, si = (t / 16u) % 16u;
    unsigned mode = (t / 256u) % 4u, phase = (t / 1024u) % 8u;
    /* Vary side/sign across phases, independently of span length: each
     * newly eligible 4-7-row span exercises all four orientations. */
    unsigned side = phase & 1u;
    int sign = (phase & 2u) ? -1 : 1;
    int32_t ray = (phase & 4u) ? -0x12345 : 0xabcd;
    int hor = (int)(t % 241u) - 40;
    unsigned proj = phase < 4u ? 2u : 60u + (phase - 4u) * 20u;
    Fixture f = {0};
    uint32_t distance = steps[si] * proj, invproj = (uint32_t)((UINT64_C(1) << 32) / proj);
    uint32_t center = centers[phase];
    uint32_t raw_center = ((sign < 0) != (side != 0)) ? ~center : center;
    uint32_t hit = (uint32_t)((uint64_t)((int64_t)distance * ray) >> 16);
    uint32_t reciprocal = mode == 1u ? 0u : mode == 3u ? 0x40000000u : 0x20000u;
    f.n = lengths[ni];
    f.y0 = (t * 17u) % (H - f.n + 1u);
    f.page = PAGE + ((t >> 2) & 1u) * 0xa000u;
    f.dv = (uint32_t)(((uint64_t)distance * invproj) >> 32);
    f.tex = textures[(ni + phase) % 8u];
    f.light = lights[(si + phase) % 8u];
    f.words[S_DDX] = side ? 0x12345678u : reciprocal; /* DDA reciprocal on hit axis */
    f.words[S_DDY] = side ? reciprocal : 0x12345678u;
    f.words[S_SIDE] = side;
    f.words[S_RDX] = side ? (uint32_t)ray : 0x23456u;
    f.words[S_RDY] = side ? 0xfffedcbbu : (uint32_t)ray;
    f.words[S_STX] = side ? (uint32_t)-sign : (uint32_t)sign;
    f.words[S_STY] = side ? (uint32_t)sign : (uint32_t)-sign;
    f.words[S_COL] = f.page + RAY_X;
    f.words[S_CM] = ROWS;
    f.words[S_EX] = side ? raw_center - hit : 0x76543210u;
    f.words[S_EY] = side ? 0x87654321u : raw_center - hit;
    f.words[S_HOR] = (uint32_t)hor;
    f.words[S_INVPROJ] = invproj;
    f.words[S_EZ] = ((f.y0 - (uint32_t)hor) * 2u + 1u) * (f.dv / 2u) - phases[phase];
    f.words[S_D16] = distance;
    f.words[S_STYLE] = (mode != 0) | (which == SHARP ? 2u : 0u);
    {
        unsigned cover0 = NO_COVER, cover1 = NO_COVER, hole0 = NO_COVER, hole1 = NO_COVER;
        if (t % 5u == 2u) {              /* the display's panels hide some rows */
            cover0 = (t * 7u) % 160u;
            cover1 = cover0 + t % 90u;
        }
        if (t % 7u < 2u) {               /* so does a near character */
            hole0 = (t * 11u) % 150u;
            hole1 = hole0 + 1u + t % 100u;
        }
        if (cover0 < H && cover1 > H) cover1 = H;
        if (hole0 < H && hole1 > H) hole1 = H;
        hide_rows(f.words, cover0, cover1, hole0, hole1);
    }
    return f;
}

/* Independent per-pixel contract: one signed hit projection, optional
 * symmetric lane offsets, clamped lighting, then v += dv for EVERY row
 * (afresh where the face comes out from behind something). */
static void oracle(Fixture *f, int which, const uint8_t *pixels, uint8_t *out)
{
    const uint32_t *s = f->words;
    unsigned side = s[S_SIDE], bucket = s[S_D16] >> 21;
    int32_t ray = (int32_t)s[side ? S_RDX : S_RDY];
    int32_t step = (int32_t)s[side ? S_STY : S_STX];
    uint32_t hit = (uint32_t)((uint64_t)((int64_t)s[S_D16] * ray) >> 16) + s[side ? S_EX : S_EY];
    uint32_t dv = (uint32_t)(((uint64_t)s[S_D16] * s[S_INVPROJ]) >> 32);
    uint32_t v = ((f->y0 - s[S_HOR]) * 2u + 1u) * (dv / 2u) - s[S_EZ];
    uint32_t left, right;
    int light;
    if ((step < 0) != (side != 0)) hit = ~hit;
    hit %= 64u << 16;
    left = right = hit;
    if (s[S_STYLE] & 1u) {
        uint64_t offset = (uint64_t)(s[S_STYLE] & 2u ? dv : dv / 2u) * s[side ? S_DDY : S_DDX];
        uint32_t delta = offset >= (UINT64_C(8) << 32) ? 0x80000u : (uint32_t)(offset >> 16);
        left = delta > hit ? 0u : hit - delta;
        right = hit + delta >= (64u << 16) ? 63u << 16 : hit + delta;
    }
    f->left = left >> 16; f->right = right >> 16;
    if (bucket > 127u) bucket = 127u;
    light = f->light + step * (int)(s[S_STYLE] >> 8) - (int)side - fade(bucket);
    if (light < 1) light = 1;
    if (light > 15) light = 15;
    memset(out, 0xa5, W * H);
    f->drawn = 0;
    for (unsigned y = 0; y < f->n; ++y) {
        if (y && hidden_row(s, f->y0 + y - 1u)) v = ((f->y0 + y - s[S_HOR]) * 2u + 1u) * (dv / 2u) - s[S_EZ];
        unsigned row = (v >> 16) % 64u;
        unsigned left = row * 64u + f->left, right = row * 64u + f->right;
        v += dv;
        if (hidden_row(s, f->y0 + y)) continue;
        ++f->drawn;
        for (unsigned x = 0; x < ray_px[which]; ++x) {
            unsigned at = x < ray_px[which] / 2u ? left : right;
            out[(f->y0 + y) * W + RAY_X + x] = mapped(pixels ? pixels[at] : texel(at), (unsigned)light);
        }
    }
}

static uint64_t run_fixture(Game *g, const Fixture *f, unsigned t,
                            const uint8_t *want, uint8_t *out)
{
    struct mCore *c = g->core;
    for (unsigned i = 0; i < W * H; i += 4) c->busWrite32(c, f->page + i, 0xa5a5a5a5u);
    for (unsigned i = 0; i < GUARD; i += 2) {
        c->busWrite16(c, f->page + W * H + i, 0xd7d7);
        if (f->page != PAGE) c->busWrite16(c, f->page - GUARD + i, 0xd7d7);
        c->busWrite16(c, CTX - GUARD + i, 0xd7d7);
        c->busWrite16(c, CTX + CTX_WORDS * 4u + i, 0xd7d7);
    }
    for (unsigned i = 0; i < CTX_WORDS; ++i) c->busWrite32(c, CTX + i * 4u, f->words[i]);
    for (unsigned i = 0; i < 64; ++i) {
        c->busWrite16(c, g->tex + T_COUNT + i * 2u, counter(i));
        c->busWrite32(c, g->tex + i * 4u,
                      f->cache_miss && i == ((unsigned)f->tex & 63u) ? 0u : TEX);
    }
    if (!call5(g, g->face, 0, f->y0, f->y0 + f->n, (uint32_t)f->tex, (uint32_t)f->light, CTX)) return 0;
    for (unsigned i = 0; i < W * H; ++i) out[i] = c->busRead8(c, f->page + i);
    if (memcmp(out, want, W * H)) {
        for (unsigned i = 0; i < W * H; ++i) if (out[i] != want[i]) {
            fprintf(stderr, "face case %u pixel %u got %u expected %u\n", t, i, out[i], want[i]);
            ++failures; break;
        }
    }
    for (unsigned i = 0; i < GUARD; ++i)
        if (c->busRead8(c, f->page + W * H + i) != 0xd7 ||
            (f->page != PAGE && c->busRead8(c, f->page - GUARD + i) != 0xd7) ||
            c->busRead8(c, CTX - GUARD + i) != 0xd7 ||
            c->busRead8(c, CTX + CTX_WORDS * 4u + i) != 0xd7 ||
            c->busRead8(c, TEX - GUARD + i) != 0xd7 ||
            c->busRead8(c, ROWS + 64u + i) != 0xd7) {
            fprintf(stderr, "face case %u escaped page/context/source guards\n", t); ++failures; break;
        }
    for (unsigned i = 0; i < CTX_WORDS; ++i) if (c->busRead32(c, CTX + i * 4u) != f->words[i]) {
        fprintf(stderr, "face case %u changed context word %u\n", t, i); ++failures; break;
    }
    for (unsigned i = 0; i < 4096; ++i)
        if (c->busRead8(c, TEX + i) != texel(i) || c->busRead8(c, CM + i) != mapped(i % 256u, i / 256u)) {
            fprintf(stderr, "face case %u changed texture/colormap\n", t); ++failures; break;
        }
    for (unsigned i = 0; i < 16; ++i) if (c->busRead32(c, ROWS + i * 4u) != CM + (i ? i : 1u) * 256u) {
        fprintf(stderr, "face case %u changed colormap row\n", t); ++failures; break;
    }
    for (unsigned i = 0; i < 128; ++i) if (c->busRead8(c, g->fade + i) != fade(i)) {
        fprintf(stderr, "face case %u changed fade table\n", t); ++failures; break;
    }
    for (unsigned i = 0; i < 64; ++i)
        if (c->busRead32(c, g->tex + i * 4u) !=
                (f->cache_miss && i == ((unsigned)f->tex & 63u) ? (f->drawn ? g->resolved[i] : 0u) : TEX) ||
            c->busRead16(c, g->tex + T_COUNT + i * 2u) != (uint16_t)(counter(i) + (i == ((unsigned)f->tex & 63u) ? f->drawn : 0))) {
            fprintf(stderr, "face case %u changed texture cache/counter incorrectly\n", t); ++failures; break;
        }
    return g->last_cycles;
}

static unsigned timing_class(const Fixture *f, int which)
{
    if (f->cache_miss) return 5u;
    int split = f->left != f->right;
    int magnified = f->dv < (which == SHARP ? (split ? 0x4000u : 0x3000u) : (split ? 0x4000u : 0x2000u));
    if (f->n >= 4u && f->n < 8u && magnified) return split ? 1u : 0u;
    if (f->n < 8u) return 2u;
    return magnified ? 3u : 4u;
}

/* A three-cell outdoor ray isolates a floor transition: the next boundary is
 * at the view distance. Constant source texels make the expected floor/riser colours
 * independent of texture interpolation. Project and clip both surfaces with
 * scalar geometry, then check every framebuffer byte and every ColState
 * word, including the resumed DDA and sprite checkpoint. */
#define COLUMN_MAP 0x02001000u
#define COLUMN_CLIPS 0x02001200u
/* The walk compares look numbers (r3d_int.h, R3DWalk): one byte a cell, here
 * COLUMN_LOOK + i for cell i. The height limits stay 0, so no cell counts as
 * hidden behind the near ground and each boundary is visited. */
#define COLUMN_LOOKS 0x02001100u
#define COLUMN_LOOK 5u
#define COLUMN_LIMITS 0x02001400u
#define COLUMN_LIMIT_COUNT 200u
#define COLUMN_ROOFS (COLUMN_LIMITS - 256u)     /* r3d_look_roof lies before them */
#define COLUMN_TALLEST 0x7fffu   /* the map's tallest top: something may still rise behind any edge */
static void column_looks(struct mCore *c, unsigned cells)
{
    for (unsigned i = 0; i < 16u; ++i) c->busWrite8(c, COLUMN_LOOKS + i, i < cells ? COLUMN_LOOK + i : 0xd7);
    for (unsigned i = 0; i < COLUMN_LIMIT_COUNT; ++i) c->busWrite8(c, COLUMN_LIMITS + i, 0);
}
typedef struct ColumnSymbols {
    uint32_t column, flat, rowk, plane, frame, colang, recip, mover, rays, nclips, holes;
} ColumnSymbols;

/* What every ray finds set up: tables, the display's cover, plane records
 * (none yet: the horizon and the eye differ from case to case). */
#define PLANES 0x02002000u
#define PLANE_RECORDS (PLANES + 288u * 4u)
static void ray_constants(struct mCore *c, const ColumnSymbols *syms, uint32_t *state)
{
    const uint32_t plane[] = { PLANE_RECORDS, PLANE_RECORDS + 176u, PLANE_RECORDS + 176u, PLANE_RECORDS + 17u * 176u,
                               syms->plane + 20u, 0, H, 0 };
    state[S_ROWS] = ROWS; state[S_RECIP] = syms->recip;
    state[S_U0] = 0x12345678u; state[S_V0] = 0x9abcdef0u;
    state[S_PLANES] = PLANES + 128u * 4u;
    state[S_FAR] = state[S_MAXD];
    hide_rows(state, NO_COVER, NO_COVER, NO_COVER, NO_COVER);
    for (unsigned i = 0; i < 288u; ++i) c->busWrite32(c, PLANES + i * 4u, 0);
    for (unsigned i = 0; i < 8u; ++i) c->busWrite32(c, syms->plane + i * 4u, plane[i]);
}

static ColumnSymbols init_columns(Game *g, const char *nm)
{
    ColumnSymbols s = { symbol(nm, "r3d_column_asm"), symbol(nm, "FL"),
        symbol(nm, "r3d_rowk_buf"), symbol(nm, "r3d_plane"),
        symbol(nm, "r3f"), symbol(nm, "r3d_colang"), symbol(nm, "gba_recip8"), symbol(nm, "r3d_mover"),
        symbol(nm, "r3d_rays"), symbol(nm, "r3d_nclips"), symbol(nm, "r3d_holes") };
    struct mCore *c = g->core;
    for (unsigned i = 0; i < 4096u; i += 2) c->busWrite16(c, TEX + i, 0x0303);
    for (unsigned i = 0; i < 64u; ++i) {
        c->busWrite32(c, g->tex + i * 4u, TEX);
        c->busWrite8(c, g->tex + T_PLANE + i, i);
        c->busWrite8(c, g->tex + T_AVG + i, 3);
    }
    for (unsigned i = 0; i < 128u; ++i) c->busWrite8(c, g->fade + i, 0);
    /* The geometry oracle uses constant texels: all valid UV paths agree. */
    for (unsigned i = 0; i < 272u; ++i) c->busWrite32(c, s.rowk + i * 4u, 65536);
    c->busWrite32(c, s.flat, ROWS);
    c->busWrite32(c, s.flat + 12u, g->fade);
    c->busWrite32(c, s.flat + 16u, UINT32_MAX);
    c->busWrite32(c, s.flat + 24u, 300);
    c->busWrite32(c, s.flat + 28u, (uint32_t)-200);
    return s;
}

/* From case 1024 on, the floor goes on at the same height in another material: a run of under three rows is left to
 * the next cell (r3d_loops.s THIN_ROWS). From case 2048 on, the ray ends at a panel of the fight display that stands on
 * the last row (its cover: none, then the panel's first row), where the plane goes on behind it. */
static uint64_t column_fixture(Game *g, const ColumnSymbols *syms, int which, unsigned t)
{
    static const int rises[] = { 0, 1, 2, 4, 8, 16, -1, -4 };
    static const int eye_offsets[] = { -256, 0, 64, 256, 640, 1024, 2048 };
    static const int horizons[] = { -16, 0, 24, 40, 64, 100, 184 };
    static const unsigned distances[] = { 0x1800u, 0x4800u, 0xa000u, 0xf000u };
    struct mCore *c = g->core;
    uint32_t state[CTX_WORDS] = {0}, want_state[CTX_WORDS], cells[6];
    uint8_t want[H];
    unsigned side = t & 1u, page = (t >> 1) & 1u;
    unsigned distance = distances[(t >> 4) % 4u], d16 = distance * 64u;
    unsigned proj = 40u + (t >> 5) % 4u * 20u;
    const int plane = t >= 1024u, panel = t >= 2048u;
    int old_h = (int)((t >> 4) % 17u) - 8, new_h = old_h + (plane ? 0 : rises[(t >> 3) % 8u]);
    int eye = old_h * 128 + eye_offsets[(t >> 6) % 7u];
    int hor = horizons[(t * 13u) % 7u], top = (int)((t >> 3) % 20u);
    int bottom = ((t >> 2) & 1u ? 160 : 80) - (int)((t >> 5) % 13u), bot = bottom;
    /* gba_recip8 is exactly floor(2^26 / distance-in-eighths). */
    int scale = (int)((proj * ((1u << 26) / (d16 >> 13))) >> 15);
    int old_row = (hor * 4096 + 2048 + (eye - old_h * 128) * scale) >> 12;
    int new_row = (hor * 4096 + 2048 + (eye - new_h * 128) * scale) >> 12;
    unsigned painted = 0;
    memset(want, 0xa5, sizeof want);
    if ((new_h != old_h || plane) && eye > old_h * 128 && old_row < bot && (!plane || panel || bot - old_row >= 3)) {
        int start = old_row > top ? old_row : top;
        for (int y = start; y < bot; ++y) { want[y] = mapped(3, 8); ++painted; }
        bot = start;
    }
    if (new_h > old_h && top < bot) {
        int start = new_row > top ? new_row : top;
        int end = old_row < bot ? old_row : bot;
        for (int y = start; y < end; ++y) { want[y] = mapped(3, 7u - side); ++painted; }
        if (start < bot) bot = start;
    }
    cells[0] = 0x00ff0100u | (uint32_t)(uint8_t)old_h << 24;
    cells[1] = 0x00000810u;
    cells[2] = (plane ? 0x00ff0300u : 0x00ff0100u) | (uint32_t)(uint8_t)new_h << 24;
    cells[3] = 0x00000820u;
    cells[4] = 0x00ff0100u;             /* never drawn */
    cells[5] = 0x00000820u;
    state[side] = distance; state[1u - side] = 0x40000000u;
    state[2u + side] = 65536u; state[3u - side] = 0x40000000u;
    state[4u + side] = 2u;
    state[S_IX] = state[S_IY] = 1u; state[S_LOOK] = COLUMN_LOOKS;
    state[S_CLS] = COLUMN_LOOK; state[S_CELLS] = COLUMN_MAP; state[S_MAXD] = distance + 65536u;
    state[S_LIMIT] = COLUMN_LIMITS + 72u;
    state[S_RDX + side] = 65536u; state[S_STX] = state[S_STY] = 1u;
    state[S_FZ4] = (uint32_t)(old_h * 128); state[S_CZ4] = 16u * 128u;
    state[S_FTEX] = 1u; state[S_CTEX] = 255u; state[S_LIGHT] = 8u; state[S_SKY] = 1u;
    state[S_YTOP] = (uint32_t)top; state[S_YBOT] = (uint32_t)bottom;
    state[S_COL] = PAGE + page * 0xa000u + RAY_X; state[S_CM] = ROWS; state[S_CP] = COLUMN_CLIPS; state[S_CPEND] = COLUMN_CLIPS + 56u;
    state[S_EZ4] = (uint32_t)eye; state[S_HOR12] = (uint32_t)(hor * 4096 + 2048);
    state[S_PROJ] = proj; state[S_EARLY] = COLUMN_TALLEST; state[S_HOR] = (uint32_t)hor;
    state[S_INVPROJ] = UINT32_MAX / proj; state[S_EZ] = (uint32_t)(eye * 4096);
    state[S_AMB] = 8u; state[S_STYLE] = ((t >> 2) & 1u) | (which == SHARP ? 2u : 0u);
    ray_constants(c, syms, state);
    if (panel) hide_rows(state, NO_COVER, (unsigned)bottom, NO_COVER, NO_COVER);
    memcpy(want_state, state, sizeof state);
    if (plane) want_state[S_FTEX] = 3u;
    unsigned steps = bot == top ? 1u : 2u;
    want_state[side] += steps * 65536u; want_state[4u + side] -= steps;
    want_state[S_IDX] = steps; want_state[S_SIDE] = side;
    want_state[S_CLS] = COLUMN_LOOK + 1u;
    want_state[S_FZ4] = (uint32_t)(new_h * 128);    /* (nobody asks for the ceiling under the sky) */
    want_state[S_YBOT] = (uint32_t)bot; want_state[S_CP] = COLUMN_CLIPS + 4u * (bot != bottom);
    want_state[S_D16] = d16;
    for (unsigned p = 0; p < 2u; ++p)
        for (unsigned i = 0; i < W * H; i += 4) c->busWrite32(c, PAGE + p * 0xa000u + i, 0xa5a5a5a5u);
    for (unsigned i = 0; i < GUARD; i += 4) {
        c->busWrite32(c, CTX - GUARD + i, 0xd7d7d7d7u);
        c->busWrite32(c, CTX + sizeof state + i, 0xd7d7d7d7u);
        c->busWrite32(c, COLUMN_MAP - GUARD + i, 0xd7d7d7d7u);
        c->busWrite32(c, COLUMN_MAP + sizeof cells + i, 0xd7d7d7d7u);
        c->busWrite32(c, COLUMN_CLIPS - GUARD + i, 0xd7d7d7d7u);
        c->busWrite32(c, COLUMN_CLIPS + 56u + i, 0xd7d7d7d7u);
    }
    for (unsigned i = 0; i < CTX_WORDS; ++i) c->busWrite32(c, CTX + i * 4u, state[i]);
    for (unsigned i = 0; i < 6u; ++i) c->busWrite32(c, COLUMN_MAP + i * 4u, cells[i]);
    column_looks(c, 3u);
    for (unsigned i = 0; i < 14u; ++i) c->busWrite32(c, COLUMN_CLIPS + i * 4u, 0xa5a5a5a5u);
    for (unsigned i = 0; i < 64u; ++i) c->busWrite16(c, g->tex + T_COUNT + i * 2u, counter(i));
    if (!call5(g, syms->column, 0, CTX, 0, 0, 0, 0)) return 0;
    if (((struct ARMCore *)c->cpu)->gprs[0] != (int32_t)steps) {
        fprintf(stderr, "column case %u returned the wrong boundary status\n", t); ++failures;
    }
    for (unsigned p = 0; p < 2u; ++p)
        for (unsigned i = 0; i < W * H; ++i) {
            unsigned x = i % W, y = i / W;
            unsigned expected = p == page && x >= RAY_X && x < RAY_X + ray_px[which] ? want[y] : 0xa5;
            if (c->busRead8(c, PAGE + p * 0xa000u + i) != expected) {
                fprintf(stderr, "column case %u page %u pixel %u differs\n", t, p, i); ++failures; return 0;
            }
        }
    for (unsigned i = 0; i < CTX_WORDS; ++i) if (c->busRead32(c, CTX + i * 4u) != want_state[i]) {
        fprintf(stderr, "column case %u state word %u: %08x expected %08x\n", t, i,
                c->busRead32(c, CTX + i * 4u), want_state[i]); ++failures; return 0;
    }
    for (unsigned i = 0; i < 14u; ++i) {
        uint32_t expected = i == 0u && bot != bottom ?
            (d16 >> 13) | (unsigned)top << 16 | (unsigned)bot << 24 : 0xa5a5a5a5u;
        if (c->busRead32(c, COLUMN_CLIPS + i * 4u) != expected) {
            fprintf(stderr, "column case %u checkpoint %u differs\n", t, i); ++failures; return 0;
        }
    }
    for (unsigned i = 0; i < 64u; ++i)
        if (c->busRead16(c, g->tex + T_COUNT + i * 2u) != (uint16_t)(counter(i) + (i == 1u ? painted : 0))) {
            fprintf(stderr, "column case %u texture counter %u differs\n", t, i); ++failures; return 0;
        }
    for (unsigned i = 0; i < 6u; ++i) if (c->busRead32(c, COLUMN_MAP + i * 4u) != cells[i]) {
        fprintf(stderr, "column case %u modified its map\n", t); ++failures; return 0;
    }
    for (unsigned i = 0; i < GUARD; ++i)
        if (c->busRead8(c, CTX - GUARD + i) != 0xd7 || c->busRead8(c, CTX + sizeof state + i) != 0xd7 ||
            c->busRead8(c, COLUMN_MAP - GUARD + i) != 0xd7 || c->busRead8(c, COLUMN_MAP + sizeof cells + i) != 0xd7 ||
            c->busRead8(c, COLUMN_CLIPS - GUARD + i) != 0xd7 || c->busRead8(c, COLUMN_CLIPS + 56u + i) != 0xd7) {
            fprintf(stderr, "column case %u escaped a guard\n", t); ++failures; return 0;
        }
    return g->last_cycles;
}

/* Indoor Cathedral-style sector transitions. Constant texels let an
 * independent scalar oracle verify outgoing plane coverage, effective
 * ambient light, exact checkpoint and the walk's continuation.
 * Incoming floors never rise and ceilings never lower in this fixture;
 * the existing riser and terminal fixtures cover the wall paths. */
static uint64_t indoor_light_fixture(Game *g, const ColumnSymbols *syms, int which, unsigned t)
{
    struct mCore *c = g->core;
    uint32_t state[CTX_WORDS] = {0}, want_state[CTX_WORDS], cells[6];
    unsigned mode = t & 7u, side = (t >> 3) & 1u, page = (t >> 4) & 1u;
    unsigned proj = 60u, distance = 0x4800u + ((t >> 5) & 3u) * 0x2000u;
    unsigned d16 = distance * 64u, light = 8u, ambient = mode == 7u ? 12u : 8u;
    unsigned raw = mode == 1u || mode == 7u ? 0u :
                   mode == 0u || mode == 4u || mode == 5u ? 12u : 8u;
    unsigned incoming = raw ? raw : ambient;
    unsigned ft = mode == 2u ? 3u : 1u, ct = mode == 3u ? 4u : 2u;
    int floor = 0, ceil = 32 * 128, nf = mode == 4u || mode == 6u ? -128 : floor;
    int nc = mode == 5u || mode == 6u ? ceil + 128 : ceil;
    int eye = 512 + (int)((t >> 5) % 7u) * 512;
    int top = (int)((t >> 4) % 5u), bottom = (t & 128u) ? 160 : 80;
    int bot = bottom, tp = top, hor = (top + bottom) / 2 + (int)((t >> 6) % 3u) * 24 - 24;
    int scale = (int)((proj * ((1u << 26) / (d16 >> 13))) >> 15);
    int fr = (hor * 4096 + 2048 + (eye - floor) * scale) >> 12;
    int cr = (hor * 4096 + 2048 + (eye - ceil) * scale) >> 12;
    const int panel = t >= 512u;        /* the ray ends at one, as in column_fixture */
    unsigned painted[64] = {0};
    uint8_t want[H];
    memset(want, 0xa5, sizeof want);
    /* (a run of under three rows whose plane goes on at the same height is
     * left to the next cell: r3d_loops.s THIN_ROWS) */
    if ((nf != floor || ft != 1u || incoming != light) && eye > floor && fr < bot && (bot - fr >= 3 || nf != floor || panel)) {
        bot = fr > top ? fr : top;
        for (int y = bot; y < bottom; ++y) { want[y] = mapped(3, light); ++painted[1]; }
    }
    if ((nc != ceil || ct != 2u || incoming != light) && eye < ceil && cr > top && (cr - top >= 3 || nc != ceil)) {
        tp = cr < bot ? cr : bot;
        for (int y = top; y < tp; ++y) { want[y] = mapped(3, light); ++painted[2]; }
    }
    cells[0] = 0x00020100u; cells[1] = 32u | light << 8;
    cells[2] = ft << 8 | ct << 16 | (uint32_t)(uint8_t)(nf / 128) << 24;
    cells[3] = (uint32_t)(uint8_t)(nc / 128) | raw << 8;
    cells[4] = 0x00020100u; cells[5] = 0x00000820u;
    state[side] = distance; state[1u - side] = 0x40000000u;
    state[2u + side] = 65536u; state[3u - side] = 0x40000000u;
    state[4u + side] = 2u;
    state[S_IX] = state[S_IY] = 1u; state[S_LOOK] = COLUMN_LOOKS;
    state[S_CLS] = COLUMN_LOOK; state[S_CELLS] = COLUMN_MAP; state[S_MAXD] = distance + 65536u;
    state[S_LIMIT] = COLUMN_LIMITS + 72u;
    state[S_RDX + side] = 65536u; state[S_STX] = state[S_STY] = 1u;
    state[S_FZ4] = (uint32_t)floor; state[S_CZ4] = (uint32_t)ceil;
    state[S_FTEX] = 1u; state[S_CTEX] = 2u; state[S_LIGHT] = light;
    state[S_YTOP] = (uint32_t)top; state[S_YBOT] = (uint32_t)bottom;
    state[S_COL] = PAGE + page * 0xa000u + RAY_X; state[S_CM] = ROWS; state[S_CP] = COLUMN_CLIPS; state[S_CPEND] = COLUMN_CLIPS + 56u;
    state[S_EZ4] = (uint32_t)eye; state[S_HOR12] = (uint32_t)(hor * 4096 + 2048);
    state[S_PROJ] = proj; state[S_EARLY] = COLUMN_TALLEST; state[S_HOR] = (uint32_t)hor;
    state[S_INVPROJ] = UINT32_MAX / proj; state[S_EZ] = (uint32_t)(eye * 4096);
    state[S_AMB] = ambient; state[S_STYLE] = ((t >> 2) & 1u) | (which == SHARP ? 2u : 0u);
    ray_constants(c, syms, state);
    if (panel) hide_rows(state, NO_COVER, (unsigned)bottom, NO_COVER, NO_COVER);
    memcpy(want_state, state, sizeof state);
    unsigned steps = tp >= bot ? 1u : 2u;
    want_state[side] += steps * 65536u; want_state[4u + side] -= steps;
    want_state[S_IDX] = steps; want_state[S_SIDE] = side;
    want_state[S_CLS] = COLUMN_LOOK + 1u;
    want_state[S_FZ4] = (uint32_t)nf; want_state[S_CZ4] = (uint32_t)nc;
    want_state[S_FTEX] = ft; want_state[S_CTEX] = ct; want_state[S_LIGHT] = incoming;
    want_state[S_YTOP] = (uint32_t)tp; want_state[S_YBOT] = (uint32_t)bot;
    want_state[S_CP] = COLUMN_CLIPS + 4u * (tp != top || bot != bottom); want_state[S_D16] = d16;
    for (unsigned p = 0; p < 2u; ++p)
        for (unsigned i = 0; i < W * H; i += 4) c->busWrite32(c, PAGE + p * 0xa000u + i, 0xa5a5a5a5u);
    for (unsigned i = 0; i < CTX_WORDS; ++i) c->busWrite32(c, CTX + i * 4u, state[i]);
    for (unsigned i = 0; i < 6u; ++i) c->busWrite32(c, COLUMN_MAP + i * 4u, cells[i]);
    column_looks(c, 3u);
    for (unsigned i = 0; i < 14u; ++i) c->busWrite32(c, COLUMN_CLIPS + i * 4u, 0xa5a5a5a5u);
    for (unsigned i = 0; i < 64u; ++i) c->busWrite16(c, g->tex + T_COUNT + i * 2u, counter(i));
    if (!call5(g, syms->column, 0, CTX, 0, 0, 0, 0)) return 0;
    if (((struct ARMCore *)c->cpu)->gprs[0] != (int32_t)steps) {
        fprintf(stderr, "indoor light case %u returned wrong status\n", t); ++failures; return 0;
    }
    for (unsigned p = 0; p < 2u; ++p)
        for (unsigned i = 0; i < W * H; ++i) {
            unsigned x = i % W, y = i / W;
            unsigned expected = p == page && x >= RAY_X && x < RAY_X + ray_px[which] ? want[y] : 0xa5u;
            if (c->busRead8(c, PAGE + p * 0xa000u + i) != expected) {
                fprintf(stderr, "indoor light case %u page %u pixel %u differs\n", t, p, i); ++failures; return 0;
            }
        }
    for (unsigned i = 0; i < CTX_WORDS; ++i) if (c->busRead32(c, CTX + i * 4u) != want_state[i]) {
        fprintf(stderr, "indoor light case %u state word %u differs\n", t, i); ++failures; return 0;
    }
    for (unsigned i = 0; i < 14u; ++i) {
        uint32_t expected = i == 0u && want_state[S_CP] != COLUMN_CLIPS ?
            (d16 >> 13) | (unsigned)tp << 16 | (unsigned)bot << 24 : 0xa5a5a5a5u;
        if (c->busRead32(c, COLUMN_CLIPS + i * 4u) != expected) {
            fprintf(stderr, "indoor light case %u checkpoint %u differs\n", t, i); ++failures; return 0;
        }
    }
    for (unsigned i = 0; i < 64u; ++i)
        if (c->busRead16(c, g->tex + T_COUNT + i * 2u) != (uint16_t)(counter(i) + painted[i])) {
            fprintf(stderr, "indoor light case %u texture counter %u differs\n", t, i); ++failures; return 0;
        }
    return g->last_cycles;
}

/* Every production boundary starts with an open window. A terminal wall or
 * map edge closes it and MUST record one final checkpoint, including when
 * a floor or ceiling already consumed the whole window. Exercise that
 * contract independently of the outdoor fixture's open boundaries.
 * The 864 cases cross three endings, six geometries, counts 0/13/14, both
 * axes, both pages, both texture lanes and 80/160-row windows. */
/* R3DFrame (r3d_int.h), bytes */
enum { F_EZ4 = 12, F_HOR = 40, F_CELLS = 84, F_MW = 88, F_MH = 92, F_SKY = 108, F_SKYANG = 112, F_SKYPX = 128, F_SKY_DV = 140,
       FRAME_WORDS = F_SKY_DV / 4 + 3 };
/* the sky's constant top cap for every row: no projected sky or texture takes part */
static void constant_sky(struct mCore *c, const ColumnSymbols *syms)
{
    c->busWrite32(c, syms->frame + F_SKY, TEX);
    c->busWrite32(c, syms->frame + F_SKYANG, 0);
    c->busWrite32(c, syms->frame + F_SKYPX, 0xfffffff0u);  /* including wrap */
    c->busWrite32(c, syms->frame + F_SKY_DV, 0);
    c->busWrite32(c, syms->frame + F_SKY_DV + 4u, H + 1u);
    c->busWrite32(c, syms->frame + F_SKY_DV + 8u, H + 2u);
    c->busWrite16(c, syms->colang, 0);
}
static uint64_t terminal_fixture(Game *g, const ColumnSymbols *syms, int which, unsigned t)
{
    static const unsigned counts[] = { 0u, 13u, 14u };
    struct mCore *c = g->core;
    uint32_t state[CTX_WORDS] = {0}, want_state[CTX_WORDS], cells[4];
    uint32_t clips[14], frame[FRAME_WORDS];
    unsigned painted[64] = {0}, sky_pixels = 0, n = t;
    unsigned side = n % 2u; n /= 2u;
    unsigned page = n % 2u; n /= 2u;
    unsigned pair = n % 2u; n /= 2u;
    unsigned tall = n % 2u; n /= 2u;
    unsigned ncp = counts[n % 3u]; n /= 3u;
    unsigned geometry = n % 6u, ending = n / 6u;
    unsigned edge = ending != 0u, sky = ending == 2u, wall = edge ? 1u : 3u;
    const unsigned distance = 0x8000u, d16 = distance * 64u, proj = 64u;
    const int eye = 1024;
    int top = pair ? 7 : 0, bottom = tall ? 160 : 80, bot = bottom, ceiling_top = top;
    int hor = (top + bottom) / 2, floor = eye - 2048, ceiling = eye + 2048;
    uint8_t want[H];
    if (sky) {
        static const int below[] = { 4224, 5120, 128, 4096, 128, 4224 };
        floor = eye - below[geometry];
    } else {
        if (geometry == 1u || geometry == 3u || geometry == 4u) floor = eye - 128;
        if (geometry == 2u || geometry == 3u || geometry == 5u) ceiling = eye + 128;
    }
    if (geometry == 4u) hor = top - 32;       /* floor consumes the whole window */
    if (geometry == 5u) hor = bottom + 32;   /* ceiling, or sky above a low block */
    int scale = (int)((proj * ((1u << 26) / (d16 >> 13))) >> 15);
    int floor_row = (hor * 4096 + 2048 + (eye - floor) * scale) >> 12;
    int ceiling_row = (hor * 4096 + 2048 + (eye - ceiling) * scale) >> 12;
    memset(want, 0xa5, sizeof want);
    /* Scalar surface intersections: clip each visible plane to the input
     * window, then fill the remaining wall or sky. Constant source texels
     * deliberately make this independent of the ARM interpolation loops. */
    if (eye > floor && floor_row < bot) {
        bot = floor_row > top ? floor_row : top;
        for (int y = bot; y < bottom; ++y) { want[y] = mapped(3, 8); ++painted[1]; }
    }
    if (sky) {
        int block_row = (hor * 4096 + 2048 + (eye - floor - 4096) * scale) >> 12;
        int start = block_row > top ? block_row : top;
        for (int y = start; y < bot; ++y) { want[y] = mapped(3, 8u - side); ++painted[wall]; }
        if (start < bot) bot = start;
        for (int y = top; y < bot; ++y) { want[y] = 3; ++sky_pixels; }
    } else {
        if (eye < ceiling && ceiling_row > top) {
            ceiling_top = ceiling_row < bot ? ceiling_row : bot;
            for (int y = top; y < ceiling_top; ++y) { want[y] = mapped(3, 8); ++painted[2]; }
        }
        for (int y = ceiling_top; y < bot; ++y) { want[y] = mapped(3, 8u - side); ++painted[wall]; }
    }
    cells[0] = (uint32_t)(uint8_t)(floor / 128) << 24 | (sky ? 255u : 2u) << 16 | 1u << 8;
    cells[1] = (uint32_t)(uint8_t)(ceiling / 128) | 8u << 8;
    cells[2] = 3u; cells[3] = 0;
    state[side] = distance; state[1u - side] = 0x40000000u;
    state[2u + side] = 65536u; state[3u - side] = 0x40000000u;
    state[4u + side] = edge ? 0u : 1u;
    state[S_IX] = state[S_IY] = 1u; state[S_LOOK] = COLUMN_LOOKS;
    state[S_CLS] = COLUMN_LOOK; state[S_CELLS] = COLUMN_MAP; state[S_MAXD] = 3u << 16;
    state[S_LIMIT] = COLUMN_LIMITS + 72u;
    state[S_RDX + side] = 65536u; state[S_STX] = state[S_STY] = 1u;
    state[S_FZ4] = (uint32_t)floor; state[S_CZ4] = (uint32_t)ceiling;
    state[S_FTEX] = 1u; state[S_CTEX] = sky ? 255u : 2u; state[S_LIGHT] = 8u; state[S_SKY] = sky;
    state[S_YTOP] = (uint32_t)top; state[S_YBOT] = (uint32_t)bottom;
    state[S_COL] = PAGE + page * 0xa000u + RAY_X; state[S_CM] = ROWS; state[S_CP] = COLUMN_CLIPS + ncp * 4u; state[S_CPEND] = COLUMN_CLIPS + 56u;
    state[S_EZ4] = eye; state[S_HOR12] = (uint32_t)(hor * 4096 + 2048); state[S_PROJ] = proj;
    state[S_EARLY] = COLUMN_TALLEST; state[S_HOR] = (uint32_t)hor;
    state[S_INVPROJ] = UINT32_MAX / proj; state[S_EZ] = eye * 4096u; state[S_AMB] = 8u; state[S_STYLE] = pair | (which == SHARP ? 2u : 0u);
    ray_constants(c, syms, state);
    memcpy(want_state, state, sizeof state);
    if (!edge) { want_state[side] += 65536u; want_state[4u + side] = 0; want_state[S_IDX] = 1u; want_state[S_CLS] = COLUMN_LOOK + 1u; }
    want_state[S_SIDE] = side; want_state[S_YTOP] = want_state[S_YBOT] = (uint32_t)bot;
    want_state[S_CP] = COLUMN_CLIPS + 4u * (ncp < 14u ? ncp + 1u : 14u); want_state[S_D16] = d16;
    for (unsigned i = 0; i < 14u; ++i) {
        clips[i] = 0xa500005au + i * 0x01010100u;
        c->busWrite32(c, COLUMN_CLIPS + i * 4u, clips[i]);
    }
    clips[ncp < 14u ? ncp : 13u] = (d16 >> 13) | (unsigned)bot << 16 | (unsigned)bot << 24;
    for (unsigned p = 0; p < 2u; ++p)
        for (unsigned i = 0; i < W * H; i += 4) c->busWrite32(c, PAGE + p * 0xa000u + i, 0xa5a5a5a5u);
    for (unsigned i = 0; i < GUARD; i += 4) {
        c->busWrite32(c, CTX - GUARD + i, 0xd7d7d7d7u);
        c->busWrite32(c, CTX + sizeof state + i, 0xd7d7d7d7u);
        c->busWrite32(c, COLUMN_MAP - GUARD + i, 0xd7d7d7d7u);
        c->busWrite32(c, COLUMN_MAP + sizeof cells + i, 0xd7d7d7d7u);
        c->busWrite32(c, COLUMN_CLIPS - GUARD + i, 0xd7d7d7d7u);
        c->busWrite32(c, COLUMN_CLIPS + sizeof clips + i, 0xd7d7d7d7u);
    }
    for (unsigned i = 0; i < CTX_WORDS; ++i) c->busWrite32(c, CTX + i * 4u, state[i]);
    for (unsigned i = 0; i < 4u; ++i) c->busWrite32(c, COLUMN_MAP + i * 4u, cells[i]);
    column_looks(c, 2u);
    for (unsigned i = 0; i < 64u; ++i) c->busWrite16(c, g->tex + T_COUNT + i * 2u, counter(i));
    constant_sky(c, syms);
    for (unsigned i = 0; i < FRAME_WORDS; ++i) frame[i] = c->busRead32(c, syms->frame + i * 4u);
    frame[F_SKYPX / 4u] += sky_pixels;
    if (!call5(g, syms->column, 0, CTX, 0, 0, 0, 0)) return 0;
    if (((struct ARMCore *)c->cpu)->gprs[0] != 1) {
        fprintf(stderr, "terminal column case %u did not finish\n", t); ++failures; return 0;
    }
    for (unsigned p = 0; p < 2u; ++p)
        for (unsigned i = 0; i < W * H; ++i) {
            unsigned x = i % W, y = i / W;
            unsigned expected = p == page && x >= RAY_X && x < RAY_X + ray_px[which] ? want[y] : 0xa5;
            if (c->busRead8(c, PAGE + p * 0xa000u + i) != expected) {
                fprintf(stderr, "terminal column case %u page %u pixel %u differs\n", t, p, i); ++failures; return 0;
            }
        }
    for (unsigned i = 0; i < CTX_WORDS; ++i) if (c->busRead32(c, CTX + i * 4u) != want_state[i]) {
        fprintf(stderr, "terminal column case %u state word %u: %08x expected %08x\n", t, i,
                c->busRead32(c, CTX + i * 4u), want_state[i]); ++failures; return 0;
    }
    for (unsigned i = 0; i < 14u; ++i) if (c->busRead32(c, COLUMN_CLIPS + i * 4u) != clips[i]) {
        fprintf(stderr, "terminal column case %u checkpoint %u differs\n", t, i); ++failures; return 0;
    }
    for (unsigned i = 0; i < 64u; ++i)
        if (c->busRead16(c, g->tex + T_COUNT + i * 2u) != (uint16_t)(counter(i) + painted[i])) {
            fprintf(stderr, "terminal column case %u texture counter %u differs\n", t, i); ++failures; return 0;
        }
    for (unsigned i = 0; i < 4u; ++i) if (c->busRead32(c, COLUMN_MAP + i * 4u) != cells[i]) {
        fprintf(stderr, "terminal column case %u modified its map\n", t); ++failures; return 0;
    }
    for (unsigned i = 0; i < FRAME_WORDS; ++i) if (c->busRead32(c, syms->frame + i * 4u) != frame[i]) {
        fprintf(stderr, "terminal column case %u frame word %u differs\n", t, i); ++failures; return 0;
    }
    for (unsigned i = 0; i < 4096u; ++i) if (c->busRead8(c, TEX + i) != 3u) {
        fprintf(stderr, "terminal column case %u modified source texel %u\n", t, i); ++failures; return 0;
    }
    for (unsigned i = 0; i < GUARD; ++i)
        if (c->busRead8(c, CTX - GUARD + i) != 0xd7 || c->busRead8(c, CTX + sizeof state + i) != 0xd7 ||
            c->busRead8(c, COLUMN_MAP - GUARD + i) != 0xd7 || c->busRead8(c, COLUMN_MAP + sizeof cells + i) != 0xd7 ||
            c->busRead8(c, COLUMN_CLIPS - GUARD + i) != 0xd7 || c->busRead8(c, COLUMN_CLIPS + sizeof clips + i) != 0xd7) {
            fprintf(stderr, "terminal column case %u escaped a guard\n", t); ++failures; return 0;
        }
    return g->last_cycles;
}

static int pick(uint32_t *n, int k)
{
    *n = *n * 1664525u + 1013904223u;
    return (int)(*n >> 16) % k;
}

/* A ray's list of near characters (r3d_int.h, r3d_hide_behind): each entry has the rows of those before it too. Those
 * the ray has passed at a distance are in force there, but it only looks when it finds a boundary. */
typedef struct Holes {
    unsigned count, d8[3], top[3], bot[3];
} Holes;
static Holes make_holes(uint32_t *n, unsigned distance)
{
    Holes h = {0};
    unsigned d8 = 0, top = 30u + (unsigned)pick(n, 90), bot = top + 16u + (unsigned)pick(n, 20);
    h.count = 1u + (unsigned)pick(n, 3);
    for (unsigned i = 0; i < h.count; ++i) {
        d8 += (unsigned)pick(n, (int)(distance >> 7)) + !i;
        h.d8[i] = d8; h.top[i] = top; h.bot[i] = bot;
        top -= (unsigned)pick(n, 15); bot += (unsigned)pick(n, 15);
        if (bot > H) bot = H;
    }
    return h;
}
static unsigned holes_passed(const Holes *h, unsigned distance)
{
    unsigned i = 0;
    while (i < h->count && h->d8[i] << 7 <= distance) ++i;
    return i;
}
static uint32_t hole_word(const Holes *h, unsigned i)
{ return i < h->count ? h->d8[i] | h->top[i] << 16 | h->bot[i] << 24 : 0xffffu; }

/* Doors, lifts, and roofs seen from under the sky: a boundary into a cell with heights of its own. A scalar version of
 * the rules (core/native/README.md, plat_view3d) against the ARM code. The words of a door or a lift hold other
 * heights than r3d_mover has for it, so that using them shows. From case 4096 on, characters and the display's panels
 * hide a part of it. */
#define HOLE_LIST 0x02001940u
static uint64_t heights_fixture(Game *g, const ColumnSymbols *syms, int which, unsigned t)
{
    enum { DOOR, LIFT, ROOF, ROOF_PLAIN, DOOR_OUTSIDE, LIFT_OUTSIDE, ROOF_NO_LOOK, DOOR_TO_SKY, KINDS };
    struct mCore *c = g->core;
    uint32_t state[CTX_WORDS] = {0}, want_state[CTX_WORDS], cells[6], n = t * 2654435761u;
    const unsigned kind = t % KINDS, side = (unsigned)pick(&n, 2), page = (unsigned)pick(&n, 2), proj = 40u + (unsigned)pick(&n, 5) * 15u;
    const int mover = kind == DOOR || kind == LIFT || kind == DOOR_OUTSIDE || kind == LIFT_OUTSIDE || kind == DOOR_TO_SKY;
    const int sky = kind >= ROOF && kind != DOOR_TO_SKY, to_sky = kind == LIFT_OUTSIDE || kind == DOOR_TO_SKY;
    const int whole = mover ? 16 : 128;                 /* a mover stands at any whole unit */
    const unsigned distance = 0x1800u + (unsigned)pick(&n, 30) * 0x1000u, d16 = distance * 64u, light = 8u, ambient = 10u;
    const unsigned raw = pick(&n, 3) ? 8u : pick(&n, 2) ? 0u : 12u, incoming = raw ? raw : ambient;
    const unsigned ftex = pick(&n, 3) ? 1u : 3u, ctex = to_sky ? 255u : pick(&n, 3) ? 2u : 4u;
    const int floor = (pick(&n, 9) - 4) * 128, ceiling = floor + (4 + pick(&n, 24)) * 128;
    const int nfloor = pick(&n, 3) ? floor : floor + (pick(&n, 33) - 16) * whole;
    const int nceiling = pick(&n, 4) ? nfloor + pick(&n, 24 * 128 / whole + 1) * whole : ceiling;
    const int roof = kind == ROOF_PLAIN || kind == ROOF_NO_LOOK ? 127 : floor / 128 + pick(&n, 30);
    const int eye = floor + 64 * (pick(&n, 40) - 2), top = pick(&n, 20), cut = pick(&n, 13), bottom = (pick(&n, 2) ? 160 : 80) - cut;
    const int hor = pick(&n, 200) - 20, scale = (int)((proj * ((1u << 26) / (d16 >> 13))) >> 15);
    const unsigned step_light = light - side - 1u;
    unsigned painted[64] = {0}, sky_pixels = 0, passed = 0;
    int tp = top, bot = bottom;
    uint8_t want[H];
    uint32_t hide[CTX_WORDS] = {0};
    Holes holes = {0};
    hide_rows(hide, NO_COVER, NO_COVER, NO_COVER, NO_COVER);
    if (t >= 4096u) {
        unsigned cover0 = NO_COVER, cover1 = NO_COVER;
        if (pick(&n, 3) == 0) { cover0 = (unsigned)pick(&n, 100); cover1 = cover0 + 1u + (unsigned)pick(&n, 60); }
        holes = make_holes(&n, distance);
        passed = holes_passed(&holes, distance);
        hide_rows(hide, cover0, cover1, passed ? holes.top[passed - 1u] : NO_COVER, passed ? holes.bot[passed - 1u] : NO_COVER);
    }
#define ROW(z) ((hor * 4096 + 2048 + (eye - (z)) * scale) >> 12)
#define PAINT(y, value, tex) do { if (!hidden_row(hide, (unsigned)(y))) { want[y] = (value); ++painted[tex]; } } while (0)
    memset(want, 0xa5, sizeof want);
    if ((nfloor != floor || ftex != 1u || incoming != light) && eye > floor && ROW(floor) < bot) {
        int y = ROW(floor) > tp ? ROW(floor) : tp, end = bot;
        for (bot = y; y < end; ++y) PAINT(y, mapped(3, light), 1);
    }
    if (!sky && (to_sky || nceiling != ceiling || ctex != 2u || incoming != light) && eye < ceiling && ROW(ceiling) > tp) {
        int end = ROW(ceiling) < bot ? ROW(ceiling) : bot;
        for (; tp < end; ++tp) PAINT(tp, mapped(3, light), 2);
    }
    if (nfloor > floor && tp < bot) {
        int y = ROW(nfloor) > tp ? ROW(nfloor) : tp, end = ROW(floor) < bot ? ROW(floor) : bot, start = y;
        for (; y < end; ++y) PAINT(y, mapped(3, step_light), ftex);
        if (start < bot) bot = start;
    }
    if (!to_sky && tp < bot) {
        int over = ceiling;
        if (sky) {
            over = roof != 127 ? roof * 128 : floor + 4096;
            if (over < nceiling) over = nceiling;
            for (; tp < bot && tp < ROW(over); ++tp) { want[tp] = 3; ++sky_pixels; }
        }
        if (nceiling < over)
            for (; tp < bot && tp < ROW(nceiling); ++tp) PAINT(tp, mapped(3, step_light), ctex);
    }
#undef PAINT
#undef ROW
    cells[0] = (sky ? 0x00ff0100u : 0x00020100u) | (uint32_t)(uint8_t)(floor / 128) << 24;
    cells[1] = (uint32_t)(uint8_t)(ceiling / 128) | light << 8;
    cells[2] = ftex << 8 | ctex << 16 | (uint32_t)(uint8_t)(mover ? 99 : nfloor / 128) << 24;
    cells[3] = (uint32_t)(uint8_t)(mover ? -99 : nceiling / 128) | raw << 8 |
               (!mover ? 0u : kind == LIFT || kind == LIFT_OUTSIDE ? 0x20000u : 0x10000u);
    cells[4] = 0x00020100u; cells[5] = 0x00000820u;
    state[side] = distance; state[1u - side] = 0x40000000u;
    state[2u + side] = 65536u; state[3u - side] = 0x40000000u;
    state[4u + side] = 2u;
    state[S_IX] = state[S_IY] = 1u; state[S_LOOK] = COLUMN_LOOKS;
    state[S_CLS] = COLUMN_LOOK; state[S_CELLS] = COLUMN_MAP; state[S_MAXD] = distance + 65536u;
    state[S_LIMIT] = COLUMN_LIMITS + 72u;
    state[S_RDX + side] = 65536u; state[S_STX] = state[S_STY] = 1u;
    state[S_FZ4] = (uint32_t)floor; state[S_CZ4] = (uint32_t)ceiling;
    state[S_FTEX] = 1u; state[S_CTEX] = sky ? 255u : 2u; state[S_LIGHT] = light; state[S_SKY] = (uint32_t)sky;
    state[S_YTOP] = (uint32_t)top; state[S_YBOT] = (uint32_t)bottom;
    state[S_COL] = PAGE + page * 0xa000u + RAY_X; state[S_CM] = ROWS; state[S_CP] = COLUMN_CLIPS; state[S_CPEND] = COLUMN_CLIPS + 56u;
    state[S_EZ4] = (uint32_t)eye; state[S_HOR12] = (uint32_t)(hor * 4096 + 2048);
    state[S_PROJ] = proj; state[S_EARLY] = COLUMN_TALLEST; state[S_HOR] = (uint32_t)hor;
    state[S_INVPROJ] = UINT32_MAX / proj; state[S_EZ] = (uint32_t)(eye * 4096);
    state[S_AMB] = ambient; state[S_STYLE] = (t >> 3 & 1u) | (which == SHARP ? 2u : 0u);
    ray_constants(c, syms, state);
    memcpy(want_state, state, sizeof state);
    if (t >= 4096u) {
        for (unsigned i = 0; i < 4u; ++i) c->busWrite32(c, HOLE_LIST + i * 4u, hole_word(&holes, i));
        hide_rows(state, hide[S_COVER0], hide[S_COVER1], NO_COVER, NO_COVER);
        hide_rows(want_state, hide[S_COVER0], hide[S_COVER1], hide[S_HOLE0], hide[S_HOLE1]);
        state[S_HOLE] = HOLE_LIST; want_state[S_HOLE] = HOLE_LIST + passed * 4u;
        for (unsigned i = 0; i < 2u; ++i) {
            const unsigned at = (hole_word(&holes, i ? passed : 0u) & 0xffffu) << 7;
            if (at < state[S_FAR]) (i ? want_state : state)[S_MAXD] = at;
        }
    }
    const unsigned steps = tp >= bot ? 1u : 2u;
    want_state[side] += steps * 65536u; want_state[4u + side] -= steps;
    want_state[S_IDX] = steps; want_state[S_SIDE] = side;
    want_state[S_CLS] = mover ? 256u : kind == ROOF_NO_LOOK ? 255u : COLUMN_LOOK + 1u;
    want_state[S_FZ4] = (uint32_t)nfloor; want_state[S_CZ4] = (uint32_t)nceiling; want_state[S_SKY] = (uint32_t)to_sky;
    want_state[S_FTEX] = ftex; want_state[S_CTEX] = ctex; want_state[S_LIGHT] = incoming;
    want_state[S_YTOP] = (uint32_t)tp; want_state[S_YBOT] = (uint32_t)bot;
    want_state[S_CP] = COLUMN_CLIPS + 4u * (tp != top || bot != bottom); want_state[S_D16] = d16;
    for (unsigned p = 0; p < 2u; ++p)
        for (unsigned i = 0; i < W * H; i += 4) c->busWrite32(c, PAGE + p * 0xa000u + i, 0xa5a5a5a5u);
    for (unsigned i = 0; i < CTX_WORDS; ++i) c->busWrite32(c, CTX + i * 4u, state[i]);
    for (unsigned i = 0; i < 6u; ++i) c->busWrite32(c, COLUMN_MAP + i * 4u, cells[i]);
    column_looks(c, 3u);
    if (kind == ROOF_NO_LOOK) c->busWrite8(c, COLUMN_LOOKS + 1u, 255);
    for (unsigned i = 0; i < 256u; ++i) c->busWrite8(c, COLUMN_ROOFS + i, i == COLUMN_LOOK + 1u ? (uint8_t)roof : 0x55);
    c->busWrite32(c, syms->mover, 1u);
    c->busWrite32(c, syms->mover + 4u, (uint32_t)nfloor);
    c->busWrite32(c, syms->mover + 8u, (uint32_t)nceiling);
    for (unsigned i = 0; i < 14u; ++i) c->busWrite32(c, COLUMN_CLIPS + i * 4u, 0xa5a5a5a5u);
    for (unsigned i = 0; i < 64u; ++i) c->busWrite16(c, g->tex + T_COUNT + i * 2u, counter(i));
    constant_sky(c, syms);
    /* (r3d_cell_roof looks at the solid cells around: there are none) */
    c->busWrite32(c, syms->frame + F_CELLS, COLUMN_MAP);
    c->busWrite32(c, syms->frame + F_MW, 3); c->busWrite32(c, syms->frame + F_MH, 1);
    if (!call5(g, syms->column, 0, CTX, 0, 0, 0, 0)) return 0;
    if (((struct ARMCore *)c->cpu)->gprs[0] != (int32_t)steps) {
        fprintf(stderr, "heights case %u returned wrong status\n", t); ++failures; return 0;
    }
    for (unsigned p = 0; p < 2u; ++p)
        for (unsigned i = 0; i < W * H; ++i) {
            unsigned x = i % W, y = i / W;
            unsigned expected = p == page && x >= RAY_X && x < RAY_X + ray_px[which] ? want[y] : 0xa5u;
            if (c->busRead8(c, PAGE + p * 0xa000u + i) != expected) {
                fprintf(stderr, "heights case %u (kind %u) page %u row %u differs: %u for %u\n", t, kind, p, y,
                        c->busRead8(c, PAGE + p * 0xa000u + i), expected); ++failures; return 0;
            }
        }
    for (unsigned i = 0; i < CTX_WORDS; ++i) if (c->busRead32(c, CTX + i * 4u) != want_state[i]) {
        fprintf(stderr, "heights case %u (kind %u) state word %u: %08x expected %08x\n", t, kind, i,
                c->busRead32(c, CTX + i * 4u), want_state[i]); ++failures; return 0;
    }
    for (unsigned i = 0; i < 14u; ++i) {
        uint32_t expected = i == 0u && want_state[S_CP] != COLUMN_CLIPS ?
            (d16 >> 13) | (unsigned)tp << 16 | (unsigned)bot << 24 : 0xa5a5a5a5u;
        if (c->busRead32(c, COLUMN_CLIPS + i * 4u) != expected) {
            fprintf(stderr, "heights case %u checkpoint %u differs\n", t, i); ++failures; return 0;
        }
    }
    for (unsigned i = 0; i < 64u; ++i)
        if (c->busRead16(c, g->tex + T_COUNT + i * 2u) != (uint16_t)(counter(i) + painted[i])) {
            fprintf(stderr, "heights case %u texture counter %u differs\n", t, i); ++failures; return 0;
        }
    if (c->busRead32(c, syms->frame + F_SKYPX) != 0xfffffff0u + sky_pixels) {
        fprintf(stderr, "heights case %u painted a wrong number of sky rows\n", t); ++failures; return 0;
    }
    return g->last_cycles;
}

/* All rays of a view at once (r3d_rays): a room of one look with solid walls, from any place in it, to all sides, on
 * a few neighbouring columns with panels and near characters of their own. The scalar version walks a cell at a time.
 * Panels that stand on the last row end the ray.
 * A short view distance leaves rays open: floor and ceiling (or the sky) then run to the horizon. */
#define ROOM_CLIPS 0x02001600u
#define ROOM_DIRS 0x02001800u
#define ROOM_COVERS 0x020018c0u
static uint64_t room_fixture(Game *g, const ColumnSymbols *syms, int which, unsigned t)
{
    enum { MW = 6, MH = 5, RAYS = 6 };
    struct mCore *c = g->core;
    const unsigned px = ray_px[which];
    static uint8_t want[W * H];
    uint32_t state[CTX_WORDS] = {0}, want_state[CTX_WORDS], n = t * 2654435761u, clips[RAYS];
    unsigned painted[64] = {0}, sky_pixels = 0;
    const unsigned page = (unsigned)pick(&n, 2), rays = 1u + (unsigned)pick(&n, RAYS), proj = 40u + (unsigned)pick(&n, 5) * 15u;
    const unsigned first = (unsigned)pick(&n, (int)(W / px - rays) + 1), shift = which == FULL, vh = pick(&n, 2) ? H : 80u;
    const int ex = 0x10000 + pick(&n, 4) * 0x10000 + 0x2000 + pick(&n, 0xc000), ey = 0x10000 + pick(&n, 3) * 0x10000 + 0x2000 + pick(&n, 0xc000);
    const int floor = (pick(&n, 9) - 4) * 128, eye = floor + 64 * (1 + pick(&n, 20)), ceiling = eye + 64 * (1 + pick(&n, 20));
    const int top_unit = (ceiling + 127) / 128 * 128;       /* (heights are whole units of 128) */
    const int hor = 10 + pick(&n, (int)vh - 20), far_ray = pick(&n, 3) == 0, sky = far_ray && pick(&n, 2);
    /* (under the sky no ray gets as far as a wall: 0x2000 of a cell at a slope of 1.5 at most) */
    const unsigned far = sky ? 0x1000u : far_ray ? 0x8000u + (unsigned)pick(&n, 0x7fff) : 40u << 16;
    const int covered = pick(&n, 3) == 0, characters = pick(&n, 2);
    const unsigned light = 8u, look = pick(&n, 3) ? COLUMN_LOOK : 256u;  /* 256: a mover's cell, the ray looks at the next one */
    memset(want, 0xa5, sizeof want);
    for (unsigned i = 0; i < MW * MH; ++i) {
        const unsigned x = i % MW, y = i / MW, solid = !x || !y || x == MW - 1u || y == MH - 1u;
        c->busWrite32(c, COLUMN_MAP + i * 8u, solid ? 3u : (sky ? 0x00ff0100u : 0x00020100u) | (uint32_t)(uint8_t)(floor / 128) << 24);
        c->busWrite32(c, COLUMN_MAP + i * 8u + 4u, solid ? 0u : (uint32_t)(uint8_t)(top_unit / 128) | light << 8);
        c->busWrite8(c, COLUMN_LOOKS + i, solid ? COLUMN_LOOK + 1u : COLUMN_LOOK);
    }
    for (unsigned i = 0; i < COLUMN_LIMIT_COUNT; ++i) c->busWrite8(c, COLUMN_LIMITS + i, 0);
    for (unsigned r = 0; r < rays; ++r) {
        const unsigned col = first + r;
        int32_t dir[2];
        uint32_t step[2], next[2], d, seen;
        uint32_t hide[CTX_WORDS] = {0};
        unsigned cover0 = NO_COVER, cover1 = NO_COVER, passed = 0;
        Holes holes = {0};
        int cell[2] = { ex >> 16, ey >> 16 }, side, bot = (int)vh, tp = 0, last;
        const int longer = pick(&n, 2);
        for (int i = 0; i < 2; ++i) {
            const uint32_t frac = (uint32_t)(i ? ey : ex) & 0xffffu;
            dir[i] = (i == longer ? 0x8000 : 0x100) + pick(&n, 0x10000 >> !longer);
            step[i] = UINT32_MAX / (uint32_t)dir[i];
            if (pick(&n, 2)) dir[i] = -dir[i];
            next[i] = (uint32_t)((uint64_t)step[i] * (dir[i] < 0 ? frac : 0x10000u - frac) >> 16);
        }
        seen = look == 256u ? next[next[0] >= next[1]] : UINT32_MAX;     /* the last boundary the ray looks at */
        do {
            side = next[0] >= next[1];
            d = next[side];
            next[side] += step[side];
            cell[side] += dir[side] < 0 ? -1 : 1;
        } while (cell[0] && cell[1] && cell[0] < MW - 1 && cell[1] < MH - 1);
        for (unsigned i = 0; i < 2u; ++i) {
            c->busWrite32(c, ROOM_DIRS + r * 16u + i * 4u, step[i]);
            c->busWrite32(c, ROOM_DIRS + r * 16u + 8u + i * 4u, (uint32_t)dir[i]);
        }
        if (covered) {                                       /* (one entry for four pixels) */
            cover0 = (col >> shift) * 7u % 100u; cover1 = cover0 + 5u + (col >> shift) % 40u;
            /* (one that hides every row leaves no window to close: the ray may end without a checkpoint) */
            if ((col >> shift) % 4u < 2u) { cover0 += !cover0; cover1 = (col >> shift) % 4u ? H : vh; }
            c->busWrite16(c, ROOM_COVERS + (col >> shift) * 2u, (uint16_t)(cover0 | cover1 << 8));
            if (cover1 >= vh && cover0 < vh) { bot = (int)cover0; cover0 = NO_COVER; }
        }
        last = bot;
        if (characters && r % 4u != 3u) holes = make_holes(&n, d);
        for (unsigned i = 0; i < holes.count; ++i) c->busWrite32(c, syms->holes + col * 16u + i * 4u, hole_word(&holes, i));
        c->busWrite8(c, syms->nclips + col, holes.count);
        if (d < far) seen = d;
        if (seen < far) passed = holes_passed(&holes, seen);
        hide_rows(hide, cover0, cover1, passed ? holes.top[passed - 1u] : NO_COVER, passed ? holes.bot[passed - 1u] : NO_COVER);
#define PAINT(y, value, tex) do { if (!hidden_row(hide, (unsigned)(y))) { \
            memset(want + (unsigned)(y) * W + col * px, (value), px); ++painted[tex]; } } while (0)
        if (d < far) {
            const int scale = (int)((proj * ((1u << 26) / (d >> 7))) >> 15);
            const int floor_row = (hor * 4096 + 2048 + (eye - floor) * scale) >> 12;
            const int ceiling_row = (hor * 4096 + 2048 + (eye - top_unit) * scale) >> 12;
            if (floor_row < bot) bot = floor_row > 0 ? floor_row : 0;
            for (int y = bot; y < last; ++y) PAINT(y, mapped(3, light), 1);
            for (; tp < bot && tp < ceiling_row; ++tp) PAINT(tp, mapped(3, light), 2);
            for (int y = tp; y < bot; ++y) PAINT(y, mapped(3, light - (unsigned)side), 3);
            clips[r] = d >> 7 | (unsigned)bot << 16 | (unsigned)bot << 24;
        } else {
            for (int y = hor; y < last; ++y) PAINT(y, mapped(3, light), 1);
            for (int y = 0; y < hor && y < last && !sky; ++y) PAINT(y, mapped(3, light), 2);
            for (int y = 0; y < hor && y < last && sky; ++y, ++sky_pixels) memset(want + (unsigned)y * W + col * px, 3, px);
            clips[r] = 0;
        }
#undef PAINT
    }
    state[S_LOOK] = COLUMN_LOOKS; state[S_CELLS] = COLUMN_MAP; state[S_MAXD] = far; state[S_LIMIT] = COLUMN_LIMITS + 72u;
    state[S_COL] = PAGE + page * 0xa000u + first * px; state[S_CM] = ROWS; state[S_C] = first;
    state[S_EZ4] = (uint32_t)eye; state[S_HOR12] = (uint32_t)(hor * 4096 + 2048);
    state[S_PROJ] = proj; state[S_EARLY] = COLUMN_TALLEST; state[S_HOR] = (uint32_t)hor;
    state[S_INVPROJ] = UINT32_MAX / proj; state[S_EZ] = (uint32_t)(eye * 4096);
    state[S_AMB] = 8u; state[S_STYLE] = (t & 1u) | (which == SHARP ? 2u : 0u);
    ray_constants(c, syms, state);
    state[S_DIR] = ROOM_DIRS; state[S_N] = first + rays; state[S_STEP] = px; state[S_COVERS] = covered ? ROOM_COVERS : 0u;
    state[S_COVSH] = shift; state[S_HOLES] = (uint32_t)characters;
    state[S_SEC0] = (uint32_t)top_unit; state[S_SEC0 + 1] = 1u; state[S_SEC0 + 2] = sky ? 255u : 2u; state[S_SEC0 + 3] = light;
    state[S_CP0] = ROOM_CLIPS; state[S_CPEND0] = ROOM_CLIPS + 56u;
    state[S_IDX0] = (uint32_t)((ey >> 16) * MW + (ex >> 16)); state[S_SKY0] = (uint32_t)sky; state[S_VH] = vh; state[S_FZ0] = (uint32_t)floor;
    state[S_CLS0] = look;
    for (int i = 0; i < 4; ++i) {                            /* x up, x down, y up, y down */
        const int at = i < 2 ? ex : ey, size = i < 2 ? MW : MH, stride = i < 2 ? 1 : MW;
        uint32_t *a = &state[S_AXES + i * 4];
        a[0] = (uint32_t)(i & 1 ? at >> 16 : size - 1 - (at >> 16));
        a[1] = (uint32_t)(i & 1 ? -stride : stride);
        a[2] = i & 1 ? UINT32_MAX : 1u;
        a[3] = i & 1 ? (uint32_t)at & 0xffffu : 0x10000u - ((uint32_t)at & 0xffffu);
    }
    memcpy(want_state, state, sizeof state);
    want_state[S_DIR] += rays * 16u; want_state[S_C] += rays; want_state[S_COL] += rays * px;
    want_state[S_CP0] += rays * 56u; want_state[S_CPEND0] += rays * 56u;
    for (unsigned p = 0; p < 2u; ++p)
        for (unsigned i = 0; i < W * H; i += 4) c->busWrite32(c, PAGE + p * 0xa000u + i, 0xa5a5a5a5u);
    for (unsigned i = 0; i < CTX_WORDS; ++i) c->busWrite32(c, CTX + i * 4u, state[i]);
    for (unsigned i = 0; i < RAYS * 14u; ++i) c->busWrite32(c, ROOM_CLIPS + i * 4u, 0xa5a5a5a5u);
    for (unsigned i = 0; i < 64u; ++i) c->busWrite16(c, g->tex + T_COUNT + i * 2u, counter(i));
    if (first) c->busWrite8(c, syms->nclips + first - 1u, 0xd7);
    if (first + rays < 120u) c->busWrite8(c, syms->nclips + first + rays, 0xd7);
    constant_sky(c, syms);
    c->busWrite32(c, syms->frame + F_EZ4, (uint32_t)eye);
    c->busWrite32(c, syms->frame + F_HOR, (uint32_t)hor);
    if (!call5(g, syms->rays, 0, CTX, 0, 0, 0, 0)) return 0;
    for (unsigned p = 0; p < 2u; ++p)
        for (unsigned i = 0; i < W * H; ++i) {
            const unsigned expected = p == page ? want[i] : 0xa5u;
            if (c->busRead8(c, PAGE + p * 0xa000u + i) != expected) {
                fprintf(stderr, "room case %u page %u pixel %u,%u is %u, expected %u\n", t, p, i % W, i / W,
                        c->busRead8(c, PAGE + p * 0xa000u + i), expected); ++failures; return 0;
            }
        }
    /* (a ray's own words are left as the last one had them) */
    for (unsigned i = 0; i < CTX_WORDS; ++i)
        if ((i == S_COL || i == S_C || (i > S_SKY && i < S_HOLE) || i >= S_DIR || i == S_LOOK || i == S_CELLS || i == S_ROWS ||
             i == S_RECIP || i == S_PROJ || i == S_EZ4 || i == S_HOR12 || (i >= S_STYLE && i <= S_LIMIT) || i == S_PLANES) &&
            c->busRead32(c, CTX + i * 4u) != want_state[i]) {
            fprintf(stderr, "room case %u state word %u: %08x expected %08x\n", t, i, c->busRead32(c, CTX + i * 4u), want_state[i]);
            ++failures; return 0;
        }
    for (unsigned r = 0; r < RAYS; ++r) {
        const unsigned count = r < rays && clips[r] != 0u;
        for (unsigned i = 0; i < 14u; ++i)
            if (c->busRead32(c, ROOM_CLIPS + r * 56u + i * 4u) != (i < count ? clips[r] : 0xa5a5a5a5u)) {
                fprintf(stderr, "room case %u ray %u checkpoint %u: %08x, not %08x\n", t, r, i,
                        c->busRead32(c, ROOM_CLIPS + r * 56u + i * 4u), i < count ? clips[r] : 0xa5a5a5a5u);
                ++failures; return 0;
            }
        if (r < rays && c->busRead8(c, syms->nclips + first + r) != count) {
            fprintf(stderr, "room case %u ray %u: wrong number of checkpoints\n", t, r); ++failures; return 0;
        }
    }
    if ((first && c->busRead8(c, syms->nclips + first - 1u) != 0xd7) ||
        (first + rays < 120u && c->busRead8(c, syms->nclips + first + rays) != 0xd7)) {
        fprintf(stderr, "room case %u changed a neighbour's checkpoints\n", t); ++failures; return 0;
    }
    for (unsigned i = 0; i < 64u; ++i)
        if (c->busRead16(c, g->tex + T_COUNT + i * 2u) != (uint16_t)(counter(i) + painted[i])) {
            fprintf(stderr, "room case %u texture counter %u differs\n", t, i); ++failures; return 0;
        }
    if (c->busRead32(c, syms->frame + F_SKYPX) != 0xfffffff0u + sky_pixels) {
        fprintf(stderr, "room case %u painted a wrong number of sky rows\n", t); ++failures; return 0;
    }
    return g->last_cycles;
}

/* Exercise the full view's ARM sprite kernel (r3d_sprite_two), including the
 * two separately transparent lanes. Check all VRAM bytes, not just the target column.
 * Source texture and colormap live in the fixture's VRAM scratch.
 * Include signed column offsets, nonzero mapped-to-zero indices, and
 * fractions that repeat or skip source rows. */
/* Deliberately vary both background bytes with the row and page:
 * a magnified partially transparent texel must not carry the last
 * destination row's background into the current row. */
static uint16_t sprite_background(unsigned page, unsigned row, unsigned col)
{
    unsigned lo = (row * 37u + col * 19u + page * 13u + 0x3au) & 255u;
    unsigned hi = (row * 53u + col * 11u + page * 29u + 0xc7u) & 255u;
    return (uint16_t)(lo | hi << 8);
}

static uint64_t sprite_pair_fixture(Game *g, uint32_t fn, unsigned t, int *mag)
{
    static const unsigned lengths[] = {1, 2, 3, 7, 15, 32, 64, 80};
    static const unsigned widths[] = {4, 8, 16, 32, 64};
    static const unsigned steps[] = {0, 1, 0x4000, 0x7fff, 0x8000,
                                     0xc000, 0xc001, 0xffff, 0x10000, 0x18000};
    struct mCore *c = g->core;
    unsigned n = lengths[(t >> 3) % 8u], iw = widths[(t >> 6) % 5u];
    unsigned step = steps[(t / 320u) % 10u], page = t & 1u, pattern = (t >> 1) & 3u;
    unsigned phase = (t * 1709u) & 65535u, light = (t >> 4) % 16u;
    unsigned rows = 4096u / iw, y0 = (t * 13u) % (H - n + 1u);
    const unsigned px = ray_px[FULL], x0 = (t * 7u) % (W / px) * px;
    phase += ((t * 7u) % (rows / 3u)) << 16;
    int left = (t & 4u) ? (int)iw - 1 : 0;
    int du = (t & 4u) ? -(int)(iw - 1u) : (int)(iw - 1u);
    uint8_t pixels[4096], want[80][4];
    unsigned y, j;
    /* Keep every sampled row in the source image, even on skip steps. */
    while (n > 1u && ((phase + (n - 1u) * step) >> 16) >= rows) --n;
    *mag = n >= 8u && step <= 0xc000u;
    for (j = 0; j < sizeof pixels; ++j) {
        unsigned lane = j % iw;
        unsigned p = 1u + (j * 17u + t) % 255u;
        if (pattern == 1u && lane == (unsigned)left) p = 0;
        if (pattern == 2u && lane == (unsigned)(left + du)) p = 0;
        if (pattern == 3u && (((j / iw) + lane + t) & 3u) != 0u) p = 0;
        pixels[j] = (uint8_t)p;
    }
    for (j = 0; j < sizeof pixels; j += 2u)
        c->busWrite16(c, TEX + j, (uint16_t)(pixels[j] | (unsigned)pixels[j+1u] << 8));
    for (unsigned p = 0; p < 2u; ++p)
        for (j = 0; j < W * H; j += 4u) {
            unsigned row = j / W, x = (j % W) / 2u;
            uint32_t pair = sprite_background(p, row, x) |
                            (uint32_t)sprite_background(p, row, x + 1u) << 16;
            c->busWrite32(c, PAGE + p * 0xa000u + j, pair);
        }
    for (y = 0; y < n; ++y) {
        unsigned row = (phase + y * step) >> 16;
        unsigned a = pixels[row * iw + left], b = pixels[row * iw + left + du];
        for (unsigned x = 0; x < px; ++x) {
            unsigned at = x < px / 2u ? a : b, under = sprite_background(page, y0 + y, (x0 + x) / 2u);
            want[y][x] = at ? mapped(at, light) : (uint8_t)(under >> ((x & 1u) * 8u));
        }
    }
    const uint32_t args[] = { step, CM + light * 256u, iw, (uint32_t)du };
    if (!call_args(g, fn, 0, PAGE + page * 0xa000u + y0 * W + x0,
                   n, TEX + (unsigned)left, phase, args, 4)) return 0;
    for (unsigned p = 0; p < 2u; ++p)
        for (j = 0; j < W * H; ++j) {
            unsigned x = j % W, row = j / W;
            unsigned expected = (sprite_background(p, row, x / 2u) >> ((x & 1u) * 8u)) & 255u;
            if (p == page && x >= x0 && x < x0 + px && row >= y0 && row < y0 + n)
                expected = want[row - y0][x - x0];
            if (c->busRead8(c, PAGE + p * 0xa000u + j) != expected) {
                fprintf(stderr, "sprite pair fixture %u page %u pixel %u differs\n", t, p, j);
                ++failures;
                return 0;
            }
        }
    for (j = 0; j < sizeof pixels; ++j)
        if (c->busRead8(c, TEX + j) != pixels[j]) {
            fprintf(stderr, "sprite pair fixture %u modified source\n", t);
            ++failures; return 0;
        }
    return g->last_cycles;
}

/* Test the actual cartridge's paired sprite span of a full view, not a copy
 * of its algorithm. Vary both lane orientations, magnification/minification,
 * texture-row phases, transparency, both VRAM pages and edge positions.
 * Each call checks the complete page and source, including transparent
 * pixels whose nonzero texels happen to map to palette index zero. */
static uint64_t pair_fixture(Game *g, uint32_t entry, unsigned trial)
{
    static const uint32_t steps[] = {0, 1, 0x7fff, 0x8000, 0xffff, 0x10000, 0x18000, 0x30000};
    struct mCore *c = g->core;
    uint8_t src[4096];
    const unsigned mode = trial & 3u;
    const unsigned left = 1u + (trial * 13u) % 62u;
    const unsigned right = (trial & 4u) ? left - 1u : left + 1u;
    const uint32_t dv = steps[(trial >> 3) & 7u];
    const uint32_t v0 = ((trial * 17u % 64u) << 16) | ((trial * 8191u) & 65535u);
    unsigned n = 1u + (trial * 19u) % 80u;
    unsigned y0, x, light, row;
    uint32_t page, args[4];
    if (dv) {
        unsigned max_n = 1u + ((64u << 16) - 1u - v0) / dv;
        if (n > max_n) n = max_n;
    }
    y0 = (trial * 11u) % (H - n + 1u);
    x = trial * 7u % (W / ray_px[FULL]) * ray_px[FULL];
    light = (trial >> 2) & 15u;
    page = PAGE + ((trial >> 4) & 1u) * 0xa000u;
    for (unsigned i = 0; i < sizeof src; ++i)
        src[i] = (uint8_t)(1u + (i * 31u + trial * 7u) % 255u);
    for (row = 0; row < 64u; ++row) {
        unsigned state = mode == 3u ? row % 4u : mode == 1u ? 3u : mode == 2u ? (trial & 4u ? 1u : 2u) : 0u;
        if (state & 1u) src[row * 64u + left] = 0;
        if (state & 2u) src[row * 64u + right] = 0;
    }
    for (unsigned i = 0; i < sizeof src; i += 2)
        c->busWrite16(c, TEX + i, (uint16_t)(src[i] | (unsigned)src[i + 1u] << 8));
    for (unsigned i = 0; i < W * H; i += 4)
        c->busWrite32(c, page + i, 0x5aa55aa5u);
    for (unsigned i = 0; i < GUARD; i += 2) {
        c->busWrite16(c, page + W * H + i, 0xd7d7);
        if (page != PAGE) c->busWrite16(c, page - GUARD + i, 0xd7d7);
    }
    args[0] = dv; args[1] = CM + light * 256u;
    args[2] = 64u; args[3] = (uint32_t)((int)right - (int)left);
    if (!call_args(g, entry, 0, page + y0 * W + x, n, TEX + left, v0, args, 4)) return 0;
    for (unsigned y = 0; y < H; ++y) {
        for (unsigned col = 0; col < W; col += 2) {
            unsigned lo = 0xa5u, hi = 0x5au;
            if (col >= x && col < x + ray_px[FULL] && y >= y0 && y < y0 + n) {
                unsigned ty = (v0 + (y - y0) * dv) >> 16;
                unsigned a = src[ty * 64u + left], b = src[ty * 64u + right];
                if (a) lo = mapped(a, light);
                if (b) hi = mapped(b, light);
            }
            if (c->busRead16(c, page + y * W + col) != (lo | hi << 8)) {
                fprintf(stderr, "sprite pair case %u pixel %u,%u differs\n", trial, col, y);
                ++failures; return 0;
            }
        }
    }
    for (unsigned i = 0; i < sizeof src; ++i)
        if (c->busRead8(c, TEX + i) != src[i]) {
            fprintf(stderr, "sprite pair case %u modified source\n", trial);
            ++failures; return 0;
        }
    for (unsigned i = 0; i < GUARD; ++i)
        if (c->busRead8(c, page + W * H + i) != 0xd7 ||
            (page != PAGE && c->busRead8(c, page - GUARD + i) != 0xd7)) {
            fprintf(stderr, "sprite pair case %u escaped page\n", trial);
            ++failures; return 0;
        }
    return g->last_cycles;
}

/* The sharp kernel paints all rays of an opaque sprite in one call (SpriteRays, r3d_int.h): it finds each ray's open
 * rows and goes from the first texel of the image's column edges (r3d_spans) to the last. The oracle samples every
 * row of every ray by itself, from the same size and place on the screen as r3d.c works out, and knows no edges.
 * A panel of the fight display that stands on the last row ends the rows of a ray without a checkpoint as near. */
#define RAYS_JOB 0x02001800u
#define RAYS_SPANS 0x02001900u                     /* 64 columns */
#define RAYS_CLIPS 0x02001b00u                     /* 14 checkpoints a ray */
#define RAYS_COUNTS 0x02001f00u
#define RAYS_COVERS 0x02001f40u                    /* first row and end, a ray */
#define RAYS_MAX 12u
#define RAYS_CP 14u
typedef struct RaysClip { uint16_t d8; uint8_t top, bot; } RaysClip;

static uint32_t rays_random(uint32_t *seed)
{ *seed = *seed * 1664525u + 1013904223u; return *seed >> 8; }

static uint32_t column_edges(const uint8_t *texel, unsigned stride, unsigned h)
{
    unsigned first = 255, end = 0, a = 0, b = 0;
    for (unsigned y = 0; y < h; ++y) if (texel[y * stride]) {
        if (first == 255) first = y;
        end = y + 1;
    }
    for (unsigned from = 0; from < h; ++from) {
        unsigned to = from;
        while (to < h && texel[to * stride]) ++to;
        if (to - from > b - a) { a = from; b = to; }
    }
    return first | end << 8 | a << 16 | b << 24;
}

static uint64_t rays_fixture(Game *g, uint32_t fn, unsigned t, int *kind)
{
    static const unsigned widths[] = {5, 8, 16, 24, 32, 48, 64}, heights[] = {7, 16, 24, 33, 48, 64};
    static const uint32_t scales[] = {0x2000, 0x5555, 0x8000, 0xc000, 0xffff, 0x10000, 0x10001, 0x18000,
                                      0x26000, 0x40000, 0x58000, 0x91234};       /* pixels a texel */
    struct mCore *c = g->core;
    static uint8_t pixels[4096], want[W * H];
    RaysClip clips[RAYS_MAX][RAYS_CP];
    uint8_t counts[RAYS_MAX], left_counts[RAYS_MAX];
    uint32_t seed = t * 2654435761u + 77u, spans[64], job[18];
    const int panels = t % 3u == 0;
    const unsigned iw = widths[t % 7u], ih = heights[(t / 7u) % 6u], pattern = (t / 3u) % 5u;
    const uint32_t den = scales[(t / 5u) % 12u], step = 0xffffffffu / den, page = rays_random(&seed) & 1u;
    const int32_t h12 = (int32_t)((uint64_t)ih * den >> 4);
    const int32_t top12 = (int32_t)(rays_random(&seed) % (uint32_t)(h12 + (int32_t)(H << 12))) - h12;
    const unsigned rays = 1u + rays_random(&seed) % RAYS_MAX, x0 = rays_random(&seed) % (W / 4u - rays + 1u);
    const unsigned light = rays_random(&seed) % 16u;
    const uint32_t depth8 = rays_random(&seed) & 0xffffu;
    const int flip = rays_random(&seed) & 1, table = t % 4u != 3u;
    int32_t u = (int32_t)(rays_random(&seed) % (iw << 16)) - (int32_t)(iw << 15), du = (int32_t)(step * 2u);
    int r0 = (top12 + 0x800) >> 12, r1 = (top12 + h12 + 0x800) >> 12;
    uint32_t v0;
    unsigned i, j;
    if (r0 < 0) r0 = 0;
    if (r1 > (int)H) r1 = H;
    *kind = den > 0x10000u ? (table ? 0 : 1) : 2;
    if (r1 <= r0) return 0;
    v0 = (uint32_t)(((int64_t)(((r0 << 12) + 0x800) - top12) * step) >> 12);
    while (r1 > r0 && ((v0 + (uint32_t)(r1 - 1 - r0) * step) >> 16) >= ih) --r1;
    if (r1 <= r0) return 0;
    if (flip) { u = (int32_t)(iw << 16) - 1 - u; du = -du; }
    memset(pixels, 0, sizeof pixels);
    for (j = 0; j < iw * ih; ++j) {
        const unsigned x = j % iw, y = j / iw, edge = (x * 7u + t) % (ih / 2u + 1u);
        const int in = y >= edge && y < ih - (x * 5u + t) % (ih / 2u + 1u);
        const uint32_t r = rays_random(&seed);
        pixels[j] = (uint8_t)(1u + r % 255u);
        if ((pattern == 1u && !in) || (pattern == 2u && (!in || (y + x) % 9u == 4u)) ||
            (pattern == 3u && r % 3u == 0) || (pattern == 4u && (!in || x % 3u == 1u))) pixels[j] = 0;
    }
    memset(spans, 0, sizeof spans);
    for (i = 0; i < iw; ++i) spans[i] = column_edges(pixels + i, iw, ih);
    for (i = 0; i < rays; ++i) {
        uint32_t d8 = 0;
        unsigned top = 0, bot = H;
        counts[i] = (uint8_t)(rays_random(&seed) % (RAYS_CP + 1u));
        for (j = 0; j < RAYS_CP; ++j) {
            d8 += rays_random(&seed) % 16384u;
            top += rays_random(&seed) % 9u; bot -= rays_random(&seed) % 9u;
            if (d8 > 65535u) d8 = 65535u;
            if (rays_random(&seed) % 8u == 0 && j) d8 = clips[i][j - 1u].d8;
            if (rays_random(&seed) % 16u == 0) d8 = depth8 > d8 ? depth8 : d8;
            clips[i][j] = (RaysClip){ (uint16_t)d8, (uint8_t)top, (uint8_t)(bot > top ? bot : top) };
        }
    }
    write_bytes(c, TEX, pixels, sizeof pixels);
    for (i = 0; i < 64u; ++i) c->busWrite32(c, RAYS_SPANS + i * 4u, spans[i]);
    for (i = 0; i < RAYS_MAX * RAYS_CP * 4u; ++i)
        c->busWrite8(c, RAYS_CLIPS + i, i < rays * RAYS_CP * 4u ? ((const uint8_t *)clips)[i] : 0xd7);
    for (i = 0; i < RAYS_MAX; ++i) c->busWrite8(c, RAYS_COUNTS + i, i < rays ? counts[i] : 0xd7);
    for (j = 0; j < 2u * 0xa000u; j += 2u) {
        const unsigned row = j % 0xa000u / W, x = j % 0xa000u % W / 2u;
        c->busWrite16(c, PAGE + j, sprite_background(j / 0xa000u, row, x));
    }
    /* the oracle */
    for (j = 0; j < W * H; ++j) want[j] = (uint8_t)(sprite_background(page, j / W, j % W / 2u) >> (j % 2u * 8u));
    for (i = 0; i < rays; ++i) {
        const unsigned first = rays_random(&seed) % (H + 1u), end = rays_random(&seed) & 1u ? H : first;
        unsigned top = 0, bot = 255, n = counts[i];
        c->busWrite16(c, RAYS_COVERS + i * 2u, (uint16_t)(first | end << 8));
        while (n && clips[i][n - 1u].d8 > depth8) --n;
        left_counts[i] = (uint8_t)n;
        if (panels && end == H) bot = first;
        if (n) { top = clips[i][n - 1u].top; bot = clips[i][n - 1u].bot; }
        for (j = 0; j < 2u; ++j) {
            const int32_t uu = u + (int32_t)(2u * i + j) * du;
            const int x = uu < 0 ? 0 : (uu >> 16) >= (int32_t)iw ? (int)iw - 1 : uu >> 16;
            for (int y = r0; y < r1; ++y) if (y >= (int)top && y < (int)bot) {
                const unsigned p = pixels[((v0 + (uint32_t)(y - r0) * step) >> 16) * iw + (unsigned)x];
                uint8_t *to = want + (unsigned)y * W + (x0 + i) * 4u + j * 2u;
                if (p) to[0] = to[1] = mapped(p, light);
            }
        }
    }
    {
        const uint32_t words[18] = { TEX, iw, table ? RAYS_SPANS : 0u, (uint32_t)(top12 + 0x7ff - 0x1000), den >> 4,
            (uint32_t)r0, (uint32_t)r1, v0, step, CM + light * 256u, depth8 << 16 | 0xffffu, (uint32_t)du, rays,
            PAGE + page * 0xa000u + x0 * 4u, (uint32_t)u, RAYS_CLIPS, RAYS_COUNTS,
            panels ? RAYS_COVERS - 2u * RAYS_COUNTS : 0u };
        memcpy(job, words, sizeof job);
    }
    for (i = 0; i < GUARD; i += 4u) {
        c->busWrite32(c, RAYS_JOB - GUARD + i, 0xd7d7d7d7u);
        c->busWrite32(c, RAYS_JOB + sizeof job + i, 0xd7d7d7d7u);
    }
    for (i = 0; i < 18u; ++i) c->busWrite32(c, RAYS_JOB + i * 4u, job[i]);
    if (!call_args(g, fn, 0, RAYS_JOB, 0, 0, 0, NULL, 0)) return 0;
    for (j = 0; j < 2u * 0xa000u; ++j) {
        const unsigned at = j % 0xa000u;
        const unsigned expected = j / 0xa000u == page && at < W * H ? want[at] :
            (sprite_background(j / 0xa000u, at / W, at % W / 2u) >> (at % 2u * 8u)) & 255u;
        if (c->busRead8(c, PAGE + j) != expected) {
            fprintf(stderr, "sprite rays case %u page %u pixel %u,%u: %02x, not %02x (%ux%u, step %x, rows %d-%d)\n", t,
                    j / 0xa000u, at % W, at / W, c->busRead8(c, PAGE + j), expected, iw, ih, step, r0, r1);
            ++failures; return 0;
        }
    }
    for (i = 0; i < 12u; ++i) if (c->busRead32(c, RAYS_JOB + i * 4u) != job[i]) {
        fprintf(stderr, "sprite rays case %u changed word %u of the job\n", t, i); ++failures; return 0;
    }
    for (i = 0; i < RAYS_MAX * RAYS_CP * 4u; ++i)
        if (c->busRead8(c, RAYS_CLIPS + i) != (i < rays * RAYS_CP * 4u ? ((const uint8_t *)clips)[i] : 0xd7)) {
            fprintf(stderr, "sprite rays case %u changed a checkpoint\n", t); ++failures; return 0;
        }
    for (i = 0; i < RAYS_MAX; ++i) if (c->busRead8(c, RAYS_COUNTS + i) != (i < rays ? left_counts[i] : 0xd7)) {
        fprintf(stderr, "sprite rays case %u: %u checkpoints left in ray %u\n", t, c->busRead8(c, RAYS_COUNTS + i), i);
        ++failures; return 0;
    }
    for (i = 0; i < GUARD; ++i) if (c->busRead8(c, RAYS_JOB - GUARD + i) != 0xd7 ||
                                    c->busRead8(c, RAYS_JOB + sizeof job + i) != 0xd7) {
        fprintf(stderr, "sprite rays case %u escaped the job\n", t); ++failures; return 0;
    }
    for (j = 0; j < sizeof pixels; ++j) if (c->busRead8(c, TEX + j) != pixels[j]) {
        fprintf(stderr, "sprite rays case %u modified the image\n", t); ++failures; return 0;
    }
    return g->last_cycles;
}

/* The column edges baked into the cartridge (tools/sprite_spans.py) against the pixels of every world sprite. */
static void check_spans(Game *g)
{
    struct mCore *c = g->core;
    const uint32_t frames = symbol(g->nm, "doomo_art_frames"), first = symbol(g->nm, "gba_sprite_span_first");
    const uint32_t spans = symbol(g->nm, "gba_sprite_spans"), n = symbol(g->nm, "gba_sprite_span_frames");
    unsigned columns = 0;
    static uint8_t pixels[65536];
    if (n != c->busRead16(c, symbol(g->nm, "doomo_art_frame_total")) || !n) {
        fprintf(stderr, "the sprite edges are of another set of frames\n"); ++failures; return;
    }
    for (unsigned i = 0; i < n; ++i) {
        const uint32_t frame = frames + i * 12u, pix = c->busRead32(c, frame + 4u);
        const unsigned w = c->busRead16(c, frame), h = c->busRead16(c, frame + 2u);
        for (unsigned j = 0; j < w * h; ++j) pixels[j] = c->busRead8(c, pix + j);
        for (unsigned x = 0; x < w; ++x, ++columns) {
            const uint32_t at = spans + (c->busRead16(c, first + i * 2u) + x) * 4u;
            if (c->busRead32(c, at) != column_edges(pixels + x, w, h)) {
                fprintf(stderr, "sprite frame %u column %u: wrong edges\n", i, x); ++failures; return;
            }
        }
    }
    printf("r3d sprite edges: %u frames, %u columns match their pixels\n", (unsigned)n, columns);
}

static void run_kernel(Game *g, int roms, int which, int require_faster)
{
    static const char *const names[] = { "4-7 shared magnified", "4-7 split magnified", "other short", "long magnified",
                                         "long normal", "texture cache misses" };
    static const char *const endings[] = { "interior wall", "roofed map edge", "sky map edge" };
    static const char *const names_pair[] = { "opaque", "transparent", "partial", "mixed" };
    static const char *const names_rays[] = { "magnified", "magnified, no edges", "reduced" };
    static uint8_t page[W * H], want[W * H];
    Timing timing[6] = {{0}}, columns = {0}, indoor = {0}, heights = {0}, behind = {0}, rooms = {0}, terminal[3] = {{0}}, wide = {0}, pairs[4] = {{0}}, rays[3] = {{0}};
    printf("--- %s kernel\n", kernel_name[which]);
    for (int i = 2 - roms; i < 2 && !failures; ++i) {
        ColumnSymbols syms;
        const uint32_t sprite = symbol(g[i].nm, which == FULL ? "r3d_sprite_two" : "r3d_sprite_rays");
        prepare(&g[i]);
        use_kernel(&g[i], which);
        for (unsigned t = 0; t < 8704u && !failures; ++t) {
            unsigned miss = t >= 8192u, j = t % 8192u;
            Fixture f = make_fixture(miss ? j * 17u % 8192u : t, which);
            if (miss) {
                f.cache_miss = 1;
                f.tex = (int)(j % 64u) + ((j & 64u) ? 64 : (j & 128u) ? -64 : 0);
            }
            oracle(&f, which, miss ? g[i].pixels + ((unsigned)f.tex & 63u) * 4096u : NULL, want);
            add_time(&timing[timing_class(&f, which)], i, run_fixture(&g[i], &f, t, want, page));
        }
        /* Both shipped key strengths on each normal, with shared and split
         * samples, both pages and near and far light clamps. */
        for (unsigned t = 0; t < 128 && !failures; ++t) {
            unsigned phase = t % 4u, pair = t / 4u % 2u, key = 1u + t / 8u % 2u;
            Fixture f = make_fixture(phase * 1024u + pair * 512u + (t / 16u) * 15u, which);
            f.words[S_STYLE] = (key << 8) | pair | (which == SHARP ? 2u : 0u);
            f.light = t < 64 ? 8 : t & 32u ? 15 : 1;
            oracle(&f, which, NULL, want);
            run_fixture(&g[i], &f, 8704u + t, want, page);
        }
        if (failures) break;
        syms = init_columns(&g[i], g[i].nm);
        for (unsigned t = 0; t < 3072u && !failures; ++t) add_time(&columns, i, column_fixture(&g[i], &syms, which, t));
        for (unsigned t = 0; t < 1024u && !failures; ++t) add_time(&indoor, i, indoor_light_fixture(&g[i], &syms, which, t));
        for (unsigned t = 0; t < 8192u && !failures; ++t)
            add_time(t < 4096u ? &heights : &behind, i, heights_fixture(&g[i], &syms, which, t));
        for (unsigned t = 0; t < 2048u && !failures; ++t) add_time(&rooms, i, room_fixture(&g[i], &syms, which, t));
        for (unsigned t = 0; t < 864u && !failures; ++t)
            add_time(&terminal[t / 288u], i, terminal_fixture(&g[i], &syms, which, t));
        if (which == SHARP) check_spans(&g[i]);
        for (unsigned t = 0; which == SHARP && t < 5040u && !failures; ++t) {
            int kind = 0;
            uint64_t cycles = rays_fixture(&g[i], sprite, t, &kind);
            if (cycles) add_time(&rays[kind], i, cycles);
        }
        for (unsigned t = 0; which == FULL && t < 3200u && !failures; ++t) {
            int mag = 0;
            uint64_t cycles = sprite_pair_fixture(&g[i], sprite, t, &mag);
            if (mag) add_time(&wide, i, cycles);
        }
        for (unsigned t = 0; which == FULL && t < 512u && !failures; ++t)
            add_time(&pairs[t & 3u], i, pair_fixture(&g[i], sprite, t));
    }
    for (unsigned i = 0; i < 6u; ++i) report("face", names[i], &timing[i], roms);
    report("outdoor columns", "", &columns, roms);
    report("indoor light and material boundaries", "", &indoor, roms);
    report("doors, lifts and roofs outside", "", &heights, roms);
    report("the same behind characters", "", &behind, roms);
    report("whole rays in a room", "", &rooms, roms);
    for (unsigned i = 0; i < 3u; ++i) report("terminal", endings[i], &terminal[i], roms);
    if (which == FULL) {
        report("magnified sprite pairs", "", &wide, roms);
        for (unsigned i = 0; i < 4u; ++i) report("sprite pairs", names_pair[i], &pairs[i], roms);
    } else for (unsigned i = 0; i < 3u; ++i) report("sprite rays", names_rays[i], &rays[i], roms);
    if (require_faster && (timing[0].next >= timing[0].base || timing[1].next >= timing[1].base)) {
        fprintf(stderr, "both 4-7-row magnified classes must get faster\n"); ++failures;
    }
}

int main(int argc, char **argv)
{
    int require_faster = argc == 6 && !strcmp(argv[5], "--require-faster");
    struct mLogger log = { .log = quiet_log };
    if (argc != 5 && !require_faster) {
        fprintf(stderr, "usage: test_r3d_faces BASE.gba BASE.nm NEW.gba NEW.nm [--require-faster]\n"); return 2;
    }
    mLogSetDefaultLogger(&log);
    {
        Game g[2] = { load_game(argv[1], argv[2]), load_game(argv[3], argv[4]) };
        int roms = strcmp(argv[1], argv[3]) ? 2 : 1;
        for (int which = 0; which < KERNELS && !failures; ++which) run_kernel(g, roms, which, require_faster);
        printf("r3d faces: exact full-page, ray state, checkpoint, source and ABI cases, %u failures\n", failures);
        close_game(&g[0]); close_game(&g[1]);
    }
    return failures ? 1 : 0;
}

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
 *
 * cc -std=gnu99 -O2 -Wall -Wextra -Werror test_r3d_faces.c -lmgba -o test_r3d_faces
 * test_r3d_faces BASE.gba BASE.nm NEW.gba NEW.nm [--require-faster]
 */
#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/core/timing.h>
#include <mgba/internal/arm/arm.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 240u
#define H 160u
#define PAGE 0x06000000u
#define TEX 0x06014000u
#define CM (TEX + 4096u)
#define ROWS (CM + 4096u)
#define CTX 0x02000040u
#define CTX_WORDS 48u
#define RETURN_PC 0x03007b00u
#define STACK RETURN_PC
#define STACK_LOW (STACK - 5632u)
#define GUARD 32u

typedef struct Game {
    struct mCore *core;
    color_t *video;
    uint32_t face, texc, texpix, fade;
    uint32_t resolved[64];
    uint8_t *pixels;
    uint64_t last_cycles;
} Game;

typedef struct Fixture {
    uint32_t words[CTX_WORDS];
    uint32_t page, n, y0, dv, left, right;
    int tex, light, cache_miss;
} Fixture;

typedef struct Timing {
    unsigned count;
    uint64_t base, next;
    int64_t min_delta, max_delta;
} Timing;

static unsigned failures;
static void quiet_log(struct mLogger *logger, int category, enum mLogLevel level,
                      const char *format, va_list args)
{ (void)logger; (void)category; (void)level; (void)format; (void)args; }

static uint32_t symbol(const char *path, const char *name)
{
    FILE *f = fopen(path, "r");
    char line[512], label[256], kind;
    unsigned address;
    if (!f) { perror(path); exit(2); }
    while (fgets(line, sizeof line, f))
        if (sscanf(line, "%x %c %255s", &address, &kind, label) == 3 && !strcmp(label, name)) {
            fclose(f); return address;
        }
    fclose(f);
    fprintf(stderr, "missing symbol %s in %s\n", name, path);
    exit(2);
}

static void reg_write(Game *g, const char *name, uint32_t value)
{
    if (!g->core->writeRegister(g->core, name, &value)) {
        fprintf(stderr, "cannot write register %s\n", name); exit(2);
    }
}

static int call_args(Game *g, uint32_t address, int thumb, uint32_t a, uint32_t b,
                     uint32_t c, uint32_t d, const uint32_t *args, unsigned nargs)
{
    struct ARMCore *cpu = g->core->cpu;
    unsigned steps, r;
    const unsigned guard = ((nargs + 1u) & ~1u) * 4u;
    uint64_t start;
    for (r = 0; r < GUARD; ++r) {
        g->core->busWrite8(g->core, STACK_LOW + r, 0xd7);
        g->core->busWrite8(g->core, STACK + guard + r, 0xd7);
    }
    for (r = 0; r < nargs; ++r) g->core->busWrite32(g->core, STACK + r * 4u, args[r]);
    reg_write(g, "cpsr", 0xdfu | (thumb ? 0x20u : 0));
    reg_write(g, "sp", STACK);
    reg_write(g, "lr", RETURN_PC);
    cpu->gprs[0] = (int32_t)a; cpu->gprs[1] = (int32_t)b;
    cpu->gprs[2] = (int32_t)c; cpu->gprs[3] = (int32_t)d;
    for (r = 4; r <= 11; ++r) cpu->gprs[r] = (int32_t)(0x12340000u + r);
    cpu->halted = 0;
    reg_write(g, "pc", address);
    start = mTimingGlobalTime(g->core->timing);
    for (steps = 0; steps < 2000000u; ++steps) {
        uint32_t pc = (uint32_t)cpu->gprs[15] - (cpu->executionMode == MODE_THUMB ? 2u : 4u);
        if (pc == RETURN_PC) break;
        g->core->step(g->core);
    }
    g->last_cycles = mTimingGlobalTime(g->core->timing) - start;
    if (steps == 2000000u) { fprintf(stderr, "face call did not return\n"); ++failures; return 0; }
    if ((uint32_t)cpu->gprs[13] != STACK) { fprintf(stderr, "stack not restored\n"); ++failures; return 0; }
    for (r = 4; r <= 11; ++r) if ((uint32_t)cpu->gprs[r] != 0x12340000u + r) {
        fprintf(stderr, "callee register r%u not restored\n", r); ++failures; return 0;
    }
    for (r = 0; r < GUARD; ++r) if (g->core->busRead8(g->core, STACK_LOW + r) != 0xd7 ||
                                  g->core->busRead8(g->core, STACK + guard + r) != 0xd7) {
        fprintf(stderr, "stack guard changed\n"); ++failures; return 0;
    }
    return 1;
}

static int call5(Game *g, uint32_t address, int thumb, uint32_t a, uint32_t b,
                 uint32_t c, uint32_t d, uint32_t e)
{
    return call_args(g, address, thumb, a, b, c, d, &e, 1);
}

static uint8_t texel(unsigned i)
{ return (uint8_t)(i * 37u + (i >> 6) * 13u + (i >> 2)); }
static uint8_t mapped(unsigned p, unsigned light)
{ return (uint8_t)(p * 13u + light * 19u); }
static uint8_t fade(unsigned i)
{ return (uint8_t)(i / 8u); }
static uint16_t counter(unsigned i)
{ return (uint16_t)(0xffb0u + i * 29u); }

static Game load_game(const char *rom, const char *nm)
{
    Game g = {0};
    uint32_t overlay = symbol(nm, "iwram_ovl_use");
    uint32_t texture = symbol(nm, "r3d_texture");
    if (symbol(nm, "__iwram_bss_end") > STACK_LOW) {
        fprintf(stderr, "insufficient test stack in %s\n", nm); exit(2);
    }
    g.face = symbol(nm, "r3d_boundary_face");
    g.texc = symbol(nm, "r3d_texc");
    g.texpix = symbol(nm, "r3d_texpix");
    g.fade = symbol(nm, "r3d_fade");
    g.core = mCoreFind(rom);
    if (!g.core || !g.core->init(g.core)) {
        fprintf(stderr, "cannot initialize %s\n", rom); exit(2);
    }
    mCoreInitConfig(g.core, NULL);
    mCoreConfigSetDefaultIntValue(&g.core->config, "skipBios", 1);
    mCoreConfigSetDefaultValue(&g.core->config, "idleOptimization", "ignore");
    mCoreLoadConfig(g.core);
    g.video = calloc(W * H, sizeof *g.video);
    if (!g.video) { fprintf(stderr, "cannot allocate video buffer\n"); exit(2); }
    g.core->setVideoBuffer(g.core, g.video, W);
    if (!mCoreLoadFile(g.core, rom)) { fprintf(stderr, "cannot load %s\n", rom); exit(2); }
    g.core->reset(g.core);
    for (unsigned i = 0; i < 90; ++i) g.core->runFrame(g.core);
    /* Stop audio DMA and IRQs for isolated instruction timing. */
    g.core->busWrite16(g.core, 0x04000208, 0);
    for (unsigned i = 0; i < 4; ++i) {
        g.core->busWrite16(g.core, 0x040000ba + i * 12, 0);
        g.core->busWrite16(g.core, 0x04000102 + i * 4, 0);
    }
    if (!call5(&g, overlay, 1, 1, 0, 0, 0, 0)) exit(2);
    for (unsigned i = 0; i < 4096; i += 2)
        g.core->busWrite16(g.core, TEX + i,
                          (uint16_t)(texel(i) | (unsigned)texel(i + 1) << 8));
    for (unsigned l = 0; l < 16; ++l) {
        g.core->busWrite32(g.core, ROWS + l * 4, CM + l * 256);
        for (unsigned i = 0; i < 256; i += 2)
            g.core->busWrite16(g.core, CM + l * 256 + i,
                              (uint16_t)(mapped(i, l) | (unsigned)mapped(i + 1, l) << 8));
    }
    for (unsigned i = 0; i < 128; ++i) g.core->busWrite8(g.core, g.fade + i, fade(i));
    for (unsigned i = 0; i < 64; ++i) g.core->busWrite32(g.core, g.texc + i * 4, TEX);
    for (unsigned i = 0; i < GUARD; i += 2) {
        g.core->busWrite16(g.core, TEX - GUARD + i, 0xd7d7);
        g.core->busWrite16(g.core, ROWS + 64u + i, 0xd7d7);
    }
    /* Read each real cartridge texture through the public resolver once.
     * The scalar oracle then samples its bytes independently. Each miss
     * fixture clears the cache again before entering the ARM face path. */
    g.pixels = malloc(64u * 4096u);
    if (!g.pixels) { fprintf(stderr, "cannot allocate texture oracle\n"); exit(2); }
    for (unsigned i = 0; i < 64u; ++i) {
        if (!call5(&g, texture, 1, i, 0, 0, 0, 0)) exit(2);
        g.resolved[i] = g.core->busRead32(g.core, g.texc + i * 4u);
        if (!g.resolved[i]) { fprintf(stderr, "texture %u did not resolve\n", i); exit(2); }
        for (unsigned p = 0; p < 4096u; ++p)
            g.pixels[i * 4096u + p] = g.core->busRead8(g.core, g.resolved[i] + p);
    }
    return g;
}

/* The public helper consumes the fixed 188-byte ColState layout. Build its
 * wire words without target headers or host pointer/layout assumptions. */
static Fixture make_fixture(unsigned t)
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
    f.words[2] = side ? 0x12345678u : reciprocal; /* DDA reciprocal on hit axis */
    f.words[3] = side ? reciprocal : 0x12345678u;
    f.words[16] = side;
    f.words[17] = side ? (uint32_t)ray : 0x23456u;
    f.words[18] = side ? 0xfffedcbbu : (uint32_t)ray;
    f.words[19] = side ? (uint32_t)-sign : (uint32_t)sign;
    f.words[20] = side ? (uint32_t)sign : (uint32_t)-sign;
    f.words[31] = f.page + 10u;
    f.words[32] = ROWS;
    f.words[38] = side ? raw_center - hit : 0x76543210u;
    f.words[39] = side ? 0x87654321u : raw_center - hit;
    f.words[40] = (uint32_t)hor;
    f.words[41] = invproj;
    f.words[42] = ((f.y0 - (uint32_t)hor) * 2u + 1u) * (f.dv / 2u) - phases[phase];
    f.words[43] = distance;
    f.words[46] = mode != 0;
    return f;
}

/* Independent per-pixel contract: one signed hit projection, optional
 * symmetric lane offsets, clamped lighting, then v += dv for EVERY row. */
static void oracle(Fixture *f, const uint8_t *pixels, uint8_t *out)
{
    const uint32_t *s = f->words;
    unsigned side = s[16], bucket = s[43] >> 21;
    int32_t ray = (int32_t)s[side ? 17 : 18];
    int32_t step = (int32_t)s[side ? 20 : 19];
    uint32_t hit = (uint32_t)((uint64_t)((int64_t)s[43] * ray) >> 16) + s[side ? 38 : 39];
    uint32_t dv = (uint32_t)(((uint64_t)s[43] * s[41]) >> 32);
    uint32_t v = ((f->y0 - s[40]) * 2u + 1u) * (dv / 2u) - s[42];
    uint32_t left, right;
    int light;
    if ((step < 0) != (side != 0)) hit = ~hit;
    hit %= 64u << 16;
    left = right = hit;
    if (s[46] & 1u) {
        uint64_t offset = (uint64_t)(dv / 2u) * s[side ? 3 : 2];
        uint32_t delta = offset >= (UINT64_C(8) << 32) ? 0x80000u : (uint32_t)(offset >> 16);
        left = delta > hit ? 0u : hit - delta;
        right = hit + delta >= (64u << 16) ? 63u << 16 : hit + delta;
    }
    f->left = left >> 16; f->right = right >> 16;
    if (bucket > 127u) bucket = 127u;
    light = f->light + step * (int)(s[46] >> 8) - (int)side - fade(bucket);
    if (light < 1) light = 1;
    if (light > 15) light = 15;
    memset(out, 0xa5, W * H);
    for (unsigned y = 0; y < f->n; ++y) {
        unsigned row = (v >> 16) % 64u;
        unsigned left = row * 64u + f->left, right = row * 64u + f->right;
        out[(f->y0 + y) * W + 10u] = mapped(pixels ? pixels[left] : texel(left), (unsigned)light);
        out[(f->y0 + y) * W + 11u] = mapped(pixels ? pixels[right] : texel(right), (unsigned)light);
        v += dv;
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
        c->busWrite16(c, g->texpix + i * 2u, counter(i));
        c->busWrite32(c, g->texc + i * 4u,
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
    for (unsigned i = 0; i < 16; ++i) if (c->busRead32(c, ROWS + i * 4u) != CM + i * 256u) {
        fprintf(stderr, "face case %u changed colormap row\n", t); ++failures; break;
    }
    for (unsigned i = 0; i < 128; ++i) if (c->busRead8(c, g->fade + i) != fade(i)) {
        fprintf(stderr, "face case %u changed fade table\n", t); ++failures; break;
    }
    for (unsigned i = 0; i < 64; ++i)
        if (c->busRead32(c, g->texc + i * 4u) !=
                (f->cache_miss && i == ((unsigned)f->tex & 63u) ? g->resolved[i] : TEX) ||
            c->busRead16(c, g->texpix + i * 2u) != (uint16_t)(counter(i) + (i == ((unsigned)f->tex & 63u) ? f->n : 0))) {
            fprintf(stderr, "face case %u changed texture cache/counter incorrectly\n", t); ++failures; break;
        }
    return g->last_cycles;
}

static unsigned timing_class(const Fixture *f)
{
    if (f->cache_miss) return 5u;
    int split = f->left != f->right;
    int magnified = f->dv < (split ? 0x4000u : 0x2000u);
    if (f->n >= 4u && f->n < 8u && magnified) return split ? 1u : 0u;
    if (f->n < 8u) return 2u;
    return magnified ? 3u : 4u;
}

/* A three-cell outdoor ray isolates a floor transition followed by a door
 * fallback. Constant source texels make the expected floor/riser colours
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
#define COLUMN_LIMITS 0x02001300u
#define COLUMN_LIMIT_COUNT 200u
#define COLUMN_TALLEST 0x7fffu   /* the map's tallest top: something may still rise behind any edge */
static void column_looks(struct mCore *c, unsigned cells)
{
    for (unsigned i = 0; i < 16u; ++i) c->busWrite8(c, COLUMN_LOOKS + i, i < cells ? COLUMN_LOOK + i : 0xd7);
    for (unsigned i = 0; i < COLUMN_LIMIT_COUNT; ++i) c->busWrite8(c, COLUMN_LIMITS + i, 0);
}
typedef struct ColumnSymbols {
    uint32_t column, flat, rowk, planes, average, frame, colang;
} ColumnSymbols;

static ColumnSymbols init_columns(Game *g, const char *nm)
{
    ColumnSymbols s = { symbol(nm, "r3d_column_asm"), symbol(nm, "FL"),
        symbol(nm, "r3d_rowk_buf"), symbol(nm, "r3d_plane_ids"), symbol(nm, "r3d_avgc"),
        symbol(nm, "r3f"), symbol(nm, "r3d_colang") };
    struct mCore *c = g->core;
    for (unsigned i = 0; i < 4096u; i += 2) c->busWrite16(c, TEX + i, 0x0303);
    for (unsigned i = 0; i < 64u; ++i) {
        c->busWrite32(c, g->texc + i * 4u, TEX);
        c->busWrite8(c, s.planes + i, i);
        c->busWrite8(c, s.average + i, 3);
    }
    for (unsigned i = 0; i < 128u; ++i) c->busWrite8(c, g->fade + i, 0);
    /* The geometry oracle uses constant texels: all valid UV paths agree. */
    for (unsigned i = 0; i < 264u; ++i) c->busWrite32(c, s.rowk + i * 4u, 65536);
    c->busWrite32(c, s.flat + 16u, 0);
    c->busWrite32(c, s.flat + 20u, 0);
    c->busWrite32(c, s.flat + 36u, ROWS);
    c->busWrite32(c, s.flat + 48u, g->fade);
    c->busWrite32(c, s.flat + 52u, UINT32_MAX);
    return s;
}

static uint64_t column_fixture(Game *g, const ColumnSymbols *syms, unsigned t)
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
    int old_h = (int)((t >> 4) % 17u) - 8, new_h = old_h + rises[(t >> 3) % 8u];
    int eye = old_h * 128 + eye_offsets[(t >> 6) % 7u];
    int hor = horizons[(t * 13u) % 7u], top = (int)((t >> 3) % 20u);
    int bottom = ((t >> 2) & 1u ? 160 : 80) - (int)((t >> 5) % 13u), bot = bottom;
    /* gba_recip8 is exactly floor(2^26 / distance-in-eighths). */
    int scale = (int)((proj * ((1u << 26) / (d16 >> 13))) >> 15);
    int old_row = (hor * 4096 + 2048 + (eye - old_h * 128) * scale) >> 12;
    int new_row = (hor * 4096 + 2048 + (eye - new_h * 128) * scale) >> 12;
    unsigned painted = 0;
    memset(want, 0xa5, sizeof want);
    if (new_h != old_h && eye > old_h * 128 && old_row < bot) {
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
    cells[2] = 0x00ff0100u | (uint32_t)(uint8_t)new_h << 24;
    cells[3] = 0x00000820u;
    cells[4] = 0x00ff0100u;
    cells[5] = 0x00010820u;             /* next boundary belongs to C: door */
    state[side] = distance; state[1u - side] = 0x40000000u;
    state[2u + side] = 65536u; state[3u - side] = 0x40000000u;
    state[4u + side] = 2u;
    state[7] = state[8] = 1u; state[9] = COLUMN_LOOKS;
    state[10] = COLUMN_LOOK; state[11] = COLUMN_MAP; state[12] = 3u << 16;
    state[47] = COLUMN_LIMITS + 72u;
    state[17u + side] = 65536u; state[19] = state[20] = 1u;
    state[21] = (uint32_t)(old_h * 128); state[22] = 16u * 128u;
    state[23] = 1u; state[24] = 255u; state[25] = 8u; state[26] = 1u;
    state[27] = (uint32_t)top; state[28] = (uint32_t)bottom;
    state[31] = PAGE + page * 0xa000u + 10u; state[32] = ROWS; state[33] = COLUMN_CLIPS;
    state[34] = (uint32_t)eye; state[35] = (uint32_t)(hor * 4096 + 2048);
    state[36] = proj; state[37] = COLUMN_TALLEST; state[40] = (uint32_t)hor;
    state[41] = UINT32_MAX / proj; state[42] = (uint32_t)(eye * 4096);
    state[45] = 8u; state[46] = (t >> 2) & 1u;
    memcpy(want_state, state, sizeof state);
    unsigned steps = bot == top ? 1u : 2u;
    want_state[side] += steps * 65536u; want_state[4u + side] -= steps;
    want_state[6] = steps; want_state[16] = side;
    if (steps == 2u) {
        want_state[13] = distance + 65536u; want_state[14] = cells[4]; want_state[15] = cells[5];
    }
    want_state[10] = COLUMN_LOOK + steps;       /* the cell the walk stopped at */
    want_state[21] = (uint32_t)(new_h * 128); want_state[22] = 32u * 128u;
    want_state[28] = (uint32_t)bot; want_state[30] = bot != bottom;
    want_state[43] = d16;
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
    for (unsigned i = 0; i < 64u; ++i) c->busWrite16(c, g->texpix + i * 2u, counter(i));
    if (!call5(g, syms->column, 0, CTX, 0, 0, 0, 0)) return 0;
    if (((struct ARMCore *)c->cpu)->gprs[0] != (steps == 1u ? 1 : 3)) {
        fprintf(stderr, "column case %u returned the wrong boundary status\n", t); ++failures;
    }
    for (unsigned p = 0; p < 2u; ++p)
        for (unsigned i = 0; i < W * H; ++i) {
            unsigned x = i % W, y = i / W;
            unsigned expected = p == page && (x == 10u || x == 11u) ? want[y] : 0xa5;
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
        if (c->busRead16(c, g->texpix + i * 2u) != (uint16_t)(counter(i) + (i == 1u ? painted : 0))) {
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
 * ambient light, exact checkpoint and continuation into a C-handled door.
 * Incoming floors never rise and ceilings never lower in this fixture;
 * the existing riser and terminal fixtures cover the wall paths. */
static uint64_t indoor_light_fixture(Game *g, const ColumnSymbols *syms, unsigned t)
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
    unsigned painted[64] = {0};
    uint8_t want[H];
    memset(want, 0xa5, sizeof want);
    if ((nf != floor || ft != 1u || incoming != light) && eye > floor && fr < bot) {
        bot = fr > top ? fr : top;
        for (int y = bot; y < bottom; ++y) { want[y] = mapped(3, light); ++painted[1]; }
    }
    if ((nc != ceil || ct != 2u || incoming != light) && eye < ceil && cr > top) {
        tp = cr < bot ? cr : bot;
        for (int y = top; y < tp; ++y) { want[y] = mapped(3, light); ++painted[2]; }
    }
    cells[0] = 0x00020100u; cells[1] = 32u | light << 8;
    cells[2] = ft << 8 | ct << 16 | (uint32_t)(uint8_t)(nf / 128) << 24;
    cells[3] = (uint32_t)(uint8_t)(nc / 128) | raw << 8;
    cells[4] = 0x00020100u; cells[5] = 0x00010820u;
    state[side] = distance; state[1u - side] = 0x40000000u;
    state[2u + side] = 65536u; state[3u - side] = 0x40000000u;
    state[4u + side] = 2u;
    state[7] = state[8] = 1u; state[9] = COLUMN_LOOKS;
    state[10] = COLUMN_LOOK; state[11] = COLUMN_MAP; state[12] = 3u << 16;
    state[47] = COLUMN_LIMITS + 72u;
    state[17u + side] = 65536u; state[19] = state[20] = 1u;
    state[21] = (uint32_t)floor; state[22] = (uint32_t)ceil;
    state[23] = 1u; state[24] = 2u; state[25] = light;
    state[27] = (uint32_t)top; state[28] = (uint32_t)bottom;
    state[31] = PAGE + page * 0xa000u + 10u; state[32] = ROWS; state[33] = COLUMN_CLIPS;
    state[34] = (uint32_t)eye; state[35] = (uint32_t)(hor * 4096 + 2048);
    state[36] = proj; state[37] = COLUMN_TALLEST; state[40] = (uint32_t)hor;
    state[41] = UINT32_MAX / proj; state[42] = (uint32_t)(eye * 4096);
    state[45] = ambient; state[46] = (t >> 2) & 1u;
    memcpy(want_state, state, sizeof state);
    unsigned steps = tp >= bot ? 1u : 2u;
    want_state[side] += steps * 65536u; want_state[4u + side] -= steps;
    want_state[6] = steps; want_state[16] = side;
    if (steps == 2u) {
        want_state[13] = distance + 65536u; want_state[14] = cells[4]; want_state[15] = cells[5];
    }
    want_state[10] = COLUMN_LOOK + steps;       /* the cell the walk stopped at */
    want_state[21] = (uint32_t)nf; want_state[22] = (uint32_t)nc;
    want_state[23] = ft; want_state[24] = ct; want_state[25] = incoming;
    want_state[27] = (uint32_t)tp; want_state[28] = (uint32_t)bot;
    want_state[30] = tp != top || bot != bottom; want_state[43] = d16;
    for (unsigned p = 0; p < 2u; ++p)
        for (unsigned i = 0; i < W * H; i += 4) c->busWrite32(c, PAGE + p * 0xa000u + i, 0xa5a5a5a5u);
    for (unsigned i = 0; i < CTX_WORDS; ++i) c->busWrite32(c, CTX + i * 4u, state[i]);
    for (unsigned i = 0; i < 6u; ++i) c->busWrite32(c, COLUMN_MAP + i * 4u, cells[i]);
    column_looks(c, 3u);
    for (unsigned i = 0; i < 14u; ++i) c->busWrite32(c, COLUMN_CLIPS + i * 4u, 0xa5a5a5a5u);
    for (unsigned i = 0; i < 64u; ++i) c->busWrite16(c, g->texpix + i * 2u, counter(i));
    if (!call5(g, syms->column, 0, CTX, 0, 0, 0, 0)) return 0;
    if (((struct ARMCore *)c->cpu)->gprs[0] != (steps == 1u ? 1 : 3)) {
        fprintf(stderr, "indoor light case %u returned wrong status\n", t); ++failures; return 0;
    }
    for (unsigned p = 0; p < 2u; ++p)
        for (unsigned i = 0; i < W * H; ++i) {
            unsigned x = i % W, y = i / W;
            unsigned expected = p == page && (x == 10u || x == 11u) ? want[y] : 0xa5u;
            if (c->busRead8(c, PAGE + p * 0xa000u + i) != expected) {
                fprintf(stderr, "indoor light case %u page %u pixel %u differs\n", t, p, i); ++failures; return 0;
            }
        }
    for (unsigned i = 0; i < CTX_WORDS; ++i) if (c->busRead32(c, CTX + i * 4u) != want_state[i]) {
        fprintf(stderr, "indoor light case %u state word %u differs\n", t, i); ++failures; return 0;
    }
    for (unsigned i = 0; i < 14u; ++i) {
        uint32_t expected = i == 0u && want_state[30] ?
            (d16 >> 13) | (unsigned)tp << 16 | (unsigned)bot << 24 : 0xa5a5a5a5u;
        if (c->busRead32(c, COLUMN_CLIPS + i * 4u) != expected) {
            fprintf(stderr, "indoor light case %u checkpoint %u differs\n", t, i); ++failures; return 0;
        }
    }
    for (unsigned i = 0; i < 64u; ++i)
        if (c->busRead16(c, g->texpix + i * 2u) != (uint16_t)(counter(i) + painted[i])) {
            fprintf(stderr, "indoor light case %u texture counter %u differs\n", t, i); ++failures; return 0;
        }
    return g->last_cycles;
}

/* Every production boundary starts with an open window. A terminal wall or
 * map edge closes it and MUST record one final checkpoint, including when
 * a floor or ceiling already consumed the whole window. Exercise that
 * contract independently of the outdoor fixture's resumed door boundary.
 * The 864 cases cross three endings, six geometries, counts 0/13/14, both
 * axes, both pages, both texture lanes and 80/160-row windows. */
static uint64_t terminal_fixture(Game *g, const ColumnSymbols *syms, unsigned t)
{
    static const unsigned counts[] = { 0u, 13u, 14u };
    struct mCore *c = g->core;
    uint32_t state[CTX_WORDS] = {0}, want_state[CTX_WORDS], cells[4];
    uint32_t clips[14], frame[39]; /* R3DFrame's 156-byte target wire layout */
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
    state[7] = state[8] = 1u; state[9] = COLUMN_LOOKS;
    state[10] = COLUMN_LOOK; state[11] = COLUMN_MAP; state[12] = 3u << 16;
    state[47] = COLUMN_LIMITS + 72u;
    state[17u + side] = 65536u; state[19] = state[20] = 1u;
    state[21] = (uint32_t)floor; state[22] = (uint32_t)ceiling;
    state[23] = 1u; state[24] = sky ? 255u : 2u; state[25] = 8u; state[26] = sky;
    state[27] = (uint32_t)top; state[28] = (uint32_t)bottom; state[30] = ncp;
    state[31] = PAGE + page * 0xa000u + 10u; state[32] = ROWS; state[33] = COLUMN_CLIPS;
    state[34] = eye; state[35] = (uint32_t)(hor * 4096 + 2048); state[36] = proj;
    state[37] = COLUMN_TALLEST; state[40] = (uint32_t)hor;
    state[41] = UINT32_MAX / proj; state[42] = eye * 4096u; state[45] = 8u; state[46] = pair;
    memcpy(want_state, state, sizeof state);
    if (!edge) { want_state[side] += 65536u; want_state[4u + side] = 0; want_state[6] = 1u; want_state[10] = COLUMN_LOOK + 1u; }
    want_state[16] = side; want_state[27] = want_state[28] = (uint32_t)bot;
    want_state[30] = ncp < 14u ? ncp + 1u : 14u; want_state[43] = d16;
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
    for (unsigned i = 0; i < 64u; ++i) c->busWrite16(c, g->texpix + i * 2u, counter(i));
    /* Use the sky's constant top cap for all rows: no projected-sky table
     * or texture resolver is part of this terminal-checkpoint fixture.
     * Offsets are the target R3DFrame wire fields, not host pointers. */
    c->busWrite32(c, syms->frame + 104u, TEX);  /* sky */
    c->busWrite32(c, syms->frame + 108u, 0);    /* skyang */
    c->busWrite32(c, syms->frame + 132u, 0xfffffff0u); /* dbg_skypx, including wrap */
    c->busWrite32(c, syms->frame + 144u, 0);    /* sky_dv */
    c->busWrite32(c, syms->frame + 148u, H + 1u); /* sky_ya */
    c->busWrite32(c, syms->frame + 152u, H + 2u); /* sky_yb */
    c->busWrite16(c, syms->colang, 0);
    for (unsigned i = 0; i < 39u; ++i) frame[i] = c->busRead32(c, syms->frame + i * 4u);
    frame[33] += sky_pixels;
    if (!call5(g, syms->column, 0, CTX, 0, 0, 0, 0)) return 0;
    if (((struct ARMCore *)c->cpu)->gprs[0] != 1) {
        fprintf(stderr, "terminal column case %u did not finish\n", t); ++failures; return 0;
    }
    for (unsigned p = 0; p < 2u; ++p)
        for (unsigned i = 0; i < W * H; ++i) {
            unsigned x = i % W, y = i / W;
            unsigned expected = p == page && (x == 10u || x == 11u) ? want[y] : 0xa5;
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
        if (c->busRead16(c, g->texpix + i * 2u) != (uint16_t)(counter(i) + painted[i])) {
            fprintf(stderr, "terminal column case %u texture counter %u differs\n", t, i); ++failures; return 0;
        }
    for (unsigned i = 0; i < 4u; ++i) if (c->busRead32(c, COLUMN_MAP + i * 4u) != cells[i]) {
        fprintf(stderr, "terminal column case %u modified its map\n", t); ++failures; return 0;
    }
    for (unsigned i = 0; i < 39u; ++i) if (c->busRead32(c, syms->frame + i * 4u) != frame[i]) {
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

/* Exercise the real ARM sprite kernel, including the two separately
 * transparent lanes. Check all VRAM bytes, not just the target column.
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
    unsigned rows = 4096u / iw, y0 = (t * 13u) % (H - n + 1u), col = (t * 7u) % (W / 2u);
    phase += ((t * 7u) % (rows / 3u)) << 16;
    int left = (t & 4u) ? (int)iw - 1 : 0;
    int du = (t & 4u) ? -(int)(iw - 1u) : (int)(iw - 1u);
    uint8_t pixels[4096], want[80][2];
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
        uint16_t bg = sprite_background(page, y0 + y, col);
        want[y][0] = a ? mapped(a, light) : (uint8_t)bg;
        want[y][1] = b ? mapped(b, light) : (uint8_t)(bg >> 8);
    }
    const uint32_t args[] = { step, CM + light * 256u, iw, (uint32_t)du };
    if (!call_args(g, fn, 0, PAGE + page * 0xa000u + y0 * W + 2u * col,
                   n, TEX + (unsigned)left, phase, args, 4)) return 0;
    for (unsigned p = 0; p < 2u; ++p)
        for (j = 0; j < W * H; ++j) {
            unsigned x = j % W, row = j / W;
            unsigned expected = (sprite_background(p, row, x / 2u) >> ((x & 1u) * 8u)) & 255u;
            if (p == page && x / 2u == col && row >= y0 && row < y0 + n)
                expected = want[row - y0][x & 1u];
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

/* Test the actual cartridge's paired sprite span, not a copy of its
 * algorithm. Vary both lane orientations, magnification/minification,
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
    x = (trial * 7u % (W / 2u)) * 2u;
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
            if (col == x && y >= y0 && y < y0 + n) {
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

int main(int argc, char **argv)
{
    static const char *names[] = { "4-7 shared magnified", "4-7 split magnified", "other short", "long magnified", "long normal", "texture cache misses" };
    Timing timing[6] = {{0}};
    unsigned cases = 0;
    uint8_t pa[W * H], pb[W * H], want[W * H];
    int require_faster = argc == 6 && !strcmp(argv[5], "--require-faster");
    int require_faster_sprite = argc == 6 && !strcmp(argv[5], "--require-faster-sprite");
    if (argc != 5 && !require_faster && !require_faster_sprite) {
        fprintf(stderr, "usage: test_r3d_faces BASE.gba BASE.nm NEW.gba NEW.nm [--require-faster]\n"); return 2;
    }
    struct mLogger log = { .log = quiet_log };
    mLogSetDefaultLogger(&log);
    Game a = load_game(argv[1], argv[2]), b = load_game(argv[3], argv[4]);
    if (memcmp(a.pixels, b.pixels, 64u * 4096u)) {
        fprintf(stderr, "ROM texture source bytes differ\n"); ++failures;
    }
    for (unsigned t = 0; t < 8704u && !failures; ++t) {
        unsigned miss = t >= 8192u, j = t % 8192u;
        Fixture f = make_fixture(miss ? j * 17u % 8192u : t);
        if (miss) {
            f.cache_miss = 1;
            f.tex = (int)(j % 64u) + ((j & 64u) ? 64 : (j & 128u) ? -64 : 0);
        }
        oracle(&f, miss ? a.pixels + ((unsigned)f.tex & 63u) * 4096u : NULL, want);
        uint64_t ac = run_fixture(&a, &f, t, want, pa), bc = run_fixture(&b, &f, t, want, pb);
        if (memcmp(pa, pb, sizeof pa)) { fprintf(stderr, "ROM face parity differs case %u\n", t); ++failures; }
        Timing *p = &timing[timing_class(&f)];
        int64_t delta = (int64_t)bc - (int64_t)ac;
        if (!p->count || delta < p->min_delta) p->min_delta = delta;
        if (!p->count || delta > p->max_delta) p->max_delta = delta;
        ++p->count; p->base += ac; p->next += bc;
        ++cases;
    }
    /* Keep the paired neutral measurements comparable with older ROMs.
     * Independently exercise both shipped key strengths on each normal,
     * with shared/split samples, both pages and near/far light clamps. */
    unsigned lit_cases = 0;
    for (unsigned t = 0; t < 128 && !failures; ++t) {
        unsigned phase = t % 4u, pair = t / 4u % 2u, key = 1u + t / 8u % 2u;
        Fixture f = make_fixture(phase * 1024u + pair * 512u + (t / 16u) * 15u);
        f.words[46] = (key << 8) | pair;
        f.light = t < 64 ? 8 : t & 32u ? 15 : 1;
        oracle(&f, NULL, want);
        run_fixture(&b, &f, 8704u + t, want, pb);
        ++lit_cases;
    }
    printf("r3d directional light: %u full-page cases, %u failures\n", lit_cases, failures);
    for (unsigned i = 0; i < 6u; ++i) {
        const Timing *p = &timing[i];
        printf("r3d face %s: %u cases, %llu -> %llu cycles; mean %.3f -> %.3f, delta range %lld..%lld\n",
               names[i], p->count, (unsigned long long)p->base, (unsigned long long)p->next,
               p->count ? (double)p->base / p->count : 0.0, p->count ? (double)p->next / p->count : 0.0,
               (long long)p->min_delta, (long long)p->max_delta);
    }
    if (require_faster && (!(timing[0].next < timing[0].base) || !(timing[1].next < timing[1].base))) {
        fprintf(stderr, "both 4-7-row magnified classes must get faster\n"); ++failures;
    }
    printf("r3d faces: %u exact full-page/context/source/ABI cases, %u failures\n", cases, failures);
    if (!failures) {
        ColumnSymbols sa = init_columns(&a, argv[2]), sb = init_columns(&b, argv[4]);
        unsigned columns = 0;
        uint64_t ca = 0, cb = 0;
        for (unsigned t = 0; t < 1024u && !failures; ++t) {
            ca += column_fixture(&a, &sa, t);
            cb += column_fixture(&b, &sb, t);
            ++columns;
        }
        printf("r3d outdoor columns: %u scalar geometry/page/state/checkpoint/ABI cases, %u failures; %llu -> %llu cycles\n",
               columns, failures, (unsigned long long)ca, (unsigned long long)cb);
        {
            uint64_t old_cycles = 0, new_cycles = 0;
            unsigned done = 0;
            for (unsigned t = 0; t < 512u && !failures; ++t) {
                old_cycles += indoor_light_fixture(&a, &sa, t);
                new_cycles += indoor_light_fixture(&b, &sb, t);
                ++done;
            }
            printf("r3d indoor light/material boundaries: %u scalar page/state/checkpoint/ABI cases, %u failures; %llu -> %llu cycles\n",
                   done, failures, (unsigned long long)old_cycles, (unsigned long long)new_cycles);
        }
        static const char *endings[] = { "interior wall", "roofed map edge", "sky map edge" };
        for (unsigned kind = 0; kind < 3u && !failures; ++kind) {
            Timing terminal = {0};
            for (unsigned t = kind * 288u; t < (kind + 1u) * 288u && !failures; ++t) {
                uint64_t ac = terminal_fixture(&a, &sa, t), bc = terminal_fixture(&b, &sb, t);
                int64_t delta = (int64_t)bc - (int64_t)ac;
                if (!terminal.count || delta < terminal.min_delta) terminal.min_delta = delta;
                if (!terminal.count || delta > terminal.max_delta) terminal.max_delta = delta;
                ++terminal.count; terminal.base += ac; terminal.next += bc;
            }
            printf("r3d terminal %s: %u scalar page/state/checkpoint/ABI cases, %u failures; %llu -> %llu cycles; delta range %lld..%lld\n",
                   endings[kind], terminal.count, failures,
                   (unsigned long long)terminal.base, (unsigned long long)terminal.next,
                   (long long)terminal.min_delta, (long long)terminal.max_delta);
        }
    }
    if (!failures) {
        uint32_t af = symbol(argv[2], "r3d_sprite_pair_loop"), bf = symbol(argv[4], "r3d_sprite_pair_loop");
        uint64_t ca[4] = {0}, cb[4] = {0}, ma = 0, mb = 0;
        unsigned n[4] = {0}, nmag = 0, t;
        for (t = 0; t < 3200u && !failures; ++t) {
            unsigned pattern = (t >> 1) & 3u;
            int mag = 0, mag_b = 0;
            uint64_t ac = sprite_pair_fixture(&a, af, t, &mag);
            uint64_t bc = sprite_pair_fixture(&b, bf, t, &mag_b);
            if (mag != mag_b) ++failures;
            ca[pattern] += ac; cb[pattern] += bc;
            if (!pattern && mag) { ma += ac; mb += bc; ++nmag; }
            ++n[pattern];
        }
        for (unsigned p = 0; p < 4u; ++p)
            printf("sprite pairs pattern %u: %u cases; %llu -> %llu cycles\n", p, n[p],
                   (unsigned long long)ca[p], (unsigned long long)cb[p]);
        printf("sprite pairs magnified opaque: %u cases; %llu -> %llu cycles\n", nmag,
               (unsigned long long)ma, (unsigned long long)mb);
        if (require_faster_sprite && (!nmag || !(mb < ma))) {
            fprintf(stderr, "magnified opaque sprite pair kernel must get faster\n"); ++failures;
        }
        printf("sprite pairs: %u exact two-page, source and ABI cases; %u failures\n", t, failures);
    }
    if (!failures) {
        const char *names_pair[] = {"opaque", "transparent", "partial", "mixed"};
        uint32_t sa = symbol(argv[2], "r3d_sprite_pair_loop"), sb = symbol(argv[4], "r3d_sprite_pair_loop");
        for (unsigned mode = 0; mode < 4u && !failures; ++mode) {
            uint64_t ca = 0, cb = 0;
            unsigned count = 0;
            for (unsigned t = mode; t < 512u && !failures; t += 4u) {
                ca += pair_fixture(&a, sa, t);
                cb += pair_fixture(&b, sb, t);
                ++count;
            }
            printf("r3d sprite pairs %s: %u cases, %u failures; %llu -> %llu cycles\n",
                   names_pair[mode], count, failures, (unsigned long long)ca, (unsigned long long)cb);
        }
    }
    a.core->deinit(a.core); b.core->deinit(b.core);
    free(a.video); free(b.video); free(a.pixels); free(b.pixels);
    return failures ? 1 : 0;
}

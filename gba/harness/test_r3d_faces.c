/* Execute the cartridge's ARM wall-face renderer, including its shared and
 * split texture lanes. The scalar oracle computes every texel independently;
 * it does not reproduce the renderer's magnified bursts or unrolled loops.
 * Check both framebuffer pages, source/context guards, texture counters and
 * the ARM callee ABI. An optional baseline comparison measures kernel cycles,
 * not ordinary game FPS.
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
#define CTX_WORDS 47u
#define RETURN_PC 0x03007b00u
#define STACK RETURN_PC
#define STACK_LOW (STACK - 5632u)
#define GUARD 32u

typedef struct Game {
    struct mCore *core;
    color_t *video;
    uint32_t face, texc, texpix, fade;
    uint64_t last_cycles;
} Game;

typedef struct Fixture {
    uint32_t words[CTX_WORDS];
    uint32_t page, n, y0, dv, left, right;
    int tex, light;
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

static int call5(Game *g, uint32_t address, int thumb, uint32_t a, uint32_t b,
                 uint32_t c, uint32_t d, uint32_t e)
{
    struct ARMCore *cpu = g->core->cpu;
    unsigned steps, r;
    uint64_t start;
    for (r = 0; r < GUARD; ++r) {
        g->core->busWrite8(g->core, STACK_LOW + r, 0xd7);
        g->core->busWrite8(g->core, STACK + 8u + r, 0xd7);
    }
    g->core->busWrite32(g->core, STACK, e);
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
                                  g->core->busRead8(g->core, STACK + 8u + r) != 0xd7) {
        fprintf(stderr, "stack guard changed\n"); ++failures; return 0;
    }
    return 1;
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
static void oracle(Fixture *f, uint8_t *out)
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
    if (s[46]) {
        uint64_t offset = (uint64_t)(dv / 2u) * s[side ? 3 : 2];
        uint32_t delta = offset >= (UINT64_C(8) << 32) ? 0x80000u : (uint32_t)(offset >> 16);
        left = delta > hit ? 0u : hit - delta;
        right = hit + delta >= (64u << 16) ? 63u << 16 : hit + delta;
    }
    f->left = left >> 16; f->right = right >> 16;
    if (bucket > 127u) bucket = 127u;
    light = f->light - (int)side - fade(bucket);
    if (light < 1) light = 1;
    if (light > 15) light = 15;
    memset(out, 0xa5, W * H);
    for (unsigned y = 0; y < f->n; ++y) {
        unsigned row = (v >> 16) % 64u;
        out[(f->y0 + y) * W + 10u] = mapped(texel(row * 64u + f->left), (unsigned)light);
        out[(f->y0 + y) * W + 11u] = mapped(texel(row * 64u + f->right), (unsigned)light);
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
    for (unsigned i = 0; i < 64; ++i) c->busWrite16(c, g->texpix + i * 2u, counter(i));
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
        if (c->busRead32(c, g->texc + i * 4u) != TEX ||
            c->busRead16(c, g->texpix + i * 2u) != (uint16_t)(counter(i) + (i == ((unsigned)f->tex & 63u) ? f->n : 0))) {
            fprintf(stderr, "face case %u changed texture cache/counter incorrectly\n", t); ++failures; break;
        }
    return g->last_cycles;
}

static unsigned timing_class(const Fixture *f)
{
    int split = f->left != f->right;
    int magnified = f->dv < (split ? 0x4000u : 0x2000u);
    if (f->n >= 4u && f->n < 8u && magnified) return split ? 1u : 0u;
    if (f->n < 8u) return 2u;
    return magnified ? 3u : 4u;
}

int main(int argc, char **argv)
{
    static const char *names[] = { "4-7 shared magnified", "4-7 split magnified", "other short", "long magnified", "long normal" };
    Timing timing[5] = {{0}};
    unsigned cases = 0;
    uint8_t pa[W * H], pb[W * H], want[W * H];
    int require_faster = argc == 6 && !strcmp(argv[5], "--require-faster");
    if (argc != 5 && !require_faster) {
        fprintf(stderr, "usage: test_r3d_faces BASE.gba BASE.nm NEW.gba NEW.nm [--require-faster]\n"); return 2;
    }
    struct mLogger log = { .log = quiet_log };
    mLogSetDefaultLogger(&log);
    Game a = load_game(argv[1], argv[2]), b = load_game(argv[3], argv[4]);
    for (unsigned t = 0; t < 8192u && !failures; ++t) {
        Fixture f = make_fixture(t);
        oracle(&f, want);
        uint64_t ac = run_fixture(&a, &f, t, want, pa), bc = run_fixture(&b, &f, t, want, pb);
        if (memcmp(pa, pb, sizeof pa)) { fprintf(stderr, "ROM face parity differs case %u\n", t); ++failures; }
        Timing *p = &timing[timing_class(&f)];
        int64_t delta = (int64_t)bc - (int64_t)ac;
        if (!p->count || delta < p->min_delta) p->min_delta = delta;
        if (!p->count || delta > p->max_delta) p->max_delta = delta;
        ++p->count; p->base += ac; p->next += bc;
        ++cases;
    }
    for (unsigned i = 0; i < 5u; ++i) {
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
    a.core->deinit(a.core); b.core->deinit(b.core);
    free(a.video); free(b.video);
    return failures ? 1 : 0;
}

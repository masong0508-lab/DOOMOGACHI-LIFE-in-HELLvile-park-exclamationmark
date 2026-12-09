/* Exercise the shipping ARM rectangle filler on both Mode4 pages. An
 * independent scalar pixel oracle checks the whole visible/padding region,
 * including untouched neighbour pixels and the inactive page. ABI/stack
 * guards catch register or spill damage. Timings compare isolated helpers;
 * they are not whole-scene FPS. Inputs follow vid_rect's clipped, nonempty
 * contract; ordinary controller replays check the public drawing route.
 *
 * test_vid_rect BASE.gba BASE.nm NEW.gba NEW.nm [--require-faster]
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
#define VRAM_BYTES 0x18000u
#define RETURN_PC 0x03007b00u
#define STACK RETURN_PC
#define STACK_LOW (STACK - 2048u)
#define GUARD 32u

typedef struct Game {
    struct mCore *core;
    color_t *video;
    uint32_t rect, back;
    uint64_t last_cycles;
} Game;

typedef struct Fixture {
    unsigned x0, y0, x1, y1, page, color;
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
    if (steps == 2000000u) { fprintf(stderr, "rectangle call did not return\n"); ++failures; return 0; }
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


static Game load_game(const char *rom, const char *nm)
{
    Game g = {0};
    if (symbol(nm, "__iwram_bss_end") > STACK_LOW) {
        fprintf(stderr, "insufficient test stack in %s\n", nm); exit(2);
    }
    g.rect = symbol(nm, "vid_rect"); g.back = symbol(nm, "gba_back");
    g.core = mCoreFind(rom);
    if (!g.core || !g.core->init(g.core)) { fprintf(stderr, "cannot initialize %s\n", rom); exit(2); }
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
    /* Disable asynchronous IRQ, timer and audio/DMA activity for timing. */
    g.core->busWrite16(g.core, 0x04000208, 0);
    for (unsigned i = 0; i < 4; ++i) {
        g.core->busWrite16(g.core, 0x040000ba + i * 12, 0);
        g.core->busWrite16(g.core, 0x04000102 + i * 4, 0);
    }
    return g;
}

static Fixture make_fixture(unsigned n)
{
    static const unsigned heights[] = {1, 2, 3, 7, 13, 30, 121, 160};
    unsigned width = n % 240u + 1u, phase = n / 240u;
    unsigned height = heights[phase % 8u];
    unsigned x = ((phase / 8u) * 61u + width * 11u) % (W - width + 1u);
    unsigned y = (phase * 29u + width * 7u) % (H - height + 1u);
    Fixture f = { x, y, x + width, y + height, (phase & 1u) * 0xa000u,
                  (width * 29u + phase * 71u) & 255u };
    /* Sweep every low-byte alignment at the left edge, then right-touching
     * rectangles, not just an implementation-shaped list of narrow cases. */
    if (phase / 8u < 4u && phase / 8u + width <= W)
        f.x0 = phase / 8u, f.x1 = f.x0 + width;
    if (phase / 8u == 4u) f.x1 = W, f.x0 = W - width;
    return f;
}

static void check(Game *g, Fixture f, unsigned n, const char *which)
{
    uint8_t expected[VRAM_BYTES];
    for (unsigned i = 0; i < VRAM_BYTES; ++i)
        expected[i] = (uint8_t)(i * 37u + (i >> 7) * 19u + n * 13u);
    for (unsigned i = 0; i < VRAM_BYTES; i += 4) {
        uint32_t word = expected[i] | ((uint32_t)expected[i+1] << 8) |
                        ((uint32_t)expected[i+2] << 16) | ((uint32_t)expected[i+3] << 24);
        g->core->busWrite32(g->core, PAGE + i, word);
    }
    for (unsigned y = f.y0; y < f.y1; ++y)
        for (unsigned x = f.x0; x < f.x1; ++x)
            expected[f.page + y*W + x] = (uint8_t)f.color;
    g->core->busWrite32(g->core, g->back, PAGE + f.page);
    if (!call5(g, g->rect, 0, f.x0, f.y0, f.x1, f.y1, f.color)) return;
    for (unsigned i = 0; i < VRAM_BYTES; i += 4) {
        uint32_t want = expected[i] | ((uint32_t)expected[i+1] << 8) |
                        ((uint32_t)expected[i+2] << 16) | ((uint32_t)expected[i+3] << 24);
        uint32_t got = g->core->busRead32(g->core, PAGE + i);
        if (want != got) {
            fprintf(stderr, "%s case%u rect%u,%u-%u,%u page%u c%u at%#x: %#x != %#x\n",
                    which,n,f.x0,f.y0,f.x1,f.y1,f.page,f.color,PAGE+i,got,want);
            ++failures; return;
        }
    }
    if (g->core->busRead32(g->core, g->back) != PAGE + f.page) {
        fprintf(stderr, "%s case%u changed the back-page pointer\n", which, n); ++failures;
    }
}

static void add(Timing *t, uint64_t a, uint64_t b)
{
    int64_t d = (int64_t)b - (int64_t)a;
    if (!t->count || d < t->min_delta) t->min_delta = d;
    if (!t->count || d > t->max_delta) t->max_delta = d;
    ++t->count; t->base += a; t->next += b;
}

static void show(const char *label, Timing *t)
{
    printf("%s: %u cases, cycles %llu -> %llu (%+.3f%%); delta range %lld..%lld\n", label,t->count,
           (unsigned long long)t->base,(unsigned long long)t->next,
           100.0 * ((double)t->next / (double)t->base - 1.0),
           (long long)t->min_delta,(long long)t->max_delta);
}

int main(int argc, char **argv)
{
    const unsigned cases = 240u * 8u * 5u;
    Timing narrow = {0}, pair = {0}, other = {0};
    struct mLogger logger = { .log = quiet_log };
    if (argc < 5 || argc > 6 || (argc == 6 && strcmp(argv[5], "--require-faster"))) {
        fprintf(stderr,"usage: test_vid_rect BASE.gba BASE.nm NEW.gba NEW.nm [--require-faster]\n"); return 2;
    }
    mLogSetDefaultLogger(&logger);
    Game base = load_game(argv[1], argv[2]), next = load_game(argv[3], argv[4]);
    for (unsigned n = 0; n < cases && !failures; ++n) {
        Fixture f = make_fixture(n);
        check(&base,f,n,"base"); check(&next,f,n,"next");
        unsigned w = f.x1-f.x0;
        int is_narrow = w < 32u && !((f.x0 >> 1) == ((f.x1-1u) >> 1));
        add(is_narrow ? &narrow : &other, base.last_cycles, next.last_cycles);
        if (is_narrow && ((f.x1-1u) >> 2) == (f.x0 >> 2) + 1u)
            add(&pair, base.last_cycles, next.last_cycles);
    }
    show("narrow (all)",&narrow); show("adjacent pair (subset)",&pair); show("other",&other);
    base.core->deinit(base.core); free(base.video);
    next.core->deinit(next.core); free(next.video);
    if (failures) { fprintf(stderr,"rectangle pixel/ABI failures: %u\n",failures); return 1; }
    if (argc == 6 && (narrow.next >= narrow.base || other.next > other.base)) {
        fprintf(stderr,"rectangle timing requirement not met\n"); return 1;
    }
    printf("ARM rectangles: %u cases per ROM; both pages, untouched pixels, stack and callee ABI passed\n",cases);
    return 0;
}

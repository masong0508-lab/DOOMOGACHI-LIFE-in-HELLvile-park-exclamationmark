/* Execute the cartridge's ARM half-resolution scaler in mGBA. Each
 * destination pixel is checked against an immutable source copy and the
 * scalar nearest-neighbour rule. Check all 96 KiB of VRAM so writes outside
 * either viewport, including page gaps and OBJ memory, fail the test.
 * Widths 0..60 halfwords, empty/partial/full heights, both pages, split
 * samples, independently coloured solid words and uniform/textured
 * transitions also exercise stack/callee ABI.
 *
 * test_r3d_upscale BASE.gba BASE.nm NEXT.gba NEXT.nm [--require-faster-solid]
 * A same-ROM invocation is the normal correctness gate. Optional separate
 * ROMs also report isolated full-size helper timing, never ordinary FPS.
 * The optional speed gate checks independently coloured solid-word groups.
 */
#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/core/timing.h>
#include <mgba/internal/arm/arm.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 240
#define H 160
#define PAGE 0x06000000u
#define RETURN_PC 0x03007b00u
#define STACK 0x03007b00u
#define STACK_LOW (STACK - 5632u)
#define GUARD 32u

typedef struct Game {
    struct mCore *core;
    color_t *video;
    uint32_t overlay;
    uint64_t last_cycles;
} Game;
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
    fclose(f); return 0;
}

static Game load_game(const char *rom, const char *nm)
{
    Game g = {0};
    unsigned i;
    g.overlay = symbol(nm, "iwram_ovl_use");
    if (!g.overlay || symbol(nm, "__iwram_bss_end") > STACK_LOW) {
        fprintf(stderr, "missing overlay or insufficient test stack in %s\n", nm);
        exit(2);
    }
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
    if (!mCoreLoadFile(g.core, rom)) {
        fprintf(stderr, "cannot load %s\n", rom); exit(2);
    }
    g.core->reset(g.core);
    for (i = 0; i < 90; ++i) g.core->runFrame(g.core);
    /* Isolated calls stop audio DMA/interrupts. All instructions and VRAM
     * accesses still execute on the emulated target CPU. */
    g.core->busWrite16(g.core, 0x04000208, 0);
    for (i = 0; i < 4; ++i) {
        g.core->busWrite16(g.core, 0x040000ba + i * 12, 0);
        g.core->busWrite16(g.core, 0x04000102 + i * 4, 0);
    }
    return g;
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
    /* AAPCS: the fifth argument is on the caller's stack, before the
     * callee saves any registers. The return sentinel is never executed. */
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
    if (steps == 2000000u) { fprintf(stderr, "renderer call did not return at %08x\n", address); ++failures; return 0; }
    if ((uint32_t)cpu->gprs[13] != STACK) { fprintf(stderr, "stack not restored\n"); ++failures; return 0; }
    for (r = 4; r <= 11; ++r) if ((uint32_t)cpu->gprs[r] != 0x12340000u + r) {
        fprintf(stderr, "callee register r%u not restored\n", r); ++failures; return 0;
    }
    for (r = 0; r < GUARD; ++r) if (g->core->busRead8(g->core, STACK_LOW + r) != 0xd7 ||
                                  g->core->busRead8(g->core, STACK + 8u + r) != 0xd7) {
        fprintf(stderr, "stack guard changed at %08x\n", address); ++failures; return 0;
    }
    return 1;
}

static int call(Game *g, uint32_t address, int thumb, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    return call5(g, address, thumb, a, b, c, d, 0);
}
#define VRAM_BYTES 0x18000u
static uint8_t before[VRAM_BYTES], want[VRAM_BYTES];

static uint64_t fixture(Game *g, uint32_t fn, unsigned t)
{
    struct mCore *c = g->core;
    unsigned shape = t % 710;
    unsigned page = (shape & 1) ? 0xa000 : 0;
    unsigned pattern = (shape / 2) % 5 + (t / 710) * 5;
    unsigned hw = shape < 610 ? (shape / 10) % 61 : 60;
    unsigned h = shape < 610 ? (shape * 13u) % 81u : 80;
    unsigned sx = hw < 60 ? ((60 - hw) / 2) * 4 : 0;
    unsigned sy = h < 80 ? (80 - h) / 2 : 0;
    unsigned origin = page + sy * W + sx;
    /* Pair 610/611 explicitly contrasts a full viewport with empty height. */
    if (shape == 611) h = 0;
    for (unsigned i = 0; i < VRAM_BYTES; ++i) before[i] = (uint8_t)(i * 19u + (i >> 9) * 7u);
    for (unsigned y = 0; y < h; ++y)
        for (unsigned x = 0; x < hw; ++x) {
            unsigned a = (x * 13 + y * 71 + t) & 255;
            unsigned b = (x * 53 + y * 17 + t * 3) & 255;
            if (pattern == 0) a = b = t & 255;
            else if (pattern == 1) a = b = y * 71u & 255;
            else if (pattern == 2) b = a;
            else if (pattern == 4 && ((x / 8 + y) & 1)) a = b = y * 11u & 255;
            else if (pattern >= 5) {
                /* Each four-pixel word has its own colour. Patterns 6..9
                 * break one byte in each possible word slot, with solid
                 * groups on both sides to exercise the prefix boundary. */
                a = b = ((x / 2) * 37u + y * 17u + t) & 255;
                if (pattern >= 6 && (x / 8 + y) % 3 == 1 &&
                    (x / 2) % 4 == pattern - 6 && (x & 1) == (y & 1))
                    b ^= 0x55;
            }
            before[origin + y * W + x * 2] = a;
            before[origin + y * W + x * 2 + 1] = b;
        }
    memcpy(want, before, sizeof want);
    /* Immutable source coordinates make this oracle independent of the
     * scaler's backward traversal, packed groups, masks and fast paths. */
    for (unsigned y = 0; y < 2 * h; ++y)
        for (unsigned x = 0; x < 4 * hw; ++x)
            want[origin + y * W + x] = before[origin + (y / 2) * W + x / 2];
    for (unsigned i = 0; i < VRAM_BYTES; i += 4) {
        uint32_t v = before[i] | (uint32_t)before[i + 1] << 8 |
                     (uint32_t)before[i + 2] << 16 | (uint32_t)before[i + 3] << 24;
        c->busWrite32(c, PAGE + i, v);
    }
    if (!call(g, fn, 0, PAGE + origin, hw, h, 0)) return 0;
    for (unsigned i = 0; i < VRAM_BYTES; ++i)
        if (c->busRead8(c, PAGE + i) != want[i]) {
            fprintf(stderr, "up2 case %u page %u pattern %u size %ux%u offset %u,%u "
                            "mismatch %u got %u want %u\n",
                    t, page, pattern, hw, h, sx, sy, i, c->busRead8(c, PAGE + i), want[i]);
            ++failures;
            break;
        }
    return g->last_cycles;
}

int main(int argc, char **argv)
{
    static const char *const patterns[] = {
        "uniform", "row colour", "equal lanes", "split lanes", "mixed groups",
        "solid words", "broken word 0", "broken word 1", "broken word 2", "broken word 3"
    };
    int require_faster_solid = argc == 6 && !strcmp(argv[5], "--require-faster-solid");
    if (argc != 5 && !require_faster_solid) {
        fprintf(stderr, "usage: test_r3d_upscale BASE.gba BASE.nm NEXT.gba NEXT.nm [--require-faster-solid]\n");
        return 2;
    }
    struct mLogger log = { .log = quiet_log };
    mLogSetDefaultLogger(&log);
    Game a = load_game(argv[1], argv[2]), b = load_game(argv[3], argv[4]);
    uint32_t af = symbol(argv[2], "r3d_up2"), bf = symbol(argv[4], "r3d_up2");
    if (!af || !bf) { fprintf(stderr, "missing upscale symbols\n"); return 2; }
    if (!call(&a, a.overlay, 1, 1, 0, 0, 0) ||
        !call(&b, b.overlay, 1, 1, 0, 0, 0)) return 2;
    uint64_t ca[10] = {0}, cb[10] = {0};
    unsigned n[10] = {0}, t;
    for (t = 0; t < 1420 && !failures; ++t) {
        uint64_t ac = fixture(&a, af, t), bc = fixture(&b, bf, t);
        if (t % 710 >= 612) {
            unsigned p = ((t % 710) / 2) % 5 + (t / 710) * 5;
            ca[p] += ac; cb[p] += bc; ++n[p];
        }
    }
    for (unsigned p = 0; p < 10; ++p)
        printf("up2 full-size %s: %u cases %llu -> %llu cycles\n", patterns[p], n[p],
               (unsigned long long)ca[p], (unsigned long long)cb[p]);
    if (require_faster_solid && (!n[5] || cb[5] >= ca[5])) {
        fprintf(stderr, "independently coloured solid-word spans must get faster\n");
        ++failures;
    }
    printf("up2: %u independent full-VRAM and ABI cases; %u failures\n", t, failures);
    a.core->deinit(a.core); b.core->deinit(b.core);
    free(a.video); free(b.video);
    return failures ? 1 : 0;
}

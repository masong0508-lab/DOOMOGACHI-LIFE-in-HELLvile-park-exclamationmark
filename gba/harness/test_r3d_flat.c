/* Run the cartridge's ARM floor/ceiling span renderer in mGBA. Compare
 * every framebuffer byte with an independent fixed-point oracle, check
 * callee registers and stack guards, and optionally require a measured
 * improvement against a separate baseline cartridge.
 *
 * cc -std=gnu99 -O2 -Wall -Wextra test_r3d_flat.c -lmgba -o test_r3d_flat
 * test_r3d_flat BASE.gba BASE.nm NEW.gba NEW.nm [--require-faster|--require-faster-far]
 * Using the same ROM twice runs the pixel/ABI regression without a speed gate.
 */
#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/core/timing.h>
#include <mgba/internal/arm/arm.h>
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

static void fill_page(Game *g)
{
    unsigned i;
    for (i = 0; i < W * H; i += 4) g->core->busWrite32(g->core, PAGE + i, 0xa5a5a5a5u);
}

#define TEX 0x0600a000u
#define CM (TEX + 4096u)
#define KT (CM + 4096u)
#define ROWS (KT + 264u * 4u)
#define FADE (ROWS + 16u * 4u)

static uint8_t texel(unsigned i)
{
    return (uint8_t)(i * 37u + (i >> 6) * 13u + (i >> 2));
}

static uint8_t mapped(unsigned p, unsigned light)
{
    return (uint8_t)(p * 13u + light * 19u);
}

static uint32_t rnd(uint32_t *r)
{
    *r ^= *r << 13; *r ^= *r >> 17; *r ^= *r << 5;
    return *r;
}

/* Scalar pixel contract: distance/light refresh at each 16-row boundary;
 * a short prefix uses exact UV, followed by four signed quarter-steps.
 * Products and texture coordinates wrap modulo 2^32 on the target. */
static void oracle(uint8_t *out, const uint32_t *k, int first, int step, int n,
                   uint32_t u0, uint32_t v0, int32_t aa, int32_t bb,
                   unsigned level, unsigned hd, uint32_t far, int cathedral)
{
    int left = n, at = first, y = 1;
    memset(out, 0xa5, W * H);
    while (left) {
        int group = (left - 1) % 16 + 1, done = 0;
        uint32_t d = (k[at] >> 8) * hd;
        unsigned bucket = d >> 13;
        int light;
        uint32_t u = u0 + k[at] * (uint32_t)aa;
        uint32_t v = v0 + k[at] * (uint32_t)bb;
        if (bucket > 127) bucket = 127;
        /* Match the authored Cathedral fade table (not a new visual tier). */
        unsigned fade = cathedral ? (bucket / 4 > 5 ? 5u : bucket / 4) : bucket / 8;
        light = (int)level - (int)fade;
        if (light < 1) light = 1;
        while (done < group) {
            int block = d <= far && (left & 3) == 0 ? 4 : 1;
            int32_t du = 0, dv = 0;
            if (block == 4) {
                uint32_t eu = u0 + k[at + 4 * step] * (uint32_t)aa;
                uint32_t ev = v0 + k[at + 4 * step] * (uint32_t)bb;
                du = (int32_t)(eu - u) >> 2;
                dv = (int32_t)(ev - v) >> 2;
            }
            for (int j = 0; j < block; ++j) {
                unsigned raw = d > far ? 17u : texel((v >> 26) * 64u + (u >> 26));
                out[y * W + 10] = out[y * W + 11] = mapped(raw, (unsigned)light);
                ++y; ++done; --left; at += step;
                if (block == 4) {
                    u += (uint32_t)du; v += (uint32_t)dv;
                } else if (left) {
                    u = u0 + k[at] * (uint32_t)aa;
                    v = v0 + k[at] * (uint32_t)bb;
                }
            }
        }
    }
}

static uint64_t fixture(Game *g, uint32_t fl, uint32_t loop, unsigned t,
                        uint8_t *out, uint8_t *want)
{
    struct mCore *c = g->core;
    static const int lengths[] = { 1, 2, 3, 4, 7, 15, 16, 17, 31, 32, 40, 63, 79, 80, 127, 158 };
    static const int32_t coeffs[] = { 0, 1, -1, 123, -32768, 32767, -32769, 0x12345678,
                                     (int32_t)0x80000000u, (int32_t)0xffffffffu };
    uint32_t k[264], seed = 0x26318f51u + t * 977u;
    int step = (t & 1) ? -1 : 1, first = step < 0 ? 255 : 4;
    int n = lengths[(t / 2) % 16];
    int32_t aa = coeffs[(t / 32) % 10], bb = coeffs[(t / 320) % 10];
    uint32_t far = t % 7 == 0 ? 0u : t % 11 == 0 ? 0x10000u : 0xffffffffu;
    unsigned level = 1 + t % 15, hd = 1 + t % 1024;
    int cathedral = t >= 3616u;
    if (t >= 3200) bb = coeffs[t % 10];
    /* Every computed-entry length, for both directions, including a
     * partial prefix followed by a full group. The last 32 cases use
     * distinct monotone distances to force near->far and far->near. */
    if (t >= 3520 && !cathedral) {
        unsigned index = t - 3520;
        n = index < 64 ? 1 + (int)(index / 2) : 17 + (int)((index - 64) / 2);
        hd = 64;
        far = 0;
    }
    if (cathedral) {
        unsigned q = t - 3616u;
        n = 1 + (int)((q / 2u) % 16u) + 16 * (int)((q / 32u) % 4u);
        first = step < 0 ? 72 : 4;
        hd = 48u + (q * 13u) % 448u;
        far = (q / 128u) % 3u == 0 ? 0u : 768u << 8;
        for (unsigned i = 0; i < 128u; i += 2) {
            unsigned a = i / 4u, b = (i + 1u) / 4u;
            c->busWrite16(c, FADE + i, (uint16_t)((a > 5u ? 5u : a) |
                            ((b > 5u ? 5u : b) << 8)));
        }
    }
    for (unsigned i = 0; i < 264; ++i) {
        k[i] = t >= 3520 && !cathedral ? (i + 1u) << 16 :
               t < 3200 || cathedral ? ((60u << 17) / (2u * (i % 256) + 1u)) : rnd(&seed);
        c->busWrite32(c, KT + i * 4, k[i]);
    }
    if (t >= 3584 && !cathedral) {
        int prefix = (n - 1) % 16 + 1;
        uint32_t d0 = (k[first] >> 8) * hd;
        uint32_t d1 = (k[first + prefix * step] >> 8) * hd;
        far = (d0 + d1) / 2;
    }
    if (cathedral && ((t - 3616u) / 128u) % 3u == 2u) {
        /* Exact threshold and one unit either side. */
        uint32_t d = (k[first] >> 8) * hd;
        far = d - (t & 1u);
    }
    fill_page(g);
    /* Serialize the target's 60-byte R3DFlat independently of host pointers. */
    uint32_t args[] = { PAGE + W + 10, (uint32_t)n, KT + first * 4, (uint32_t)(step * 4),
                        0xf1234567u, 0x89abcdefu, (uint32_t)aa, (uint32_t)bb, TEX, ROWS,
                        level, hd, FADE, far, 17 };
    for (unsigned i = 0; i < 15; ++i) c->busWrite32(c, fl + i * 4, args[i]);
    if (!call(g, loop, 0, fl, 0, 0, 0)) return 0;
    oracle(want, k, first, step, n, args[4], args[5], aa, bb, level, hd, far, cathedral);
    for (unsigned i = 0; i < W * H; ++i) out[i] = c->busRead8(c, PAGE + i);
    if (memcmp(out, want, W * H)) {
        for (unsigned i = 0; i < W * H; ++i) if (out[i] != want[i]) {
            fprintf(stderr, "flat case %u mismatch pixel %u got %u expected %u\n",
                    t, i, out[i], want[i]);
            ++failures;
            break;
        }
    }
    return g->last_cycles;
}

static void prepare(Game *g)
{
    if (!call(g, g->overlay, 1, 1, 0, 0, 0)) exit(2);
    for (unsigned i = 0; i < 4096; i += 2)
        g->core->busWrite16(g->core, TEX + i,
                           (uint16_t)(texel(i) | (unsigned)texel(i + 1) << 8));
    for (unsigned l = 0; l < 16; ++l) {
        g->core->busWrite32(g->core, ROWS + l * 4, CM + l * 256);
        for (unsigned i = 0; i < 256; i += 2)
            g->core->busWrite16(g->core, CM + l * 256 + i,
                               (uint16_t)(mapped(i, l) | (unsigned)mapped(i + 1, l) << 8));
    }
    for (unsigned i = 0; i < 128; i += 2)
        g->core->busWrite16(g->core, FADE + i,
                           (uint16_t)((i / 8) | ((i + 1) / 8) << 8));
}

int main(int argc, char **argv)
{
    int require_faster = argc == 6 && !strcmp(argv[5], "--require-faster");
    int require_faster_far = argc == 6 && !strcmp(argv[5], "--require-faster-far");
    if (argc != 5 && !require_faster && !require_faster_far) {
        fprintf(stderr, "usage: test_r3d_flat BASE.gba BASE.nm NEW.gba NEW.nm [--require-faster|--require-faster-far]\n");
        return 2;
    }
    struct mLogger log = { .log = quiet_log };
    mLogSetDefaultLogger(&log);
    Game a = load_game(argv[1], argv[2]), b = load_game(argv[3], argv[4]);
    uint32_t af = symbol(argv[2], "FL"), al = symbol(argv[2], "r3d_flat_loop");
    uint32_t bf = symbol(argv[4], "FL"), bl = symbol(argv[4], "r3d_flat_loop");
    if (!af || !al || !bf || !bl) { fprintf(stderr, "missing flat symbols\n"); return 2; }
    prepare(&a); prepare(&b);
    uint8_t pa[W * H], pb[W * H], want[W * H];
    uint64_t ca = 0, cb = 0, far_ca = 0, far_cb = 0;
    unsigned cases = 0, cathedral_cases = 0;
    uint64_t cathedral_a = 0, cathedral_b = 0;
    for (unsigned t = 0; t < 4000u && !failures; ++t) {
        uint64_t ac = fixture(&a, af, al, t, pa, want);
        uint64_t bc = fixture(&b, bf, bl, t, pb, want);
        if (memcmp(pa, pb, sizeof pa)) {
            fprintf(stderr, "ROM flat parity differs case %u\n", t);
            ++failures;
        }
        if (t < 1600 && t % 7 && t % 11) { ca += ac; cb += bc; }
        /* Long all-far spans, 8..32 rows in both directions. Short
         * spans and mixed distances are still exact-pixel/ABI gates. */
        if (t >= 3534 && t < 3584) { far_ca += ac; far_cb += bc; }
        if (t >= 3616u) { cathedral_a += ac; cathedral_b += bc; ++cathedral_cases; }
        ++cases;
    }
    printf("r3d flat: %u exact full-page and ABI cases; selected small-B cycles %llu -> %llu\n",
           cases, (unsigned long long)ca, (unsigned long long)cb);
    printf("r3d Cathedral flats: %u floor/ceiling cutoff, lighting and span-tail cases, %llu -> %llu cycles\n",
           cathedral_cases, (unsigned long long)cathedral_a, (unsigned long long)cathedral_b);
    if (require_faster && !(cb < ca)) {
        fprintf(stderr, "selected short-multiplier flat cases must get faster\n");
        ++failures;
    }
    printf("r3d flat: long distant-span cycles %llu -> %llu\n",
           (unsigned long long)far_ca, (unsigned long long)far_cb);
    if (require_faster_far && !(far_cb < far_ca)) {
        fprintf(stderr, "long distant floor/ceiling spans must get faster\n");
        ++failures;
    }
    printf("r3d flat: %u failures\n", failures);
    a.core->deinit(a.core); b.core->deinit(b.core);
    free(a.video); free(b.video);
    return failures ? 1 : 0;
}

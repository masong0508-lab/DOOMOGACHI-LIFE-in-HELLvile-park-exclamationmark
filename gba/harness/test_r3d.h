/* Shared by test_r3d_flat.c and test_r3d_faces.c: run the cartridge's own
 * ARM routines in mGBA, one call at a time, with registers, stack and
 * neighbours checked, against either pixel kernel (gba/src/r3d_px.s). */
#ifndef TEST_R3D_H
#define TEST_R3D_H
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
#define RETURN_PC 0x03007b00u
#define STACK RETURN_PC
#define STACK_LOW (STACK - 5632u)
#define GUARD 32u

/* ColState (r3d_int.h) as 32-bit words */
enum {
    S_SDX, S_SDY, S_DDX, S_DDY, S_CX, S_CY, S_IDX, S_IX, S_IY, S_LOOK, S_CLS, S_CELLS, S_MAXD, S_SKY, S_FAR, S_HOLE,
    S_SIDE, S_U0, S_V0, S_RDX, S_RDY, S_ROWS, S_STX, S_STY, S_FZ4, S_RECIP, S_PROJ, S_YTOP, S_YBOT, S_EZ4, S_HOR12,
    S_CZ4, S_FTEX, S_CTEX, S_LIGHT, S_CP, S_CPEND, S_D16, S_STYLE, S_INVPROJ, S_CM, S_HOR, S_EZ, S_COL, S_EX, S_EY,
    S_EARLY, S_AMB, S_LIMIT, S_C, S_HIDE, S_PLANES, S_COVER0, S_COVER1, S_HOLE0, S_HOLE1,
    /* r3d_rays' own: what every ray starts with */
    S_DIR, S_N, S_STEP, S_COVERS, S_COVSH, S_HOLES, S_SEC0, S_CP0 = S_SEC0 + 4, S_CPEND0, S_IDX0, S_SKY0, S_VH, S_FZ0,
    S_CLS0, S_AXES, S_WORDS = S_AXES + 16
};
#define NO_COVER 255u
/* r3d_tex (r3d_int.h), and the kernels: a ray's width in pixels */
enum { T_COUNT = 256, T_AVG = 384, T_PLANE = 448 };
enum { SHARP, FULL, KERNELS };
static const unsigned ray_px[KERNELS] = { 4, 2 };
static const char *const kernel_name[KERNELS] = { "sharp", "full" };

typedef struct Game {
    struct mCore *core;
    color_t *video;
    const char *nm;
    uint32_t px, px_size, full, tex, fade, face;
    uint8_t *kernel[KERNELS];
    uint32_t resolved[64];
    uint8_t *pixels;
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

/* a..d in r0-r3, the rest on the stack as the ABI has it */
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
    if (steps == 2000000u) { fprintf(stderr, "call at %08x did not return\n", address); ++failures; return 0; }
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
{ return call_args(g, address, thumb, a, b, c, d, &e, 1); }

/* What r3d.c use_kernel() does, by hand. */
static void use_kernel(Game *g, int which)
{
    for (unsigned i = 0; i < g->px_size; i += 4u) {
        uint32_t w;
        memcpy(&w, g->kernel[which] + i, 4);
        g->core->busWrite32(g->core, g->px + i, w);
    }
}

static Game load_game(const char *rom, const char *nm)
{
    Game g = {0};
    unsigned i, full_size;
    g.nm = nm;
    if (symbol(nm, "__iwram_bss_end") > STACK_LOW) {
        fprintf(stderr, "insufficient test stack in %s\n", nm); exit(2);
    }
    g.px = symbol(nm, "r3d_px");
    g.px_size = symbol(nm, "r3d_px_end") - g.px;
    g.full = symbol(nm, "r3d_px_full");
    full_size = symbol(nm, "r3d_px_full_size");
    g.tex = symbol(nm, "r3d_tex");
    g.fade = symbol(nm, "r3d_fade");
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
    for (i = 0; i < 90; ++i) g.core->runFrame(g.core);
    /* Stop audio DMA and IRQs: isolated calls, repeatable timing. */
    g.core->busWrite16(g.core, 0x04000208, 0);
    for (i = 0; i < 4; ++i) {
        g.core->busWrite16(g.core, 0x040000ba + i * 12, 0);
        g.core->busWrite16(g.core, 0x04000102 + i * 4, 0);
    }
    if (!call5(&g, symbol(nm, "iwram_ovl_use"), 1, 1, 0, 0, 0, 0)) exit(2);
    if (full_size > g.px_size) { fprintf(stderr, "the full kernel does not fit its place\n"); exit(2); }
    for (i = 0; i < KERNELS; ++i) {
        g.kernel[i] = calloc(1, g.px_size + 4u);
        if (!g.kernel[i]) { fprintf(stderr, "cannot allocate a kernel\n"); exit(2); }
    }
    for (i = 0; i < g.px_size; ++i) g.kernel[SHARP][i] = g.core->busRead8(g.core, g.px + i);
    /* Past its end the place holds what was there before: poison it, so that
     * a stray branch into the other kernel's leftovers cannot pass. */
    memset(g.kernel[FULL], 0xff, g.px_size);
    for (i = 0; i < full_size; ++i) g.kernel[FULL][i] = g.core->busRead8(g.core, g.full + i);
    return g;
}

static void close_game(Game *g)
{
    g->core->deinit(g->core);
    free(g->video); free(g->pixels); free(g->kernel[SHARP]); free(g->kernel[FULL]);
}

/* Rows that something else covers: the display's panels, a near character. */
static void hide_rows(uint32_t *s, unsigned cover0, unsigned cover1, unsigned hole0, unsigned hole1)
{
    s[S_COVER0] = cover0; s[S_COVER1] = cover1;
    s[S_HOLE0] = hole0; s[S_HOLE1] = hole1;
    s[S_HIDE] = cover0 < hole0 ? cover0 : hole0;
}
static int hidden_row(const uint32_t *s, unsigned y)
{ return (y >= s[S_COVER0] && y < s[S_COVER1]) || (y >= s[S_HOLE0] && y < s[S_HOLE1]); }

static uint8_t texel(unsigned i)
{ return (uint8_t)(i * 37u + (i >> 6) * 13u + (i >> 2)); }
static uint8_t mapped(unsigned p, unsigned light)
{ return (uint8_t)(p * 13u + light * 19u); }

static inline void write_bytes(struct mCore *c, uint32_t to, const uint8_t *from, unsigned n)
{
    for (unsigned i = 0; i < n; i += 2)
        c->busWrite16(c, to + i, (uint16_t)(from[i] | (unsigned)from[i + 1] << 8));
}
#endif

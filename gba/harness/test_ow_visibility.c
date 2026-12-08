/* Exercise the cartridge's actual ARM overworld renderer in mGBA. Visible
 * characters and props must not depend on the previous frame's work time.
 *
 * cc -std=gnu99 -O2 -Wall -Wextra -Werror test_ow_visibility.c -lmgba -o test_ow_visibility
 * test_ow_visibility GAME.gba GAME.nm
 * Use arm-none-eabi-nm -n from the matching ELF. No host renderer replaces
 * the target drawing, depth sorting, clipping, lighting or sprite code.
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
#define COUNT 24u
#define KEEP 64u
#define FULLBRIGHT 2u
#define SHADOW 8u
#define EWRAM_END 0x02040000u
#define STAGE_GUARD 32u
#define STAGE_BYTES (36u + COUNT * (20u + 12u + 64u))

typedef struct Game {
    struct mCore *core;
    color_t *video;
    uint32_t world, invalidate, back, nodraw, map, frames, work;
    uint32_t view, sprites, images, pixels;
    uint64_t last_cycles;
} Game;

static unsigned failures, timing_frames, order_cases, clipping_cases;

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
    uint32_t end = symbol(nm, "__ewram_end");
    uint32_t arena = symbol(nm, "gba_arena"), cache = symbol(nm, "gba_ow");
    if (end < 0x02000000u || end > EWRAM_END || arena < 0x02000000u ||
        arena >= cache || cache >= end || (arena & 3u)) {
        fprintf(stderr, "missing or invalid renderer arena bounds in %s\n", nm); exit(2);
    }
    /* Target layouts: view 36 bytes, billboard 20 bytes, image 12 bytes.
     * The game loop is frozen before staging. Its unused scene-scratch
     * prefix is disjoint from the lit-tile cache at gba_ow and from the
     * renderer's billboard tail. No spare end-of-EWRAM gap is required. */
    g.view = arena + STAGE_GUARD;
    g.sprites = g.view + 36u;
    g.images = g.sprites + COUNT * 20u;
    g.pixels = g.images + COUNT * 12u;
    if (g.pixels + COUNT * 64u + STAGE_GUARD > cache) {
        fprintf(stderr, "insufficient disjoint scene scratch for visibility test in %s\n", nm); exit(2);
    }
    g.world = symbol(nm, "plat_overworld");
    g.invalidate = symbol(nm, "ow_invalidate");
    g.back = symbol(nm, "gba_back");
    g.nodraw = symbol(nm, "gba_nodraw");
    g.map = symbol(nm, "doomo_map");
    g.frames = symbol(nm, "gba_frames");
    g.work = symbol(nm, "gba_work_last");
    if (!g.world || !g.invalidate || !g.back || !g.nodraw || !g.map || !g.frames || !g.work) {
        fprintf(stderr, "missing renderer symbols in %s\n", nm); exit(2);
    }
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
    /* Freeze the surrounding game loop, audio DMA and IRQs. The renderer
     * still runs as real ARM7 code against the cartridge's actual assets. */
    g.core->busWrite16(g.core, 0x04000208, 0);
    for (i = 0; i < 4; ++i) {
        g.core->busWrite16(g.core, 0x040000ba + i * 12, 0);
        g.core->busWrite16(g.core, 0x04000102 + i * 4, 0);
    }
    for (i = 0; i < STAGE_GUARD; ++i) {
        g.core->busWrite8(g.core, g.view - STAGE_GUARD + i, 0x6b);
        g.core->busWrite8(g.core, g.view + STAGE_BYTES + i, 0x6b);
    }
    return g;
}

static void unload_game(Game *g)
{ g->core->deinit(g->core); free(g->video); }

static void reg_write(Game *g, const char *name, uint32_t value)
{
    if (!g->core->writeRegister(g->core, name, &value)) {
        fprintf(stderr, "cannot write register %s\n", name); exit(2);
    }
}

static int call(Game *g, uint32_t address, uint32_t a)
{
    struct ARMCore *cpu = g->core->cpu;
    unsigned steps, r;
    uint64_t start;
    reg_write(g, "cpsr", 0xffu);
    reg_write(g, "sp", STACK);
    reg_write(g, "lr", RETURN_PC);
    cpu->gprs[0] = (int32_t)a;
    cpu->gprs[1] = cpu->gprs[2] = cpu->gprs[3] = 0;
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
    if (steps == 2000000u) { fprintf(stderr, "renderer did not return at %08x\n", address); ++failures; return 0; }
    if ((uint32_t)cpu->gprs[13] != STACK) { fprintf(stderr, "stack not restored\n"); ++failures; return 0; }
    for (r = 4; r <= 11; ++r) if ((uint32_t)cpu->gprs[r] != 0x12340000u + r) {
        fprintf(stderr, "callee register r%u not restored\n", r); ++failures; return 0;
    }
    return 1;
}

/* The scene includes an essential player, ordinary residents and props,
 * a fullbright quest marker, partial viewport edges, one offscreen object,
 * and overlapping objects deliberately supplied out of depth order. */
static void scene(Game *g, unsigned light, int protected, int reversed, int outside, int full)
{
    struct mCore *c = g->core;
    unsigned i, x, y;
    c->busWrite32(c, g->map, 0);
    c->busWrite32(c, g->map + 4, 0x00001010u);
    c->busWrite32(c, g->map + 8, 15);
    for (i = 0; i < 16u * 16u; ++i) {
        c->busWrite32(c, g->map + 12 + i * 8, 1u << 8);
        c->busWrite32(c, g->map + 16 + i * 8, 5u | (15u << 8));
    }
    for (i = 0; i < COUNT; ++i) {
        uint32_t img = g->images + i * 12u;
        c->busWrite32(c, img, (i == 10 ? 1u : 8u) | (8u << 16));
        c->busWrite32(c, img + 4, g->pixels + i * 64u);
        c->busWrite32(c, img + 8, 0x730000u + i);
        for (y = 0; y < 8; ++y) for (x = 0; x < 8; ++x) {
            unsigned colour = 32u + i * 7u;
            if ((x == 0 || x == 7) && (y == 0 || y == 7)) colour = 0;
            else if ((x + y + i) % 5u == 0) colour = 15;
            c->busWrite8(c, g->pixels + i * 64u + y * 8u + x, (uint8_t)colour);
        }
    }
    for (i = 0; i < COUNT; ++i) {
        unsigned id = reversed ? COUNT - 1u - i : i;
        uint32_t b = g->sprites + i * 20u;
        int px = 20 + (int)(id % 6u) * 40, py = 24 + (int)(id / 6u) * 34;
        unsigned flags = id == 0 ? KEEP : id == 3 ? FULLBRIGHT : id % 3u == 0 ? SHADOW : 0;
        if (id == 0) { px = 120; py = 80; }
        if (id == 1) { px = 60; py = 69; }
        if (id == 2) { px = 60; py = 63; }
        /* The image can be completely clipped while its shadow remains
         * visible: above/below the view through z, or a one-pixel image
         * just past the right edge with its wider shadow still inside. */
        if (id == 8 || id == 9) { px = 200; py = id == 8 ? 55 : 80; flags |= SHADOW; }
        if (id == 10) { px = full ? 240 : 236; py = 110; flags |= SHADOW; }
        if (id == 19) { px = 120; py = 168; }
        if (id == 20) { px = 0; py = 120; }
        if (id == 21) { px = 238; py = 120; }
        if (id == 22) { px = 80; py = 4; }
        if (id == 23) { px = 290; py = 80; }
        if (protected) flags |= KEEP;
        c->busWrite32(c, b, (uint32_t)(px * 4) << 16);
        c->busWrite32(c, b + 4, (uint32_t)(py * 4) << 16);
        c->busWrite32(c, b + 8, id == 8 ? 80u * 4u << 16 : id == 9 ? (uint32_t)(-160 * 4 * 65536) : 0);
        c->busWrite32(c, b + 12, id == 23 && !outside ? 0 : g->images + id * 12u);
        c->busWrite32(c, b + 16, (full ? 256u : 512u) | (flags << 16));
    }
    for (i = 0; i < 36; i += 4) c->busWrite32(c, g->view + i, 0);
    c->busWrite32(c, g->view, g->map);
    c->busWrite32(c, g->view + 4, (full ? 120u : 118u) * 4u << 16);
    c->busWrite32(c, g->view + 8, (full ? 80u : 78u) * 4u << 16);
    /* Both the ordinary full viewport and a guarded inset. render sets
     * gba_nodraw to 0, selecting Mode 4 without a canvas-entry request. */
    c->busWrite32(c, g->view + 12, full ? 0 : 2u | (2u << 16));
    c->busWrite32(c, g->view + 16, full ? 240u | (160u << 16) : 236u | (156u << 16));
    c->busWrite32(c, g->view + 20, g->sprites);
    c->busWrite32(c, g->view + 24, COUNT);
    c->busWrite32(c, g->view + 28, light == 0 ? 15u : light == 1 ? 3u : (15u | (1u << 8) | (9u << 16)));
    c->busWrite16(c, g->view + 32, 0);
}

static void render(Game *g, unsigned frame, unsigned milliseconds, uint8_t *pixels)
{
    struct mCore *c = g->core;
    uint8_t staged[STAGE_BYTES + STAGE_GUARD * 2u];
    unsigned i;
    for (i = 0; i < sizeof staged; ++i)
        staged[i] = c->busRead8(c, g->view - STAGE_GUARD + i);
    for (i = 0; i < W * H; i += 4) c->busWrite32(c, PAGE + i, 0xa5a5a5a5u);
    c->busWrite32(c, g->back, PAGE);
    c->busWrite32(c, g->nodraw, 0);
    c->busWrite32(c, g->frames, frame);
    c->busWrite32(c, g->work, milliseconds * 16780u);
    if (!call(g, g->invalidate, 0) || !call(g, g->world, g->view)) return;
    for (i = 0; i < sizeof staged; ++i)
        if (c->busRead8(c, g->view - STAGE_GUARD + i) != staged[i]) {
            fprintf(stderr, "renderer overwrote staged visibility inputs or guard at byte %u\n", i);
            ++failures;
            return;
        }
    for (i = 0; i < W * H; ++i) pixels[i] = c->busRead8(c, PAGE + i);
}

static void compare(const uint8_t *reference, const uint8_t *actual, unsigned light,
                    const char *phase, unsigned frame)
{
    unsigned i, different = 0, first = 0;
    for (i = 0; i < W * H; ++i) if (reference[i] != actual[i]) {
        if (!different) first = i;
        ++different;
    }
    if (different) {
        fprintf(stderr, "light %u %s frame %u: %u pixels missing/changed; first %u,%u (%u != %u)\n",
                light, phase, frame, different, first % W, first / W, actual[first], reference[first]);
        ++failures;
    }
}

int main(int argc, char **argv)
{
    static struct mLogger logger = { .log = quiet_log };
    unsigned light, i, frame, full;
    uint8_t reference[W * H], actual[W * H];
    if (argc != 3 && argc != 5) {
        fprintf(stderr, "usage: test_ow_visibility GAME.gba GAME.nm [REFERENCE.gba REFERENCE.nm]\n"); return 2;
    }
    mLogSetDefaultLogger(&logger);
    for (full = 0; full < 2; ++full) for (light = 0; light < 3; ++light) {
        Game oracle = load_game(argv[argc == 5 ? 3 : 1], argv[argc == 5 ? 4 : 2]), game;
        scene(&oracle, light, 1, 0, 1, (int)full);
        render(&oracle, 1, 0, reference);
        scene(&oracle, light, 1, 1, 1, (int)full);
        render(&oracle, 2, 0, actual);
        compare(reference, actual, light, "depth-order", 2); ++order_cases;
        scene(&oracle, light, 1, 0, 0, (int)full);
        render(&oracle, 3, 0, actual);
        compare(reference, actual, light, "outside-clip", 3); ++clipping_cases;
        unload_game(&oracle);
        /* A fresh core preserves the real first-entry behavior, including
         * the red-map governor's old small initial budget on the baseline. */
        game = load_game(argv[1], argv[2]);
        scene(&game, light, 0, 0, 1, (int)full);
        frame = 1;
        render(&game, frame++, 0, actual);
        compare(reference, actual, light, "entry", frame - 1); ++timing_frames;
        for (i = 0; i < 16; ++i) {
            render(&game, frame++, 45, actual);
            compare(reference, actual, light, "sustained-overload", frame - 1); ++timing_frames;
        }
        for (i = 0; i < 16; ++i) {
            render(&game, frame++, i & 1u ? 18 : 45, actual);
            compare(reference, actual, light, "alternating-overload", frame - 1); ++timing_frames;
        }
        frame += 90;
        for (i = 0; i < 4; ++i) {
            render(&game, frame++, 45, actual);
            compare(reference, actual, light, "resume-after-gap", frame - 1); ++timing_frames;
        }
        for (i = 0; i < 8; ++i) {
            render(&game, frame++, 18, actual);
            compare(reference, actual, light, "recovery", frame - 1); ++timing_frames;
        }
        unload_game(&game);
    }
    printf("ow visibility: %u timing frames, %u depth-order cases, %u clipping cases, %u failures\n",
           timing_frames, order_cases, clipping_cases, failures);
    return failures ? 1 : 0;
}

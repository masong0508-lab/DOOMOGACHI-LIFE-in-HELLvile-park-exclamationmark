/* Execute the cartridge's real ARM/Thumb renderer in mGBA. Compare terrain
 * with an earlier ROM and check the repeated-tile loop against a pixel oracle.
 * No replacement renderer or host implementation of its copy loop is used.
 *
 * cc -std=gnu99 -O2 -Wall -Wextra test_ow_ground.c -lmgba -o test_ow_ground
 * test_ow_ground BASE.gba BASE.nm NEW.gba NEW.nm
 * The .nm files are arm-none-eabi-nm -n output from the corresponding ELF.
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

typedef struct Game {
    struct mCore *core;
    color_t *video;
    uint32_t world, invalidate, back, nodraw, map, repeat, view, source;
    uint64_t last_cycles, terrain_cycles[6];
} Game;

static unsigned failures, terrain_cases, copy_cases;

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
    /* Each ROM can lay out its globals differently. Keep the serialized view
     * and source tile above all linked EWRAM, never inside another game's state. */
    uint32_t end = symbol(nm, "__ewram_end");
    if (end < 0x02000000u || end > 0x02040000u) {
        fprintf(stderr, "missing or invalid __ewram_end in %s\n", nm); exit(2);
    }
    g.view = (end + 3u) & ~3u;
    g.source = g.view + 36u;
    if (g.source + 256u > 0x02040000u) {
        fprintf(stderr, "insufficient free EWRAM for renderer test in %s\n", nm); exit(2);
    }
    g.world = symbol(nm, "plat_overworld");
    g.invalidate = symbol(nm, "ow_invalidate");
    g.back = symbol(nm, "gba_back");
    g.nodraw = symbol(nm, "gba_nodraw");
    g.map = symbol(nm, "doomo_map");
    g.repeat = symbol(nm, "ow_tile16_run");
    if (!g.world || !g.invalidate || !g.back || !g.nodraw || !g.map) {
        fprintf(stderr, "missing renderer symbols in %s\n", nm); exit(2);
    }
    g.core = mCoreFind(rom);
    if (!g.core || !g.core->init(g.core)) { fprintf(stderr, "cannot initialize %s\n", rom); exit(2); }
    mCoreInitConfig(g.core, NULL);
    mCoreConfigSetDefaultIntValue(&g.core->config, "skipBios", 1);
    mCoreConfigSetDefaultValue(&g.core->config, "idleOptimization", "ignore");
    mCoreLoadConfig(g.core);
    g.video = calloc(W * H, sizeof *g.video);
    g.core->setVideoBuffer(g.core, g.video, W);
    if (!mCoreLoadFile(g.core, rom)) { fprintf(stderr, "cannot load %s\n", rom); exit(2); }
    g.core->reset(g.core);
    for (i = 0; i < 90; ++i) g.core->runFrame(g.core);
    /* Test calls run outside the game loop, with audio DMA/interrupts stopped.
     * All rendering, texture lookup and VRAM accesses still execute on ARM7. */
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

static int call(Game *g, uint32_t address, int thumb, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    struct ARMCore *cpu = g->core->cpu;
    unsigned steps, r;
    uint64_t start;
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
    return 1;
}

static void fill_page(Game *g)
{
    unsigned i;
    for (i = 0; i < W * H; i += 4) g->core->busWrite32(g->core, PAGE + i, 0xa5a5a5a5u);
}

/* The 32-bit target layouts are serialized explicitly: the host can be 64-bit.
 * DoomoMap cells start at +12; DoomoOverworldView is 36 bytes on ARM. */
static void terrain(Game *g, unsigned pattern, int vx, int vy, int vw, int vh,
                    int scrollx, int scrolly, unsigned light, uint8_t *pixels)
{
    struct mCore *c = g->core;
    unsigned x, y, i;
    fill_page(g);
    c->busWrite32(c, g->back, PAGE);
    c->busWrite32(c, g->nodraw, 0);
    c->busWrite32(c, g->map, 0);
    c->busWrite32(c, g->map + 4, 0x00001010u); /* 16 x 16 overworld */
    c->busWrite32(c, g->map + 8, 15);
    for (y = 0; y < 16; ++y) for (x = 0; x < 16; ++x) {
        uint32_t tex = pattern == 0 ? 1u : pattern == 1 ? 3u : 1u + (x / 4 + y / 3) % 6u;
        uint32_t floor = pattern == 2 && x % 4 == 2 ? 255u : 0u;
        uint32_t wall = pattern == 3 && (x + y) % 7 == 0 ? 7u : 0u;
        uint32_t level = pattern == 4 ? (x % 4 == 1 ? 4u : 15u) : 8u;
        if (pattern == 5 && (x + 2 * y) % 5 == 1) floor = 3;
        c->busWrite32(c, g->map + 12 + (y * 16 + x) * 8, wall | (tex << 8) | (floor << 24));
        c->busWrite32(c, g->map + 16 + (y * 16 + x) * 8, 5u | (level << 8));
    }
    for (i = 0; i < 36; i += 4) c->busWrite32(c, g->view + i, 0);
    c->busWrite32(c, g->view, g->map);
    c->busWrite32(c, g->view + 4, (uint32_t)((scrollx + vw / 2) * 4) << 16);
    c->busWrite32(c, g->view + 8, (uint32_t)((scrolly + vh / 2) * 4) << 16);
    c->busWrite16(c, g->view + 12, (uint16_t)vx); c->busWrite16(c, g->view + 14, (uint16_t)vy);
    c->busWrite16(c, g->view + 16, (uint16_t)vw); c->busWrite16(c, g->view + 18, (uint16_t)vh);
    /* Day, night, and night plus view tint. Time varies animated water. */
    c->busWrite32(c, g->view + 28, light == 0 ? 15u : light == 1 ? 3u : (3u | (1u << 8) | (9u << 16)));
    c->busWrite16(c, g->view + 32, (uint16_t)(pattern * 19 + light * 7));
    if (!call(g, g->invalidate, 1, 0, 0, 0, 0) || !call(g, g->world, 1, g->view, 0, 0, 0)) return;
    g->terrain_cycles[pattern] += g->last_cycles;
    for (i = 0; i < W * H; ++i) pixels[i] = c->busRead8(c, PAGE + i);
}

static void terrain_parity(Game *base, Game *next)
{
    static const int views[][6] = {
        {0, 0, 240, 160, 0, 0}, {0, 0, 240, 160, 2, 7},
        {0, 0, 240, 160, -14, -11}, {0, 0, 240, 160, 230, 237},
        {10, 9, 177, 119, 6, 5}, {11, 7, 181, 121, -19, -5},
        {-4, -3, 161, 97, 24, 17}, {214, 139, 40, 35, 8, 8}
    };
    uint8_t a[W * H], b[W * H];
    unsigned p, v, l, i;
    for (p = 0; p < 6; ++p) for (v = 0; v < sizeof views / sizeof views[0]; ++v)
        for (l = 0; l < 3; ++l) {
            const int *q = views[v];
            terrain(base, p, q[0], q[1], q[2], q[3], q[4], q[5], l, a);
            terrain(next, p, q[0], q[1], q[2], q[3], q[4], q[5], l, b);
            ++terrain_cases;
            for (i = 0; i < sizeof a; ++i) if (a[i] != b[i]) {
                fprintf(stderr, "terrain pattern %u view %u light %u differs at %u,%u: %u != %u\n",
                        p, v, l, i % W, i / W, b[i], a[i]);
                ++failures; break;
            }
        }
}

static void copy_oracle(Game *g)
{
    unsigned rows, tiles, memory, x, y;
    if (!g->repeat) { fprintf(stderr, "candidate has no repeated-ground copy function\n"); ++failures; return; }
    for (memory = 0; memory < 2; ++memory) for (rows = 1; rows <= 16; ++rows)
        for (tiles = 1; tiles <= 15; ++tiles) {
            uint32_t src = memory ? 0x06013600u : g->source;
            unsigned x0 = tiles == 15 ? 0 : 4, y0 = 143, offset = (16 - rows) * 16;
            fill_page(g);
            for (y = 0; y < 16; ++y) for (x = 0; x < 16; x += 2)
                g->core->busWrite16(g->core, src + y * 16 + x,
                                   (uint16_t)(((1 + x + y * 17) & 255u) | ((2 + x + y * 17) & 255u) << 8));
            if (!call(g, g->repeat, 0, PAGE + y0 * W + x0, src + offset, rows, tiles)) return;
            ++copy_cases;
            for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
                unsigned want = 0xa5u;
                if (y >= y0 && y < y0 + rows && x >= x0 && x < x0 + tiles * 16)
                    want = (1 + ((x - x0) & 15u) + (y - y0 + 16 - rows) * 17) & 255u;
                if (g->core->busRead8(g->core, PAGE + y * W + x) != want) {
                    fprintf(stderr, "copy memory %u rows %u tiles %u differs at %u,%u\n", memory, rows, tiles, x, y);
                    ++failures; goto next_case;
                }
            }
next_case: ;
        }
}

int main(int argc, char **argv)
{
    static struct mLogger logger = { .log = quiet_log };
    Game base, next;
    unsigned p;
    if (argc != 5) { fprintf(stderr, "usage: test_ow_ground BASE.gba BASE.nm NEW.gba NEW.nm\n"); return 2; }
    mLogSetDefaultLogger(&logger);
    base = load_game(argv[1], argv[2]); next = load_game(argv[3], argv[4]);
    terrain_parity(&base, &next);
    for (p = 0; p < 6; ++p)
        printf("terrain pattern %u: %llu -> %llu ARM cycles\n", p,
               (unsigned long long)base.terrain_cycles[p], (unsigned long long)next.terrain_cycles[p]);
    copy_oracle(&next);
    base.core->deinit(base.core); next.core->deinit(next.core);
    free(base.video); free(next.video);
    printf("ow ground: %u terrain comparisons, %u copy/guard cases, %u failures\n", terrain_cases, copy_cases, failures);
    return failures ? 1 : 0;
}

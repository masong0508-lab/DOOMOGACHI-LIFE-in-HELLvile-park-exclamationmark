/* Execute the cartridge's real ARM/Thumb renderer in mGBA. Compare terrain
 * with an earlier ROM and check tile copies, clipped terrain strips and
 * palette-remapped rectangles against independent pixel oracles. No host
 * renderer replaces target code.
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
#define STACK_LOW (STACK - 5632u)
#define GUARD 32u
#define SHADE_PAGE (PAGE + 64u)

typedef struct Game {
    struct mCore *core;
    color_t *video;
    uint32_t world, invalidate, back, nodraw, map, tile, strip, repeat, overlay, view, source;
    uint32_t shade, colormap, lut;
    uint64_t last_cycles, terrain_cycles[6], shade_cycles[4], shadow_cycles;
    uint64_t tile_cycles[3][2][16];
} Game;

static unsigned failures, terrain_cases, copy_cases, single_copy_cases, strip_copy_cases;
static unsigned shade_cases, shade_counts[4], shadow_cases;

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
    g.lut = g.source + 256u + GUARD;
    if (g.lut + 257u + GUARD > 0x02040000u ||
        symbol(nm, "__iwram_bss_end") > STACK_LOW) {
        fprintf(stderr, "insufficient free EWRAM for renderer test in %s\n", nm); exit(2);
    }
    g.world = symbol(nm, "plat_overworld");
    g.invalidate = symbol(nm, "ow_invalidate");
    g.back = symbol(nm, "gba_back");
    g.nodraw = symbol(nm, "gba_nodraw");
    g.map = symbol(nm, "doomo_map");
    g.tile = symbol(nm, "ow_tile16");
    g.strip = symbol(nm, "ow_tile_strip16");
    g.repeat = symbol(nm, "ow_tile16_run");
    g.overlay = symbol(nm, "iwram_ovl_use");
    g.shade = symbol(nm, "ow_shade");
    g.colormap = symbol(nm, "doomo_art_colormap");
    if (!g.world || !g.invalidate || !g.back || !g.nodraw || !g.map ||
        !g.tile || !g.shade || !g.colormap) {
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
    unsigned rows, tiles, memory, align, x, y;
    if (!g->repeat) { fprintf(stderr, "candidate has no repeated-ground copy function\n"); ++failures; return; }
    /* The terrain calls above also load OVL_OW. State this requirement
     * explicitly so the copy oracle remains safe when run on its own. */
    if (g->overlay && !call(g, g->overlay, 1, 5, 0, 0, 0)) return;
    for (memory = 0; memory < 2; ++memory) for (rows = 1; rows <= 16; ++rows)
        for (align = 0; align < 2; ++align) for (tiles = 1; tiles <= 15 - align; ++tiles) {
            uint32_t src = memory ? 0x06013600u : g->source;
            unsigned x0 = tiles == 15 ? 0 : 4 + align * 2, y0 = 143, offset = (16 - rows) * 16;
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
                    fprintf(stderr, "copy memory %u alignment %u rows %u tiles %u differs at %u,%u\n", memory, align, rows, tiles, x, y);
                    ++failures; goto next_case;
                }
            }
next_case: ;
        }
}

static uint8_t shade_pixel(unsigned at, unsigned seed)
{
    /* Each aligned 256-byte band visits the full source palette. Vary
     * the starting phase so odd edges do not always see the same colour. */
    return (uint8_t)(at + (at >> 8) * 17u + seed * 37u);
}

static void single_copy_case(Game *g, const uint8_t tile[256], unsigned memory,
                             unsigned rows, unsigned align)
{
    struct mCore *c = g->core;
    uint32_t src = memory == 0 ? g->colormap + 15u * 256u :
                   memory == 1 ? g->source : 0x06013600u;
    unsigned x0 = align ? 222u : 224u, y0 = H - rows, offset = (16u - rows) * 16u;
    uint8_t source_before[256u + 2u * GUARD];
    unsigned x, y, i;
    /* The same 256 varied palette bytes live in ROM, EWRAM and VRAM.
     * The final copied row reaches the exact end of each source tile. */
    if (memory) {
        for (i = 0; i < sizeof source_before; i += 2u)
            c->busWrite16(c, src - GUARD + i, 0xb37cu);
        for (i = 0; i < 256u; i += 2u)
            c->busWrite16(c, src + i, (uint16_t)(tile[i] | (unsigned)tile[i + 1u] << 8));
    }
    for (i = 0; i < sizeof source_before; ++i)
        source_before[i] = c->busRead8(c, src - GUARD + i);
    for (i = 0; i < GUARD; i += 4u) {
        c->busWrite32(c, SHADE_PAGE - GUARD + i, 0x91b7e53du);
        c->busWrite32(c, SHADE_PAGE + W * H + i, 0x6a32c80fu);
    }
    for (i = 0; i < W * H; i += 4u)
        c->busWrite32(c, SHADE_PAGE + i,
                      (uint32_t)shade_pixel(i, rows) | (uint32_t)shade_pixel(i + 1u, rows) << 8 |
                      (uint32_t)shade_pixel(i + 2u, rows) << 16 | (uint32_t)shade_pixel(i + 3u, rows) << 24);
    if (!call(g, g->tile, 0, SHADE_PAGE + y0 * W + x0, src + offset, rows, 0)) return;
    g->tile_cycles[memory][align][rows - 1u] = g->last_cycles;
    for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
        unsigned want = shade_pixel(y * W + x, rows);
        if (y >= y0 && x >= x0 && x < x0 + 16u)
            want = tile[offset + (y - y0) * 16u + x - x0];
        if (c->busRead8(c, SHADE_PAGE + y * W + x) != want) {
            fprintf(stderr, "single tile memory %u alignment %u rows %u differs at %u,%u\n",
                    memory, align * 2u, rows, x, y);
            ++failures; return;
        }
    }
    for (i = 0; i < sizeof source_before; ++i)
        if (c->busRead8(c, src - GUARD + i) != source_before[i]) {
            fprintf(stderr, "single tile changed its source or guard\n"); ++failures; return;
        }
    for (i = 0; i < GUARD; i += 4u)
        if (c->busRead32(c, SHADE_PAGE - GUARD + i) != 0x91b7e53du ||
            c->busRead32(c, SHADE_PAGE + W * H + i) != 0x6a32c80fu) {
            fprintf(stderr, "single tile escaped framebuffer\n"); ++failures; return;
        }
    if (c->busRead16(c, 0x040000deu) & 0x8000u) {
        fprintf(stderr, "single tile returned with DMA3 enabled\n"); ++failures;
    }
}

static void single_copy_oracle(Game *base, Game *next)
{
    static const char *const names[] = {"ROM", "EWRAM", "VRAM"};
    uint8_t tile[256];
    unsigned memory, rows, align, i;
    for (i = 0; i < sizeof tile; ++i)
        tile[i] = base->core->busRead8(base->core, base->colormap + 15u * 256u + i);
    for (memory = 0; memory < 3u; ++memory) for (align = 0; align < 2u; ++align) {
        uint64_t a = 0, b = 0;
        for (rows = 1; rows <= 16u; ++rows) {
            single_copy_case(base, tile, memory, rows, align);
            single_copy_case(next, tile, memory, rows, align);
            a += base->tile_cycles[memory][align][rows - 1u];
            b += next->tile_cycles[memory][align][rows - 1u];
            ++single_copy_cases;
        }
        printf("single tile %s dst+%u: rows 1..16 mean %.1f -> %.1f ARM cycles; "
               "one row %llu -> %llu; 16 rows %llu -> %llu\n", names[memory], align * 2u,
               (double)a / 16.0, (double)b / 16.0,
               (unsigned long long)base->tile_cycles[memory][align][0],
               (unsigned long long)next->tile_cycles[memory][align][0],
               (unsigned long long)base->tile_cycles[memory][align][15],
               (unsigned long long)next->tile_cycles[memory][align][15]);
    }
}

static void strip_copy_oracle(Game *g)
{
    struct mCore *c = g->core;
    uint8_t tile[256], source_before[256u + 2u * GUARD];
    unsigned memory, rows, width, align, salign, x, y, i;
    if (!g->strip) { fprintf(stderr, "candidate has no clipped-strip copy function\n"); ++failures; return; }
    if (!g->overlay || !call(g, g->overlay, 1, 5, 0, 0, 0)) return;
    for (i = 0; i < sizeof tile; ++i)
        tile[i] = c->busRead8(c, g->colormap + 15u * 256u + i);
    for (memory = 0; memory < 3u; ++memory) {
        uint32_t src = memory == 0 ? g->colormap + 15u * 256u :
                       memory == 1 ? g->source : 0x06013600u;
        if (memory) {
            for (i = 0; i < sizeof source_before; i += 2u)
                c->busWrite16(c, src - GUARD + i, 0xb37cu);
            for (i = 0; i < sizeof tile; i += 2u)
                c->busWrite16(c, src + i, (uint16_t)(tile[i] | (unsigned)tile[i + 1u] << 8));
        }
        for (i = 0; i < sizeof source_before; ++i)
            source_before[i] = c->busRead8(c, src - GUARD + i);
        for (rows = 1; rows <= 16u; ++rows) for (width = 2; width < 16u; width += 2u)
            for (align = 0; align < 2u; ++align) for (salign = 0; salign < 2u; ++salign) {
                /* Both halfword alignments, exact source bottom row, and
                 * alternating destination edges expose stride/length errors. */
                unsigned x0 = rows & 1u ? align * 2u :
                              W - width - ((W - width - align * 2u) & 3u);
                unsigned y0 = rows & 2u ? H - rows : 0u;
                unsigned offset = (16u - rows) * 16u + salign * 2u;
                for (i = 0; i < GUARD; i += 4u) {
                    c->busWrite32(c, SHADE_PAGE - GUARD + i, 0x91b7e53du);
                    c->busWrite32(c, SHADE_PAGE + W * H + i, 0x6a32c80fu);
                }
                for (i = 0; i < W * H; i += 4u)
                    c->busWrite32(c, SHADE_PAGE + i,
                                  (uint32_t)shade_pixel(i, rows) | (uint32_t)shade_pixel(i + 1u, rows) << 8 |
                                  (uint32_t)shade_pixel(i + 2u, rows) << 16 | (uint32_t)shade_pixel(i + 3u, rows) << 24);
                if (!call(g, g->strip, 0, SHADE_PAGE + y0 * W + x0,
                          src + offset, rows, width / 2u)) return;
                ++strip_copy_cases;
                for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
                    unsigned want = shade_pixel(y * W + x, rows);
                    if (y >= y0 && y < y0 + rows && x >= x0 && x < x0 + width)
                        want = tile[offset + (y - y0) * 16u + x - x0];
                    if (c->busRead8(c, SHADE_PAGE + y * W + x) != want) {
                        fprintf(stderr, "tile strip memory %u src+%u dst+%u rows %u width %u differs at %u,%u\n",
                                memory, salign * 2u, align * 2u, rows, width, x, y);
                        ++failures; return;
                    }
                }
                for (i = 0; i < sizeof source_before; ++i)
                    if (c->busRead8(c, src - GUARD + i) != source_before[i]) {
                        fprintf(stderr, "tile strip changed its source or guard\n"); ++failures; return;
                    }
                for (i = 0; i < GUARD; i += 4u)
                    if (c->busRead32(c, SHADE_PAGE - GUARD + i) != 0x91b7e53du ||
                        c->busRead32(c, SHADE_PAGE + W * H + i) != 0x6a32c80fu) {
                        fprintf(stderr, "tile strip escaped framebuffer\n"); ++failures; return;
                    }
                if (c->busRead16(c, 0x040000deu) & 0x8000u) {
                    fprintf(stderr, "tile strip returned with DMA3 enabled\n"); ++failures; return;
                }
            }
    }
}

static void shade_case(Game *g, const uint8_t cm[256], unsigned map_kind,
                       unsigned x0, unsigned width, unsigned y0, unsigned rows,
                       unsigned seed)
{
    struct mCore *c = g->core;
    uint32_t table = map_kind < 2 ? g->colormap + (map_kind ? 8u : 3u) * 256u
                                  : g->lut + (map_kind == 3);
    unsigned x, y, i;
    c->busWrite32(c, g->back, SHADE_PAGE);
    /* The complete framebuffer guards every byte outside the rectangle;
     * additional sentinels guard both ends of that framebuffer. VRAM
     * initialization uses halfword/word stores, as hardware requires. */
    for (i = 0; i < GUARD; i += 4) {
        c->busWrite32(c, SHADE_PAGE - GUARD + i, 0x6d29b4e7u);
        c->busWrite32(c, SHADE_PAGE + W * H + i, 0x4b8ec531u);
    }
    for (i = 0; i < W * H; i += 4)
        c->busWrite32(c, SHADE_PAGE + i,
                      (uint32_t)shade_pixel(i, seed) | (uint32_t)shade_pixel(i + 1u, seed) << 8 |
                      (uint32_t)shade_pixel(i + 2u, seed) << 16 | (uint32_t)shade_pixel(i + 3u, seed) << 24);
    for (i = 0; i < 257u + 2u * GUARD; ++i)
        c->busWrite8(c, g->lut - GUARD + i, 0xa6);
    if (map_kind >= 2) for (i = 0; i < 256; ++i) c->busWrite8(c, table + i, cm[i]);
    if (!call5(g, g->shade, 0, x0, x0 + width, y0, y0 + rows, table)) return;
    g->shade_cycles[map_kind] += g->last_cycles;
    if (map_kind == 1 && rows == 1 && (width == 11 || width == 13))
        g->shadow_cycles += g->last_cycles;
    for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
        uint8_t original = shade_pixel(y * W + x, seed);
        unsigned want = x >= x0 && x < x0 + width && y >= y0 && y < y0 + rows ? cm[original] : original;
        if (c->busRead8(c, SHADE_PAGE + y * W + x) != want) {
            fprintf(stderr, "shade map %u rect %u,%u %ux%u differs at %u,%u\n",
                    map_kind, x0, y0, width, rows, x, y);
            ++failures; return;
        }
    }
    for (i = 0; i < GUARD; i += 4) if (
            c->busRead32(c, SHADE_PAGE - GUARD + i) != 0x6d29b4e7u ||
            c->busRead32(c, SHADE_PAGE + W * H + i) != 0x4b8ec531u) {
        fprintf(stderr, "shade map %u rect %u,%u %ux%u escaped framebuffer\n", map_kind, x0, y0, width, rows);
        ++failures; return;
    }
    for (i = 0; i < 257u + 2u * GUARD; ++i) {
        uint32_t at = g->lut - GUARD + i;
        unsigned want = map_kind >= 2 && at >= table && at < table + 256u ? cm[at - table] : 0xa6u;
        if (c->busRead8(c, at) != want) {
            fprintf(stderr, "shade changed its lookup table or guard\n"); ++failures; return;
        }
    }
}

static void shade_oracle(Game *base, Game *next)
{
    static const unsigned widths[] = {1, 2, 3, 4, 11, 13, 15, 16, 31, 32, 63, 127, 240};
    static const unsigned heights[] = {1, 2, 8};
    static const char *const names[] = {"colormap 3", "colormap 8", "custom zero mapping", "unaligned inverse map"};
    uint8_t maps[4][256];
    unsigned m, wi, hi, xi, yi, i;
    if (!base->overlay || !next->overlay ||
        !call(base, base->overlay, 1, 5, 0, 0, 0) || !call(next, next->overlay, 1, 5, 0, 0, 0)) return;
    for (i = 0; i < 256; ++i) {
        maps[0][i] = base->core->busRead8(base->core, base->colormap + 3u * 256u + i);
        maps[1][i] = base->core->busRead8(base->core, base->colormap + 8u * 256u + i);
        maps[2][i] = i == 0 ? 197u : i % 7u == 0 ? 0u : (uint8_t)(i * 109u + 71u);
        maps[3][i] = (uint8_t)(255u - i);
    }
    for (m = 0; m < 4; ++m) for (wi = 0; wi < sizeof widths / sizeof widths[0]; ++wi) {
        unsigned width = widths[wi], last = W - width;
        unsigned starts[] = {0, 1, 2, 3, (last / 2u) & ~1u, ((last / 2u) & ~1u) + 1u,
                             last ? last - 1u : 0u, last};
        for (xi = 0; xi < sizeof starts / sizeof starts[0]; ++xi) {
            unsigned x0 = starts[xi];
            if (x0 > last) continue;
            for (i = 0; i < xi && starts[i] != x0; ++i) {}
            if (i < xi) continue;
            for (hi = 0; hi < sizeof heights / sizeof heights[0]; ++hi) {
                unsigned rows = heights[hi];
                unsigned tops[] = {0, 1, 37, 77, H - rows};
                for (yi = 0; yi < sizeof tops / sizeof tops[0]; ++yi) {
                    unsigned seed = shade_cases + 1u;
                    shade_case(base, maps[m], m, x0, width, tops[yi], rows, seed);
                    shade_case(next, maps[m], m, x0, width, tops[yi], rows, seed);
                    ++shade_cases; ++shade_counts[m];
                    if (m == 1 && rows == 1 && (width == 11 || width == 13)) ++shadow_cases;
                }
            }
        }
    }
    for (m = 0; m < 4; ++m)
        printf("shade %s: %u rectangles, %llu -> %llu ARM cycles (mean %.1f -> %.1f)\n",
               names[m], shade_counts[m], (unsigned long long)base->shade_cycles[m],
               (unsigned long long)next->shade_cycles[m],
               (double)base->shade_cycles[m] / shade_counts[m], (double)next->shade_cycles[m] / shade_counts[m]);
    printf("shade body-shadow widths 11/13, one row, colormap 8: %u rectangles, mean %.1f -> %.1f ARM cycles\n",
           shadow_cases, (double)base->shadow_cycles / shadow_cases, (double)next->shadow_cycles / shadow_cases);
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
    single_copy_oracle(&base, &next);
    strip_copy_oracle(&next);
    shade_oracle(&base, &next);
    base.core->deinit(base.core); next.core->deinit(next.core);
    free(base.video); free(next.video);
    printf("ow ground: %u terrain comparisons, %u copy/guard cases, %u single-tile comparisons, "
           "%u strip/guard cases, %u shade/guard comparisons, %u failures\n",
           terrain_cases, copy_cases, single_copy_cases, strip_copy_cases, shade_cases, failures);
    return failures ? 1 : 0;
}

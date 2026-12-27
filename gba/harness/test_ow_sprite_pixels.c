#if defined(PORTRAIT_FINISH_ABI_ONLY)
/* Compile with the cartridge compiler to validate the private 32-bit
 * canvas layout used by the actual-ROM finishing comparison below. */
#include <stddef.h>
#include "../../core/src/portrait_int.h"
_Static_assert(sizeof(PCanvas) == 4480, "portrait canvas size");
_Static_assert(offsetof(PCanvas, px) == 3840, "portrait pixels");
_Static_assert(offsetof(PCanvas, id) == 3844, "portrait ids");
_Static_assert(offsetof(PCanvas, w) == 3848, "portrait width");
_Static_assert(offsetof(PCanvas, h) == 3852, "portrait height");
_Static_assert(offsetof(PCanvas, pline) == 3866, "portrait line colours");
_Static_assert(offsetof(PCanvas, pflag) == 4122, "portrait part flags");
#else
/* Run the cartridge's actual ARM sprite renderer against an independent
 * per-pixel oracle and another cartridge. The host never substitutes a row
 * kernel. This includes the VRAM halfword edge rules, real palette tables,
 * all source alignments, EWRAM/ROM inputs, and source/frame/stack guards.
 *
 * cc -std=gnu99 -O2 -Wall -Wextra -Werror test_ow_sprite_pixels.c -lmgba -o test_ow_sprite_pixels
 * test_ow_sprite_pixels BASE.gba BASE.nm NEW.gba NEW.nm
 * The .nm files are arm-none-eabi-nm -n output for the corresponding ELF.
 *
 * Like ow_sprite_selftest, this borrows the frozen world's gba_ow region.
 * Its bounds are checked against the linked billboard arena; it does not
 * depend on spare EWRAM or a particular build's absolute global addresses.
 * Only unused padding in the emulated ROM is changed for ROM-source cases.
 * The cartridge files themselves are never modified.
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
#define GUARD 32u
#define PAGE 0x0600a000u
#define PAGE_BYTES (W * H)
#define FRAME_BYTES (PAGE_BYTES + 2u * GUARD)
#define STACK 0x03007b00u
#define RETURN_PC STACK
#define STACK_LOW (STACK - 1536u)
#define LUT_BYTES 2096u
#define MAX_PIXELS (127u * 96u)
#define MAX_HEIGHT 256u
#define SOURCE_BYTES (MAX_PIXELS + 2u * GUARD + 4u)
#define ROM_SOURCE 0x09ff0000u
#define BB_FLIPX 1
#define BB_TRANSLUCENT 4

typedef struct Case {
    const char *group;
    unsigned id, pattern, align, rom, custom, direct, art, no_bounds, odd_bounds, uniform;
    int w, h, scale, q8, flags, x, y;
    int vx, vy, vw, vh, light, night, tint, tint_level, luts;
    uint32_t seed;
} Case;

typedef struct Game {
    const char *name;
    struct mCore *core;
    color_t *video;
    uint32_t sprite, fractional, video_blit, sprite_spans, sprite_spans_lit, sprite_mirrored, mirror_lookup;
    uint32_t mapped_rows, mapped_rows_end, raw_rows, raw_rows_end;
    uint32_t overlay_use, overlay_current, overlay_loads, overlay_tail;
    unsigned sprite_group, loaded_group;  /* ow_sprite's group (0: it stays in IWRAM), the one in now */
    uint32_t overlay_start, overlay_end, overlay_lma[6], overlay_size[6];
    uint32_t frame_luts, frame_luts_keep, frame_luts_end, owf, back, nodraw;
    uint32_t luts_store, night_map_override;
    unsigned keep_luts, expect_luts_reuse;
    uint32_t luts, image, source, custom_map, bounds, maps, tints, blends;
    uint32_t art_frames, art_rows, art_bounds;
    unsigned art_count, row_total, span_group;
    uint8_t colormap[16][256], tintmap[6][256];
    uint8_t tintblend[6][17][256];
    uint64_t cycles;
    int use_video_blit;
    uint32_t read_begin, read_end, bad_read;
    uint32_t read_metadata_begin, read_metadata_end, read_pc;
    int read_arm;
    uint32_t (*load8)(struct ARMCore *, uint32_t, int *);
} Game;

static const uint8_t bayer[16] = {
    0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5
};
static unsigned failures, cases, layers, guarded_reads, direct_calls, span_calls, lit_span_calls, art_cases, checked_rows;
static unsigned overlay_checks;
static unsigned luts_transitions, luts_reuses, luts_invalidations, luts_reuse_failures;
static Game *reading_game;

static void quiet_log(struct mLogger *logger, int category, enum mLogLevel level,
                      const char *format, va_list args)
{ (void)logger; (void)category; (void)level; (void)format; (void)args; }

static void fatal(const char *message, const char *detail)
{
    fprintf(stderr, "%s: %s\n", message, detail);
    exit(2);
}

static uint32_t optional_symbol(const char *path, const char *name)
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
    return 0;
}

static uint32_t symbol(const char *path, const char *name)
{
    uint32_t address = optional_symbol(path, name);
    if (!address) fatal("missing symbol", name);
    return address;
}

static uint32_t symbol_extent(const char *path, uint32_t start)
{
    FILE *f = fopen(path, "r");
    char line[512], label[256], kind;
    unsigned address;
    uint32_t end = UINT32_MAX;
    if (!f) { perror(path); exit(2); }
    while (fgets(line, sizeof line, f))
        if (sscanf(line, "%x %c %255s", &address, &kind, label) == 3 &&
            address > start && address < end) end = address;
    fclose(f);
    return end == UINT32_MAX ? 0 : end - start;
}

static unsigned span_overlay(const char *nm, uint32_t address, const char *helper)
{
    char path[1024], line[256], section[64], name[128];
    size_t n = strlen(nm);
    FILE *f;
    unsigned pc;
    if (n < 3 || n + 2 > sizeof path || strcmp(nm + n - 3, ".nm"))
        fatal("expected matching .nm/.ovl files for overlay test", nm);
    memcpy(path, nm, n - 3);
    strcpy(path + n - 3, ".ovl");
    f = fopen(path, "r");
    if (!f) fatal("cannot read overlay section map", path);
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "%x %63s %127s", &pc, section, name) != 3 ||
            pc != address || strcmp(name, helper)) continue;
        fclose(f);
        if (!strcmp(section, ".ovl_2d")) return 2;
        if (!strcmp(section, ".ovl_ow")) return 5;
        fatal("unexpected sprite-span overlay", section);
    }
    fclose(f);
    fatal("sprite-span helper missing from overlay map", path);
    return 0;
}

/* Function boundaries must come from the same overlay group: the other
 * groups deliberately have overlapping linked IWRAM addresses. */
static uint32_t overlay_function_end(const char *nm, uint32_t start, uint32_t end, unsigned group)
{
    char path[1024], line[256], section[64], name[128];
    const char *wanted = group == 5 ? ".ovl_ow" : ".ovl_2d";
    size_t n = strlen(nm);
    FILE *f;
    unsigned pc;
    if (n < 3 || n + 2 > sizeof path) fatal("invalid overlay symbol path", nm);
    memcpy(path, nm, n - 3); strcpy(path + n - 3, ".ovl");
    f = fopen(path, "r");
    if (!f) fatal("cannot read overlay function boundaries", path);
    while (fgets(line, sizeof line, f))
        if (sscanf(line, "%x %63s %127s", &pc, section, name) == 3 &&
            !strcmp(section, wanted) && pc > start && pc < end) end = pc;
    fclose(f);
    return end;
}

static uint32_t random_word(uint32_t *state)
{
    *state ^= *state << 13;
    *state ^= *state >> 17;
    *state ^= *state << 5;
    return *state;
}

static void write_bytes(Game *g, uint32_t address, const uint8_t *data, unsigned n, int rom)
{
    unsigned i;
    for (i = 0; i < n; ++i) {
        if (rom) g->core->rawWrite8(g->core, address + i, -1, data[i]);
        else g->core->busWrite8(g->core, address + i, data[i]);
    }
}

static int same_bytes(Game *g, uint32_t address, const uint8_t *data, unsigned n)
{
    unsigned i;
    for (i = 0; i < n; ++i)
        if (g->core->busRead8(g->core, address + i) != data[i]) return 0;
    return 1;
}

static void read_bytes(Game *g, uint32_t address, uint8_t *data, unsigned n)
{
    unsigned i;
    for (i = 0; i < n; ++i) data[i] = g->core->busRead8(g->core, address + i);
}

static Game load_game(const char *rom, const char *nm, const char *name)
{
    Game g = {0};
    uint32_t arena, end, bb, iwram;
    unsigned i;
    FILE *f = fopen(rom, "rb");
    uint8_t padding[65536];
    long size;
    if (!f) { perror(rom); exit(2); }
    if (fseek(f, 0, SEEK_END) || (size = ftell(f)) != 32 * 1024 * 1024L ||
        fseek(f, size - (long)sizeof padding, SEEK_SET) ||
        fread(padding, 1, sizeof padding, f) != sizeof padding)
        fatal("expected a padded 32 MiB cartridge", rom);
    fclose(f);
    if (padding[0] != 0 && padding[0] != 255) fatal("ROM test area is not padding", rom);
    for (i = 1; i < sizeof padding; ++i)
        if (padding[i] != padding[0]) fatal("ROM test area is not uniform padding", rom);

    g.name = name;
    g.sprite = symbol(nm, "ow_sprite");
    g.fractional = optional_symbol(nm, "ow_sprite_fractional");
    g.video_blit = symbol(nm, "vid_blit");
    g.sprite_spans = optional_symbol(nm, "ow_sprite_spans");
    g.sprite_spans_lit = optional_symbol(nm, "ow_sprite_spans_lit");
    g.sprite_mirrored = optional_symbol(nm, "draw_mirrored_sprite");
    g.mirror_lookup = optional_symbol(nm, "gba_sprite_mirror_pixels");
    g.overlay_use = g.sprite_spans ? symbol(nm, "iwram_ovl_use") : 0;
    if (g.sprite_spans) {
        static const char *const groups[6] = {NULL, "3d", "2d", "room", "ui", "ow"};
        char label[64];
        g.span_group = span_overlay(nm, g.sprite_spans, "ow_sprite_spans");
        if (g.sprite_spans_lit && span_overlay(nm, g.sprite_spans_lit, "ow_sprite_spans_lit") != g.span_group)
            fatal("raw and mapped sprite helpers use different overlays", nm);
        if (g.sprite >= symbol(nm, "__iwram_ovl_start") && g.sprite < symbol(nm, "__iwram_ovl_end"))
            g.sprite_group = span_overlay(nm, g.sprite, "ow_sprite");
        g.overlay_current = symbol(nm, "iwram_ovl_current");
        g.overlay_loads = symbol(nm, "iwram_ovl_loads");
        g.overlay_tail = symbol(nm, "iwram_ovl_2d_tail");
        g.overlay_start = symbol(nm, "__iwram_ovl_start");
        g.overlay_end = symbol(nm, "__iwram_ovl_end");
        for (i = 1; i < 6; ++i) {
            snprintf(label, sizeof label, "__iwram_ovl_%s_lma", groups[i]);
            g.overlay_lma[i] = optional_symbol(nm, label);
            snprintf(label, sizeof label, "__iwram_ovl_%s_size", groups[i]);
            g.overlay_size[i] = optional_symbol(nm, label);
        }
        g.mapped_rows = optional_symbol(nm, "ow_span_rows");
        g.raw_rows = optional_symbol(nm, "ow_raw_span_rows");
        g.mapped_rows_end = overlay_function_end(nm, g.mapped_rows, g.overlay_end, g.span_group);
        g.raw_rows_end = overlay_function_end(nm, g.raw_rows, g.overlay_end, g.span_group);
    }
    g.frame_luts = symbol(nm, "ow_frame_luts");
    g.frame_luts_keep = optional_symbol(nm, "ow_frame_luts_keep");
    /* The shipping compiler inlines the public one-line keep/end
     * wrappers. The real two-argument builder has the same ABI. */
    if (!g.frame_luts_keep) g.frame_luts_keep = symbol(nm, "frame_luts");
    g.frame_luts_end = optional_symbol(nm, "ow_frame_luts_end");
    g.owf = symbol(nm, "owf");
    g.back = symbol(nm, "gba_back");
    g.nodraw = symbol(nm, "gba_nodraw");
    arena = symbol(nm, "gba_ow");
    end = symbol(nm, "__ewram_end");
    iwram = symbol(nm, "__iwram_bss_end");
    if (arena < 0x02000000u || end > 0x02040000u || arena >= end ||
        iwram < 0x03000000u || iwram > STACK_LOW)
        fatal("invalid scratch or stack bounds", nm);
    g.core = mCoreFind(rom);
    if (!g.core || !g.core->init(g.core)) fatal("cannot initialize cartridge", rom);
    mCoreInitConfig(g.core, NULL);
    mCoreConfigSetDefaultIntValue(&g.core->config, "skipBios", 1);
    mCoreConfigSetDefaultValue(&g.core->config, "idleOptimization", "ignore");
    mCoreLoadConfig(g.core);
    g.video = calloc(PAGE_BYTES, sizeof *g.video);
    if (!g.video) fatal("cannot allocate video buffer", rom);
    g.core->setVideoBuffer(g.core, g.video, W);
    if (!mCoreLoadFile(g.core, rom)) fatal("cannot load cartridge", rom);
    g.core->reset(g.core);
    for (i = 0; i < 90; ++i) g.core->runFrame(g.core);
    g.core->busWrite16(g.core, 0x04000208u, 0);
    for (i = 0; i < 4; ++i) {
        g.core->busWrite16(g.core, 0x040000bau + i * 12, 0);
        g.core->busWrite16(g.core, 0x04000102u + i * 4, 0);
    }
    bb = g.core->busRead32(g.core, symbol(nm, "doomo_frame_bb"));
    g.luts = arena + GUARD;
    g.image = arena + 2240u;
    g.source = arena + 2304u;
    g.custom_map = arena + 14848u;
    g.bounds = arena + 15424u;
    if ((arena & 3u) || bb > end || bb < g.bounds + MAX_HEIGHT * 2u + GUARD + 1u ||
        g.source + SOURCE_BYTES > g.custom_map - GUARD)
        fatal("insufficient checked overworld arena", nm);
    g.maps = g.core->busRead32(g.core, symbol(nm, "doomo_colormap"));
    g.tints = g.core->busRead32(g.core, symbol(nm, "doomo_tintmap"));
    if (!g.maps || !g.tints) fatal("palettes are not initialized", nm);
    for (i = 0; i < sizeof g.colormap; ++i)
        ((uint8_t *)g.colormap)[i] = g.core->busRead8(g.core, g.maps + i);
    for (i = 0; i < sizeof g.tintmap; ++i)
        ((uint8_t *)g.tintmap)[i] = g.core->busRead8(g.core, g.tints + i);
    g.blends = optional_symbol(nm, "doomo_art_tintblend");
    if (g.blends) for (i = 0; i < sizeof g.tintblend; ++i)
        ((uint8_t *)g.tintblend)[i] = g.core->busRead8(g.core, g.blends + i);
    g.art_frames = symbol(nm, "doomo_art_frames");
    {
        /* Older ROMs garbage-collect frame_total. Derive the count from
         * retained sprite first/count entries and check the image array's
         * linked extent rather than assuming the candidate's layout. */
        uint32_t total = optional_symbol(nm, "doomo_art_frame_total");
        uint32_t table = symbol(nm, "doomo_art_spr");
        uint32_t bytes = symbol_extent(nm, table);
        unsigned derived = 0;
        if (!bytes || bytes % 4u || bytes > 4096u) fatal("invalid sprite table extent", nm);
        for (i = 0; i < bytes; i += 4) {
            unsigned n = g.core->busRead16(g.core, table + i) +
                         g.core->busRead8(g.core, table + i + 2u);
            if (n > derived) derived = n;
        }
        g.art_count = total ? g.core->busRead16(g.core, total) : derived;
        if (!g.art_count || g.art_count != derived ||
            symbol_extent(nm, g.art_frames) < g.art_count * 12u)
            fatal("invalid art frame count or extent", nm);
    }
    g.art_rows = optional_symbol(nm, "doomo_art_frame_rows");
    if (g.art_rows) {
        g.art_bounds = symbol(nm, "doomo_art_row_bounds");
        g.row_total = g.core->busRead16(g.core, symbol(nm, "doomo_art_row_total"));
    }
    return g;
}

static void reg_write(Game *g, const char *name, uint32_t value)
{
    if (!g->core->writeRegister(g->core, name, &value)) fatal("cannot write register", name);
}

/* Word reads may deliberately look around a masked edge. Byte reads used
 * by C gathers/edge helpers must remain within the source image itself. */
static uint32_t checked_load8(struct ARMCore *cpu, uint32_t address, int *cycles)
{
    Game *g = reading_game;
    if ((address >= g->read_begin - GUARD && address < g->read_begin) ||
        (address >= g->read_end && address < g->read_end + GUARD)) {
        /* MIR1 row metadata may immediately follow its source pixels.
         * Permit only the span kernels' metadata loads in that exact
         * interval. A source load through r1 at the same address is still
         * an overread and must fail. No address-only exemption is used. */
        if (g->read_arm && address >= g->read_metadata_begin && address < g->read_metadata_end) {
            uint32_t op = g->core->busRead32(g->core, g->read_pc);
            unsigned rn = (op >> 16) & 15u;
            if ((op & 0x0e500000u) == 0x04500000u &&
                ((rn == 2 && g->read_pc >= g->mapped_rows && g->read_pc < g->mapped_rows_end) ||
                 (rn == 11 && g->read_pc >= g->raw_rows && g->read_pc < g->raw_rows_end)))
                return g->load8(cpu, address, cycles);
        }
        if (!g->bad_read) g->bad_read = address;
    }
    return g->load8(cpu, address, cycles);
}

static int arm_call(Game *g, uint32_t address, int thumb,
                    uint32_t a, uint32_t b, uint32_t c, uint32_t d,
                    uint32_t e, uint32_t f, int watch)
{
    struct ARMCore *cpu = g->core->cpu;
    unsigned r, steps;
    uint64_t start;
    uint8_t guard[GUARD];
    memset(guard, 0xd7, sizeof guard);
    write_bytes(g, STACK_LOW, guard, sizeof guard, 0);
    write_bytes(g, STACK + 8u, guard, sizeof guard, 0);
    g->core->busWrite32(g->core, STACK, e);
    g->core->busWrite32(g->core, STACK + 4u, f);
    reg_write(g, "cpsr", 0xdfu | (thumb ? 0x20u : 0));
    reg_write(g, "sp", STACK);
    reg_write(g, "lr", RETURN_PC);
    cpu->gprs[0] = (int32_t)a; cpu->gprs[1] = (int32_t)b;
    cpu->gprs[2] = (int32_t)c; cpu->gprs[3] = (int32_t)d;
    for (r = 4; r <= 11; ++r) cpu->gprs[r] = (int32_t)(0x12340000u + r);
    cpu->halted = 0;
    reg_write(g, "pc", address);
    if (watch) {
        g->bad_read = 0;
        g->load8 = cpu->memory.load8;
        reading_game = g;
        cpu->memory.load8 = checked_load8;
    }
    start = mTimingGlobalTime(g->core->timing);
    for (steps = 0; steps < 2000000u; ++steps) {
        uint32_t pc = (uint32_t)cpu->gprs[15] - (cpu->executionMode == MODE_THUMB ? 2u : 4u);
        if (pc == RETURN_PC) break;
        if (watch) { g->read_pc = pc; g->read_arm = cpu->executionMode == MODE_ARM; }
        g->core->step(g->core);
    }
    if (watch) {
        cpu->memory.load8 = g->load8;
        reading_game = NULL;
        g->cycles += mTimingGlobalTime(g->core->timing) - start;
        ++guarded_reads;
    }
    if (steps == 2000000u || (uint32_t)cpu->gprs[13] != STACK ||
        !same_bytes(g, STACK_LOW, guard, sizeof guard) ||
        !same_bytes(g, STACK + 8u, guard, sizeof guard)) {
        fprintf(stderr, "%s: ARM return/stack guard failed at %08x\n", g->name, address);
        return 0;
    }
    for (r = 4; r <= 11; ++r) if ((uint32_t)cpu->gprs[r] != 0x12340000u + r) {
        fprintf(stderr, "%s: callee register r%u changed\n", g->name, r);
        return 0;
    }
    if (watch && g->bad_read) {
        if (watch == 1)  /* watch == 2 is the deliberate source-overread probe */
            fprintf(stderr, "%s: byte read outside source image at %08x (image %08x..%08x)\n",
                    g->name, g->bad_read, g->read_begin, g->read_end);
        return 0;
    }
    return 1;
}

static void load_overlay(Game *g, unsigned group)
{
    uint8_t before[GUARD], after[GUARD];
    unsigned i, old_group, old_loads, new_loads;
    struct ARMCore *cpu = g->core->cpu;
    uint32_t size = group < 6 ? g->overlay_size[group] : 0;
    if (!size || !g->overlay_lma[group] || (size & 3u) ||
        g->overlay_start + size > g->overlay_end)
        fatal("invalid overlay bounds in linked image", g->name);
    if (!arm_call(g, g->overlay_current, 1, 0, 0, 0, 0, 0, 0, 0))
        fatal("cannot read loaded overlay", g->name);
    old_group = (unsigned)cpu->gprs[0];
    if (!arm_call(g, g->overlay_loads, 1, 0, 0, 0, 0, 0, 0, 0))
        fatal("cannot read overlay generation", g->name);
    old_loads = (unsigned)cpu->gprs[0];
    read_bytes(g, g->overlay_start - GUARD, before, sizeof before);
    read_bytes(g, g->overlay_end, after, sizeof after);
    if (!arm_call(g, g->overlay_use, 1, group, 0, 0, 0, 0, 0, 0) ||
        !arm_call(g, g->overlay_current, 1, 0, 0, 0, 0, 0, 0, 0) ||
        (unsigned)cpu->gprs[0] != group)
        fatal("overlay entry did not select requested group", g->name);
    if (!arm_call(g, g->overlay_loads, 1, 0, 0, 0, 0, 0, 0, 0))
        fatal("cannot read overlay generation after load", g->name);
    new_loads = (unsigned)cpu->gprs[0];
    if (new_loads != old_loads + (old_group != group) ||
        !same_bytes(g, g->overlay_start - GUARD, before, sizeof before) ||
        !same_bytes(g, g->overlay_end, after, sizeof after))
        fatal("overlay generation or slot guard changed incorrectly", g->name);
    for (i = 0; i < size; i += 4)
        if (g->core->busRead32(g->core, g->overlay_start + i) !=
            g->core->busRead32(g->core, g->overlay_lma[group] + i))
            fatal("loaded overlay differs from its linked ROM bytes", g->name);
    if (group == 2) {
        /* The OBJ/canvas group reserves this tail for its existing cache. */
        if (!arm_call(g, g->overlay_tail, 1, g->bounds, 0, 0, 0, 0, 0, 0) ||
            (uint32_t)cpu->gprs[0] != g->overlay_start + size ||
            g->core->busRead32(g->core, g->bounds) != g->overlay_end - g->overlay_start - size ||
            g->core->busRead32(g->core, g->bounds) < 1712u)
            fatal("2D overlay lost its required scratch tail", g->name);
    }
    g->loaded_group = group;
    ++overlay_checks;
}

static void make_source(const Case *q, uint8_t *data)
{
    uint32_t state = q->seed;
    int x, y;
    for (y = 0; y < q->h; ++y) for (x = 0; x < q->w; ++x) {
        uint32_t r = random_word(&state);
        uint8_t v = (uint8_t)(1u + r % 255u);
        switch (q->pattern % 7u) {
        case 0: break;
        case 1: v = 0; break;
        case 2: if ((x + y) & 1) v = 0; break;
        case 3: if ((r & 7u) != 0) v = 0; break;
        case 4: if ((x / 4 + y) & 1) v = 0; break;
        case 5: if (x && x != q->w - 1) v = 0; break;
        default: if (!x || x == q->w - 1 || !(r & 3u)) v = 0; break;
        }
        data[y * q->w + x] = v;
    }
}

static void make_map(const Game *g, const Case *q, uint8_t *cm)
{
    unsigned i;
    memcpy(cm, g->colormap[q->light], 256);
    if (q->custom) for (i = 1; i < 256; ++i)
        cm[i] = i % 3u ? (uint8_t)(i * 29u + 17u) : 0;
}

static void row_bounds(const uint8_t *pixels, int w, int h, uint8_t *bounds)
{
    int y;
    for (y = 0; y < h; ++y) {
        int x, first = w, last = 0, opaque = 1;
        for (x = 0; x < w; ++x) if (pixels[y * w + x]) {
            if (first == w) first = x;
            last = x + 1;
        }
        if (!last) { bounds[y * 2] = bounds[y * 2 + 1] = 0; continue; }
        for (x = first; x < last; ++x)
            if (!pixels[y * w + x]) opaque = 0;
        bounds[y * 2] = (uint8_t)first;
        bounds[y * 2 + 1] = (uint8_t)(last | (opaque ? 0x80 : 0));
    }
}

static void validate_art_rows(Game *base, Game *next)
{
    uint8_t a[MAX_PIXELS], b[MAX_PIXELS], expected[MAX_HEIGHT * 2u];
    unsigned i, unsupported = 0;
    if (base->art_count != next->art_count) fatal("art frame counts differ", next->name);
    for (i = 0; i < next->art_count; ++i) {
        uint32_t ai = base->art_frames + i * 12u, bi = next->art_frames + i * 12u;
        unsigned w = next->core->busRead16(next->core, bi);
        unsigned h = next->core->busRead16(next->core, bi + 2u);
        unsigned offset = next->core->busRead16(next->core, next->art_rows + i * 2u), y;
        uint32_t ap = base->core->busRead32(base->core, ai + 4u);
        uint32_t bp = next->core->busRead32(next->core, bi + 4u);
        if (!w || !h || h > MAX_HEIGHT || w * h > MAX_PIXELS ||
            base->core->busRead16(base->core, ai) != w ||
            base->core->busRead16(base->core, ai + 2u) != h ||
            base->core->busRead32(base->core, ai + 8u) != next->core->busRead32(next->core, bi + 8u))
            fatal("art image dimensions/identity differ or exceed fixture capacity", next->name);
        read_bytes(base, ap, a, w * h);
        read_bytes(next, bp, b, w * h);
        if (memcmp(a, b, w * h)) fatal("art image pixels changed", next->name);
        if (offset == 0xffffu) { ++unsupported; continue; }
        if (w > 127u || offset + h > next->row_total)
            fatal("generated row offset is outside the table", next->name);
        row_bounds(b, (int)w, (int)h, expected);
        for (y = 0; y < h; ++y) {
            uint32_t p = next->art_bounds + (offset + y) * 2u;
            if (next->core->busRead8(next->core, p) != expected[y * 2u] ||
                next->core->busRead8(next->core, p + 1u) != expected[y * 2u + 1u]) {
                fprintf(stderr, "art frame %u row %u: generated bounds/opaque flag differ from pixels\n", i, y);
                fatal("generated row metadata is invalid", next->name);
            }
            ++checked_rows;
        }
    }
    printf("generated art: %u identical frames, %u verified rows, %u fallback frames\n",
           next->art_count, checked_rows, unsupported);
    fflush(stdout);
}

/* Deliberately scalar: integer division, source transparency, then the
 * three maps in their documented order. A nonzero source that maps to
 * index zero is still opaque. No pair masks or renderer lookup classes. */
static void oracle(const Game *g, const Case *q, const uint8_t *source,
                   const uint8_t *cm, uint8_t *frame)
{
    int x, y;
    int w=q->q8?(q->w*q->q8+128)/256:q->w*q->scale;
    int h=q->q8?(q->h*q->q8+128)/256:q->h*q->scale;
    if (w<1) w=1;
    if (h<1) h=1;
    for (y = q->vy; y < q->vy + q->vh; ++y) for (x = q->vx; x < q->vx + q->vw; ++x) {
        int sx, sy;
        uint8_t v, b;
        if (x < q->x || y < q->y || x >= q->x + w || y >= q->y + h)
            continue;
        sx = (x - q->x) * q->w / w;
        sy = (y - q->y) * q->h / h;
        if (q->flags & BB_FLIPX) sx = q->w - 1 - sx;
        v = source[sy * q->w + sx];
        if (!v || ((q->flags & BB_TRANSLUCENT) && ((x + y) & 1))) continue;
        v = cm[v];
        b = bayer[(y & 3) * 4 + (x & 3)];
        if (q->luts && q->uniform) {
            if (q->night) v = g->tintblend[5][q->night][v];
            if (q->tint_level) v = g->tintblend[q->tint][q->tint_level][v];
        } else {
            if (q->luts && b < q->night) v = g->tintmap[5][v];
            if (q->luts && b < q->tint_level) v = g->tintmap[q->tint][v];
        }
        frame[GUARD + y * W + x] = v;
    }
}

static int setup_frame(Game *g, const Case *q)
{
    unsigned i;
    struct mCore *c = g->core;
    for (i = 0; i < 72; i += 4) c->busWrite32(c, g->owf + i, 0);
    c->busWrite32(c, g->back, PAGE);
    c->busWrite32(c, g->nodraw, 0);
    c->busWrite32(c, g->owf, (uint32_t)q->vx);
    c->busWrite32(c, g->owf + 4, (uint32_t)q->vy);
    c->busWrite32(c, g->owf + 8, (uint32_t)q->vw);
    c->busWrite32(c, g->owf + 12, (uint32_t)q->vh);
    c->busWrite32(c, g->owf + 24, (uint32_t)q->light);
    if (q->uniform) {
        if (!g->blends) fatal("uniform lighting needs matching generated blend maps", g->name);
        c->busWrite32(c, g->owf + 28, q->night ? 16u : 0u);
        c->busWrite32(c, g->owf + 32, q->tint_level ? 16u : 0u);
        c->busWrite32(c, g->owf + 36, g->blends + (5u * 17u + (unsigned)q->night) * 256u);
        c->busWrite32(c, g->owf + 40, g->blends + ((unsigned)q->tint * 17u + (unsigned)q->tint_level) * 256u);
    } else {
        c->busWrite32(c, g->owf + 28, (uint32_t)q->night);
        c->busWrite32(c, g->owf + 32, (uint32_t)q->tint_level);
        c->busWrite32(c, g->owf + 36, g->night_map_override ? g->night_map_override : g->tints + 5u * 256u);
        c->busWrite32(c, g->owf + 40, g->tints + (uint32_t)q->tint * 256u);
    }
    for (i = 0; i < GUARD; ++i) {
        c->busWrite8(c, g->luts - GUARD + i, 0xb6);
        c->busWrite8(c, g->luts + LUT_BYTES + i, 0xb6);
    }
    if (q->luts && g->keep_luts) {
        uint8_t saved[LUT_BYTES];
        unsigned hit, good = 1;
        if (g->luts_store) read_bytes(g, g->luts_store, saved, sizeof saved);
        if (!arm_call(g, g->frame_luts_keep, 1, g->luts, g->luts_store, 0, 0, 0, 0, 0)) return 0;
        hit = c->busRead8(c, g->luts + 2095u) == 0;
        if (hit != g->expect_luts_reuse) {
            if (luts_reuse_failures < 8)
                fprintf(stderr, "%s: retained LUT transition %u reused %u, expected %u (night %d, tint %d/%d)\n",
                        g->name, q->id, hit, g->expect_luts_reuse, q->night, q->tint, q->tint_level);
            ++luts_reuse_failures;
        }
        if (hit) {
            ++luts_reuses;
            good = g->luts_store && same_bytes(g, g->luts, saved, 2080u) &&
                   c->busRead8(c, g->luts + 2081u) == saved[2081u];
        } else {
            ++luts_invalidations;
            if (c->busRead8(c, g->luts + 2081u) != 0) good = 0;
            for (i = 0; i < 8; ++i)
                if (c->busRead32(c, g->luts + 2048u + i * 4u)) good = 0;
        }
        if (c->busRead8(c, g->luts + 2092u) != (uint8_t)(q->uniform ? (q->night ? 16 : 0) : q->night) ||
            c->busRead8(c, g->luts + 2093u) != (uint8_t)(q->uniform ? (q->tint_level ? 16 : 0) : q->tint_level) ||
            c->busRead8(c, g->luts + 2094u) != 1u) good = 0;
        if (!good) fprintf(stderr, "%s: retained LUT keys/victim/metadata changed incorrectly\n", g->name);
        return (int)good;
    }
    return !q->luts || arm_call(g, g->frame_luts, 1, g->luts, 0, 0, 0, 0, 0, 0);
}

static int draw_layer(Game *g, const Case *q, const uint8_t *source, const uint8_t *cm)
{
    uint8_t guarded_source[SOURCE_BYTES], guarded_image[GUARD + 12u + GUARD];
    uint8_t guarded_mirror[SOURCE_BYTES];
    uint8_t guarded_bounds[GUARD + MAX_HEIGHT * 2u + GUARD];
    unsigned i, size = (unsigned)(q->w * q->h);
    unsigned allocation = size + 2u * GUARD + (q->art ? 0u : q->align);
    unsigned bound_bytes = (unsigned)q->h * 2u + 2u * GUARD;
    uint32_t src = (q->rom ? ROM_SOURCE : g->source) + GUARD + q->align;
    uint32_t img = g->image, src_guard = src - GUARD - q->align, bounds = g->bounds + q->odd_bounds;
    uint32_t mirror_src = 0, mirror_bounds = 0;
    uint32_t state = q->seed ^ 0x729cb531u;
    struct mCore *c = g->core;
    if (size > MAX_PIXELS || (unsigned)q->h > MAX_HEIGHT) fatal("image exceeds fixture scratch", q->group);
    if (q->art) {
        img = g->art_frames + (q->art - 1u) * 12u;
        src = c->busRead32(c, img + 4u);
        src_guard = src - GUARD;
        read_bytes(g, src_guard, guarded_source, allocation);
        read_bytes(g, img - GUARD, guarded_image, sizeof guarded_image);
    } else {
        for (i = 0; i < allocation; ++i)
            guarded_source[i] = (uint8_t)(1u + random_word(&state) % 255u);
        memcpy(guarded_source + GUARD + q->align, source, size);
        write_bytes(g, src_guard, guarded_source, allocation, (int)q->rom);
        memset(guarded_image, 0xa9, sizeof guarded_image);
        guarded_image[GUARD] = (uint8_t)q->w;
        guarded_image[GUARD + 1] = (uint8_t)(q->w >> 8);
        guarded_image[GUARD + 2] = (uint8_t)q->h;
        guarded_image[GUARD + 3] = (uint8_t)(q->h >> 8);
        for (i = 0; i < 4; ++i) {
            guarded_image[GUARD + 4 + i] = (uint8_t)(src >> (8 * i));
            guarded_image[GUARD + 8 + i] = 0;
        }
        write_bytes(g, img - GUARD, guarded_image, sizeof guarded_image, 0);
    }
    if (q->direct >= 2 && q->direct <= 3 && g->use_video_blit) {
        if (q->art) {
            unsigned offset = c->busRead16(c, g->art_rows + (q->art - 1u) * 2u);
            if (offset == 0xffffu) fatal("unsupported art passed to row helper", q->group);
            bounds = g->art_bounds + offset * 2u;
            read_bytes(g, bounds - GUARD, guarded_bounds, bound_bytes);
        } else {
            memset(guarded_bounds, 0x6b, bound_bytes);
            row_bounds(source, q->w, q->h, guarded_bounds + GUARD);
            write_bytes(g, bounds - GUARD, guarded_bounds, bound_bytes, 0);
        }
    }
    if (q->custom) write_bytes(g, g->custom_map, cm, 256, 0);
    g->read_begin = src;
    g->read_end = src + size;
    g->read_metadata_begin = g->read_metadata_end = 0;
    if (q->q8) {
        if (!g->fractional || !arm_call(g,g->fractional,1,img,(uint32_t)q->x,(uint32_t)q->y,
                                      (uint32_t)q->q8,(uint32_t)q->flags,
                                      q->custom ? g->custom_map : g->maps+(uint32_t)q->light*256u,1)) return 0;
    } else if (q->direct == 4 && g->use_video_blit) {
        if (!g->sprite_mirrored || !g->mirror_lookup || q->scale != 1 || q->flags != BB_FLIPX ||
            q->vx || q->vy || q->vw != W || q->vh != H)
            fatal("invalid mirrored-art dispatcher precondition", q->group);
        if (!arm_call(g, g->mirror_lookup, 1, img, g->bounds, 0, 0, 0, 0, 0)) return 0;
        mirror_src = (uint32_t)((struct ARMCore *)c->cpu)->gprs[0];
        if (mirror_src) {
            mirror_bounds = c->busRead32(c, g->bounds);
            g->read_begin = mirror_src; g->read_end = mirror_src + size;
            g->read_metadata_begin = mirror_bounds;
            g->read_metadata_end = mirror_bounds + (unsigned)q->h * 2u;
            read_bytes(g, mirror_src - GUARD, guarded_mirror, size + 2u * GUARD);
            read_bytes(g, mirror_bounds - GUARD, guarded_bounds, bound_bytes);
        }
        if (!arm_call(g, g->sprite_mirrored, 1, img, (uint32_t)q->x, (uint32_t)q->y,
                      q->custom ? g->custom_map : g->maps + (uint32_t)q->light * 256u,
                      0, 0, 1)) return 0;
    } else if (q->direct && g->use_video_blit) {
        /* The existing 2D blitter is equivalent only for this precise
         * overworld subset. It takes x/y/image in a different ABI order. */
        if (q->vx || q->vy || q->vw != W || q->vh != H || q->scale != 1 || q->flags)
            fatal("invalid row-blit geometry precondition", q->group);
        if (q->direct < 3 && (q->night || q->tint_level || q->custom || q->light != 15))
            fatal("invalid identity-blit palette precondition", q->group);
        if (q->direct == 3) {
            if (!g->sprite_spans_lit) fatal("missing mapped row-span helper", q->group);
            if (!arm_call(g, g->sprite_spans_lit, 0, img, (uint32_t)q->x, (uint32_t)q->y,
                          q->no_bounds ? 0 : bounds,
                          q->custom ? g->custom_map : g->maps + (uint32_t)q->light * 256u, 0, 1)) return 0;
            ++lit_span_calls;
        } else if (q->direct == 2) {
            if (!g->sprite_spans) fatal("missing row-span helper", q->group);
            if (!arm_call(g, g->sprite_spans, 0, img, (uint32_t)q->x, (uint32_t)q->y,
                          q->no_bounds ? 0 : bounds, 0, 0, 1)) return 0;
            ++span_calls;
        } else {
            if (!arm_call(g, g->video_blit, 0, (uint32_t)q->x, (uint32_t)q->y,
                          img, 1, 0, 0, 1)) return 0;
            ++direct_calls;
        }
    } else {
        if (g->sprite_group && g->loaded_group != g->sprite_group) load_overlay(g, g->sprite_group);
        if (!arm_call(g, g->sprite, 0, img, (uint32_t)q->x, (uint32_t)q->y,
                      (uint32_t)q->scale, (uint32_t)q->flags,
                      q->custom ? g->custom_map : g->maps + (uint32_t)q->light * 256u, 1)) return 0;
    }
    if (!same_bytes(g, src_guard, guarded_source, allocation) ||
        !same_bytes(g, img - GUARD, guarded_image, sizeof guarded_image)) {
        fprintf(stderr, "%s: source/image contents or guards changed\n", g->name);
        return 0;
    }
    if (mirror_src && (!same_bytes(g, mirror_src - GUARD, guarded_mirror, size + 2u * GUARD) ||
                       !same_bytes(g, mirror_bounds - GUARD, guarded_bounds, bound_bytes))) {
        fprintf(stderr, "%s: mirrored source/bounds contents or guards changed\n", g->name);
        return 0;
    }
    if (q->direct >= 2 && q->direct <= 3 && g->use_video_blit &&
        !same_bytes(g, bounds - GUARD, guarded_bounds, bound_bytes)) {
        fprintf(stderr, "%s: row bounds or guards changed\n", g->name);
        return 0;
    }
    for (i = 0; i < GUARD; ++i)
        if (c->busRead8(c, g->luts - GUARD + i) != 0xb6 ||
            c->busRead8(c, g->luts + LUT_BYTES + i) != 0xb6) {
            fprintf(stderr, "%s: composed-table guard changed\n", g->name);
            return 0;
        }
    return 1;
}

static void describe(const Case *q, unsigned layer)
{
    fprintf(stderr, "case %u %s layer %u: %dx%d at %d,%d scale %d flags %d, view %d,%d %dx%d, "
            "light %d night %d tint %d/%d luts %d, %s+%u pattern %u custom %u art %u odd-bounds %u\n",
            q->id, q->group, layer, q->w, q->h, q->x, q->y, q->scale, q->flags,
            q->vx, q->vy, q->vw, q->vh, q->light, q->night, q->tint, q->tint_level,
            q->luts, q->rom ? "ROM" : "EWRAM", q->align, q->pattern, q->custom, q->art, q->odd_bounds);
}

static void run_case(Game *base, Game *next, Case *qs, unsigned count)
{
    uint8_t expected[FRAME_BYTES], actual[2][FRAME_BYTES], source[MAX_PIXELS], cm[256];
    Game *games[2] = {base, next};
    uint32_t state = qs[0].seed;
    unsigned i, n, k;
    int good = 1;
    unsigned first = qs[0].q8 ? 1u : 0u;
    for (i = 0; i < FRAME_BYTES; ++i) expected[i] = (uint8_t)random_word(&state);
    for (n = first; n < 2; ++n) {
        Game *g = games[n];
        for (i = 0; i < FRAME_BYTES; i += 4) {
            uint32_t word = (uint32_t)expected[i] | ((uint32_t)expected[i + 1] << 8) |
                            ((uint32_t)expected[i + 2] << 16) | ((uint32_t)expected[i + 3] << 24);
            g->core->busWrite32(g->core, PAGE - GUARD + i, word);
        }
        if (!setup_frame(g, &qs[0])) good = 0;
    }
    for (k = 0; good && k < count; ++k) {
        if (qs[k].art) {
            uint32_t img = base->art_frames + (qs[k].art - 1u) * 12u;
            uint32_t pixels = base->core->busRead32(base->core, img + 4u);
            read_bytes(base, pixels, source, (unsigned)(qs[k].w * qs[k].h));
        } else make_source(&qs[k], source);
        make_map(base, &qs[k], cm);
        oracle(base, &qs[k], source, cm, expected);
        for (n = first; n < 2; ++n) if (!draw_layer(games[n], &qs[k], source, cm)) {
            describe(&qs[k], k);
            good = 0;
        }
        ++layers;
    }
    if (good) for (n = first; n < 2; ++n) {
        Game *g = games[n];
        for (i = 0; i < FRAME_BYTES; i += 4) {
            uint32_t word = g->core->busRead32(g->core, PAGE - GUARD + i);
            actual[n][i] = (uint8_t)word; actual[n][i + 1] = (uint8_t)(word >> 8);
            actual[n][i + 2] = (uint8_t)(word >> 16); actual[n][i + 3] = (uint8_t)(word >> 24);
        }
        for (i = 0; i < FRAME_BYTES; ++i) if (actual[n][i] != expected[i]) {
            if (i < GUARD || i >= GUARD + PAGE_BYTES)
                fprintf(stderr, "%s: framebuffer guard changed at byte %u: %u != %u\n",
                        g->name, i, actual[n][i], expected[i]);
            else fprintf(stderr, "%s: pixel %u,%u: %u != oracle %u\n", g->name,
                         (i - GUARD) % W, (i - GUARD) / W, actual[n][i], expected[i]);
            describe(&qs[0], 0);
            good = 0;
            break;
        }
    }
    if (good && !first && memcmp(actual[0], actual[1], FRAME_BYTES)) {
        fprintf(stderr, "baseline/candidate differ despite oracle checks\n");
        good = 0;
    }
    if (next->keep_luts && next->luts_store) {
        uint8_t guard[GUARD];
        memset(guard, 0x63, sizeof guard);
        if (next->frame_luts_end) {
            if (!arm_call(next, next->frame_luts_end, 1, next->luts, next->luts_store, 0, 0, 0, 0, 0))
                good = 0;
        } else {
            /* Seed the next frame's backing copy exactly as the inlined
             * writer does. The cache reader/composer and every pixel
             * comparison above execute the cartridge's ARM/Thumb code. */
            if (next->core->busRead8(next->core, next->luts + 2095u))
                for (i = 0; i < LUT_BYTES; i += 4)
                    next->core->busWrite32(next->core, next->luts_store + i,
                                          next->core->busRead32(next->core, next->luts + i));
            next->core->busWrite8(next->core, next->luts + 2095u, 0);
        }
        if (!same_bytes(next, next->luts_store - GUARD, guard, sizeof guard) ||
            !same_bytes(next, next->luts_store + LUT_BYTES, guard, sizeof guard)) {
            fprintf(stderr, "retained LUT backing-store guard or ARM return failed\n");
            good = 0;
        }
    }
    ++cases;
    if (qs[0].art) ++art_cases;
    if (!good && ++failures >= 8) fatal("stopped after eight failing cases", qs[0].group);
    if (!(cases & 511u)) { printf("sprite pixel oracle: %u cases, %u failures\n", cases, failures); fflush(stdout); }
}

static Case standard_case(unsigned serial, const char *group)
{
    Case q = {0};
    q.id = serial; q.group = group;
    q.seed = 0x5a09e667u + serial * 0x9e3779b9u;
    q.w = 17; q.h = 9; q.scale = 1;
    q.vw = W; q.vh = H; q.x = 29; q.y = 25;
    q.light = (int)(serial % 16u);
    q.night = (int)((serial / 7u) % 17u);
    q.tint = (int)((serial / 3u) % 6u);
    q.tint_level = (int)((serial / 11u) % 16u);
    q.luts = serial % 5u != 0;
    if (!q.luts) q.night = q.tint_level = 0;
    q.pattern = (serial / 5u) % 7u;
    q.align = serial & 3u;
    q.rom = (serial / 4u) & 1u;
    q.custom = serial % 13u == 0;
    return q;
}

static unsigned lut_classes(int night, int tint)
{
    unsigned mask = 0, i;
    for (i = 0; i < 16; ++i)
        mask |= 1u << ((bayer[i] < night) | ((bayer[i] < tint) << 1));
    return mask;
}

/* Retained tables versus fresh cartridge tables and the scalar full-page
 * oracle. Density changes must reuse table contents exactly when the
 * active class set and palette pointers match. These are cache checks;
 * their isolated instruction timing is not a gameplay FPS measurement. */
static void check_luts_keep(Game *base, Game *next, unsigned *serial)
{
    static const int topology[][2] = {
        {0,0}, {16,0}, {0,16}, {16,16}, {8,0}, {0,8},
        {8,8}, {4,8}, {8,4}, {16,8}, {8,16}
    };
    uint8_t backing[LUT_BYTES + 2u * GUARD], original_night[256], alternate_night[256];
    unsigned a, b, pass, previous = 0, previous_tint = 0, valid = 0, map_version = 0;
    next->keep_luts = 1;
    next->luts_store = next->source + 4096u;
    memset(backing, 0x63, sizeof backing);
    memset(backing + GUARD, 0, LUT_BYTES);
    write_bytes(next, next->luts_store - GUARD, backing, sizeof backing, 0);
    memcpy(original_night, base->tintmap[5], sizeof original_night);
    for (a = 0; a < 256; ++a) alternate_night[a] = (uint8_t)((a * 37u + 11u) & 255u);
    write_bytes(base, base->source + 8192u, alternate_night, sizeof alternate_night, 0);
    write_bytes(next, next->source + 8192u, alternate_night, sizeof alternate_night, 0);
    for (pass = 0; pass < 4; ++pass) {
        unsigned count = pass == 0 ? 17u * 17u : pass == 1 ? 121u * 2u : 24u;
        for (a = 0; a < count; ++a) {
            Case q[4];
            unsigned cls, tint = 1u, version = 0u;
            int night, density;
            if (pass == 0) {
                night = (int)(a / 17u);
                density = (int)((night & 1) ? 16u - a % 17u : a % 17u);
            } else if (pass == 1) {
                unsigned t = a & 1u ? (a / 2u) % 11u : a / 22u;
                night = topology[t][0]; density = topology[t][1];
            } else {
                night = 2 + (int)(a % 5u); density = 9 + (int)(a % 5u);
                tint = pass == 2 ? (a / 3u) % 6u : 1u;
                version = pass == 3 && (a / 3u) % 2u;
            }
            /* A cold backing store and an absent store must never look
             * like a hit, including after an otherwise reusable frame. */
            if (a % 47u == 0u) {
                next->core->busWrite8(next->core, next->source + 4096u + 2094u, 0);
                valid = 0;
            }
            next->luts_store = a % 53u == 0u ? 0u : next->source + 4096u;
            base->night_map_override = version ? base->source + 8192u : 0u;
            next->night_map_override = version ? next->source + 8192u : 0u;
            memcpy(base->tintmap[5], version ? alternate_night : original_night, 256);
            memcpy(next->tintmap[5], version ? alternate_night : original_night, 256);
            cls = lut_classes(night, density);
            next->expect_luts_reuse = next->luts_store && valid && cls == previous &&
                                      tint == previous_tint && version == map_version;
            for (b = 0; b < 4; ++b) {
                q[b] = standard_case((*serial), "retained colour-table transition");
                q[b].w = 17; q[b].h = 13; q[b].x = 23 + (int)b * 9 + (int)(a & 3u);
                q[b].y = 19 + (int)b * 5 + (int)((a >> 2) & 3u);
                q[b].flags = b & 1u ? BB_FLIPX : 0;
                q[b].light = (int)(b * 4u + 2u);
                q[b].night = night; q[b].tint = (int)tint; q[b].tint_level = density;
                q[b].luts = 1; q[b].custom = 0; q[b].rom = b & 1u;
                q[b].pattern = (a + b) % 7u;
            }
            ++*serial;
            run_case(base, next, q, 4);
            ++luts_transitions;
            if (next->luts_store) {
                valid = 1; previous = cls; previous_tint = tint; map_version = version;
            }
        }
    }
    memcpy(base->tintmap[5], original_night, 256);
    memcpy(next->tintmap[5], original_night, 256);
    base->night_map_override = next->night_map_override = 0;
    next->keep_luts = next->luts_store = 0;
    printf("retained colour tables: %u transitions, %u reuses, %u invalidations, %u reuse failures\n",
           luts_transitions, luts_reuses, luts_invalidations, luts_reuse_failures);
}

static void place(Case *q, unsigned p)
{
    static const int views[4][4] = {
        {0, 0, 240, 160}, {1, 3, 237, 153}, {10, 8, 220, 140}, {11, 7, 181, 121}
    };
    const int *v = views[q->direct ? 0 : (q->id / 3u) & 3u];
    q->vx = v[0]; q->vy = v[1]; q->vw = v[2]; q->vh = v[3];
    q->x = q->vx + 24; q->y = q->vy + 20;
    switch (p & 15u) {
    case 0: break;
    case 1: ++q->x; ++q->y; break;
    case 2: q->x = q->vx - 1; break;
    case 3: q->x = q->vx - q->w * q->scale + 1; break;
    case 4: q->x = q->vx + q->vw - 1; break;
    case 5: q->x = q->vx + q->vw - q->w * q->scale + 1; break;
    case 6: ++q->x; q->y = q->vy - 1; break;
    case 7: q->y = q->vy + q->vh - 1; break;
    case 8: q->y = q->vy - q->h * q->scale + 1; break;
    case 9: q->x = q->vx + q->vw - 1; q->y = q->vy + q->vh - 1; break;
    case 10: q->x = q->vx - q->w * q->scale; break;
    case 11: q->x = q->vx + q->vw; break;
    case 12: q->y = q->vy - q->h * q->scale; break;
    case 13: q->y = q->vy + q->vh; break;
    case 14: q->x = q->vx - 3; q->y = q->vy - 2; break;
    case 15: q->x = q->vx + q->vw - q->w * q->scale - 1; q->y = q->vy + q->vh - q->h * q->scale + 1; break;
    }
}

/* A uniform lighting state uses the same guarded generic raster, with
 * complete coverage and a strength-specific map. Test every map strength,
 * reversed/translucent sprites, and changing map identities in the retained
 * LUT cache; removing that invalidation must not leave a stale night colour. */
static void check_uniform_lighting(Game *base, Game *next, unsigned *serial)
{
    unsigned night, tint, strength, checks = 0, a, previous_n = 99, previous_t = 99, previous_s = 99;
    uint8_t backing[LUT_BYTES + 2u * GUARD];
    if (!next->blends) return;
    if (!base->blends || memcmp(base->tintblend, next->tintblend, sizeof base->tintblend))
        fatal("uniform maps differ; compare matching lighting inputs", next->name);
    for (night = 0; night <= 16; ++night) for (tint = 0; tint < 6; ++tint)
        for (strength = 0; strength <= 16; ++strength) {
            Case q = standard_case((*serial)++, "uniform lighting strengths and coverage");
            q.uniform = 1; q.night = (int)night; q.tint = (int)tint; q.tint_level = (int)strength;
            q.luts = 1; q.custom = strength % 5u == 0;
            q.flags = (night & 1u ? BB_FLIPX : 0) | (strength & 1u ? BB_TRANSLUCENT : 0);
            q.scale = 1 + (int)((night + strength) % 4u);
            place(&q, (night + strength) & 15u);
            run_case(base, next, &q, 1);
            ++checks;
        }
    memset(backing, 0x63, sizeof backing);
    memset(backing + GUARD, 0, LUT_BYTES);
    next->keep_luts = 1; next->luts_store = next->source + 4096u;
    write_bytes(next, next->luts_store - GUARD, backing, sizeof backing, 0);
    for (a = 0; a < 256; ++a) {
        Case q = standard_case((*serial)++, "uniform lighting retained map identity");
        night = (a / 4u) % 17u; tint = (a / 8u) % 6u; strength = (a / 2u) % 17u;
        q.uniform = 1; q.night = (int)night; q.tint = (int)tint; q.tint_level = (int)strength;
        q.w = 17; q.h = 13; q.luts = 1; q.custom = 0;
        q.flags = a & 1u ? BB_FLIPX : 0;
        next->expect_luts_reuse = night == previous_n && tint == previous_t && strength == previous_s;
        run_case(base, next, &q, 1);
        previous_n = night; previous_t = tint; previous_s = strength;
        ++luts_transitions; ++checks;
    }
    next->keep_luts = next->luts_store = 0;
    printf("uniform lighting: %u full-frame scalar/ARM cases, including 256 retained-map transitions\n", checks);
}

/* Every baked state/frame/phase must actually take the ROM lookup and
 * produce the same guarded framebuffer as the old renderer and independent
 * scalar mapper. Coverage comes from the blob, not from a handpicked list. */
static void check_prelit(Game *base, Game *next, const char *nm, unsigned *serial)
{
    uint32_t blob = optional_symbol(nm, "gba_sprite_shades");
    uint32_t end, lookup, size, keys, key, frame, magic;
    unsigned checks = 0, states = 0, frame_states = 0;
    if (!blob) return;
    end = symbol(nm, "gba_sprite_shades_end");
    lookup = symbol(nm, "gba_sprite_shades_pixels");
    size = next->core->busRead32(next->core, blob + 4);
    keys = next->core->busRead32(next->core, blob + 12);
    magic = next->core->busRead32(next->core, blob);
    if (end <= blob || size != end - blob || size > 16u * 1024u * 1024u ||
        (magic != 0x32444853u && magic != 0x33444853u) ||
        next->core->busRead32(next->core, blob + 8) != next->art_count || keys != 16u * 9u * 6u * 9u)
        fatal("invalid linked prelit blob header", next->name);
    load_overlay(next, next->span_group);
    for (key = 0; key < keys; ++key) {
        uint32_t entries = next->core->busRead32(next->core, blob + 16u + key * 4u);
        unsigned v = key, tl, tint, night, light;
        if (!entries) continue;
        if ((entries & 3u) || entries > size || next->art_count * 4u > size - entries)
            fatal("invalid prelit state offset", next->name);
        ++states;
        tl = v % 9u; v /= 9u; tint = v % 6u; v /= 6u;
        night = (v % 9u) * 2u; light = v / 9u;
        for (frame = 0; frame < next->art_count; ++frame) {
            uint32_t phases = next->core->busRead32(next->core, blob + entries + frame * 4u);
            unsigned phase;
            if (!phases) continue;
            if ((phases & 3u) || phases > size || 64u > size - phases)
                fatal("invalid prelit phase offset", next->name);
            ++frame_states;
            for (phase = 0; phase < 16; ++phase) {
                uint32_t image = next->art_frames + frame * 12u;
                uint32_t pixels = next->core->busRead32(next->core, blob + phases + phase * 4u);
                Case q = standard_case((*serial)++, "baked prop state and phase");
                q.art = frame + 1; q.direct = 3; q.custom = 0; q.rom = 1;
                q.light = (int)light; q.night = (int)night; q.tint = (int)tint;
                q.tint_level = (int)tl; q.luts = 1;
                q.uniform = magic == 0x33444853u;
                q.w = next->core->busRead16(next->core, image);
                q.h = next->core->busRead16(next->core, image + 2);
                /* Include negative origins and both far edges while keeping
                 * the origin's requested screen-space Bayer phase exact. */
                q.x = 28 + (int)(phase & 3u); q.y = 24 + (int)(phase >> 2);
                if (phase % 4 == 1) q.x = -4 + (int)(phase & 3u);
                if (phase % 4 == 2) q.x = 236 + (int)(phase & 3u);
                if (phase / 4 == 1) q.y = -4 + (int)(phase >> 2);
                if (phase / 4 == 2) q.y = 156 + (int)(phase >> 2);
                q.align = next->core->busRead32(next->core, image + 4) & 3u;
                if (!pixels || (pixels & 3u) || pixels > size ||
                    (((unsigned)q.w + (phase & 3u) + 3u) & ~3u) * (unsigned)q.h > size - pixels)
                    fatal("invalid prelit pixel offset", next->name);
                if (!setup_frame(next, &q) ||
                    !arm_call(next, lookup, 1, image, next->maps + light * 256u,
                              (uint32_t)q.x, (uint32_t)q.y, 0, 0, 0) ||
                    (uint32_t)((struct ARMCore *)next->core->cpu)->gprs[0] != blob + pixels + (phase & 3u))
                    fatal("baked state did not return its exact phase pixels", next->name);
                run_case(base, next, &q, 1);
                ++checks;
            }
        }
    }
    if (!states || !frame_states || !checks) fatal("prelit coverage is empty", next->name);
    printf("prelit props: %u real ARM lookup/draw cases across %u states and %u frame states, all phases and clipped edges\n",
           checks, states, frame_states);
}

/* Exercise the actual two ARM byte-load instructions at one address
 * shared by source-guard space and legitimate row metadata. Temporarily
 * return after that instruction, then restore the loaded code. The r2
 * metadata load must pass; the r1 source load must report an overread. */
static int check_mirror_read_guard(Game *g)
{
    struct mCore *c = g->core;
    uint32_t probe = g->read_metadata_begin, pc, source_pc = 0, metadata_pc = 0;
    unsigned path;
    /* Retain the ranges installed by the real draw_layer call. Watching
     * the original source instead of the resolved mirror would prevent
     * this overlap probe from running and fail the coverage check below. */
    if (!probe || probe < g->read_end || probe >= g->read_end + GUARD) return 0;
    for (pc = g->mapped_rows; pc + 8u <= g->mapped_rows_end; pc += 4u) {
        uint32_t op = c->busRead32(c, pc);
        unsigned rn = (op >> 16) & 15u, rd = (op >> 12) & 15u;
        if ((op & 0x0e500000u) != 0x04500000u || (rd >= 4u && rd <= 11u)) continue;
        if (rn == 1u && !source_pc) source_pc = pc;
        if (rn == 2u && !metadata_pc) metadata_pc = pc;
    }
    if (!source_pc || !metadata_pc) fatal("cannot exercise mirror source/metadata guard overlap", g->name);
    for (path = 0; path < 2; ++path) {
        uint32_t entry = path ? source_pc : metadata_pc;
        uint32_t saved = c->busRead32(c, entry + 4u);
        int ok;
        c->busWrite32(c, entry + 4u, 0xe12fff1eu); /* bx lr after the real byte load */
        ok = arm_call(g, entry, 0, 0, path ? probe : 0, path ? 0 : probe, 0, 0, 0, 2);
        c->busWrite32(c, entry + 4u, saved);
        if ((!path && (!ok || g->bad_read)) || (path && (ok || g->bad_read != probe)))
            fatal("mirror source guard failed its actual-ARM overlap probe", g->name);
    }
    g->read_metadata_begin = g->read_metadata_end = 0;
    printf("mirror source guard: real metadata load accepted, real source overread into the same bytes rejected\n");
    return 1;
}

/* A mirror bank must reverse the original source, not an already tinted
 * image: lighting still belongs to screen coordinates. Compare the actual
 * ROM dispatcher against the original flipped renderer and scalar pixels.
 * Corrupt optional-footer fields must take that original fallback safely. */
static void check_mirrored_art(Game *base, Game *next, const char *nm, unsigned *serial)
{
    static const int light[][6] = {
        {14, 0, 1, 2, 0, 0}, {12, 0, 1, 3, 0, 0}, {9, 4, 4, 7, 0, 0},
        {15, 0, 0, 0, 0, 0}, {7, 11, 3, 5, 1, 0},
        {14, 0, 1, 2, 0, 1}, {9, 8, 4, 4, 0, 1}, {7, 11, 3, 5, 1, 1}
    };
    uint32_t blob = symbol(nm, "gba_sprite_shades"), end = symbol(nm, "gba_sprite_shades_end");
    uint32_t lookup = optional_symbol(nm, "gba_sprite_mirror_pixels"), footer = end - 16u;
    uint32_t table, image, pixels, bounds, out = next->image + 16u;
    uint8_t source[MAX_PIXELS], mirror[MAX_PIXELS], expected_bounds[MAX_HEIGHT * 2u];
    unsigned frame, state, phase, x, y, checks = 0, supported = 0, invalid = 0, guard_probe = 0;
    struct mCore *c = next->core;
    if (!lookup || !next->sprite_mirrored || c->busRead32(c, footer) != 0x3152494du) {
        fprintf(stderr, "mirrored art: exact canonical mirror bank/dispatcher is unavailable\n");
        ++failures;
        return;
    }
    table = c->busRead32(c, footer + 8u);
    if ((c->busRead32(c, blob) != 0x32444853u && c->busRead32(c, blob) != 0x33444853u) ||
        c->busRead32(c, blob + 4u) != end - blob ||
        c->busRead32(c, footer + 4u) != next->art_count || c->busRead32(c, footer + 12u) ||
        !table || (table & 3u) || table > footer - blob ||
        next->art_count * 8u > footer - blob - table)
        fatal("invalid linked mirror footer", next->name);
    load_overlay(next, next->span_group);
    for (frame = 0; frame < next->art_count; ++frame) {
        unsigned w, h;
        image = next->art_frames + frame * 12u;
        w = c->busRead16(c, image); h = c->busRead16(c, image + 2u);
        if (!w || !h || w * h > MAX_PIXELS || h > MAX_HEIGHT)
            fatal("mirror art exceeds fixture bounds", next->name);
        pixels = c->busRead32(c, blob + table + frame * 8u);
        bounds = c->busRead32(c, blob + table + frame * 8u + 4u);
        if (w > 127u) {
            if (pixels || bounds) fatal("wide image needs generic mirror fallback", next->name);
            continue;
        }
        if (!pixels || (pixels & 3u) || pixels > table || w * h > table - pixels ||
            !bounds || (bounds & 3u) || bounds > table || h * 2u > table - bounds)
            fatal("mirror payload lies outside linked bank", next->name);
        read_bytes(next, c->busRead32(c, image + 4u), source, w * h);
        for (y = 0; y < h; ++y) for (x = 0; x < w; ++x)
            mirror[y * w + x] = source[y * w + w - 1u - x];
        row_bounds(mirror, (int)w, (int)h, expected_bounds);
        if (!same_bytes(next, blob + pixels, mirror, w * h) ||
            !same_bytes(next, blob + bounds, expected_bounds, h * 2u))
            fatal("mirror source or bounds differ from reversed original pixels", next->name);
        c->busWrite32(c, out, 0xdeadbeefu);
        if (!arm_call(next, lookup, 1, image, out, 0, 0, 0, 0, 0) ||
            (uint32_t)((struct ARMCore *)c->cpu)->gprs[0] != blob + pixels ||
            c->busRead32(c, out) != blob + bounds)
            fatal("canonical mirror lookup returned the wrong source or rows", next->name);
        ++supported;
        for (state = 0; state < sizeof light / sizeof light[0]; ++state)
            for (phase = 0; phase < 16; ++phase) {
                if (light[state][5] && (!base->blends || !next->blends)) continue;
                Case q = standard_case((*serial)++, "mirrored canonical art");
                q.art = frame + 1u; q.direct = 4; q.flags = BB_FLIPX;
                q.w = (int)w; q.h = (int)h; q.rom = 1;
                q.light = light[state][0]; q.night = light[state][1];
                q.tint = light[state][2]; q.tint_level = light[state][3];
                q.custom = (unsigned)light[state][4]; q.luts = 1;
                q.uniform = (unsigned)light[state][5];
                q.x = 28 + (int)(phase & 3u); q.y = 24 + (int)(phase >> 2);
                if (phase % 4u == 1u) q.x = -4 + (int)(phase & 3u);
                if (phase % 4u == 2u) q.x = 236 + (int)(phase & 3u);
                if (phase / 4u == 1u) q.y = -4 + (int)(phase >> 2);
                if (phase / 4u == 2u) q.y = 156 + (int)(phase >> 2);
                run_case(base, next, &q, 1);
                if (!guard_probe && bounds >= pixels + w * h && bounds < pixels + w * h + GUARD) {
                    guard_probe = (unsigned)check_mirror_read_guard(next);
                    if (!guard_probe) fatal("mirror dispatcher watched the wrong source payload", next->name);
                }
                ++checks;
            }
    }
    if (!guard_probe) fatal("mirror drawing did not exercise its actual source read guard", next->name);
    /* Each mutation runs both the real lookup and full drawing fallback.
     * Offset overflow, missing extension and invalid header are all bounded
     * before a source pointer can reach the row kernel. */
    {
        uint32_t addresses[] = {footer, footer + 4u, footer + 8u, footer + 8u,
            footer + 8u, footer + 12u, blob, blob + 4u, blob + table, blob + table,
            blob + table, blob + table + 4u, blob + table + 4u, blob + table + 4u};
        uint32_t values[] = {0, 0, 0, table + 1u, UINT32_MAX - 3u, 1,
            0, end - blob + 4u, 0, table - 4u, UINT32_MAX - 3u, 0, table + 1u, table - 4u};
        Case q = standard_case((*serial)++, "malformed mirror footer fallback");
        q.art = 1; q.direct = 4; q.flags = BB_FLIPX; q.custom = 1; q.luts = 1;
        q.w = c->busRead16(c, next->art_frames); q.h = c->busRead16(c, next->art_frames + 2u);
        q.x = -3; q.y = -2;
        for (x = 0; x < sizeof addresses / sizeof addresses[0]; ++x) {
            uint32_t saved = c->busRead32(c, addresses[x]);
            c->rawWrite32(c, addresses[x], -1, values[x]);
            c->busWrite32(c, out, 0xdeadbeefu);
            if (!arm_call(next, lookup, 1, next->art_frames, out, 0, 0, 0, 0, 0) ||
                (uint32_t)((struct ARMCore *)c->cpu)->gprs[0] || c->busRead32(c, out))
                fatal("malformed mirror bank did not reject safely", next->name);
            run_case(base, next, &q, 1);
            c->rawWrite32(c, addresses[x], -1, saved);
            ++invalid;
        }
        /* A mutable/noncanonical image with a canonical-looking UID cannot
         * use baked pixels. Null inputs must also leave the row pointer null. */
        read_bytes(next, next->art_frames, source, 12);
        write_bytes(next, next->image, source, 12, 0);
        for (x = 0; x < 2; ++x) {
            c->busWrite32(c, out, 0xdeadbeefu);
            if (!arm_call(next, lookup, 1, x ? 0 : next->image, out, 0, 0, 0, 0, 0) ||
                (uint32_t)((struct ARMCore *)c->cpu)->gprs[0] || c->busRead32(c, out))
                fatal("noncanonical or null mirror image was accepted", next->name);
            ++invalid;
        }
        q.art = 0; q.group = "mutable mirrored image fallback";
        run_case(base, next, &q, 1);
    }
    printf("mirrored art: %u canonical sources and row tables, %u ARM/scalar frame cases, %u invalid-bank/input rejections\n",
           supported, checks, invalid);
}

/* Compare the actual cartridge finishing pass with the prior ROM. The
 * fixture supplies synthetic boundary masks and complete colour/id canvases,
 * including every part flag and empty/effect/outline ids. No host rewrite of
 * the contour or outline algorithm is used as its own expected result.
 * Every overlay is selected before the public ROM entry: only OW may take
 * the fast path, and no call may change the currently loaded group. */
static void check_portrait_finish(Game *base, Game *next, const char *bnm, const char *nnm)
{
    enum { CANVAS = 4480, IDS = 3840, MARKS = 480 };
    static const unsigned widths[] = {8, 16, 24, 32, 48};
    static const unsigned heights[] = {1, 2, 16, 40, 80};
    Game *g[2] = {base, next};
    const char *nm[2] = {bnm, nnm};
    uint32_t cv[2], mark[2], luma[2], finish[2];
    uint8_t canvas[CANVAS], pixels[IDS + 2 * GUARD], masks[MARKS], lum[256];
    uint8_t got[2][IDS + 2 * GUARD], ids[2][IDS];
    uint32_t state = 0x47626131u;
    unsigned group, q, j, i, checks = 0;
    if (!optional_symbol(nnm, "finish_marked_ow")) return;
    /* A self-comparison still uses the unaccelerated ROM fallback in
     * the baseline instance, independently of the boot scene's group. */
    if (optional_symbol(bnm, "finish_marked_ow")) load_overlay(base, 4);
    for (j = 0; j < 2; ++j) {
        cv[j] = symbol(nm[j], "pcv");
        mark[j] = symbol(nm[j], "pmark");
        luma[j] = symbol(nm[j], "lumat");
        finish[j] = symbol(nm[j], "pc_finish_rows");
    }
    for (group = 1; group < 6; ++group) {
        unsigned loads;
        load_overlay(next, group);
        if (!arm_call(next, next->overlay_loads, 1, 0, 0, 0, 0, 0, 0, 0))
            fatal("portrait overlay generation read failed", next->name);
        loads = (unsigned)((struct ARMCore *)next->core->cpu)->gprs[0];
        for (q = 0; q < 125; ++q) {
            unsigned w = widths[q % 5], h = heights[(q / 5) % 5];
            int y0 = q % 5 == 0 ? -2 : (int)(q % h);
            int y1 = q % 3 == 0 ? (int)h + 2 : y0 + 1 + (int)(q % h);
            memset(canvas, 0, sizeof canvas);
            for (i = 0; i < IDS; ++i) {
                unsigned r = random_word(&state);
                canvas[i] = r % 7 == 0 ? 0 : r % 7 == 1 ? 254 : r % 7 == 2 ? 255 : 1 + r % 253;
            }
            for (i = 0; i < sizeof pixels; ++i) {
                unsigned r = random_word(&state);
                pixels[i] = i < GUARD || i >= GUARD + w * h ? 0xa7 : r % 3 == 0 ? 0 : 1 + r % 255;
            }
            for (i = 0; i < MARKS; ++i) masks[i] = q % 5 == 0 ? 0 : q % 5 == 1 ? 255 : random_word(&state);
            for (i = 0; i < 256; ++i) {
                canvas[3866 + i] = random_word(&state);
                canvas[4122 + i] = i & 31;
                lum[i] = random_word(&state);
            }
            for (j = 0; j < 2; ++j) {
                write_bytes(g[j], cv[j], canvas, sizeof canvas, 0);
                g[j]->core->busWrite32(g[j]->core, cv[j] + 3840, g[j]->source);
                g[j]->core->busWrite32(g[j]->core, cv[j] + 3844, cv[j]);
                g[j]->core->busWrite32(g[j]->core, cv[j] + 3848, w);
                g[j]->core->busWrite32(g[j]->core, cv[j] + 3852, h);
                write_bytes(g[j], g[j]->source - GUARD, pixels, sizeof pixels, 0);
                write_bytes(g[j], mark[j], masks, sizeof masks, 0);
                write_bytes(g[j], luma[j], lum, sizeof lum, 0);
                if (!arm_call(g[j], finish[j], 1, (uint32_t)y0, (uint32_t)y1, 0, 0, 0, 0, 0))
                    fatal("portrait finishing call failed", g[j]->name);
                read_bytes(g[j], g[j]->source - GUARD, got[j], sizeof got[j]);
                read_bytes(g[j], cv[j], ids[j], sizeof ids[j]);
                if (memcmp(got[j], pixels, GUARD) ||
                    memcmp(got[j] + GUARD + w * h, pixels + GUARD + w * h, IDS + GUARD - w * h) ||
                    !same_bytes(g[j], mark[j], masks, sizeof masks) ||
                    !same_bytes(g[j], cv[j] + 3866, canvas + 3866, 512))
                    fatal("portrait finishing source or canvas guard changed", g[j]->name);
            }
            if (memcmp(got[0], got[1], sizeof got[0]) || memcmp(ids[0], ids[1], sizeof ids[0]))
                fatal("portrait finishing differs from baseline ROM", next->name);
            ++checks;
        }
        if (!arm_call(next, next->overlay_current, 1, 0, 0, 0, 0, 0, 0, 0) ||
            (unsigned)((struct ARMCore *)next->core->cpu)->gprs[0] != group ||
            !arm_call(next, next->overlay_loads, 1, 0, 0, 0, 0, 0, 0, 0) ||
            (unsigned)((struct ARMCore *)next->core->cpu)->gprs[0] != loads)
            fatal("portrait finishing replaced a live overlay", next->name);
    }
    printf("portrait finishing: %u prior-ROM pixel/id comparisons, all 5 overlay groups, guarded canvases and unchanged groups\n", checks);
}

int main(int argc, char **argv)
{
    static struct mLogger logger = { .log = quiet_log };
    static const int widths[] = {1, 2, 3, 4, 5, 7, 8, 15, 16, 17, 31, 32, 33, 63, 64, 65};
    static const int heights[] = {1, 2, 3, 7, 9, 24, 31, 48};
    static const int span_widths[] = {1, 2, 3, 4, 5, 7, 8, 15, 16, 17, 31, 32, 33, 63, 64, 65, 85, 86, 87, 126, 127, 128, 129};
    static const int span_heights[] = {1, 2, 3, 7, 9, 24, 31, 91};
    static const int shapes[][2] = {{1,1}, {2,2}, {3,5}, {7,9}, {16,24}, {17,25}, {31,33}, {48,48}, {63,31}, {65,63}};
    Game base, next;
    unsigned w, flip, align, p, s, flags, level, tint, phase, path, serial = 0;
    if (argc != 5 && (argc != 6 || (strcmp(argv[5], "--luts-only") && strcmp(argv[5], "--mirrors-only")))) {
        fprintf(stderr, "usage: test_ow_sprite_pixels BASE.gba BASE.nm NEW.gba NEW.nm [--luts-only|--mirrors-only]\n");
        return 2;
    }
    mLogSetDefaultLogger(&logger);
    base = load_game(argv[1], argv[2], "baseline");
    next = load_game(argv[3], argv[4], "candidate");
    next.use_video_blit = 1;
    if (memcmp(base.colormap, next.colormap, sizeof base.colormap) ||
        memcmp(base.tintmap, next.tintmap, sizeof base.tintmap))
        fatal("palette inputs differ between cartridges", "cannot compare the same rendering contract");
    for (p = 0; p < 256; ++p)
        if (base.colormap[15][p] != p)
            fatal("level 15 colormap is not identity", "vid_blit subset is not equivalent");
    if (argc == 6 && !strcmp(argv[5], "--mirrors-only")) {
        check_mirrored_art(&base, &next, argv[4], &serial);
        goto finished;
    }
    check_luts_keep(&base, &next, &serial);
    check_uniform_lighting(&base, &next, &serial);
    if (argc == 6) goto finished;
    if (next.art_rows) validate_art_rows(&base, &next);
    for (w = 0; w < sizeof widths / sizeof widths[0]; ++w)
        for (flip = 0; flip < 2; ++flip) for (align = 0; align < 4; ++align)
            for (p = 0; p < 16; ++p) {
                Case q = standard_case(serial++, "unscaled edges");
                q.w = widths[w]; q.h = heights[(w + p) & 7u];
                q.flags = flip ? BB_FLIPX : 0; q.align = align;
                place(&q, p);
                run_case(&base, &next, &q, 1);
            }
    for (w = 0; w < sizeof shapes / sizeof shapes[0]; ++w)
        for (s = 1; s <= 4; ++s) for (flags = 0; flags < 4; ++flags)
            for (p = 0; p < 8; ++p) {
                Case q = standard_case(serial++, "scaled/translucent");
                q.w = shapes[w][0]; q.h = shapes[w][1]; q.scale = (int)s;
                q.flags = (flags & 1u ? BB_FLIPX : 0) | (flags & 2u ? BB_TRANSLUCENT : 0);
                place(&q, p);
                run_case(&base, &next, &q, 1);
            }
    for (level = 0; level < 16; ++level) for (tint = 0; tint < 6; ++tint)
        for (phase = 0; phase < 16; ++phase) {
            Case q = standard_case(serial++, "palette/Bayer phases");
            q.light = (int)level; q.tint = (int)tint;
            q.x = 28 + (int)(phase & 3u); q.y = 24 + (int)(phase >> 2);
            q.night = (int)((level + phase) % 17u);
            q.tint_level = (int)((phase * 3u + tint * 5u + level) % 16u);
            q.flags = (phase & 1u ? BB_FLIPX : 0) | (phase & 2u ? BB_TRANSLUCENT : 0);
            q.luts = 1; q.custom = 0; q.pattern = 0;
            run_case(&base, &next, &q, 1);
        }
    for (p = 0; p < 128; ++p) {
        Case q[9];
        unsigned k;
        for (k = 0; k < 9; ++k) {
            q[k] = standard_case(serial, "overdraw/table eviction");
            q[k].seed += k * 0x45d9f3bu;
            q[k].w = 17 + (int)(k % 3u); q[k].h = 9 + (int)(k % 5u);
            q[k].x = 27 + (int)(k % 5u); q[k].y = 25 + (int)(k % 3u);
            q[k].scale = 1 + (int)(k % 4u);
            q[k].flags = (k & 1u ? BB_FLIPX : 0) | (k & 2u ? BB_TRANSLUCENT : 0);
            q[k].light = (int)((p + k) % 16u); q[k].custom = 0;
            q[k].pattern = (p + k) % 7u; q[k].align = k & 3u; q[k].rom = k & 1u;
        }
        ++serial;
        run_case(&base, &next, q, 9);
    }
    /* Directly exercise the proposed daylight fast entry, even if a
     * cartridge still routes its scene through ow_sprite. Baseline always
     * uses ow_sprite; candidate uses the real resident vid_blit. */
    for (w = 0; w < sizeof widths / sizeof widths[0]; ++w)
        for (align = 0; align < 4; ++align) for (p = 0; p < 16; ++p) {
            Case q = standard_case(serial++, "identity vid_blit edges");
            q.w = widths[w]; q.h = heights[(w + p) & 7u];
            q.align = align; q.direct = 1; q.light = 15;
            q.night = q.tint_level = 0; q.custom = 0;
            q.pattern = (w + align + p) % 7u;
            place(&q, p);
            run_case(&base, &next, &q, 1);
        }
    for (p = 0; p < 32; ++p) {
        Case q[9];
        unsigned k;
        for (k = 0; k < 9; ++k) {
            q[k] = standard_case(serial, "identity vid_blit overdraw");
            q[k].seed += k * 0x45d9f3bu;
            q[k].w = 17 + (int)(k % 3u); q[k].h = 9 + (int)(k % 5u);
            q[k].x = 27 + (int)(k % 5u); q[k].y = 25 + (int)(k % 3u);
            q[k].direct = 1; q[k].light = 15; q[k].night = q[k].tint_level = 0;
            q[k].custom = 0; q[k].pattern = (p + k) % 7u;
            q[k].align = k & 3u; q[k].rom = k & 1u;
        }
        ++serial;
        run_case(&base, &next, q, 9);
    }
    if (next.sprite_spans) {
        /* Load the real executable overlay through its cartridge entry.
         * Generic calls above and baseline calls below remain resident. */
        load_overlay(&next, next.span_group);
        load_overlay(&next, next.span_group); /* selecting the loaded group is a no-op */
        for (s = 1; s < 6; ++s) if (next.overlay_size[s]) {
            load_overlay(&next, s);
            load_overlay(&next, next.span_group);
            for (path = 2; path <= 3; ++path) {
                if (path == 3 && !next.sprite_spans_lit) continue;
                for (p = 0; p < 4; ++p) {
                    Case q = standard_case(serial++, "row spans after overlay transition");
                    q.w = 86; q.h = 91; q.align = p; q.direct = path;
                    if (path == 2) { q.light = 15; q.night = q.tint_level = 0; q.custom = 0; }
                    q.pattern = p * 2u;
                    q.rom = p & 1u;
                    place(&q, p * 3u);
                    run_case(&base, &next, &q, 1);
                }
            }
        }
        for (path = 2; path <= 3; ++path) {
            if (path == 3 && !next.sprite_spans_lit) continue;
            for (w = 0; w < sizeof span_widths / sizeof span_widths[0]; ++w)
                for (align = 0; align < 4; ++align) for (p = 0; p < 16; ++p) {
                    Case q = standard_case(serial++, path == 2 ? "identity row spans" : "mapped row spans");
                    q.w = span_widths[w]; q.h = span_heights[(w + p) & 7u];
                    q.align = align; q.direct = path;
                    if (path == 2) { q.light = 15; q.night = q.tint_level = 0; q.custom = 0; }
                    q.pattern = (w + align + p) % 7u;
                    place(&q, p);
                    run_case(&base, &next, &q, 1);
                }
            for (p = 0; p < 32; ++p) {
                Case q[9];
                unsigned k;
                for (k = 0; k < 9; ++k) {
                    q[k] = standard_case(serial, path == 2 ? "identity row overdraw/fallback" : "mapped row overdraw/fallback");
                    q[k].seed += k * 0x45d9f3bu;
                    q[k].w = 17 + (int)(k % 3u); q[k].h = 9 + (int)(k % 5u);
                    q[k].x = 27 + (int)(k % 5u); q[k].y = 25 + (int)(k % 3u);
                    q[k].direct = path; q[k].light = (int)((p + k) % 16u);
                    if (path == 2) { q[k].light = 15; q[k].night = q[k].tint_level = 0; }
                    q[k].custom = 0; q[k].pattern = (p + k) % 7u;
                    q[k].align = k & 3u; q[k].rom = k & 1u;
                    q[k].no_bounds = p & 1u;
                }
                ++serial;
                run_case(&base, &next, q, 9);
            }
            if (!next.art_rows) fatal("row helper has no generated metadata", next.name);
            for (w = 0; w < next.art_count; ++w) for (p = 0; p < 16; ++p) {
                Case q = standard_case(serial++, path == 2 ? "generated static identity rows" : "generated static mapped rows");
                uint32_t img = next.art_frames + w * 12u;
                unsigned offset = next.core->busRead16(next.core, next.art_rows + w * 2u);
                q.w = next.core->busRead16(next.core, img);
                q.h = next.core->busRead16(next.core, img + 2u);
                q.direct = offset == 0xffffu ? (path == 2 ? 1u : 0u) : path; q.art = w + 1u;
                if (path == 2) { q.light = 15; q.night = q.tint_level = 0; q.custom = 0; }
                q.rom = 1;
                q.align = next.core->busRead32(next.core, img + 4u) & 3u;
                place(&q, p);
                run_case(&base, &next, &q, 1);
            }
        }
        if (next.sprite_spans_lit)
            for (level = 0; level < 16; ++level) for (tint = 0; tint < 6; ++tint)
                for (phase = 0; phase < 16; ++phase) {
                    Case q = standard_case(serial++, "mapped row palette/Bayer phases");
                    q.direct = 3; q.light = (int)level; q.tint = (int)tint;
                    q.x = 28 + (int)(phase & 3u); q.y = 24 + (int)(phase >> 2);
                    q.night = (int)((level + phase) % 17u);
                    q.tint_level = (int)((phase * 3u + tint * 5u + level) % 16u);
                    q.luts = 1; q.custom = 0; q.pattern = 0;
                    run_case(&base, &next, &q, 1);
                }
    }
    if (next.fractional) {
        static const int scales[] = {64,102,127,128,191,236,255,257,266,307,511,767,1023};
        for (s=0; s<sizeof scales/sizeof *scales; ++s)
            for (flags=0; flags<4; ++flags) for (p=0; p<8; ++p) {
                Case q = standard_case(serial++, "fractional Mode 4 pixel oracle");
                int dw,dh;
                q.q8=scales[s]; q.w=1+(int)((s*13+p*7)%43); q.h=1+(int)((s*5+p*11)%39);
                q.flags=(flags&1u?BB_FLIPX:0)|(flags&2u?BB_TRANSLUCENT:0);
                place(&q,p);
                dw=(q.w*q.q8+128)/256; dh=(q.h*q.q8+128)/256;
                if (dw<1) dw=1;
                if (dh<1) dh=1;
                if (p==3) q.x=q.vx-dw+1;
                if (p==5) q.x=q.vx+q.vw-dw+1;
                if (p==6) q.y=q.vy-dh+1;
                run_case(&base,&next,&q,1);
            }
        printf("fractional Mode 4: %u independent clipped/palette/flip cases\n",
               (unsigned)(sizeof scales/sizeof *scales)*32u);
    }
    check_prelit(&base, &next, argv[4], &serial);
    check_mirrored_art(&base, &next, argv[4], &serial);
    if (next.sprite_spans) {
        static const int odd_widths[] = {1, 2, 3, 4, 17, 38, 65, 86, 127};
        static const unsigned positions[] = {0, 1, 2, 4, 5, 6, 7, 9};
        /* The byte-pair metadata API does not require alignment. Real
         * generated tables are aligned, so explicitly exercise the odd
         * caller-data fallback with guarded rows, source alignments and
         * both fully visible and clipped one/two-pixel edges. */
        for (path = 2; path <= 3; ++path) {
            if (path == 3 && !next.sprite_spans_lit) continue;
            for (w = 0; w < sizeof odd_widths / sizeof odd_widths[0]; ++w)
                for (align = 0; align < 4; ++align)
                    for (p = 0; p < sizeof positions / sizeof positions[0]; ++p) {
                        Case q = standard_case(serial++, "odd row-bounds pointer");
                        q.w = odd_widths[w]; q.h = 7 + (int)((w + p) % 18u);
                        q.direct = path; q.odd_bounds = 1; q.align = align;
                        q.rom = p & 1u; q.pattern = (p + align) % 7u;
                        if (path == 2) { q.light = 15; q.night = q.tint_level = 0; q.custom = 0; }
                        place(&q, positions[p]);
                        run_case(&base, &next, &q, 1);
                    }
        }
    }
    check_portrait_finish(&base, &next, argv[2], argv[4]);
finished:
    printf("ow sprite pixels: %u cases, %u layers, %u guarded ARM calls, %u failures\n",
           cases, layers, guarded_reads, failures);
    printf("identity subset: %u candidate vid_blit calls versus baseline ow_sprite and scalar oracle\n", direct_calls);
    printf("row subset: %u identity + %u mapped span calls, %u actual-art cases, %u independently verified metadata rows\n",
           span_calls, lit_span_calls, art_cases, checked_rows);
    printf("overlay checks: %u real loads/selections, byte-identical code, guarded slot/stack, 2D scratch retained\n",
           overlay_checks);
    printf("fixture-only ARM cycles: baseline %llu, candidate %llu (EWRAM LUTs; not gameplay timing)\n",
           (unsigned long long)base.cycles, (unsigned long long)next.cycles);
    base.core->deinit(base.core); next.core->deinit(next.core);
    free(base.video); free(next.video);
    return failures || luts_reuse_failures ? 1 : 0;
}

#endif /* PORTRAIT_FINISH_ABI_ONLY */

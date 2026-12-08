/* Execute the cartridge's real ARM/Thumb renderer in mGBA. Compare terrain
 * with an earlier ROM and committed baseline full-page goldens. Check
 * tile copies, clipped terrain strips and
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
    uint64_t last_cycles, terrain_cycles[10], shade_cycles[4], shadow_cycles;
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
        uint32_t ceiling = 5u;
        if (pattern == 5 && (x + 2 * y) % 5 == 1) floor = 3;
        /* Contiguous equal tops, runs broken by each key component, and
         * different rows covering front faces. The existing view matrix
         * clips both ends, negative map cells and odd viewport edges. */
        if (pattern == 6) { tex = 3; floor = 3; }
        if (pattern == 7) {
            tex = x / 5u % 2u ? 0u : 3u;
            wall = 7u; floor = y & 1u; ceiling = y % 3u ? 5u : 7u;
        }
        if (pattern == 8) {
            tex = 1u + x / 4u % 3u;
            floor = (x / 3u + y) % 5u;
            level = x / 5u % 2u ? 4u : 15u;
        }
        if (pattern == 9) {
            tex = x / 3u % 2u ? 3u : 0u;
            wall = x / 4u % 2u ? 7u : 0u;
            floor = x / 3u % 3u == 0u ? 255u : 1u + (y / 2u) % 5u;
            ceiling = x / 5u % 2u ? 2u : 12u;
            level = (x / 4u + y / 3u) % 2u ? 15u : 3u;
        }
        c->busWrite32(c, g->map + 12 + (y * 16 + x) * 8, wall | (tex << 8) | (floor << 24));
        c->busWrite32(c, g->map + 16 + (y * 16 + x) * 8, ceiling | (level << 8));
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

/* Full-page FNV-1a64 goldens from frozen b481127c, before the uniform-tile
 * optimization. ROM SHA256:
 * b34737785e490f3d8f8f0f920bb9fc24de8cdd96fa554c96ea9e62f6bbe86ff3
 * Arm GNU 13.2.Rel1, mGBA 0.10.5. Ordering is [pattern][view][light].
 * Capture hashes all 38,400 bytes, including untouched viewport sentinels.
 * The 80 daytime hashes still match f1cb940d. The 160 night/tint hashes
 * intentionally changed with uniform palette lighting; its independent
 * blend, tile and sprite oracles are retained. Provenance and the
 * same-ROM missing-raised-tops negative control are recorded in
 * docs/benchmarks/uniform-terrain-goldens-2026-12-08.json.
 * CI never regenerates these values. An intentional visual change needs
 * a reviewed fixture update, not a same-ROM comparison alone. */
static const uint64_t terrain_golden[10][8][3] = {
    { /* pattern 0 */
        { 0xcf3608a9f1ac94e1ull, 0xf9bc523c76f4e935ull, 0xdc05b88e80d47045ull },
        { 0x66923e412cba0c41ull, 0x3714da9d78c7c865ull, 0xee42c21b595b80c5ull },
        { 0xb191ef7f41bdedd2ull, 0x5313bacf0dff02eeull, 0x5256a96c840af8b5ull },
        { 0x58a41c2abcc4eaf3ull, 0x1ece0c386aebaa48ull, 0xae581341ff670d67ull },
        { 0xd3343cda5a8e28eeull, 0x47678398c00dc633ull, 0xf06709476114f854ull },
        { 0x425b73b74b9ca2bcull, 0x106d3c49cb6cac3aull, 0xf2c499498a6f06c3ull },
        { 0xa91d465c4345fd5dull, 0x101f6c4291f9f2d9ull, 0x3058e2b8a9a6cec5ull },
        { 0x2e9902da9c2ad425ull, 0x929d88e038f2b017ull, 0xbc23e3590961970bull },
    },
    { /* pattern 1 */
        { 0x6c5314e830321a05ull, 0x875cf3b62aec37a5ull, 0xb7d9c5c8802799f5ull },
        { 0xf26f69121bb4d715ull, 0xa4994703345c80a5ull, 0x730bab4ae66dccd5ull },
        { 0xb44a20b96f691f5dull, 0x0dcb65527bf3938cull, 0xdc84cfa3ad8ac49dull },
        { 0x4e8790538bde30d6ull, 0x93a7e9179ccf2889ull, 0x403d2fd78f19cac5ull },
        { 0xeb46e60809c26f3full, 0xbf88edbfd1e8e919ull, 0x31916e4051a33798ull },
        { 0x67af38690d7c9a53ull, 0x664bacbc55c0412cull, 0xdb5d734938a9bb8dull },
        { 0xfd8a8cf3192bf280ull, 0xf4c821a555448885ull, 0x3ce996aa6680bacfull },
        { 0x254589cd6fa24fa8ull, 0x255af8c1c8a0a155ull, 0x364340438167116dull },
    },
    { /* pattern 2 */
        { 0xfe3f9dd35646cb65ull, 0x6cefb71f72b06fabull, 0x1c79920612658116ull },
        { 0x9f2187250be2feaeull, 0x29f3c4422c8e7f10ull, 0x6785fe4b043677e8ull },
        { 0xccb5759b3bc2cf1cull, 0xd42f1adf12d4c6e7ull, 0xc8439e262aa4d685ull },
        { 0x043c3a4982763d55ull, 0x87b982875f1f62fbull, 0x52d3c932ef42dde3ull },
        { 0x7c29b0960451f367ull, 0x50bb93d0106bd4e4ull, 0x533b34245f476cb8ull },
        { 0xe77f7402929bf163ull, 0x7ee89e994eab7e87ull, 0xf8be808630a896feull },
        { 0x9e0321abf1cf9887ull, 0x9e7d8ea35625a583ull, 0x94fe6ce1ab87fb01ull },
        { 0xac9b956727291164ull, 0xfb82c18df3de2f2bull, 0xda87b8bbcd257bb1ull },
    },
    { /* pattern 3 */
        { 0xe66170b0e9e77921ull, 0xfaccde078ae0ac9cull, 0x6914a79b71fc34aaull },
        { 0x30447842c5e558c9ull, 0x6e3b77da021d0462ull, 0xa4ce448e5bfe42dbull },
        { 0x4d708138568b45aeull, 0xc3456818775185b4ull, 0x7a52f276f9f96299ull },
        { 0xf0ab2bd0bca18235ull, 0x71a345680dcaa5bfull, 0x2e99bcce059cc76bull },
        { 0xf0a81d8d634e1a99ull, 0xeae293c2a61ecba0ull, 0xdc59c293480570d8ull },
        { 0xcbe2a01b44cd2888ull, 0x3abf294379e68323ull, 0x9c57fe815a573712ull },
        { 0x041d57ede55925f3ull, 0x738299b31d0d5b9full, 0x2b3de68f71f6c7b7ull },
        { 0x868cb1ddc82cbdbdull, 0x9db235f9e413d9e1ull, 0xcbc233d41ec9aaabull },
    },
    { /* pattern 4 */
        { 0x4e5b1af2a234554aull, 0x641c6015e7530044ull, 0xbd56e8b5472c157aull },
        { 0x017a77fbf5359f98ull, 0x7ae34d62be189046ull, 0x935cca3c380802dcull },
        { 0x174f06b7f8c4faddull, 0xa62ac4308b5698abull, 0x6485a3e01ce04e13ull },
        { 0xb94eea5304d73c5dull, 0x214917a4b0657cf0ull, 0x068bc169ea7b170bull },
        { 0xa9441d2820e055aeull, 0xf2c7ede21ee33d77ull, 0xc011d8cbb59c8097ull },
        { 0x77cd122a98567f67ull, 0x342397983d00bb21ull, 0xfecfdf5a61f0b62full },
        { 0x25345de36f8d2ebbull, 0x83c07be17a96b106ull, 0x000dd84a1432a8aeull },
        { 0xe45153c6928147a3ull, 0x4525a2afd470594eull, 0xad41e29c2a0c0783ull },
    },
    { /* pattern 5 */
        { 0xf5205ff089e9e46bull, 0x65e634f02de816ecull, 0x64c0866c6579986eull },
        { 0x7592036baa44a821ull, 0x1a86dc4b80a82082ull, 0x6067d477fa924c70ull },
        { 0xf954a13e64756db0ull, 0x9ec2be838bbef4dbull, 0x961412a9543161d9ull },
        { 0xb94eea5304d73c5dull, 0x02347f467f63dc74ull, 0xedc008ff4e20f7f5ull },
        { 0xa43a3fe4130f15e5ull, 0xdf9fa0711f1c5d54ull, 0x1e2ed9e0b0f5ea63ull },
        { 0xf5c3a2e753b733c5ull, 0x639251fd8a4f7bdaull, 0x1b3f3398e6303a62ull },
        { 0x24876cd63e6a6877ull, 0x726b38dbfaa555d1ull, 0xda38284a7541bbe2ull },
        { 0x1232458655eeba47ull, 0x835a96cf748c64e0ull, 0x3aa1dbb0e9453dcbull },
    },
    { /* pattern 6 */
        { 0x4bc3d1e1e6264bc5ull, 0x2dace233b8c65d0dull, 0x55be2db96f1c4d2dull },
        { 0x7a7d2b97b0ec7025ull, 0x009cde4d86051f8dull, 0x6a6c125c3f65e70dull },
        { 0xf4e106ee24315cdcull, 0x1bf787e61ca7f759ull, 0x42fe714b93b59052ull },
        { 0xc3793f5e50246404ull, 0x2260daa632994bb1ull, 0x244b1d2e8431c30full },
        { 0x126507ea1ebe3cc5ull, 0x31dbf62536e6101aull, 0xb2174d7a65f598abull },
        { 0xb8f1aba8d06cadd6ull, 0x35cafedf5455ab9full, 0xe1e4efad68b04ff7ull },
        { 0xd50e23ace5ae05d4ull, 0xe4bb4c69c4093e2aull, 0x5c0783cdf7155b40ull },
        { 0x7490203dac296274ull, 0x4aca1d7c633b9217ull, 0xd8746bef49e9bf85ull },
    },
    { /* pattern 7 */
        { 0x1e6c24c77a03f9f9ull, 0x0b2b1995749984c1ull, 0x5226dd50c975d731ull },
        { 0xa9e73a2a8a40a2c6ull, 0x586e6fc23a38933bull, 0xb157ccff0dd20e27ull },
        { 0x45eba5c486b909cbull, 0x14eb9d64b442a3d6ull, 0x155d0d465fb7631aull },
        { 0x04091e88a857f482ull, 0xf37cfba594b40c4cull, 0x07b2354ac94e33beull },
        { 0xc4e420697a758f57ull, 0x1e2a70db020008e3ull, 0xd610a889879166daull },
        { 0x60b49a96a5372caeull, 0x28b2d0b9f8e59500ull, 0xbe994d3339dce166ull },
        { 0xf4151405e2a45570ull, 0x8a652428dcb3c72full, 0xfe833793b6857663ull },
        { 0xaf3423fae553acbdull, 0x31169f3974bec8f8ull, 0x063fbf6432bc09daull },
    },
    { /* pattern 8 */
        { 0xa05dca3df04bc4a9ull, 0x5612a8a63105c6e5ull, 0x97143bb6c8056931ull },
        { 0x04e83b52ed64bc45ull, 0xe45d2174700fdf29ull, 0x1cdfd3ae1234ea79ull },
        { 0x203be99702a0a822ull, 0x101eda237bad70c0ull, 0x37175738bfd55886ull },
        { 0x44d466ca8b275c4bull, 0xba2bb225c30c23ccull, 0x06f3cced3650d38bull },
        { 0xec98e66079cbca68ull, 0xb4239e5bbbb29360ull, 0x797a7af6e06ca3e9ull },
        { 0x3b40bc6b49aa8a08ull, 0xa4e9a9d6eabcc114ull, 0x7bf154ff57b56aa1ull },
        { 0xd4e542bfb97ba20aull, 0x4b45489a239ed4edull, 0x4edf00c4c32b2432ull },
        { 0x5f0cc1cc480a1559ull, 0xae5674c842e7c0d2ull, 0x1c54df46c1100775ull },
    },
    { /* pattern 9 */
        { 0x1f2cd41343bf0f00ull, 0x1d49b9cb7d8267e6ull, 0x2d5d207cf7444d2cull },
        { 0x882fea1feba39a7cull, 0x24363d92ea4f1d43ull, 0x0c335b5d89063bdbull },
        { 0xee7351f9ae315febull, 0x53c5192e4e8c56a1ull, 0x57639994eeeec9f2ull },
        { 0x224c2117771e323dull, 0x76b4f4ac0f45bd6eull, 0xf813a6f5c9e0e4e8ull },
        { 0x84dc0bc05645eb34ull, 0xbbc92ebac65671aeull, 0xea382aef188a6075ull },
        { 0xdfb9676a12edb5d7ull, 0x4a9295c6af363518ull, 0x0f47605020d80b23ull },
        { 0xbc2a7549d8f11367ull, 0xe4d695d4a642b2f2ull, 0x35f5a71345778e1dull },
        { 0xa5484c73f46dde00ull, 0x75dd01ae07e02446ull, 0x94b5eda4c15f4933ull },
    },
};

static uint64_t terrain_hash(const uint8_t *pixels)
{
    uint64_t h = 14695981039346656037ull;
    unsigned i;
    for (i = 0; i < W * H; ++i) h = (h ^ pixels[i]) * 1099511628211ull;
    return h;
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
    for (p = 0; p < 10; ++p) for (v = 0; v < sizeof views / sizeof views[0]; ++v)
        for (l = 0; l < 3; ++l) {
            const int *q = views[v];
            terrain(base, p, q[0], q[1], q[2], q[3], q[4], q[5], l, a);
            terrain(next, p, q[0], q[1], q[2], q[3], q[4], q[5], l, b);
            ++terrain_cases;
            if (terrain_hash(a) != terrain_golden[p][v][l] ||
                terrain_hash(b) != terrain_golden[p][v][l]) {
                fprintf(stderr, "terrain golden pattern %u view %u light %u: "
                        "baseline %016llx candidate %016llx expected %016llx\n",
                        p, v, l, (unsigned long long)terrain_hash(a),
                        (unsigned long long)terrain_hash(b),
                        (unsigned long long)terrain_golden[p][v][l]);
                ++failures;
            }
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
    for (p = 0; p < 10; ++p)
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

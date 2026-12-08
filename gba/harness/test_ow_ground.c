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

/* Full-page FNV-1a64 goldens captured from the unmodified f1cb940d source,
 * ROM SHA256 9768febcf902a709367e18c1ab542b9d301e74dc07234c53940e0b963ad07804,
 * Arm GNU 13.2.Rel1, mGBA 0.10.5. Ordering is [pattern][view][light].
 * Capture ran terrain() on that baseline, then hashed all 38,400 bytes,
 * including untouched viewport sentinels. These are not regenerated by CI:
 * a deliberate terrain/art change requires a reviewed fixture update.
 * Keeping this independent result makes same-ROM CI comparisons useful. */
static const uint64_t terrain_golden[10][8][3] = {
    { /* pattern 0 */
        { 0xcf3608a9f1ac94e1ull, 0x67a5ccc943ac3aedull, 0x037b69db75a4f069ull },
        { 0x66923e412cba0c41ull, 0x36e6f0df82e693adull, 0x4cb17c1977e61c01ull },
        { 0xb191ef7f41bdedd2ull, 0x579ef93fe42c4320ull, 0x1a7ac9525c70dd1bull },
        { 0x58a41c2abcc4eaf3ull, 0xd951ab416f306a31ull, 0x17fab437ef383a35ull },
        { 0xd3343cda5a8e28eeull, 0xe79466d32ed2eb26ull, 0xf2c7789654aced35ull },
        { 0x425b73b74b9ca2bcull, 0xb56a43fcd503f835ull, 0x73b45c67077e7d93ull },
        { 0xa91d465c4345fd5dull, 0xdf19be0679c12aa7ull, 0xff4d503de593ed1full },
        { 0x2e9902da9c2ad425ull, 0xdfadd49134355768ull, 0x7d80f65afc8c01dfull },
    },
    { /* pattern 1 */
        { 0x6c5314e830321a05ull, 0xfa2039ec408d91c1ull, 0xef0bfd2b6f34e5c5ull },
        { 0xf26f69121bb4d715ull, 0x7e559338ae2afed9ull, 0x5a7580e72d083705ull },
        { 0xb44a20b96f691f5dull, 0x674e8bea91cf0e9bull, 0x7a9599ee7eda8deaull },
        { 0x4e8790538bde30d6ull, 0x23301a3b203b8847ull, 0xdb506fa9302069d0ull },
        { 0xeb46e60809c26f3full, 0x08424f6d9e89ac84ull, 0xf03270aea1d04545ull },
        { 0x67af38690d7c9a53ull, 0xe76baeaf49b04587ull, 0x7357f6cb29bd7c72ull },
        { 0xfd8a8cf3192bf280ull, 0x8f0a36a935b42051ull, 0x5cc280508430e127ull },
        { 0x254589cd6fa24fa8ull, 0x370a71b39ce7fc93ull, 0xcce3aa4a37236e60ull },
    },
    { /* pattern 2 */
        { 0xfe3f9dd35646cb65ull, 0x5d56dd06ecf1f0e2ull, 0xeef67a83601cd0b1ull },
        { 0x9f2187250be2feaeull, 0xb37a0fd82cd61fb7ull, 0x2409eb818a8cd7ccull },
        { 0xccb5759b3bc2cf1cull, 0x0bd367cec78efc5full, 0x3dadecda848ab084ull },
        { 0x043c3a4982763d55ull, 0xe41bfed78ce4996eull, 0x789ded9247ef3ea5ull },
        { 0x7c29b0960451f367ull, 0x715f775fa6c0e65cull, 0xf825b30836d3b4a1ull },
        { 0xe77f7402929bf163ull, 0x32a58ece36410f11ull, 0xd90d733e806e388eull },
        { 0x9e0321abf1cf9887ull, 0x54067d1af4b09bf3ull, 0xd29352ff2724750eull },
        { 0xac9b956727291164ull, 0xde63dd5c2481eaf3ull, 0x80b1d03f57bfdac0ull },
    },
    { /* pattern 3 */
        { 0xe66170b0e9e77921ull, 0x872ee0f6298f7342ull, 0x375286d0a378ad33ull },
        { 0x30447842c5e558c9ull, 0xe6eb239bef7f2ee7ull, 0x60a456232958055eull },
        { 0x4d708138568b45aeull, 0xcb8e00bda06280deull, 0x1f1297c9b3af454cull },
        { 0xf0ab2bd0bca18235ull, 0x46dbb48d28b5d590ull, 0x944294278ba12ca5ull },
        { 0xf0a81d8d634e1a99ull, 0x876e6a6516aedbb5ull, 0x0bbe43692a607827ull },
        { 0xcbe2a01b44cd2888ull, 0x844c47b320f5267eull, 0x51d936e56b92368bull },
        { 0x041d57ede55925f3ull, 0xdd1778c41d7d4451ull, 0xdcbbd34fd17dd7dfull },
        { 0x868cb1ddc82cbdbdull, 0xae3d7c74cc1cfd8full, 0xd3abfe075d48abfbull },
    },
    { /* pattern 4 */
        { 0x4e5b1af2a234554aull, 0x1101641d4ea68ad9ull, 0xfbf2c031f9a5c5f3ull },
        { 0x017a77fbf5359f98ull, 0xf579650df4179dbeull, 0x596dcfa99f816520ull },
        { 0x174f06b7f8c4faddull, 0xc39dcdf604f0f697ull, 0x797d7f0010b2bffbull },
        { 0xb94eea5304d73c5dull, 0x10e3d781115141a7ull, 0x1ae1bf401a4ae944ull },
        { 0xa9441d2820e055aeull, 0xb469a75cc6c55685ull, 0x7628e8464d7b2cb0ull },
        { 0x77cd122a98567f67ull, 0xfb61696c7e498947ull, 0x41f85bcea0284d42ull },
        { 0x25345de36f8d2ebbull, 0x645c29abcfb5b92dull, 0x2465a3e491b8cb96ull },
        { 0xe45153c6928147a3ull, 0xe7a688e07f53f1acull, 0x3a45bcae666667f6ull },
    },
    { /* pattern 5 */
        { 0xf5205ff089e9e46bull, 0xbc600988dc805923ull, 0x3493d85dd34d0f48ull },
        { 0x7592036baa44a821ull, 0x9936f65677ef9a11ull, 0xc781d87f828c61aeull },
        { 0xf954a13e64756db0ull, 0x806e909555144ba8ull, 0x1d59c8abdc452864ull },
        { 0xb94eea5304d73c5dull, 0xf98e46db2a8e2416ull, 0x76b0e428c736343cull },
        { 0xa43a3fe4130f15e5ull, 0xaff82d3489879436ull, 0x67a7d598047fb36aull },
        { 0xf5c3a2e753b733c5ull, 0x50f8acb335098568ull, 0xa5343c2b315255c5ull },
        { 0x24876cd63e6a6877ull, 0xbecadc2bae3d4e14ull, 0xe586c3f7c60221afull },
        { 0x1232458655eeba47ull, 0xeed82ef572c14429ull, 0x86762d413a0445efull },
    },
    { /* pattern 6 */
        { 0x4bc3d1e1e6264bc5ull, 0x90c995bf6c73876dull, 0x3b8eab0143780091ull },
        { 0x7a7d2b97b0ec7025ull, 0x52db3d4dac8ad065ull, 0x665101f869816609ull },
        { 0xf4e106ee24315cdcull, 0xe0bfe9f5e0da4e27ull, 0x3e67e1f6b5d3a730ull },
        { 0xc3793f5e50246404ull, 0x0062a50ee1eb5696ull, 0xd9479ff79d2a3d4full },
        { 0x126507ea1ebe3cc5ull, 0x9a07871d70dad7cfull, 0xacbb1c8052411d23ull },
        { 0xb8f1aba8d06cadd6ull, 0x39ffeaf27a4e34f7ull, 0x55542b508932ed69ull },
        { 0xd50e23ace5ae05d4ull, 0x81626d50f203667cull, 0xb9839c9c3b03ecddull },
        { 0x7490203dac296274ull, 0x9965bfbb89d5639dull, 0x71dd9c9c344f026full },
    },
    { /* pattern 7 */
        { 0x1e6c24c77a03f9f9ull, 0x66d89c9a20cf35a1ull, 0x34920e63541a1096ull },
        { 0xa9e73a2a8a40a2c6ull, 0x782f964c0ccafa28ull, 0x4222f8d363cd51aaull },
        { 0x45eba5c486b909cbull, 0x89400943983dc273ull, 0x15ed6efdab87e83eull },
        { 0x04091e88a857f482ull, 0x1e9523ac716cefe3ull, 0xb974c636a00b5190ull },
        { 0xc4e420697a758f57ull, 0xdd67af786f720ff0ull, 0xf3a7c78e5e6d643eull },
        { 0x60b49a96a5372caeull, 0xdf5e1fa730e53dd0ull, 0x5e834795ac10aea7ull },
        { 0xf4151405e2a45570ull, 0x39e3378867db81cfull, 0x39cfd11ebad08370ull },
        { 0xaf3423fae553acbdull, 0x2840ced483edeff8ull, 0x0258e8e232d27f21ull },
    },
    { /* pattern 8 */
        { 0xa05dca3df04bc4a9ull, 0xa3447e15a5931b55ull, 0x6250efcae02300c5ull },
        { 0x04e83b52ed64bc45ull, 0x58f60a4d74466ffdull, 0xb7df7809f9d589e9ull },
        { 0x203be99702a0a822ull, 0xa3f907fca1971d94ull, 0x079cc9c2f36bd151ull },
        { 0x44d466ca8b275c4bull, 0x8061c1018a6436eaull, 0xcb059b2f6a76dbacull },
        { 0xec98e66079cbca68ull, 0x7750fa44f5cc15b0ull, 0x021452e8e71252b3ull },
        { 0x3b40bc6b49aa8a08ull, 0xe049613ff277bcb6ull, 0xb4c792368149ee21ull },
        { 0xd4e542bfb97ba20aull, 0xb766091afdc9ed51ull, 0x5b0ab2a583872147ull },
        { 0x5f0cc1cc480a1559ull, 0x245f7cbfffda5981ull, 0xa7a149ef7254b80bull },
    },
    { /* pattern 9 */
        { 0x1f2cd41343bf0f00ull, 0xea385ba8ba9df546ull, 0xe52597cf0bfb1a95ull },
        { 0x882fea1feba39a7cull, 0xb234639880bf66b7ull, 0x0577658924fbd960ull },
        { 0xee7351f9ae315febull, 0xdc2f4cab15dc785aull, 0xc7838a292edaf3a0ull },
        { 0x224c2117771e323dull, 0xbfc984d93dc32686ull, 0xcfef884d937a0d68ull },
        { 0x84dc0bc05645eb34ull, 0x1dbe739b26bcac72ull, 0x4ddbbca17171c138ull },
        { 0xdfb9676a12edb5d7ull, 0x064e94c5f5ec4db7ull, 0xfa5e959ac196a2baull },
        { 0xbc2a7549d8f11367ull, 0xa3bf4a526da2f9fcull, 0xe4a6174eba59c14dull },
        { 0xa5484c73f46dde00ull, 0x93da0fb78b3fb109ull, 0x32ae1eafd9950fe6ull },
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

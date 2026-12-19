/* Drive the disc's gameplay, mapped Maple input, PVR geometry and VMS
 * adapter. Only the physical display and the VMU block device are hosted. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "doomo/palette.h"
#include "dcinput.h"
#include "game.h"
#include "hoof_dc.h"
#include "hoof_platform.h"
#include "native.h"
#include "png.h"
#include "swpvr.h"

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "%d: %s\n", __LINE__, #expr); exit(1); } } while (0)
static uint8_t card[256][VMU_BLOCK], rgb[640*480*3];
static unsigned ticks, writes;
static int writes_left = -1;
static int mounted = 1, rejected, guest;
static unsigned load_calls;
static const char *output;
static uint8_t sentinel[VMU_BLOCK];
static int read_block(void *ctx, int block, uint8_t *buf)
{
    (void)ctx;
    CHECK(block >= 0 && block < 256);
    memcpy(buf, card[block], VMU_BLOCK);
    return 0;
}
static int write_block(void *ctx, int block, const uint8_t *buf)
{
    (void)ctx;
    CHECK(block >= 0 && block < 256);
    if (writes_left == 0) return 1;
    if (writes_left > 0) --writes_left;
    memcpy(card[block], buf, VMU_BLOCK);
    ++writes;
    return 0;
}
static VmuIo io = { read_block, write_block, NULL, NULL };
int hoof_platform_save(HoofSlice *s) { return dc_hoof_save(mounted ? &io : NULL, s); }
int hoof_platform_load(HoofSlice *s)
{
    ++load_calls;
    return dc_hoof_load(mounted ? &io : NULL, s);
}
uint32_t hoof_platform_ticks(void) { return ticks; }
void hoof_platform_log(const char *s)
{
    if (!strcmp(s, "Hoof: guest fieldwork")) guest = 1;
    if (!strcmp(s, "Hoof: save rejected")) rejected = 1;
    puts(s);
}
void hoof_platform_logf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    putchar('\n');
}
/* HOOF_EVERY=1 (an audit aid): every frame, the Dreamcast's picture against
 * the native frame of the same tick (kept before the matte is drawn over
 * it): each source pixel must be exactly one 2 x 2 block of the screen at
 * (80 + 2x, 80 + 2y), equal in RGB565, and the matte must be one colour. */
static unsigned every_frames, every_bad;
static uint8_t field_fb[320 * 240];
static int x5to8(int v) { return (v << 3) | (v >> 2); }
static void every_check(void)
{
    unsigned bad = 0;
    swpvr_render(dc2d_last(), rgb);
    for (int py = 0; py < 480; ++py)
        for (int px = 0; px < 640; ++px) {
            const uint8_t *d = rgb + (py * 640 + px) * 3;
            int sx = (px - 2 * HOOF_DC_X) >> 1, sy = (py - 2 * HOOF_DC_Y) >> 1;
            uint16_t c;
            int g5, g6, r, g, b;
            if (px < 2 * HOOF_DC_X || py < 2 * HOOF_DC_Y || sx >= 240 || sy >= 160) {
                if (memcmp(d, rgb, 3)) ++bad;          /* the matte: one colour */
                continue;
            }
            c = doomo_palette[field_fb[sy * 320 + sx]];
            g5 = (c >> 5) & 31; g6 = (g5 << 1) | (g5 >> 4);
            r = x5to8(c & 31); g = (g6 << 2) | (g6 >> 4); b = x5to8((c >> 10) & 31);
            if (d[0] != r || d[1] != g || d[2] != b) ++bad;
        }
    ++every_frames;
    if (bad) {
        ++every_bad;
        printf("every: tick %u differs on %u pixels\n", ticks, bad);
    }
}

static void every_summary(void)
{
    printf("every: %u frames compared, %u differ\n", every_frames, every_bad);
}

static void run_pad(DcPadRaw raw, int n)
{
    DcPadOut mapped;
    static int every = -1;
    if (every < 0) {
        every = getenv("HOOF_EVERY") != NULL;
        if (every) atexit(every_summary);
    }
    dc_pad_map(&raw, &mapped);
    while (n--) {
        ++ticks;
        plat_begin_frame();
        hoof_game_tick(mapped.btn);
        hoof_game_draw(0);
        if (every && nat_w == 320) memcpy(field_fb, nat_fb, sizeof(field_fb));
        dc_hoof_present();
        plat_end_frame();
        if (every && nat_w == 320 && !plat_draw_skipped()) every_check();
    }
}
static void hold(uint32_t buttons, int n)
{
    DcPadRaw raw = { .buttons = buttons };
    run_pad(raw, n);
}
static void trigger(int right)
{
    DcPadRaw raw = { .triggers = 1, .ltrig = right ? 0 : 255, .rtrig = right ? 255 : 0 };
    run_pad(raw, 1);
    hold(0, 1);
}
static void press(uint32_t buttons) { hold(buttons, 1); hold(0, 1); }
static uint32_t shot(const char *name)
{
    char path[1024];
    uint32_t hash = 2166136261u;
    int varied = 0;
    swpvr_render(dc2d_last(), rgb);
    for (size_t i = 0; i < sizeof(rgb); ++i) hash = (hash ^ rgb[i]) * 16777619u;
    for (int y = 0; y < 480; ++y) {
        const uint8_t *row = rgb + y*640*3;
        for (int x = 0; x < 640; ++x) {
            if (y < 2*HOOF_DC_Y || y >= 2*HOOF_DC_Y + 320 || x < 2*HOOF_DC_X || x >= 2*HOOF_DC_X + 480)
                CHECK(!memcmp(row + 3*x, rgb, 3));
            else if (memcmp(row + 3*x, rgb, 3)) ++varied;
        }
    }
    CHECK(varied > 20000);
    CHECK(snprintf(path, sizeof(path), "%s/%s.png", output, name) < (int)sizeof(path));
    CHECK(png_write_rgb(path, rgb, 640, 480));
    if (getenv("HOOF_NAT")) {           /* the native reference of the same tick */
        CHECK(snprintf(path, sizeof(path), "%s/%s_nat.png", output, name) < (int)sizeof(path));
        CHECK(nat_png_write(path, nat_fb, nat_w, nat_h, 1));
    }
    printf("%s: %08x, %u primitives\n", name, hash, dc2d_stats.prims);
    return hash;
}
static void image_file(int writing)
{
    char path[1024];
    CHECK(snprintf(path, sizeof(path), "%s/vmu.bin", output) < (int)sizeof(path));
    FILE *f = fopen(path, writing ? "wb" : "rb");
    CHECK(f != NULL);
    if (writing) CHECK(fwrite(card, sizeof(card), 1, f) == 1);
    else CHECK(fread(card, sizeof(card), 1, f) == 1);
    CHECK(fclose(f) == 0);
}
static HoofSlice inspect(int flags, unsigned generation)
{
    HoofSlice slice;
    CHECK(dc_hoof_load(&io, &slice) == HOOF_SAVE_LOADED);
    CHECK(hoof_slice_valid(&slice) && slice.flags == flags && slice.world.generation == generation);
    return slice;
}
static void collect(void)
{
    uint32_t title, home, overview;
    unsigned before = writes;
    hold(0, 1); title = shot("title"); press(DCP_A); home = shot("field");
    press(DCP_START | DCP_Y); overview = shot("overview");
    CHECK(overview != home && title != home);
    press(DCP_START | DCP_Y);
    press(DCP_A); hold(DCP_RIGHT, 208); hold(DCP_UP, 128);
    CHECK(shot("rim") != home);
    press(DCP_A); hold(DCP_RIGHT, 32); press(DCP_A);
    hold(DCP_DOWN, 16); hold(DCP_LEFT, 16); press(DCP_A);
    press(DCP_B); CHECK(shot("notebook") != home); press(DCP_B);
    CHECK(writes == before);
    press(DCP_START); CHECK(inspect(0x0f, 1).custodian == 0);
}
static void finish(void)
{
    CHECK(inspect(0x0f, 1).collector == 0);
    press(DCP_A); hold(DCP_DOWN, 112); hold(DCP_RIGHT, 32); press(DCP_A);
    press(DCP_START); inspect(0x1f, 2);
    hold(DCP_LEFT, 256); trigger(0);
    hold(DCP_RIGHT, 256); press(DCP_A); press(DCP_A); press(DCP_A);
    shot("report");
    press(DCP_START);
    CHECK(inspect(0xff, 3).analyst == 1);
}
static void watch(void)
{
    press(DCP_A); hold(0, 100); press(DCP_LEFT); press(DCP_A); press(DCP_B);
}
static void witnesses(void)
{
    press(DCP_A);
    hold(DCP_LEFT, 32); hold(DCP_UP, 112); watch();
    hold(DCP_DOWN, 112); hold(DCP_LEFT, 224); trigger(0);
    hold(DCP_RIGHT, 224); hold(DCP_UP, 112); watch();
    hold(DCP_DOWN, 112); hold(DCP_RIGHT, 32);
    press(DCP_START);
    HoofSlice saved = inspect(0xff, 4);
    CHECK(saved.watch_signature == 2 && saved.watch_confirmed == 1);
    CHECK(saved.relief.stage == HOOF_RELIEF_AVAILABLE && saved.world.campaign.life.actor == 0);
    shot("both-witnesses");
}
static void relief_pages(const char *name, int epilogue)
{
    char filename[64];
    if (epilogue) trigger(1);
    else press(DCP_A);
    CHECK(snprintf(filename, sizeof(filename), "%s-page-1", name) < (int)sizeof(filename));
    uint32_t first = shot(filename);
    press(DCP_A);
    CHECK(snprintf(filename, sizeof(filename), "%s-page-2", name) < (int)sizeof(filename));
    CHECK(shot(filename) != first);
    press(DCP_A);
}
static void relief(const char *step)
{
    HoofSlice before, after;
    CHECK(dc_hoof_load(&io, &before) == HOOF_SAVE_LOADED);
    CHECK(before.watch_signature == 2 && before.watch_confirmed == 1);
    press(DCP_A);
    if (!strcmp(step, "cancel")) {
        /* Holding A opens one page. Neither cancellation nor saving while
         * reading page two is permission to accept the supply order. */
        hold(DCP_A, 12); hold(0, 1); shot("cancel-page-1"); press(DCP_B);
        hold(DCP_A, 12); hold(0, 1);
        hold(DCP_A, 12); hold(0, 1); shot("cancel-page-2");
        press(DCP_START); press(DCP_B);
    } else if (!strcmp(step, "accept")) {
        relief_pages("accept", 0); press(DCP_START);
    } else if (!strcmp(step, "pack")) {
        hold(DCP_LEFT, 256); trigger(0); relief_pages("pack", 0);
        trigger(0); /* the courier must finish the handover before switching */
        press(DCP_START);
    } else if (!strcmp(step, "deliver")) {
        trigger(0); /* the restriction also survives a fresh process */
        hold(DCP_RIGHT, 136); hold(0, 80); shot("shelter-before");
        relief_pages("deliver", 0); hold(0, 80); shot("shelter-after");
        press(DCP_START);
    } else if (!strcmp(step, "file")) {
        hold(DCP_LEFT, 136); trigger(0); hold(DCP_RIGHT, 256);
        relief_pages("file", 0); press(DCP_A); /* a repeated report cannot pay twice */
        press(DCP_START);
    } else {
        CHECK(!strcmp(step, "epilogue") || !strcmp(step, "readonly"));
        if (!strcmp(step, "epilogue")) hold(DCP_LEFT, 120);
        relief_pages(step, 1);
        trigger(1); press(DCP_B); /* leaving the reopened note is read-only */
        if (!strcmp(step, "epilogue")) press(DCP_START);
    }
    unsigned stage = !strcmp(step, "cancel") ? 0 : !strcmp(step, "accept") ? 1 :
                     !strcmp(step, "pack") ? 2 : !strcmp(step, "deliver") ? 3 : 4;
    after = inspect(0xff, before.world.generation + (strcmp(step, "readonly") != 0));
    CHECK(after.relief.stage == stage);
    CHECK(after.relief.courier == (stage >= 2 ? 2 : 0));
    CHECK(after.relief.filer == (stage == 4 ? 1 : 0));
    CHECK(after.world.campaign.life.actor == (stage == 2 || stage == 3 ? 1u : 0u));
    CHECK(after.world.home.funds == before.world.home.funds +
          (before.relief.stage == HOOF_RELIEF_DELIVERED && stage == HOOF_RELIEF_FILED ? 20u : 0u));
    CHECK(after.collector == before.collector && after.analyst == before.analyst &&
          after.custodian == before.custodian && after.site == before.site);
    CHECK(!memcmp(after.field_signatures, before.field_signatures, sizeof(after.field_signatures)));
    CHECK(after.watch_signature == 2 && after.watch_confirmed == 1);
    CHECK(!memcmp(&after.score, &before.score, sizeof(after.score)));
    if (!strcmp(step, "readonly")) CHECK(writes == 0);
}
static void recovery(VmuVol *volume)
{
    uint8_t file[3*VMU_BLOCK];
    /* A fourth save must survive removal after any of the seven writes:
     * delete entry/FAT, payload x3, FAT, new directory entry. */
    for (int cut = 0; cut < 7; ++cut) {
        image_file(0);
        HoofSlice live = inspect(0xff, 3);
        writes_left = cut;
        CHECK(!dc_hoof_save(&io, &live) && live.world.generation == 3);
        writes_left = -1;
        CHECK(inspect(0xff, 3).analyst == 1);
    }
    image_file(0);
    CHECK(vmu_mount(volume, &io) == VMU_OK);
    int newest = vmu_find(volume, "HOOF0.VMS");
    CHECK(newest >= 0 && vmu_file_blocks(volume, newest) == 3);
    CHECK(vmu_read_blocks(volume, &io, newest, file, sizeof(file), 3) == VMU_OK);
    file[VMS_HDR_SIZE + VMS_ICON_SIZE] ^= 1; /* damage the latest checkpoint */
    CHECK(vmu_delete(volume, &io, newest) == VMU_OK);
    CHECK(vmu_write_file(volume, &io, "HOOF0.VMS", file, 3, NULL) == VMU_OK);
    HoofSlice older = inspect(0x1f, 2);
    newest = vmu_find(volume, "HOOF0.VMS");
    file[0x30] ^= 1; /* another VMS application now owns this filename */
    CHECK(vmu_delete(volume, &io, newest) == VMU_OK);
    CHECK(vmu_write_file(volume, &io, "HOOF0.VMS", file, 3, NULL) == VMU_OK);
    unsigned before = writes;
    CHECK(!dc_hoof_save(&io, &older) && writes == before);
}
int main(int argc, char **argv)
{
    NatOptions options = { .w = 320, .h = 240, .save_dir = ".", .seed = 1, .quiet = 1 };
    VmuVol volume;
    HoofSlice blank;
    CHECK(argc == 3);
    output = argv[2];
    nat_init(&options);
    memset(sentinel, 0xa7, sizeof(sentinel));
    CHECK(dc_hoof_load(NULL, &blank) == HOOF_SAVE_IO && !dc_hoof_save(NULL, &blank));
    if (!strcmp(argv[1], "guest") || !strcmp(argv[1], "retry")) {
        mounted = 0;
        hoof_game_init();
        CHECK(load_calls == 1);
        vmu_format_image(&card[0][0]);
        if (!strcmp(argv[1], "guest")) {
            press(DCP_A);
            CHECK(load_calls == 2 && !guest);
            press(DCP_B);
            CHECK(guest);
            mounted = 1;  /* inserting a card cannot persist a guest session */
            press(DCP_A); press(DCP_START);
            CHECK(rejected && writes == 0);
        } else {
            mounted = 1;
            press(DCP_A);
            CHECK(load_calls == 2);
            press(DCP_A); press(DCP_A); press(DCP_START);
            inspect(1, 1);
            CHECK(!guest && !rejected);
        }
        return 0;
    }
    if (!strcmp(argv[1], "collect")) {
        vmu_format_image(&card[0][0]);
        CHECK(vmu_mount(&volume, &io) == VMU_OK);
        CHECK(vmu_write_file(&volume, &io, "DOOMO0.SYS", sentinel, 1, NULL) == VMU_OK);
        CHECK(dc_hoof_load(&io, &blank) == HOOF_SAVE_EMPTY);
        hoof_game_init(); collect(); image_file(1);
    } else {
        image_file(0); hoof_game_init();
        if (!strcmp(argv[1], "finish")) { finish(); image_file(1); }
        else if (!strcmp(argv[1], "witnesses")) { witnesses(); image_file(1); }
        else if (!strncmp(argv[1], "relief-", 7)) { relief(argv[1] + 7); image_file(1); }
        else {
            CHECK(!strcmp(argv[1], "verify"));
            CHECK(inspect(0xff, 3).analyst == 1);
            press(DCP_A); press(DCP_B); shot("reloaded-notebook");
            CHECK(writes == 0 && vmu_mount(&volume, &io) == VMU_OK);
            recovery(&volume);
        }
    }
    CHECK(vmu_mount(&volume, &io) == VMU_OK);
    uint8_t restored[VMU_BLOCK];
    CHECK(vmu_read_blocks(&volume, &io, vmu_find(&volume, "DOOMO0.SYS"), restored, sizeof(restored), 1) == VMU_OK);
    CHECK(!memcmp(restored, sentinel, sizeof(sentinel)));
    printf("%u frames, peak %u primitives, %u dropped\n", ticks, dc2d_stats.prims_max, dc2d_stats.dropped);
    CHECK(dc2d_stats.dropped == 0);
    return 0;
}

/* Drive the disc's gameplay, mapped Maple input, PVR geometry and VMS
 * adapter. Only the physical display and the VMU block device are hosted. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
static void run_pad(DcPadRaw raw, int n)
{
    DcPadOut mapped;
    dc_pad_map(&raw, &mapped);
    while (n--) {
        ++ticks;
        plat_begin_frame();
        dc_hoof_frame(mapped.btn);
        plat_end_frame();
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
            if (y < 26 || y >= 452) CHECK(!memcmp(row + 3*x, rgb, 3));
            else if (memcmp(row + 3*x, rgb, 3)) ++varied;
        }
    }
    CHECK(varied > 20000);
    CHECK(snprintf(path, sizeof(path), "%s/%s.png", output, name) < (int)sizeof(path));
    CHECK(png_write_rgb(path, rgb, 640, 480));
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

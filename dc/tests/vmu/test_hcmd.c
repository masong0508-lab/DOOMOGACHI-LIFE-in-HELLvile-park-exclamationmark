/* Real Dreamcast mailbox commands, core inventory/save codec, vmusave.c
 * and the VMU filesystem. Only physical Maple/video/audio calls are hosted.
 * Two fresh processes write and reload an ordinary 128 KiB card image. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dc/maple/vmu.h>
#include <dc/vmufs.h>
#include "dc_plat.h"
#include "vmusave.h"
#include "../../../core/native/native.h"
#include "doomo/doomo.h"
#include "doomo/items.h"
#include "doomo/town.h"

#define CHECK(c) do { ++checks; if (!(c)) { fprintf(stderr, "%d: %s\n", __LINE__, #c); exit(1); } } while (0)
static unsigned checks, reads, writes;
static uint8_t card[256][VMU_BLOCK];
static maple_device_t device = { 0, 1 };
static int connected = 1, locked;
static maple_callback_t on_attach, on_detach;
static void *attach_user, *detach_user;
volatile DcMailbox dc_mailbox;
volatile uint32_t dc_vblanks;
uint32_t dc_frames;
int dc_nodraw;

maple_device_t *maple_enum_type(int index, uint32_t function)
{
    CHECK(index == 0 && function == MAPLE_FUNC_MEMCARD);
    return connected ? &device : NULL;
}
void maple_attach_callback(uint32_t function, maple_callback_t callback, void *user)
{
    CHECK(function == MAPLE_FUNC_MEMCARD);
    on_attach = callback; attach_user = user;
}
void maple_detach_callback(uint32_t function, maple_callback_t callback, void *user)
{
    CHECK(function == MAPLE_FUNC_MEMCARD);
    on_detach = callback; detach_user = user;
}
int vmu_block_read(maple_device_t *dev, uint16_t block, uint8_t *data)
{
    CHECK(dev == &device && block < 256 && locked);
    if (!connected) return -1;
    memcpy(data, card[block], VMU_BLOCK); ++reads;
    return 0;
}
int vmu_block_write(maple_device_t *dev, uint16_t block, const uint8_t *data)
{
    CHECK(dev == &device && block < 256 && locked);
    if (!connected) return -1;
    memcpy(card[block], data, VMU_BLOCK); ++writes;
    return 0;
}
void vmufs_mutex_lock(void) { CHECK(!locked); locked = 1; }
void vmufs_mutex_unlock(void) { CHECK(locked); locked = 0; }
void vmufs_dir_fill_time(vmu_dir_t *entry) { memset(entry->timestamp, 0, 8); }
void vid_waitvbl(void) { ++dc_vblanks; }
uint32_t dc_us(void) { return dc_vblanks * 16667; }
void dc_pacing_reset(void) {}
void dc_audio_stall(int on) { (void)on; }
void dc2d_side_begin(void) {}
void dc2d_side_end(void) {}
void dc_card_paint(const char *title, const char *line, int done, int total)
{ (void)title; (void)line; (void)done; (void)total; }
uint32_t dc_talk_hcmd(uint32_t arg, const char *name) { (void)arg; (void)name; return 0; }
void dc_talk_pump(uint32_t us_left) { (void)us_left; }
void dc_log(const char *line) { puts(line); }
void dc_logf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt); vprintf(fmt, ap); va_end(ap); putchar('\n');
}

static uint32_t command(uint32_t cmd, uint32_t arg, const char *name)
{
    memset((void *)dc_mailbox.name, 0, sizeof(dc_mailbox.name));
    if (name) {
        CHECK(strlen(name) < sizeof(dc_mailbox.name));
        memcpy((void *)dc_mailbox.name, name, strlen(name));
    }
    dc_mailbox.result = 0xdeadbeef;
    dc_mailbox.arg = arg;
    dc_mailbox.cmd = cmd;
    dc_harness_cmd();
    CHECK(!dc_mailbox.cmd && !locked);
    return dc_mailbox.result;
}
static void inventory(void)
{
    static const struct { const char *name; uint32_t result; } cases[] = {
        { "Cupcake", 8 }, { "1", 8 }, { "Soul Soup", 4 }, { "3", 4 },
        { "House Key", 2 }, { "39", 2 }, { "Boreagotchi Egg", 2 }, { "40", 2 },
        { "Rosary", 100 }, { "28", 100 }, { "Onigiri", 1 }, { "2", 1 },
        { "0", 0 }, { "999", 0 }, { "-1", 0 }, { "1x", 0 },
        { "cupcake", 0 }, { "No Such Item", 0 }, { "", 0 }
    };
    uint32_t crc = command(DC_HC_TOWN_CRC, 0, NULL);
    unsigned before_reads = reads, before_writes = writes;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        uint32_t result = command(DC_HC_ITEM_COUNT, 0, cases[i].name);
        if (result != cases[i].result)
            fprintf(stderr, "item %s: got %u, expected %u\n", cases[i].name, result, cases[i].result);
        CHECK(result == cases[i].result);
    }
    CHECK(command(DC_HC_TOWN_CRC, 0, NULL) == crc);
    CHECK(reads == before_reads && writes == before_writes);
}
static void image_file(const char *path, int writing)
{
    FILE *f = fopen(path, writing ? "wb" : "rb");
    CHECK(f != NULL);
    if (writing) CHECK(fwrite(card, sizeof(card), 1, f) == 1);
    else CHECK(fread(card, sizeof(card), 1, f) == 1 && fgetc(f) == EOF);
    CHECK(fclose(f) == 0);
}
static void unplug(void)
{
    CHECK(on_attach && on_detach);
    connected = 0; on_detach(&device, detach_user);
    CHECK(!command(DC_HC_EXISTS, 0, NULL));
    CHECK(!command(DC_HC_LOAD, 0, NULL));
    connected = 1; on_attach(&device, attach_user);
    CHECK(command(DC_HC_EXISTS, 0, NULL));
}
int main(int argc, char **argv)
{
    NatOptions options = { .w = 320, .h = 240, .save_dir = "/nonexistent/dc-hcmd", .seed = 0x5eed1234, .quiet = 1 };
    CHECK(argc == 3);
    nat_init(&options);
    if (!strcmp(argv[1], "write")) vmu_format_image(&card[0][0]);
    else { CHECK(!strcmp(argv[1], "read")); image_file(argv[2], 0); }
    dc_vmu_init();
    doomo_init();
    if (!strcmp(argv[1], "write")) {
        town_new(TOWN_STORY, 1234, TOWN_POP_PREMADE);
        for (int item = 1; item < ITEM_COUNT; ++item) inv_take(item, inv_count(item));
        inv_add(ITEM_CUPCAKE, 7); inv_add(ITEM_SOUL_SOUP, 3);
        inv_add(ITEM_HOUSE_KEY, 1); inv_add(ITEM_DOOMOGACHI_EGG, 1); inv_add(ITEM_ROSARY, 99);
        inventory();
        CHECK(command(DC_HC_SAVE, 0, NULL));
        CHECK(command(DC_HC_EXISTS, 0, NULL) && command(DC_HC_VERIFY, 0, NULL));
        inv_take(ITEM_CUPCAKE, 7); inv_add(ITEM_SOUL_SOUP, 9);
        CHECK(command(DC_HC_ITEM_COUNT, 0, "Cupcake") == 1);
        CHECK(command(DC_HC_LOAD, 0, NULL));
        inventory();
        image_file(argv[2], 1);
    } else {
        unsigned before = writes;
        CHECK(command(DC_HC_EXISTS, 0, NULL) && command(DC_HC_VERIFY, 0, NULL));
        CHECK(command(DC_HC_LOAD, 0, NULL));
        inventory();
        unplug();
        CHECK(command(DC_HC_LOAD, 0, NULL));
        inventory();
        CHECK(writes == before);
    }
    printf("test_hcmd %s: %u checks, inventory queries and VMU persistence passed\n", argv[1], checks);
    return 0;
}

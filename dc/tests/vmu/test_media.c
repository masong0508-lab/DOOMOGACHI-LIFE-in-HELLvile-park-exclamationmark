/* Actual original-game VMU adapter and filesystem over two simulated cards.
 * Only Maple, display/audio and decorative save artwork are hosted. A card
 * can be replaced with the same Maple pointer at discovery, lock acquisition,
 * or after any physical block. No game save codec is substituted. */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <dc/maple/vmu.h>
#include <dc/vmufs.h>
#include "dc_plat.h"
#include "vmusave.h"
#include "doomo/save.h"
#include "doomo/plat_ext.h"
#include "doomo/scene.h"

enum { CARD_BYTES = 256 * VMU_BLOCK, PAYLOAD = 128, CONFIG_BYTES = 16 };
enum { CUT_NONE, CUT_ENUM, CUT_LOCK, CUT_READ, CUT_WRITE };
static unsigned checks, failures, reads, writes, cut_at, cut_seen;
static int connected = 1, active, locked, cut_kind, cut_disconnect;
static uint8_t cards[2][CARD_BYTES], seeds[2][CARD_BYTES];
static maple_device_t device = { 0, 1 };
static maple_callback_t on_attach, on_detach;
static void *attach_user, *detach_user;
static uint8_t old_data[PAYLOAD], other_data[PAYLOAD], next_data[PAYLOAD];
static uint8_t old_cfg[CONFIG_BYTES], other_cfg[CONFIG_BYTES], next_cfg[CONFIG_BYTES];
volatile DcMailbox dc_mailbox;
volatile uint32_t dc_vblanks;
uint32_t dc_frames;
int dc_nodraw;

#define CHECK(c) do { ++checks; if (!(c)) { ++failures; \
    fprintf(stderr, "%d: %s (cut %d/%u, reads %u, writes %u)\n", \
            __LINE__, #c, cut_kind, cut_at, reads, writes); } } while (0)

static void changed(int card)
{
    if (on_detach) on_detach(&device, detach_user);
    active = card;
    if (on_attach) on_attach(&device, attach_user);
}

static void maybe_cut(int kind)
{
    if (cut_kind == kind && ++cut_seen == cut_at) {
        cut_kind = CUT_NONE;
        if (cut_disconnect) {
            connected = 0;
            if (on_detach) on_detach(&device, detach_user);
        } else changed(1);             /* same pointer, different physical card */
    }
}

maple_device_t *maple_enum_type(int index, uint32_t function)
{
    CHECK(index == 0 && function == MAPLE_FUNC_MEMCARD);
    maybe_cut(CUT_ENUM);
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
    if (!connected || !locked || block >= 256) return -1;
    memcpy(data, cards[active] + block * VMU_BLOCK, VMU_BLOCK);
    ++reads;
    maybe_cut(CUT_READ);
    return 0;
}
int vmu_block_write(maple_device_t *dev, uint16_t block, const uint8_t *data)
{
    CHECK(dev == &device && block < 256 && locked);
    if (!connected || !locked || block >= 256) return -1;
    memcpy(cards[active] + block * VMU_BLOCK, data, VMU_BLOCK);
    ++writes;
    maybe_cut(CUT_WRITE);
    return 0;
}
void vmufs_mutex_lock(void)
{
    CHECK(!locked); locked = 1;
    maybe_cut(CUT_LOCK);
}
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
void dc_log(const char *line) { (void)line; }
void dc_logf(const char *format, ...) { (void)format; }
const DoomoScene *scene_top(void) { return NULL; }
uint32_t save_slot_max(int slot)
{ return slot ? DOOMO_SAVE_SLOT1_MAX : DOOMO_SAVE_SLOT0_MAX; }
int dc_vmu_pet_form(void) { return -1; }
const char *dc_vmu_desc_long(int slot) { (void)slot; return "VMU media test"; }
void dc_vmu_icon(int form, uint16_t pal[16], uint8_t icon[DC_VMU_FRAMES * VMS_ICON_SIZE])
{
    (void)form; memset(pal, 0, 16 * sizeof(*pal));
    memset(icon, 0, DC_VMU_FRAMES * VMS_ICON_SIZE);
}
void dc_vmu_eyecatch(int form, uint16_t pal[16], uint8_t ec[VMS_EC16_SIZE - 32])
{
    (void)form; memset(pal, 0, 16 * sizeof(*pal));
    memset(ec, 0, VMS_EC16_SIZE - 32);
}

static void flush_settings(void)
{
    dc_frames += 150;
    dc_vmu_poll();
    CHECK(!locked);
}

static void restore(void)
{
    uint8_t peek[48];
    uint32_t size = 0;
    CHECK(!locked);
    cut_kind = CUT_NONE; cut_seen = 0; connected = 1;
    memcpy(cards, seeds, sizeof(cards));
    changed(0);
    CHECK(plat_save_read(0, peek, sizeof(peek), &size));
    CHECK(size == sizeof(peek) && !memcmp(peek, old_data, size));
    reads = writes = 0;
}

static void arm(int kind, unsigned at)
{ cut_kind = kind; cut_at = at; cut_seen = 0; }

static void replacement_untouched(void)
{
    uint8_t data[PAYLOAD], config[CONFIG_BYTES];
    uint32_t size = 0;
    CHECK(active == 1 && !locked && cut_kind == CUT_NONE);
    CHECK(!memcmp(cards[1], seeds[1], CARD_BYTES));
    CHECK(plat_save_read(0, data, sizeof(data), &size));
    CHECK(size == PAYLOAD && !memcmp(data, other_data, PAYLOAD));
    CHECK(plat_config_read(config, sizeof(config)) == CONFIG_BYTES);
    CHECK(!memcmp(config, other_cfg, CONFIG_BYTES));
}

static int operation(int op)
{
    uint8_t data[PAYLOAD];
    uint32_t size = 0;
    if (op == 0) return plat_save_write(0, next_data, sizeof(next_data));
    if (op == 1) return plat_save_read(0, data, sizeof(data), &size);
    return plat_save_erase(0);
}

static void interrupted_operations(void)
{
    for (int op = 0; op < 3; ++op) {
        unsigned normal_reads, normal_writes;
        restore();
        CHECK(operation(op));
        normal_reads = reads; normal_writes = writes;
        for (int kind = CUT_ENUM; kind <= CUT_WRITE; ++kind) {
            unsigned count = kind == CUT_READ ? normal_reads :
                             kind == CUT_WRITE ? normal_writes : 1;
            for (unsigned at = 1; at <= count; ++at) {
                restore(); arm(kind, at);
                CHECK(!operation(op));
                replacement_untouched();
                if (op != 2) {
                    /* The original card still has a complete old or new
                     * checkpoint; its existing .NEW recovery is retained. */
                    uint8_t data[PAYLOAD]; uint32_t size = 0;
                    changed(0);
                    CHECK(plat_save_read(0, data, sizeof(data), &size));
                    CHECK(size == PAYLOAD && (!memcmp(data, old_data, PAYLOAD) ||
                                              !memcmp(data, next_data, PAYLOAD)));
                }
            }
        }
    }
}

static void queued_settings(void)
{
    uint8_t data[CONFIG_BYTES];
    restore();
    CHECK(plat_config_write(next_cfg, sizeof(next_cfg)));
    CHECK(plat_config_read(data, sizeof(data)) == CONFIG_BYTES);
    CHECK(!memcmp(data, next_cfg, CONFIG_BYTES));
    CHECK(reads == 0 && writes == 0);
    changed(1);
    flush_settings();
    CHECK(writes == 0);
    replacement_untouched();

    /* Even the same device/address after reinsertion is a new media epoch. */
    restore();
    CHECK(plat_config_write(next_cfg, sizeof(next_cfg)));
    changed(0);
    flush_settings();
    CHECK(writes == 0 && !memcmp(cards[0], seeds[0], CARD_BYTES));
    CHECK(plat_config_read(data, sizeof(data)) == CONFIG_BYTES);
    CHECK(!memcmp(data, old_cfg, CONFIG_BYTES));

    restore();
    CHECK(plat_config_write(next_cfg, sizeof(next_cfg)));
    arm(CUT_LOCK, 1);
    flush_settings();
    replacement_untouched();

    restore();
    CHECK(plat_config_write(next_cfg, sizeof(next_cfg)));
    flush_settings();
    CHECK(writes > 0);
    changed(0);
    CHECK(plat_config_read(data, sizeof(data)) == CONFIG_BYTES);
    CHECK(!memcmp(data, next_cfg, CONFIG_BYTES));
}

static void discovery_during_cached_peek(void)
{
    uint8_t peek[48]; uint32_t size = 0;
    restore(); arm(CUT_ENUM, 1);
    CHECK(!plat_save_read(0, peek, sizeof(peek), &size));
    replacement_untouched();
}

static void boot_removal(void)
{
    /* The formatted empty card needs15 mount reads. Removing it at any
     * one of them must leave no held mutex and must permit later recovery. */
    for (unsigned at = 1; at <= 15; ++at) {
        connected = 1; active = 0; cut_kind = CUT_NONE;
        vmu_format_image(cards[0]);
        changed(0);
        reads = writes = 0;
        cut_disconnect = 1;
        arm(CUT_READ, at);
        dc_vmu_init();
        CHECK(!connected && !locked && cut_kind == CUT_NONE);
        CHECK(reads == at && writes == 0);
        cut_disconnect = 0;
        connected = 1; changed(0);
        dc_vmu_init();
        CHECK(!locked && reads == at + 15 && writes == 0);
    }
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "boot-removal")) {
        boot_removal();
        printf("test_media boot-removal: %u checks, %u failures\n", checks, failures);
        return failures ? 1 : 0;
    }
    CHECK(argc == 1);
    memset(old_data, 0x31, sizeof(old_data));
    memset(other_data, 0x72, sizeof(other_data));
    memset(next_data, 0xb4, sizeof(next_data));
    memset(old_cfg, 0x19, sizeof(old_cfg));
    memset(other_cfg, 0x29, sizeof(other_cfg));
    memset(next_cfg, 0x39, sizeof(next_cfg));
    for (int card = 0; card < 2; ++card) vmu_format_image(cards[card]);
    dc_vmu_init();
    for (int card = 0; card < 2; ++card) {
        changed(card);
        CHECK(plat_save_write(0, card ? other_data : old_data, PAYLOAD));
        CHECK(plat_config_write(card ? other_cfg : old_cfg, CONFIG_BYTES));
        flush_settings();
    }
    memcpy(seeds, cards, sizeof(seeds));
    interrupted_operations();
    queued_settings();
    discovery_during_cached_peek();
    printf("test_media: %u checks, %u failures; original VMU media boundaries and queued settings\n",
           checks, failures);
    return failures ? 1 : 0;
}

/* Real Hoof console/card adapters over a counted Maple block device.
 * Physical services and a fixed cosmetic icon are hosted; the journal,
 * wire codec, VMS packaging, block scans and readback are the real code. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dc/maple/vmu.h>
#include <dc/vmufs.h>
#include "dc_plat.h"
#include "hoof_dc.h"
#include "hoof_platform.h"
#include "vmusave.h"
#include "card.h"

#define CHECK(c) do { ++checks; if (!(c)) { \
    fprintf(stderr, "%d: %s\n", __LINE__, #c); exit(1); \
} } while (0)

enum { CARD_BLOCKS = 256, FILE_BYTES = 3 * VMU_BLOCK };
enum { EVENT_NONE, EVENT_REMOVE, EVENT_REPLACE, EVENT_OTHER };
static unsigned checks, reads, metadata_reads, data_reads, writes, read_calls, write_calls;
static unsigned fail_read, fail_write, corrupt_read, corrupt_write, event_read, event_write;
static unsigned reads_before_write, reads_after_write, alternate_reads, alternate_writes;
static uint8_t images[2][CARD_BLOCKS][VMU_BLOCK], base_image[CARD_BLOCKS][VMU_BLOCK];
static uint8_t expected_image[CARD_BLOCKS][VMU_BLOCK], empty_image[CARD_BLOCKS][VMU_BLOCK];
static uint8_t base_active[FILE_BYTES], sentinel[VMU_BLOCK];
static maple_device_t devices[2] = { { 0, 1 }, { 1, 1 } };
static int device_media[2] = { 0, 1 }, selected, connected = 1, locked;
static int event_kind, event_lock;
static maple_callback_t on_attach, on_detach;
static void *attach_user, *detach_user;
static HoofSlice base_state;
uint32_t dc_frames;

maple_device_t *maple_enum_type(int index, uint32_t function)
{
    CHECK(index == 0 && function == MAPLE_FUNC_MEMCARD);
    return connected ? &devices[selected] : NULL;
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
static void media_event(int kind)
{
    CHECK(on_attach && on_detach);
    connected = 0;
    on_detach(&devices[selected], detach_user);
    if (kind == EVENT_REMOVE) return;
    if (kind == EVENT_OTHER) selected = 1;
    else { CHECK(kind == EVENT_REPLACE); device_media[selected] = 1; }
    connected = 1;
    on_attach(&devices[selected], attach_user);
}
int vmu_block_read(maple_device_t *dev, uint16_t block, uint8_t *data)
{
    CHECK(dev == &devices[selected] && block < CARD_BLOCKS && locked);
    ++read_calls;
    if (!connected) return -1;
    if (read_calls == fail_read) return -1;
    memcpy(data, images[device_media[selected]][block], VMU_BLOCK);
    ++reads;
    if (block >= 200) ++metadata_reads;
    else ++data_reads;
    if (writes) ++reads_after_write;
    else ++reads_before_write;
    if (read_calls == corrupt_read) data[7] ^= 0x80;
    if (read_calls == event_read) media_event(event_kind);
    return 0;
}
int vmu_block_write(maple_device_t *dev, uint16_t block, const uint8_t *data)
{
    CHECK(dev == &devices[selected] && block < CARD_BLOCKS && locked);
    ++write_calls;
    if (!connected) return -1;
    if (write_calls == fail_write) return -1;
    memcpy(images[device_media[selected]][block], data, VMU_BLOCK);
    ++writes;
    if (write_calls == corrupt_write) images[device_media[selected]][block][7] ^= 0x80;
    if (write_calls == event_write) media_event(event_kind);
    return 0;
}
void vmufs_mutex_lock(void)
{
    CHECK(!locked); locked = 1;
    if (event_lock) { event_lock = 0; media_event(event_kind); }
}
void vmufs_mutex_unlock(void) { CHECK(locked); locked = 0; }
void dc_audio_stall(int on) { (void)on; }
void dc_pacing_reset(void) {}
void dc_vmu_icon(int form, uint16_t palette[16], uint8_t icons[DC_VMU_FRAMES * VMS_ICON_SIZE])
{
    CHECK(form == -1);
    for (unsigned i = 0; i < 16; ++i) palette[i] = (uint16_t)(0xf000u + i);
    for (unsigned i = 0; i < DC_VMU_FRAMES * VMS_ICON_SIZE; ++i) icons[i] = (uint8_t)i;
}
void dc_log(const char *line) { puts(line); }
void dc_logf(const char *format, ...)
{
    va_list ap;
    va_start(ap, format); vprintf(format, ap); va_end(ap); putchar('\n');
}

static void reset_counts(void)
{
    reads = metadata_reads = data_reads = writes = 0;
    read_calls = write_calls = reads_before_write = reads_after_write = 0;
}

static void reset_faults(void)
{
    fail_read = fail_write = corrupt_read = corrupt_write = event_read = event_write = 0;
    event_kind = EVENT_NONE; event_lock = 0;
}

/* Offline fixture/inspection I/O does not count as a console transaction. */
static int fixture_read(void *ctx, int block, uint8_t *data)
{
    CHECK(block >= 0 && block < CARD_BLOCKS);
    memcpy(data, (uint8_t *)ctx + block * VMU_BLOCK, VMU_BLOCK);
    return 0;
}
static int fixture_write(void *ctx, int block, const uint8_t *data)
{
    CHECK(block >= 0 && block < CARD_BLOCKS);
    memcpy((uint8_t *)ctx + block * VMU_BLOCK, data, VMU_BLOCK);
    return 0;
}

static void read_file(uint8_t *image, const char *name, uint8_t *out, unsigned blocks)
{
    VmuVol vol;
    VmuIo io = { fixture_read, fixture_write, NULL, image };
    CHECK(vmu_mount(&vol, &io) == VMU_OK);
    int idx = vmu_find(&vol, name);
    CHECK(idx >= 0 && vmu_file_blocks(&vol, idx) == (int)blocks);
    CHECK(vmu_read_blocks(&vol, &io, idx, out, blocks * VMU_BLOCK, (int)blocks) == VMU_OK);
}

static unsigned first_block(uint8_t *image, const char *name)
{
    VmuVol vol;
    VmuIo io = { fixture_read, fixture_write, NULL, image };
    CHECK(vmu_mount(&vol, &io) == VMU_OK);
    int idx = vmu_find(&vol, name);
    CHECK(idx >= 0);
    const uint8_t *entry = vol.dir + idx * 32;
    return (unsigned)entry[2] | ((unsigned)entry[3] << 8);
}

static void same_state(const HoofSlice *a, const HoofSlice *b)
{
    uint8_t wa[HOOF_SLICE_WIRE], wb[HOOF_SLICE_WIRE];
    CHECK(hoof_slice_encode(a, a->world.generation, wa, sizeof(wa)));
    CHECK(hoof_slice_encode(b, b->world.generation, wb, sizeof(wb)));
    CHECK(!memcmp(wa, wb, sizeof(wa)));
}

static void prior_and_sentinel(void)
{
    uint8_t data[FILE_BYTES];
    read_file(&images[0][0][0], "HOOF0.VMS", data, 3);
    CHECK(!memcmp(data, base_active, sizeof(base_active)));
    read_file(&images[0][0][0], "DOOMO0.SYS", data, 1);
    CHECK(!memcmp(data, sentinel, sizeof(sentinel)));
}

static void restore_base(void)
{
    CHECK(!locked);
    reset_faults();
    selected = 0; connected = 1; device_media[0] = 0; device_media[1] = 1;
    memcpy(images[0], base_image, sizeof(base_image));
    memcpy(images[1], empty_image, sizeof(empty_image));
    dc_hoof_cache_forget();
    reset_counts();
}

static void warm_base(void)
{
    HoofSlice loaded;
    restore_base();
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_LOADED);
    CHECK(metadata_reads == 15 && data_reads == 6 && !writes);
    same_state(&loaded, &base_state);
    reset_counts();
}

static HoofSlice proposed(void)
{
    HoofSlice live = base_state;
    live.world.home.funds += 7;
    CHECK(hoof_slice_valid(&live));
    return live;
}

static void cold_recover(const HoofSlice *expected)
{
    HoofSlice loaded;
    reset_faults(); reset_counts();
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_LOADED);
    CHECK(metadata_reads == 15 && !writes);
    same_state(&loaded, expected);
    prior_and_sentinel();
}

static void baseline_and_equivalence(void)
{
    HoofSlice live, loaded;
    VmuVol vol;
    VmuIo io = { fixture_read, fixture_write, NULL, images[0] };
    vmu_format_image(&images[0][0][0]);
    for (unsigned i = 0; i < sizeof(sentinel); ++i) sentinel[i] = (uint8_t)(i * 13u + 3u);
    CHECK(vmu_mount(&vol, &io) == VMU_OK);
    CHECK(vmu_write_file(&vol, &io, "DOOMO0.SYS", sentinel, 1, NULL) == VMU_OK);
    memcpy(empty_image, images[0], sizeof(empty_image));
    hoof_slice_new(&live);
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_EMPTY);
    CHECK(hoof_platform_save(&live) && live.world.generation == 1);
    CHECK(hoof_platform_save(&live) && live.world.generation == 2);
    reset_counts();
    CHECK(hoof_platform_save(&live) && live.world.generation == 3);
    printf("uncached two-bank save: %u reads (%u metadata + %u data), %u writes\n",
           reads, metadata_reads, data_reads, writes);
    CHECK(reads == 24 && metadata_reads == 15 && data_reads == 9 && writes == 7);
    CHECK(reads_before_write == 21 && reads_after_write == 3);
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_LOADED);
    same_state(&live, &loaded);
    base_state = live;
    memcpy(base_image, images[0], sizeof(base_image));
    read_file(&images[0][0][0], "HOOF0.VMS", base_active, 3);
    live = proposed();
    reset_counts();
    CHECK(hoof_platform_save(&live));
    CHECK(reads == 24 && writes == 7);
    memcpy(expected_image, images[0], sizeof(expected_image));

    dc_hoof_card_init();
    CHECK(on_attach && on_detach);
    warm_base();
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_LOADED);
    CHECK(reads == 6 && !metadata_reads && !writes);
    same_state(&loaded, &base_state);
    live = proposed();
    reset_counts();
    CHECK(hoof_platform_save(&live) && live.world.generation == 4);
    printf("cached two-bank save: %u reads (%u metadata + %u data), %u writes\n",
           reads, metadata_reads, data_reads, writes);
    CHECK(reads == 9 && !metadata_reads && data_reads == 9 && writes == 7);
    CHECK(reads_before_write == 6 && reads_after_write == 3);
    CHECK(!memcmp(images[0], expected_image, sizeof(expected_image)));
    prior_and_sentinel();
    reset_counts();
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_LOADED && reads == 6);
    same_state(&live, &loaded);

    restore_base();
    memcpy(images[0], empty_image, sizeof(empty_image));
    hoof_slice_new(&live);
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_EMPTY && metadata_reads == 15);
    reset_counts();
    CHECK(hoof_platform_save(&live) && live.world.generation == 1);
    CHECK(reads == 3 && reads_after_write == 3 && writes == 5);
    reset_counts();
    CHECK(hoof_platform_save(&live) && live.world.generation == 2);
    CHECK(reads == 6 && reads_before_write == 3 && reads_after_write == 3 && writes == 5);
    puts("cache parity: full card bytes identical; first/second-bank readback retained");
}

static void io_failures(void)
{
    HoofSlice live, before, loaded, expected;
    for (unsigned cut = 1; cut <= 15; ++cut) {
        restore_base(); fail_read = cut;
        loaded = base_state; before = loaded;
        CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_IO);
        CHECK(read_calls == cut && !writes && !memcmp(&loaded, &before, sizeof(loaded)));
        cold_recover(&base_state);
    }
    restore_base(); images[0][VMU_ROOT_BLOCK][0] = 0;
    live = proposed(); before = live;
    CHECK(!hoof_platform_save(&live) && read_calls == 1 && !writes);
    CHECK(!memcmp(&live, &before, sizeof(live)));
    images[0][VMU_ROOT_BLOCK][0] = 0x55;
    cold_recover(&base_state);
    for (unsigned cut = 1; cut <= 6; ++cut) {
        warm_base(); fail_read = cut;
        loaded = base_state; before = loaded;
        CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_IO);
        CHECK(read_calls == cut && !writes && !memcmp(&loaded, &before, sizeof(loaded)));
        cold_recover(&base_state);
    }
    for (unsigned cut = 1; cut <= 7; ++cut) {
        warm_base(); live = proposed(); before = live; fail_write = cut;
        CHECK(!hoof_platform_save(&live));
        CHECK(write_calls == cut && writes == cut - 1 && !memcmp(&live, &before, sizeof(live)));
        cold_recover(&base_state);
        /* Loads must never repair media. On the next explicit save, even
         * a cut after unpublishing the old bank (2) or publishing the new
         * FAT (7) must converge to the clean, byte-identical card. */
        reset_counts();
        CHECK(hoof_platform_save(&live));
        CHECK(!memcmp(images[0], expected_image, sizeof(expected_image)));
        CHECK(metadata_reads == (cut == 2 || cut == 7 ? 15u : 0u));
    }
    for (unsigned cut = 7; cut <= 9; ++cut) {
        for (int corrupt = 0; corrupt < 2; ++corrupt) {
            warm_base(); live = proposed(); before = live;
            if (corrupt) corrupt_read = cut;
            else fail_read = cut;
            CHECK(!hoof_platform_save(&live));
            CHECK(!memcmp(&live, &before, sizeof(live)) && writes == 7);
            if (!corrupt) CHECK(read_calls == cut);
            /* All writes completed; a later cold load may legitimately
             * recover that complete newer bank after a readback error. */
            expected = before; expected.world.generation = 4;
            cold_recover(&expected);
        }
    }
    for (unsigned block = 3; block <= 5; ++block) {
        warm_base(); live = proposed(); before = live; corrupt_write = block;
        CHECK(!hoof_platform_save(&live));
        CHECK(!memcmp(&live, &before, sizeof(live)) && writes == 7);
        cold_recover(&base_state);
    }
    warm_base(); live = proposed(); live.world.generation = 2; before = live;
    CHECK(!hoof_platform_save(&live) && !writes);
    CHECK(!memcmp(&live, &before, sizeof(live)));
    cold_recover(&base_state);
    puts("fault recovery: invalid root, 15 mount reads, 6 bank reads, 7 writes and all 3 readback blocks checked");
}

/* Leave a fully committed FAT with an unpublished inactive bank. */
static HoofSlice interrupted_bank(void)
{
    HoofSlice live = proposed();
    warm_base();
    fail_write = 7;
    CHECK(!hoof_platform_save(&live));
    cold_recover(&base_state);
    reset_counts();
    return live;
}

static void retry_interrupted(void)
{
    /* The active bank reads first, then the stranded bank, then the root,
     * directory and FAT are rechecked. Fail each recovery read or swap the
     * physical card. The first write is the recovery FAT itself. */
    uint8_t interrupted[sizeof(base_image)];
    HoofSlice live, before;
    for (int swap = 0; swap <= 1; ++swap) {
        for (unsigned cut = 4; cut <= 22; ++cut) {
            live = interrupted_bank(); before = live;
            memcpy(interrupted, images[0], sizeof(interrupted));
            if (swap) {
                event_kind = EVENT_REPLACE;
                if (cut == 22) event_write = 1;
                else event_read = cut;
            } else if (cut == 22) fail_write = 1;
            else fail_read = cut;
            CHECK(!hoof_platform_save(&live));
            CHECK(!memcmp(&live, &before, sizeof(live)) && !locked);
            CHECK(!memcmp(images[1], empty_image, sizeof(empty_image)));
            CHECK(writes == (unsigned)(swap && cut == 22));
            if (!writes) CHECK(!memcmp(images[0], interrupted, sizeof(interrupted)));
            device_media[0] = 0;
            cold_recover(&base_state);
            CHECK(hoof_platform_save(&live) && live.world.generation == 4);
            CHECK(!memcmp(images[0], expected_image, sizeof(expected_image)));
        }
    }
    /* A stale cached mount must never free a now-referenced chain. */
    live = interrupted_bank();
    memcpy(images[0], expected_image, sizeof(expected_image));
    CHECK(!hoof_platform_save(&live) && !writes);
    CHECK(!memcmp(images[0], expected_image, sizeof(expected_image)));
    /* A warm-cache recovery must stop if any metadata re-read disagrees. */
    for (unsigned cut = 7; cut <= 21; ++cut) {
        live = interrupted_bank(); corrupt_read = cut;
        CHECK(!hoof_platform_save(&live) && !writes);
        cold_recover(&base_state);
    }
    puts("Hoof retry: both orphan windows recovered; 18 reads and FAT commit faulted and swapped");
}

static void damaged_inactive_bank(void)
{
    uint8_t before[sizeof(base_image)];
    VmuVol vol;
    VmuIo io = { fixture_read, fixture_write, NULL, images[0] };
    for (int fixture = 0; fixture < 4; ++fixture) {
        HoofSlice live = proposed(), prior = live;
        restore_base();
        CHECK(vmu_mount(&vol, &io) == VMU_OK);
        int idx = vmu_find(&vol, "HOOF1.VMS");
        unsigned first = first_block(&images[0][0][0], "HOOF1.VMS");
        unsigned active = first_block(&images[0][0][0], "HOOF0.VMS");
        uint8_t *fat = images[0][vol.fat_loc], *dir = images[0][vol.dir_loc];
        CHECK(idx >= 0 && idx < 3);
        switch (fixture) {
        case 0: /* inactive bank tail points into the active bank */
            fat[(first - 2) * 2] = (uint8_t)active;
            fat[(first - 2) * 2 + 1] = 0;
            break;
        case 1: fat[0] = (uint8_t)(first - 1); fat[1] = 0; break;
        case 2: dir[96] = 0xcc; dir[98] = (uint8_t)first; break;
        case 3: dir[idx * 32 + 24] = 0; break;
        }
        memcpy(before, images[0], sizeof(before));
        CHECK(!hoof_platform_save(&live) && !writes);
        CHECK(!memcmp(&live, &prior, sizeof(live)));
        CHECK(!memcmp(images[0], before, sizeof(before)));
        prior_and_sentinel();
    }
    puts("Hoof deletion: damaged, shared and zero-length inactive banks protected");
}

static void changed_media(void)
{
    HoofSlice live, before, loaded;
    warm_base(); live = proposed(); before = live;
    media_event(EVENT_REMOVE);
    CHECK(!hoof_platform_save(&live) && !reads && !writes);
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_IO && !reads);
    CHECK(!memcmp(&live, &before, sizeof(live)));
    connected = 1; on_attach(&devices[selected], attach_user);
    cold_recover(&base_state);

    /* An unplug/replug may reuse exactly the same KOS device address. */
    warm_base(); media_event(EVENT_REPLACE);
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_EMPTY);
    CHECK(metadata_reads == 15 && !data_reads && !writes);
    live = proposed(); before = live;
    CHECK(!hoof_platform_save(&live) && !writes);
    CHECK(!memcmp(&live, &before, sizeof(live)));
    CHECK(!memcmp(images[1], empty_image, sizeof(empty_image)));
    prior_and_sentinel();

    /* Pointer identity also invalidates even if no callback was observed. */
    warm_base(); selected = 1;
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_EMPTY);
    CHECK(metadata_reads == 15 && !data_reads && !writes);

    for (int corrupt = 0; corrupt < 2; ++corrupt) {
        warm_base(); memcpy(images[1], base_image, sizeof(base_image));
        unsigned first = first_block(&images[1][0][0], "HOOF0.VMS");
        if (corrupt) {
            images[1][first][7] ^= 1;
            first = first_block(&images[1][0][0], "HOOF1.VMS");
            images[1][first][7] ^= 1;
        } else images[1][first][0x30] = 'X';
        uint8_t protected_image[CARD_BLOCKS][VMU_BLOCK];
        memcpy(protected_image, images[1], sizeof(protected_image));
        media_event(EVENT_REPLACE);
        loaded = base_state; before = loaded;
        CHECK(hoof_platform_load(&loaded) == (corrupt ? HOOF_SAVE_CORRUPT : HOOF_SAVE_FOREIGN));
        CHECK(metadata_reads == 15 && !writes && !memcmp(&loaded, &before, sizeof(loaded)));
        reset_counts(); live = proposed(); before = live;
        CHECK(!hoof_platform_save(&live) && metadata_reads == 15 && !writes);
        CHECK(!memcmp(&live, &before, sizeof(live)));
        CHECK(!memcmp(images[1], protected_image, sizeof(protected_image)));
        prior_and_sentinel();
    }

    /* Metadata reuse never bypasses an application-ID check in the bank. */
    warm_base();
    unsigned first = first_block(&images[0][0][0], "HOOF1.VMS");
    images[0][first][0x30] = 'X';
    live = proposed(); before = live;
    CHECK(!hoof_platform_save(&live) && !metadata_reads && !writes);
    CHECK(!memcmp(&live, &before, sizeof(live)));
    reset_counts();
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_FOREIGN && metadata_reads == 15);
    puts("media changes: removal, same-pointer reattach, device swap, empty/foreign/corrupt media protected");
}

static void interrupted_epoch(void)
{
    HoofSlice live, before, loaded;
    for (unsigned cut = 1; cut <= 9; ++cut) {
        warm_base(); live = proposed(); before = live;
        event_kind = EVENT_REPLACE; event_read = cut;
        CHECK(!hoof_platform_save(&live));
        CHECK(read_calls == cut && writes == (cut <= 6 ? 0u : 7u));
        CHECK(!memcmp(&live, &before, sizeof(live)));
        CHECK(!memcmp(images[1], empty_image, sizeof(empty_image)));
        prior_and_sentinel();
        reset_faults(); reset_counts();
        CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_EMPTY && metadata_reads == 15);
    }
    for (unsigned cut = 1; cut <= 7; ++cut) {
        warm_base(); live = proposed(); before = live;
        event_kind = EVENT_REPLACE; event_write = cut;
        CHECK(!hoof_platform_save(&live));
        CHECK(write_calls == cut && reads == 6 && writes == cut);
        CHECK(!memcmp(&live, &before, sizeof(live)));
        CHECK(!memcmp(images[1], empty_image, sizeof(empty_image)));
        prior_and_sentinel();
        reset_faults(); reset_counts();
        CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_EMPTY && metadata_reads == 15);
    }
    for (int kind = EVENT_REMOVE; kind <= EVENT_OTHER; ++kind) {
        warm_base(); live = proposed(); before = live;
        event_kind = kind; event_lock = 1;
        CHECK(!hoof_platform_save(&live) && !read_calls && !write_calls);
        CHECK(!memcmp(&live, &before, sizeof(live)));
        CHECK(!memcmp(images[1], empty_image, sizeof(empty_image)));
        prior_and_sentinel();
    }
    restore_base(); event_kind = EVENT_REPLACE; event_read = 1;
    loaded = base_state; before = loaded;
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_IO && read_calls == 1);
    CHECK(!memcmp(&loaded, &before, sizeof(loaded)));
    reset_faults(); reset_counts();
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_EMPTY && metadata_reads == 15);
    puts("epoch guards: changed media aborts at every bank/readback read and write; replacement card untouched");
}

static int direct_read(void *ctx, int block, uint8_t *data)
{
    return vmu_block_read(ctx, (uint16_t)block, data) != 0;
}
static int direct_write(void *ctx, int block, const uint8_t *data)
{
    return vmu_block_write(ctx, (uint16_t)block, data) != 0;
}
static int alternate_read(void *ctx, int block, uint8_t *data)
{
    ++alternate_reads;
    return direct_read(ctx, block, data);
}
static int alternate_write(void *ctx, int block, const uint8_t *data)
{
    ++alternate_writes;
    return direct_write(ctx, block, data);
}

static void adapter_identity(void)
{
    HoofSlice live, loaded;
    VmuIo io = { direct_read, direct_write, NULL, &devices[0] }, other;
    restore_base();
    vmufs_mutex_lock();
    CHECK(dc_hoof_load(&io, &loaded) == HOOF_SAVE_LOADED && metadata_reads == 15);
    reset_counts(); other = io;
    CHECK(dc_hoof_load(&other, &loaded) == HOOF_SAVE_LOADED && !metadata_reads && reads == 6);
    reset_counts(); other.read = alternate_read;
    CHECK(dc_hoof_load(&other, &loaded) == HOOF_SAVE_LOADED && metadata_reads == 15);
    CHECK(alternate_reads == 21);
    reset_counts(); other.write = alternate_write;
    CHECK(dc_hoof_load(&other, &loaded) == HOOF_SAVE_LOADED && metadata_reads == 15);
    reset_counts(); selected = 1; other.ctx = &devices[1];
    CHECK(dc_hoof_load(&other, &loaded) == HOOF_SAVE_EMPTY && metadata_reads == 15);
    reset_counts();
    CHECK(dc_hoof_load(NULL, &loaded) == HOOF_SAVE_IO && !reads);
    CHECK(dc_hoof_load(&other, &loaded) == HOOF_SAVE_EMPTY && metadata_reads == 15);
    reset_counts();
    CHECK(!dc_hoof_save(NULL, &loaded) && !reads);
    CHECK(dc_hoof_load(&other, &loaded) == HOOF_SAVE_EMPTY && metadata_reads == 15);
    vmufs_mutex_unlock();

    dc_hoof_cache_enable(0);
    warm_base(); live = proposed();
    CHECK(hoof_platform_save(&live) && reads == 24 && writes == 7);
    CHECK(!memcmp(images[0], expected_image, sizeof(expected_image)));
    puts("adapter identity: context/read/write changes remount; moved VmuIo reuses; opt-out stays uncached");
}

int main(void)
{
    baseline_and_equivalence();
    io_failures();
    retry_interrupted();
    damaged_inactive_bank();
    changed_media();
    interrupted_epoch();
    adapter_identity();
    CHECK(!locked);
    printf("Hoof VMU adapter: %u checks passed\n", checks);
    return 0;
}

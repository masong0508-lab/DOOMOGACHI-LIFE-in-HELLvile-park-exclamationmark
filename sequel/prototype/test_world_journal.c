#include "world_journal.h"
#include <stdio.h>
#include <string.h>

static unsigned checks, failures;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; \
    if (failures <= 12) fprintf(stderr, "line %d: %s\n", __LINE__, #x); } } while (0)

typedef struct {
    uint8_t *bank[2];
    size_t capacity, len[2], tear;
    int exists[2], bad_length, bad_read, fail_after_write, retain_tail;
    const uint8_t *substitute;
    unsigned writes;
} Disk;

static int length(void *ctx, unsigned bank, size_t *size)
{
    Disk *disk = ctx;
    if ((int)bank == disk->bad_length) return HOOF_IO_ERROR;
    *size = disk->len[bank];
    return disk->exists[bank] ? HOOF_IO_OK : HOOF_IO_MISSING;
}
static int read_bank(void *ctx, unsigned bank, size_t offset, uint8_t *out, size_t size)
{
    Disk *disk = ctx;
    if ((int)bank == disk->bad_read || !disk->exists[bank] || offset > disk->len[bank] ||
        size > disk->len[bank] - offset) return HOOF_IO_ERROR;
    memcpy(out, disk->bank[bank] + offset, size);
    return HOOF_IO_OK;
}
static int write_bank(void *ctx, unsigned bank, const uint8_t *data, size_t size)
{
    Disk *disk = ctx;
    size_t written = size < disk->tear ? size : disk->tear;
    if (size > disk->capacity) return HOOF_IO_ERROR;
    ++disk->writes;
    memcpy(disk->bank[bank], disk->substitute ? disk->substitute : data, written);
    if (!disk->retain_tail || disk->len[bank] < written) disk->len[bank] = written;
    disk->exists[bank] = 1;
    return written == size && !disk->fail_after_write ? HOOF_IO_OK : HOOF_IO_ERROR;
}
static void fixture(HoofWorld *w, HoofResident *r, size_t count)
{
    HoofLegacy skills = {{0, 17, 0, 0}};
    size_t i;
    memset(w, 0, sizeof *w);
    w->household_id = 9;
    CHECK(hoof_campaign_new(&w->campaign, 0, &skills));
    for (i = 0; i < count; ++i) {
        size_t n = 0;
        CHECK(hoof_roster_add(r + i, &n, 1, (uint32_t)i, 7, 200, 22, 1, HOOF_NONE, HOOF_NONE, 1));
    }
    w->count = count;
}
static void replace_crc(uint8_t *record, size_t size)
{
    uint32_t crc = UINT32_MAX;
    size_t i;
    unsigned bit;
    for (i = 0; i < size - 4; ++i) {
        crc ^= record[i];
        for (bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1u) ? UINT32_C(0xedb88320) : 0);
    }
    crc = ~crc;
    for (i = 0; i < 4; ++i) record[size - 4 + i] = (uint8_t)(crc >> (8u * i));
}
static void small(void)
{
    enum { CAP = 512 }; /* Three-resident bank. */
    uint8_t bank0[CAP] = {0}, bank1[CAP] = {0}, scratch[CAP], prior[CAP], alternate[CAP];
    Disk disk = {.bank={bank0,bank1}, .capacity=CAP, .tear=SIZE_MAX, .bad_length=-1, .bad_read=-1};
    HoofWorldStorage io = {&disk, length, read_bank, write_bank};
    HoofWorld w, loaded = {0}, different;
    HoofResident r[3], restored[3] = {0};
    size_t cut, size2 = hoof_world_size(2);
    unsigned writes;
    fixture(&w, r, 3);
    loaded.generation = 91;
    CHECK(hoof_world_journal_load(&io, &loaded, restored, 3, scratch, CAP) == HOOF_JOURNAL_EMPTY);
    CHECK(loaded.generation == 91 && !restored[0].age.reserve);
    w.count = 1;
    if (hoof_world_journal_save(&io, &w, r, 3, scratch, CAP) != HOOF_JOURNAL_OK) { CHECK(0); return; }
    CHECK(w.generation == 1 && disk.len[0] == 352 && !disk.exists[1]);
    w.count = 2;
    CHECK(hoof_world_journal_save(&io, &w, r, 3, scratch, CAP) == HOOF_JOURNAL_OK);
    CHECK(w.generation == 2 && disk.len[1] == 432);
    memcpy(prior, bank1, size2);
    w.count = 3;
    for (cut = 0; cut < CAP; ++cut) {
        disk.tear = cut;
        CHECK(hoof_world_journal_save(&io, &w, r, 3, scratch, CAP) == HOOF_JOURNAL_ERROR);
        CHECK(w.generation == 2 && disk.len[1] == size2 && !memcmp(prior, bank1, size2));
        CHECK(hoof_world_journal_load(&io, &loaded, restored, 3, scratch, CAP) == HOOF_JOURNAL_OK);
        CHECK(loaded.count == 2 && loaded.generation == 2 && restored[1].traits.id == 1);
    }
    disk.tear = SIZE_MAX;
    disk.fail_after_write = 1;
    CHECK(hoof_world_journal_save(&io, &w, r, 3, scratch, CAP) == HOOF_JOURNAL_ERROR);
    CHECK(w.generation == 2);
    disk.fail_after_write = 0;
    CHECK(hoof_world_journal_load(&io, &loaded, restored, 3, scratch, CAP) == HOOF_JOURNAL_OK);
    CHECK(loaded.generation == 3 && loaded.count == 3);

    /* A valid but different readback still fails verification. */
    different = w; different.generation = 4; different.home.day = 44;
    CHECK(hoof_world_encode(&different, r, 3, alternate, CAP));
    disk.substitute = alternate;
    CHECK(hoof_world_journal_save(&io, &w, r, 3, scratch, CAP) == HOOF_JOURNAL_ERROR);
    CHECK(w.generation == 2 && !memcmp(bank1, alternate, CAP));
    disk.substitute = NULL;

    /* Two equal generations: byte-identical copies work; divergent copies block saving. */
    memcpy(bank0, bank1, CAP);
    CHECK(hoof_world_journal_load(&io, &loaded, restored, 3, scratch, CAP) == HOOF_JOURNAL_OK);
    CHECK(loaded.generation == 4 && loaded.home.day == 44);
    different.home.day = 45;
    CHECK(hoof_world_encode(&different, r, 3, bank0, CAP));
    writes = disk.writes;
    CHECK(hoof_world_journal_save(&io, &w, r, 3, scratch, CAP) == HOOF_JOURNAL_ERROR);
    CHECK(hoof_world_journal_load(&io, &loaded, restored, 3, scratch, CAP) == HOOF_JOURNAL_ERROR);
    CHECK(loaded.home.day == 44 && disk.writes == writes);

    /* A short destination cannot silently choose an older or incomplete world. */
    bank0[0] ^= 1;
    loaded.generation = 91; restored[2].traits.id = 77;
    CHECK(hoof_world_journal_load(&io, &loaded, restored, 2, scratch, CAP) == HOOF_JOURNAL_ERROR);
    CHECK(loaded.generation == 91 && restored[2].traits.id == 77);
    w.count = 1;
    CHECK(hoof_world_journal_save(&io, &w, r, 3, scratch, size2) == HOOF_JOURNAL_ERROR);
    CHECK(disk.writes == writes);
    disk.bad_read = 0;
    CHECK(hoof_world_journal_save(&io, &w, r, 3, scratch, CAP) == HOOF_JOURNAL_ERROR);
    disk.bad_read = -1; disk.bad_length = 1;
    CHECK(hoof_world_journal_save(&io, &w, r, 3, scratch, CAP) == HOOF_JOURNAL_ERROR);
    CHECK(disk.writes == writes);
    disk.bad_length = -1;
    disk.retain_tail = 1; /* Successful transport reports write, but file still has stale bytes. */
    CHECK(hoof_world_journal_save(&io, &w, r, 3, scratch, CAP) == HOOF_JOURNAL_ERROR);
    CHECK(w.generation == 2 && !memcmp(bank1, alternate, CAP));
    disk.retain_tail = 0;
    CHECK(hoof_world_journal_save(&io, &w, r, 3, scratch, CAP) == HOOF_JOURNAL_OK);
    CHECK(w.generation == 5 && disk.len[0] == 352);
    CHECK(hoof_world_journal_load(&io, &loaded, restored, 3, scratch, CAP) == HOOF_JOURNAL_OK);
    CHECK(loaded.generation == 5 && loaded.count == 1);

    /* Valid outer and component CRCs, but the latest ledger actor is absent. */
    different = loaded;
    different.campaign.life.actor = 77;
    CHECK(hoof_home_encode(&different.home, &different.campaign, bank0 + 16, HOOF_HOME_WIRE));
    replace_crc(bank0, disk.len[0]);
    CHECK(hoof_world_journal_load(&io, &loaded, restored, 3, scratch, CAP) == HOOF_JOURNAL_OK);
    CHECK(loaded.generation == 4 && loaded.count == 3 && loaded.home.day == 44);

    w.generation = UINT32_MAX;
    CHECK(hoof_world_encode(&w, r, 3, bank0, 352));
    writes = disk.writes;
    CHECK(hoof_world_journal_save(&io, &w, r, 3, scratch, CAP) == HOOF_JOURNAL_ERROR);
    CHECK(disk.writes == writes);
    bank0[0] ^= 1; bank1[0] ^= 1;
    CHECK(hoof_world_journal_save(&io, &w, r, 3, scratch, CAP) == HOOF_JOURNAL_ERROR);
    CHECK(hoof_world_journal_load(&io, &loaded, restored, 3, scratch, CAP) == HOOF_JOURNAL_ERROR);
    CHECK(disk.writes == writes && loaded.generation == 4);
}
static void large(void)
{
    enum { CAP = 80272 };
    static uint8_t bank0[CAP], bank1[CAP], scratch[CAP];
    static HoofResident r[1000], restored[1000];
    const size_t cuts[] = {0, 4095, 4096, 40271, 40272, 80271};
    Disk disk = {.bank={bank0,bank1}, .capacity=CAP, .tear=SIZE_MAX, .bad_length=-1, .bad_read=-1};
    HoofWorldStorage io = {&disk, length, read_bank, write_bank};
    HoofWorld w, loaded = {0};
    size_t i;
    fixture(&w, r, 1000);
    w.count = 500;
    CHECK(hoof_world_journal_save(&io, &w, r, 1000, scratch, CAP) == HOOF_JOURNAL_OK);
    w.count = 1000;
    for (i = 0; i < sizeof cuts / sizeof cuts[0]; ++i) {
        disk.tear = cuts[i];
        CHECK(hoof_world_journal_save(&io, &w, r, 1000, scratch, CAP) == HOOF_JOURNAL_ERROR);
        CHECK(hoof_world_journal_load(&io, &loaded, restored, 1000, scratch, CAP) == HOOF_JOURNAL_OK);
        CHECK(loaded.count == 500 && loaded.generation == 1 && restored[499].traits.id == 499);
    }
    disk.tear = SIZE_MAX;
    CHECK(hoof_world_journal_save(&io, &w, r, 1000, scratch, CAP) == HOOF_JOURNAL_OK);
    CHECK(hoof_world_journal_load(&io, &loaded, restored, 1000, scratch, CAP) == HOOF_JOURNAL_OK);
    CHECK(loaded.count == 1000 && loaded.generation == 2 && restored[999].traits.id == 999);
    CHECK(disk.len[0] == 40272 && disk.len[1] == 80272);
}
int main(void)
{
    small();
    large();
    printf("World two-bank recovery: %u checks, %u failures\n", checks, failures);
    return failures != 0;
}

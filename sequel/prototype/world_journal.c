#include "world_journal.h"
#include "journal_select.h"
#include <string.h>

typedef struct {
    HoofBankInfo info;
    size_t size;
} WorldBank;

/* A generation is eligible only after checking the whole registry and its joins. */
static int inspect(const HoofWorldStorage *io, unsigned index, uint8_t *scratch,
                   size_t scratch_size, WorldBank *bank)
{
    HoofWorld metadata;
    size_t smallest = hoof_world_size(1), largest = hoof_world_size(HOOF_WORLD_MAX);
    int status = io->length(io->ctx, index, &bank->size);
    bank->info.missing = status == HOOF_IO_MISSING;
    bank->info.generation = 0;
    if (bank->info.missing) return 1;
    if (status != HOOF_IO_OK) return 0;
    if (bank->size < smallest || (largest && bank->size > largest) ||
        (bank->size - smallest) % HOOF_RESIDENT_WIRE != 0) return 1;
    /* An undersized workspace is an error, never evidence that a bank is corrupt. */
    if (bank->size > scratch_size || io->read(io->ctx, index, 0, scratch, bank->size) != HOOF_IO_OK)
        return 0;
    if (hoof_world_inspect(&metadata, scratch, bank->size)) bank->info.generation = metadata.generation;
    return 1;
}

/* Used both for tied generations and for verifying the actual stored bytes. */
static int matches(const HoofWorldStorage *io, unsigned bank, const uint8_t *image, size_t size)
{
    uint8_t chunk[128];
    size_t offset = 0;
    while (offset < size) {
        size_t n = size - offset;
        if (n > sizeof chunk) n = sizeof chunk;
        if (io->read(io->ctx, bank, offset, chunk, n) != HOOF_IO_OK ||
            memcmp(chunk, image + offset, n)) return 0;
        offset += n;
    }
    return 1;
}

static int newest(const HoofWorldStorage *io, uint8_t *scratch, size_t scratch_size, WorldBank banks[2])
{
    int choice;
    if (!io || !io->length || !io->read || !scratch ||
        !inspect(io, 0, scratch, scratch_size, &banks[0]) ||
        !inspect(io, 1, scratch, scratch_size, &banks[1])) return HOOF_BANK_ERROR;
    choice = hoof_newest_bank(banks[0].info, banks[1].info);
    if (choice != HOOF_BANK_COMPARE) return choice;
    /* scratch still contains the validated second bank. */
    return banks[0].size == banks[1].size && matches(io, 0, scratch, banks[1].size) ? 1 : HOOF_BANK_ERROR;
}

int hoof_world_journal_load(const HoofWorldStorage *io, HoofWorld *world,
                            HoofResident *roster, size_t capacity,
                            uint8_t *scratch, size_t scratch_size)
{
    WorldBank banks[2];
    int current;
    if (!world || !roster) return HOOF_JOURNAL_ERROR;
    current = newest(io, scratch, scratch_size, banks);
    if (current == HOOF_BANK_EMPTY) return HOOF_JOURNAL_EMPTY;
    if (current < 0) return HOOF_JOURNAL_ERROR;
    /* With a valid second bank its image is already in scratch. */
    if (current == 0 && io->read(io->ctx, 0, 0, scratch, banks[0].size) != HOOF_IO_OK)
        return HOOF_JOURNAL_ERROR;
    return hoof_world_decode(world, roster, capacity, scratch, banks[current].size) ?
           HOOF_JOURNAL_OK : HOOF_JOURNAL_ERROR;
}

int hoof_world_journal_save(const HoofWorldStorage *io, HoofWorld *world,
                            const HoofResident *roster, size_t capacity,
                            uint8_t *scratch, size_t scratch_size)
{
    HoofWorld next;
    WorldBank banks[2];
    int current;
    unsigned target;
    size_t size, stored;
    if (!io || !io->write || !world || !roster) return HOOF_JOURNAL_ERROR;
    size = hoof_world_size(world->count);
    if (!size || size > scratch_size || world->count > capacity) return HOOF_JOURNAL_ERROR;
    current = newest(io, scratch, scratch_size, banks);
    if (current == HOOF_BANK_ERROR || (current >= 0 && banks[current].info.generation == UINT32_MAX))
        return HOOF_JOURNAL_ERROR;
    next = *world;
    next.generation = current < 0 ? 1 : banks[current].info.generation + 1;
    target = current < 0 ? 0u : (unsigned)(1 - current);
    if (!hoof_world_encode(&next, roster, capacity, scratch, size) ||
        io->write(io->ctx, target, scratch, size) != HOOF_IO_OK ||
        io->length(io->ctx, target, &stored) != HOOF_IO_OK || stored != size ||
        !matches(io, target, scratch, size)) return HOOF_JOURNAL_ERROR;
    world->generation = next.generation;
    return HOOF_JOURNAL_OK;
}

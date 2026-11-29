#ifndef HOOF_WORLD_JOURNAL_H
#define HOOF_WORLD_JOURNAL_H

#include "journal.h"
#include "world.h"

/* One exclusive transaction per pair of banks. Length distinguishes a missing
 * bank from an I/O error. Read must fill the entire requested range. Successful
 * writes replace exactly one bank, truncate to size and flush it durably. */
typedef struct {
    void *ctx;
    int (*length)(void *ctx, unsigned bank, size_t *size);
    int (*read)(void *ctx, unsigned bank, size_t offset, uint8_t *out, size_t size);
    int (*write)(void *ctx, unsigned bank, const uint8_t *data, size_t size);
} HoofWorldStorage;

/* Supply one scratch image large enough for each supported bank encountered.
 * All buffers and storage are distinct. Save allocates the next generation from
 * storage and updates world->generation only after exact readback. */
int hoof_world_journal_save(const HoofWorldStorage *io, HoofWorld *world,
                            const HoofResident *roster, size_t capacity,
                            uint8_t *scratch, size_t scratch_size);
int hoof_world_journal_load(const HoofWorldStorage *io, HoofWorld *world,
                            HoofResident *roster, size_t capacity,
                            uint8_t *scratch, size_t scratch_size);
#endif

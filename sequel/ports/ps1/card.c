/* Each bank owns one 8 KiB PS1 card block. A failed BIOS file open can
 * mean either a missing file or lost I/O. Read and validate the card directory
 * before offering a fresh game. */
#include <string.h>
#include <psxapi.h>
#include "../../slice/hoof_platform.h"

enum { SECTOR = 128, PAYLOAD = 512, OWNER = 384 };
static const char *const paths[] = {"bu00:BASLUS-HOOFA", "bu00:BASLUS-HOOFB"};
static const char owner[] = "HOOF FIELD STUDY";
/* Full-width Shift JIS "HOOF " and the lead byte of the bank letter. */
static const uint8_t title[] = {0x82, 0x67, 0x82, 0x6e, 0x82, 0x6e,
                                0x82, 0x65, 0x81, 0x40, 0x82};
static uint8_t file[PAYLOAD + HOOF_SLICE_WIRE] __attribute__((aligned(4)));

static int read_sector(unsigned index, uint8_t *data)
{
    memset(data, 0xff, SECTOR);
    if (!_card_read(0, index, data) || _card_wait(0) != 1) return 0;
    uint8_t checksum = 0;
    for (unsigned i = 0; i < SECTOR - 1; i++) checksum ^= data[i];
    return data[SECTOR - 1] == checksum;
}

static int directory(unsigned bank)
{
    uint8_t data[SECTOR] __attribute__((aligned(4)));
    if (!read_sector(0, data) || data[0] != 'M' || data[1] != 'C') return HOOF_SAVE_IO;
    for (unsigned i = 1; i <= 15; i++) {
        if (!read_sector(i, data)) return HOOF_SAVE_IO;
        /* Allocation flags distinguish free, deleted, and live chain entries. */
        if (!((data[0] >= 0xa0 && data[0] <= 0xa3) ||
              (data[0] >= 0x51 && data[0] <= 0x53))) return HOOF_SAVE_IO;
        if (data[0] == 0x51 && !strncmp((const char *)data + 10, paths[bank] + 5, 20))
            return HOOF_SAVE_LOADED;
    }
    return HOOF_SAVE_EMPTY;
}

static int blank(const uint8_t *bytes, size_t size)
{
    if (bytes[0] != 0 && bytes[0] != 0xff) return 0;
    for (size_t i = 1; i < size; i++) if (bytes[i] != bytes[0]) return 0;
    return 1;
}

static int read_file(unsigned bank)
{
    int fd = open(paths[bank], 1);
    if (fd < 0) return directory(bank) == HOOF_SAVE_EMPTY ? HOOF_SAVE_EMPTY : HOOF_SAVE_IO;
    int got = read(fd, file, sizeof(file));
    int closed = close(fd);
    if (got != (int)sizeof(file) || closed < 0) return HOOF_SAVE_IO;
    if (!memcmp(file, "SC", 2) && !memcmp(file + OWNER, owner, sizeof(owner)))
        return HOOF_SAVE_LOADED;
    /* A new allocation and its 128-byte sectors can commit separately. An
     * empty allocation, or our BIOS title followed by an uninitialized marker,
     * is a torn bank. The journal requires another valid bank to recover. */
    if (blank(file, sizeof(file))) return HOOF_SAVE_CORRUPT;
    if (!memcmp(file, "SC\x11\x01", 4) && !memcmp(file + 4, title, sizeof(title)) &&
        file[4 + sizeof(title)] == 0x60 + bank && blank(file + OWNER, sizeof(owner)))
        return HOOF_SAVE_CORRUPT;
    return HOOF_SAVE_FOREIGN;
}

static int read_bank(void *ctx, unsigned bank, uint8_t *out, size_t capacity, size_t *size)
{
    (void)ctx;
    *size = 0;
    if (bank >= 2 || capacity < HOOF_SLICE_WIRE) return HOOF_SAVE_IO;
    int status = read_file(bank);
    if (status == HOOF_SAVE_LOADED) {
        memcpy(out, file + PAYLOAD, HOOF_SLICE_WIRE);
        *size = HOOF_SLICE_WIRE;
    }
    return status;
}

static int write_bank(void *ctx, unsigned bank, const uint8_t *data, size_t size)
{
    (void)ctx;
    if (bank >= 2 || size != HOOF_SLICE_WIRE) return 0;
    int status = read_file(bank);
    if (status != HOOF_SAVE_EMPTY && status != HOOF_SAVE_LOADED &&
        status != HOOF_SAVE_CORRUPT) return 0;
    if (status == HOOF_SAVE_EMPTY) {
        int created = open(paths[bank], 0x0200 | (1 << 16));
        if (created < 0 || close(created) < 0) return 0;
    }
    int fd = open(paths[bank], 2);
    if (fd < 0) return 0;
    memset(file, 0, sizeof(file));
    file[0] = 'S'; file[1] = 'C'; file[2] = 0x11; file[3] = 1;
    memcpy(file + 4, title, sizeof(title));
    file[4 + sizeof(title)] = 0x60 + bank;
    file[98] = 0x9f; file[99] = 0x7f;
    for (int y = 3; y < 13; y++) {
        for (int x = 2; x < 14; x++) {
            if ((x > 2 && x < 7 && y < 10) || (x > 8 && x < 13 && y < 10) ||
                (y > 7 && x > 4 && x < 11))
                file[128 + y * 8 + x / 2] |= (uint8_t)(1u << ((x & 1) * 4));
        }
    }
    memcpy(file + OWNER, owner, sizeof(owner));
    memcpy(file + PAYLOAD, data, size);
    int written = write(fd, file, sizeof(file));
    int closed = close(fd);
    return written == (int)sizeof(file) && closed >= 0;
}

static const HoofSliceIO io = {NULL, read_bank, write_bank};
int hoof_platform_load(HoofSlice *s) { return hoof_slice_load(&io, s); }
int hoof_platform_save(HoofSlice *s) { return hoof_slice_save(&io, s); }

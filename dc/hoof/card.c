/* Hoof checkpoints are ordinary, BIOS-readable VMS files. Each bank owns
 * its own directory entry. Only the inactive bank can be replaced. */
#include "hoof_dc.h"
#include "card.h"
#include "slice_save.h"
#include "vmusave.h"
#include <string.h>

static const char *const names[2] = { "HOOF0.VMS", "HOOF1.VMS" };
static const char app_id[16] = "BORE HOOF";
enum { BLOCKS = (VMS_HDR_SIZE + VMS_ICON_SIZE + HOOF_SLICE_WIRE + VMU_BLOCK - 1) / VMU_BLOCK };
static VmuVol volume;
static uint8_t file[BLOCKS * VMU_BLOCK];
static VmuIo mounted_io;
static int cache_enabled, mounted;

void dc_hoof_cache_forget(void) { mounted = 0; }

void dc_hoof_cache_enable(int enabled)
{
    cache_enabled = enabled != 0;
    dc_hoof_cache_forget();
}

static int mount_card(const VmuIo *io)
{
    if (!io) { dc_hoof_cache_forget(); return 0; }
    /* The VmuIo itself may live on the caller's stack. Only the backing
     * device and callbacks identify the mounted volume. */
    if (cache_enabled && mounted && mounted_io.ctx == io->ctx &&
        mounted_io.read == io->read && mounted_io.write == io->write) return 1;
    dc_hoof_cache_forget();
    if (vmu_mount(&volume, io) != VMU_OK) return 0;
    mounted_io = *io;
    mounted = cache_enabled;
    return 1;
}

static int read_bank(void *ctx, unsigned bank, uint8_t *out, size_t cap, size_t *size)
{
    const VmuIo *io = ctx;
    VmsInfo info;
    int idx = vmu_find(&volume, names[bank]);
    *size = 0;
    if (idx < 0) return HOOF_SAVE_EMPTY;
    if (vmu_read_blocks(&volume, io, idx, file, sizeof(file), 1) != VMU_OK) return HOOF_SAVE_IO;
    /* The VMS application ID lives in the fixed header even when its
     * payload or CRC was damaged. Never replace another title's file. */
    if (memcmp(file + 0x30, app_id, sizeof(app_id))) return HOOF_SAVE_FOREIGN;
    if (vmu_file_blocks(&volume, idx) != (int)BLOCKS) return HOOF_SAVE_CORRUPT;
    if (vmu_read_range(&volume, io, idx, file, sizeof(file), 1, BLOCKS) != VMU_OK) return HOOF_SAVE_IO;
    if (vms_parse(file, sizeof(file), 1, app_id, &info) != VMU_OK ||
        info.data_len != HOOF_SLICE_WIRE || cap < info.data_len) return HOOF_SAVE_CORRUPT;
    memcpy(out, file + info.data_off, info.data_len);
    *size = info.data_len;
    return HOOF_SAVE_LOADED;
}

static int write_bank(void *ctx, unsigned bank, const uint8_t *in, size_t size)
{
    const VmuIo *io = ctx;
    static uint8_t icons[DC_VMU_FRAMES * VMS_ICON_SIZE];
    uint16_t palette[16];
    VmsDesc desc = { .desc_short = "Universe's Hoof", .desc_long = "United Park field notebook",
                     .app_id = app_id, .icon_frames = 1, .icon_pal = palette, .icon = icons };
    int idx = vmu_find(&volume, names[bank]);
    dc_vmu_icon(-1, palette, icons);
    if (size != HOOF_SLICE_WIRE || vms_build(file, sizeof(file), &desc, in, size) != sizeof(file)) return 0;
    if (idx >= 0 && vmu_delete(&volume, io, idx) != VMU_OK) return 0;
    return vmu_write_file(&volume, io, names[bank], file, BLOCKS, NULL) == VMU_OK;
}

int dc_hoof_load(const VmuIo *io, HoofSlice *slice)
{
    HoofSliceIO banks = { (void *)io, read_bank, write_bank };
    int result;
    if (!mount_card(io)) return HOOF_SAVE_IO;
    result = hoof_slice_load(&banks, slice);
    if (result != HOOF_SAVE_LOADED && result != HOOF_SAVE_EMPTY) dc_hoof_cache_forget();
    return result;
}

int dc_hoof_save(const VmuIo *io, HoofSlice *slice)
{
    HoofSliceIO banks = { (void *)io, read_bank, write_bank };
    int result;
    if (!mount_card(io)) return 0;
    result = hoof_slice_save(&banks, slice);
    if (!result) dc_hoof_cache_forget();
    return result;
}

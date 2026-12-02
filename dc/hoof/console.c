#include <kos.h>
#include <dc/maple.h>
#include <dc/maple/vmu.h>
#include <dc/vmufs.h>
#include <stdarg.h>
#include <stdio.h>
#include "dc_plat.h"
#include "game.h"
#include "hoof_dc.h"
#include "hoof_platform.h"

static int read_block(void *ctx, int block, uint8_t *dst)
{
    return vmu_block_read(ctx, (uint16_t)block, dst) != 0;
}

static int write_block(void *ctx, int block, const uint8_t *src)
{
    return vmu_block_write(ctx, (uint16_t)block, src) != 0;
}

static int checkpoint(HoofSlice *s, int writing)
{
    maple_device_t *card = maple_enum_type(0, MAPLE_FUNC_MEMCARD);
    VmuIo io = { read_block, write_block, NULL, card };
    int result;
    if (!card) return writing ? dc_hoof_save(NULL, s) : dc_hoof_load(NULL, s);
    dc_audio_stall(1);
    vmufs_mutex_lock();
    result = writing ? dc_hoof_save(&io, s) : dc_hoof_load(&io, s);
    vmufs_mutex_unlock();
    dc_pacing_reset();
    return result;
}

int hoof_platform_load(HoofSlice *s) { return checkpoint(s, 0); }
int hoof_platform_save(HoofSlice *s) { return checkpoint(s, 1); }
uint32_t hoof_platform_ticks(void) { return dc_frames; }
void hoof_platform_log(const char *s) { dc_log(s); }
void hoof_platform_logf(const char *format, ...)
{
    char line[192];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    dc_log(line);
}

void dc_hoof_run(void)
{
    dc_audio_init();
    dc_pad_init();
    hoof_game_init();
    dc_pacing_reset();
    for (;;) {
        dc_harness_hold();
        uint32_t buttons = dc_read_pad();
        plat_begin_frame();
        hoof_game_tick(buttons);
        dc_hoof_draw(dc_hoof_two_fields);
        plat_end_frame();
    }
}

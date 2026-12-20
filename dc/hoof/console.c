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
#include "card.h"
#ifdef HOOF_PVR_FIELD
#include "f3_pvr.h"
#include "park_camera.h"
#include "doomo/input.h"
#endif

static volatile uint32_t card_epoch;
static uint32_t seen_epoch, checkpoint_epoch;
static maple_device_t *seen_card;

static void card_changed(maple_device_t *card, void *user)
{
    (void)card; (void)user;
    ++card_epoch;                       /* IRQ context: only record the change. */
}

void dc_hoof_card_init(void)
{
    /* The Hoof executable does not initialize the original game's VMU
     * adapter. KOS has one callback per driver: future VMU users must
     * share these notifications instead of replacing them. */
    maple_attach_callback(MAPLE_FUNC_MEMCARD, card_changed, NULL);
    maple_detach_callback(MAPLE_FUNC_MEMCARD, card_changed, NULL);
    seen_card = NULL;
    seen_epoch = card_epoch;
    dc_hoof_cache_enable(1);
}

static int read_block(void *ctx, int block, uint8_t *dst)
{
    int result;
    if (card_epoch != checkpoint_epoch) return 1;
    result = vmu_block_read(ctx, (uint16_t)block, dst);
    return result != 0 || card_epoch != checkpoint_epoch;
}

static int write_block(void *ctx, int block, const uint8_t *src)
{
    int result;
    if (card_epoch != checkpoint_epoch) return 1;
    result = vmu_block_write(ctx, (uint16_t)block, src);
    return result != 0 || card_epoch != checkpoint_epoch;
}

static int checkpoint(HoofSlice *s, int writing)
{
    uint32_t epoch = card_epoch;
    maple_device_t *card = maple_enum_type(0, MAPLE_FUNC_MEMCARD);
    VmuIo io = { read_block, write_block, NULL, card };
    int result;
    if (card != seen_card || epoch != seen_epoch) {
        dc_hoof_cache_forget();
        seen_card = card;
        seen_epoch = epoch;
    }
    if (!card) return writing ? dc_hoof_save(NULL, s) : dc_hoof_load(NULL, s);
    dc_audio_stall(1);
    vmufs_mutex_lock();
    checkpoint_epoch = epoch;
    if (card_epoch != epoch) {
        dc_hoof_cache_forget();
        result = writing ? 0 : HOOF_SAVE_IO;
    } else result = writing ? dc_hoof_save(&io, s) : dc_hoof_load(&io, s);
    if (card_epoch != epoch) dc_hoof_cache_forget();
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
    dc_hoof_card_init();
#ifdef HOOF_PVR_FIELD
    if (!dc_f3_init()) dc_log("Hoof 3D: PVR field unavailable, using the 2x field");
#endif
#ifdef HOOF_DC_TOUR
    { void dc_hoof_tour(void); dc_hoof_tour(); }
#endif
    hoof_game_init();
    dc_pacing_reset();
    for (;;) {
        dc_harness_hold();
        uint32_t buttons = dc_read_pad();
        {   /* a second stick, where the pad has one, orbits the field camera */
            int lx, ly, rx, ry;
            int two = input_analog(&lx, &ly, &rx, &ry) && (input_caps() & INPUT_CAP_RSTICK);
            hoof_camera_rx = two ? rx : 0;
            hoof_camera_ry = two ? ry : 0;
        }
        plat_begin_frame();
#ifdef HOOF_PVR_FIELD
        f3_hook_tick();
        f3_hook_tick();          /* the PS2's clock runs at 60 Hz */
#endif
        hoof_game_tick(buttons);
        dc_hoof_draw(dc_hoof_two_fields);
        plat_end_frame();
    }
}

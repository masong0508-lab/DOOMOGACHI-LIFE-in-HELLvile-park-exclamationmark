/* game.c - the two entry points the platforms call (owner: foundation).
 *
 *   plat_init_hw(); doomo_init();
 *   for (;;) { b = read_pad(); plat_begin_frame(); doomo_frame(b);
 *              plat_end_frame(); }
 */
#include "doomo/doomo.h"
#include "doomo/plat_ext.h"
#include "doomo/options_store.h"
#include "doomo/tips.h"

static uint32_t frames;
static uint8_t  inited;
static uint8_t rescue_hold; /* emergency recovery, 45 ticks */

uint32_t doomo_image_new_uid(void)
{
    /* uids below 0x01000000 are free for const images (art, stubs) */
    static uint32_t next = 0x01000000u;
    if (++next == 0) next = 0x01000000u;
    return next;
}

uint32_t doomo_frame_count(void) { return frames; }

int doomo_initialized(void) { return inited; }

void doomo_init(void)
{
    plat_log("doomo: init");
    palette_init();
    /* The light colormaps are the generated art tables (palette.h). A
     * build without them shades wrongly; it says so (the runtime builder,
     * doomo_palette_fallback(), is only linked by bring-up builds, so its
     * 5.6 KB of RAM tables stay out of the game). */
    if (doomo_colormap[DOOMO_LIGHT_LEVELS - 1][PAL_WHITE] != PAL_WHITE ||
        doomo_colormap[DOOMO_LIGHT_LEVELS / 2][PAL_WHITE] == 0)
        plat_log("STUB: doomo_art_colormap (generated art tables missing)");
    textures_init();
    sprites_init();
    audio_init();
    rng_seed(&doomo_rng, plat_entropy());
    input_reset();
    ui_toast_clear();
    opt_defaults();
    opt_config_load();                  /* U0: machine-wide settings (language, volumes, Mature ...) */
    town_new(TOWN_FREEPLAY, rng_next(&doomo_rng), TOWN_POP_EMPTY);
    frames = 0;
    rescue_hold = 0;
    inited = 1;
    scene_set(&SCENE_BOOT, 0);
}

void doomo_frame(uint32_t buttons)
{
    int dedicated = DOOMO_TRIGGERS && (buttons & DOOMO_INPUT_RESCUE);
    frames++;
    input_update(buttons);
    /* START+SELECT or the dedicated chord for 1.5s returns to the hub,
     * or from a hub to title. Raw buttons still work under tips, 3D cameras,
     * cutscenes and modal UI. Trigger once per hold (release to rearm).
     * One byte of persistent RAM; no per-frame graphics/heap. */
    if (dedicated) input_eat();
    if (dedicated || (buttons & (BTN_START | BTN_SELECT)) == (BTN_START | BTN_SELECT)) {
        if (rescue_hold < 46) rescue_hold++;
        if (rescue_hold == 45 && scene_recover_to_hub()) {
            input_eat();
            ui_toast_kind("Back to city / title", UI_TOAST_SYSTEM);
        }
    } else rescue_hold = 0;
    tips_input();                       /* CL4: a tip card takes the presses while it is up */
    audio_tick();
    scene_update();
#if defined(DOOMO_PLATFORM_GBA)
    plat_draw_begin();                  /* the last picture may still wait for its VBlank */
#endif
    scene_draw();
    tips_draw();
    if (!tip_active()) ui_toast_draw(); /* toasts wait behind a tip card */
}

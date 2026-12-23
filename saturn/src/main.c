/* saturn/src/main.c - boot and the 30 Hz frame loop (docs/SATURN.md section 4).
 *
 *     plat_init_hw(); doomo_init();
 *     every 2 VBLANKs: buttons = read_pad(); plat_begin_frame(); doomo_frame(buttons); plat_end_frame();
 *
 * Jo Engine calls frame() once per frame (JO_FRAMERATE = 2 in the Makefile: 30 Hz). */
#include <jo/jo.h>
#include "sat.h"
#include "doomo/scene.h"
#include "doomo/game.h"
#include "doomo/input.h"

#if defined(JO_DEBUG) && defined(JO_CORE_WATCHDOG)
/* With Jo Engine's watchdog (-DJO_CORE_WATCHDOG, JO_CORE_WATCHDOG_SECONDS = 10 in the Makefile): its screen is text,
 * which the frame buffer hides. When no game frame has ended for 9.5 seconds, the frame buffer is stopped, so the
 * watchdog's PC/PR samples show half a second later; a frame that ends after all starts it again. */
static volatile unsigned int sat_alive, sat_fb_stopped;
static void sat_watch(void)
{
    if (!sat_fb_stopped && jo_core_get_vblank_count() - sat_alive > 570u) {
        sat_fb_stopped = 1;
        jo_vdp2_stop_framebuffer();
    }
}
#define SAT_ALIVE() do { sat_alive = jo_core_get_vblank_count(); \
                         if (sat_fb_stopped) { sat_fb_stopped = 0; sat_fb_init(); } } while (0)
#else
#define SAT_ALIVE() ((void)0)
#endif

#ifdef SAT_BOOT_SCENE
/* a test build only (make SAT_BOOT=COMBAT SAT_BOOT_ARG=3): after the title has started, push that scene, as the
 * runner's scripts do ("scene TITLE", "push COMBAT 3"), to reach a scene without playing up to it */
static void boot_scene(void)
{
    static int n;
    if (++n == 60) {
        const DoomoScene *s = scene_by_name(SAT_BOOT_SCENE);
        if (s) scene_push(s, SAT_BOOT_ARG);
    }
}
#else
static void boot_scene(void) {}
#endif

#ifdef SAT_SCRIPT_FILE
/* a test build only (make SAT_SCRIPT=...): a runner script's buttons and scene commands, frame by frame as
 * core/build/runner plays them (tools/script2c.py), from 1 s after the start; the pad adds to them, and works alone
 * after the script's end */
typedef struct { uint8_t op; int16_t n; uint32_t btn; const char *name; int16_t line; } SatScriptOp;
enum { SO_END, SO_WAIT, SO_PRESS, SO_HOLD, SO_DOWN, SO_UP, SO_SCENE, SO_PUSH };
#include SAT_SCRIPT_FILE
int sat_script_line;
static uint32_t play_script(uint32_t pad)
{
    static int pc, left = -1, frames;
    static uint32_t held;
    if (++frames < 60) return pad;
    for (;;) {
        const SatScriptOp *o = &sat_script[pc];
        uint32_t b;
        if (o->op == SO_END) { sat_script_line = -1; return pad | held; }
        if (left < 0) {
            if (o->op == SO_DOWN) { held |= o->btn; pc++; continue; }
            if (o->op == SO_UP) { held &= ~o->btn; pc++; continue; }
            if (o->op == SO_SCENE || o->op == SO_PUSH) {
                const DoomoScene *s = scene_by_name(o->name);
                if (s) { if (o->op == SO_SCENE) scene_set(s, o->n); else scene_push(s, o->n); }
                pc++;
                continue;
            }
            left = o->n;
            if (left <= 0) { pc++; left = -1; continue; }
        }
        sat_script_line = o->line;
        b = held | ((o->op == SO_PRESS || o->op == SO_HOLD) ? o->btn : 0u);
        if (--left == 0) { pc++; left = -1; }
        return pad | b;
    }
}
#else
static uint32_t play_script(uint32_t pad) { return pad; }
#endif

static void frame(void)
{
    SAT_ALIVE();
    boot_scene();
    uint32_t buttons = play_script(sat_read_pad());
    plat_begin_frame();
    doomo_frame(buttons);
    plat_end_frame();
}

void plat_init_hw(void)
{
    const char *why = "";
    jo_core_init(JO_COLOR_Black);
#if defined(JO_DEBUG) && defined(JO_CORE_WATCHDOG)
    SAT_ALIVE();
    jo_core_add_vblank_callback(sat_watch);
#endif
    if (!sat_regions_load(&why) || !sat_overlay_init(&why)) {
        jo_printf(2, 2, "BOREagotchi TIME! (Saturn)");
        jo_printf(2, 4, "%s", why);
        for (;;) jo_core_run_frame();
    }
    jo_core_set_screen_resolution(SAT_W, SAT_H);
    sat_audio_init();
#ifdef SAT_BKTEST
    { extern void sat_save_selftest(void); sat_save_selftest(); }
#endif
    sat_fb_init();
    SAT_ALIVE();
}

void jo_main(void)
{
    plat_init_hw();
    doomo_init();
    jo_core_add_callback(frame);
    jo_core_run();
}

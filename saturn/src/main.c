/* saturn/src/main.c - boot and the 30 Hz frame loop (docs/SATURN.md section 4).
 *
 *     plat_init_hw(); doomo_init();
 *     every 2 VBLANKs: buttons = read_pad(); plat_begin_frame(); doomo_frame(buttons); plat_end_frame();
 *
 * Jo Engine calls frame() once per frame (JO_FRAMERATE = 2 in the Makefile: 30 Hz). */
#include <jo/jo.h>
#include "sat.h"
#include "doomo/game.h"

static void frame(void)
{
    uint32_t buttons = sat_read_pad();
    plat_begin_frame();
    doomo_frame(buttons);
    plat_end_frame();
}

void plat_init_hw(void)
{
    jo_core_init(JO_COLOR_Black);
    jo_core_set_screen_resolution(SAT_W, SAT_H);
    sat_fb_init();
}

void jo_main(void)
{
    plat_init_hw();
    doomo_init();
    jo_core_add_callback(frame);
    jo_core_run();
}

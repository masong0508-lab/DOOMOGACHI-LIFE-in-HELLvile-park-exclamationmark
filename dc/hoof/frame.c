#include "game.h"
#include "hoof_dc.h"
#include "doomo/platform.h"

void dc_hoof_frame(uint32_t buttons)
{
    hoof_game_frame(buttons);
    if (plat_draw_skipped()) return;
    /* Fit the 240 x 160 field and notebook onto the 320 x 240 DC canvas. */
    plat_post_scale(341, 341, 0, 0);
    plat_post_offset(0, 13);
    plat_rect(0, 0, 320, 13, 0);
    plat_rect(0, 226, 320, 14, 0);
}

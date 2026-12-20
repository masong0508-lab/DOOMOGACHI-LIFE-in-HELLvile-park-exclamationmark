#include "game.h"
#include "hoof_dc.h"
#include "doomo/platform.h"
#ifdef HOOF_PVR_FIELD
#include "pvr_field.h"
#endif

/* The 240 x 160 field and notebook at a whole 2x: one logical pixel of the
 * 320 x 240 canvas is 2 x 2 screen pixels, so the picture is 480 x 320,
 * centred in 640 x 480 with an 80-pixel matte on every side. Palette 25 is
 * RGB 8,8,16, the nearest 15-bit colour to the PS2's matte (12,9,20). */
#define HOOF_DC_MATTE 25

void dc_hoof_present(void)
{
    if (plat_draw_skipped()) return;
    plat_post_offset(HOOF_DC_X, HOOF_DC_Y);
    plat_rect(0, 0, 320, HOOF_DC_Y, HOOF_DC_MATTE);
    plat_rect(0, HOOF_DC_Y + 160, 320, 240 - HOOF_DC_Y - 160, HOOF_DC_MATTE);
    plat_rect(0, HOOF_DC_Y, HOOF_DC_X, 160, HOOF_DC_MATTE);
    plat_rect(HOOF_DC_X + 240, HOOF_DC_Y, 320 - HOOF_DC_X - 240, 160, HOOF_DC_MATTE);
}

void dc_hoof_draw(int halfway)
{
#ifdef HOOF_PVR_FIELD
    dc_hoof_pvr_reset();
#endif
    hoof_game_draw(halfway);
    dc_hoof_present();
}

void dc_hoof_frame(uint32_t buttons)
{
    hoof_game_tick(buttons);
    dc_hoof_draw(0);
}

#include "game.h"
#include "hoof_dc.h"
#include "doomo/platform.h"
#ifdef HOOF_PVR_FIELD
#include "dc2d.h"
#include "f3_pvr.h"
#include "doomo/palette.h"
#endif

/* The 240 x 160 field and notebook at a whole 2x: one logical pixel of the
 * 320 x 240 canvas is 2 x 2 screen pixels, so the picture is 480 x 320,
 * centred in 640 x 480 with an 80-pixel matte on every side. Palette 25 is
 * RGB 8,8,16, the nearest 15-bit colour to the PS2's matte (12,9,20). */
#define HOOF_DC_MATTE 25

#ifdef HOOF_PVR_FIELD
/* A field frame with the PVR field (f3_pvr.c), laid out as the PS2's:
 * the 3D field fills the full width from y = 46 to 392 (F3_VIEW_TOP and
 * F3_VIEW_BOTTOM), the HUD's top bar (game rows 0-14) sits at y = 16 and
 * its bottom bar (rows 124-159) at y = 392, both at 2x over full-width
 * ink. Anything the game draws between the bars stays where the 2x
 * picture puts it, over the field. */
static int field_frame(void)
{
    if (!f3_ready || !f3_view_pending) return 0;
    f3_view_pending = 0;
    dc_f3_prepare();
    float top_end = 2.0f * (HOOF_DC_Y + 15), bottom_start = 2.0f * (HOOF_DC_Y + 124);
    dc2d_field_layout(top_end, bottom_start, top_end - F3_VIEW_TOP, F3_VIEW_BOTTOM - bottom_start,
                      F3_VIEW_TOP, F3_VIEW_BOTTOM, PAL_RAMP(RAMP_SKY, 1));
    dc2d_under(dc_f3_list);
    return 1;
}
#endif

void dc_hoof_present(void)
{
#ifdef HOOF_PVR_FIELD
    if (plat_draw_skipped()) { f3_view_pending = 0; return; }
    plat_post_offset(HOOF_DC_X, HOOF_DC_Y);
    if (field_frame()) return;
#else
    if (plat_draw_skipped()) return;
    plat_post_offset(HOOF_DC_X, HOOF_DC_Y);
#endif
    plat_rect(0, 0, 320, HOOF_DC_Y, HOOF_DC_MATTE);
    plat_rect(0, HOOF_DC_Y + 160, 320, 240 - HOOF_DC_Y - 160, HOOF_DC_MATTE);
    plat_rect(0, HOOF_DC_Y, HOOF_DC_X, 160, HOOF_DC_MATTE);
    plat_rect(HOOF_DC_X + 240, HOOF_DC_Y, 320 - HOOF_DC_X - 240, 160, HOOF_DC_MATTE);
}

void dc_hoof_draw(int halfway)
{
#ifdef HOOF_PVR_FIELD
    f3_view_pending = 0;     /* only this draw's park view shows */
#endif
    hoof_game_draw(halfway);
    dc_hoof_present();
}

void dc_hoof_frame(uint32_t buttons)
{
    hoof_game_tick(buttons);
    dc_hoof_draw(0);
}

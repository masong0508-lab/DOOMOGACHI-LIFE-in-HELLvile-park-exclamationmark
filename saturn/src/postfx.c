/* saturn/src/postfx.c - the core's full-screen effects (platform.h plat_post_*, camfx.h) on the Saturn's VDP2, a
 * Saturn feature (docs/SATURN.md section 4): the software path draws no shake, no zoom and no palette tint, and
 * fades with a checker; the VDP2 does them for free, every pixel exact.
 *
 *   offset  NBG0's scroll registers: the whole frame moves, the bitmap's unused border shows black
 *   scale   NBG0's zoom about (cx, cy) (zooming in only: the frame buffer has no reduction set up)
 *   blend   colour RAM: every entry lerped toward the colour (camfx_pal_entry, the GBA's formula), not a checker
 *   pal     colour RAM: the sepia / crayon / hellify / lilac tints (camfx_pal_entry)
 *   iris    the core's software spans (core/src/plat_weak_fx.c)
 *
 * The effects are latched while the frame is drawn and applied after it is copied to the VDP2 (plat_end_frame). */
#include <jo/jo.h>
#include "sat.h"
#include "doomo/camfx.h"
#include "doomo/palette.h"

static struct {
    int16_t dx, dy, sx, sy, cx, cy;
    uint8_t set, blend_c, blend_l, pal_id, pal_l;
    uint8_t live_moved, live_tinted;                 /* what the VDP2 shows now */
    uint8_t live_c, live_l, live_pid, live_pl;
    int32_t live_x0, live_y0, live_incx, live_incy;  /* NBG0's transform now (0, 0, 1, 1 at rest) */
} pf = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, JO_FIXED_1, JO_FIXED_1 };

enum { PF_OFFSET = 1, PF_SCALE = 2, PF_BLEND = 4, PF_PAL = 8 };

void sat_postfx_begin(void) { pf.set = 0; }
int sat_postfx_busy(void) { return pf.set != 0; }

void plat_post_offset(int dx, int dy)
{
    pf.dx = (int16_t)DOOMO_CLAMP(dx, -64, 64);
    pf.dy = (int16_t)DOOMO_CLAMP(dy, -64, 64);
    pf.set |= PF_OFFSET;
}

void plat_post_scale(int sx_q8, int sy_q8, int cx, int cy)
{
    if (sx_q8 < 256 || sy_q8 < 256) return;          /* zoom out: not set up (the software path ignores it too) */
    pf.sx = (int16_t)DOOMO_MIN(sx_q8, 1024);
    pf.sy = (int16_t)DOOMO_MIN(sy_q8, 1024);
    pf.cx = (int16_t)cx;
    pf.cy = (int16_t)cy;
    pf.set |= PF_SCALE;
}

void plat_post_blend(uint8_t color, int level16)
{
    if (level16 <= 0) return;
    pf.blend_c = color;
    pf.blend_l = (uint8_t)DOOMO_MIN(level16, 16);
    pf.set |= PF_BLEND;
}

void plat_pal_lerp(int pal_id, int level16)
{
    if (pal_id <= PAL_LERP_NONE || pal_id >= PAL_LERP_COUNT || level16 <= 0) return;
    pf.pal_id = (uint8_t)pal_id;
    pf.pal_l = (uint8_t)DOOMO_MIN(level16, 16);
    pf.set |= PF_PAL;
}

void sat_postfx_apply(void)
{
    int moved = (pf.set & (PF_OFFSET | PF_SCALE)) != 0;
    int pid = (pf.set & PF_PAL) ? pf.pal_id : PAL_LERP_NONE, pl = (pf.set & PF_PAL) ? pf.pal_l : 0;
    int bc = (pf.set & PF_BLEND) ? pf.blend_c : 0, bl = (pf.set & PF_BLEND) ? pf.blend_l : 0;
    int tinted = pl > 0 || bl > 0, i;

    if (moved || pf.live_moved) {
        /* screen pixel X shows bitmap point x0 + X * inc: (cx, cy) stays put, then the offset moves the picture */
        jo_fixed incx = JO_FIXED_1, incy = JO_FIXED_1, x0, y0;
        int dx = (pf.set & PF_OFFSET) ? pf.dx : 0, dy = (pf.set & PF_OFFSET) ? pf.dy : 0;
        int cx = 0, cy = 0;
        if (pf.set & PF_SCALE) {
            incx = (jo_fixed)(((int32_t)JO_FIXED_1 * 256) / pf.sx);
            incy = (jo_fixed)(((int32_t)JO_FIXED_1 * 256) / pf.sy);
            cx = pf.cx; cy = pf.cy;
        }
        x0 = (jo_fixed)(cx * JO_FIXED_1) - (jo_fixed)(cx + dx) * incx;
        y0 = (jo_fixed)(cy * JO_FIXED_1) - (jo_fixed)(cy + dy) * incy;
        jo_vdp2_zoom_nbg0_fixed(incx, incy);
        jo_vdp2_move_nbg0_fixed(x0, y0);
        pf.live_x0 = x0; pf.live_y0 = y0; pf.live_incx = incx; pf.live_incy = incy;
        pf.live_moved = (uint8_t)moved;
    }
    if (tinted != pf.live_tinted || (tinted && (pid != pf.live_pid || pl != pf.live_pl || bc != pf.live_c ||
                                                bl != pf.live_l))) {
        for (i = 0; i < 256; i++)                    /* 256 writes when it changes: no per-pixel cost */
            sat_fb_set_colour(i, tinted ? camfx_pal_entry(i, pid, pl, (uint8_t)bc, bl) : doomo_palette[i]);
        pf.live_tinted = (uint8_t)tinted;
        pf.live_pid = (uint8_t)pid; pf.live_pl = (uint8_t)pl;
        pf.live_c = (uint8_t)bc; pf.live_l = (uint8_t)bl;
    }
}

void sat_postfx_view(int32_t *x0, int32_t *y0, int32_t *incx, int32_t *incy)
{
    *x0 = pf.live_x0; *y0 = pf.live_y0; *incx = pf.live_incx; *incy = pf.live_incy;
}

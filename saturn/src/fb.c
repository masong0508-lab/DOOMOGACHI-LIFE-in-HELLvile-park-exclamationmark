/* saturn/src/fb.c - the 8bpp frame: drawn by the CPU in work RAM (nat_fb, 320x240), shown by the VDP2 as an NBG0
 * bitmap of 256 colours. The core's master palette is BGR555, the colour RAM's own layout: copied as it is
 * (docs/SATURN.md sections 2 and 4; checked colour by colour in S0). */
#include <jo/jo.h>
#include "sat.h"
#include "native.h"
#include "doomo/palette.h"

static jo_palette pal;
/* Jo Engine's own setter of a screen's priority (vdp2.c: "Internal usage", no public one for NBG0) */
void __jo_vdp2_set_priority(const jo_scroll_screen screen, const unsigned short priority);
static unsigned char *vram;
static int pitch;

void sat_fb_init(void)
{
    int i;
    if (!pal.data) {                            /* (once: main.c's watchdog helper may start the frame buffer again) */
        jo_create_palette(&pal);
        for (i = 1; i < 256; ++i)               /* pal.data[k] is colour index k + 1; index 0 shows the back screen */
            pal.data[i - 1] = doomo_palette[i];
    }
    vram = (unsigned char *)jo_vdp2_start_framebuffer(false, pal.id, &pitch);
    /* the 2D frame in front of the VDP1 (the 3D view, view3d_jo.c): Jo puts NBG0 at priority 1 under the sprites; the
     * frame's index 0 is transparent, so the 3D shows where the core leaves the view's rectangle at 0, and the HUD drawn
     * over the view covers it */
    __jo_vdp2_set_priority(JO_NBG0_SCREEN, 6);
    jo_vdp2_set_sprite_priorities(5, 5, 5, 5);
    jo_disable_all_screens_transparency();     /* (its name says blending; it also makes NBG0's index 0 see-through) */
}

/* VDP2 VRAM is on the B bus: write 32 bits at a time */
void sat_fb_present_wait(void) { jo_dma_wait(); }

void sat_fb_present(void)
{
    int y, x;
    if (!vram)
        return;
    /* the CPU's DMA controller copies the rows to the VDP2 VRAM (B bus): each row starts as the last one ends, and the
     * CPU waits only for the last before the next frame is drawn (plat_begin_frame -> sat_fb_present_wait) */
    (void)x;
    for (y = 0; y < SAT_H; ++y) {
        jo_dma_wait();
        jo_dma_copy_async(nat_fb + y * SAT_W, vram + y * pitch, SAT_W);
    }
}

/* colour RAM entry i (0..255) of the frame's palette (postfx.c: the hardware palette effects) */
void sat_fb_set_colour(int i, uint16_t bgr555)
{
    if (pal.data && i > 0 && i < 256)           /* entry 0 is see-through (the back screen): left alone */
        pal.data[i - 1] = bgr555;
}

/* the frame's palette (0..7): the 3D view's 8-bit textures use the same colours (view3d_jo.c) */
int sat_fb_palette_id(void) { return pal.id; }

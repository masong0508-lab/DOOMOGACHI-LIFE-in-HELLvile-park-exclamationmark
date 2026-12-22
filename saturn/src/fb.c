/* saturn/src/fb.c - the 8bpp frame: drawn by the CPU in work RAM (nat_fb, 320x240), shown by the VDP2 as an NBG0
 * bitmap of 256 colours. The core's master palette is BGR555, the colour RAM's own layout: copied as it is
 * (docs/SATURN.md sections 2 and 4; checked colour by colour in S0). */
#include <jo/jo.h>
#include "sat.h"
#include "native.h"
#include "doomo/palette.h"

static jo_palette pal;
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
}

/* VDP2 VRAM is on the B bus: write 32 bits at a time */
void sat_fb_present(void)
{
    int y, x;
    if (!vram)
        return;
    for (y = 0; y < SAT_H; ++y) {
        const uint32_t *src = (const uint32_t *)(nat_fb + y * SAT_W);
        uint32_t *dst = (uint32_t *)(vram + y * pitch);
        for (x = 0; x < SAT_W / 4; ++x)
            dst[x] = src[x];
    }
}

/* colour RAM entry i (0..255) of the frame's palette (postfx.c: the hardware palette effects) */
void sat_fb_set_colour(int i, uint16_t bgr555)
{
    if (pal.data && i > 0 && i < 256)           /* entry 0 is see-through (the back screen): left alone */
        pal.data[i - 1] = bgr555;
}

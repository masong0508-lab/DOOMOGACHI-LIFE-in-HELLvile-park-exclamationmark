/* saturn/src/sat.h - internals of the Saturn platform layer (docs/SATURN.md). */
#ifndef SATURN_SAT_H
#define SATURN_SAT_H
#include "doomo/doomo.h"

#define SAT_W 320
#define SAT_H 240

void     plat_init_hw(void);
void     sat_fb_init(void);            /* palette to colour RAM, NBG0 8bpp frame buffer (fb.c) */
void     sat_fb_present(void);         /* the frame in work RAM -> VDP2 VRAM */
uint32_t sat_read_pad(void);           /* pad 1 -> BTN_* (pad.c) */
int      sat_regions_load(const char **why);  /* LOW.BIN and CART.BIN from the disc (regions.c) */
#endif

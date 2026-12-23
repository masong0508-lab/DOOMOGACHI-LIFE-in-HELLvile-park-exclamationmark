/* saturn/src/sat.h - internals of the Saturn platform layer (docs/SATURN.md). */
#ifndef SATURN_SAT_H
#define SATURN_SAT_H
#include "doomo/doomo.h"

#define SAT_W 320
#define SAT_H 240

void     plat_init_hw(void);
void     sat_fb_init(void);            /* palette to colour RAM, NBG0 8bpp frame buffer (fb.c) */
void     sat_fb_present(void);
void     sat_fb_present_wait(void);  /* the frame's copy has ended (DMA) */         /* the frame in work RAM -> VDP2 VRAM */
uint32_t sat_read_pad(void);           /* pad 1 -> BTN_* (pad.c) */
void     sat_fb_set_colour(int i, uint16_t bgr555);   /* colour RAM entry i of the frame (fb.c) */
void     sat_postfx_begin(void);       /* the frame's hardware effects: none yet (postfx.c) */
void     sat_postfx_apply(void);       /* scroll, zoom and colour RAM for this frame (postfx.c) */
int      sat_regions_load(const char **why);  /* LOW.BIN and CART.BIN from the disc (regions.c) */
/* artcache.c: the pixels of a packed art pointer (texture, sky or sprite frame), decoded on demand; other pointers
 * come back unchanged. Valid until the next call. */
const uint8_t *sat_art_pix(const uint8_t *p);
void sat_art_stats(uint32_t *decodes, uint32_t *drops);
const uint8_t *sat_art_peek(const uint8_t *p);  /* sat_art_pix() decoding nothing: NULL when not in the cache */
void    *sat_view3d_scratch(unsigned *bytes, unsigned *epoch);   /* the 3D view's quad buffer, free between its frames */

int      sat_overlay_init(const char **why);   /* OVL.BIN's header: the scene overlay groups (overlay.c) */
uint32_t sat_overlay_loads(void);

int      sat_fb_palette_id(void);      /* the frame's palette (fb.c) */
uint32_t sat_view3d_uploads(void);    /* textures sent to the VDP1 VRAM (view3d_jo.c) */


/* SAT_FPS=1 test builds: time spent per kind of drawing a frame (plat_saturn.c); nothing in a normal build */
enum { PF_GAME, PF_IMG, PF_RECT, PF_TEXT, PF_PRES, PF_3D, PF_OW, PF_OWG, PF_OWS, PF_OWB, PF_OWT, PF_JO3D, PF_N };
#if defined(SAT_SHOW_FPS) && !defined(SAT_NO_PROF)   /* (SAT_FPS=2: the frame rate alone, the true speed) */
void sat_prof_push(int kind);
void sat_prof_pop(void);
#define SAT_PROF(k)  sat_prof_push(k)
#define SAT_PROF_END sat_prof_pop()
#else
#define SAT_PROF(k)  ((void)0)
#define SAT_PROF_END ((void)0)
#endif


/* ground.c: the town's ground on NBG1 (overworld.c's NAT_OW_GROUND_LAYER) */
void     sat_ground_init(void);
void     sat_ground_begin_frame(void);
void     sat_ground_present(void);
void     sat_ground_view(int ox, int oy, int ow, int oh, int scrollx, int scrolly);
uint8_t *sat_ground_slot(int tx, int ty, uint32_t ka, uint32_t kb);
void     sat_ground_put(int tx, int ty);
uint8_t  sat_ground_under(const uint8_t *p);
uint8_t  sat_ground_under_xy(int sx, int sy);
void     sat_dl_flush(void);
int      sat_view3d_drawn(void);            /* view3d_jo.c: the 3D view drew this frame */
void     sat_view3d_new_frame(void);
int      sat_postfx_busy(void);             /* postfx.c: a full-screen effect is set this frame */
void     sat_dl_hold(int on);               /* plat_saturn.c: 1 = flush and draw straight (the 3D view, the town), 0 = record again */                /* plat_saturn.c: draw the recorded 2D calls now (both CPUs, S9) */
void     sat_view3d_scratch_spoil(void);    /* view3d_jo.c: the buffer's start was borrowed (test builds) */
int      sat_ground_used(void);            /* the town's ground is on NBG1 this frame (its frame pixels 0 show it) */   /* the same for frame pixel (sx, sy) that is 0 */
/* postfx.c: NBG0's shake and zoom as the VDP2 shows them now (the ground layer follows them) */
void     sat_postfx_view(int32_t *x0, int32_t *y0, int32_t *incx, int32_t *incy);

/* audio_sat.c: the waves, the noise and the effects into the sound RAM (after regions.c) */
void sat_audio_init(void);

#endif

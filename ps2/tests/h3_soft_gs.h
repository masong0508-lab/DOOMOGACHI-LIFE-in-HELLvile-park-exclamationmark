/* Host software GS for the Hoof field packets (see h3_soft_gs.c). */
#ifndef H3_SOFT_GS_H
#define H3_SOFT_GS_H
#include "../src/hoof3d/h3_gif.h"
extern uint32_t h3soft_frame[H3_H*H3_W]; /* 0x00BBGGRR */
extern unsigned long h3soft_pixels, h3soft_tris, h3soft_pick;
extern int h3soft_pick_x, h3soft_pick_y;
void h3soft_reset(void);
void h3soft_upload(unsigned tbp, unsigned w, unsigned h, const uint32_t *rgba);
int h3soft_run(const H3Qword *q, unsigned n);
#endif

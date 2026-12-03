/* Acting helpers for the fair: a gesture has an arrival, hold and return.
 * Captions stay out of the action; carried objects follow the rendered grip. */
#ifndef FAIR_ACTING_H
#define FAIR_ACTING_H
#include "fair_common.h"
#include "rig.h"
static inline float fa_beat(float t,float a,float b,float c,float d) {
    return seg(t,a,b)*(1-seg(t,c,d));
}
#include "acting_caption.h"
static inline void fa_case(float scale) {
    float x=rig_hand_x[1],y=rig_hand_y[1];
    wd_rect(x-4.8f*scale,y+1.0f*scale,9.6f*scale,7.0f*scale,PAL_PAINT(PAINT_CARAMEL,1),INK);
    wd_line(x-4.7f*scale,y+3.2f*scale,x+4.7f*scale,y+3.2f*scale,0.35f*scale,PAL_PAINT(PAINT_CARAMEL,0));
    wd_blob(x+2.1f*scale,y+5.5f*scale,1.25f*scale,1.2f*scale,0,PAL_PAINT(PAINT_ROSE,2),0);
    wd_line(x-2*scale,y,x+2*scale,y,0.55f*scale,PAL_PAINT(PAINT_CHOCOLATE,1));
    rig_grip(1,0,0.8f*scale);
}
#endif

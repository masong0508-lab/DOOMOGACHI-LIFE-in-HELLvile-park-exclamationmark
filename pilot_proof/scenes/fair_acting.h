/* Acting helpers for the fair: a gesture has an arrival, hold and return.
 * Captions stay out of the action; carried objects follow the rendered grip. */
#ifndef FAIR_ACTING_H
#define FAIR_ACTING_H
#include "fair_common.h"
#include "rig.h"
static inline float fa_beat(float t,float a,float b,float c,float d) {
    return seg(t,a,b)*(1-seg(t,c,d));
}
static inline void fa_caption(const char *s,float t,float cue,float len) {
    if(t<cue||t>=cue+len)return;
    char lines[4][96]={{0}}; int row=0,used=0;
    while(*s&&row<4) {
        while(*s==' ')++s;
        const char *e=s;while(*e&&*e!=' ')++e;
        int n=(int)(e-s);if(!n)break;
        if(n>90)n=90;
        char test[96];int k=0;
        if(used){memcpy(test,lines[row],(size_t)used);k=used;test[k++]=' ';}
        if(k+n>=95){row++;used=0;if(row>=4)break;k=0;}
        memcpy(test+k,s,(size_t)n);test[k+n]=0;
        if(k&&tk_text_w(test,1)>224){row++;used=0;if(row>=4)break;memcpy(lines[row],s,(size_t)n);lines[row][n]=0;used=n;}
        else{strcpy(lines[row],test);used=k+n;}
        s=e;
    }
    int count=row<4?row+1:4,top=TH-count*9-4;
    tk_rect(0,top,TW,TH-top,PAL_PAINT(PAINT_NAVY,0));
    for(int i=0;i<count;i++)tk_text((TW-tk_text_w(lines[i],1))/2,top+2+i*9,lines[i],PAL_UI_CREAM,1);
}
static inline void fa_case(float scale) {
    float x=rig_hand_x[1],y=rig_hand_y[1];
    wd_rect(x-4.8f*scale,y+1.0f*scale,9.6f*scale,7.0f*scale,PAL_PAINT(PAINT_CARAMEL,1),INK);
    wd_line(x-4.7f*scale,y+3.2f*scale,x+4.7f*scale,y+3.2f*scale,0.35f*scale,PAL_PAINT(PAINT_CARAMEL,0));
    wd_blob(x+2.1f*scale,y+5.5f*scale,1.25f*scale,1.2f*scale,0,PAL_PAINT(PAINT_ROSE,2),0);
    wd_line(x-2*scale,y,x+2*scale,y,0.55f*scale,PAL_PAINT(PAINT_CHOCOLATE,1));
    rig_grip(1,0,0.8f*scale);
}
#endif

/* EC3: one card, two passes. The flame listens to the right; the gate
 * stays shut. The return never establishes Hellvile. Five seconds each. */
#ifndef EYECATCH_CANDLES_H
#define EYECATCH_CANDLES_H
#include "eyecatch_lantern.h"
static inline void ec3_draw(int f,int returning){
    float a=f*6.28318530718f/150.f;
    static const uint8_t sky[]={PAL_PAINT(PAINT_SKY,1),PAL_PAINT(PAINT_LAVENDER,2),PAL_RAMP(RAMP_PASTEL_PINK,6),PAL_RAMP(RAMP_PEACH,6)};
    tk_vgrad(0,0,TW,TH,sky,4);wd_cam(0,-38,1.4f);Banner b={0};set_bandstand(0,&b,0);
    rig_lod=0;rig_lod_z=0;rig_hug_layer=RIG_ALL;rig_shadow=0;
    if(returning){Skin k=sk_mascotty();k.s=.20f;Pose p;pose_rest(&p,37,-61);rig_draw(&k,&p,NULL,0);}
    tk_post_darken(12);wd_cam(120,80,1);
    /* A rail with actual thickness, candle dishes and two spent wicks. */
    wd_quad(16,110,224,110,232,121,8,121,PAL_PAINT(PAINT_CARAMEL,1),INK);
    wd_rect(8,121,224,12,PAL_PAINT(PAINT_CHOCOLATE,1),INK);
    for(int i=0;i<3;i++){
        float x=57+i*63,y=111,h=36+i*2;
        wd_blob_ol(x,y,18,5,0,PAL_PAINT(PAINT_HONEY,1),INK,WB_SHADE);
        wd_rect(x-9,y-h,18,h,PAL_PAINT(PAINT_BONE,2),INK);
        wd_rect(x-6,y-h+4,3,h-7,PAL_WHITE,0);
        wd_blob_ol(x,y-h,9,3.2f,0,PAL_UI_CREAM,INK,0);
        wd_line(x,y-h,x,y-h-5,1.1f,PAL_PAINT(PAINT_CHOCOLATE,0));
        if(i<2){
            /* looping question-mark curls, attached to the wick and
             * no abrupt teleport at the seam of the five-second loop */
            float lastx=x,lasty=y-h-6;
            for(int j=1;j<=18;j++){float q=j/18.f,xx=x+5.1f*sinf(q*4.3f+i*.7f)+1.5f*q*sinf(a+q*5+i),yy=y-h-6-q*29;
                wd_line(lastx,lasty,xx,yy,1.15f*(1-.55f*q),j<9?PAL_PAINT(PAINT_CHARCOAL,1):PAL_GRAY);lastx=xx;lasty=yy;}
        }else{
            float tilt=(returning?.56f:.0f)+.055f*sinf(a),height=14+.7f*cosf(a);
            float tip=x+sinf(tilt)*height;
            wd_blob_ol(x+(tip-x)*.43f,y-h-6-height*.48f,5.4f,height*.62f,tilt,PAL_PAINT(PAINT_HONEY,1),PAL_PAINT(PAINT_TANGERINE,0),0);
            wd_blob(x+(tip-x)*.44f,y-h-6-height*.37f,2.7f,height*.40f,tilt,PAL_PAINT(PAINT_LEMON,2),0);
            wd_blob(x+(tip-x)*.32f,y-h-8,1.5f,2.8f,tilt,PAL_UI_CREAM,0);
        }
    }
    tk_circle(213,21,17,PAL_UI_CREAM);tk_ring(213,21,17,PAL_PAINT(PAINT_CARAMEL,0));
    tk_line(213,21,208,10,INK);tk_line(213,21,211,6,INK);tk_circle(213,21,2,INK);
    tk_text_outline(198,41,"22:59",PAL_UI_CREAM,INK,1);
    tk_text_outline((TW-tk_text_w("BOREagotchi TIME!",2))/2,138,"BOREagotchi TIME!",PAL_PAINT(PAINT_MAGENTA,0),PAL_UI_CREAM,2);
    /* No added flash until a photosensitivity review of the final master. */
}
static inline void ec3_music(int returning){
    if(!returning)tk_slide(0,.12,86,48,TKV_NOISE,.13f);
    ec1_music(returning);
}
#endif

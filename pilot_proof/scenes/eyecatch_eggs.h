/* Second break: the same hanging shell pair at 21:40. The return changes
 * the passenger in the second shell, not the layout or the clock. */
#ifndef EYECATCH_EGGS_H
#define EYECATCH_EGGS_H
#include "eyecatch_lantern.h"
static inline void ec2_shell(float x,float y,float tilt){
    float l=x-26,r=x+26,base=y+21;
    wd_blob_ol(x,y+2,27,23,tilt,PAL_PAINT(PAINT_BONE,2),INK,WB_SHADE);
    /* The broken lip is a connected zigzag, with a shaded hollow. */
    wd_blob_ol(x,y-9,24,9,tilt,PAL_PAINT(PAINT_HONEY,0),INK,WB_SHADE);
    wd_quad(l,y-4,l+7,y-1,l+14,y-10,l+22,y-2,PAL_PAINT(PAINT_BONE,2),INK);
    for(int i=0;i<4;i++){float a=l+7+i*11;wd_tri(a,y-1,a+5,y-9,a+11,y-2,PAL_PAINT(PAINT_BONE,2));wd_line(a,y-1,a+5,y-9,.6f,INK);wd_line(a+5,y-9,a+11,y-2,.6f,INK);}
    wd_line(x-18,y+12,x-8,base-1,.65f,PAL_PAINT(PAINT_BONE,0));
    wd_blob(x-13,y+8,4.5f,2.3f,tilt,PAL_WHITE,0);
}
static inline void ec2_draw(int f,int returning){
    float a=f*6.28318530718f/150.f;
    static const uint8_t sky[]={PAL_PAINT(PAINT_SKY,1),PAL_PAINT(PAINT_LAVENDER,2),PAL_RAMP(RAMP_PASTEL_PINK,6),PAL_RAMP(RAMP_PEACH,6)};
    tk_vgrad(0,0,TW,TH,sky,4);wd_cam(0,-38,1.4f);Banner b={0};set_bandstand(0,&b,0);
    rig_lod=0;rig_lod_z=0;rig_shadow=0;rig_hug_layer=0;
    if(returning){Skin k=sk_mascotty();k.s=.20f;Pose p;pose_rest(&p,72,-10);rig_draw(&k,&p,NULL,0);}
    tk_post_darken(12);
    wd_cam(120,80,1);float x0=75+2.5f*sinf(a),x1=165+2.0f*sinf(a+.5f),y=83+.8f*cosf(a);
    wd_line(-5,19,245,19,1.3f,PAL_PAINT(PAINT_CHOCOLATE,0));
    wd_line(75,19,x0,y-18,1.1f,PAL_PAINT(PAINT_CARAMEL,0));wd_line(165,19,x1,y-18,1.1f,PAL_PAINT(PAINT_CARAMEL,0));
    /* The little figures are partially hidden by the shell rim. */
    Pet p;rig_pet_rest(&p,x0,y-13,2.55f,0);p.mouth=0;p.horn=0;p.breath=0;p.blink=-1;rig_lod=1;rig_pet_draw(&p);
    if(returning){wd_blob_ol(x1,y-25,15,14,0,PAL_PAINT(PAINT_GRAPE,1),INK,WB_SHADE);for(int q=-1;q<=1;q+=2){wd_tri(x1+q*7,y-35,x1+q*16,y-43,x1+q*14,y-30,PAL_PAINT(PAINT_CHERRY,1));wd_blob(x1+q*6,y-26,3.2f,4.1f,0,PAL_PAINT(PAINT_CHERRY,2),0);}wd_blob(x1,y-18,5,1.8f,0,INK,0);}
    else{rig_pet_rest(&p,x1,y-13,2.55f,0);p.mouth=0;p.horn=1;p.breath=0;p.blink=-1;rig_pet_draw(&p);}
    ec2_shell(x0,y,.015f*sinf(a));ec2_shell(x1,y,.015f*sinf(a+.5f));
    tk_rect(103,47,34,13,PAL_WHITE);tk_frame(103,47,34,13,PAL_PAINT(PAINT_GRAPE,0));tk_text(106,50,"beep.",PAL_PAINT(PAINT_GRAPE,0),1);
    tk_circle(213,21,17,PAL_UI_CREAM);tk_ring(213,21,17,PAL_PAINT(PAINT_CARAMEL,0));
    tk_line(213,21,205,18,INK);tk_line(213,21,202,27,INK);tk_circle(213,21,2,INK);tk_text_outline(198,41,"21:40",PAL_UI_CREAM,INK,1);
    tk_text_outline(42,132,"BOREagotchi TIME!",PAL_PAINT(PAINT_MAGENTA,0),PAL_UI_CREAM,2);
    if(returning&&f>=93&&f<126)tk_text_outline(75,149,"[a lower beep]",PAL_WHITE,INK,1);
    /* Low-luminance color change only, not a flashing white screen. */
    if(returning&&f<4)tk_post_hellify(4-f);
}
static inline void ec2_music(int returning){
    if(!returning){tk_note(0,.10,65,TKV_NOISE,.28f);tk_slide(.02,.08,95,58,TKV_NOISE,.18f);}
    ec1_music(returning);
    if(returning)tk_note(3.10,.16,54,TKV_SQ25,.13f);
}
#endif

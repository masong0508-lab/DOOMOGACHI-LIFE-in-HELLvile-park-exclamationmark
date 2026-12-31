/* Shared Act Two ritual staging. Original soundtrack and scene clocks are
 * authoritative; movement is evaluated from the frame, not previous draws. */
#ifndef CLERGY_ACTING_H
#define CLERGY_ACTING_H
#include "panic_acting.h"
/* from the gust in SC32 on, the south half of the bandstand stands open */
static inline void ca_stage(float t) {pa_reset();set_south_open=1;fog_night(t);set_south_open=0;tk_post_darken(2);}
static inline void ca_pose(Pose *p,float x,float y,float yaw,float gaze,float gy){
    pose_rest(p,x,y);p->plant=1;p->turn=yaw*.78f;
    act_focus(p,yaw,gaze,gy,1);p->armL=.34f;p->armR=.43f;
    p->elbL=-.22f;p->elbR=-.30f;p->eyes=EY_DOT;p->mshape=MO_FLAT;
    p->browL=.17f;p->browR=.12f;
}
static inline void ca_talk(Pose *p,float m){p->mshape=m>.04f?MO_SAY:MO_FLAT;p->say=m>.55f?SAY_WIDE:SAY_SMALL;p->mouth=fminf(1,m);}
static inline void ca_bone(float t,float inspect,float energy,float yawn){
    Bones b;bones_default(&b,-40,-10,1,t*30);bones_lod=1;
    b.open=1;b.possess=1;b.hitL=.09f;b.hitR=.12f+.14f*inspect;
    b.look=.25f+.48f*inspect;b.lean=.045f*inspect;b.hip_dy=7.3f*inspect;
    b.squash=1-.09f*inspect+.04f*yawn;b.skull_tilt=.045f*inspect-.11f*yawn;
    b.jaw=.06f+.73f*yawn;b.rib_gap=.035f*energy+.12f*yawn;
    int note=(int)floorf(t/.22f);if(note<0)note=0;
    b.ring[(note%8)%6]=energy*(1-fmodf(fmaxf(0,t),.22f)/.22f);
    bones_draw(&b);fog_rib_light(&b,.28f+.54f*energy+.12f*yawn);fog_red_eyes(&b,3);
}
static inline void ca_tray(void){
    /* The altar has a top plane, legs and a lip. The candle bases all
     * sit on the top at -18, not in the air in front of the performers. */
    wd_rect(-10,-17,20,8,PAL_PAINT(PAINT_CHOCOLATE,1),INK);
    wd_rect(-8,-9,2,4,PAL_PAINT(PAINT_CARAMEL,0),INK);
    wd_rect(6,-9,2,4,PAL_PAINT(PAINT_CARAMEL,0),INK);
    wd_quad(-12,-18,9,-18,12,-15,-9,-15,PAL_PAINT(PAINT_HONEY,1),INK);
    wd_line(-9,-15,12,-15,.5f,PAL_PAINT(PAINT_CARAMEL,0));
}
static inline void ca_candle(float x,float base,float t,int flame,float extinction){
    wd_blob_ol(x,base,2.05f,.70f,0,PAL_PAINT(PAINT_HONEY,1),INK,WB_SHADE);
    wd_rect(x-1.35f,base-5.2f,2.7f,5.2f,PAL_PAINT(PAINT_BONE,2),INK);
    wd_line(x-.65f,base-4.6f,x-.65f,base-.7f,.28f,PAL_WHITE);
    wd_line(x,base-5.7f,x,base-5.1f,.32f,INK);
    if(flame){float sw=.18f*sinf(t*11+x);wd_blob_ol(x+sw,base-7.2f,1.25f,2.0f,sw,PAL_PAINT(PAINT_HONEY,1),INK,0);wd_blob(x+sw,base-7.3f,.63f,1.25f,sw,PAL_PAINT(PAINT_LEMON,2),0);}
    else if(extinction>=0&&extinction<1.5f){
        for(int i=0;i<3;i++){float q=extinction+.12f*i;float a=1-seg(q,.6f,1.7f);if(a>.08f)wd_blob(x+.8f*sinf(q*5+i),base-6-q*4.5f,1.0f*a,.6f*a,0,PAL_GRAY_L,0);}
    }
}
static inline void ca_candles(float t,float first,float out){
    for(int i=0;i<3;i++)if(t>=first+.5f*i){int off=(i==0&&out>=0&&t>=out);ca_candle(-7+i*7,-18,t,!off,off?t-out:-1);}
}
static inline void ca_watch_insert(float t,float start){
    /* Macro view of the same examination. Sleeve, palm and two fingers
     * remain connected to the wrist bone; the watch's stem joins its chain. */
    tk_clear(PAL_PAINT(PAINT_GRAPE,0));wd_cam(120,80,1);
    wd_tube(-18,136,46,121,16,14,INK,PAL_PAINT(PAINT_BUBBLEGUM,0),PAL_PAINT(PAINT_BUBBLEGUM,1),PAL_PAINT(PAINT_BUBBLEGUM,2));
    wd_tube(34,136,83,113,5,4,INK,PAL_PAINT(PAINT_BONE,0),PAL_PAINT(PAINT_BONE,2),PAL_WHITE);
    wd_blob_ol(46,121,14,11,-.35f,PAL_PAINT(PAINT_MINT,2),INK,WB_SHADE);
    for(int i=0;i<2;i++)wd_plush(51+i*5,116,62+i*5,110,3,INK,PAL_PAINT(PAINT_MINT,2));
    wd_line(184,0,150,27,1.8f,PAL_PAINT(PAINT_HONEY,1));wd_line(150,27,135,33,1.5f,PAL_PAINT(PAINT_HONEY,1));
    wd_rect(127,28,16,12,PAL_PAINT(PAINT_HONEY,1),INK);
    tk_circle(135,77,45,PAL_PAINT(PAINT_HONEY,1));tk_circle(135,77,39,PAL_UI_CREAM);tk_ring(135,77,40,PAL_PAINT(PAINT_CARAMEL,0));
    for(int i=0;i<12;i++){float a=i*0.5235988f;tk_rect(134+(int)(cosf(a)*33),76+(int)(sinf(a)*33),2,2,PAL_PAINT(PAINT_NAVY,1));}
    float tick=floorf(fmaxf(0,t-start)*2),a=-1.5707963f+tick*.1047198f;
    tk_line(135,77,145,59,PAL_PAINT(PAINT_NAVY,1));tk_line(135,77,135+(int)(cosf(a)*33),77+(int)(sinf(a)*33),PAL_UI_RED);tk_circle(135,77,2,PAL_PAINT(PAINT_NAVY,1));
    if(fmodf(fmaxf(0,t-start),.5f)<.10f)tk_text_outline(191,24,"tik",PAL_UI_CREAM,PAL_PAINT(PAINT_GRAPE,0),1);
}
#endif

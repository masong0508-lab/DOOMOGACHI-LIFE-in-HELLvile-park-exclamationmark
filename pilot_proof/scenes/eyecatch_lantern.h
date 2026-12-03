/* First ad-break pair, SC28/29. One matching layout, one persistent
 * lighting change, five seconds each. Uses the real title hook notes. */
#ifndef EYECATCH_LANTERN_H
#define EYECATCH_LANTERN_H
#include "fair_acting.h"
static inline void ec1_draw(int frame,int returning){
    const float pi=3.14159265f,t=frame/150.f,phase=t*2*pi;
    float sway=1.8f*sinf(phase),lift=.6f*cosf(phase);
    static const uint8_t sky[]={PAL_PAINT(PAINT_SKY,1),PAL_PAINT(PAINT_LAVENDER,2),PAL_RAMP(RAMP_PASTEL_PINK,6),PAL_RAMP(RAMP_PEACH,6)};
    tk_vgrad(0,0,TW,TH,sky,4);wd_cam(0,-38,1.4f);
    Banner b={0};set_bandstand(0,&b,0);
    /* Use the same scene layout on the return. Mascotty appears as a
     * motionless eight-pixel figure; no extra view beyond the Wall. */
    if(returning){rig_lod=0;rig_shadow=0;rig_lod_z=0;rig_hug_layer=0;Skin k=sk_mascotty();k.s=.20f;Pose p;pose_rest(&p,72,-10);rig_draw(&k,&p,NULL,0);}
    tk_post_darken(returning?6:12);
    wd_cam(TW*.5f,TH*.5f,1);
    float x=120+sway,y=78+lift;
    wd_line(120,0,x,y-48,1.0f,PAL_PAINT(PAINT_CHOCOLATE,0));
    uint8_t rim=returning?PAL_PAINT(PAINT_GRAPE,0):PAL_PAINT(PAINT_CARAMEL,0);
    uint8_t paper=returning?PAL_PAINT(PAINT_LAVENDER,1):PAL_PAINT(PAINT_LEMON,2),shade=returning?PAL_PAINT(PAINT_GRAPE,1):PAL_PAINT(PAINT_HONEY,1);
    wd_blob_ol(x,y,57,47,0,paper,rim,WB_SHADE);
    for(int i=-3;i<=3;i++){
        float q=i/3.f;wd_line(x+q*26,y-39,x+q*50,y-2,.6f,shade);wd_line(x+q*50,y-2,x+q*26,y+40,.6f,shade);
    }
    wd_rect(x-26,y-46,52,6,rim,INK);wd_rect(x-23,y+39,46,6,rim,INK);
    wd_line(x,y+45,x,y+55,.8f,rim);wd_blob_ol(x,y+55,3,4,0,shade,rim,WB_SHADE);
    if(returning){
        /* Light seems to come through six inner bars, not a flashing
         * filter. The original printed logo is still legible. */
        for(int i=0;i<6;i++)wd_blob(x,y-27+i*10.4f,39-fabsf(i-2.5f)*3,1.5f,0,PAL_PAINT(PAINT_LAVENDER,2),0);
    }
    const char *top="BOREagotchi",*bot="TIME!",*tag="in HELLVILE",*tail="PARK...";
    tk_text_outline((int)x-tk_text_w(top,1)/2,(int)y-22,top,returning?PAL_WHITE:PAL_PAINT(PAINT_MAGENTA,0),returning?rim:PAL_UI_CREAM,1);
    tk_text_outline((int)x-tk_text_w(bot,2)/2,(int)y-10,bot,returning?PAL_PAINT(PAINT_LAVENDER,2):PAL_PAINT(PAINT_MAGENTA,0),returning?rim:PAL_UI_CREAM,2);
    tk_text_outline((int)x-tk_text_w(tag,1)/2,(int)y+12,tag,returning?PAL_WHITE:PAL_PAINT(PAINT_TEAL,0),returning?rim:PAL_UI_CREAM,1);
    tk_text_outline((int)x-tk_text_w(tail,1)/2,(int)y+22,tail,returning?PAL_WHITE:PAL_PAINT(PAINT_TEAL,0),returning?rim:PAL_UI_CREAM,1);
    /* Same clock at 21:00; its hands never move over either card. */
    tk_circle(214,22,17,PAL_UI_CREAM);tk_ring(214,22,17,rim);tk_line(214,22,214,10,rim);tk_line(214,22,203,22,rim);tk_circle(214,22,2,rim);tk_text_outline(199,41,"21:00",PAL_UI_CREAM,rim,1);
    if(returning&&frame<4){tk_post_hellify(8-frame*2);tk_post_darken(6+frame*2);}
}
static inline void ec1_music(int returning){
    /* 180 BPM from the title. The existing HOOK / RIFF notes occupy
     * two four-beat bars, then ring out. Scratch synth, no new vocal. */
    const double beat=1.0/3.0;
    tk_note(0,.035,66,TKV_NOISE,.10f);tk_note(0,.30,84,TKV_SINE,.24f);tk_note(.12,.30,79,TKV_SINE,.19f);
    static const int hook[]={67,67,70,67,75},riff_notes[]={48,48,51,48,48,54};
    for(int bar=0;bar<2;bar++){
        if(!returning)for(int j=0;j<5;j++)tk_note((bar*4+j*.5)*beat,(j==4?.95:.43)*beat,hook[j]+12,TKV_TRI,.18f);
        else for(int j=0;j<6;j++)tk_note((bar*4+(j<4?j*.5:j-2))*beat,(j<4?.44:.92)*beat,riff_notes[j]+12,TKV_TRI,.18f);
        for(int i=0;i<4;i++)tk_note((bar*4+i)*beat,.9*beat,returning?36:51,TKV_SINE,.11f);
    }
    if(returning){tk_note(8*beat,.45,79,TKV_SINE,.13f);tk_note(8*beat+.09,.45,75,TKV_TRI,.12f);}
}
#endif

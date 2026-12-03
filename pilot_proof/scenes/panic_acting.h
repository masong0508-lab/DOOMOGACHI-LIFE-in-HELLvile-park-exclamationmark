/* Shared Act Two staging, deterministic at any frame. The only moving
 * crowd in these shots is a cast of adults. The child gag is a separate
 * cut, away from the fog. No gameplay engine or title changes. */
#ifndef PANIC_ACTING_H
#define PANIC_ACTING_H
#include "fog_acting.h"
static inline void pa_reset(void){
    rig_lod=1;rig_lod_z=0;rig_hug_layer=RIG_ALL;rig_shadow=PAL_PAINT(PAINT_NAVY,0);
    mayor_lod=1;bones_lod=1;
}
/* Distance drives the same foot plant calculation as the title. Paths
 * remain in their own depth lanes; wrap only beyond both camera edges.
 * Reaction offsets are deliberate, never per-frame random decisions. */
static inline Skin pa_citizen(int i){
    /* Generic adult festival-goers, not duplicate named protagonists. */
    static const int kinds[]={SK_CAT,SK_BEAR,SK_FROG,SK_SHEEP,SK_GHOUL,SK_CAT};
    static const uint8_t fur[]={PAL_PAINT(PAINT_HONEY,2),PAL_PAINT(PAINT_CARAMEL,1),PAL_PAINT(PAINT_MINT,1),PAL_PAINT(PAINT_BONE,2),PAL_PAINT(PAINT_LAVENDER,1),PAL_PAINT(PAINT_ROSE,2)};
    static const uint8_t shade[]={PAL_PAINT(PAINT_CARAMEL,1),PAL_PAINT(PAINT_CHOCOLATE,1),PAL_PAINT(PAINT_TEAL,0),PAL_PAINT(PAINT_BONE,1),PAL_PAINT(PAINT_GRAPE,1),PAL_PAINT(PAINT_ROSE,1)};
    static const uint8_t cloth[]={PAL_PAINT(PAINT_TEAL,1),PAL_PAINT(PAINT_COBALT,1),PAL_PAINT(PAINT_LEMON,1),PAL_PAINT(PAINT_ROSE,1),PAL_PAINT(PAINT_MINT,0),PAL_PAINT(PAINT_GRAPE,1)};
    int j=i%6;Skin k={kinds[j],1,fur[j],shade[j],cloth[(i+i/6)%6],PAL_PAINT(PAINT_BONE,1),RX_JACKET,.fat=.045f*(i%3)};
    return k;
}
static inline void pa_crowd(float clock,float look,float ground,float scale,float room){
    pa_reset();rig_lod=0;
    for(int i=0;i<12;i++){
        float delay=.12f*(i%6),t=fmaxf(0,clock-delay),dir=i&1?1.f:-1.f;
        float v=(25+3*(i%4))*scale;
        float age=fminf(t,.5f),dist=v*(age*age+fmaxf(0,t-.5f));
        float lane=ground+9*(i/4)+(dir>0?2.5f:-2.5f),base=-139+25*(i%6)+19*(i/6);
        float x=base+dir*dist;
        x=fmodf(x+190,380);if(x<0)x+=380;x-=190;
        /* Bend the distant lanes around the quiet space, not through Sunny.
         * The lane shift is continuous in x and keeps the runner moving. */
        if(room>0)lane-=room*.24f*(1-seg(fabsf(x),room*.40f,room+9));
        Skin k=pa_citizen(i);k.s=scale*(.54f+.035f*(i/4));
        Pose p;pose_rest(&p,x,lane);p.turn=dir*(.3f+.60f*seg(t,0,.55f));
        act_focus(&p,lerp(-dir*.4f,dir*.86f,seg(t,.10f,.60f))*(1-.72f*look),dir*(1-2*look),-.12f,1);
        p.plant=1;p.armL=.35f;p.armR=.55f;p.browL=.38f;p.browR=.22f;
        p.mshape=MO_O;p.mouth=.28f+.08f*(i%3);p.eyes=EY_DOT;p.pupil=-.35f;
        if(t>0){float amount=seg(t,0,.5f);act_stride(&p,dir*dist,8.2f*scale,amount);p.step=1;}
        p.head_tilt=-dir*.06f*(1-look);p.pawL=PW_FIST;p.pawR=PW_FIST;p.elbL-=.1f*(i%3);p.elbR+=.08f*(i%3);
        if(i%5==0){p.armR+=.22f;p.browR=.48f;}
        rig_draw(&k,&p,NULL,clock*30+i*13);
    }
    pa_reset();
}
/* The rib movement follows the rig's own transform rather than an
 * independent bouncing effect. Stiff skull and stopped mallets are
 * important to the possession gag. */
static inline void pa_bones(float t,float look,float energy,float swell){
    Bones b;bones_default(&b,-40,-10,1,0);bones_lod=1;
    b.possess=1;b.open=1;b.look=look;b.skull_tilt=.035f*look;
    b.hitL=.08f;b.hitR=.13f;b.rib_gap=.02f*energy+.17f*swell;
    b.rib_dx=.12f*energy*sinf(t*20);b.squash=1+.08f*swell;b.t=t*30;
    int note=(int)floorf(t/.22f);if(note<0)note=0;
    static const int ribs[]={2,1,0,1,2,4,1,0};
    b.ring[ribs[note%8]]=energy*(1-fmodf(fmaxf(0,t),.22f)/.22f);
    bones_draw(&b);fog_rib_light(&b,.21f+.60f*energy+.12f*swell);fog_red_eyes(&b,3);
}
static inline void pa_hay(float x,float y){
    wd_rect(x-10,y-8,20,8,PAL_PAINT(PAINT_HONEY,1),INK);
    for(int i=0;i<6;i++)wd_line(x-9+i*3.3f,y-7,x-7+i*3.3f,y-1,.35f,PAL_PAINT(PAINT_HONEY,2));
    wd_line(x-4,y-8,x-4,y,.65f,PAL_PAINT(PAINT_CARAMEL,0));wd_line(x+4,y-8,x+4,y,.65f,PAL_PAINT(PAINT_CARAMEL,0));
}
/* Smooth deceleration and restart, with a fixed foot phase while held. */
static inline float pa_pause_clock(float t,float a,float b){
    const float r=.20f;float x=t-a;
    if(x<=0)return t;if(x<r)return a+x-x*x/(2*r);
    if(t<b)return a+r*.5f;
    x=t-b;if(x<r)return a+r*.5f+x*x/(2*r);
    return t-(b-a);
}
/* HaHaland fair lanes after the blackout. The lantern shells stay dark.
 * A low-value backdrop, receding paving and real stall silhouettes
 * separate the characters from the earlier flat green storyboard stage. */
static inline void pa_fair(float t,float horizon){
    static const uint8_t sky[]={PAL_PAINT(PAINT_NAVY,0),PAL_PAINT(PAINT_NAVY,1),PAL_PAINT(PAINT_GRAPE,0)};
    tk_vgrad(0,0,TW,TH,sky,3);
    for(int i=0;i<38;i++){uint32_t h=tk_hash(71+i*67);tk_px((int)wd_sx(-230.0f+(float)(h%460)),(int)wd_sy(-150.0f+(float)((h>>9)%65)),PAL_PAINT(PAINT_LAVENDER,1));}
    for(int i=-7;i<=7;i++){
        float x=i*29.f,y=horizon-17-(i&1)*3;
        wd_rect(x-13,y,26,19+(i&1)*3,PAL_PAINT(PAINT_GRAPE,0),PAL_PAINT(PAINT_NAVY,0));
        wd_tri(x-15,y+1,x+15,y+1,x,y-9,PAL_PAINT(PAINT_TEAL,0));
        wd_rect(x-10,y+4,20,9,PAL_PAINT(PAINT_CHOCOLATE,0),PAL_PAINT(PAINT_NAVY,0));
        for(int j=0;j<5;j++)wd_rect(x-12+j*5,y+1,4.8f,3,(i+j)&1?PAL_PAINT(PAINT_LAVENDER,0):PAL_PAINT(PAINT_TEAL,1),0);
        wd_rect(x-11,y+14,22,3,PAL_PAINT(PAINT_CARAMEL,0),INK);
    }
    wd_rect(-400,horizon,800,240,PAL_RAMP(RAMP_WOOD,2),0);
    for(int i=0;i<8;i++){float y=horizon+i*3.8f+i*i*.42f;wd_line(-300,y,300,y,.3f,PAL_RAMP(RAMP_WOOD,1));}
    for(int i=-18;i<19;i++)wd_line(i*9.f,horizon,i*23.f,horizon+105,.25f,PAL_RAMP(RAMP_WOOD,1));
    for(int i=-7;i<8;i++){float x=i*28.f,y=horizon-41+.25f*sinf(t*2+i);wd_line(x-14,horizon-45,x+14,horizon-45,.32f,PAL_PAINT(PAINT_CARAMEL,0));wd_line(x,horizon-45,x,y-3,.34f,PAL_GRAY_D);wd_blob_ol(x,y,1.9f,2.7f,0,PAL_PAINT(PAINT_CARAMEL,0),INK,WB_SHADE);}
}
#endif

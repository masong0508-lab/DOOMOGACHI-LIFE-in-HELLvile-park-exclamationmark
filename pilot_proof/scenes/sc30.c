/* sc30.c - SC30 (2-01) ACT CARD / BANDSTAND - NIGHT. The clipboard, 21:00
 * underlined twice in a shaking hand. Every lantern out; only the ribs glow.
 * Eyes go red, tik tik. The ribs play themselves and speak: the couplet. */
#include "act2_common.h"
#include "fog_acting.h"
#define SHOTS(X) X(main, 22.0)
#include "scene_tl.h"
static const float T_EYE=6.4f,V1=10.2f,V2=15.2f,T_TILT=20.0f;
static void card(float t){
    tk_clear(PAL_PAINT(PAINT_NAVY,0));
    tk_dither_rect(0,0,TW,TH,PAL_PAINT(PAINT_GRAPE,0),5);
    tk_rect(36,8,168,144,PAL_PAINT(PAINT_CARAMEL,0));tk_frame(36,8,168,144,PAL_PAINT(PAINT_CHOCOLATE,0));
    tk_rect(43,13,154,134,PAL_UI_CREAM);tk_frame(43,13,154,134,PAL_PAINT(PAINT_CARAMEL,1));
    tk_rect(100,6,40,13,PAL_PAINT(PAINT_SILVER,1));tk_frame(100,6,40,13,PAL_GRAY_D);tk_rect(107,8,26,3,PAL_GRAY_L);
    tk_text_outline(59,23,"THE GIGGLE",PAL_PAINT(PAINT_MAGENTA,0),PAL_UI_CREAM,2);
    static const char *L[]={"18:00 Welcome!","19:00 Bake-Off!","20:00 Bandstand!","21:00 (we don't do that)","22:00 Bedtime!"};
    for(int i=0;i<5;i++)tk_text(52,44+i*19,L[i],PAL_PAINT(PAINT_NAVY,1),1);
    int len=tk_text_w(L[3],1);
    for(int u=0;u<2;u++){
        float a=seg(t,.3f+u*.6f,.8f+u*.6f);int w=(int)((len+2*u)*a);
        for(int x=0;x<w;x++){int y=108+u*3+(int)(sinf(x*.7f+u)*1.2f);tk_px(52+x,y,PAL_PAINT(PAINT_CHERRY,1));}
        if(a>0&&a<1){int x=52+w,y=108+u*3+(int)(sinf(w*.7f+u)*1.2f);tk_line(x,y,x+9,y-12,PAL_PAINT(PAINT_CARAMEL,0));}
    }
}
static float syll(float t,float t0,float len,int n){if(t<t0||t>=t0+len)return 0;float u=(t-t0)/len*n;return 1-(u-floorf(u));}
static Bones frozen_bones(float t){
    Bones b;bones_default(&b,-40,-10,1,0);bones_lod=1;
    /* Same resting mallet pose as the Act One out. No jaw lip-sync,
     * no dancing, no idle bob. Only the ribs rattle on the notes. */
    b.open=1;b.hitL=.08f;b.hitR=.13f;b.look=.2f*seg(t,T_TILT,T_TILT+.43f);
    b.skull_tilt=.045f*seg(t,T_TILT,T_TILT+.43f);
    b.rib_dx=.11f*sinf(floorf(t*30)*2.2f);b.rib_gap=.016f*sinf(floorf(t*30)*1.9f);
    b.t=t*30;
    int note=(int)floorf((t-3)/.22f);if(note<0)note=0;
    static const int bars[]={2,1,0,1,2,4,1,0};float phase=(t-3)/.22f-floorf((t-3)/.22f);
    b.ring[bars[note%8]]=.36f*(1-phase);
    return b;
}
void scene_main(int f,int n){
    float t=f/30.f;(void)n;
    if(t<3){card(t);return;}
    /* A handful of stable, legible compositions. The cuts serve the
     * eyes, witness and spoken couplet, not a continuous mechanical zoom. */
    if(t<6)wd_cam(-14,-19,1.23f);
    else if(t<8.4f)wd_cam(-40,-50,5.3f);
    else if(t<10)wd_cam(7,4,2.35f);
    else if(t<13.6f)wd_cam(-40,-37,2.85f);
    else if(t<15)wd_cam(-47,8,2.0f);
    else if(t<19.2f)wd_cam(-40,-37,2.85f);
    else wd_cam(-40,-48,4.6f);
    /* Consistent geometry from the previous scene; all adult partygoers
     * remain frozen mid-action. Sunny's held gaze is deliberate. */
    fog_night(t);Bones b=frozen_bones(t);bones_draw(&b);fog_adults(t,1);
    float alarm=1,down=fa_beat(t,8.45f,8.82f,9.35f,9.73f);
    fog_sunny(t,16,17,alarm,down);
    tk_post_darken(2);
    float pulse=syll(t,V1,3.2f,11)+syll(t,V2,3.6f,12);
    fog_rib_light(&b,.27f+.72f*pulse);fog_red_eyes(&b,(t>=T_EYE?1:0)|(t>=T_EYE+.07f?2:0));
    if(t>=T_EYE&&t<T_EYE+.48f)tk_text_outline(157,18,"tik. tik.",PAL_UI_CREAM,PAL_PAINT(PAINT_NAVY,0),1);
    fa_caption("We came on the fog,",t,V1,1.6f);
    fa_caption("and we came for the cake.",t,V1+1.6f,V2-V1-2.0f);
    fa_caption("You left us no slice,",t,V2,1.8f);
    fa_caption("so the whole thing we'll take.",t,V2+1.8f,T_TILT-V2-2.4f);
    if(t>=T_TILT&&t<T_TILT+.6f)tk_text_outline(150,18,"(creak)",PAL_UI_CREAM,PAL_PAINT(PAINT_NAVY,0),1);
}
void scene_main_audio(double t0,double dur){(void)t0;(void)dur;}
void tk_music(void) {
    tk_note(0, 0.3, 84, TKV_SINE, 0.3f); tk_note(0.12, 0.3, 79, TKV_SINE, 0.25f);   /* HEE_HEE bell */
    riff(3.0, 22, 0.14f, 0, 0);
    tk_slide(3.0, 19, 33, 35, TKV_SAW, 0.05f);
    tk_note(T_EYE, 0.04, 96, TKV_SINE, 0.2f); tk_note(T_EYE + 0.07, 0.04, 96, TKV_SINE, 0.2f);
    flat2(V1, 3.2f); flat2(V2, 3.6f);
    tk_slide(T_TILT, 0.3, 50, 47, TKV_NOISE, 0.1f);
}

/* sc51.c - SC51 (4-03) THE SEALED GATE. Protected hold 2. A soft sigh; a
 * small tired puff drifts south over its own unfinished poem to the gate.
 * "...Clack?" "Something was in there with me..." The hook, redeemed: "...and
 * we dream in pink." The puff goes through the keyhole. "...Seven." Hold. */
#include "act4_common.h"
#include "act4b_common.h"
#define SHOTS(X) X(main, 45.0)
#include "scene_tl.h"
static const float SIGH = 0.4f, GATE = 9.0f, B1 = 13.0f, B2 = 15.0f, HOOK = 21.0f, SUNG = 24.0f, THRU = 31.0f, SEVEN = 36.0f, HOLD = 37.2f;
static const Cut C[] = { { 0, -40, -30, 3.0f, 3.3f, 0, 0 }, { 3.0f, -10, -24, 1.5f, 1.6f, 40, 0 }, { GATE, 74, -20, 3.4f, 3.8f, 0, 0 }, { 11.6f, -12, -40, 2.6f, 2.8f, 0, 0 },
    { HOOK, -30, -24, 2.2f, 2.5f, 20, 0 }, { THRU, 74, -20, 3.6f, 4.0f, 0, 0 }, { HOLD, 10, -20, 1.4f, 1.45f, 0, 0 } };
static void gate(void){
    /* The iron gate is part of the sealed Wall, not a free-standing door. */
    wd_rect(54,-73,62,73,PAL_PAINT(PAINT_SILVER,0),INK);
    for(int k=0;k<9;k++){float y=-70+k*8;wd_line(54,y,116,y,.45f,PAL_PAINT(PAINT_CHARCOAL,1));for(int j=0;j<5;j++){float x=54+12*j+6*(k&1);if(x>54&&x<116)wd_line(x,y,x,y+8,.4f,PAL_PAINT(PAINT_CHARCOAL,1));}}
    wd_rect(64,-60,20,60,PAL_PAINT(PAINT_CHARCOAL,1),INK);wd_line(65,-59,65,-1,.7f,PAL_PAINT(PAINT_SILVER,1));wd_line(83,-59,83,-1,.7f,PAL_PAINT(PAINT_SILVER,0));
    for(int k=0;k<7;k++){wd_blob_ol(67,-54+k*7,.8f,1.2f,0,PAL_UI_GOLD,INK,0);wd_blob_ol(81,-54+k*7,.8f,1.2f,0,PAL_UI_GOLD,INK,0);}
    wd_rect(70,-25,8,7,PAL_PAINT(PAINT_HONEY,0),INK);wd_blob_ol(74,-22.8f,1.25f,1.4f,0,PAL_PAINT(PAINT_JET,2),INK,0);wd_tri(73.5f,-22,74.5f,-22,75.3f,-19.2f,PAL_PAINT(PAINT_JET,2));
    wd_rect(61,-70,26,7,PAL_UI_CREAM,INK);wd_text(62,-69,"KEEP OUT.",.33f,PAL_PAINT(PAINT_NAVY,1),0);wd_text(64,-66,"FOREVER.",.31f,PAL_PAINT(PAINT_NAVY,1),0);
}
void scene_main(int f,int n){
    float t=f/30.f;(void)n;int k=cut_at(C,7,t,45);ca_stage(t);
    gate();ca_tray();ca_candle(-7,-18,t,0,-1);ca_candle(0,-18,t,0,-1);ca_candle(7,-18,t,1,-1);
    /* A single Bonejangles performance; gaze follows the departing puff
     * before the skull and chest settle. The last held shot stays held. */
    Bones b;bones_default(&b,-40,-10,1,t>=HOLD?HOLD*30:t*30);b.possess=0;b.open=1;
    float breath=fa_beat(t,SIGH,SIGH+.65f,SIGH+1.2f,SIGH+1.6f),search=fa_beat(t,B1-.3f,B1+.20f,B1+.6f,B2);
    float ribs=fa_beat(t,B2-.25f,B2+.55f,B2+2.4f,B2+3.4f);
    b.squash=1-.07f*breath+.02f*ribs;b.skull_tilt=.045f*breath+.09f*search-.07f*ribs;b.look=.75f*seg(t,2,3.5f)-.65f*search;
    b.hitL=.12f+.70f*ribs;b.hitR=.14f;b.jaw=lip("a",(int)((t-B1)*30),20)+lip("b",(int)((t-B2)*30),100);
    if(t>=HOOK&&t<THRU){float v=(t-HOOK)/.43f;float amt=fa_beat(t,HOOK,HOOK+.3f,THRU-.5f,THRU);b.hitL+=.68f*amt*fabsf(sinf(v*3.14159f));b.hitR+=.68f*amt*fabsf(cosf(v*3.14159f));}
    if(t>=SUNG&&t<SUNG+5)b.jaw+=.4f*fabsf(sinf(t*8));bones_draw(&b);
    float drift=seg(t,2,GATE),thru=seg(t,THRU,THRU+2),px=lerp(-40,74,drift),py=lerp(-26,-22,drift);
    if(thru<1){float sz=1-thru,wig=(1-seg(t,GATE-.4f,GATE))*(1-thru);py+=1.1f*sinf(t*2.2f)*wig;
        wd_blob_ol(px,py,4*sz,3*sz,0,PAL_PAINT(PAINT_LAVENDER,1),PAL_PAINT(PAINT_GRAPE,0),WB_SHADE);
        wd_blob(px-1.8f*sz,py+.6f*sz,2.2f*sz,1.8f*sz,0,PAL_PAINT(PAINT_LAVENDER,2),0);
        if(t<GATE)for(int j=0;j<4;j++){float a=1-drift*.3f;wd_blob(px-4-j*3,py+1+j*.45f,.7f*a,.5f*a,0,PAL_GRAY_L,0);}
    }
    if(k==0||k==1||k==3||k==4||k==6){a4_fuzz(t,-2,0,.2f);a4_adults(t,0,.1f,.15f,0);}
    fa_caption("...Clack?",t,B1,.8f);fa_caption("Something was in there with me. It kept trying to finish a poem.",t,B2,3.4f);
    fa_caption("~ Down by the Wall where the pumps go clink, we work all night, and we dream in pink.",t,SUNG,5.f);
    if(t>=SEVEN&&t<SEVEN+1.6f)fa_caption("[Beyond the Wall, small:] ...Seven.",t,SEVEN,1.6f);
    pa_reset();
}
void scene_main_audio(double t0, double dur) { (void)t0; (void)dur; }
void tk_music(void) {
    tk_slide(SIGH, 1.6, 50, 44, TKV_NOISE, 0.08f);
    static const int G[8] = { 67, 64, 62, 60, 62, 64, 60, 0 }; for (int i = 0; i < 16; i++) if (G[i % 8]) tk_note(2 + i * 0.6, 0.55, G[i % 8], TKV_SINE, 0.08f);   /* GOODBYE motif */
    babble_line(B1, 0.8f, 55, 0.2f); babble_line(B2, 3.4f, 52, 0.18f);
    tk_note(HOOK - 0.8, 0.05, 84, TKV_SQ50, 0.15f); tk_note(HOOK - 0.4, 0.05, 84, TKV_SQ50, 0.15f);
    static const int H[16] = { 72, 76, 79, 72, 77, 81, 79, 0, 72, 76, 79, 84, 83, 79, 77, 76 };
    for (int i = 0; i < 40; i++) { double t = HOOK + i * 0.214; if (t > THRU - 0.2) break; if (H[i % 16]) tk_note(t, 0.18, H[i % 16], TKV_SINE, 0.15f); }
    babble_line(SUNG, 5.0f, 60, 0.1f);
    tk_slide(THRU, 2.0, 70, 60, TKV_NOISE, 0.05f);
    tk_note(SEVEN, 0.3, 64, TKV_TRI, 0.12f);
}

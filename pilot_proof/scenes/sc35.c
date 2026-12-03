/* sc35.c - SC35 (2-06) BANDSTAND - NIGHT. TRY 1. THE POWER OF CUDDLES COMPELS
 * YOU! ...One. One's a start! The hymn in major vs the ribs in minor; kazoo;
 * the first candle dies; FAIL x1. A hand pulls the tablecloth down an inch. */
#include "act2_common.h"
#include "clergy_acting.h"
#define SHOTS(X) X(main, 40.0)
#include "scene_tl.h"
static const float F1 = 1.0f, B1 = 4.2f, F3 = 5.6f, T_HYMN = 8.4f, T_KAZ = 26.3f, T_OUT = 28.0f, T_FAIL = 28.3f, T_CLOTH = 31.0f;
#define BEAT (60.0f / 140.0f)
static const char *BAR[4]={"~ Come in close,","~ come in close,","~ hold the one who's","~ frightened most. ~"};
static void cloth_insert(float t){
    tk_clear(PAL_PAINT(PAINT_NAVY,0));wd_cam(0,-6,4.2f);
    /* The hand reaches from the darkness beneath the table. The cloth
     * follows the same grip until release, not a separate floating paw. */
    float reach=seg(t,T_CLOTH+.25f,T_CLOTH+1.15f),pull=seg(t,T_CLOTH+1.3f,T_CLOTH+2.02f),letgo=seg(t,T_CLOTH+2.05f,T_CLOTH+2.58f);
    wd_rect(-60,4,120,20,PAL_PAINT(PAINT_CHOCOLATE,0),0);cake_table(0,4,t,0);
    /* A spill of candlelight picks out only the fold and the hand. */
    wd_blob(2,13,15,8,0,PAL_PAINT(PAINT_CARAMEL,0),0);
    wd_rect(-27,4,54,2,PAL_PAINT(PAINT_BONE,1),INK);
    float fold=3.2f*pull;
    wd_quad(-27,4,27,4,27,6,-27,6,PAL_WHITE,PAL_PAINT(PAINT_ROSE,1));
    wd_quad(-8,5,8,5,5,6+fold,-4,6+fold,PAL_WHITE,PAL_PAINT(PAINT_ROSE,1));
    wd_line(-4,5,-2,6+fold,.38f,PAL_PAINT(PAINT_ROSE,1));
    if(reach>0&&letgo<1){float hy=lerp(13,6+fold,reach)+5*letgo,hx=2+2*letgo;
        wd_plush(hx+3,19,hx,hy+1.4f,2.1f,INK,PAL_PAINT(PAINT_CARAMEL,1));
        wd_blob_ol(hx,hy,2.5f,1.9f,-.22f,PAL_PAINT(PAINT_CARAMEL,1),INK,WB_SHADE);
        for(int k=-1;k<=1;k++)wd_blob_ol(hx+k*1.15f,hy-.9f,.67f,1.0f,0,PAL_PAINT(PAINT_CARAMEL,2),INK,0);
        wd_blob_ol(hx-2,hy+.5f,.85f,.77f,-.25f,PAL_PAINT(PAINT_CARAMEL,2),INK,0);
    }
}
static void ritual(float t){
    float count=fa_beat(t,B1-.20f,B1+.16f,F3+.45f,F3+1.1f),yawn=0;
    float song=fa_beat(t,T_HYMN-.65f,T_HYMN+.28f,T_HYMN+16*BEAT-.1f,T_HYMN+16*BEAT+.45f);
    float fail=seg(t,T_FAIL,T_FAIL+.65f),recover=seg(t,35.1f,37.0f),kaz=fa_beat(t,T_KAZ-.15f,T_KAZ+.23f,T_OUT-.08f,T_OUT+.13f);
    ca_bone(t,0,.18f+.74f*seg(t,T_HYMN,T_HYMN+2.2f)*(1-.85f*seg(t,T_KAZ,T_OUT)),yawn);
    Skin ff=sk_fuzz();ff.s=1.07f;Pose p;ca_pose(&p,4,-10,-.78f,-.88f,-.1f);
    act_walk_to(&p,t,0,.8f,4,12,3);
    float announce=fa_beat(t,F1-.45f,F1+.28f,F1+2.1f,F1+2.95f),hope=fa_beat(t,F3-.16f,F3+.25f,T_HYMN-.35f,T_HYMN+.2f);
    /* The upbeat opens the arms; a controlled held palm and a small
     * shift of weight take over through the hymn, not perpetual waving. */
    float phase=fmodf(fmaxf(0,t-T_HYMN),2*BEAT)/(2*BEAT),sway=sinf(phase*6.2831853f)*song;
    p.hips=.32f*sway;p.twist=.15f*sway;p.lean=-.035f*announce+.025f*sway+.06f*fail*(1-recover);
    p.sq=1+.045f*announce+.018f*sway-.065f*fail*(1-recover);p.kneel=.18f*fail;
    p.armL=.38f+1.45f*announce+.75f*hope+.8f*song;p.armR=.42f+1.25f*announce+.36f*hope+.55f*song;
    p.elbL=-.44f*announce-.52f*song;p.elbR=-.53f*hope-.62f*song;p.pawL=PW_PALM;p.pawR=PW_PALM;
    float dread=seg(t,T_OUT-.15f,T_FAIL+.35f),look_down=dread*(1-.70f*recover);
    act_focus(&p,-.65f+.45f*count+.28f*look_down,-.85f+.75f*count,.73f*look_down-.1f*song,1);
    p.head_tilt=.07f*count+.13f*look_down-.06f*hope;p.head_dy=1.2f*look_down;
    p.browL=.25f+.25f*count+.34f*fail;p.browR=.12f+.24f*fail;p.scowl=-.28f*fail;
    p.blink=fa_beat(t,T_OUT-.05f,T_OUT+.025f,T_OUT+.14f,T_OUT+.25f);
    float trem=fail*(1-recover)*.08f*sinf(floorf(t*30)*1.5f);
    p.armL+=trem;p.armR-=trem;
    /* Bring both palms toward one another after the failure, then hold
     * them. No impossible target stretching; the solver clamps reach. */
    rig_contact(&p,0,p.x-1.4f,-20.6f,recover,1);rig_contact(&p,1,p.x+1.0f,-20.6f,recover,-1);
    ca_talk(&p,lip("a",(int)((t-F1)*30),80)+lip("b",(int)((t-F3)*30),30)+song*(.34f+.17f*cosf(phase*6.2831853f)));
    rig_draw(&ff,&p,NULL,t*30);
    Skin fb=sk_bloom();fb.s=.98f;Pose b;ca_pose(&b,32,-9,-.72f,-.85f,.14f);
    float support=seg(t,36.2f,36.9f),note=fa_beat(t,B1-.18f,B1+.18f,B1+.8f,B1+1.15f);
    act_focus(&b,-.72f+.19f*kaz,-.9f+.62f*note,.24f+.48f*look_down,1);b.head_tilt=.065f*kaz-.06f*support;
    b.browL=.12f+.27f*note;b.browR=.10f+.14f*fail;b.lid=.13f+.19f*kaz;
    b.armL=.45f+.65f*support;b.elbL=-.6f*support;b.pawL=PW_PALM;b.lean=-.05f*support;
    rig_draw(&fb,&b,NULL,t*30);ca_tray();ca_candles(t,-5,T_OUT);
}
void scene_main(int f,int n){
    float t=f/30.f;(void)n;
    if(t>=T_CLOTH&&t<34.5f){cloth_insert(t);return;}
    if(t<3.6f)wd_cam(-3,-25,2.1f);
    else if(t<5.2f)wd_cam(-29,-27,2.65f);
    else if(t<7.f)wd_cam(10,-26,2.85f);
    else if(t<12.f)wd_cam(-10,-24,2.15f);
    else if(t<16.f)wd_cam(9,-26,2.65f);
    else if(t<20.f)wd_cam(-40,-32,3.15f);
    else if(t<24.f)wd_cam(-10,-24,2.15f);
    else if(t<T_FAIL)wd_cam(9,-23,2.85f);
    else if(t<34.5f)wd_cam(-10,-25,2.1f);
    else if(t<37.5f)wd_cam(18,-25,2.6f);
    else wd_cam(-9,-26,2.1f);
    ca_stage(t);ritual(t);
    fa_caption("THE POWER OF CUDDLES COMPELS YOU!",t,F1,2.6f);
    fa_caption("...One.",t,B1,1.f);fa_caption("One's a start!",t,F3,.8f);
    if(t>=T_HYMN&&t<T_HYMN+16*BEAT){int bar=(int)((t-T_HYMN)/(4*BEAT));if(bar>3)bar=3;fa_caption(BAR[bar],t,T_HYMN,16*BEAT);}
    if(t>=T_KAZ&&t<T_KAZ+1.5f)tk_text_outline(160,17,"(kazoo)",PAL_UI_CREAM,PAL_PAINT(PAINT_NAVY,0),1);
    if(t>=T_FAIL&&t<T_CLOTH){float u=seg(t,T_FAIL,T_FAIL+.15f);int y=(int)lerp(-24,6,u);tk_rect(65,y,110,20,PAL_UI_RED_D);tk_frame(65,y,110,20,PAL_UI_CREAM);tk_text_outline(82,y+3,"FAIL x1",PAL_WHITE,PAL_UI_RED_D,2);if(t<T_FAIL+.14f)tk_post_shake(1,1);}
}
void scene_main_audio(double t0, double dur) { (void)t0; (void)dur; }
void tk_music(void) {
    babble_line(F1, 2.6f, 50, 0.26f);
    tk_note(B1, 0.12, 41, TKV_TRI, 0.1f);
    babble_line(F3, 0.8f, 52, 0.2f);
    static const int H[16] = { 64, 64, 67, 0, 64, 64, 67, 0, 69, 67, 65, 64, 62, 64, 60, 0 };
    static const int R[16] = { 63, 63, 67, 0, 63, 63, 67, 0, 68, 67, 65, 63, 62, 63, 60, 0 };
    for (int i = 0; i < 32; i++) { double t = T_HYMN + i * BEAT; int k = i % 16; if (i < 16 && H[k]) tk_note(t, BEAT * 0.9, H[k], TKV_TRI, 0.26f); if (R[k]) tk_note(t + 0.05 + i * 0.012, 0.25, R[k] + 12, TKV_SINE, 0.16f); if (i % 2 == 1 && i < 16) tk_note(t, 0.03, 70, TKV_NOISE, 0.15f); }
    riff(T_HYMN + 32 * BEAT, 36, 0.12f, T_KAZ, T_FAIL + 1.5);
    for (int k = 0; k < 3; k++) tk_note(T_KAZ + k * 0.5, 0.4, 62 - k * 3, TKV_SAW, 0.2f);   /* kazoo */
    tk_note(T_OUT, 0.1, 50, TKV_NOISE, 0.15f);
    tk_note(T_CLOTH + 1.5, 0.15, 60, TKV_NOISE, 0.06f);
    tk_sfx(T_FAIL, SFX_THUD, 0.5f); tk_note(T_FAIL + 0.1, 0.4, 47, TKV_SQ25, 0.2f);
}

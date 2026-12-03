/* sc52.c - SC52 (4-04). Fuzz with the last candle, gold again. "...I got
 * lucky." "You can't run a church on luck." Sunny hugs him anyway. pff.
 * His candle arm goes straight out, the flame clear of two plush people. */
#include "act4_common.h"
#include "act4b_common.h"
#define SHOTS(X) X(main, 20.0)
#include "scene_tl.h"
static const float F1 = 1.6f, F2 = 4.6f, HUG = 8.4f, ARM = 11.0f, OUT = 13.6f;
/* Fuzz's candle is held in the OUTSIDE paw; Sunny approaches from the
 * other side. A low, shared eye line and a held embrace sell the relief.
 * All local times are the existing soundtrack's times. */
static const Cut C[] = { { 0, -1, -28, 3.3f, 3.5f, 0, 0 }, { 3.2f, -1, -27, 3.4f, 3.4f, 0, 0 }, { 7.6f, 7, -23, 2.55f, 2.65f, 0, 0 }, { OUT, 6, -21, 2.2f, 2.2f, 0, 0 } };
static void fuzz52(Pose *p,float t){
    float take=seg(t,HUG-.5f,HUG+.3f),hold=seg(t,HUG,HUG+.45f),accept=seg(t,ARM-.3f,ARM+.5f),safe=seg(t,HUG-.6f,HUG+.10f);
    float rue=fa_beat(t,F2-.1f,F2+.35f,F2+1.1f,F2+1.8f);
    ca_pose(p,-1,-10,.23f+.28f*hold,.65f*hold,lerp(.65f,-.35f,accept));p->kneel=.63f;
    p->sq=1-.035f*hold-.05f*fa_beat(t,HUG,HUG+.15f,HUG+.28f,HUG+.65f);
    p->head_dy=.7f*(1-take);p->head_tilt=.075f*(1-take)+.055f*sinf((t-F2)*6)*rue;
    p->browL=.42f-.22f*accept;p->browR=.31f-.19f*accept;p->mshape=accept>.5f?MO_SMILE:MO_FLAT;p->blink=k_blinks(t*30,17);
    if(accept>.8f)p->eyes=EY_HAPPY;
    p->armL=.86f+.50f*safe;p->elbL=-.78f+.45f*safe;p->pawL=PW_HOLD;
    p->armR=.50f+.74f*accept;p->elbR=-.45f-.32f*accept;p->pawR=PW_PALM;
    rig_contact(p,0,lerp(-5.2f,-9.5f,safe),lerp(-22.5f,-20.f,safe),1,1);
    rig_contact(p,1,4.2f,-23.5f,accept,-1);p->hug_front=2;
    float m=lip("a",(int)((t-F1)*30),40)+lip("b",(int)((t-F2)*30),50);if(m>.015f)ca_talk(p,m);
}
static void sunny52(Pose *p,float t){
    float hold=seg(t,HUG-.2f,HUG+.5f),settle=seg(t,HUG+.5f,ARM),back=seg(t,ARM,OUT);
    ca_pose(p,25,-10,-.76f,-.88f,-.1f);act_walk_to(p,t*30,(HUG-1.0f)*30,HUG*30,25,8.3f,3);
    p->turn=-.62f+.1f*hold;p->kneel=.16f*hold;p->lean=-.035f*hold;p->head_dx=.55f*hold;p->head_tilt=.075f*hold;p->head_dy=.3f*settle;
    p->sq=1-.055f*fa_beat(t,HUG,HUG+.16f,HUG+.28f,HUG+.7f);p->eyes=hold>.8f?EY_CLOSED:EY_DOT;p->mshape=MO_SMILE;p->blush=.28f+.25f*hold;
    act_focus(p,-.76f+.22f*hold,-.8f+.55f*hold,-.1f+.2f*back,1);
    p->armL=.44f+.9f*hold;p->elbL=-.45f-.27f*hold;p->pawL=PW_PALM;p->hug_front=1;
    rig_contact(p,0,0.5f,-21.2f,hold,1);p->armR=.48f+.40f*hold;p->elbR=-.45f-.35f*hold;p->pawR=PW_PALM;
    rig_contact(p,1,p->x+1.0f,-20.6f,.60f*hold,-1);
}
void scene_main(int f,int n){
    float t=f/30.f;(void)n;cut_at(C,4,t,20);ca_stage(t);
    /* Continuity from the V18 stage: recovered Bonejangles is at left. */
    Bones b;bones_default(&b,-40,-10,1,t*30);b.possess=0;b.look=.52f;b.hitL=b.hitR=.12f;b.jaw=0;bones_draw(&b);
    ca_tray();ca_candle(-7,-18,t,0,-1);ca_candle(0,-18,t,0,-1);
    Skin fk=sk_fuzz(),sk=sk_sunny();sk.s=.94f;Pose fp,sp;fuzz52(&fp,t);sunny52(&sp,t);
    float hx,hy;int old=rig_hug_layer;
    if(t<HUG-1.f){rig_draw(&fk,&fp,NULL,t*30);hx=rig_hand_x[0];hy=rig_hand_y[0];}
    else{
        rig_hug_layer=RIG_HUG_BODY;rig_draw(&fk,&fp,NULL,t*30);hx=rig_hand_x[0];hy=rig_hand_y[0];rig_draw(&sk,&sp,NULL,t*30);
        float px=rig_head_x,py=rig_top_y;rig_hug_layer=RIG_HUG_FORE;rig_draw(&sk,&sp,NULL,t*30);rig_draw(&fk,&fp,NULL,t*30);rig_hug_layer=RIG_ALL;
        rig_pet(px,py+1.35f,.72f,t*30,-.6f,1,1,1);
    }
    rig_hug_layer=old;ca_candle(hx,hy+.9f,t,1,-1);
    fa_caption("...I got lucky.",t,F1,1.2f);fa_caption("You can't run a church on luck.",t,F2,1.6f);
    if(t>=HUG&&t<HUG+.6f)tk_text_outline(164,24,"pff",PAL_WHITE,INK,1);pa_reset();
}
void scene_main_audio(double t0, double dur) { (void)t0; (void)dur; }
void tk_music(void) {
    babble_line(F1, 1.2f, 48, 0.18f); babble_line(F2, 1.6f, 50, 0.18f);
    tk_note(HUG, 0.1, 60, TKV_NOISE, 0.06f);
    static const int A[4] = { 65, 64, 62, 60 }; for (int i = 0; i < 4; i++) tk_note(HUG + 0.6 + i * 0.86, 0.8, A[i], TKV_TRI, 0.14f);   /* amen, half tempo */
}

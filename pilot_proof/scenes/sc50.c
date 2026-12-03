/* SC50: Pip reads the name. Preserve scratch cues and the 30s cut.
 * Pip remains on the safe side of the stage, separate from Bonejangles. */
#include "act4b_common.h"
#define SHOTS(X) X(main, 30.0)
#include "scene_tl.h"
static const float P1 = 2.6f, LOOK = 5.0f, P2 = 7.0f, CLIMB = 9.0f, MUTE = 12.6f, P3 = 12.8f, DRAIN = 17.6f, BEAD = 19.6f, THAW = 21.0f, TURN = 24.0f;
static const float PX1=27.f;
static void pip50(float t,float pagex,float pagey){
    Skin k=sk_pip();k.s=.55f;k.extras &= ~RX_FLOPS;Pose p;float climb=seg(t,CLIMB,MUTE-.5f),resolve=seg(t,P2-.3f,P2+.25f),relief=seg(t,TURN,TURN+.7f);
    float lift=seg(t,10.4f,11.0f)*3.4f+seg(t,11.0f,11.55f)*3.4f+seg(t,11.55f,12.1f)*3.4f;
    ca_pose(&p,lerp(X_PIP,PX1,climb),Y_GROUND-lift,-.64f-.15f*resolve,-.82f,-.26f);p.flops_cup=1;p.pawL=PW_HOLD;p.pawR=PW_HOLD;p.armL=1.22f;p.elbL=-.73f;p.armR=1.08f;p.elbR=-.9f;
    if(t>=CLIMB&&t<MUTE-.5f){act_walk_to(&p,t*30,CLIMB*30,(MUTE-.5f)*30,X_PIP,PX1,8);p.step=1;p.flops_cup=0;p.armL=.79f;p.elbL=-.5f;}
    float handoff=seg(t,5.7f,6.35f),meet=fa_beat(t,5.35f,5.7f,6.35f,6.7f);
    float cry=(1-seg(t,LOOK,LOOK+.5f))*.67f,breath=.028f*sinf(t*5.1f)*cry,wipe=fa_beat(t,4,4.25f,4.55f,4.9f);
    p.sq=1-breath;p.head_dy=cry*.65f;p.ears=.78f+.21f*resolve-.16f*cry;p.head_tilt=.10f*cry-.06f*resolve;p.browL=.33f+.17f*cry-.15f*resolve;p.browR=.23f+.13f*cry-.09f*resolve;p.eyes=EY_DOT;p.blink=k_blinks(t*30,7);p.mshape=cry>.3f?MO_WOBBLE:MO_FLAT;
    if(wipe>0){p.flops_cup=0;p.pawR=PW_PALM;rig_contact(&p,1,p.x+1,p.y-15,wipe,-1);}
    float j=fa_beat(t,P3-.1f,P3+.18f,P3+.45f,P3+.65f)+fa_beat(t,P3+.72f,P3+1.0f,P3+1.40f,P3+1.60f)+fa_beat(t,P3+1.75f,P3+2.05f,DRAIN,DRAIN+.35f);
    if(t>=MUTE-.5f){float look=seg(t,MUTE-.5f,MUTE);act_focus(&p,-.70f,-.85f,-.68f*look,1);p.flops_cup=0;p.pawL=j>.02f?PW_POINT:PW_HOLD;p.lean=-.06f*j;p.lift=.8f*j;p.ears=1.03f+.07f*j;rig_contact(&p,0,pagex,pagey,j,1);}
    float mouth=0;if(t>=P1&&t<P1+1.8f)mouth=lip("a4_02_pip_01",(int)((t-P1)*30),54);if(t>=P2&&t<P2+1.2f)mouth=lip("a4_02_pip_02",(int)((t-P2)*30),36);if(t>=P3&&t<P3+2.8f)mouth=lip("a4_02_pip_03",(int)((t-P3)*30),84);if(mouth>.01f)ca_talk(&p,mouth);
    if(relief>0){p.flops_cup=1;p.pawL=p.pawR=PW_HOLD;p.armR=lerp(.64f,1.06f,relief);p.elbR=-.9f;p.contact_w[0]=0;p.turn=lerp(-.50f,-.08f,relief);act_focus(&p,lerp(-.7f,-.1f,relief),-.4f,.8f*relief,1);p.eyes=relief>.8f?EY_CLOSED:EY_DOT;p.mshape=MO_SMILE;p.browL=.25f-.12f*relief;p.browR=.18f-.08f*relief;p.head_tilt=.1f*relief;}
    /* The toy transfers while both palms meet on the chest. Its
     * right-paw owner stays fixed through the climb and left-paw point. */
    if(meet>0){rig_contact(&p,0,p.x+.25f,p.y-6.9f,meet,1);rig_contact(&p,1,p.x+.25f,p.y-6.9f,meet,-1);}
    if(t>=6.35f){p.armR=1.20f;p.elbR=-.86f;rig_contact(&p,1,p.x+1.6f,p.y-6.6f,seg(t,6.35f,6.7f),-1);}
    if(relief>0)rig_contact(&p,0,p.x-.15f,p.y-6.65f,relief,1);
    rig_draw(&k,&p,NULL,t*30);rig_flops_transfer(handoff);
    if(cry>.18f){float drop=fmodf(t*4,3.0f);wd_blob_ol(rig_head_x-2.0f,rig_head_y+1.8f+drop,.42f,.72f,0,PAL_PAINT(PAINT_SKY,2),PAL_PAINT(PAINT_SKY,1),0);}
}
void scene_main(int f,int n){
    float t=f/30.f;(void)n;float climb=seg(t,CLIMB,MUTE-.5f),drain=seg(t,DRAIN,DRAIN+.9f),gold=seg(t,BEAD,BEAD+1),relief=seg(t,THAW,THAW+1.3f),lower=seg(t,MUTE-1,MUTE-.3f);
    if(t<LOOK)wd_cam(X_PIP,-7,3.25f);
    else if(t<P2-.3f)wd_cam(12,-23,2.0f);
    else if(t<CLIMB)wd_cam(X_PIP,-7,3.40f);
    else if(t<MUTE-.2f)wd_cam(lerp(X_PIP-4,21,climb),lerp(-8,-19,climb),2.35f);
    else if(t<DRAIN)wd_cam(20,-21,2.45f);
    else if(t<BEAD)wd_cam(X_BONES,-33,3.1f);
    else if(t<THAW)wd_cam(7,-24,7.8f);
    else if(t<TURN)wd_cam(26,-17,1.40f);
    else wd_cam(PX1+1,-12,2.7f);
    a4_stage(t,drain,gold,t>=MUTE&&t<DRAIN);
    if(t>=BEAD&&t<THAW)return;
    a4_fuzz(t,THAW+.5f,0,1);a4_adults(t,THAW,1,1,0);
    Skin sk=sk_sunny();sk.s=.92f;Pose z;a4_sunny_pose(&z,15,Y_STAGE,1,lower*(1-relief),relief,lerp(-.45f,.7f,lower));
    /* One small acknowledgement after the line, rather than repeated
     * nodding on every syllable. Keep the paper within Pip's reach. */
    z.head_dy=.55f*fa_beat(t,P3+2.1f,P3+2.35f,P3+2.65f,P3+2.9f);z.blink=k_blinks(t*30,11);
    rig_draw(&sk,&z,NULL,t*30);float pagex=rig_hand_x[1],pagey=rig_hand_y[1]-1.0f;a4_held_sheet(t>=P3);a4_pet(t,lower*.7f,lower*.25f,relief);
    pip50(t,pagex,pagey);
    if(t<.8f)tk_text_outline(6,6,"(sniff)",PAL_WHITE,INK,1);
    fa_caption("My eyes are just doing a rain.",t,P1,1.8f);fa_caption("...It's just a NAME.",t,P2,1.2f);fa_caption("CLINKER! The name is CLINKER! It says so RIGHT HERE!",t,P3,2.8f);
    if(t>=DRAIN&&t<DRAIN+1.0f){float u=seg(t,DRAIN,DRAIN+.9f);wd_blob_ol(X_BONES-2,-34-5*u,2.7f*(1-.23f*u),1.9f*(1-.30f*u),0,PAL_PAINT(PAINT_LAVENDER,1),PAL_PAINT(PAINT_GRAPE,0),0);}
}
void scene_main_audio(double t0, double dur) { (void)t0; (void)dur; }
void tk_music(void) {
    tk_note(0.1, 0.2, 70, TKV_NOISE, 0.08f);
    tk_slide(1.0, MUTE - 1.0, 33, 35, TKV_SAW, 0.05f);
    babble_line(P1, 1.8f, 80, 0.18f); babble_line(P2, 1.2f, 82, 0.2f); babble_line(P3, 2.8f, 84, 0.28f);
    for (int i = 0; i < 8; i++) tk_note(CLIMB + 0.1 + i * 0.3125, 0.05, 52 + (i & 1) * 2, TKV_NOISE, 0.06f);     /* eight small steps */
    static const int T[6] = { 72, 76, 79, 77, 76, 72 }; for (int i = 0; i < 6; i++) tk_note(17.0 + i * 0.5, 0.45, T[i], TKV_SINE, 0.12f);   /* TRUE NAME */
    for (int k = 0; k < 3; k++) tk_note(20.6, 4.0, 60 + k * 4 - (k == 2), TKV_TRI, 0.05f);   /* the choir, soft */
}

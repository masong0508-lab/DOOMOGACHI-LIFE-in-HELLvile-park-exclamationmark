/* SC49: the held town and Sunny's silent decision. Timing and scratch
 * sound retained. No spoken words are given to Sunny. */
#include "act4b_common.h"
#define SHOTS(X) X(main, 20.0)
#include "scene_tl.h"
static const float NA = 4.4f, MAY = 7.0f, SUN = 9.6f, WALK = 13.2f, TAKE = 15.6f, UP = 16.6f;
static void card(float t){
    tk_clear(PAL_PAINT(PAINT_CARAMEL,1));tk_rect(38,5,164,150,PAL_PAINT(PAINT_CHOCOLATE,1));tk_rect(43,8,154,143,PAL_UI_CREAM);tk_frame(43,8,154,143,PAL_PAINT(PAINT_CARAMEL,0));
    tk_rect(98,4,44,9,PAL_PAINT(PAINT_SILVER,1));tk_frame(98,4,44,9,INK);
    static const char *L[]={"18:00 Welcome!","19:00 Bake-Off!","20:00 Bandstand!","21:00 (we don't do that)","22:00 weather","23:00 ________"};
    for(int i=0;i<6;i++){if(i==5&&t<.3f)continue;int y=21+i*20;tk_text(53,y,L[i],PAL_PAINT(PAINT_NAVY,1),1);if(i<3){tk_line(46,y+3,48,y+6,PAL_UI_RED);tk_line(48,y+6,51,y,PAL_UI_RED);}if(i==3){tk_line(53,y+8,185,y+8,PAL_UI_RED);tk_line(53,y+10,185,y+10,PAL_UI_RED);}}
    tk_text(155,143,"ereh",PAL_PAINT(PAINT_BONE,1),1);
}
void scene_main(int f,int n){
    float t=f/30.f;(void)n;if(t<3){card(t);return;}
    float up=seg(t,UP,UP+.55f),walk=seg(t,WALK,TAKE-.5f),nx=lerp(X_SUNNY,15,walk);
    if(t<MAY-.5f)wd_cam(33,-18,1.40f);
    else if(t<SUN-.4f)wd_cam(95,-15,2.45f);
    else if(t<WALK-.3f)wd_cam(X_SUNNY,-25,2.50f);
    else wd_cam(lerp(16,10,walk),-22,lerp(2.10f,2.30f,walk));
    a4_stage(t,0,0,0);
    a4_fuzz(t,-1,t<TAKE,0);
    a4_adults(t,-1,seg(t,NA+.5f,NA+1.2f),seg(t,MAY-.4f,MAY+.2f),fa_beat(t,NA,NA+.1f,NA+.65f,NA+.9f)*.34f);
    /* Pip waits behind the adults. Not frozen, not touched by the fog. */
    Skin pk=sk_pip();Pose p;ca_pose(&p,X_PIP,Y_GROUND,-.63f,-.8f,0);p.flops_cup=1;p.pawL=p.pawR=PW_HOLD;p.armL=1.22f;p.elbL=-.73f;p.armR=.65f;p.ears=.82f;p.blink=k_blinks(t*30,7);rig_draw(&pk,&p,NULL,t*30);
    Skin k=sk_sunny();k.s=.92f;Pose z;a4_sunny_pose(&z,nx,Y_STAGE,0,0,0,-.8f);
    if(t>=WALK&&t<TAKE-.5f){act_walk_to(&z,t*30,WALK*30,(TAKE-.5f)*30,X_SUNNY,15,4);z.step=1;}
    float inhale=fa_beat(t,SUN,SUN+.5f,SUN+1.6f,SUN+2.5f),down=fa_beat(t,SUN+1.8f,SUN+2.6f,WALK-.3f,WALK),reach=seg(t,TAKE-.65f,TAKE);
    z.sq=1+.045f*inhale-.025f*down;z.ears=1+.10f*inhale-.27f*down;z.head_dy=.65f*down;z.head_tilt=.065f*down;z.mshape=inhale>.08f?MO_O:MO_FLAT;z.mouth=.45f*inhale;
    act_focus(&z,lerp(-.75f,-.4f,down),-.85f+.22f*down,-.10f+.72f*down,1);
    if(t>=TAKE){a4_sunny_pose(&z,15,Y_STAGE,1,0,0,-.45f);float u=seg(t,TAKE,UP+.55f);rig_contact(&z,0,lerp(3,10.5f,u),lerp(-18.5f,-19,u),1,1);rig_contact(&z,1,lerp(10.5f,19.5f,u),lerp(-18.5f,-19,u),1,-1);z.ears=1+.10f*up;}
    else if(reach>0)rig_contact(&z,0,3,-18.5f,reach,1);
    rig_draw(&k,&z,NULL,t*30);if(t>=TAKE)a4_held_sheet(0);
    a4_pet(t,-.65f,.92f*down,0);
    fa_caption("Cl...",t,NA,.9f);
    if(t>=19)tk_text_outline(6,6,"(sniff)",PAL_WHITE,INK,1);
}
void scene_main_audio(double t0, double dur) { (void)t0; (void)dur; }
void tk_music(void) {
    tk_note(0, 0.4, 83, TKV_SINE, 0.25f); tk_note(NA, 0.2, 60, TKV_TRI, 0.12f);
    for (int i = 0; i < 4; i++) tk_note(WALK + 0.2 + i * 0.45, 0.05, 50, TKV_NOISE, 0.05f);     /* four soft steps on the boards */
    tk_sfx(TAKE, SFX_WHOOSH, 0.12f); tk_note(UP + 0.3, 1.6, 72, TKV_SINE, 0.07f);                 /* paper; one held note under the sheet */
    tk_note(19.0, 0.2, 70, TKV_NOISE, 0.08f);
}

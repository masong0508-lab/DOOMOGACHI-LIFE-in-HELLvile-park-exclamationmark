/* sc41.c - SC41 (3-02) BAKE TENT - NIGHT. Squelch: the demons pile up into
 * ONE BIG PUFF on the tent roof. Bwip. Bwoop. BWOMP. It doesn't wobble. The
 * look chain; beep. The wand drops; the shotgun swings in; SQUEAK; SCRATCH;
 * 14 f of silence; CHK- */
#include "act2_common.h"
#include "panic_acting.h"
#define SHOTS(X) X(main, 15.0)
#include "scene_tl.h"
static const float T_PILE = 0.0f, B1 = 3.6f, L1 = 6.2f, L2 = 6.47f, L3 = 6.74f, BEEP = 7.3f, T_SWAP = 8.4f, T_SQ = 9.4f, T_SCR = 10.6f, T_CHK = 14.6f;
/* All action follows the existing scratch cues. The roof is fixed in
 * world space; the giant puff becomes rigid once the pile has joined. */
static void bake_tent(void){
    fair_tent(27,78,65,PAL_PAINT(PAINT_MINT,0));
    wd_quad(66,-39,78,-44,78,-5,66,0,PAL_PAINT(PAINT_TEAL,0),INK);
    wd_tri(27,-65,78,-44,66,-39,PAL_PAINT(PAINT_TEAL,1));
    wd_rect(3,-29,48,24,PAL_PAINT(PAINT_CARAMEL,0),INK);
    wd_rect(8,-25,38,17,PAL_PAINT(PAINT_NAVY,0),INK);
    wd_line(5,-7,49,-7,.9f,PAL_PAINT(PAINT_HONEY,1));
    wd_rect(5,-38,44,9,PAL_UI_CREAM,INK);
    tk_text((int)wd_sx(27)-tk_text_w("BAKE TENT",1)/2,(int)wd_sy(-34)-3,"BAKE TENT",PAL_PAINT(PAINT_MAGENTA,0),1);
}
static void puff_pile(float t){
    float merge=seg(t,1.35f,2.6f);
    for(int i=0;i<6;i++){
        float a=.12f+i*.21f,u=seg(t,a,a+1.12f),q=1-merge;
        if(t<a||merge>=1)continue;
        float x=lerp(-22+i*7,27+(i-2.5f)*4*q,u),y=lerp(-17,-72-i*4*q,u)-8*sinf(u*3.14159265f);
        puff_demon(x,y,1.1f*q+.20f,t*30+i*11,1);
    }
    if(merge>.02f){float size=lerp(.72f,4.7f,merge);puff_demon(27,-71,size,0,-1);}
}
static void sunny_wait(float t){
    Skin k=sk_sunny();k.s=1.02f;Pose p;pose_rest(&p,-24,0);p.plant=1;
    float scan=fa_beat(t,L1-.12f,L1+.16f,L2+.10f,L3+.05f),notice=seg(t,L3-.04f,L3+.32f);
    float change=seg(t,T_SWAP-.16f,T_SWAP+.22f),anticipate=fa_beat(t,T_SWAP-.58f,T_SWAP-.17f,T_SWAP,T_SWAP+.25f);
    float recoil=fa_beat(t,T_CHK-.14f,T_CHK,T_CHK+.08f,T_CHK+.28f);
    p.turn=.63f-.31f*scan;act_focus(&p,.77f-.98f*scan-.24f*notice,.9f-1.65f*scan,.0f-.77f*(1-notice)-.26f*notice,1);
    p.head_tilt=.10f*scan-.10f*notice;p.browL=.17f+.32f*notice;p.browR=.12f+.21f*notice;
    p.lean=.045f-.07f*anticipate;p.sq=1-.05f*anticipate;p.mshape=MO_FLAT;p.lid=.13f*notice;
    p.armR=.88f+.36f*change;p.elbR=-.56f;p.pawR=PW_HOLD;p.armL=.38f+.78f*change;p.elbL=-.45f*change;
    p.pawL=change>.1f?PW_HOLD:PW_MITT;
    rig_contact(&p,1,-18.5f,-11.5f-2*change,1,-1);
    rig_contact(&p,0,-21.6f,-12.0f-1.1f*change,change,1);
    rig_draw(&k,&p,NULL,t*30);
    float hx=rig_hand_x[1],hy=rig_hand_y[1],lx=rig_hand_x[0],ly=rig_hand_y[0];
    if(t<T_SWAP){
        float dx=5.8f,dy=-5.2f;wd_tube(hx,hy,hx+dx,hy+dy,.55f,.45f,INK,PAL_PAINT(PAINT_LEMON,0),PAL_PAINT(PAINT_LEMON,1),PAL_WHITE);
        soap(hx+dx,hy+dy,2.0f,PAL_PAINT(PAINT_SKY,2));rig_grip(1,atan2f(dy,dx),.68f);
    }else{
        /* A stylized stage prop. The two visible palms remain attached;
         * the swap stays below the face instead of crossing the eyes. */
        float lift=lerp(8,0,change),x=hx+13,y=hy-3+lift+recoil;
        wd_tube(lx-4,ly+2+lift,x,y,1.7f,1.15f,INK,PAL_RAMP(RAMP_STEEL,1),PAL_RAMP(RAMP_STEEL,3),PAL_RAMP(RAMP_STEEL,6));
        wd_tube(lx-4,ly+2+lift,hx+3,hy+lift,2.0f,1.6f,INK,PAL_RAMP(RAMP_WOOD,2),PAL_RAMP(RAMP_WOOD,4),PAL_RAMP(RAMP_WOOD,6));
        if(change>.85f){rig_grip(0,0,.75f);rig_grip(1,0,.7f);}
        float d=seg(t,T_SWAP,T_SWAP+.46f);wd_line(lerp(-14,-33,d),lerp(-16,0,d),lerp(-11,-27,d),lerp(-20,-1,d),.65f,PAL_PAINT(PAINT_LEMON,1));
    }
    Pet pet;rig_pet_rest(&pet,rig_head_x,rig_top_y+1.4f,.72f,t*30);pet.horn=1;
    pet.look_x=lerp(.9f,-.7f,seg(t,L2,L2+.20f));pet.look_y=-.45f;pet.mouth=fa_beat(t,BEEP,BEEP+.05f,BEEP+.17f,BEEP+.28f);pet.sq=1-.08f*pet.mouth;
    rig_shadow=0;rig_pet_draw(&pet);rig_shadow=PAL_PAINT(PAINT_NAVY,0);
}
void scene_main(int f,int n){
    float t=f/30.f;(void)n;pa_reset();
    if(t<B1)wd_cam(14,-51,1.15f);
    else if(t<L1)wd_cam(10,-51,1.22f);
    else if(t<L3)wd_cam(-24,-25,3.15f);
    else if(t<T_SWAP)wd_cam(-24,-29,3.4f);
    else wd_cam(-14,-20,2.9f);
    pa_fair(t,-6);bake_tent();puff_pile(t);sunny_wait(t);
    /* Three separate bubble arcs, born at a fixed world-space wand
     * location and arriving at the puff on the original pop cues. */
    static const char *bw[]={"bwip","bwoop","BWOMP"};
    for(int i=0;i<3;i++){
        float a=t-(B1+i*.5f),u=seg(a,0,.45f),x=lerp(-12,19+i*4,u),y=lerp(-17,-55-i*3,u)-4*sinf(u*3.14159265f);
        if(a>=0&&a<.45f)soap(x,y,3+i*1.5f,PAL_PAINT(PAINT_SKY,2));
        if(a>=.45f&&a<.80f)tk_text_outline((int)wd_sx(18+i*4)-12,(int)wd_sy(-55-i*3),bw[i],PAL_UI_CREAM,PAL_PAINT(PAINT_NAVY,0),1);
    }
    fa_caption("beep.",t,BEEP,.45f);fa_caption("[squeak]",t,T_SQ,.55f);
    if(t>=T_SCR&&t<T_SCR+.14f)tk_post_shake(1,0);
    if(t>=T_CHK)tk_text_outline(156,26,"CHK-",PAL_WHITE,PAL_UI_RED_D,2);
}
void scene_main_audio(double t0, double dur) { (void)t0; (void)dur; }
void tk_music(void) {
    for (int i = 0; i < 6; i++) tk_slide(0.4 + i * 0.35, 0.15, 50, 44, TKV_NOISE, 0.15f);   /* squelch */
    static const int H[8] = { 84, 88, 91, 88, 89, 93, 91, 0 };
    for (int i = 0; ; i++) { double t = i * 0.214; if (t >= T_SCR) break; if (H[i % 8]) tk_note(t, 0.18, H[i % 8], TKV_SINE, 0.1f); }
    for (int i = 0; i < 3; i++) tk_slide(B1 + 0.45 + i * 0.5, 0.1, 70 - i * 6, 64 - i * 6, TKV_SINE, 0.2f);
    line_at("a3_02_pet_01", BEEP);
    tk_note(T_SWAP, 0.1, 60, TKV_NOISE, 0.2f);
    tk_slide(T_SQ, 0.15, 86, 92, TKV_SQ25, 0.25f);
    tk_sfx(T_SCR, SFX_SCRATCH, 0.4f); tk_slide(T_SCR, 0.17, 84, 60, TKV_SINE, 0.1f);
    tk_note(T_CHK, 0.06, 66, TKV_NOISE, 0.35f);
}

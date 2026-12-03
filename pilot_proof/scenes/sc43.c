/* sc43.c - SC43 (3-04) BANDSTAND - NIGHT. Protected hold 1 of 3. "Father,
 * don't." "Nothing is unhuggable." He climbs; the crowd forgets to breathe;
 * Pip covers Mr. Flops' eyes. The hug: no squash; a terrible minor chord;
 * a kazoo; the second candle dies; FAIL x2. Eleven years ago tonight... */
#include "act2_common.h"
#include "clergy_acting.h"
#define SHOTS(X) X(main, 40.0)
#include "scene_tl.h"
static const float B1 = 1.6f, PAT = 3.2f, F1 = 3.8f, CLIMB = 6.6f, TOP = 11.6f, HUG = 13.4f, KAZ = 18.0f, OUT = 19.2f, FAIL = 19.5f, LET = 22.0f, SIT = 24.4f, F2 = 26.0f, F3 = 30.6f, HOLD = 32.6f;
/* The second attempt uses the same stage and candle tray as SC35.
 * The joke is the lack of response: Bonejangles never reciprocates. */
static void witnesses43(float t){
    rig_lod=0;
    for(int i=0;i<7;i++){
        Skin k=pa_citizen(i+3);k.s=.65f;
        float x=30+11*(i%6),y=26+8*(i/6);Pose p;ca_pose(&p,x,y,-.60f,-.9f,-.30f);
        float held=seg(t,CLIMB+.13f*i,CLIMB+.13f*i+.65f),fall=seg(t,FAIL+.11f*i,FAIL+.11f*i+.55f);
        p.armL=.30f+.45f*held*(1-fall);p.elbL=-.4f*held;p.pawL=PW_PALM;p.head_dy=-.8f*held+.6f*fall;p.browL=.22f+.25f*held;p.browR=.16f+.2f*fall;
        p.mshape=held>.5f&&fall<.5f?MO_O:MO_FLAT;p.mouth=.18f;p.lid=.16f*fall;rig_draw(&k,&p,NULL,t*30+i*7);
    }
    pa_reset();pa_hay(37,28);pa_hay(70,28);
    Skin nana=sk_nana();nana.s=.94f;Pose q;ca_pose(&q,62,26,-.73f,-.8f,-.15f);q.browL=.34f;q.browR=.23f;q.head_tilt=.07f;
    q.armL=.8f;q.elbL=-.52f;q.pawL=PW_PALM;rig_draw(&nana,&q,NULL,t*30);
    Skin pip=sk_pip();Pose p;ca_pose(&p,44,28,-.56f,-.8f,-.20f);
    float cover=fa_beat(t,9.6f,9.95f,LET,LET+.40f);
    p.armL=1.35f;p.elbL=-.85f;p.pawL=PW_HOLD;p.flops_cup=1;p.armR=.48f+.85f*cover;p.elbR=-.56f-.35f*cover;
    p.pawR=PW_PALM;p.browL=.27f+.23f*cover;p.browR=.17f+.22f*cover;p.mshape=MO_FLAT;
    rig_contact(&p,1,43.2f,19.7f,cover,-1);rig_draw(&pip,&p,NULL,t*30);
}
static void second_candles(float t){ca_tray();for(int i=0;i<3;i++){
    int out=i==0||(i==1&&t>=OUT);ca_candle(-7+i*7,-18,t,!out,i==1&&out?t-OUT:-1);
}}
static void attempt(float t){
    float offer=seg(t,TOP+.18f,HUG),release=seg(t,LET,LET+.55f),sit=seg(t,SIT-.45f,SIT+.35f);
    float hold=offer*(1-release),sad=seg(t,FAIL,FAIL+.65f),confess=fa_beat(t,F2-.25f,F2+.35f,F3+1.2f,HOLD+.55f);
    /* The skeleton remains rigid through the held embrace. Only the
     * rib light changes on the chord; no squash or responding arms. */
    pa_bones(t,.25f,.18f+.48f*fa_beat(t,HUG,HUG+.4f,KAZ,KAZ+.20f),0);
    Skin ff=sk_fuzz();ff.s=1.07f;Pose p;ca_pose(&p,24,0,-.75f,-.85f,-.12f);
    if(t<LET){
        act_walk_to(&p,t,CLIMB,TOP,24,-24,12);p.y=lerp(0,-10,seg(t,CLIMB,CLIMB+1.5f));
        if(t>=TOP){act_walk_to(&p,t,TOP+.60f,HUG,-24,-29,2);p.y=-10;}
    }else{act_walk_to(&p,t,LET+.35f,SIT,-29,14,9);p.y=-10;}
    p.lean=-.08f*hold+.065f*sad*release;p.sq=1-.06f*sad*release;p.kneel=.72f*sit;
    p.armL=.42f+.85f*hold;p.armR=.42f+.80f*hold;p.elbL=-.4f-.6f*hold;p.elbR=-.38f-.65f*hold;
    p.pawL=PW_PALM;p.pawR=PW_PALM;
    /* Contact stays on the front and near flank of the existing ribs,
     * with fixed elbows and no extension beyond the solver's reach. */
    rig_contact(&p,0,-36,-27,hold,1);rig_contact(&p,1,-34,-24,hold,-1);
    float assure=fa_beat(t,F1-.24f,F1+.24f,F1+1.15f,F1+1.65f);
    p.armR+=.65f*assure;p.elbR-=.45f*assure;p.browL=.20f+.32f*sad;p.browR=.14f+.22f*sad;p.scowl=-.25f*sad;
    act_focus(&p,-.79f+.48f*sit,-.92f+.77f*sit,.7f*sit-.15f*hold,1);p.head_tilt=-.10f*hold+.14f*sit;p.head_dy=1.0f*sit;
    p.eyes=hold>.93f&&t<KAZ?EY_CLOSED:EY_DOT;
    ca_talk(&p,lip("a",(int)((t-F1)*30),40)+lip("b",(int)((t-F2)*30),110)+lip("c",(int)((t-F3)*30),50));
    if(t>=SIT){p.armL+=.24f*confess;p.elbL-=.28f*confess;}
    rig_draw(&ff,&p,NULL,t*30);
    Skin fb=sk_bloom();fb.s=.98f;Pose b;ca_pose(&b,49,0,-.73f,-.9f,-.15f);
    act_walk_to(&b,t,LET+.90f,SIT+.6f,49,35,5);b.y=lerp(0,-10,seg(t,LET+.90f,LET+1.8f));
    float warning=fa_beat(t,B1-.25f,B1+.2f,PAT+.10f,PAT+.60f),comfort=seg(t,SIT,SIT+.8f);
    b.armL=.45f+.9f*warning+.65f*comfort;b.elbL=-.6f*warning-.45f*comfort;b.pawL=PW_PALM;b.browL=.22f+.20f*warning;b.browR=.15f+.18f*sad;
    b.kneel=.42f*comfort;b.head_tilt=.07f*comfort;act_focus(&b,-.78f,-.9f,.36f*comfort,1);ca_talk(&b,lip("d",(int)((t-B1)*30),30));
    rig_draw(&fb,&b,NULL,t*30);second_candles(t);
}
void scene_main(int f,int n){
    float t=f/30.f;(void)n;
    if(t<1.2f)wd_cam(-4,-18,1.45f);
    else if(t<CLIMB)wd_cam(35,-18,2.35f);
    else if(t<9.2f)wd_cam(-7,-20,1.55f);
    else if(t<TOP)wd_cam(53,15,2.5f);
    else if(t<KAZ-.4f)wd_cam(-35,-31,2.65f);
    else if(t<FAIL)wd_cam(-3,-25,3.5f);
    else if(t<LET)wd_cam(-21,-26,1.85f);
    else if(t<F2-.4f)wd_cam(-6,-24,1.92f);
    else if(t<HOLD)wd_cam(23,-22,2.48f);
    else wd_cam(-7,-23,1.5f);
    ca_stage(t);attempt(t);if(t<1.2f||(t>=CLIMB&&t<TOP)||t>=HOLD)witnesses43(t);
    fa_caption("Father, don't.",t,B1,1.0f);fa_caption("Nothing is unhuggable.",t,F1,1.4f);
    fa_caption("Eleven years ago tonight, I hugged someone who really needed it.",t,F2,3.6f);
    fa_caption("It didn't work then either.",t,F3,1.6f);
    if(t>=HUG&&t<KAZ)tk_text_outline(6,8,"(a terrible minor chord)",PAL_UI_CREAM,PAL_PAINT(PAINT_NAVY,0),1);
    if(t>=KAZ&&t<KAZ+.9f)tk_text_outline(176,12,"(kazoo)",PAL_UI_CREAM,PAL_PAINT(PAINT_NAVY,0),1);
    if(t>=FAIL&&t<LET){int y=(int)lerp(-24,6,seg(t,FAIL,FAIL+.15f));tk_rect(65,y,110,20,PAL_UI_RED_D);tk_frame(65,y,110,20,PAL_UI_CREAM);tk_text_outline(82,y+3,"FAIL x2",PAL_WHITE,PAL_UI_RED_D,2);}
}
void scene_main_audio(double t0, double dur) { (void)t0; (void)dur; }
void tk_music(void) {
    tk_note(0, 0.3, 40, TKV_NOISE, 0.15f);                                 /* a board creaks */
    babble_line(B1, 1.0f, 62, 0.16f); babble_line(F1, 1.4f, 50, 0.2f);
    for (int s = 0; s < 3; s++) tk_note(CLIMB + s * 1.6, 0.08, 45, TKV_NOISE, 0.12f);
    for (int k = 0; k < 3; k++) tk_note(HUG, KAZ - HUG, 52 + k * 3 + (k == 2 ? 1 : 0), TKV_SAW, 0.07f);   /* the chord won't stop */
    tk_slide(KAZ, 1.2, 50, 47, TKV_SAW, 0.2f);
    tk_note(OUT, 0.1, 50, TKV_NOISE, 0.15f);
    tk_sfx(FAIL, SFX_THUD, 0.5f); tk_note(FAIL + 0.1, 0.4, 47, TKV_SQ25, 0.2f);
    babble_line(F2, 3.6f, 48, 0.18f); babble_line(F3, 1.6f, 46, 0.16f);
}

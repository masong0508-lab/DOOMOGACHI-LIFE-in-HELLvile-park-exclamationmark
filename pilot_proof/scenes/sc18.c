/* SC18: Face painting. The third eye owns the blink. The two characters
 * keep their eyelines and props through both camera setups. */
#include "fair_acting.h"
#define SHOTS(X) X(a_easel, 4.0) X(b_third, 7.0)
#include "scene_tl.h"
static const float T1 = 1.4f, T_TIK = 4.1f, T2 = 4.8f, T3 = 8.4f, T_BACK = 9.9f;
static void kevin_pose(float f,Pose *p,void *ctx) {
    (void)ctx;float t=f/30,invite=fa_beat(t,T1-0.30f,T1+0.25f,T1+1.6f,T1+2.25f);
    float aside=fa_beat(t,T2-0.22f,T2+0.45f,T2+2.1f,T2+2.8f);
    float shy=fa_beat(t,T3-0.28f,T3+0.40f,10.2f,10.7f);
    float notice=fa_beat(t,T_BACK-0.10f,T_BACK+0.22f,10.50f,10.85f);
    pose_rest(p,-11,10);p->plant=1;act_idle(p,f,8,0.24f);
    p->turn=0.32f+0.20f*invite-0.14f*shy;
    act_focus(p,0.56f+0.18f*invite-0.23f*aside-0.12f*shy,0.82f-0.6f*aside,0.04f-0.25f*invite+0.43f*shy,1);
    p->head_tilt=-0.09f*invite+0.10f*shy;p->head_dy=0.8f*shy-0.35f*notice;
    p->lean=0.05f*invite-0.04f*shy;p->hips+=0.55f*invite;
    p->eyes=EY_DOT;p->browL=0.35f*aside+0.18f*notice;p->browR=0.15f*shy;
    p->blink=fmaxf(p->blink,fa_beat(t,T_TIK-0.035f,T_TIK,T_TIK+0.10f,T_TIK+0.17f));
    p->mouth=lip("a1_05_kevin_01",(int)((t-T1)*30),72)+lip("a1_05_kevin_02",(int)((t-T2)*30),99)+lip("a1_05_kevin_03",(int)((t-T3)*30),36);
    p->mshape=p->mouth>0.05f?MO_OPEN:MO_SMILE;p->smile=0.3f-0.24f*shy;
    /* Palette is in the left grip for the whole conversation. The brush
     * points toward his own face only during the explanation. */
    p->pawL=PW_HOLD;p->armL=0.68f;p->elbL=0.55f;
    rig_contact(p,0,p->x-5.8f,p->y-10.0f,0.95f,1);
    p->pawR=PW_HOLD;p->armR=0.32f+0.65f*invite+0.60f*aside;p->elbR=-0.5f*invite-0.55f*aside;
    rig_contact(p,1,p->x+5.8f-2.2f*aside,p->y-10.0f-5.0f*aside,0.50f*invite+0.45f*aside,-1);
}
static void kevin(float t) {
    Skin k=sk_kevin();k.s=1.08f;rig_play(&k,kevin_pose,NULL,t*30,NULL);
    float x=rig_hand_x[0],y=rig_hand_y[0];
    wd_blob_ol(x-3,y+0.5f,5.2f,3.8f,-0.2f,PAL_PAINT(PAINT_CARAMEL,2),INK,WB_SHADE);
    static const uint8_t col[]={PAL_PAINT(PAINT_CHERRY,1),PAL_PAINT(PAINT_SKY,1),PAL_PAINT(PAINT_LEMON,1),PAL_PAINT(PAINT_MINT,1)};
    for(int j=0;j<4;j++)wd_blob(x-5.5f+j*1.8f,y-1.0f+(j&1),0.7f,0.65f,0,col[j],0);
    rig_grip(0,0,0.8f);
    x=rig_hand_x[1];y=rig_hand_y[1];
    float u=fa_beat(t,T2-0.22f,T2+0.45f,T2+2.1f,T2+2.8f),a=-0.80f-0.95f*u;
    float dx=cosf(a),dy=sinf(a);
    wd_line(x-dx*2,y-dy*2,x+dx*6,y+dy*6,0.65f,PAL_PAINT(PAINT_CARAMEL,0));
    wd_blob_ol(x+dx*6,y+dy*6,0.8f,1.5f,a+1.57f,PAL_PAINT(PAINT_ROSE,1),INK,WB_SHADE);rig_grip(1,a,0.65f);
}
static void sunny_pose(float f,Pose *p,void *ctx) {
    (void)ctx;float t=f/30,eyes=seg(t,1.12f,1.55f),third=fa_beat(t,T_TIK-0.16f,T_TIK+0.25f,8.0f,8.55f);
    float curious=fa_beat(t,T_TIK+0.02f,T_TIK+0.40f,9.42f,9.78f),answer=fa_beat(t,T_BACK-0.24f,T_BACK+0.20f,10.22f,10.70f);
    pose_rest(p,24,12);p->plant=1;act_idle(p,f,81,0.13f);p->turn=-0.46f-0.13f*curious;
    act_focus(p,-0.54f-0.22f*curious,-0.55f-0.32f*eyes,-0.10f-0.65f*third+0.12f*answer,1);
    p->head_tilt=0.14f*curious-0.10f*answer;p->head_dy=-0.5f*curious+0.5f*answer;
    p->lean=-0.055f*curious+0.035f*answer;p->ears=1+0.14f*curious-0.10f*answer;
    p->eyes=EY_DOT;p->browL=0.22f*curious;p->browR=0.08f*curious;
    p->blink=fmaxf(p->blink,fa_beat(t,T_BACK-0.045f,T_BACK,T_BACK+0.09f,T_BACK+0.18f));
    p->mshape=MO_SMILE;p->mouth=0;p->smile=0.15f+0.2f*answer;
    p->armR=0.43f;p->elbR=-0.14f;p->pawR=PW_HOLD;p->armL=0.35f;
}
static void easel(void) {
    wd_line(-44,11,-38,-18,0.85f,PAL_PAINT(PAINT_CARAMEL,0));wd_line(-31,11,-38,-18,0.85f,PAL_PAINT(PAINT_CARAMEL,0));
    wd_rect(-51,-27,27,17,PAL_UI_CREAM,PAL_PAINT(PAINT_CARAMEL,0));
    wd_text(-49,-24,"ANY FACE",0.37f,PAL_PAINT(PAINT_MAGENTA,0),0);
    wd_text(-49,-16,"(within reason)",0.23f,PAL_PAINT(PAINT_NAVY,1),0);
}
static void set18(float t,int closer) {
    wd_cam(closer?6:-4,closer?-8:-17,closer?2.45f:1.96f);
    fair_backdrop(t*30,-90,90);crowd_bg(t,-140,140,23);
    fair_stall(-8,76,PAL_PAINT(PAINT_TANGERINE,1),closer?NULL:"FACE PAINTING",!closer);
    wd_rect(-65,13,130,28,PAL_RAMP(RAMP_PEACH,5),0);
    for(int i=-4;i<=4;i++)wd_line(i*15,13,i*20,41,0.28f,PAL_RAMP(RAMP_PEACH,3));
    easel();rig_shadow=PAL_RAMP(RAMP_PEACH,3);rig_lod=1;
    kevin(t);Skin u=sk_sunny();u.s=0.88f;rig_play(&u,sunny_pose,NULL,t*30,NULL);fa_case(u.s);
}
SHOT(a_easel,{set18(ta,0);fa_caption("Yep. Three eyes. Go on, you can look.",ta,T1,2.4f);})
SHOT(b_third,{set18(ta,1);
    if(ta>=T_TIK&&ta<T_TIK+0.33f)tk_text_outline(96,18,"tik",PAL_WHITE,PAL_PAINT(PAINT_NAVY,0),1);
    fa_caption("Everyone asks about the first two. Nobody asks about the third one.",ta,T2,3.3f);
    fa_caption("He's very sensitive.",ta,T3,1.2f);
})
void tk_music(void) {
    hahaland_bed(0, 11, 0.07f, 0, 0);
    babble_line(T1, 2.4f, 58, 0.2f); tk_note(T_TIK, 0.04, 98, TKV_SINE, 0.2f);
    babble_line(T2, 3.3f, 56, 0.2f); babble_line(T3, 1.2f, 55, 0.18f);
    tk_note(T_BACK, 0.04, 96, TKV_SINE, 0.15f); tk_note(T_BACK + 0.06, 0.04, 96, TKV_SINE, 0.15f);
}

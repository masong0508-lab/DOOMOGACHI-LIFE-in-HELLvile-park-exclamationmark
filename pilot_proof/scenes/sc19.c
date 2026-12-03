/* SC19: A joke, a response, and then an unexpected late laugh. Stage
 * the pause before Hattie's turn; the other side of the Wall stays unseen. */
#include "fair_acting.h"
#define SHOTS(X) X(a_tent, 3.6) X(b_joke, 4.6) X(c_wall, 5.3)
#include "scene_tl.h"
static const float T1=1.5f,T_WHO=2.5f,T2=3.6f,T_LAUGH=7.2f,T_WALL=8.5f,T3=10.2f;
static const float T_HUSH=12.0f;
static void hattie_pose(float f,Pose *p,void *ctx) {
    (void)ctx;float t=f/30;
    float ask=fa_beat(t,T1-0.33f,T1+0.10f,T_WHO+0.32f,T2-0.1f);
    float punch=fa_beat(t,T2-0.15f,T2+0.35f,T2+1.3f,T2+1.9f),thanks=fa_beat(t,5.8f,6.2f,6.9f,7.35f);
    float eye=fa_beat(t,T_WALL,T_WALL+0.16f,11.8f,12.35f),head=fa_beat(t,T_WALL+0.14f,T_WALL+0.58f,12.0f,12.6f);
    float body=fa_beat(t,T_WALL+0.33f,T_WALL+1.0f,12.2f,13.0f),dry=fa_beat(t,T3-0.24f,T3+0.23f,12.05f,12.7f);
    float near=seg(t,T_HUSH,T_HUSH+0.24f),quiet=seg(t,T_HUSH+0.18f,T_HUSH+0.78f);
    pose_rest(p,0,0);p->plant=1;act_idle(p,f,9,0.22f);
    p->turn=-0.08f+0.54f*body*(1-quiet)+0.60f*quiet;p->lean=-0.06f*ask+0.07f*punch+0.06f*body;
    act_focus(p,lerp(-0.12f-0.23f*ask+0.85f*head,0.87f,quiet),
              lerp(-0.15f-0.25f*ask+1.05f*eye,0.94f,near),0.10f+0.24f*ask-0.25f*eye+0.45f*near,1);
    p->head_tilt=0.07f*ask-0.07f*punch+0.12f*head;p->head_dy=1.0f*thanks-0.7f*eye+0.5f*dry;
    p->eyes=EY_DOT;p->browL=0.28f*ask+0.45f*eye;p->browR=0.15f*ask+0.18f*eye;
    p->lid=0.22f*dry;p->blink=fmaxf(p->blink,k_pulse(f,T_WALL*30+3,3));
    p->mouth=lip("a1_06_hattie_01",(int)((t-T1)*30),24)+lip("a1_06_hattie_02",(int)((t-T2)*30),100)+lip("a1_06_hattie_03",(int)((t-T3)*30),18);
    p->mshape=p->mouth>0.05f?MO_OPEN:quiet>0.5f?MO_FLAT:MO_SMILE;
    p->smile=0.40f+0.25f*punch-0.42f*dry-0.4f*quiet;
    /* Fixed mic grip, deliberately lower it while waiting for the answer. */
    p->armR=1.05f;p->elbR=-0.9f;p->pawR=PW_HOLD;
    float lower=0.55f*ask*seg(t,T1+0.6f,T_WHO)+0.65f*fa_beat(t,7.0f,7.65f,10.0f,10.35f);
    rig_contact(p,1,p->x+4.5f+1.1f*body+2.4f*quiet,p->y-15.0f+4.4f*lower+6.4f*quiet,1,-1);
    p->armL=0.36f+0.8f*ask+0.90f*punch+0.55f*thanks;p->elbL=0.62f*ask-0.6f*punch;p->pawL=PW_PALM;
    p->sq*=1-0.035f*thanks;
}
static void hattie(float t){
    Skin h=sk_hattie();h.s=1.08f;rig_shadow=PAL_RAMP(RAMP_WOOD,3);rig_lod=1;rig_play(&h,hattie_pose,NULL,t*30,NULL);
    float x=rig_hand_x[1],y=rig_hand_y[1],a=-1.65f+0.3f*seg(t,T_WALL,T_WALL+0.8f)+1.65f*seg(t,T_HUSH+0.18f,T_HUSH+0.78f);
    float dx=cosf(a),dy=sinf(a);
    wd_line(x-2*dx,y-2*dy,x+4.6f*dx,y+4.6f*dy,0.9f,PAL_GRAY_D);
    wd_blob_ol(x+5.2f*dx,y+5.2f*dy,1.5f,1.6f,a,PAL_GRAY,INK,WB_SHADE);
    wd_line(x+4.6f*dx-0.7f,y+4.6f*dy,x+4.6f*dx+0.7f,y+4.6f*dy,0.25f,PAL_GRAY_L);
    rig_grip(1,a,0.9f);
}
static void tent_in(float t){
    static const uint8_t c[]={PAL_PAINT(PAINT_GRAPE,0),PAL_PAINT(PAINT_ROSE,0),PAL_PAINT(PAINT_ROSE,2)};
    tk_vgrad(0,0,TW,TH,c,3);
    for(int k=-6;k<=6;k++){
        float x=k*19.0f;
        wd_quad(x-8,-75,x+8,-75,x+12,2,x-11,2,k&1?PAL_PAINT(PAINT_ROSE,0):PAL_PAINT(PAINT_GRAPE,1),0);
        wd_line(x-7,-68,x-11,1,0.4f,PAL_PAINT(PAINT_GRAPE,0));
    }
    /* Lavender canvas showing through the stage-right seam. The reverse
     * in Lulla's tent has the rose canvas and this same knotted tie. */
    wd_tri(46,-58,49,1,35,1,PAL_PAINT(PAINT_LAVENDER,1));
    wd_line(46,-58,35,1,0.7f,PAL_PAINT(PAINT_ROSE,1));
    wd_line(41,-29,46,-28,0.7f,PAL_PAINT(PAINT_HONEY,2));
    wd_line(44,-28.5f,45.5f,-25,0.6f,PAL_PAINT(PAINT_HONEY,2));
    wd_rect(-180,1,360,110,PAL_RAMP(RAMP_WOOD,3),0);
    wd_quad(-43,0,43,0,55,12,-55,12,PAL_RAMP(RAMP_WOOD,5),INK);
    wd_rect(-55,12,110,5,PAL_RAMP(RAMP_WOOD,2),INK);
    for(int k=-4;k<=4;k++)wd_line(k*9,0,k*12,12,0.35f,PAL_RAMP(RAMP_WOOD,3));
    wd_blob(-10,3,27,7,0,PAL_RAMP(RAMP_WOOD,6),0);
    wd_rect(-35,-50,70,12,PAL_UI_CREAM,PAL_PAINT(PAINT_CHOCOLATE,1));
    wd_text(-32,-48,"HATTIE HAHA, LIVE!",0.45f,PAL_PAINT(PAINT_MAGENTA,0),0);
    wd_text(-11,-43,"(mostly)",0.28f,PAL_PAINT(PAINT_NAVY,0),0);
    for(int k=-2;k<=2;k++){
        float x=k*15;wd_line(x,-37,x,-35,0.35f,PAL_PAINT(PAINT_CHOCOLATE,1));
        wd_blob_ol(x,-33.6f,1.6f,1.7f,0,PAL_PAINT(PAINT_LEMON,2),INK,WB_SHADE);
    }
    (void)t;
}
/* Seen from the back: a seated audience watches Hattie, not the camera.
 * Chair, body, neck and head share one fixed ground anchor. Stagger the
 * shoulders after the punchline instead of synchronizing eight bobs. */
static void audience(float t){
    static const uint8_t fur[]={PAL_PAINT(PAINT_CARAMEL,1),PAL_PAINT(PAINT_BONE,1),PAL_PAINT(PAINT_HONEY,1),PAL_PAINT(PAINT_LAVENDER,1)};
    static const uint8_t cloth[]={PAL_PAINT(PAINT_TEAL,0),PAL_PAINT(PAINT_GRAPE,1),PAL_PAINT(PAINT_ROSE,0),PAL_PAINT(PAINT_HONEY,0)};
    for(int i=0;i<8;i++){
        float x=-62+i*18.0f,y=31+(i&1)*4;
        float laugh=fa_beat(t,T_LAUGH+i*0.035f,T_LAUGH+0.22f+i*0.035f,T_LAUGH+0.70f,T_LAUGH+1.1f+i*0.035f);
        float bob=0.65f*laugh*sinf((t-T_LAUGH)*18+i),look=fa_beat(t,T_WALL+0.10f+i*0.04f,T_WALL+0.50f+i*0.04f,12.0f,12.7f);
        wd_rect(x-6,y,12,2,PAL_RAMP(RAMP_WOOD,2),INK);wd_line(x-4,y,x-4,y+7,0.7f,PAL_GRAY_D);wd_line(x+4,y,x+4,y+7,0.7f,PAL_GRAY_D);
        wd_blob_ol(x,y-5+bob,5.6f,7.5f,0,cloth[i%4],INK,WB_SHADE);
        float hx=x+1.3f*look,hy=y-14+bob;
        for(int q=-1;q<=1;q+=2)wd_blob_ol(hx+q*3.6f,hy-4.8f,1.8f,(i%3==0?5.3f:2.2f),q*0.13f,fur[i%4],INK,WB_SHADE);
        wd_blob_ol(hx,hy,6.1f,5.8f,0.07f*look,fur[i%4],INK,WB_SHADE);
        wd_rect(x-6,y-1,12,3,PAL_RAMP(RAMP_WOOD,3),INK);
    }
}
static void stage19(float t,int close){
    wd_cam(close?3:0,close?-22:-9,close?2.75f:1.68f);tent_in(t);hattie(t);
    if(!close)audience(t);
}
SHOT(a_tent,{stage19(ta,0);fa_caption("Knock knock.",ta,T1,0.8f);fa_caption("Who's there?",ta,T_WHO,0.8f);})
SHOT(b_joke,{stage19(ta,ta<T_LAUGH+0.10f);fa_caption("Exactly! Nobody ever says! Thank you, I'm here all night.",ta,T2,3.4f);})
SHOT(c_wall,{stage19(ta,1);fa_caption("[A laugh from beyond the Wall, late]",ta,T_WALL,1.15f);
    fa_caption("...Yikes.",ta,T3,0.90f);fa_caption("[A soft shh, next door]",ta,T_HUSH,0.88f);})
void tk_music(void) {
    hahaland_bed(0, 13.5, 0.06f, T_WALL + 0.2, 13.5);   /* the music ducks to nothing */
    babble_line(T1, 0.8f, 66, 0.22f);
    for (int v = 0; v < 6; v++) babble_line(T_WHO + v * 0.03, 0.8f, 60 + v * 3, 0.06f);
    babble_line(T2, 3.4f, 66, 0.22f);
    for (int v = 0; v < 8; v++) for (int k = 0; k < 4; k++) tk_slide(T_LAUGH + v * 0.03 + k * 0.15, 0.1, 64 + v * 2, 68 + v * 2, TKV_TRI, 0.04f);
    for (int k = 0; k < 4; k++) tk_slide(T_WALL + k * 0.16, 0.1, 55, 58, TKV_TRI, 0.025f);   /* one voice, far, filtered */
    babble_line(T3, 0.6f, 63, 0.16f);
    tk_slide(T_HUSH, 0.43, 112, 99, TKV_NOISE, 0.085f);
}

/* sc17.c - SC17 (1-04) THE MIDSUMMER GIGGLE, HOOK-A-DUCK - DUSK. Steamy
 * introduces her ducks like a proud mother at a recital. One at the back
 * faces the Wall; nobody knows it. It squeaks by itself: three, then one.
 * Steamy very slowly sinks Duckworth. Blub. No recordings: bubbles + babble. */
#include "fair_common.h"
#include "rig.h"
#define SHOTS(X) X(a_fair, 2.5) X(b_ducks, 4.7) X(c_wall, 2.4) X(d_squeak, 4.9)
#include "scene_tl.h"

static const float T1 = 3.0f, T2 = 4.4f, T3 = 6.4f, T_POP = 7.2f, T4 = 7.6f, T_SELF = 9.9f, T_SQZ = 10.4f, T_SINK = 13.4f;
static const float SQ[4] = { 10.9f, 11.4f, 11.9f, 12.8f };

static void duck(float x, float y, int wall, float squash, float t) {
    float bob = 0.4f * sinf(t * 0.15f + x);
    float dir = wall ? 1 : -1;
    wd_blob_ol(x, y + bob, 3.4f, 2.4f * squash, 0, PAL_PAINT(PAINT_LEMON, 1), INK, WB_SHADE);
    wd_blob_ol(x + dir * 2.2f, y - 2.6f + bob, 1.9f, 1.8f, 0, PAL_PAINT(PAINT_LEMON, 1), INK, 0);
    wd_tri(x + dir * 3.8f, y - 2.8f + bob, x + dir * 5.6f, y - 2.4f + bob, x + dir * 3.8f, y - 2 + bob, PAL_PAINT(PAINT_TANGERINE, 1));
    if (!wall) wd_blob(x + dir * 2.6f, y - 3.2f + bob, 0.4f, 0.4f, 0, INK, 0);
}
static void tub(float ta, float sink) {
    wd_blob_ol(10, 6, 26, 6, 0, PAL_PAINT(PAINT_SKY, 1), INK, 0);
    wd_blob(10, 5, 23, 4, 0, PAL_PAINT(PAINT_SKY, 2), 0);
    float sq = ta >= T_SELF && ta < T_SELF + 0.2f ? 0.7f : 1;
    for (int k = 0; k < 4; k++) if (!(k == 0 && sink > 0)) duck(-4 + k * 8, 6 + (k & 1), 0, 1, ta * 30);
    if (sink > 0) duck(-4, 6 + sink * 4, 0, 1, ta * 30);
    float usq = 1; for (int i = 0; i < 4; i++) if (ta >= SQ[i] && ta < SQ[i] + 0.15f) usq = 0.7f;
    duck(26, 2, 1, ta >= T_SELF && ta < T_SELF + 0.2f ? sq : usq, ta * 30);   /* the one at the back, facing the Wall */
}
static void stage(float ta) {
    fair_backdrop(ta * 30, -80, 80);
    crowd_bg(ta, -120, 120, 17);
    fair_stall(10, 60, PAL_PAINT(PAINT_SKY, 1), "HOOK-A-DUCK", 1);
    /* Painted rosettes and a fixed scalloped trim give the attraction its
     * own silhouette; the empty center remains the stage for the joke. */
    for(int i=0;i<5;i++){float x=-15+12*i;wd_blob_ol(x,-13,2.6f,2.6f,0,PAL_PAINT(PAINT_SKY,1),INK,WB_SHADE);wd_blob(x,-13,1.2f,1.2f,0,PAL_PAINT(PAINT_LEMON,2),0);}
    wd_rect(-20,13,60,3,PAL_PAINT(PAINT_CARAMEL,1),INK);
}
/* The actual title skins replace the old overpainted duplicate eyes
 * and detached webbed fingers. A single grip owns the hook pole. */
static float moment(float t,float a,float b,float c,float d){return seg(t,a,b)*(1-seg(t,c,d));}
static void visitor_pose(float f,Pose *p,void *ctx){
    (void)ctx;float t=f/30,eye=seg(t,T_POP-0.06f,T_POP+0.15f),head=seg(t,T_POP+0.03f,T_POP+0.32f);
    float squeak=moment(t,T_SELF,T_SELF+0.19f,T_SELF+0.65f,T_SELF+0.95f);
    pose_rest(p,39,12);p->plant=1;p->turn=-0.50f+0.15f*head;
    act_focus(p,-0.71f+0.38f*head,-0.84f+0.45f*eye,0.35f+0.34f*eye-0.45f*squeak,1);
    p->eyes=squeak>0.65f?EY_WIDE:EY_DOT;p->mshape=MO_FLAT;p->head_tilt=-0.05f+0.13f*head;
    p->head_dy=-0.6f*squeak;p->ears=1+0.12f*squeak;p->brow=0.18f*squeak;p->blink=k_blinks(f,42);
    p->lean=-0.05f*head+0.07f*squeak;p->armL=0.30f;p->armR=0.45f;p->pawR=PW_HOLD;
}
static void keeper_pose(float f,Pose *p,void *ctx){
    float t=f/30,px=*(float*)ctx;
    float proud=moment(t,T1-0.33f,T1+0.15f,T2+0.8f,T3-0.15f);
    float confused=moment(t,T3-0.16f,T_POP+0.32f,T_SELF+0.35f,T_SELF+0.8f);
    float hear=moment(t,T_SELF,T_SELF+0.18f,T_SELF+0.5f,T_SELF+0.84f);
    float sink=seg(t,T_SINK,T_SINK+1);
    pose_rest(p,-18,7);p->plant=1;p->turn=0.36f+0.22f*confused;
    act_idle(p,f,37,0.16f);
    act_focus(p,0.56f+0.26f*confused,0.75f+0.20f*confused,0.20f+0.55f*confused+0.15f*sink,1);
    p->lean=0.035f*proud+0.11f*confused-0.06f*hear+0.10f*sink;
    p->head_tilt=-0.075f*proud+0.14f*confused-0.05f*hear;p->head_dy=0.7f*confused-0.7f*hear;
    p->eyes=hear>0.65f?EY_WIDE:EY_DOT;p->browL=0.45f*confused;p->browR=-0.11f*confused;
    p->lid=0.19f*confused;p->blink=fmaxf(p->blink,k_pulse(f,T_POP*30+2,3));
    p->mouth=lip("a1_04_steamy_01",(int)((t-T1)*30),27)+lip("a1_04_steamy_02",(int)((t-T2)*30),45)+lip("a1_04_steamy_03",(int)((t-T3)*30),24)+lip("a1_04_steamy_04",(int)((t-T4)*30),54);
    p->mshape=p->mouth>0.04f?MO_OPEN:confused>0.5f?MO_FLAT:MO_SMILE;
    p->smile=0.35f*proud-0.06f*confused;p->sq*=1-0.035f*sink;
    p->armR=0.88f;p->elbR=-0.58f;p->pawR=PW_HOLD;
    rig_contact(p,1,p->x+6.2f+0.035f*(px+4),p->y-11.0f+2.7f*sink,1,-1);
    p->armL=0.28f+0.50f*proud;p->elbL=-0.5f*proud;p->pawL=PW_PALM;
    rig_contact(p,0,p->x-1.5f,p->y-10.2f,0.80f*proud,1);
}
static void steamy_draw(float ta,float px){
    Skin u=sk_sunny();u.s=0.8f;rig_shadow=PAL_RAMP(RAMP_PEACH,4);rig_play(&u,visitor_pose,NULL,ta*30,NULL);
    /* Sunny still has the suitcase from the preceding gate/fountain scene. */
    float cx=rig_hand_x[1],cy=rig_hand_y[1];
    wd_rect(cx-3.8f,cy+0.8f,7.6f,5.6f,PAL_PAINT(PAINT_CARAMEL,1),INK);
    wd_line(cx-3.7f,cy+2.4f,cx+3.7f,cy+2.4f,0.32f,PAL_PAINT(PAINT_CARAMEL,0));
    wd_blob(cx+1.6f,cy+4.3f,1,1,0,PAL_PAINT(PAINT_ROSE,2),0);rig_grip(1,0,0.64f);
    Skin c=sk_steamy();c.s=1.03f;rig_play(&c,keeper_pose,&px,ta*30,NULL);
    critter_mouth_x=rig_mouth_x;critter_mouth_y=rig_mouth_y;
    float x=rig_hand_x[1],y=rig_hand_y[1],sink=seg(ta,T_SINK,T_SINK+1),tipy=1+3*sink;
    wd_line(x,y,px,tipy,0.56f,PAL_PAINT(PAINT_CARAMEL,0));rig_grip(1,atan2f(tipy-y,px-x),0.55f);
}
/* Fixed caption band, not a speech bubble covering the acting. */
static void duck_caption(const char *str,float ta,float t0,float len){
    if(ta<t0||ta>=t0+len+0.08f)return;
    tk_rect(0,147,TW,13,PAL_PAINT(PAINT_NAVY,0));tk_text((TW-tk_text_w(str,1))/2,149,str,PAL_UI_CREAM,1);
}
SHOT(a_fair, { wd_cam(lerp(-40, -10, seg(ta, 0, 2.5f)), -24, 1.4f); stage(ta); tub(ta, 0); steamy_draw(ta, -4); })
SHOT(b_ducks, {
    wd_cam(5, -13, 2.3f); stage(ta); tub(ta, 0);
    float px = -4+8*seg(ta,T2-0.24f,T2+0.18f)+8*seg(ta,T3-0.18f,T3+0.24f);
    steamy_draw(ta, px);
    duck_caption("This is Duckworth!",ta,T1,0.9f);
    duck_caption("That's Quackers. He bites.",ta,T2,1.5f);
    duck_caption("And that's...",ta,T3,0.8f);
})
SHOT(c_wall, {
    if(ta<T4+0.40f){wd_cam(24,-2,4.0f);stage(ta);tub(ta,0);}
    else {wd_cam(5,-13,2.35f);stage(ta);tub(ta,0);steamy_draw(ta,26);}
    if (ta >= T_POP && ta < T_POP + 0.3f) tk_text_outline(150, 30, "!", PAL_WHITE, PAL_PAINT(PAINT_NAVY, 1), 3);
    duck_caption("...Huh. I don't know that one.",ta,T4,1.8f);
})
SHOT(d_squeak, {
    wd_cam(5, -13, 2.3f); stage(ta);
    float sink = seg(ta, T_SINK, T_SINK + 1.0f);
    tub(ta, sink);
    steamy_draw(ta,lerp(26,-4,seg(ta,T_SQZ-0.20f,T_SQZ+0.45f)));
    for (int i = 0; i < 4; i++) if (ta >= SQ[i] && ta < SQ[i] + 0.35f) tk_text_outline((int)wd_sx(26) - 10, (int)wd_sy(-8), "squeak", PAL_WHITE, PAL_PAINT(PAINT_LEMON, 0), 1);
    if (ta >= T_SELF && ta < T_SELF + 0.35f) tk_text_outline((int)wd_sx(26) - 10, (int)wd_sy(-8), "squeak", PAL_WHITE, PAL_PAINT(PAINT_LEMON, 0), 1);
    if (ta >= T_SQZ && ta < T_SQZ + 0.35f) tk_text_outline((int)wd_sx(-4) - 10, (int)wd_sy(-8), "squeak", PAL_WHITE, PAL_PAINT(PAINT_LEMON, 0), 1);
    if (ta >= T_SINK + 0.8f && ta < T_SINK + 1.2f) tk_text_outline((int)wd_sx(-4) - 6, (int)wd_sy(0), "blub", PAL_WHITE, PAL_PAINT(PAINT_SKY, 0), 1);
})
void tk_music(void) {
    hahaland_bed(0, 14.5, 0.08f, 0, 0);
    for (int k = 0; k < 6; k++) tk_slide(0.3 + k * 0.4, 0.3, 62 + k * 2, 66 + k * 2, TKV_TRI, 0.02f);   /* happy walla */
    babble_line(T1, 0.9f, 70, 0.2f); babble_line(T2, 1.5f, 70, 0.2f); babble_line(T3, 0.8f, 70, 0.2f);
    tk_note(T_POP, 0.05, 90, TKV_SQ12, 0.2f);
    babble_line(T4, 1.8f, 66, 0.2f);
    tk_slide(T_SELF, 0.12, 88, 92, TKV_SQ25, 0.2f);
    tk_slide(T_SQZ, 0.12, 86, 90, TKV_SQ25, 0.2f);
    for (int i = 0; i < 4; i++) tk_slide(SQ[i], 0.12, 88, 92, TKV_SQ25, 0.2f);
    tk_slide(T_SINK + 0.8, 0.3, 60, 48, TKV_SINE, 0.15f);   /* blub */
}

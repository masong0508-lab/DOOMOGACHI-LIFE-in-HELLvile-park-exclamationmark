/* SC24: two stopped clocks. The newer show handoff requires Mascotty
 * never to move. Only Sunny, the removable paper, crowd and light act. */
#include "fair_acting.h"
#define SHOTS(X) X(a_meet, 8.0) X(b_page, 10.0)
#include "scene_tl.h"
static const float T_STOP = 2.0f, T_OPEN = 8.4f, T_TAKE = 10.0f, T_WAVE = 12.5f, T_BACK = 15.0f;
static const float MX=-17, SX=5, GY=10;
static float paper_x,paper_y;
/* A fixed composition and independent crossing paths. Nobody walks
 * through the two performers. They are still, not on a shared idle loop. */
static void edge(float t){
    static const uint8_t sky[]={PAL_PAINT(PAINT_NAVY,0),PAL_PAINT(PAINT_GRAPE,0),PAL_PAINT(PAINT_LAVENDER,0)};
    tk_vgrad(0,0,TW,TH,sky,3);
    for(int i=-5;i<6;i++){
        float x=i*26.0f,y=-43-2*(i&1);
        wd_rect(x-12,y+9,24,28,PAL_PAINT(PAINT_GRAPE,0),INK);
        wd_tri(x-14,y+10,x+14,y+10,x,y,PAL_PAINT(PAINT_TEAL,0));
        for(int j=0;j<3;j++)wd_rect(x-8+j*6,y+17,4,6,PAL_PAINT(PAINT_HONEY,1),0);
        wd_rect(x-12,y+11,24,3,PAL_PAINT(PAINT_LAVENDER,1),0);
        wd_line(x+10,y+6,x+14,y+10,0.38f,PAL_PAINT(PAINT_CHOCOLATE,0));
        wd_blob_ol(x+13,y+12,1.7f,2.1f,0,PAL_PAINT(PAINT_LEMON,1),INK,WB_SHADE);
    }
    wd_rect(-240,-8,480,160,PAL_RAMP(RAMP_STONE,3),0);
    for(int j=0;j<9;j++){float y=-8+j*4+j*j*0.4f;wd_line(-220,y,220,y,0.25f,PAL_RAMP(RAMP_STONE,2));}
    for(int i=-16;i<=16;i++)wd_line(i*5,-8,i*24,95,0.24f,PAL_RAMP(RAMP_STONE,2));
    wd_blob(-8,10,35,12,0,PAL_PAINT(PAINT_SKY,0),0);
    wd_blob(-8,10,25,8,0,PAL_PAINT(PAINT_SKY,1),0);
    for(int i=0;i<10;i++){
        float x=fmodf(t*(5.1f+(i%3)*0.65f)+i*23.4f,220.0f)-110;
        if(i&1)x=-x;
        float y=-5+2*(i%3); Skin k=sk_citizen(191u+i*43u); k.s=0.39f+0.035f*(i%3);
        Pose q;pose_rest(&q,x,y);q.turn=i&1?-0.73f:0.73f;act_stride(&q,t*(5.1f+(i%3)*0.65f),6,0);
        q.smile=0.3f;q.mshape=MO_SMILE;q.mouth=0;q.eyes=EY_DOT;
        rig_draw(&k,&q,NULL,t*30+i*19);
    }
}
static void page(float x,float y,float a,float reveal){
    float ca=cosf(a),sa=sinf(a),w=6.0f*fmaxf(0.12f,fabsf(cosf(reveal*3.141593f)));
    wd_quad(x,y,x+w*ca,y+w*sa,x+w*ca+8*sa,y+w*sa-8*ca,x+8*sa,y-8*ca,PAL_UI_CREAM,PAL_PAINT(PAINT_SKY,0));
    if(reveal>0.82f&&fabsf(a)<0.35f){wd_text(x+1.8f,y-7,"3",0.63f,PAL_PAINT(PAINT_NAVY,1),0);wd_line(x+1,y-2.3f,x+4.8f,y-2.3f,0.3f,PAL_GRAY_D);}
}
static void case_at(float x,float y){
    wd_rect(x-4.4f,y-6.2f,8.8f,6.2f,PAL_PAINT(PAINT_CARAMEL,1),INK);
    wd_line(x-4,y-3.8f,x+4,y-3.8f,0.35f,PAL_PAINT(PAINT_CARAMEL,0));
    wd_line(x-1.8f,y-6.9f,x+1.8f,y-6.9f,0.6f,PAL_PAINT(PAINT_CHOCOLATE,1));
    wd_blob(x+2,y-2.4f,0.75f,0.75f,0,PAL_PAINT(PAINT_ROSE,2),0);
}
static void egg_at(float x,float y){
    wd_blob_ol(x,y+1,5.8f,3.7f,0,PAL_PAINT(PAINT_CARAMEL,1),INK,WB_SHADE);
    for(int j=-2;j<=2;j++)wd_line(x+j*2,y-0.8f,x+j*1.7f,y+3.3f,0.32f,PAL_PAINT(PAINT_CARAMEL,0));
    wd_blob_ol(x,y-3.5f,3.2f,4.4f,0,PAL_PAINT(PAINT_BONE,2),INK,WB_SHADE);
    wd_blob(x-0.8f,y-4.6f,0.65f,0.65f,0,PAL_PAINT(PAINT_ROSE,2),0);
    wd_blob(x+1.0f,y-2.2f,0.6f,0.6f,0,PAL_PAINT(PAINT_MINT,2),0);
    wd_blob_ol(x,y-0.7f,5.1f,1.7f,0,PAL_WHITE,PAL_PAINT(PAINT_SKY,0),0);
}
static void mascot(void){
    Skin k=sk_mascotty();k.s=0.97f;
    Pose p;pose_rest(&p,MX,GY);/* Invariant title-model pose. The page rests against her paw. */
    rig_draw(&k,&p,NULL,0);paper_x=rig_hand_x[1];paper_y=rig_hand_y[1];
}
static void visitor(float t){
    Skin k=sk_sunny();k.s=0.87f;Pose p;pose_rest(&p,SX,GY);p.plant=1;
    /* Walk in on planted feet; at the end of the approach exactly the
     * same neutral pose is held for the standoff. No blinking/springs. */
    p.turn=-0.72f;act_walk_to(&p,t*30,0,T_STOP*30,34,SX,5);
    float lower=seg(t,T_OPEN+0.18f,T_OPEN+0.91f),reach=seg(t,9.34f,T_TAKE),take=seg(t,T_TAKE,T_TAKE+0.45f);
    float notice=seg(t,T_OPEN,T_OPEN+0.32f),eyes=seg(t,14.72f,15.05f),wave=fa_beat(t,T_BACK,T_BACK+0.65f,16.75f,17.6f);
    float look=notice*(1-eyes);
    float hear=fa_beat(t,T_WAVE,T_WAVE+0.25f,T_WAVE+0.9f,T_WAVE+1.5f);
    p.turn=-0.72f+0.16f*take;p.lean=-0.085f*reach*(1-take)+0.04f*wave;
    p.head_dy=0.65f*look-0.35f*eyes-0.45f*hear;p.head_tilt=-0.05f*look+0.065f*eyes;
    act_focus(&p,-0.68f+0.12f*take,-0.78f+0.35f*look,lerp(-0.1f,0.72f,look),1);
    p.mshape=MO_SMILE;p.smile=0.12f+0.24f*eyes+0.12f*hear;p.mouth=0;p.eyes=EY_DOT;
    p.browL=0.20f*notice+0.16f*hear;p.browR=0.12f*notice+0.08f*hear;
    p.blink=fa_beat(t,10.85f,10.92f,10.95f,11.05f);
    /* Right arm cradles the egg throughout, left supports the suitcase
     * until it touches the ground, then takes page three. */
    p.armR=0.94f;p.elbR=-1.22f;p.pawR=PW_HOLD;
    rig_contact(&p,1,p.x+3.4f,p.y-10.0f,1,-1);
    p.armL=0.32f+0.68f*reach;p.elbL=-0.7f*reach;p.pawL=PW_HOLD;
    p.kneel=0.56f*fa_beat(t,8.57f,8.95f,9.26f,9.55f);
    if(t<T_TAKE){
        float tx=lerp(p.x-6.5f,paper_x+4.0f,reach);
        float ty=lerp(p.y-7.0f+4.0f*lower,paper_y-1.0f,reach);
        rig_contact(&p,0,tx,ty,1,1);
    }else{
        float tx=lerp(paper_x+4.0f,p.x-6.7f,take)-1.0f*wave;
        float ty=lerp(paper_y-1.0f,p.y-11.0f,take)-3.4f*wave;
        rig_contact(&p,0,tx,ty,1,1);
    }
    rig_draw(&k,&p,NULL,t<T_STOP?t*30:0);
    float lx=rig_hand_x[0],ly=rig_hand_y[0],rx=rig_hand_x[1],ry=rig_hand_y[1];
    egg_at(rx-1.8f,ry-1.1f);rig_grip(1,0,0.8f);
    if(lower<1){case_at(lx,lerp(ly+6.9f,GY,lower));rig_grip(0,0,0.65f);}
    else case_at(SX-6.5f,GY);
    if(t<T_TAKE)page(paper_x,paper_y,0,0);
    else{float a=wave*0.22f*sinf((t-T_BACK)*2.8f);/* Rotate the paper about its grasp, not about the page centre. */
        float ca=cosf(a),sa=sinf(a);page(lx-4*ca-sa,ly-4*sa+ca,a,seg(t,T_TAKE,T_TAKE+0.45f));rig_grip(0,0,0.6f);}
}
static void encounter(float t,int close){
    wd_cam(-4,close?-12:-14,close?2.68f:2.15f);
    rig_shadow=PAL_RAMP(RAMP_STONE,2);rig_lod=0;edge(t);rig_lod=1;mascot();visitor(t);
    /* The one note is acknowledged by Sunny's own expression, never a
     * movement of Mascotty. Keep the light gentle and the silhouette fixed. */
}
SHOT(a_meet,{encounter(ta,0);})
SHOT(b_page,{encounter(ta,1);})
void tk_music(void) {
    for (int k = 0; k < 40; k++) babble_line(k * 0.45, 0.4f, 58 + (k * 7) % 14, 0.03f);   /* the walla, close and ordinary */
    tk_note(T_OPEN, 0.06, 80, TKV_NOISE, 0.06f);
    tk_note(T_WAVE, 1.2, 84, TKV_SINE, 0.25f);   /* one music-box note */
}

/* sc20.c - SC20 (1-07) MISS LULLA'S CRAFT TENT - DUSK. Hushed. Eleven
 * drawings, all the same friend: a purple cloud with a little crown, no
 * string. Through the flap: Cloud Nine Vapor, COMING SOON, flickering; the
 * crowd bobs past; Mascotty stands perfectly still. No button. */
#include "fair_acting.h"
#define SHOTS(X) X(a_string, 8.0) X(b_flap, 5.0)
#include "scene_tl.h"
static const float T1 = 3.0f, T_F1 = 10.0f, T_F2 = 10.7f;
static void drawing(float x, float y, int i) {
    wd_rect(x - 7, y, 14, 12, PAL_WHITE, PAL_GRAY_L);
    wd_line(x - 1, y - 1, x + 1, y - 1, 0.6f, PAL_PAINT(PAINT_CARAMEL, 0));   /* the peg */
    uint32_t h = tk_hash(i * 7u);
    float wob = ((int)(h % 5) - 2) * 0.3f; /* signed: all eleven clouds stay on their sheets */
    float spacing=1.65f+0.15f*(i%4);
    for (int k = 0; k < 4; k++) {
        float bump=0.28f*((int)((h>>(2*k))&3)-1);
        wd_blob(x+(k-1.5f)*spacing+wob,y+7+bump,2.2f,1.6f+0.13f*((i+k)%3),
                0,PAL_PAINT(PAINT_GRAPE,(h>>k)&1?1:2),0);
    }
    /* Three crayon points identify the crown even in the moving shot. */
    float cx=x+wob;
    wd_rect(cx-2.1f,y+4.4f,4.2f,1.1f,PAL_UI_GOLD,0);
    for(int j=-1;j<=1;j++)
        wd_tri(cx+j*1.4f-0.7f,y+4.6f,cx+j*1.4f+0.7f,y+4.6f,
               cx+j*1.8f,y+2.2f+0.5f*fabsf((float)j),PAL_UI_GOLD);
    wd_blob(x - 1 + wob, y + 7, 0.4f, 0.4f, 0, INK, 0); wd_blob(x + 1 + wob, y + 7, 0.4f, 0.4f, 0, INK, 0);
}
static void tent(float t) {
    static const uint8_t c[]={PAL_PAINT(PAINT_LAVENDER,1),PAL_PAINT(PAINT_LAVENDER,2),PAL_UI_CREAM};
    tk_vgrad(0,0,TW,TH,c,3);
    for(int k=-12;k<14;k++){
        float x=k*22.0f;wd_quad(x-10,-85,x+8,-85,x+11,4,x-12,4,PAL_PAINT(PAINT_LAVENDER,1),0);
        wd_line(x-8,-80,x-11,4,0.35f,PAL_PAINT(PAINT_LAVENDER,0));
    }
    wd_tri(-104,-56,-112,4,-96,4,PAL_PAINT(PAINT_ROSE,0));
    wd_line(-104,-56,-96,4,0.7f,PAL_PAINT(PAINT_LAVENDER,0));
    wd_line(-104,-24,-99,-25,0.7f,PAL_PAINT(PAINT_HONEY,2));
    wd_line(-102,-24.5f,-103.5f,-21,0.6f,PAL_PAINT(PAINT_HONEY,2));
    wd_rect(-230,4,540,130,PAL_RAMP(RAMP_WOOD,5),0);
    for(int k=-10;k<14;k++)wd_line(k*22.0f,4,k*35.0f,90,0.3f,PAL_RAMP(RAMP_WOOD,3));
    wd_line(-92,-39,185,-39,0.55f,PAL_PAINT(PAINT_CARAMEL,0));
    for(int i=0;i<11;i++)drawing(-60+i*22,-39,i);
    /* The nearest drowsy child comes into the two-shot as Lulla turns back. */
    for(int i=0;i<11;i++){
        float x=-25+i*20.0f;
        wd_blob_ol(x,4,8.5f,3.1f,0,PAL_PAINT(PAINT_MINT,2),PAL_PAINT(PAINT_TEAL,0),WB_SHADE);
        wd_line(x-7,4,x+7,4,0.3f,PAL_PAINT(PAINT_TEAL,1));
        Critter k=cast_pip(x,3,t*30+i*13);k.s=0.42f;k.extras=0;k.blink=1;
        k.fur=i&1?PAL_PAINT(PAINT_HONEY,2):PAL_PAINT(PAINT_BONE,2);
        k.outfit=i&1?PAL_PAINT(PAINT_SKY,2):PAL_PAINT(PAINT_MINT,2);
        k.squash=1-0.012f*sinf(t*1.7f+i);critter_draw(&k);
    }
}
/* Use the cast survey's Lulla identifiers: white sheepkin, honey curls,
 * yellow top and a sky-blue teddy. This replaces the stand-in goat. */
static Skin lulla_skin(void) {
    Skin k=sk_nana();k.s=1.02f;k.fur=PAL_WHITE;k.furd=PAL_PAINT(PAINT_BONE,1);
    k.outfit=PAL_PAINT(PAINT_LEMON,1);k.accent=PAL_PAINT(PAINT_SKY,1);k.iris=PAL_PAINT(PAINT_GRAPE,1);
    k.extras=RX_KNIT;k.headsz=0.02f;k.fat=-0.04f;return k;
}
static void lulla_pose(float f,Pose *p,void *ctx){
    (void)ctx;float t=f/30;
    float show=fa_beat(t,T1-0.23f,T1+0.35f,4.9f,5.55f),wonder=fa_beat(t,5.2f,5.85f,8.0f,8.55f);
    float eye=seg(t,1.6f,2.0f),head=seg(t,1.8f,2.35f);
    float hush=1-seg(t,0.9f,1.65f);
    pose_rest(p,-76,9);p->plant=1;act_idle(p,f,31,0.18f);
    p->turn=0.24f+0.20f*show-0.62f*hush;p->lean=0.025f*show-0.02f*wonder;
    act_focus(p,0.36f+0.26f*head+0.15f*show-0.32f*wonder-0.96f*hush,
              0.25f+0.6f*eye-0.47f*wonder-1.17f*hush,-0.28f-0.25f*show+0.45f*wonder,1);
    p->head_tilt=-0.045f*show+0.10f*wonder;p->head_dy=0.55f*wonder;
    p->eyes=EY_SLEEPY;p->lid=0.12f;p->browL=0.22f+0.34f*wonder;p->browR=0.16f+0.19f*wonder;
    p->mouth=0.55f*lip("a1_07_lulla_01",(int)((t-T1)*30),165);p->mshape=p->mouth>0.05f?MO_OPEN:MO_SMILE;p->smile=0.26f;
    /* One arm never abandons the teddy; the other indicates the drawings. */
    p->armL=0.78f;p->elbL=-0.68f;p->pawL=PW_HOLD;
    rig_contact(p,0,p->x-3.5f,p->y-10.0f,0.9f,1);
    p->armR=0.38f+0.83f*show;p->elbR=-0.42f*show;p->pawR=hush>0.22f?PW_POINT:PW_PALM;
    rig_contact(p,1,p->x+1.3f,p->y-15.7f,hush,-1);
}
static void lulla(float t){
    Skin k=lulla_skin();Pose p;rig_play(&k,lulla_pose,NULL,t*30,&p);
    /* A cap of connected curls at the head's actual rotated anchor. */
    float hx=rig_head_x,hy=rig_head_y,s=k.s,a=p.head_tilt+0.45f*p.lean;
    float ca=cosf(a),sa=sinf(a);
    for(int j=0;j<5;j++){
        float x=(j-2)*2.8f*s,y=(-7.4f+0.36f*fabsf((float)(j-2)))*s;
        wd_blob_ol(hx+x*ca-y*sa,hy+x*sa+y*ca,2.2f*s,2.0f*s,a,PAL_PAINT(PAINT_HONEY,2),PAL_PAINT(PAINT_CARAMEL,1),WB_SHADE);
    }
    float x=rig_hand_x[0]-1.7f,y=rig_hand_y[0]-2.8f;
    uint8_t sky=PAL_PAINT(PAINT_SKY,1);
    wd_blob_ol(x,y+2,2.7f,3.3f,0,sky,INK,WB_SHADE);
    for(int q=-1;q<=1;q+=2){wd_blob_ol(x+q*2,y-4,1.4f,1.4f,0,sky,INK,0);wd_blob_ol(x+q*2.5f,y+4,1.3f,1.4f,0,sky,INK,0);}
    wd_blob_ol(x,y-2.5f,2.7f,2.4f,0,sky,INK,WB_SHADE);
    for(int q=-1;q<=1;q+=2)wd_blob(x+q*0.8f,y-3,0.35f,0.35f,0,INK,0);
    wd_blob(x,y-2,0.55f,0.35f,0,INK,0);rig_grip(0,0,0.7f);
}
static void listener_pose(float f,Pose *p,void *ctx){
    (void)ctx;float t=f/30,eye=seg(t,2.8f,3.13f),head=seg(t,3.0f,3.65f);
    pose_rest(p,-43,10);p->plant=1;act_idle(p,f,72,0.15f);p->turn=-0.46f+0.25f*seg(t,3.15f,3.95f);
    act_focus(p,-0.63f+0.85f*head,-0.84f+1.58f*eye,-0.08f-0.72f*eye,1);
    p->head_tilt=-0.04f+0.13f*head;p->head_dy=-0.35f*head;
    p->eyes=EY_DOT;p->browL=0.25f*eye;p->browR=0.12f*eye;p->mshape=MO_FLAT;p->mouth=0;
    p->armR=0.43f;p->elbR=-0.14f;p->pawR=PW_HOLD;p->armL=0.35f;
}
static void lulla_line(float t){
    fa_caption("They all drew the same friend.",t,T1,2.3f);
    fa_caption("Purple cloud, little crown. I've no idea who he is.",t,T1+2.6f,2.9f);
}
SHOT(a_string,{
    /* Let the speaker and visitor establish the eyeline before following
     * it to the eleven drawings. The moving camera serves the discovery. */
    if(ta<4.15f){
        /* Start with the source of the shh, still looking back at Hattie.
         * When Lulla lowers her finger the camera opens to include Sunny. */
        float widen=seg(ta,0.9f,2.35f);
        wd_cam(lerp(-82,-61,widen),lerp(-14,-11,widen),lerp(4.7f,2.6f,widen));
        tent(ta);rig_shadow=PAL_RAMP(RAMP_WOOD,3);rig_lod=1;lulla(ta);
        Skin u=sk_sunny();u.s=0.87f;rig_play(&u,listener_pose,NULL,ta*30,NULL);fa_case(u.s);
    }else{wd_cam(lerp(-50,150,seg(ta,4.15f,7.9f)),-35,3.0f);tent(ta);}
    lulla_line(ta);
})
SHOT(b_flap,{
    /* Through the canvas, not an establishing view of Hellvile. The real
     * Mascotty rig has an invariant pose and no animation clock. */
    wd_cam(0,-24,1.8f);fair_backdrop(ta*30,-80,80);
    wd_rect(-30,-57,60,17,PAL_PAINT(PAINT_GRAPE,0),INK);
    int lit=!((ta>=T_F1&&ta<T_F1+0.15f)||(ta>=T_F2&&ta<T_F2+0.15f));
    int sy=(int)wd_sy(-55);
    tk_text((TW-tk_text_w("Cloud Nine Vapor",1))/2,sy+2,"Cloud Nine Vapor",lit?PAL_PAINT(PAINT_GRAPE,2):PAL_PAINT(PAINT_GRAPE,0),1);
    tk_text((TW-tk_text_w("COMING SOON",1))/2,sy+14,"COMING SOON",lit?PAL_PAINT(PAINT_LAVENDER,2):PAL_PAINT(PAINT_GRAPE,0),1);
    crowd_bg(ta,-100,100,51);Skin k=sk_mascotty();Pose p;pose_rest(&p,0,6);rig_shadow=PAL_RAMP(RAMP_PEACH,3);rig_draw(&k,&p,NULL,0);
    wd_cam(TW*0.5f,TH*0.5f,1);
    wd_quad(0,0,70,0,40,160,0,160,PAL_PAINT(PAINT_LAVENDER,1),0);
    wd_quad(240,0,170,0,200,160,240,160,PAL_PAINT(PAINT_LAVENDER,1),0);
    lulla_line(ta);
})
void tk_music(void) {
    hahaland_bed(0, 13, 0.035f, 0, 0.9);   /* Lulla waits for quiet before letting the fair back in */
    tk_note(0.95, 0.35, 52, TKV_SINE, 0.03f);
    for (int k = 1; k < 8; k++) tk_note(0.5 + k * 1.4, 0.8, 52 + (k & 1) * 3, TKV_SINE, 0.03f);
    babble_line(T1, 2.0f, 64, 0.14f); babble_line(T1 + 2.6, 2.9f, 62, 0.12f);
    tk_note(T_F1, 0.05, 40, TKV_SQ12, 0.05f); tk_note(T_F2, 0.05, 40, TKV_SQ12, 0.05f);
}

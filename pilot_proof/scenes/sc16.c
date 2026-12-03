/* sc16.c - SC16 (1-03) EXT. GIGGLING FOUNTAIN, PARK GATE - SUNSET. Through
 * the gate under the GIGGLE banner (the balloon still tied over the middle);
 * the fountain giggles, late, at nobody. A soggy page: WELCOME SPEECH, p.1,
 * every sentence run, "Hee. Hee." in the margin. Then it giggles on time.
 * Sunny takes one careful step back. No dialogue. */
#include "tk.h"
#include "wd.h"
#include "sets.h"
#include "cast.h"
#include "arrival.h"
#include "show.h"
#include <math.h>

#define SHOTS(X) X(a_gate, 4.0) X(b_page, 5.5) X(c_ontime, 3.5)
#include "scene_tl.h"
#define INK PAL_PAINT(PAINT_JET, 1)
static float seg(float f, float a, float b) { return wd_seg(f, a, b); }
static float lerp(float a, float b, float u) { return a + (b - a) * u; }
#define T_LATE  4.3f
#define T_FISH  5.6f
#define T_READ  6.8f
#define T_ONTIME 10.2f
#define T_BACK  11.0f

static void gate(float t) {
    static const uint8_t c[] = { PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_RAMP(RAMP_PEACH, 6) };
    tk_vgrad(0, 0, TW, TH, c, 2);
    /* A stageable fair entrance: distant tree line and paving converge
     * under the gate; the foreground remains clear for the walk. */
    for(int i=-4;i<=4;i++){float x=i*31.0f;wd_blob_ol(x,20,24,20,0,PAL_RAMP(RAMP_GRASS,3),PAL_RAMP(RAMP_GRASS,2),WB_SHADE);
        wd_blob(x-5,12,16,16,0,PAL_RAMP(RAMP_GRASS,4),WB_SHADE);}
    wd_rect(-300,40,600,100,PAL_RAMP(RAMP_PEACH,6),0);
    wd_quad(-48,39,48,39,115,93,-115,93,PAL_RAMP(RAMP_PEACH,5),0);
    for(int j=0;j<5;j++)wd_line(-130,40+j*j*2.1f,130,40+j*j*2.1f,0.35f,PAL_RAMP(RAMP_PEACH,3));
    for(int j=-4;j<=4;j++)wd_line(j*12.0f,39,j*27.0f,95,0.3f,PAL_RAMP(RAMP_PEACH,3));
    /* The approach wire from the sign terminates at the striped post. */
    for (int i = 0; i < 7; i++) {
        float x = -175 + i*15, y = -34 - i*1.2f;
        wd_line(x, y, x+15, y-1.2f, 0.45f, PAL_PAINT(PAINT_CHOCOLATE, 1));
        wd_line(x+7, y-0.6f, x+7, y+2, 0.5f, PAL_PAINT(PAINT_CHOCOLATE, 1));
        wd_blob(x+7, y+4, 1.9f, 2.4f, 0, i & 1 ? PAL_PAINT(PAINT_LEMON, 2) : PAL_PAINT(PAINT_ROSE, 2), WB_OUT);
    }
    for (int k = -1; k <= 1; k += 2) { wd_rect(k * 70 - 5, -60, 10, 100, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 1)); for (int i = 0; i < 10; i++) wd_rect(k * 70 - 5, -60 + i * 10, 10, 4, PAL_PAINT(PAINT_ROSE, 2), 0); }
    wd_rect(-66, -66, 132, 18, PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_PAINT(PAINT_MAGENTA, 1));
    wd_text(-31, -62, "GIGGLE", 1.7f, PAL_WHITE, PAL_PAINT(PAINT_MAGENTA, 1));
    /* the cupcake balloon, still tied over the middle, still facing front */
    wd_blob_ol(-2, -58, 10, 8, 0, PAL_PAINT(PAINT_BUBBLEGUM, 2), PAL_PAINT(PAINT_ROSE, 0), WB_SHADE);
    wd_quad(-8, -52, 4, -52, 2, -44, -6, -44, PAL_PAINT(PAINT_CARAMEL, 2), PAL_PAINT(PAINT_CARAMEL, 0));
    wd_blob(-2, -66, 2, 2, 0, PAL_PAINT(PAINT_CHERRY, 1), WB_OUT);
    wd_blob(-5, -57, 0.9f, 0.9f, 0, INK, 0); wd_blob(1, -57, 0.9f, 0.9f, 0, INK, 0);
    (void)t;
}
/* Sunny is the quiet observer, not a front-facing sliding game icon.
 * Reuse the title rig. The suitcase is fixed to the right-hand anchor. */
static void gate_pose(float f,Pose *p,void *ctx) {
    (void)ctx;pose_rest(p,0,48);p->turn=0.62f;
    arrival_walk(p, f, 163);
    float notice=k_ease(f,65,76),head=k_ease(f,70,88),settle=k_ease(f,96,112);
    act_focus(p,0.78f-0.34f*head,0.72f-0.32f*notice,-0.15f-0.76f*notice,1);
    p->head_tilt=-0.07f*head;p->head_dy=-0.4f*notice;p->brow=0.22f*notice;
    p->eyes=EY_DOT;p->mshape=MO_SMILE;p->mouth=0;p->ears=1+0.10f*notice;
    p->blink=k_blinks(f,81);p->lean+=0.035f*(1-settle);
    p->armR=0.43f;p->elbR=-0.14f;p->pawR=PW_HOLD;
}
static void carry_case(float scale) {
    arrival_carry(scale);
    /* Pink ticket caught under the handle at the sign. */
    wd_rect(rig_hand_x[1]-0.2f, rig_hand_y[1]+0.6f, 4.4f, 2.8f,
            PAL_PAINT(PAINT_BUBBLEGUM, 2), PAL_PAINT(PAINT_ROSE, 0));
}
void scene_a_gate(int f, int n) {
    float ta = f/30.0f;
    Pose pose;
    gate_pose((float)f, &pose, NULL);
    wd_cam(-3 + 0.7f*(pose.x+8), -5, 1.17f);
    gate(ta);
    arrival_rolling_one(132+f, 163, 48);
    Skin u=sk_sunny();rig_shadow=PAL_RAMP(RAMP_PEACH,4);rig_play(&u,gate_pose,NULL,(float)f,NULL);carry_case(u.s);
    (void)n;
}
void scene_a_gate_audio(double t0, double dur) {
    static const int M[8] = { 72, 76, 79, 76, 77, 81, 79, 0 };   /* HaHaland Day + walla, filtered by distance */
    for (int i = 0; i < 40; i++) if (M[i % 8]) tk_note(t0 + i * 0.214, 0.15, M[i % 8] - 12, TKV_TRI, 0.05f);
    for (int k = 0; k < 6; k++) tk_slide(t0 + k * 0.5, 0.3, 62 + k, 66 + k, TKV_TRI, 0.02f);
    /* The same half turns pass from dirt onto the hard paving. Fade them
     * under the festival once Sunny's attention moves up to the banner. */
    for (int k = 0; k < 9; k++)
        arrival_tick(t0 + (3 + 9*k)/30.0, (k & 1 ? 0.085f : 0.055f)*(1-k/10.0f));
}
static void fountain_shot(float ta, int giggling, float g0) {
    static const uint8_t c[] = { PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_RAMP(RAMP_PEACH, 6) };
    tk_vgrad(0, 0, TW, TH, c, 2);
    wd_cam(FOUNT_X + 12, FOUNT_Y - 10, 2.15f);
    wd_rect(-300, FOUNT_Y - 30, 600, 200, PAL_RAMP(RAMP_PEACH, 6), 0);
    for (int k = 0; k < 6; k++) wd_line(-300, FOUNT_Y - 26 + k * 10.0f, 300, FOUNT_Y - 26 + k * 10.0f, 0.4f, PAL_RAMP(RAMP_PEACH, 5));
    for (int k = 0; k < 5; k++) wd_blob(FOUNT_X - 80 + k * 40, FOUNT_Y - 40, 20, 14, 0, PAL_RAMP(RAMP_GRASS, 4), WB_SHADE);
    set_fountain(ta * 30, giggling, g0 * 30);
}
/* A readable action: notice the water -> turn head -> lean and reach ->
 * retrieve the page -> read -> hear the second laugh -> step back. The
 * same pose clock and prop anchors continue across the insert cut. */
static void fountain_pose(float f,Pose *p,void *ctx) {
    (void)ctx;float t=f/30.0f;
    float notice=seg(t,4.30f,4.55f),head=seg(t,4.42f,4.9f),approach=seg(t,4.55f,5.26f);
    float reach=seg(t,5.08f,T_FISH),lift=seg(t,T_FISH,T_FISH+0.54f),read=seg(t,6.22f,6.8f);
    float hear=seg(t,T_ONTIME,T_ONTIME+0.20f),turn=seg(t,T_ONTIME+0.12f,T_ONTIME+0.45f);
    float step=seg(t,T_BACK,T_BACK+0.60f);
    pose_rest(p,FOUNT_X+36,FOUNT_Y+14);p->turn=-0.40f-0.22f*approach+0.15f*read;
    if(t<T_BACK)act_walk_to(p,f,4.55f*30,5.26f*30,FOUNT_X+36,FOUNT_X+26,2);
    else act_walk_to(p,f,T_BACK*30,(T_BACK+0.60f)*30,FOUNT_X+26,FOUNT_X+34,2);
    p->lean=-0.11f*reach*(1-lift)+0.10f*turn-0.04f*step;
    p->kneel+=0.38f*reach*(1-lift);p->sq*=1-0.035f*reach*(1-lift);
    p->head_tilt=-0.10f*head+0.15f*read*(1-turn)-0.11f*turn;
    p->head_dy=0.35f*read*(1-turn)-0.8f*hear;
    act_focus(p,-0.38f-0.45f*head+0.24f*read-0.28f*turn,-0.52f-0.35f*notice+0.16f*read,
              0.20f+0.65f*reach*(1-lift)+0.22f*read-0.70f*hear,1);
    p->ears=1-0.16f*reach+0.18f*hear;p->eyes=hear>0.65f&&step<0.5f?EY_WIDE:EY_DOT;
    p->mshape=MO_FLAT;p->mouth=0;p->browL=0.18f*notice+0.38f*hear;p->browR=0.08f*notice+0.25f*hear;
    p->blink=fmaxf(k_blinks(f,81),k_pulse(f,T_ONTIME*30+2,3));
    p->armR=0.43f;p->elbR=-0.14f;p->pawR=PW_HOLD;
    p->armL=0.37f+1.05f*reach;p->elbL=-0.75f*lift;p->pawL=lift>0.05f?PW_HOLD:PW_PALM;
    float hx=p->x-10.0f+3.4f*lift,hy=p->y-8.0f-2.4f*lift+0.9f*turn;
    rig_contact(p,0,hx,hy,reach,-1);
}
static void wet_page(float x,float y,float t) {
    wd_quad(x-3.7f,y-6.0f,x+3.4f,y-6.4f,x+3.2f,y+1.0f,x-3.9f,y+0.6f,PAL_WHITE,PAL_PAINT(PAINT_SKY,0));
    for(int k=0;k<3;k++)wd_line(x-2.7f,y-4.8f+k*1.7f,x+2.5f,y-5.0f+k*1.7f,0.28f,PAL_PAINT(PAINT_SKY,1));
    float d=fmodf(fmaxf(t,0)*11,7);wd_blob(x+3.1f,y+1+d,0.48f,0.75f,0,PAL_PAINT(PAINT_SKY,1),0);
}
static void sunny_fountain(float ta) {
    Skin u=sk_sunny();u.s=0.94f;rig_shadow=PAL_RAMP(RAMP_PEACH,4);
    rig_play(&u,fountain_pose,NULL,ta*30,NULL);carry_case(u.s);
    if(ta>=T_FISH){wet_page(rig_hand_x[0],rig_hand_y[0],ta);rig_grip(0,0,0.65f);}
    else if(ta>=T_FISH-0.64f){float r=seg(ta,T_FISH-0.64f,T_FISH);wet_page(lerp(FOUNT_X+4,rig_hand_x[0],r),lerp(FOUNT_Y-4,rig_hand_y[0],r),ta);}
}
void scene_b_page(int f,int n) {
    float ta=4+f/30.0f;
    /* Let the page insert tell the joke, then return to the silent face. */
    if(ta<T_READ||ta>=8.55f) {
        fountain_shot(ta,ta>=T_LATE&&ta<T_LATE+1,T_LATE);sunny_fountain(ta);
        if(ta>=T_LATE&&ta<T_LATE+1)tk_text_outline((int)wd_sx(FOUNT_X-20),(int)wd_sy(FOUNT_Y-30),"hee hee",PAL_WHITE,PAL_PAINT(PAINT_SKY,0),1);
    } else {
        tk_clear(PAL_PAINT(PAINT_SKY,1));tk_rect(40,6,160,150,PAL_WHITE);tk_frame(40,6,160,150,PAL_PAINT(PAINT_SKY,0));
        tk_text(50,12,"WELCOME SPEECH, p.1",PAL_PAINT(PAINT_NAVY,1),1);
        for(int i=0;i<8;i++){int y=32+i*14;for(int x=52;x<150;x+=3){uint32_t h=tk_hash(x*7u+i);tk_rect(x,y+(int)(h%4),2,3+(int)((h>>3)%5),PAL_PAINT(PAINT_SKY,(h>>6)&1));}tk_text(158,y,"Hee.",PAL_PAINT(PAINT_NAVY,1),1);}
        for(int k=0;k<6;k++)tk_circle(60+k*25,140+(int)(sinf(ta*3+k)*2),1,PAL_PAINT(PAINT_SKY,2));
    }
    (void)n;
}
void scene_b_page_audio(double t0, double dur) {
    /* [R8] the fountain giggles, late, at nobody (library take stand-in) */
    for (int k = 0; k < 2; k++) { tk_slide(t0 + 0.3 + k * 0.25, 0.08, 84, 89, TKV_SQ12, 0.1f); tk_slide(t0 + 0.31 + k * 0.25, 0.08, 72, 77, TKV_TRI, 0.08f); }
    tk_note(t0 + 1.6, 0.2, 60, TKV_NOISE, 0.08f);   /* splash: fished out */
}
void scene_c_ontime(int f,int n) {
    float ta=9.5f+f/30.0f;fountain_shot(ta,ta>=T_ONTIME&&ta<T_ONTIME+0.8f,T_ONTIME);
    sunny_fountain(ta);
    if(ta>=T_ONTIME&&ta<T_ONTIME+0.8f)tk_text_outline((int)wd_sx(FOUNT_X-20),(int)wd_sy(FOUNT_Y-30),"...Hee.",PAL_WHITE,PAL_PAINT(PAINT_SKY,0),1);
    (void)n;
}
void scene_c_ontime_audio(double t0, double dur) {
    tk_slide(t0 + 0.7, 0.12, 82, 78, TKV_SQ12, 0.12f); tk_slide(t0 + 0.71, 0.12, 70, 66, TKV_TRI, 0.1f);   /* on time this time */
    tk_note(t0 + 1.5, 0.05, 45, TKV_NOISE, 0.1f);                                                         /* one careful step back */
}
void tk_music(void) {}

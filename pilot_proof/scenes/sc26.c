/* SC26: the nine-o'clock absence. Slow, intentional eyelines rather
 * than a synchronized crowd freeze. Mascotty stays immobile under the
 * current handoff canon; the answering thumps remain unexplained audio. */
#include "fair_acting.h"
#include "mayor.h"
#define SHOTS(X) X(a_bong, 6.0) X(b_sky, 5.0) X(c_hee, 2.6) X(d_pipe, 0.1334) X(e_lean, 2.0) X(f_thump, 8.27)
#include "scene_tl.h"
static const float T_BONG = 0.3f, T_MUTE = 3.6f, T_CRICK = 6.5f, T_POP = 9.5f, T_HEE = 11.6f, T_PIPE = 13.6f, TH1 = 16.0f;
static const float THW[4] = { 16.0f, 16.5f, 17.0f, 17.87f }, THM[4] = { 18.8f, 19.3f, 19.8f, 20.67f };
static void lamps(float t,int south){
    for(int i=0;i<10;i++){
        float x=-81+i*18.6f,y=-57+1.2f*sinf(i*0.83f);
        wd_line(x-9,y-8,x,y-6,0.32f,PAL_PAINT(PAINT_CHOCOLATE,1));
        wd_line(x,y-6,x+9,y-8,0.32f,PAL_PAINT(PAINT_CHOCOLATE,1));
        wd_line(x,y-6,x,y-1,0.45f,PAL_GRAY_D);
        wd_rect(x-2.6f,y-1,5.2f,5.4f,PAL_PAINT(PAINT_HONEY,1),INK);
        float fl=south?0.62f:0.06f*sinf(t*4+i);float v=south?0.6f+0.15f*sinf(t*20+i):1;
        wd_blob(x+1.1f*fl,y+1.5f,1.1f*v,2.0f*v,fl,PAL_PAINT(PAINT_LEMON,2),0);
    }
}
static void night_stage(float t,int south){
    set_sky_dawn(t*30,0.25f);set_wall(t*30);Banner b={0};set_bandstand(t*30,&b,0);tk_post_darken(10);lamps(t,south);
}
static void hush_crowd(float t){
    rig_lod=0;rig_shadow=PAL_RAMP(RAMP_PEACH,3);
    for(int i=0;i<12;i++){
        float x=-88+(i%6)*29+(i/6)*8,y=17+(i/6)*12,delay=0.035f*(i%6)+0.10f*(i/6);
        if(fabsf(x-10)<11)x-=14;
        if(fabsf(x-34)<12)x+=16;
        float eyes=seg(t,T_BONG+delay,T_BONG+delay+0.18f),head=seg(t,T_BONG+delay+0.10f,T_BONG+delay+0.55f);
        float stop=seg(t,T_BONG+delay,T_BONG+delay+0.25f);
        Skin k=sk_citizen(311u+i*47u);k.s=0.50f;
        Pose p;pose_rest(&p,x,y);p.plant=1;float t0=fminf(t,T_BONG+delay+0.25f);
        p.turn=lerp(x<-25?0.35f:-0.35f,0.13f*(i%2?1:-1),head);
        act_focus(&p,p.turn,lerp(p.turn*1.5f,0.12f*(i%2?1:-1),eyes),-0.15f-0.83f*eyes,1);
        p.head_dy=-1.0f*head;p.head_tilt=0.07f*head*(i%2?1:-1);
        p.lean=0.024f*sinf(t0*7+i)*(1-stop);p.armL=0.32f+0.4f*(1-stop)*(0.5f+0.5f*sinf(t0*7+i));
        p.armR=0.36f+0.36f*(1-stop)*(0.5f+0.5f*cosf(t0*7+i));p.sq=1-0.045f*(1-stop)*sinf(t0*7+i);
        p.browL=0.24f*head;p.browR=0.13f*head;p.eyes=EY_DOT;p.mshape=eyes>0.75f?MO_FLAT:MO_SMILE;p.mouth=0;p.smile=0.25f*(1-head);
        rig_draw(&k,&p,NULL,t0*30);
    }
}
static void bone_stop(float t){
    Bones b;bones_default(&b,-61,-10,0.92f,t*30);
    float last=fminf(t,T_BONG),beat=last/0.428f;
    bones_act_ribs(&b,beat,12.84f,"1354.253");float stop=seg(t,T_BONG,T_BONG+0.12f);
    /* The mallets stop in the last played pose; no automatic return to rest. */b.open=0.85f;b.look=0.2f+0.25f*stop;
    b.skull_tilt=-0.12f*seg(t,T_BONG+0.12f,T_BONG+0.55f);b.skull_dy=-0.7f*stop;b.jaw=0.12f*stop;b.clack=0;
    bones_draw(&b);
}
static void quiet_mayor(float t){
    Mayor m;mayor_default(&m,-25,-10,0.98f,t*30);
    float notice=seg(t,T_BONG+0.07f,T_BONG+0.65f),small=seg(t,T_MUTE,T_HEE),look=seg(t,T_HEE-0.25f,T_HEE+0.15f);
    m.still=0.82f*notice;m.flutter=0.15f*(1-notice);m.fan=0.28f-0.17f*small;
    m.front=0.40f-0.18f*notice;m.armL=0.35f;m.armR=0.40f;m.look_x=0.1f+0.1f*small;m.look_y=-0.97f*notice;
    m.head_dy=-0.65f*notice+0.40f*small;m.head_tilt=-0.07f*notice+0.025f*look;
    m.brow_up=0.15f+0.25f*notice;m.expr=small>0.65f?MX_WORRY:MX_NEUTRAL;m.squash=1-0.025f*small;
    m.mouth=lip("a1_13_mayor_01",(int)((t-T_HEE)*30),30);mayor_draw(&m);
}
static void sunny_watch(float t,float x,float y,int reply){
    rig_lod=1;rig_shadow=PAL_RAMP(RAMP_PEACH,3);
    Skin k=sk_sunny();k.s=0.87f;Pose p;pose_rest(&p,x,y);p.plant=1;
    float notice=seg(t,T_BONG+0.15f,T_BONG+0.64f),wall=reply?seg(t,THW[0]+0.1f,THW[0]+0.65f):0;
    float back=reply?seg(t,THM[0]+0.08f,THM[0]+0.50f):0,body=reply?seg(t,THM[0]+0.44f,THM[0]+1.2f):0;
    p.turn=-0.18f+0.5f*wall-1.03f*body;p.ears=1+0.17f*wall-0.17f*back;
    act_focus(&p,0.1f+0.65f*wall-1.48f*back,0.82f*wall-1.67f*back,-0.8f*notice+0.62f*wall+0.06f*back,1);
    p.browL=0.32f*wall+0.16f*back;p.browR=0.16f*wall+0.2f*back;p.head_tilt=0.10f*back;p.lean=-0.04f*body;
    p.mshape=MO_FLAT;p.mouth=0;p.eyes=EY_DOT;p.armR=0.92f;p.elbR=-1.2f;p.pawR=PW_HOLD;
    rig_contact(&p,1,x+3.4f,y-10,1,-1);rig_draw(&k,&p,NULL,t*30);
    float hx=rig_hand_x[1]-1.6f,hy=rig_hand_y[1]-0.7f;
    wd_blob_ol(hx,hy+1,5.3f,3.5f,0,PAL_PAINT(PAINT_CARAMEL,1),INK,WB_SHADE);
    wd_blob_ol(hx,hy-2.7f,3.0f,4.0f,0,PAL_PAINT(PAINT_BONE,2),INK,WB_SHADE);
    wd_blob(hx-0.6f,hy-4,0.55f,0.55f,0,PAL_PAINT(PAINT_ROSE,2),0);wd_blob_ol(hx,hy-0.3f,4.7f,1.4f,0,PAL_WHITE,PAL_PAINT(PAINT_SKY,0),0);rig_grip(1,0,0.8f);
    wd_rect(x+10,y-6,8,6,PAL_PAINT(PAINT_CARAMEL,1),INK);wd_line(x+12,y-6.8f,x+16,y-6.8f,0.6f,PAL_PAINT(PAINT_CHOCOLATE,1));
}
static void wide(float t,int south){
    wd_cam(-20,-23,1.43f);night_stage(t,south);bone_stop(t);quiet_mayor(t);hush_crowd(t);
    Skin k=sk_mascotty();Pose p;pose_rest(&p,10,15);rig_lod=1;rig_draw(&k,&p,NULL,0);sunny_watch(t,35,19,0);
}
SHOT(a_bong,{wide(ta,0);if(ta>=T_BONG&&ta<T_BONG+0.8f)tk_text_outline(87,12,"BONG",PAL_WHITE,PAL_PAINT(PAINT_NAVY,1),2);})
SHOT(b_sky,{static const uint8_t c[]={PAL_PAINT(PAINT_NAVY,0),PAL_PAINT(PAINT_NAVY,1)};tk_vgrad(0,0,TW,TH,c,2);
    for(int i=0;i<50;i++){uint32_t h=tk_hash(i*29u);tk_px(h%TW,(h>>9)%TH,((h>>4)&3)?PAL_PAINT(PAINT_SKY,2):PAL_WHITE);}
    if(ta>=T_CRICK&&ta<T_CRICK+1)tk_text(10,140,"[a cricket]",PAL_WHITE,1);
    if(ta>=T_POP&&ta<T_POP+0.6f)tk_text(150,140,"[pop]",PAL_WHITE,1);})
SHOT(c_hee,{wd_cam(-25,-38,2.65f);night_stage(ta,0);quiet_mayor(ta);fa_caption("...Hee. Hee.",ta,T_HEE,0.9f);})
SHOT(d_pipe,{
    /* Four frames, a mechanical detail only; no establishing view or inhabitants. */
    tk_clear(PAL_PAINT(PAINT_JET,1));
    tk_rect(0,46,155,69,PAL_PAINT(PAINT_CHARCOAL,1));
    tk_rect(0,47,155,12,PAL_GRAY_D);tk_rect(0,97,155,18,PAL_PAINT(PAINT_JET,2));
    for(int j=0;j<4;j++){int x=10+j*36;tk_rect(x,44,7,73,PAL_GRAY_D);tk_rect(x+1,47,2,67,PAL_GRAY);}
    tk_ellipse(155,80,20,37,PAL_GRAY_D);tk_ellipse(158,80,14,29,PAL_PAINT(PAINT_JET,0));
    tk_ellipse(158,80,9,22,PAL_PAINT(PAINT_GRAPE,0));
    for(int i=0;i<6;i++){float q=(float)i;int x=160+i*9+f*2,y=79-(int)(q*q*0.8f)-f;tk_ellipse(x,y,9+i,4+i/2,PAL_PAINT(PAINT_GRAPE,1+(i&1)));}
    tk_ellipse(160+f*3,76-f,8,4,PAL_PAINT(PAINT_LAVENDER,2));
})
SHOT(e_lean,{wide(ta,1);})
SHOT(f_thump,{
    /* One still figure on our side, Wall at screen right. The sounds
     * answer from near the ground, but no visible limb moves. */
    wd_cam(52,-12,1.75f);night_stage(ta,1);hush_crowd(ta);
    Skin k=sk_mascotty();Pose p;pose_rest(&p,10,15);rig_lod=1;rig_draw(&k,&p,NULL,0);sunny_watch(ta,35,19,1);
    for(int i=0;i<4;i++){if(ta>=THW[i]&&ta<THW[i]+0.30f)tk_text(202,39,"thump",PAL_WHITE,1);if(ta>=THM[i]&&ta<THM[i]+0.30f)tk_text(15,125,"thump",PAL_WHITE,1);}
})
void tk_music(void) {
    hahaland_bed(0, T_MUTE, 0.12f, 0, 0);
    for (int k = 0; k < 9; k++) tk_note(T_BONG + k * 0.36, 0.34, 55, TKV_SINE, 0.3f - k * 0.02f);
    for (int k = 0; k < 6; k++) tk_note(T_CRICK + k * 0.12, 0.04, 100, TKV_SQ12, 0.05f);
    tk_note(T_POP, 0.05, 70, TKV_NOISE, 0.08f);
    line_at("a1_13_mayor_01", T_HEE);
    tk_slide(T_PIPE, 0.2, 40, 34, TKV_NOISE, 0.4f);
    for (int i = 0; i < 4; i++) { tk_note(THW[i], 0.15, 33, TKV_SINE, 0.3f); tk_note(THM[i], 0.15, 36, TKV_SINE, 0.3f); }
    (void)TH1;
}

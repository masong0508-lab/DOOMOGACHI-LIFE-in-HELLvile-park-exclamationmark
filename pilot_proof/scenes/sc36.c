/* sc36.c - SC36 (2-07) BANDSTAND BOARDS - NIGHT. The chalk poem; a real clink
 * beyond the Wall; "...Three. Needs an ending." Pip hears it too; Nana knows
 * the guest who took seconds; her name is in the tin; "...And where's the tin?"
 * (the Mayor, from under the table: his recording). Nana sets off but feels Pip take her hand. Push in. */
#include "act2_common.h"
#include "clergy_acting.h"
#define SHOTS(X) X(main, 40.0)
#include "scene_tl.h"
static const float T_CLINK = 4.6f, T_STOP = 8.2f, V = 10.4f, P1 = 14.0f, N1 = 17.0f, N2 = 20.2f, F1 = 22.4f, N3 = 25.4f, M1 = 28.6f, N5 = 30.2f, T_PUSH = 34.8f;
static const char *POEM1 = "Down by the Wall where the pumps", *POEM2 = "we work all night, and we-";
static void boards(float t){
    /* Chalk accumulates to its actual glyph endpoint. The chalk and
     * connected skeletal fingers travel with the letter being written. */
    tk_clear(PAL_PAINT(PAINT_CHOCOLATE,0));wd_cam(120,80,1);
    for(int i=0;i<10;i++){
        int y=i*18;tk_rect(0,y,TW,17,i&1?PAL_PAINT(PAINT_CARAMEL,0):PAL_PAINT(PAINT_CHOCOLATE,1));
        tk_rect(0,y+17,TW,1,PAL_PAINT(PAINT_CHOCOLATE,0));
        for(int j=0;j<6;j++){uint32_t h=tk_hash(i*29+j*19+9);tk_line((int)(h%240),y+3+(int)((h>>9)%11),(int)(h%240)+7+(int)((h>>15)%19),y+4+(int)((h>>9)%11),PAL_PAINT(PAINT_CARAMEL,0));}
    }
    tk_dither_rect(0,0,TW,TH,PAL_PAINT(PAINT_GRAPE,0),3);
    int n1=(int)(seg(t,.6f,4.4f)*strlen(POEM1)),n2=(int)(seg(t,5.4f,T_STOP)*strlen(POEM2));
    char a[48]={0},b[48]={0};memcpy(a,POEM1,(size_t)n1);memcpy(b,POEM2,(size_t)n2);
    tk_text(15,65,a,PAL_UI_CREAM,1);if(t>=4.0f)tk_text(15,82,"go clink,",PAL_UI_CREAM,1);tk_text(15,99,b,PAL_UI_CREAM,1);
    float live=fa_beat(t,.45f,.6f,4.4f,4.54f)+fa_beat(t,5.15f,5.4f,T_STOP,T_STOP+.4f);
    if(live>.01f){
        int col=t<5.1f?n1:n2;float gx=15+6*col,gy=t<5.1f?73:107;
        float f= t<5.1f?seg(t,.6f,4.4f)*strlen(POEM1):seg(t,5.4f,T_STOP)*strlen(POEM2);
        gx+=2.2f*(f-floorf(f));gy-=2*sinf(f*6.28f);
        float hx=gx+10,hy=gy-5-15*(1-live);
        wd_tube(248,-12,hx+15,hy-19,5,4,INK,PAL_PAINT(PAINT_BONE,0),PAL_PAINT(PAINT_BONE,2),PAL_WHITE);
        wd_tube(hx+15,hy-19,hx,hy,4,3.1f,INK,PAL_PAINT(PAINT_BONE,0),PAL_PAINT(PAINT_BONE,2),PAL_WHITE);
        wd_blob_ol(hx,hy,5.5f,4.3f,-.37f,PAL_PAINT(PAINT_BONE,2),INK,WB_SHADE);
        wd_tube(hx,hy,gx,gy,2.0f,1.5f,INK,PAL_GRAY_L,PAL_UI_CREAM,PAL_WHITE);
        for(int i=0;i<3;i++)wd_blob_ol(hx-2+i*2.4f,hy+1.1f,1.6f,2.3f,-.45f,PAL_PAINT(PAINT_BONE,2),INK,0);
    }
    if(t>=T_CLINK&&t<T_CLINK+1.5f)tk_text_outline(6,10,"[a faint clink, beyond the Wall]",PAL_UI_CREAM,PAL_PAINT(PAINT_GRAPE,0),1);
    if(t>=V)verdict("...Three. Needs an ending.",t-V,34);
}
static void listeners(float t){
    float hear=seg(t,P1-.28f,P1+.12f),think=fa_beat(t,N1-.4f,N1+.3f,N2+.34f,N2+.95f),offend=fa_beat(t,N2+.45f,N2+.76f,N2+1.3f,N2+1.7f);
    float clue=fa_beat(t,N3-.2f,N3+.3f,N3+2.5f,N3+3.0f),point=fa_beat(t,N5-.12f,N5+.23f,N5+1.15f,N5+1.6f);
    float set_off = seg(t,N5+.18f,N5+.76f);
    float touch = seg(t,N5+1.02f,N5+1.7f);
    float turn = set_off*(1-touch);
    /* The bake-table conversation is on the safe side of the boards.
     * Pip appears here with Mr. Flops; no fog is drawn in this cut. */
    ca_stage(t);ca_bone(t,0,.12f,0);ca_tray();ca_candles(t,-5,0);
    cake_table(-32,24,t,0);
    Skin k=sk_pip();k.s=.72f;Pose p;ca_pose(&p,-2,24,.56f,.8f,-.4f);
    if (t < N5) act_walk_to(&p,t,13.55f,14.25f,-9,-2,3);
    else act_walk_to(&p,t,N5+.49f,N5+1.48f,-2,10,4);
    p.turn=.5f+.28f*turn;p.ears=1.04f+.12f*hear-.10f*turn;
    act_focus(&p,.65f+.28f*turn,.78f+.18f*turn,-.4f+.22f*turn,1);
    p.browL=.27f*hear;p.browR=.15f;p.head_tilt=.05f*hear;p.flops_cup=1;p.pawR=PW_HOLD;p.armR=.74f;p.elbR=-.77f;
    float tell=fa_beat(t,P1-.16f,P1+.24f,P1+2.0f,P1+2.4f);p.armL=.48f+.92f*tell;p.elbL=-.55f*tell;p.pawL=PW_POINT;
    if (t >= N5) {
        p.flops_cup=0; p.pawL=PW_HOLD; p.armL=1.18f; p.elbL=-.9f;
        p.pawR=PW_PALM; rig_contact(&p,1,16.2f,14.4f,touch,-1);
        act_focus(&p,.7f,.85f,-.54f*touch,1);
    }
    ca_talk(&p,lip("y",(int)((t-P1)*30),70));rig_draw(&k,&p,NULL,t*30);
    k=sk_nana();k.s=.94f;Pose q;ca_pose(&q,20,22,-.68f,-.80f,.2f);
    if (t >= N5) act_walk_to(&q,t,N5+.12f,N5+.76f,20,23,2);
    float mayor=fa_beat(t,M1-.35f,M1+.1f,M1+1.05f,M1+1.4f);
    q.turn=lerp(-.54f,.66f,turn);act_focus(&q,lerp(-.75f,.88f,turn),lerp(-.9f,.95f,turn),-.08f-.3f*think+.48f*mayor,1);
    q.head_tilt=.10f*think-.11f*offend+.07f*mayor;q.lean=-.025f*think+.055f*offend;
    q.browL=.19f+.21f*think-.35f*offend;q.browR=.12f+.35f*offend;q.scowl=.15f*offend;
    q.armL=.36f+.64f*think;q.elbL=-.45f*think;q.pawL=PW_PALM;
    rig_contact(&q,0,17.0f,3.4f,think*(1-offend),1);q.armR=.42f+.75f*clue+1.15f*point;q.elbR=-.7f*clue-.14f*point;q.pawR=point>.10f?PW_POINT:PW_PALM;
    if (touch>0) {
        q.pawL=PW_PALM; rig_contact(&q,0,16.2f,14.4f,touch,1);
        act_focus(&q,-.65f,-.85f,.62f*touch,1);
        q.head_tilt+=.11f*touch; q.head_dy+=.8f*touch;
    }
    ca_talk(&q,lip("x",(int)((t-N1)*30),80)+lip("x",(int)((t-N2)*30),45)+lip("x",(int)((t-N3)*30),90)+lip("x",(int)((t-N5)*30),40));rig_draw(&k,&q,NULL,t*30);
    k=sk_fuzz();k.s=1.0f;Pose g;ca_pose(&g,43,20,-.58f,-.85f,.1f);
    float hope=fa_beat(t,F1-.25f,F1+.35f,F1+2.4f,F1+3.0f);g.turn=lerp(-.48f,.66f,turn);
    act_focus(&g,lerp(-.66f,.85f,turn),lerp(-.83f,.93f,turn),-.13f*hope,1);g.sq=1+.045f*hope;g.head_tilt=-.08f*hope;g.browL=.20f+.34f*hope;g.browR=.16f+.24f*hope;
    g.armL=.34f+1.03f*hope;g.armR=.43f+.55f*hope;g.elbL=-.46f*hope;g.pawL=PW_PALM;g.pawR=PW_PALM;
    ca_talk(&g,lip("z",(int)((t-F1)*30),85));rig_draw(&k,&g,NULL,t*30);
    /* Mayor peers from the same cake table, then retreats. Both eyes
     * follow the lifting flap rather than being stationary dots. */
    if(mayor>0){float y=22-4.2f*mayor;wd_rect(-56,14,52,2,PAL_PAINT(PAINT_CHOCOLATE,0),0);
        wd_blob_ol(-34,y,7,4.1f,0,PAL_PAINT(PAINT_CARAMEL,1),INK,WB_SHADE);
        wd_blob(-36,y-1.3f,1.3f,1.2f,0,PAL_WHITE,0);wd_blob(-32,y-1.3f,1.3f,1.2f,0,PAL_WHITE,0);
        wd_blob(-35.4f,y-1.1f,.56f,.67f,0,INK,0);wd_blob(-31.4f,y-1.1f,.56f,.67f,0,INK,0);
        wd_quad(-56,12,-4,12,-4,15,-56,15,PAL_WHITE,PAL_PAINT(PAINT_ROSE,1));}
    fa_caption("Something over the Wall keeps going clink. Like in the poem.",t,P1,2.4f);
    fa_caption("I know her. Ate my pie crust first.",t,N1,2.6f);
    fa_caption("Gave it a six. Took seconds.",t,N2,1.6f);
    fa_caption("What did you call her?",t,F1,2.8f);
    fa_caption("Her name's in my tin. In her own writing.",t,N3,3.0f);
    fa_caption("...And where's the tin?",t,M1,1.2f);
    fa_caption("My stall. I'll get it.",t,N5,1.4f);
}
static void bake_tent(float t){
    float u=seg(t,T_PUSH,40);wd_cam(lerp(12,115,u),-22,lerp(.96f,2.08f,u));pa_fair(t,-31);
    fair_tent(120,60,40,PAL_PAINT(PAINT_MINT,1));
    wd_rect(105,-34,30,7,PAL_PAINT(PAINT_HONEY,1),INK);wd_text(108,-32,"BAKE TENT",.42f,PAL_UI_CREAM,INK);
    wd_rect(113,-21,15,18,PAL_PAINT(PAINT_GRAPE,0),INK);wd_line(120,-21,120,-3,.45f,PAL_PAINT(PAINT_MINT,0));
    wd_line(120,-61,85,0,.45f,PAL_PAINT(PAINT_CARAMEL,1));wd_line(120,-61,155,0,.45f,PAL_PAINT(PAINT_CARAMEL,1));
    tk_post_darken(3);fog_bank(t,80,-1,1,23,.78f);
    for(int i=0;i<5;i++){float x=-50+i*26,y=-8-(i%3)*3;if(x>75)continue;
        for(int j=0;j<2;j++){wd_blob(x+j*2.7f,y,.8f,.8f,0,PAL_PAINT(PAINT_CHERRY,1),0);wd_blob(x+j*2.7f-.2f,y-.2f,.33f,.33f,0,PAL_PAINT(PAINT_CHERRY,2),0);}}
}
void scene_main(int f,int n){
    float t=f/30.f;(void)n;
    if(t<13.6f){boards(t);return;}
    if(t>=T_PUSH){bake_tent(t);return;}
    if(t<16.6f)wd_cam(0,3,2.9f);
    else if(t<22.2f)wd_cam(18,5,2.72f);
    else if(t<25.2f)wd_cam(36,2,2.85f);
    else if(t<28.2f)wd_cam(19,5,2.46f);
    else if(t<30.0f)wd_cam(-31,8,3.0f);
    else {
        float close = seg(t,30.25f,31.8f);
        wd_cam(lerp(19,15,close),lerp(4,9,close),lerp(2.15f,3.42f,close));
    }
    listeners(t);
}
void scene_main_audio(double t0, double dur) { (void)t0; (void)dur; }
void tk_music(void) {
    tk_slide(0.6, 3.8, 74, 78, TKV_NOISE, 0.06f); tk_slide(5.4, 2.8, 74, 78, TKV_NOISE, 0.06f);   /* chalk scrape */
    tk_note(T_CLINK, 0.06, 90, TKV_SINE, 0.06f);
    flat2(V, 2.0f); tk_slide(V + 1, 20, 33, 35, TKV_SAW, 0.04f);
    babble_line(P1, 2.4f, 80, 0.16f); babble_line(N1, 2.6f, 64, 0.2f); babble_line(N2, 1.6f, 62, 0.2f);
    babble_line(F1, 2.8f, 52, 0.2f); babble_line(N3, 3.0f, 64, 0.2f);
    line_at("a2_07_mayor_01", M1);
    babble_line(N5, 1.4f, 63, 0.2f);
    riff(T_PUSH, 40, 0.08f, 0, 0);
}

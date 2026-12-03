/* SC25: three pages, one sentence. Preserve the precise cues and the
 * grey-sheet clue; keep the audience still until the joke lands. */
#include "fair_acting.h"
#include "mayor.h"
#define SHOTS(X) X(a_hand, 4.0) X(b_speech, 7.0) X(c_kills, 4.5) X(d_grey, 4.5)
#include "scene_tl.h"
static const float T_TAP = 3.0f, M1 = 4.4f, M2 = 7.6f, M3 = 9.6f, T_LAUGH = 11.3f, T_RIM = 11.9f, T_GREY = 13.0f, T_SET = 15.2f;
static const float MX=-25, MY=-10, MICX=-12, MICY=-31.5f;
static void stage(float ta){
    set_sky_dawn(ta*30,0.25f);set_wall(ta*30);Banner b={0};set_bandstand(ta*30,&b,0);tk_post_darken(12);
    /* Keep the south boards closed. Footlights define the actual stage
     * plane and keep the hands and face bright against the dark set. */
    for(int j=0;j<9;j++){
        float x=-86+j*9.6f;wd_blob_ol(x,-8.8f,1.5f,0.8f,0,PAL_PAINT(PAINT_LEMON,2),PAL_PAINT(PAINT_HONEY,0),0);
    }
    for(int j=0;j<5;j++){float x=-84+j*16;
        wd_blob_ol(x,-61,2.2f,2.7f,0,PAL_PAINT(PAINT_LEMON,1),PAL_PAINT(PAINT_CARAMEL,0),WB_SHADE);}
}
static void mic(void){
    wd_blob_ol(MICX,-9.7f,3.5f,0.9f,0,PAL_GRAY_D,INK,0);
    wd_line(MICX,-10,MICX,MICY+1.0f,0.65f,PAL_GRAY_D);
    wd_line(MICX,-10,MICX,MICY+2,0.25f,PAL_GRAY_L);
    wd_blob_ol(MICX,MICY,1.35f,2.4f,-0.4f,PAL_GRAY,INK,WB_SHADE);
    wd_line(MICX-0.6f,MICY-0.8f,MICX+0.7f,MICY-0.8f,0.3f,PAL_GRAY_D);
}
static float near_x,near_y;
static void pages(float hx,float hy,float t,int n,float flip,int grey){
    /* Held at the bottom corner, each turned leaf hinges about the same
     * hand. The fourth sheet stays visible for exactly 30 frames. */
    wd_rect(hx-4.3f,hy-10.0f,8.6f,11.3f,PAL_PAINT(PAINT_CARAMEL,1),INK);
    for(int j=n-1;j>=0;j--){float off=0.7f*j;
        wd_rect(hx-3.6f+off,hy-9.5f-off,7.2f,10.0f,PAL_UI_CREAM,PAL_PAINT(PAINT_SKY,0));}
    if(grey){
        /* Pale grey sheet, unmistakably distinct from the white speech. */
        wd_rect(hx-1.5f,hy-14.0f,8.0f,4.6f,PAL_GRAY_L,PAL_GRAY_D);
        wd_line(hx-0.7f,hy-12.6f,hx+5.6f,hy-12.6f,0.36f,PAL_GRAY_D);
    }
    if(flip>0.001f){float w=6.9f*cosf(flip*3.141593f),h=9.4f;
        wd_quad(hx,hy,hx+w,hy-0.8f,hx+w,hy-h-1,hx,hy-h,PAL_WHITE,PAL_PAINT(PAINT_SKY,0));}
    wd_rect(hx-2.3f,hy-9.7f,4.6f,1.4f,PAL_GRAY_L,PAL_GRAY_D);
    if(t<T_TAP-0.22f){wd_text(hx-3.0f,hy-8.0f,"20:00",0.30f,PAL_PAINT(PAINT_NAVY,1),0);wd_line(hx-2.5f,hy-5.5f,hx+2.4f,hy-5.5f,0.3f,PAL_GRAY_D);
        wd_line(hx-2.5f,hy-3.7f,hx+2.4f,hy-3.7f,0.3f,PAL_GRAY_D);
        float tick=seg(t,2.28f,2.54f);if(tick>0){wd_line(hx-2.8f,hy-5.4f,hx-1.5f,hy-4.4f,0.55f,PAL_PAINT(PAINT_TEAL,0));wd_line(hx-1.5f,hy-4.4f,hx-1.5f+2.5f*tick,hy-4.4f-3*tick,0.55f,PAL_PAINT(PAINT_TEAL,0));}
    }else{for(int j=0;j<3;j++)wd_line(hx-2.4f,hy-7.1f+j*1.6f,hx+2.3f-0.6f*j,hy-7.1f+j*1.6f,0.26f,PAL_GRAY_D);}
}
static float turn_leaf(float t,int *n){
    int done=0;float turn=0;
    for(int i=0;i<3;i++){float a=M1+1.6f+i*0.27f, u=seg(t,a,a+0.26f);if(u>=1)done++;else if(u>0)turn=u;}
    *n=3-done; if(*n<1)*n=1;return turn;
}
static void mayor_mic(float ta){
    Mayor m;mayor_default(&m,MX,MY,0.98f,ta*30);
    float accept=fa_beat(ta,0.38f,1.15f,1.65f,2.15f),square=fa_beat(ta,1.5f,1.8f,2.38f,2.7f);
    float grand=fa_beat(ta,M1-0.23f,M1+0.28f,M1+1.43f,M1+1.62f),read=fa_beat(ta,5.8f,6.0f,8.5f,8.85f);
    float boast=fa_beat(ta,M3-0.15f,M3+0.28f,T_LAUGH+0.40f,T_RIM+0.75f);
    float grey=fa_beat(ta,T_GREY-0.25f,T_GREY,T_GREY+1.0f,T_GREY+1.35f);
    float tap=fa_beat(ta,T_TAP-0.22f,T_TAP,T_TAP+0.04f,T_TAP+0.12f)+fa_beat(ta,T_TAP+0.15f,T_TAP+0.30f,T_TAP+0.34f,T_TAP+0.47f);
    m.front=0.22f+0.44f*grand+0.30f*boast-0.14f*accept;m.flutter=0.12f+0.12f*grand;
    m.look_x=0.55f*accept-0.6f*read+0.45f*boast;m.look_y=0.15f+0.55f*(read+square)+0.28f*grey;
    m.head_dy=0.85f*read-0.6f*grand+0.4f*grey;m.head_tilt=0.08f*read-0.05f*grand;m.brow_up=0.16f+0.34f*grand;
    m.lean=0.03f*accept+0.025f*read-0.055f*grand;m.fan=0.35f+0.43f*grand+0.30f*boast;
    m.expr=read>0.65f?MX_BLANK:boast>0.5f?MX_HAPPY:grand>0.4f?MX_GRIN:MX_NEUTRAL;
    m.mouth=lip("a1_12_mayor_01",(int)((ta-M1)*30),56)+lip("a1_12_mayor_02",(int)((ta-M2)*30),36)+lip("a1_12_mayor_03",(int)((ta-M3)*30),48);
    m.armL=1.12f;m.armR=0.45f+0.85f*grand+0.65f*boast;
    /* Far wing supports the clipboard. Near wing actually touches the
     * mic and the page; do not make both wings wave symmetrically. */
    float px=MX-3.0f+2.0f*accept,py=MY-14.0f-1.9f*read-1.0f*grey;
    mayor_far_hand(&m,px,py,NULL,NULL);
    float fx,fy;mayor_hand_at(&m,1,&fx,&fy);
    int n;float flip=turn_leaf(ta,&n),leaf=(flip>0&&flip<1)?sinf(flip*3.141593f):0;
    float gesture=fmaxf(square,leaf),gx=lerp(fx,px+2.5f,gesture),gy=lerp(fy,py-6.0f,gesture);
    float offer=fa_beat(ta,0.55f,1.05f,1.56f,1.95f);gx=lerp(gx,MX+12.0f,offer);gy=lerp(gy,MY-12.5f,offer);
    gx=lerp(gx,MICX-1.0f,tap);gy=lerp(gy,MICY+1.2f,tap);
    if(gesture>0||tap>0||offer>0)mayor_near_hand(&m,gx,gy,NULL,NULL);
    mayor_draw(&m);near_x=mayor_hand_x[1];near_y=mayor_hand_y[1];
    pages(mayor_hand_x[0],mayor_hand_y[0],ta,ta<2.10f?1:n,flip,ta>=T_GREY&&ta<T_GREY+1);
    if(ta>=1.45f&&ta<2.10f){
        float merge=seg(ta,1.82f,2.10f),hx=lerp(near_x,mayor_hand_x[0],merge),hy=lerp(near_y,mayor_hand_y[0],merge);
        wd_rect(hx-3.8f,hy-8.7f,6.7f,8.8f,PAL_WHITE,PAL_GRAY_D);
        wd_rect(hx-2.8f,hy-9.3f,6.3f,8.8f,PAL_UI_CREAM,PAL_PAINT(PAINT_SKY,0));
    }
}
static void egg(float x,float y){
    wd_blob_ol(x,y+1,5.3f,3.5f,0,PAL_PAINT(PAINT_CARAMEL,1),INK,WB_SHADE);
    wd_blob_ol(x,y-2.7f,3.0f,4.0f,0,PAL_PAINT(PAINT_BONE,2),INK,WB_SHADE);
    wd_blob(x-0.6f,y-4,0.55f,0.55f,0,PAL_PAINT(PAINT_ROSE,2),0);wd_blob_ol(x,y-0.3f,4.7f,1.4f,0,PAL_WHITE,PAL_PAINT(PAINT_SKY,0),0);
}
static void visitor(float t,float x,float y,int handing){
    Skin k=sk_sunny();k.s=0.85f;Pose p;pose_rest(&p,x,y);p.plant=1;act_idle(&p,t*30,81,0.13f);
    float offer=handing?fa_beat(t,0.4f,1.2f,1.55f,2.1f):0;
    float smile=fa_beat(t,T_LAUGH+0.4f,T_LAUGH+0.8f,T_RIM+0.4f,T_RIM+1.1f);
    p.turn=-0.52f;p.head_tilt=-0.055f*offer;act_focus(&p,-0.65f,-0.85f,-0.55f+0.5f*offer,1);
    p.mshape=MO_SMILE;p.mouth=0;p.smile=0.12f+0.34f*smile;p.eyes=EY_DOT;p.browL=0.15f*offer;
    p.armR=0.86f;p.elbR=-1.1f;p.pawR=PW_HOLD;
    rig_contact(&p,1,x+3.1f,y-9.8f,1,-1);
    p.armL=0.4f+0.75f*offer;p.elbL=-0.65f*offer;p.pawL=PW_HOLD;
    if(handing)rig_contact(&p,0,lerp(x-5,near_x,offer),lerp(y-10,near_y,offer),1,1);
    rig_draw(&k,&p,NULL,t*30);
    egg(rig_hand_x[1]-1.5f,rig_hand_y[1]-0.8f);rig_grip(1,0,0.8f);
    if(handing&&t<1.45f){float hx=rig_hand_x[0],hy=rig_hand_y[0];wd_rect(hx-3.8f,hy-8.7f,6.7f,8.8f,PAL_WHITE,PAL_GRAY_D);wd_rect(hx-2.8f,hy-9.3f,6.3f,8.8f,PAL_UI_CREAM,PAL_PAINT(PAINT_SKY,0));rig_grip(0,0,0.7f);}
    wd_rect(x+10,y-6,8.0f,6.0f,PAL_PAINT(PAINT_CARAMEL,1),INK);wd_line(x+12,y-6.8f,x+16,y-6.8f,0.6f,PAL_PAINT(PAINT_CHOCOLATE,1));
}
static void bones(float ta){
    Bones b;bones_default(&b,-61,-10,0.92f,ta*30);b.look=0.55f;b.open=0.72f;
    b.hitL=0.12f+0.85f*fa_beat(ta,T_RIM-0.23f,T_RIM,T_RIM+0.04f,T_RIM+0.13f);
    b.hitR=0.08f+0.82f*fa_beat(ta,T_RIM+0.02f,T_RIM+0.15f,T_RIM+0.18f,T_RIM+0.31f);
    b.clack=fa_beat(ta,T_RIM+0.3f,T_RIM+0.35f,T_RIM+0.39f,T_RIM+0.49f);
    b.jaw=0.1f+0.72f*b.clack;
    if(ta>=T_SET){float beat=(ta-T_SET)/0.428f;bones_act_ribs(&b,beat,12.84f,"1354.253");bones_act_bob(&b,beat,0.36f);}
    bones_draw(&b);
}
static void audience(float ta){
    for(int j=0;j<12;j++){
        int row=j/6;float x=-80+(j%6)*28+(row?10:0),y=20+12*row;
        if(fabsf(x-9)<10)x+=13;
        float delay=0.065f*(j%6)+0.11f*row, laugh=fa_beat(ta,T_LAUGH+delay,T_LAUGH+delay+0.25f,T_LAUGH+delay+0.72f,T_LAUGH+delay+1.25f);
        float dance=seg(ta,T_SET+delay,T_SET+delay+0.55f),phase=(ta-T_SET)*3.141593f/0.428f+j*0.57f;
        Skin k=sk_citizen(311u+j*47u);k.s=0.48f+0.04f*row;
        Pose p;pose_rest(&p,x,y);p.plant=1;p.turn=x<MX?0.42f:-0.42f;
        act_focus(&p,p.turn*1.5f,p.turn*1.6f,-0.8f,1);p.sq=1-0.08f*laugh-0.035f*dance*(0.5f+0.5f*cosf(phase));
        p.lean=(j&1?1:-1)*(0.065f*laugh+0.035f*dance*sinf(phase));p.head_tilt=-p.lean*0.8f;
        p.armL=0.28f+0.62f*laugh+0.42f*dance*(0.5f+0.5f*sinf(phase));p.armR=0.30f+0.28f*laugh+0.4f*dance*(0.5f-0.5f*sinf(phase));
        p.pawL=PW_MITT;p.pawR=PW_MITT;p.eyes=laugh>0.45f?EY_HAPPY:EY_DOT;p.mshape=laugh>0.2f?MO_OPEN:MO_SMILE;p.mouth=0.55f*laugh;p.smile=0.24f;
        rig_draw(&k,&p,NULL,ta*30+j*17);
    }
}
static void words(float ta){
    if(ta>=M1&&ta<M2){char s[48]="Welcome to HaHaland, where";size_t n=strlen(s);for(int k=0;k<3;k++)if(ta>=M1+1.6f+k*0.27f)s[n++]='.';s[n]=0;fa_caption(s,ta,M1,M2-M1);}
    fa_caption("hee. hee.",ta,M2,1.2f);fa_caption("Short and sweet! It kills every time.",ta,M3,1.7f);
}
SHOT(a_hand,{wd_cam(-22,-31,2.1f);stage(ta);bones(ta);mic();mayor_mic(ta);visitor(ta,-5,-10,1);
    if(ta>=T_TAP&&ta<T_TAP+0.65f)tk_text_outline(151,22,"THUMP THUMP",PAL_WHITE,PAL_PAINT(PAINT_NAVY,1),1);})
SHOT(b_speech,{wd_cam(-24,-37,2.55f);stage(ta);mic();mayor_mic(ta);words(ta);})
SHOT(c_kills,{
    if(ta>=T_GREY-0.18f&&ta<T_GREY+1.15f){wd_cam(-27,-27,3.3f);stage(ta);mic();mayor_mic(ta);}
    else{wd_cam(-24,-20,1.65f);stage(ta);bones(ta);mic();mayor_mic(ta);visitor(ta,11,11,0);audience(ta);words(ta);
    if(ta>=T_RIM&&ta<T_RIM+0.6f)tk_text_outline(17,18,"ba-dum-CLACK",PAL_WHITE,PAL_PAINT(PAINT_CHERRY,0),1);}})
SHOT(d_grey,{wd_cam(-23,-20,1.65f);stage(ta);bones(ta);mic();mayor_mic(ta);visitor(ta,11,11,0);audience(ta);})
void tk_music(void) {
    tk_note(T_TAP, 0.08, 36, TKV_NOISE, 0.3f); tk_note(T_TAP + 0.3, 0.08, 36, TKV_NOISE, 0.3f);
    line_at("a1_12_mayor_01", M1);
    for (int k = 0; k < 3; k++) tk_note(M1 + 1.6 + k * 0.27, 0.06, 78, TKV_NOISE, 0.12f);   /* fwip fwip fwip */
    line_at("a1_12_mayor_02", M2); line_at("a1_12_mayor_03", M3);
    for (int v = 0; v < 8; v++) for (int k = 0; k < 5; k++) tk_slide(T_LAUGH + v * 0.03 + k * 0.14, 0.1, 64 + v * 2, 68 + v * 2, TKV_TRI, 0.04f);
    tk_snare(T_RIM, 0.2f); tk_snare(T_RIM + 0.15, 0.2f); tk_note(T_RIM + 0.35, 0.12, 84, TKV_SQ50, 0.3f);
    hahaland_bed(T_SET, 20, 0.12f, 0, 0);
}

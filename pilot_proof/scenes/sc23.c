/* sc23.c - SC23 (1-10) FUN FAIR, LANTERN STRING - NIGHT (19:40). Pip, the
 * whole Junior Festival Patrol (and Mr. Flops), hangs Sunny's "1" on a
 * lantern: LOST PROPERTY. "When do the fireworks start?" The Mayor sweeps
 * past: "There's a lovely nine o'clock..." FREEZE 13 "...nothing!"
 * Mayor = recordings; Pip = bubbles + babble (no recording yet). */
#include "fair_common.h"
#include "mayor.h"
#include "rig.h"
#define SHOTS(X) X(a_tie, 6.0) X(b_patrol, 10.4) X(c_mayor, 5.0) X(d_card, 1.0) X(e_baby, 5.6)
#include "scene_tl.h"
static const float P1 = 6.3f, P2 = 10.6f, SAL = 11.6f, P5 = 12.2f, P6 = 13.7f, P3 = 15.0f, M1 = 16.8f, FZ = 18.9f, M2 = 19.35f, P4 = 23.0f, FLOP = 26.4f;
/* A real night-fair location rather than an empty gradient. The same
 * fixed lantern, booths and paving are visible in the five camera setups. */
static void night_fair(float ta) {
    static const uint8_t sky[]={PAL_PAINT(PAINT_NAVY,0),PAL_PAINT(PAINT_GRAPE,0),PAL_PAINT(PAINT_LAVENDER,0)};
    tk_vgrad(0,0,TW,TH,sky,3);
    /* Distant closed booths, lit windows, alternating awnings; subdued so
     * white faces and the warm lantern are the focus. */
    for(int k=-3;k<=3;k++){
        float x=k*28.0f+4,roof=-43-(k&1)*4;
        wd_rect(x-13,roof+10,26,24,PAL_PAINT(PAINT_GRAPE,0),PAL_PAINT(PAINT_NAVY,0));
        wd_tri(x-15,roof+11,x+15,roof+11,x,roof,PAL_PAINT(PAINT_TEAL,0));
        wd_rect(x-10,roof+15,20,8,PAL_PAINT(PAINT_CHOCOLATE,1),INK);
        for(int j=0;j<4;j++){wd_rect(x-9+j*5,roof+16,3,5,j&1?PAL_PAINT(PAINT_HONEY,1):PAL_PAINT(PAINT_LEMON,1),0);}
        for(int j=0;j<5;j++)wd_rect(x-13+j*5.2f,roof+12,5.2f,3,j&1?PAL_PAINT(PAINT_LAVENDER,1):PAL_PAINT(PAINT_TEAL,1),0);
        wd_rect(x-13,roof+27,26,3,PAL_PAINT(PAINT_GRAPE,1),INK);
    }
    wd_rect(-220,-11,440,180,PAL_RAMP(RAMP_PEACH,3),0);
    /* Lantern light on the ground, not a per-frame colour shift. */
    wd_blob(-7,6,38,13,0,PAL_RAMP(RAMP_PEACH,4),0);
    wd_blob(-7,7,23,8,0,PAL_RAMP(RAMP_PEACH,5),0);
    for(int row=0;row<7;row++){float yy=-10+row*6.5f+row*row*0.3f;wd_line(-200,yy,200,yy,0.32f,PAL_RAMP(RAMP_PEACH,2));}
    for(int k=-10;k<=10;k++)wd_line(k*8.0f,-10,k*24.0f,65,0.28f,PAL_RAMP(RAMP_PEACH,2));
    /* A fixed string above the characters. Tiny motion comes from the
     * lantern sway, not from changing the whole background. */
    for(int k=-4;k<4;k++){
        float x=k*20.0f,xx=x+10;
        wd_line(x,-44,xx,-42,0.38f,PAL_PAINT(PAINT_CHOCOLATE,1));
        wd_line(xx,-42,x+20,-44,0.38f,PAL_PAINT(PAINT_CHOCOLATE,1));
        float sw=0.28f*sinf(ta*1.5f+k);wd_line(xx,-42,xx+sw,-39,0.32f,PAL_PAINT(PAINT_CHOCOLATE,1));
        wd_blob_ol(xx+sw,-37,2.0f,2.7f,0,PAL_PAINT(PAINT_LEMON,1),PAL_PAINT(PAINT_CARAMEL,0),WB_SHADE);
        wd_blob(xx+sw,-37,0.9f,1.4f,0,PAL_PAINT(PAINT_LEMON,2),0);
    }
}
static void lantern_1(float ta) {
    wd_line(-24,-42,24,-42,0.5f,PAL_PAINT(PAINT_CHOCOLATE,1));
    wd_line(-4,-42,-4,-36,0.5f,PAL_PAINT(PAINT_CHOCOLATE,1));
    wd_blob_ol(-4,-34,4.0f,5.2f,0,PAL_PAINT(PAINT_LEMON,2),PAL_PAINT(PAINT_CARAMEL,0),WB_OUT|WB_SHADE);
    float tied=seg(ta,2.0f,4.0f),y=lerp(-17,-28,tied);
    wd_line(-4,-30,-3,y,0.4f,PAL_PAINT(PAINT_CARAMEL,0));
    wd_rect(-6,y,6,8,PAL_UI_CREAM,INK);wd_text(-4.5f,y+1,"1",0.42f,PAL_PAINT(PAINT_NAVY,1),0);
    if(tied>0.5f){wd_rect(0,y+1,16,6,PAL_UI_CREAM,INK);wd_text(1,y+2,"LOST PROPERTY",0.20f,PAL_PAINT(PAINT_NAVY,1),0);}
}
/* The pilot is not a game menu. A narrow subtitle band keeps both faces
 * and hands unobscured. Preserve the exact dialogue and cue times. */
static void caption(const char *str,float ta,float t0,float secs,float wx,float wy,int side){
    (void)wx;(void)wy;(void)side;if(ta<t0||ta>=t0+secs+0.12f)return;
    char lines[4][96]={{0}};int row=0,len=0;
    while(*str&&row<4){while(*str==' ')str++;const char *end=str;while(*end&&*end!=' ')end++;
        int n=(int)(end-str);if(!n)break;
        if(len&&len+n+1>=95){row++;len=0;if(row>=4)break;}
        char tmp[96];int k=0;if(len){memcpy(tmp,lines[row],(size_t)len);k=len;tmp[k++]=' ';}
        memcpy(tmp+k,str,(size_t)n);tmp[k+n]=0;
        if(len&&tk_text_w(tmp,1)>224){row++;len=0;if(row>=4)break;memcpy(lines[row],str,(size_t)n);lines[row][n]=0;len=n;}
        else{strcpy(lines[row],tmp);len=k+n;}
        str=end;
    }
    int count=row+1;if(count>4)count=4;int top=TH-count*9-4;
    tk_rect(0,top,TW,TH-top,PAL_PAINT(PAINT_NAVY,0));
    for(int i=0;i<count;i++)tk_text((TW-tk_text_w(lines[i],1))/2,top+2+i*9,lines[i],PAL_UI_CREAM,1);
}
/* Title-level acting at conversational speed. Props stay in the same
 * hand; every gesture has an intention, preparation and a return. */
static float beat(float t,float a,float b,float c,float d){return seg(t,a,b)*(1-seg(t,c,d));}
static float pip_mx,pip_my;
typedef struct Listener {float x,y;} Listener;
static void pip_pose(float frame,Pose *p,void *ctx) {
    Listener *c=ctx;float ta=frame/30.0f;
    float tie=beat(ta,0,0.65f,3.65f,4.0f),badge=beat(ta,P2-0.23f,P2+0.13f,P2+0.48f,P2+0.78f);
    float sal=beat(ta,SAL-0.20f,SAL+0.12f,SAL+0.63f,SAL+0.94f);
    float flops=beat(ta,P6-0.18f,P6+0.18f,P6+0.7f,P6+1.05f);
    float ask=beat(ta,P3-0.27f,P3+0.25f,P3+1.10f,P3+1.42f);
    float listen=beat(ta,16.45f,17.15f,20.4f,21.15f);
    float letdown=beat(ta,M2,M2+0.45f,22.7f,23.2f),memory=beat(ta,P4,P4+0.65f,FLOP-0.35f,FLOP+0.6f);
    float eye_m=beat(ta,16.30f,16.68f,20.3f,20.75f), head_m=beat(ta,16.43f,16.98f,20.6f,21.15f);
    float body_m=beat(ta,16.65f,17.4f,20.95f,21.75f);
    pose_rest(p,c->x,c->y);p->plant=1;p->turn=0.42f-0.70f*body_m-0.18f*memory;
    act_idle(p,frame,21,0.22f);p->lean=0.035f*ask-0.055f*letdown;p->head_tilt=-0.09f*ask+0.08f*letdown-0.12f*memory;
    p->head_dy=-0.55f*ask+0.65f*letdown+0.65f*memory;p->look_x=0.82f-1.65f*listen-0.45f*memory;
    float toylook=beat(ta,P6-0.1f,P6+0.18f,P6+0.72f,P6+1.02f)+0.70f*memory;
    act_focus(p,0.62f-1.42f*head_m-0.24f*toylook,0.80f-1.72f*eye_m-0.70f*toylook,
              -0.12f-0.63f*fmaxf(tie,fmaxf(ask,head_m))+0.70f*letdown+0.55f*toylook,1);
    p->browL=0.35f*ask+0.23f*listen-0.15f*letdown;p->browR=0.13f*ask+0.28f*listen;
    p->eyes=EY_DOT;p->lid=0.12f*memory+0.12f*letdown;p->blink=beat(ta,M2+0.14f,M2+0.19f,M2+0.22f,M2+0.30f);
    p->ears=1-0.22f*letdown-0.2f*memory;p->sq=1-0.025f*letdown;p->blush=0.25f;
    p->hips+=0.45f*ask-0.60f*letdown; p->twist-=0.24f*ask;
    p->blink=fmaxf(p->blink,k_blinks(frame,21));
    p->armL=0.94f;p->elbL=-1.12f;p->pawL=PW_HOLD;p->flops_cup=1;
    float cuddling=seg(ta,FLOP-0.2f,FLOP+0.55f)+0.3f*memory;
    rig_contact(p,0,c->x-1.8f,c->y-8.7f-1.5f*flops-0.9f*cuddling,1,1);
    float gesture=fmaxf(fmaxf(tie,badge),fmaxf(sal,ask));
    p->armR=0.4f+0.8f*gesture+0.65f*cuddling;p->elbR=-0.55f*gesture-0.75f*cuddling;
    p->pawR=sal>0.5f?PW_PALM:badge>0.5f?PW_POINT:ask>0.5f?PW_PALM:PW_MITT;
    float tx=c->x+2.6f+2.6f*ask-1.6f*badge-1.5f*cuddling,ty=c->y-9.5f-8.4f*tie-7.8f*sal-0.7f*ask-0.9f*cuddling;
    rig_contact(p,1,tx,ty,fminf(1,gesture+cuddling*0.78f),-1);
    p->mouth=lip("a1_10_pip_01",(int)((ta-P1)*30),120)+lip("a1_10_pip_02",(int)((ta-P2)*30),24)+lip("a1_10_pip_05",(int)((ta-P5)*30),36)
      +lip("a1_10_pip_06",(int)((ta-P6)*30),27)+lip("a1_10_pip_03",(int)((ta-P3)*30),39)+lip("a1_10_pip_04",(int)((ta-P4)*30),90);
    p->mshape=p->mouth>0.03f?MO_OPEN:letdown>0.4f?MO_FLAT:MO_SMILE;p->smile=0.20f*(1-letdown)-0.10f*memory;
}
static void pip_at(float ta,float x,float y){Skin s=sk_pip();s.s=0.78f;Listener c={x,y};rig_play(&s,pip_pose,&c,ta*30,NULL);pip_mx=rig_mouth_x;pip_my=rig_mouth_y;}
static void sunny_pose(float frame,Pose *p,void *ctx){
    Listener *c=ctx;float t=frame/30.0f,listen=beat(t,16.4f,17.1f,20.4f,21.2f),nod=beat(t,26.2f,26.6f,26.9f,27.4f);
    float care=beat(t,P4+0.3f,P4+0.8f,27.3f,28.0f);
    pose_rest(p,c->x,c->y);p->plant=1;p->turn=-0.46f-0.24f*listen;act_idle(p,frame,22,0.26f);
    float glance=beat(t,16.32f,16.68f,20.36f,20.9f), head=beat(t,16.5f,17.05f,20.60f,21.35f);
    act_focus(p,-0.66f-0.21f*head,-0.82f,0.38f-0.82f*glance,1);
    p->head_tilt=-0.06f*care;p->head_dy=1.1f*nod;
    p->eyes=nod>0.62f?EY_HAPPY:EY_DOT;p->mshape=MO_SMILE;p->mouth=0;p->smile=0.35f*care;p->lean=-0.04f*care;
    p->armL=0.40f+0.55f*care;p->elbL=-0.44f*care;p->pawL=PW_PALM;
    rig_contact(p,0,c->x-5.7f,c->y-11.5f,0.70f*care,1);
}
static void sunny_at(float ta,float x){Skin s=sk_sunny();s.s=0.85f;Listener c={x,10};rig_play(&s,sunny_pose,&c,ta*30,NULL);}
SHOT(a_tie, { wd_cam(0, -19, 2.6f); night_fair(ta); lantern_1(ta);
    float hop = seg(ta, 4.4f, 4.8f);
    wd_rect(-12, -8, 14, 10, PAL_PAINT(PAINT_CARAMEL, 1), INK);
    pip_at(ta, -5, lerp(-8, 10, hop) - 4 * sinf(hop * 3.14f)); })
SHOT(b_patrol, { wd_cam(4, -7, 2.65f); night_fair(ta); lantern_1(ta); pip_at(ta, -10, 10); sunny_at(ta, 18);
    caption("Found your number one! Lost stuff goes on a lantern, so the owner can find it.", ta, P1, 4.0f, pip_mx, pip_my, 0);
    caption("Patrol rules.", ta, P2, 0.8f, pip_mx, pip_my, 0);
    caption("I'm the whole patrol.", ta, P5, 1.2f, pip_mx, pip_my, 0);
    caption("And Mr. Flops!", ta, P6, 0.9f, pip_mx, pip_my, 0);
    caption("When do the fireworks start?", ta, P3, 1.3f, pip_mx, pip_my, 0); })
SHOT(c_mayor, { wd_cam(4, -10, 2.1f); night_fair(ta); lantern_1(ta); pip_at(ta, -10, 10); sunny_at(ta, 18);
    float arrive=seg(ta,16.4f,17.25f),depart=seg(ta,M2+1.0f,21.4f);
    float move=(1-arrive)+depart, mx=lerp(-75,-40,arrive)+depart*116;
    Mayor m;mayor_default(&m,mx,12,0.85f,ta<FZ||ta>=FZ+13/30.0f?ta*30:FZ*30);
    m.step=fabsf(sinf(ta*12))*2.0f*move;m.flutter=0.5f*move;
    float declaration=beat(ta,M1-0.15f,M1+0.20f,M2+0.55f,M2+1.0f);
    m.armR=0.85f+0.6f*declaration;m.armL=0.4f+0.4f*declaration;m.front=0.16f;
    m.expr=ta>=M2?MX_SMUG:MX_HAPPY;m.look_x=0.8f;m.look_y=0.30f;m.head_dy=0.55f*beat(ta,M2,M2+0.15f,M2+0.45f,M2+0.8f);
    m.mouth = lip("a1_10_mayor_01", (int)((ta - M1) * 30), 60) + lip("a1_10_mayor_02", (int)((ta - M2) * 30), 30);
    mayor_draw(&m);
    wd_rect(mayor_hand_x[1] - 1, mayor_hand_y[1] - 9, 8, 10, PAL_PAINT(PAINT_CARAMEL, 1), PAL_PAINT(PAINT_CHOCOLATE, 1));
    caption("There's a lovely nine o'clock...", ta, M1, 2.0f, mayor_head_x + 6, mayor_head_y + 2, 0);
    caption("...nothing!", ta, M2, 1.0f, mayor_head_x + 6, mayor_head_y + 2, 0); })
SHOT(d_card, { tk_clear(PAL_PAINT(PAINT_CARAMEL, 1)); tk_rect(40, 10, 160, 150, PAL_UI_CREAM); tk_frame(40, 10, 160, 150, PAL_PAINT(PAINT_CHOCOLATE, 1));
    static const char *L[5] = { "18:00 Welcome!", "19:00 Bake-Off!", "20:00 Bandstand!", "21:00 (we don't do that)", "22:00 Bedtime!" };
    for (int i = 0; i < 5; i++) tk_text(56, 32 + i * 22, L[i], i == 3 ? PAL_PAINT(PAINT_CHERRY, 0) : PAL_PAINT(PAINT_NAVY, 1), 1); })
SHOT(e_baby, { wd_cam(0, -7, 2.85f); night_fair(ta); lantern_1(ta); pip_at(ta, -8, 10); sunny_at(ta, 16);
    caption("I saw fireworks once. But I was a baby, so it doesn't count.", ta, P4, 3.0f, pip_mx, pip_my, 0); })
void tk_music(void) {
    hahaland_bed(0, 28, 0.03f, 0, 0);                                         /* ducked under the PIP motif */
    static const int PM[8] = { 79, 83, 86, 83, 81, 79, 76, 0 };              /* the PIP motif, pizzicato */
    for (int i = 0; i < 100; i++) { double t = i * 0.28; if (t > 28) break; if (t >= FZ && t < M2) continue; if (PM[i % 8]) tk_note(t, 0.06, PM[i % 8], TKV_TRI, 0.1f); }
    tk_note(4.6, 0.05, 50, TKV_NOISE, 0.15f);                                /* Pip hops down */
    babble_line(P1, 4.0f, 80, 0.18f); babble_line(P2, 0.8f, 80, 0.18f); babble_line(P5, 1.2f, 81, 0.18f); babble_line(P6, 0.9f, 82, 0.18f); babble_line(P3, 1.3f, 83, 0.18f); babble_line(P4, 3.0f, 79, 0.16f);
    line_at("a1_10_mayor_01", M1); line_at("a1_10_mayor_02", M2);
    tk_slide(FLOP, 0.3, 70, 64, TKV_SINE, 0.1f);
}

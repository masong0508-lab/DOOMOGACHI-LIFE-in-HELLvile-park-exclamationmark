/* sc34.c - SC34 (2-05) BANDSTAND STEPS - NIGHT. Clergy coming through. Doctor.
 * No pulse... he's a skeleton. Three candles, three tries. A scared thing in
 * a loud coat. The ribs yawn. Fuzz/Bloom: bubbles + babble (no recordings). */
#include "act2_common.h"
#include "clergy_acting.h"
#define SHOTS(X) X(main, 28.0)
#include "scene_tl.h"
static const float F3 = 0.8f, B3 = 3.6f, T_STOP = 8.2f, B1 = 11.4f, B2 = 12.8f, T_C = 15.4f, F1 = 17.4f, F2 = 22.0f, T_YAWN = 26.8f;
/* Hold each composition through the punchline. The original cut boundaries
 * remain; the camera no longer continuously creeps toward the faces. */
static void witnesses(float t){
    for(int i=0;i<3;i++){
        Skin k=pa_citizen(i+3);k.s=.68f;Pose p;
        float x=35+i*28,shift=seg(t,.6f+i*.42f,1.9f+i*.42f);ca_pose(&p,x,30+i*4,-.5f,-.8f,-.10f);
        act_walk_to(&p,t,.6f+i*.42f,2.2f+i*.42f,x,x+14+5*i,3);p.turn=-.35f;p.browL=.25f*shift;
        p.armL=.42f+.4f*shift;p.pawL=PW_PALM;rig_draw(&k,&p,NULL,t*30+i*7);
    }
}
static void group(float t){
    float inspect=fa_beat(t,T_STOP-.75f,T_STOP+.05f,B2+1.45f,B2+2.05f);
    float energy=1-inspect;float yawn=fa_beat(t,T_YAWN-.2f,T_YAWN+.45f,T_YAWN+.75f,27.98f);
    ca_bone(t,inspect,.18f+.58f*energy,yawn);float wx=bones_hand_x[1],wy=bones_hand_y[1];
    Skin fb=sk_bloom();fb.s=.98f;Pose b;
    float bstep=seg(t,5.2f,6.8f);ca_pose(&b,-20,lerp(22,-15,bstep),-.75f,-.85f,-.2f);
    act_walk_to(&b,t,1.5f,6.8f,110,-20,18);
    float wave=fa_beat(t,B3-.18f,B3+.14f,B3+.57f,B3+.95f);
    float release=fa_beat(t,B2-.1f,B2+.32f,B2+1.65f,B2+2.3f);
    float study=fa_beat(t,T_STOP-.6f,T_STOP+.12f,B2+.22f,B2+.85f);
    b.armR+=.98f*wave+.85f*release;b.elbR=-.54f*wave-.68f*release;b.pawR=release>.15f?PW_POINT:PW_PALM;
    b.head_tilt=.07f*study-.09f*release;b.lean=-.055f*study;b.browL=.15f+.26f*release;b.browR=.06f;
    act_focus(&b,-.76f+.25f*release,-.85f+.45f*release,.35f*study-.1f*release,1);
    b.pawL=PW_HOLD;rig_contact(&b,0,wx+.5f,wy+.6f,study,1);
    ca_talk(&b,lip("d",(int)((t-B3)*30),25)+lip("e",(int)((t-B1)*30),25)+lip("f",(int)((t-B2)*30),60));
    rig_draw(&fb,&b,NULL,t*30);
    /* Father Fuzz: broad greeting becomes a careful three-count. He
     * carries each candle to the same support before letting go. */
    Skin ff=sk_fuzz();ff.s=1.04f;Pose p;
    ca_pose(&p,4,lerp(20,-10,seg(t,5.4f,6.6f)),-.56f,-.65f,-.12f);
    act_walk_to(&p,t,0,6.6f,88,4,14);
    float greeting=fa_beat(t,F3-.25f,F3+.28f,F3+1.2f,F3+1.9f);
    p.armL+=.75f*greeting;p.armR+=.5f*greeting;p.pawL=PW_PALM;p.pawR=PW_PALM;
    float count=fa_beat(t,F1-.32f,F1+.25f,F1+3.4f,F1+4.2f),tender=fa_beat(t,F2-.35f,F2+.42f,F2+3.6f,F2+4.35f);
    float nod=0;for(int i=0;i<3;i++)nod+=fa_beat(t,F1+2.45f+i*.45f,F1+2.65f+i*.45f,F1+2.75f+i*.45f,F1+2.90f+i*.45f);
    float kneel=fa_beat(t,T_C-.55f,T_C-.16f,T_C+1.20f,T_C+1.75f);
    p.kneel+=.48f*kneel;p.lean=-.065f*kneel-.04f*tender;p.head_dy=.70f*nod;p.head_tilt=.08f*count-.10f*tender;
    act_focus(&p,-.62f+.28f*count,-.77f+.38f*count,.68f*kneel+.36f*nod-.19f*tender,1);
    p.armL+=.85f*count+.72f*tender;p.armR+=.45f*tender;p.elbL=-.45f*count-.55f*tender;p.elbR=-.47f*tender;
    p.browL=.22f+.25f*tender;p.browR=.15f+.12f*count;p.scowl=-.22f*tender;
    ca_talk(&p,lip("a",(int)((t-F3)*30),50)+lip("b",(int)((t-F1)*30),120)+lip("c",(int)((t-F2)*30),130));
    int carry=-1,hand=0;float grip=0;
    for(int i=0;i<3;i++){
        float hit=T_C+.5f*i;
        if(t>=hit-.36f&&t<hit+.17f){carry=i;hand=i==2;float u=seg(t,hit-.36f,hit),w=1-seg(t,hit+.02f,hit+.17f);grip=w;
            float sx=hand?8:0,sy=-17.5f;
            if(hand)p.pawR=PW_HOLD;else p.pawL=PW_HOLD;
            rig_contact(&p,hand,lerp(sx,-7+7*i,u),lerp(sy,-20.5f,u),w,hand?-1:1);
        }
    }
    rig_draw(&ff,&p,NULL,t*30);
    if(t>=T_C-.48f){ca_tray();ca_candles(t,T_C,-1);}
    if(carry>=0&&t<T_C+carry*.5f){ca_candle(rig_hand_x[hand],rig_hand_y[hand]+2.5f,t,0,-1);rig_grip(hand,0,.78f);}
    else if(carry>=0&&grip>.5f)rig_grip(hand,0,.78f);
}
void scene_main(int f,int n){
    float t=f/30.f;(void)n;
    if(t>=8.6f&&t<11.2f){ca_watch_insert(t,9);return;}
    if(t<3.3f)wd_cam(52,-5,1.45f);
    else if(t<6.6f)wd_cam(31,-8,1.50f);
    else if(t<8.6f)wd_cam(-18,-24,2.2f);
    else if(t<14.8f)wd_cam(-29,-27,2.50f);
    else if(t<17.2f)wd_cam(1,-23,2.7f);
    else if(t<26.6f)wd_cam(-11,-25,2.35f);
    else wd_cam(-40,-38,2.85f);
    ca_stage(t);if(t<6.6f)witnesses(t);group(t);
    fa_caption("Pardon me! Clergy! Coming through!",t,F3,1.8f);
    fa_caption("Doctor. Move.",t,B3,.9f);
    fa_caption("No pulse.",t,B1,.8f);
    fa_caption("Relax. He's a skeleton. He never has one.",t,B2,2.0f);
    fa_caption("Three steps: a beat, holy water, and its real name. Three candles, three tries.",t,F1,4.0f);
    fa_caption("A demon's just a scared thing in a loud coat. You help it take the coat off.",t,F2,4.4f);
    if(t>=T_YAWN&&t<T_YAWN+1.2f)tk_text_outline(12,15,"(a yawn)",PAL_UI_CREAM,PAL_PAINT(PAINT_NAVY,0),1);
}
void scene_main_audio(double t0, double dur) { (void)t0; (void)dur; }
void tk_music(void) {
    riff(0, 28, 0.12f, T_STOP, B2 + 2.2f);
    babble_line(F3, 1.8f, 52, 0.2f); babble_line(B3, 0.9f, 62, 0.18f);
    for (int i = 0; i < 4; i++) tk_note(9.0 + i * 0.5, 0.03, 92, TKV_SINE, 0.15f);
    babble_line(B1, 0.8f, 62, 0.18f); babble_line(B2, 2.0f, 62, 0.18f);
    for (int i = 0; i < 3; i++) { tk_note(T_C + i * 0.5, 0.05, 98, TKV_SINE, 0.2f); tk_note(T_C + i * 0.5, 0.04, 60, TKV_NOISE, 0.1f); }
    static const int H[8] = { 64, 64, 67, 0, 64, 64, 67, 0 }; for (int i = 0; i < 24; i++) if (H[i % 8]) tk_note(16.5 + i * 0.43, 0.4, H[i % 8], TKV_TRI, 0.06f);   /* the FUZZ hymn, small */
    babble_line(F1, 4.0f, 52, 0.2f); babble_line(F2, 4.4f, 50, 0.2f);
    tk_note(T_YAWN, 0.3, 67, TKV_SINE, 0.15f); tk_note(T_YAWN + 0.4, 0.3, 63, TKV_SINE, 0.15f); tk_note(T_YAWN + 0.8, 0.5, 60, TKV_SINE, 0.15f);
}

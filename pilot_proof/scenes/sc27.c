/* sc27.c - SC27 (1-14) BANDSTAND / THE BOARDS - NIGHT. Act One out. Fog over
 * the boards; lanterns go out from the south, faster and faster; red eyes in
 * pairs; "come and PLAY with us" (+ Clinker R8 late, + a child's "...us").
 * The fog stops at Lulla's guy-ropes. Fuzz's 4-frame memory. The tune bends;
 * the fog pours into the ribs: FWOOMP. Everything dark but the glowing ribs.
 * {d}"...Clack." */
#include "fog_acting.h"
#define SHOTS(X) X(a_fog, 7.0) X(b_eyes, 6.0) X(c_tent, 5.0) X(d_fuzz, 0.1334) X(e_fuzz2, 3.5) X(f_inhale, 5.0) X(g_clack, 3.37)
#include "scene_tl.h"
static const float T_FOG = 1.0f, T_EYES = 8.0f, T_VOICE = 10.3f, T_FUZZ = 17.9f, T_BEND = 21.5f, T_FWOOMP = 23.0f, T_OUT = 24.0f, T_CLACK = 27.0f;
static const float PFF[7] = { 2.0f, 2.7f, 3.13f, 3.4f, 3.57f, 3.67f, 3.74f };
static int lanterns_lit(float ta){int n=9;for(int i=0;i<7;i++)if(ta>=PFF[i])n--;return ta>=T_OUT?0:n;}
static Bones bone_pose(float t){
    Bones b;bones_default(&b,-40,-10,1.0f,t*30);
    bones_lod=1;
    if(t<T_FWOOMP){
        /* Every .214 s corresponds to the existing hook's note; the
         * mallets lift and land on the rib rather than orbiting in sine loops. */
        bones_act_ribs(&b,t/.428f,12.84f,"1353465.");
        bones_act_bob(&b,t/.428f,.28f);
        float bend=seg(t,T_BEND,T_BEND+.45f),inhale=seg(t,T_FWOOMP-.50f,T_FWOOMP-.167f);
        b.look=.2f+.65f*bend;b.skull_tilt=.05f+.15f*inhale;b.lean=-.045f*inhale;
        b.rib_gap=.26f*inhale;b.squash=1+.08f*inhale;b.jaw=.13f+.23f*inhale;
    }else{
        float settle=seg(t,T_FWOOMP,T_FWOOMP+.55f),turn=seg(t,T_CLACK-.87f,T_CLACK);
        b.open=1;b.hitL=.08f;b.hitR=.13f;b.rib_gap=.26f*(1-settle);
        b.squash=1+.08f*(1-settle);b.look=.85f*(1-turn);b.skull_tilt=.14f*(1-turn);
        b.skull_dy=-.2f*turn;b.jaw=.12f*fa_beat(t,T_CLACK-.08f,T_CLACK,T_CLACK+.07f,T_CLACK+.24f);
        b.clack=fa_beat(t,T_CLACK-.035f,T_CLACK,T_CLACK+.035f,T_CLACK+.13f);
    }
    return b;
}
static void first_stage(float t,int with_crowd){
    fog_night(t);Bones b=bone_pose(t);bones_draw(&b);
    if(with_crowd)fog_adults(t,0);
    int lit=lanterns_lit(t);tk_post_darken(4+lit/2);fog_lamps(t,lit);
    if(t>=T_FOG)fog_bank(t,lerp(103,3,seg(t,T_FOG,6.6f)),1,-3,24,0.94f);
    for(int i=0;i<7;i++)if(t>=PFF[i]&&t<PFF[i]+.18f){float u=(t-PFF[i])/.18f,x=70-i*18.f;
        wd_blob(x+3*u,-70-5*u,1.5f+u*2,1.2f,0,PAL_PAINT(PAINT_LAVENDER,1),0);}
}
SHOT(a_fog,{
    wd_cam(-7,-20,1.23f);first_stage(ta,1);
})
SHOT(b_eyes,{
    wd_cam(41,-13,2.25f);fog_night(ta);tk_post_darken(3);fog_bank(ta,-17,1,7,44,.88f);
    /* A single pair at a time, then absolute stillness. Eye spacing and
     * size are authored to communicate different depths, never faces. */
    static const float E[4]={0,.27f,.44f,.54f},X[4]={13,40,65,81},Y[4]={-9,-16,-6,-15},S[4]={1.65f,1.25f,1.8f,.9f};
    for(int i=0;i<4;i++)if(ta>=T_EYES+E[i]){
        float pop=seg(ta,T_EYES+E[i],T_EYES+E[i]+.08f),x=X[i],y=Y[i],s=S[i];
        for(int k=-1;k<=1;k+=2){wd_blob(x+k*2.15f*s,y,s,.82f*s*pop,0,PAL_PAINT(PAINT_CHERRY,1),0);wd_blob(x+k*2.15f*s,y-.2f*s,.48f*s,.35f*s*pop,0,PAL_PAINT(PAINT_CHERRY,2),0);}
    }
    fa_caption("come and PLAY with us",ta,T_VOICE,1.5f);
    fa_caption("...us",ta,T_VOICE+1.5f,1.1f);
})
static void fuzz_booth(float t,int after){
    wd_cam(-5,-18,2.15f);static const uint8_t sky[]={PAL_PAINT(PAINT_NAVY,0),PAL_PAINT(PAINT_NAVY,1),PAL_PAINT(PAINT_GRAPE,0)};tk_vgrad(0,0,TW,TH,sky,3);
    wd_rect(-95,7,190,110,PAL_RAMP(RAMP_STONE,4),0);
    for(int i=-8;i<9;i++)wd_line(i*7,7,i*18,88,.4f,PAL_RAMP(RAMP_STONE,2));
    wd_rect(-41,-49,82,10,PAL_PAINT(PAINT_ROSE,1),INK);wd_text(-25,-47,"FREE HUGS",.9f,PAL_UI_CREAM,INK);
    for(int i=0;i<2;i++){float x=i?39:-39;wd_rect(x-1.8f,-41,3.6f,49,PAL_PAINT(PAINT_CARAMEL,1),INK);}
    wd_rect(-34,-40,68,46,PAL_PAINT(PAINT_GRAPE,0),INK);
    wd_dither(-32,-39,64,43,PAL_PAINT(PAINT_NAVY,0),8);
    rig_lod=1;rig_lod_z=0;rig_shadow=PAL_PAINT(PAINT_NAVY,0);rig_hug_layer=0;
    Skin k=sk_fuzz();k.s=1.26f;Pose p;pose_rest(&p,-5,13);p.plant=1;
    float read=seg(t,17.03f,17.5f),head=seg(t,17.18f,17.82f),q=after?seg(t,18.13f,18.58f):0;
    /* Freeze the invitation, then tremble at the actual elbows and
     * wrists. The head and shoulders barely move, and the feet never slide. */
    p.turn=.27f;p.lean=-.06f*head;p.head_tilt=-.07f*head-.035f*q;p.head_dy=.65f*q;
    act_focus(&p,.38f+.41f*head,.23f+.71f*read,-.17f+.25f*q,1);
    p.browL=.35f+.26f*q;p.browR=.18f+.37f*q;p.scowl=-.20f*q;p.eyes=EY_DOT;p.mshape=MO_FLAT;p.mouth=0;
    p.armL=1.13f-.19f*q;p.armR=1.24f-.23f*q;p.elbL=-.50f;p.elbR=-.56f;p.pawL=PW_PALM;p.pawR=PW_PALM;
    float tick=floorf(t*30),a=q*(.19f*sinf(tick*1.9f)+.06f*sinf(tick*.77f)),b=q*.16f*sinf(tick*1.8f+1.2f);
    p.armL+=a;p.elbL-=.50f*a;p.armR+=b;p.elbR-=.52f*b;p.sq=1-.025f*q;
    rig_draw(&k,&p,NULL,0);tk_post_darken(8);
    /* The light in this separate shot belongs to Fuzz's booth. No
     * children, fog or disembodied tremor hands are drawn here. */
    wd_blob_ol(-33,-31,2.8f,3.5f,0,PAL_PAINT(PAINT_HONEY,1),INK,WB_SHADE);
    wd_blob(-33,-31,1.1f,2.3f,0,PAL_PAINT(PAINT_LEMON,2),0);
}
SHOT(c_tent,{
    if(ta>=17.0f){fuzz_booth(ta,0);return;}
    wd_cam(-7,-19,1.83f);
    static const uint8_t sky[]={PAL_PAINT(PAINT_NAVY,0),PAL_PAINT(PAINT_NAVY,1),PAL_PAINT(PAINT_GRAPE,0)};tk_vgrad(0,0,TW,TH,sky,3);
    set_wall(ta*30);wd_rect(-200,0,400,160,PAL_RAMP(RAMP_STONE,4),0);
    fair_tent(-37,63,49,PAL_PAINT(PAINT_LAVENDER,1));
    /* Closed flap and a lantern glowing through the canvas. Both ropes
     * terminate at visible stakes; the fog's leftmost bound is beyond them. */
    wd_tri(-48,-35,-24,-35,-36,-4,PAL_PAINT(PAINT_LAVENDER,0));
    wd_rect(-48,-24,24,24,PAL_PAINT(PAINT_LAVENDER,1),PAL_PAINT(PAINT_GRAPE,0));
    wd_line(-36,-24,-36,0,.4f,PAL_PAINT(PAINT_GRAPE,0));
    for(int i=-3;i<=3;i++){
        float x=-36+i*9;wd_line(-36,-48,x,-29,.36f,PAL_PAINT(PAINT_LAVENDER,0));
        if(i<-1||i>1)wd_line(x,-28,x,0,.34f,PAL_PAINT(PAINT_GRAPE,0));
    }
    wd_rect(-62,-32,50,7,PAL_PAINT(PAINT_HONEY,1),INK);wd_text(-58,-31,"CRAFT TENT",.72f,PAL_UI_CREAM,INK);
    wd_line(-36,-49,6,0,.48f,PAL_PAINT(PAINT_CARAMEL,1));wd_line(-36,-49,-77,0,.48f,PAL_PAINT(PAINT_CARAMEL,1));
    wd_rect(5,-1.5f,2,3,PAL_PAINT(PAINT_CARAMEL,0),INK);wd_rect(-78,-1.5f,2,3,PAL_PAINT(PAINT_CARAMEL,0),INK);
    tk_post_darken(6);wd_blob(-36,-19,5.7f,7.3f,0,PAL_PAINT(PAINT_HONEY,1),0);wd_blob(-36,-19,2.1f,3.0f,0,PAL_PAINT(PAINT_LEMON,2),0);
    float reach=seg(ta,13.35f,15.65f),retreat=seg(ta,15.95f,17.f);
    fog_bank(ta,lerp(67,8,reach)+45*retreat,1,8,26,.91f);
})
SHOT(d_fuzz,{
    /* Four frames of memory, sepia and reduced contrast. Empty tent
     * opening, a cloud-shaped visitor and the crowned silhouette only. */
    tk_clear(PAL_PAINT(PAINT_CARAMEL,1));
    tk_rect(19,21,202,139,PAL_PAINT(PAINT_CARAMEL,2));
    tk_tri(18,20,90,6,90,155,PAL_PAINT(PAINT_CARAMEL,0));tk_tri(222,20,150,6,150,155,PAL_PAINT(PAINT_CARAMEL,0));
    tk_rect(85,34,70,126,PAL_PAINT(PAINT_CARAMEL,0));tk_ellipse(120,98,40,15,PAL_PAINT(PAINT_CARAMEL,0));
    for(int i=0;i<5;i++)tk_ellipse(105+i*8,78+(i&1)*3,14,15,PAL_PAINT(PAINT_BONE,1));
    tk_ellipse(121,94,26,19,PAL_PAINT(PAINT_BONE,1));tk_ellipse(111,83,3,2,PAL_PAINT(PAINT_CARAMEL,0));tk_ellipse(129,83,3,2,PAL_PAINT(PAINT_CARAMEL,0));
    tk_ellipse(146,65,10,8,PAL_PAINT(PAINT_CHOCOLATE,0));
    tk_rect(137,51,18,9,PAL_PAINT(PAINT_CHOCOLATE,0));
    for(int j=0;j<3;j++)tk_tri(137+j*6,52,143+j*6,52,140+j*6,45-(j==1?4:0),PAL_PAINT(PAINT_CHOCOLATE,0));
    tk_dither_rect(0,0,TW,TH,PAL_PAINT(PAINT_CARAMEL,0),2);
})
SHOT(e_fuzz2,{fuzz_booth(ta,1);})
SHOT(f_inhale,{
    /* One shot with a readable two-shot before the darkness. The
     * head and limbs stay attached while the rib spacing expands. */
    wd_cam(-14,-23,1.58f);fog_night(ta);Bones b=bone_pose(ta);bones_draw(&b);
    float fear=seg(ta,22.5f,23.16f),down=fa_beat(ta,23.1f,23.7f,24.1f,24.7f);
    fog_sunny(ta,16,17,fear,down);int lit=lanterns_lit(ta);tk_post_darken(ta>=T_OUT?2:6);fog_lamps(ta,lit);
    if(ta<T_FWOOMP){
        float sw=seg(ta,T_FWOOMP-.50f,T_FWOOMP-.167f);
        fog_bank(ta,lerp(16,45,sw),1,-7,lerp(25,12,sw),.76f);
        fog_stream(ta,sw);
    }else{
        fog_rib_light(&b,1-.55f*seg(ta,T_FWOOMP,T_FWOOMP+.4f));
        if(ta<T_FWOOMP+.10f)tk_post_shake((int)(2*cosf((ta-T_FWOOMP)*70)),(int)(2*sinf((ta-T_FWOOMP)*70)));
    }
})
SHOT(g_clack,{
    wd_cam(-40,-37,2.65f);fog_night(ta);Bones b=bone_pose(ta);bones_draw(&b);tk_post_darken(2);fog_rib_light(&b,.33f+.13f*sinf(ta*3.2f));
    fa_caption("...Clack.",ta,T_CLACK,.83f);
})
void tk_music(void) {
    static const int H[8] = { 72, 76, 79, 76, 77, 81, 79, 0 };
    for (int i = 0; ; i++) { double t = i * 0.214; if (t >= T_FWOOMP) break; int m = H[i % 8]; if (t >= T_BEND && i % 8 == 3) m = 70; if (m) tk_note(t, 0.15, m, TKV_SINE, 0.14f); }   /* alone, bright */
    tk_slide(T_FOG, 8, 36, 38, TKV_SAW, 0.06f);                                   /* the first OMINOUS cue */
    for (int i = 0; i < 7; i++) tk_note(PFF[i], 0.08, 60, TKV_NOISE, 0.12f);
    for (int i = 0; i < 4; i++) tk_note(T_EYES + i * 0.2, 0.04, 96, TKV_SINE, 0.15f);
    babble_line(T_VOICE, 1.5f, 52, 0.1f); babble_line(T_VOICE + 0.27, 1.5f, 48, 0.08f); babble_line(T_VOICE + 1.5, 0.5f, 76, 0.08f);
    tk_slide(T_FWOOMP - 0.5, 0.33, 40, 52, TKV_NOISE, 0.2f);
    tk_note(T_FWOOMP, 0.5, 30, TKV_SAW, 0.4f);
    tk_note(T_CLACK, 0.05, 90, TKV_SQ50, 0.2f);
}

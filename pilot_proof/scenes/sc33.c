/* sc33.c - SC33 (2-04) EXT. FUN FAIR, THE STAMPEDE - NIGHT. Close on Sunny.
 * The towel slips: the egg, this morning's crack. Tock... tock... tocktock.
 * It hatches on the riff's downbeat. MUTE: the chaos goes on in silence.
 * The smallest bubble in the show: "beep." SUPER: ...it's fine. The skull
 * turns: "...Ten." The pet climbs up and fits between Sunny's ears exactly.
 * A brave demon creeps up; the pet just looks at it. Poff. */
#include "panic_acting.h"

#define SHOTS(X) \
    X(a_egg,    6.0) \
    X(b_hatch,  6.0) \
    X(c_ten,    4.0) \
    X(d_hood,   8.0) \
    X(e_look,   7.0) \
    X(f_turn,   4.0)
#include "scene_tl.h"


#define T_SLIP   1.0f
#define T_TOCK   2.0f
#define T_FAST   4.5f
#define T_HATCH  6.4f
#define T_BEEP   (T_HATCH + 21 / 30.0f)
#define T_FINE   (T_HATCH + 29 / 30.0f)
#define T_SKULL  12.2f
#define T_TEN    14.0f
#define T_RIFF   15.0f
#define T_CLIMB  19.0f
#define T_ONHEAD 20.6f
#define T_CREEP  25.0f
#define T_STARE  27.0f
#define T_POFF   30.0f

static void night(void) {
    static const uint8_t cols[] = { PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_GRAPE, 1), PAL_PAINT(PAINT_GRAPE, 2) };
    tk_vgrad(0, 0, TW, TH, cols, 3);
}
static void fair_bg(float ta){pa_fair(ta,-34);pa_hay(30,-32);}
/* the stampede behind Sunny; it leaves a circle of room once the pet is out */
static void stampede(float ta,float room){
    /* The hatching cuts share the same set and running lanes. Keep the
     * near lane clear for the foreground character; the other actors
     * continue moving on the silent beat. */
    pa_crowd(ta+28.7f,.15f,-19,.68f,room);
    for(int i=0;i<6;i++){
        float x=fmodf(ta*31+i*57,330)-165;
        if(fabsf(x)>fmaxf(18,room)+6)puff_demon(x,-5,.65f,ta*30+i*7,1);
    }
    float cx=fmodf(ta*60,340)-170;wd_blob_ol(cx,-20+4*sinf(ta*5),2.4f,2,ta*9,PAL_PAINT(PAINT_BUBBLEGUM,2),INK,0);
}

static float egg_wobble(float ta) {
    if (ta < T_TOCK || ta >= T_HATCH) return 0;
    int per = ta < T_FAST ? 6 : 3;
    int f = (int)((ta - T_TOCK) * 30);
    return (f % per) < 2 ? ((f / per) & 1 ? 1 : -1) : 0;
}
static float cradle_x,cradle_y,pet_x,pet_y;
static void sunny_with(float ta,float x,float y,float scale,int pet_on_head,float hood){
    pa_reset();Skin k=sk_sunny();k.s=scale;Pose p;pose_rest(&p,x,y);p.plant=1;
    float glance=seg(ta,1.25f,2.05f),relief=seg(ta,T_FINE,T_FINE+.62f);
    float startle=fa_beat(ta,3.95f,4.11f,4.31f,4.66f),tilt=fa_beat(ta,T_HATCH-.17f,T_HATCH+.18f,T_BEEP,T_BEEP+.25f);
    float follow=seg(ta,T_CLIMB,T_ONHEAD),turn=seg(ta,31.15f,32.4f);
    p.turn=-.28f+.92f*turn;p.ears=.94f+.16f*startle-.7f*hood;
    p.lean=.075f*startle-.05f*relief;p.head_tilt=.10f*glance-.12f*follow-.1f*turn;
    act_focus(&p,-.3f+.24f*glance+.72f*turn,-.25f+.9f*turn,.78f*glance*(1-follow)-.7f*follow,1);
    p.browL=.22f+.44f*tilt-.22f*relief;p.browR=.20f+.27f*startle-.2f*relief;p.pupil=-.4f*tilt;
    p.eyes=EY_DOT;p.lidlo=.27f*relief;p.lid=.12f*relief;p.blink=fa_beat(ta,T_HATCH-.12f,T_HATCH-.04f,T_HATCH+.06f,T_HATCH+.16f);p.mshape=relief>.5f?MO_SMILE:MO_FLAT;p.mouth=0;p.smile=.55f*relief;
    p.armL=p.armR=.8f;p.elbL=p.elbR=-.7f;p.pawL=p.pawR=PW_HOLD;
    float cx=x-.6f,cy=y-7.7f-1.2f*startle-.7f*tilt;
    rig_contact(&p,0,cx-3.7f,cy,1,1);rig_contact(&p,1,cx+3.7f,cy,1,-1);
    rig_draw(&k,&p,NULL,ta*30);
    cradle_x=(rig_hand_x[0]+rig_hand_x[1])*.5f;cradle_y=(rig_hand_y[0]+rig_hand_y[1])*.5f;
    pet_x=rig_head_x;pet_y=rig_top_y+1.3f;
    (void)pet_on_head;
}

static void shell_bundle(float x,float y,float s){
    wd_blob_ol(x,y+1,4.7f*s,2.5f*s,0,PAL_WHITE,PAL_PAINT(PAINT_SKY,0),WB_SHADE);
    wd_blob_ol(x-1.8f*s,y-.9f,2.2f*s,1.4f*s,-.28f,PAL_PAINT(PAINT_BONE,2),INK,0);
    wd_blob_ol(x+1.8f*s,y-1.0f,2.2f*s,1.4f*s,.28f,PAL_PAINT(PAINT_BONE,2),INK,0);
}
static void pet_at(float ta,float x,float y,float s,float look){
    Pet p;rig_pet_rest(&p,x,y,s,ta*30);p.look_x=look;p.look_y=0;
    float beep=fa_beat(ta,T_BEEP-.04f,T_BEEP+.08f,T_BEEP+.28f,T_BEEP+.44f);
    p.mood=beep>.2f?2:ta>=T_STARE&&ta<T_POFF?3:0;p.mouth=beep;p.horn=seg(ta,T_HATCH+.12f,T_HATCH+.52f);
    p.sq=1+.15f*fa_beat(ta,T_HATCH,T_HATCH+.13f,T_HATCH+.18f,T_HATCH+.42f)-.1f*beep;
    rig_shadow=0;rig_pet_draw(&p);rig_shadow=PAL_PAINT(PAINT_NAVY,0);
}
static void egg_or_pet(float ta,float hx,float hy,float scale,float look){
    /* At no point does a held egg or shell draw from an unconnected
     * hand. The towel settles into the two-palm cradle as the egg opens. */
    float x=hx,y=hy,s=scale;
    if(ta<T_HATCH){float slip=seg(ta,T_SLIP,T_SLIP+.4f),w=egg_wobble(ta)*.08f;
        wd_blob_ol(x,y-3.4f*s,3.65f*s,4.65f*s,w,PAL_PAINT(PAINT_BONE,2),INK,WB_SHADE);
        wd_line(x-.9f*s,y-6*s,x+.5f*s,y-4.8f*s,.28f*s,INK);wd_line(x+.5f*s,y-4.8f*s,x-.7f*s,y-3.8f*s,.28f*s,INK);
        wd_blob_ol(x,y-3.4f*s+3.8f*s*slip,4.5f*s,2.2f*s,0,PAL_WHITE,PAL_PAINT(PAINT_SKY,0),WB_SHADE);
    }else{
        float open=seg(ta,T_HATCH,T_HATCH+.22f);
        shell_bundle(x,y,s);pet_at(ta,x,y-.2f*s,s*.83f*lerp(.58f,1,open),look);
        if(open<1){wd_blob_ol(x-2.3f*s*open,y-4.1f*s-2.1f*s*sinf(open*3.14159f),2.7f*s,1.7f*s,-.85f*open,PAL_PAINT(PAINT_BONE,2),INK,WB_SHADE);}
    }
    rig_grip(0,0,.85f);rig_grip(1,0,.85f);
}

SHOT(a_egg, {
    night(); wd_cam(0,-12.5f,3.0f); fair_bg(ta);
    stampede(ta, 0);
    sunny_with(ta, 0, 4, 0.9f, 0, 0);
    egg_or_pet(ta,cradle_x,cradle_y,.9f,0);
    if (ta >= 4.0f && ta < 4.6f) { puff_demon(lerp(-20, 30, seg(ta, 4.0f, 4.6f)), -26 - 6 * sinf(seg(ta, 4, 4.6f) * 3.14f), 0.9f, ta * 30, 1); }
    if (egg_wobble(ta) != 0) tk_text((int)wd_sx(cradle_x + 4), (int)wd_sy(cradle_y - 10), "tock", PAL_WHITE, 1);
})
SHOT(b_hatch, {
    night(); wd_cam(0,-13,3.15f); fair_bg(ta);
    stampede(ta, ta >= T_FINE ? 30 : 0);
    sunny_with(ta, 0, 4, 0.9f, 0, 0);
    egg_or_pet(ta,cradle_x,cradle_y,.9f,0);
    if (ta >= T_HATCH && ta < T_HATCH + 0.1f) tk_post_flash(PAL_WHITE, 9);     /* reduced luminance, 3 f */
    fa_caption("beep.",ta,T_BEEP,.9f);
    if(ta>=T_FINE)tk_text_outline(12,14,"...it's fine.",PAL_UI_CREAM,PAL_PAINT(PAINT_NAVY,0),1);
})
SHOT(c_ten, {
    /* far off on the bandstand, the skull rotates toward Sunny, stiff, no squash */
    wd_cam(-40,-36,2.6f);fog_night(ta);tk_post_darken(2);
    pa_bones(ta,lerp(-1,1,seg(ta,T_SKULL,T_SKULL+.6f)),.2f+.5f*fa_beat(ta,T_TEN,T_TEN+.13f,T_TEN+.6f,T_TEN+.9f),0);
    if (ta >= T_TEN) verdict("...Ten.", ta - T_TEN, 136);
})
SHOT(d_hood, {
    night(); wd_cam(0,-15,3.15f); fair_bg(ta);
    stampede(ta, 30);
    float hood = seg(ta, 16.6f, 17.4f) * (1 - seg(ta, T_CLIMB - 0.4f, T_CLIMB));
    int onhead = ta >= T_ONHEAD;
    sunny_with(ta, 0, 4, 0.9f, onhead, hood);
    float hx=cradle_x,hy=cradle_y;
    if(ta<T_CLIMB)egg_or_pet(ta,hx,hy,.9f,.6f);
    else{
        shell_bundle(hx,hy,.9f);rig_grip(0,0,.85f);rig_grip(1,0,.85f);
        /* Both hops end at moving body anchors: first the shoulder,
         * then the actual crown. No fixed screen-space head placement. */
        float c1=seg(ta,T_CLIMB,T_CLIMB+.4f),c2=seg(ta,T_CLIMB+.8f,T_ONHEAD);
        float sx=rig_head_x+5,sy=rig_head_y+5;
        float px=lerp(hx,sx,c1),py=lerp(hy,sy,c1)-3*sinf(c1*3.14159f);
        px=lerp(px,pet_x,c2);py=lerp(py,pet_y,c2)-3.2f*sinf(c2*3.14159f);
        pet_at(ta,px,py,.75f,0);
    }
})
SHOT(e_look, {
    night(); wd_cam(4, -18, lerp(2.4f, 2.8f, seg(ta, 24, 31))); fair_bg(ta);
    stampede(ta, 34);
    sunny_with(ta, 0, 4, 0.9f, 1, 0);
    float look = ta >= T_STARE ? -1 : 0;
    shell_bundle(cradle_x,cradle_y,.9f);rig_grip(0,0,.85f);rig_grip(1,0,.85f);pet_at(ta,pet_x,pet_y,.75f,look);
    /* one brave puff creeps up behind; the pet just looks; it backs away like from a bee; poff */
    float dx = ta < T_STARE ? lerp(-60, -16, seg(ta, T_CREEP, T_STARE)) : lerp(-16, 30, seg(ta, T_STARE + 0.6f, T_POFF));
    if (ta >= T_STARE + 0.6f) dx = lerp(-16, -34, seg(ta, T_STARE + 0.6f, T_POFF));
    if (ta < T_POFF) puff_demon(dx, -2, 0.9f, ta < T_STARE ? ta * 30 : 0, 1);
    if (ta >= T_POFF && ta < T_POFF + 0.6f) tk_text_outline((int)wd_sx(-34), (int)wd_sy(-14), "poff", PAL_WHITE, PAL_PAINT(PAINT_HONEY, 0), 1);
    if (ta >= T_POFF) wd_blob(-34, -4, 6, 3, 0, PAL_PAINT(PAINT_HONEY, 2), 0);
})
SHOT(f_turn, {
    float u = seg(ta, 31, 35);
    night(); wd_cam(lerp(4, 20, u), -20, 2.2f); fair_bg(ta);
    stampede(ta, 34);
    /* Fuzz and Bloom have purposeful footfalls toward the next scene. */
    for(int j=0;j<2;j++){Skin k=j?sk_bloom():sk_fuzz();k.s=.65f;Pose p;pose_rest(&p,31+j*13,-6-j*4);p.turn=.78f;act_focus(&p,.9f,1,-.1f,1);p.browL=.25f;p.mshape=MO_FLAT;act_walk_to(&p,ta,31,35,31+j*13,48+j*13,6);rig_draw(&k,&p,NULL,ta*30);}
    sunny_with(ta,0,4,.9f,1,0);shell_bundle(cradle_x,cradle_y,.9f);rig_grip(0,0,.85f);rig_grip(1,0,.85f);pet_at(ta,pet_x,pet_y,.75f,1);
})

static void flat(double t, float secs) { for (int v = 0; v < 2; v++) { double tt = t + v * 8 / 30.0; int n = (int)(secs * 5) + 1; for (int k = 0; k < n; k++) tk_note(tt + k * secs / n, 0.1, v ? 38 : 41, TKV_TRI, 0.16f); } }
void tk_music(void) {
    static const int R[8] = { 76, 75, 72, 75, 76, 79, 75, 72 };
    /* the riff and the stampede; MUTE from the hatch until the riff re-enters */
    for (int i = 0; ; i++) {
        double t = i * 0.2 + ((i & 1) ? 0.05 : 0);
        if (t >= 35) break;
        if (t >= T_HATCH && t < T_RIFF) continue;
        tk_note(t, 0.15, R[i % 8], TKV_SINE, 0.12f);
        if (i % 2 == 0) tk_kick(t, 0.12f);
        if (i % 4 == 2) tk_note(t, 0.05, 60, TKV_NOISE, 0.08f);
    }
    /* tock... tock... tocktocktock */
    for (double t = T_TOCK; t < T_HATCH; t += (t < T_FAST ? 0.2 : 0.1)) tk_note(t, 0.03, 84, TKV_SINE, 0.2f);
    tk_note(4.0, 0.05, 60, TKV_NOISE, 0.15f);                        /* the demon bounces off Sunny's shoulder */
    tk_note(T_HATCH, 0.05, 90, TKV_SINE, 0.2f);                      /* crack */
    line_at("a2_04_pet_01", T_BEEP);                                 /* beep. (raw piezo, library take) */
    static const int F[3] = { 72, 71, 67 };                           /* the ITS_FINE sting */
    for (int k = 0; k < 3; k++) tk_note(T_FINE + k * 0.25, 0.3, F[k], TKV_SINE, 0.16f);
    flat(T_TEN, 0.6f);
    tk_slide(T_CLIMB, 0.2, 80, 84, TKV_SINE, 0.08f); tk_slide(T_CLIMB + 0.8, 0.2, 82, 86, TKV_SINE, 0.08f);   /* two plush hops */
    tk_slide(T_STARE + 0.6, 1.5, 70, 64, TKV_TRI, 0.06f);
    tk_note(T_POFF, 0.12, 48, TKV_NOISE, 0.2f);                      /* poff */
}

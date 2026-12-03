/* sc32.c - SC32 (2-03) EXT. FUN FAIR - NIGHT. FWOOMP. Panic. The Mayor stays
 * calm, under the table. Puff Demons pour from the ribs. The teacups run
 * backwards; a demon goes in, confetti comes out (TRUTH 4: what really
 * happened; ONE CHANGE: the cup stays red). The not-scary house. The gust:
 * the boards fly, the MINGLE crate, the LOST PROPERTY lantern lifts.
 * FIREWORKS! / NOT NOW, PIP. / After you! ... and Sunny, the still point.
 * Standards: the truth insert has no child in it; Pip's shot has no gore. */
#include "panic_acting.h"

#define SHOTS(X) \
    X(a_fwoomp,  5.0) \
    X(b_demons,  5.0) \
    X(c_cups,    6.0) \
    X(d_house,   3.0) \
    X(e_gust,    4.0) \
    X(f_pip,     2.0) \
    X(g_notnow,  5.0)
#include "scene_tl.h"


#define T_FUDGE  1.0f
#define T_CALM   2.0f
#define T_DIVE   3.9f
#define T_BEING  4.75f
#define T_SINGLE 8.0f
#define T_LEAVE  9.0f
#define T_NOTCUPS 10.4f
#define T_INCUP  11.6f
#define T_CONF   12.4f
#define T_TRUTH  13.2f
#define T_PLIP   13.4f
#define T_WEATHER 17.4f
#define T_GUST   19.0f
#define T_FIRE   23.5f
#define T_NOTNOW 25.6f
#define T_AFTER  27.0f
#define T_YOU    27.8f

static void night(float ta) {
    static const uint8_t cols[] = { PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_GRAPE, 1), PAL_PAINT(PAINT_GRAPE, 2) };
    tk_vgrad(0, 0, TW, TH, cols, 3);
    for (int i = 0; i < 20; i++) { uint32_t h = tk_hash(i * 19u + 2u); tk_px(h % TW, (h >> 9) % 60, PAL_PAINT(PAINT_SKY, 2)); }
}
static void fairground(float ta){pa_fair(ta,-26);for(int k=0;k<4;k++)pa_hay(-150+k*90,-24);}
static void bandstand_bg(float ta,int boards_off){
    pa_reset();fog_night(ta);tk_post_darken(2);
    if(boards_off){wd_rect(4,-73,66,63,PAL_PAINT(PAINT_NAVY,0),0);wd_rect(20,-30,34,20,PAL_PAINT(PAINT_CARAMEL,1),INK);wd_text(23,-27,"MINGLE",.8f,PAL_PAINT(PAINT_CHOCOLATE,1),0);wd_text(22,-21,"DO NOT OPEN",.45f,PAL_PAINT(PAINT_CHOCOLATE,1),0);wd_tri(36,-17,38,-17,37,-13,INK);}
}

static void possessed(float ta){pa_bones(ta,.32f*sinf(ta*.4f),.8f,1-seg(ta,0,.4f));}

static void demons(float ta,float t0,int n,float x0,float y0){
    /* One exit point in the actual ribcage; each puff has a launch arc,
     * grows into its own silhouette, and settles near the ground. */
    for(int i=0;i<n;i++){
        float age=ta-t0-i*.12f;if(age<0)continue;
        uint32_t h=tk_hash(i*53u+3u);float dir=i&1?1.f:-1.f,v=18+(h%17),x=x0+dir*v*age;
        float u=seg(age,0,.9f),y=lerp(y0,22+(h>>8)%9,u)-8*sinf(u*3.14159f);
        float scale=lerp(.24f,.78f,seg(age,0,.36f));puff_demon(x,y,scale,ta*30+i*5,dir>0?1:-1);
    }
}

static void mayor_table(float ta){
    pa_reset();float hide=seg(ta,T_DIVE-.62f,T_DIVE+.23f),anticip=fa_beat(ta,T_DIVE-.86f,T_DIVE-.65f,T_DIVE-.43f,T_DIVE-.17f);
    Mayor m;mayor_default(&m,48+8*hide,6,.9f,ta*30);m.flip=-1;m.front=.3f;
    m.fan=.6f-.5f*hide;m.flutter=0;m.still=.85f;m.expr=hide>.25f?MX_WORRY:MX_HAPPY;
    m.armL=.9f+1.1f*fa_beat(ta,T_CALM-.3f,T_CALM+.15f,T_DIVE-.5f,T_DIVE-.2f);m.armR=.75f+.5f*anticip;
    m.mouth=lip("a2_03_mayor_01",(int)((ta-T_CALM)*30),70);m.squash=1-.25f*anticip-.26f*hide;
    m.body_dy=11*hide;m.lean=.18f*hide;m.head_tilt=.12f*hide;m.look_y=.65f*hide;
    if(hide<.98f)mayor_draw(&m);
    /* Table is a real occluding layer during the dive. No detached hands
     * remain in the air when the Mayor disappears under it. */
    wd_rect(16,-1,3,17,PAL_PAINT(PAINT_CARAMEL,0),INK);wd_rect(62,-1,3,17,PAL_PAINT(PAINT_CARAMEL,0),INK);
    cake_table(40,10,ta,1);
    if(hide>.66f){float quiver=.15f*sinf(ta*22);for(int k=0;k<5;k++)wd_blob(63+k*.9f,7-k*1.4f+quiver,1.7f,3,.27f*k,PAL_PAINT(PAINT_CARAMEL,1),WB_OUT);}
}

static void say_world(const char *txt,float ta,float t0,float secs,float wx,float wy,int side){fa_caption(txt,ta,t0,secs+.35f);(void)wx;(void)wy;(void)side;}

static void panic(float ta,float x0,float x1,float turn){
    float clock=pa_pause_clock(ta,25.3f,26.6f);pa_crowd(clock,turn,ta>=25?-12:13,.85f,ta>=25?22:0);(void)x0;(void)x1;
}

SHOT(a_fwoomp, {
    wd_cam(8,-17,1.45f);
    bandstand_bg(ta, 0);
    possessed(ta);
    mayor_table(ta);
    panic(ta, -90, 110, 0);
    if (ta < 0.4f) tk_post_shake(3, 2);
    if (ta < 0.6f) tk_text_outline(60, 20, "FWOOMP", PAL_WHITE, PAL_PAINT(PAINT_GRAPE, 0), 3);
    say_world("Fudge! FUDGE!", ta, T_FUDGE, 1.0f, -40, 10, 0);
    say_world("Everybody stay calm! I'll be under here.", ta, T_CALM, 2.45f, 52, -30, -1);
})
SHOT(b_demons, {
    wd_cam(-12,-12,1.34f);
    bandstand_bg(ta, 0);
    possessed(ta);
    mayor_table(ta);
    demons(ta, 5.3f, 14, -40, -31);
    panic(ta, -110, 90, 0);
    /* a citizen trips flat and waves the others on, nobly */
    if(ta>=8.15f){Skin k=sk_steamy();k.s=.68f;Pose p;pose_rest(&p,-60,31);float fall=seg(ta,8.15f,8.63f),wave=fa_beat(ta,8.73f,8.96f,9.68f,10);p.plant=1;p.turn=.75f;p.kneel=.84f*fall;p.sq=1-.37f*fall;p.lean=.33f*fall;p.armR=.35f+1.8f*wave;p.elbR=-.6f;p.pawR=PW_PALM;p.browL=.6f;p.mshape=MO_O;p.mouth=.35f*wave;act_focus(&p,.7f,.9f,0,1);rig_draw(&k,&p,NULL,ta*30);}
    say_world("Being calm!", ta, T_BEING, 1.4f, 58, 0, -1);
    say_world("Single file, please!", ta, T_SINGLE, 1.0f, 10, 16, 0);
    say_world("Leave me! Save the cupcakes!", ta, T_LEAVE, 1.1f, -60, 22, 1);
    if (ta >= 5.3f && ta < 7) tk_text_outline(40, 30, "squeak!", PAL_WHITE, PAL_PAINT(PAINT_GRAPE, 0), 1);
})
static void teacups(float ta, int red) {
    float rot = -ta * 2.2f;   /* turning backwards */
    wd_blob_ol(0, 6, 60, 10, 0, PAL_PAINT(PAINT_LAVENDER, 1), INK, WB_SHADE);
    wd_rect(-2, -40, 4, 40, PAL_PAINT(PAINT_BONE, 2), INK);
    wd_blob_ol(0, -42, 24, 6, 0, PAL_PAINT(PAINT_ROSE, 2), INK, WB_SHADE);
    int order[4]={0,1,2,3};for(int i=1;i<4;i++){int k=order[i],j=i;while(j>0&&sinf(rot+order[j-1]*1.5708f)>sinf(rot+k*1.5708f)){order[j]=order[j-1];j--;}order[j]=k;}
    for (int q = 0; q < 4; q++) { int k=order[q];
        float a = rot + k * 1.5708f, x = cosf(a) * 38, depth = sinf(a);
        float y = 2 + depth * 5, s = 1 + depth * 0.15f;
        uint8_t c = k == 0 ? (red?PAL_PAINT(PAINT_CHERRY,1):PAL_PAINT(PAINT_MINT, 2)) : k == 1 ? PAL_PAINT(PAINT_LEMON, 2) : k == 2 ? PAL_PAINT(PAINT_SKY, 2) : PAL_PAINT(PAINT_BUBBLEGUM, 2);
        wd_blob_ol(x+10*s,y-3*s,3.4f*s,3.1f*s,0,c,INK,WB_SHADE);wd_blob(x+10*s,y-3*s,1.9f*s,1.6f*s,0,PAL_PAINT(PAINT_NAVY,1),0);wd_blob_ol(x,y+2*s,11*s,2.3f*s,0,PAL_PAINT(PAINT_BONE,1),INK,0);
        wd_quad(x - 9 * s, y - 8 * s, x + 9 * s, y - 8 * s, x + 7 * s, y + 2 * s, x - 7 * s, y + 2 * s, c, INK);
        wd_blob_ol(x, y - 8 * s, 9 * s, 2.4f * s, 0, (red && k == 0) ? PAL_PAINT(PAINT_CHERRY, 0) : PAL_PAINT(PAINT_NAVY, 0), INK, 0);
    }
}
SHOT(c_cups, {
    night(ta); wd_cam(0, -18, 2.0f); fairground(ta);
    int red = ta >= T_TRUTH + 4 / 30.0f;
    int truth = ta >= T_TRUTH && ta < T_TRUTH + 4 / 30.0f;
    teacups(ta, red);
    float cx = cosf(-ta * 2.2f) * 38, cy = 2 + sinf(-ta * 2.2f) * 5 - 8;
    if (ta < T_INCUP) puff_demon(lerp(-60, cx, seg(ta, 10, T_INCUP)), lerp(-10, cy - 8, seg(ta, 10, T_INCUP)) - 10 * sinf(seg(ta, 10, T_INCUP) * 3.14f), 1.0f, ta * 30, 1);
    if (ta >= T_INCUP && ta < T_CONF) puff_demon(cx, cy + seg(ta, T_INCUP, T_CONF) * 4, 1.0f * (1 - seg(ta, T_INCUP, T_CONF)), ta * 90, 1);
    if (ta >= T_CONF && !truth) tk_confetti((int)wd_sx(cx), (int)wd_sy(cy - 4), (int)((ta - T_CONF) * 30), 9);
    if (ta >= T_CONF && ta < T_CONF + 0.8f && !truth) tk_heart((int)wd_sx(cx) - 3, (int)wd_sy(cy - 10) - (int)((ta - T_CONF) * 30), 1, PAL_PAINT(PAINT_ROSE, 2));
    if (truth) {   /* TRUTH 4: the cup as a blender: a red spiral of fur, meat and teeth, one eyeball riding it */
        for (int k = 0; k < 18; k++) { float a = k * 0.7f + ta * 20, r = 3 + k * 0.6f; wd_blob(cx + cosf(a) * r, cy - k * 1.2f, 1.6f, 1.2f, 0, k % 3 ? PAL_PAINT(PAINT_CHERRY, 0) : PAL_PAINT(PAINT_GRAPE, 1), 0); }
        wd_blob_ol(cx + 6, cy - 12, 1.6f, 1.6f, 0, PAL_WHITE, INK, 0); wd_blob(cx + 6.4f, cy - 12, 0.7f, 0.7f, 0, PAL_PAINT(PAINT_CHERRY, 1), 0);
        for (int k = 0; k < 4; k++) wd_tri(cx - 4 + k * 3, cy - 18, cx - 3 + k * 3, cy - 18, cx - 3.5f + k * 3, cy - 16, PAL_WHITE);
    }
    if (ta >= T_PLIP && ta < T_PLIP + 0.5f) tk_text_outline((int)wd_sx(cx) + 10, (int)wd_sy(cy) - 14, "plip", PAL_WHITE, PAL_PAINT(PAINT_CHERRY, 0), 1);
    if (ta >= 14.2f) {   /* the nearest demon peers over the rim, and gulps */
        float px = 30;
        puff_demon(px, -14 + 2 * sinf(ta * 3), 0.9f, 0, -1);
        if (ta >= 14.9f && ta < 15.4f) tk_text_outline((int)wd_sx(px) - 6, (int)wd_sy(-30), "gulp", PAL_WHITE, PAL_PAINT(PAINT_GRAPE, 0), 1);
    }
    say_world("Not the teacups!", ta, T_NOTCUPS, 1.2f, -70, -10, 1);
})
SHOT(d_house, {
    night(ta); wd_cam(0,-34,1.75f); fairground(ta);
    wd_rect(-40, -60, 80, 60, PAL_PAINT(PAINT_LAVENDER, 1), INK);
    wd_tri(-46, -60, 46, -60, 0, -86, PAL_PAINT(PAINT_GRAPE, 1));
    wd_rect(-8, -22, 16, 22, PAL_PAINT(PAINT_GRAPE, 0), INK);
    wd_rect(-39,-23,44,21,PAL_WHITE,INK);
    tk_text((int)wd_sx(-37), (int)wd_sy(-20), "NOTHING", PAL_PAINT(PAINT_CHERRY, 0), 1);
    tk_text((int)wd_sx(-37), (int)wd_sy(-20) + 9, "INSIDE!", PAL_PAINT(PAINT_CHERRY, 0), 1);
    tk_text((int)wd_sx(-37), (int)wd_sy(-20) + 18, "(we checked)", PAL_PAINT(PAINT_NAVY, 1), 1);
    for (int k = 0; k < 4; k++) {   /* every cardboard ghost turns to face the Wall, in a ripple */
        float wx = -30 + k * 18, turn = seg(ta, 16.4f + k * 0.15f, 16.6f + k * 0.15f);
        wd_rect(wx - 6, -52, 12, 14, PAL_PAINT(PAINT_LEMON, 2), INK);
        float w = lerp(4, 1.2f, turn);
        wd_blob(wx + turn * 2, -45, w, 4, 0, PAL_WHITE, WB_OUT);
        if (turn < 0.5f) { wd_blob(wx - 1.2f, -46, 0.6f, 0.8f, 0, INK, 0); wd_blob(wx + 1.2f, -46, 0.6f, 0.8f, 0, INK, 0); }
    }
    if (ta >= 16.4f && ta < 17.1f) tk_text_outline(150, 20, "fwip-fwip", PAL_WHITE, PAL_PAINT(PAINT_GRAPE, 0), 1);
    say_world("Is this the weather?!", ta, T_WEATHER, 1.0f, 30, -10, 1);
})
SHOT(e_gust, {
    if(ta<21.3f)wd_cam(31,-36,1.7f);else wd_cam(-42,-78,1.65f);
    float g = seg(ta, T_GUST, T_GUST + 0.8f);
    bandstand_bg(ta, g >= 1);
    possessed(ta);
    if (g < 1) for (int k = 0; k < 3; k++) {   /* the boards cartwheel off into the dark */
        float u = seg(ta, T_GUST + k * 0.2f, T_GUST + 0.8f + k * 0.2f);
        if (u > 0 && u < 1) { float x = 36 + u * 120, y = -50 + k * 15 - u * 40; float a = u * 9; wd_quad(x + cosf(a) * -30, y + sinf(a) * -3, x + cosf(a) * 30, y + sinf(a) * 3, x + cosf(a) * 30 - sinf(a) * 3, y + sinf(a) * 3 + cosf(a) * 3, x - cosf(a) * 30 - sinf(a) * 3, y - sinf(a) * 3 + cosf(a) * 3, PAL_PAINT(PAINT_CARAMEL, 1), INK); }
    }
    if (ta >= T_GUST && ta < T_GUST + 1.2f) tk_text_outline(120, 14, "CLATTER", PAL_WHITE, PAL_PAINT(PAINT_CHOCOLATE, 1), 2);
    for (int k = 0; k < 8; k++) { float x = fmodf(ta * 120 + k * 40, 240) - 20; tk_line((int)x, 30 + k * 12, (int)x + 18, 28 + k * 12, PAL_PAINT(PAINT_SILVER, 2)); }   /* fog gust */
    /* the LOST PROPERTY lantern lifts free, Sunny's "1" hanging from it */
    float lu = seg(ta, T_GUST + 0.6f, 23.0f);
    float lx = lerp(-60, -40, lu), ly = lerp(-62, -100, lu);
    wd_blob_ol(lx, ly, 3, 3.6f, 0, PAL_PAINT(PAINT_BONE, 2), PAL_PAINT(PAINT_CARAMEL, 0), 0);
    wd_line(lx,ly+3.3f,lx+1,ly+5,.35f,PAL_GRAY_L);wd_rect(lx-2,ly+5,6,7,PAL_UI_CREAM,INK);wd_text(lx-.9f,ly+6,"1",.6f,PAL_PAINT(PAINT_NAVY,1),0);
})
SHOT(f_pip, {
    night(ta); wd_cam(0,-11,3.0f); fairground(ta);
    /* Child's separate clean-air cut. Pip rises from behind the bale;
     * one paw points while the other keeps Mr. Flops supported. */
    pa_reset();float up=seg(ta,23,23.32f),call=fa_beat(ta,T_FIRE-.18f,T_FIRE+.11f,24.48f,24.86f);
    Skin k=sk_pip();k.s=.80f;Pose p;pose_rest(&p,0,2);p.plant=1;p.kneel=1-up;p.turn=.4f;
    act_focus(&p,.36f+.45f*call,.85f,-.75f,1);p.ears=.84f+.2f*up;p.armR=.42f+2.25f*call;p.elbR=-.35f;p.pawR=PW_POINT;p.armL=.8f;p.elbL=-.6f;p.pawL=PW_HOLD;rig_contact(&p,0,-3,-6,1,1);p.browL=.38f*call;p.mshape=MO_O;p.mouth=.75f*call;p.head_tilt=-.09f*call;
    rig_draw(&k,&p,NULL,ta*30);pa_hay(0,7);fa_caption("FIREWORKS!",ta,T_FIRE,1.35f);
})
SHOT(g_notnow, {
    float cu = seg(ta, 28.4f, 30.0f);
    wd_cam(lerp(-15,0,cu),lerp(7,8,cu),lerp(1.6f,2.55f,cu));
    night(ta); fairground(ta);
    float stop=fa_beat(ta,25.3f,25.53f,26.35f,26.6f);
    panic(ta, -110, 110, stop);
    /* two citizens at a gap between two hay bales: bow, bow */
    for(int j=0;j<2;j++){
        Skin k=pa_citizen(j+3);k.s=.68f;float dir=j?-1:1,cue=j?T_YOU:T_AFTER;
        float bow=fa_beat(ta,cue-.18f,cue+.25f,cue+.65f,cue+1.02f);Pose p;pose_rest(&p,-43+j*18,34);p.plant=1;p.turn=.85f*dir;act_focus(&p,.93f*dir,dir,.16f*bow,1);
        p.lean=.18f*dir*bow;p.kneel=.25f*bow;p.armL=j?.45f:1.7f*bow;p.armR=j?1.7f*bow:.45f;p.elbL=-.45f;p.elbR=-.45f;p.pawL=p.pawR=PW_PALM;p.mshape=MO_SAY;p.mouth=.48f*bow;rig_draw(&k,&p,NULL,ta*30);
    }
    fog_sunny(ta,0,30,.8f,.7f*seg(ta,28.4f,30));
    /* the LOST PROPERTY lantern drifts off toward the Wall; nobody notices */
    wd_blob_ol(lerp(40, 90, seg(ta, 25, 30)), lerp(-60, -80, seg(ta, 25, 30)), 2.4f, 3, 0, PAL_PAINT(PAINT_BONE, 2), PAL_PAINT(PAINT_CARAMEL, 0), 0);
    if (ta >= T_NOTNOW && ta < T_NOTNOW + 1.1f) tk_caption(20, "NOT NOW, PIP.", PAL_WHITE, PAL_PAINT(PAINT_NAVY, 1), 2);
    say_world("After you!", ta, T_AFTER, 0.7f, -48, 18, -1);
    say_world("No, after YOU!", ta, T_YOU, 0.8f, -32, 18, 1);
})

static void babble(double t, float secs, float pitch, float vol) {
    int n = (int)(secs * 7.5f); if (n < 1) n = 1;
    for (int k = 0; k < n; k++) {
        uint32_t h = tk_hash((uint32_t)k * 31u + (uint32_t)(secs * 100) + (uint32_t)pitch);
        tk_note(t + k * secs / n, 0.07, (int)pitch + (int)(h % 5) - 2, TKV_TRI, vol);
        tk_note(t + k * secs / n, 0.05, (int)pitch + 12 + (int)(h % 5) - 2, TKV_SQ12, vol * 0.25f);
    }
}
static void walla(double t, float secs, float vol) { for (int v = 0; v < 4; v++) babble(t + v * 0.05, secs, 60 + v * 4, vol); }
void tk_music(void) {
    tk_note(0, 0.5, 30, TKV_SAW, 0.4f); tk_slide(0, 0.6, 50, 30, TKV_NOISE, 0.3f);    /* FWOOMP */
    /* the riff at swing tempo, under everything (out for the truth insert) */
    static const int R[8] = { 76, 75, 72, 75, 76, 79, 75, 72 };
    for (int i = 0; ; i++) {
        double t = 0.2 + i * 0.2 + ((i & 1) ? 0.05 : 0);
        if (t >= 30) break;
        if (t >= T_TRUTH && t < T_TRUTH + 0.9) continue;
        tk_note(t, 0.15, R[i % 8], TKV_SINE, 0.14f);
        if (i % 2 == 0) tk_kick(t, 0.14f);
        if (i % 4 == 2) tk_snare(t, 0.12f);
    }
    walla(T_FUDGE, 1.0f, 0.1f);
    line_at("a2_03_mayor_01", T_CALM);
    line_at("a2_03_mayor_02", T_BEING);
    for (int k = 0; k < 10; k++) tk_slide(5.3 + k * 0.12, 0.06, 90, 96, TKV_SQ12, 0.05f);   /* demon squeaks */
    walla(T_SINGLE, 1.0f, 0.08f); walla(T_LEAVE, 1.1f, 0.08f); walla(T_NOTCUPS, 1.2f, 0.09f);
    tk_slide(10.0, 4, 70, 60, TKV_SAW, 0.04f);                       /* teacups whirring in reverse */
    tk_sfx(T_CONF, SFX_SPARKLE, 0.3f);
    tk_slide(T_TRUTH, 4 / 30.0, 40, 70, TKV_NOISE, 0.4f);           /* the wet shred */
    tk_note(T_PLIP, 0.05, 88, TKV_SINE, 0.25f);
    tk_slide(14.95, 0.2, 55, 48, TKV_TRI, 0.2f);                     /* gulp */
    for (int k = 0; k < 3; k++) tk_note(16.4 + k * 0.15, 0.04, 80, TKV_NOISE, 0.12f);   /* fwip */
    walla(T_WEATHER, 1.0f, 0.09f);
    tk_slide(T_GUST, 1.0, 50, 70, TKV_NOISE, 0.3f);
    for (int k = 0; k < 3; k++) tk_note(T_GUST + k * 0.22, 0.08, 45, TKV_NOISE, 0.3f);  /* clatter */
    babble(T_FIRE, 0.8f, 79, 0.25f);                                  /* FIREWORKS! (Pip) */
    for (int v = 0; v < 6; v++) babble(T_NOTNOW + v * 0.01, 1.0f, 55 + v * 3, 0.07f);   /* NOT NOW, PIP (unison) */
    babble(T_AFTER, 0.7f, 64, 0.16f); babble(T_YOU, 0.8f, 68, 0.16f);
}

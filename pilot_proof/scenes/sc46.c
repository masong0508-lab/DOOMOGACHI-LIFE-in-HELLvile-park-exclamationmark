/* sc46.c - SC46 (3-07) EXT. BANDSTAND - NIGHT. Act Three out: TRY 3.
 * Rhythm (the pet's beep, the hymn, the claps), water, the name... "Cl-".
 * FREEZE. "Father." "Nobody on this side says those names." Every adult
 * stops. The last flame gutters to a blue bead. {d}"We'll wait."
 * Everything is keyed to one absolute clock (seconds), so the freeze is one
 * frame for everyone. Mayor lines use his recordings; the others have none
 * yet and are bubbles with babble (assemble with NO_TTS for them). */
#include "tk.h"
#include "wd.h"
#include "sets.h"
#include "mayor.h"
#include "cast.h"
#include "show.h"
#include "clergy_acting.h"
#include <math.h>
#include <string.h>

#define SHOTS(X) \
    X(a_top,      5.0) \
    X(b_rhythm,   4.5) \
    X(c_water,    6.0) \
    X(d_kneel,    2.5) \
    X(d_sheet,    4.5) \
    X(d_cl,       2.0) \
    X(e_father,   7.0) \
    X(f_still,    7.5) \
    X(g_wait,     6.0)
#include "scene_tl.h"



/* key times (s) from the script's layout */
#define BEAT    (60.0 / 140.0)
#define T_HYMN  2.6
#define T_FREEZE 24.5
#define T_FATHER 25.4
#define T_NAMES  26.4
#define T_RIPPLE 29.9
#define T_BEAD   33.5
#define T_WALL   34.4
#define T_WAIT   40.0

typedef struct { const char *id, *text; double at; float secs; int rec; } Line;
static const Line LN[] = {
    { "a3_07_fuzz_01",  "All three. From the top.", 0.5, 1.9f, 0 },
    { "a3_07_fuzz_03",  "Come in close, come in close, hold the one who's frightened most.", T_HYMN, 6.8f, 0 },
    { "a3_07_bloom_01", "...Steady.", 7.4, 0.9f, 0 },
    { "a3_07_fuzz_04",  "Gently.", 10.2, 0.8f, 0 },
    { "a3_07_fuzz_02",  "Cl-", 24.3, 0.2f, 0 },
    { "a3_07_mayor_01", "Father.", T_FATHER, 1.07f, 1 },
    { "a3_07_mayor_02", "Nobody on this side says those names.", T_NAMES, 2.37f, 1 },
};
enum { L_TOP, L_HYMN, L_STEADY, L_GENTLY, L_CL, L_FATHER, L_NAMES };

/* the clock of each adult stops at the ripple (Fuzz already stopped at the freeze) */
static float clock_of(float ta, float stop) { return ta < stop ? ta : stop; }
static float mouth_of(int i, float ta) {
    const Line *l = &LN[i];
    int fr = (int)((ta - l->at) * 30);
    return lip(l->id, fr, (int)(l->secs * 30));
}
static void say_at(int i,float ta,float sx,float sy){
    (void)sx;(void)sy;const Line *l=&LN[i];fa_caption(l->text,ta,(float)l->at,l->secs);
}

/* ---- the stage ------------------------------------------------------------ */
static float flame_h(float ta) {               /* the last candle's flame height */
    float h = 4 + 2 * seg(ta, 8.0f, 9.5f) + 1.5f * seg(ta, 12.2f, 13.0f);   /* stands up straight; grows with the water */
    return ta < T_BEAD ? h : lerp(h, 1.0f, seg(ta, T_BEAD, T_BEAD + 26 / 30.0f));
}
static void candle(float ta, float x, float y) {
    wd_rect(x - 1.2f, y - 6, 2.4f, 6, PAL_PAINT(PAINT_BONE, 2), INK);
    float h = flame_h(ta), fl = ta < T_FREEZE ? 0.3f * sinf(ta * 23) : 0;
    int bead = ta >= T_BEAD + 0.8f;
    if (h > 1.2f) { wd_blob(x + fl * 0.3f, y - 7 - h * 0.5f, 3 + h * 0.4f, 2 + h * 0.7f, 0, PAL_PAINT(PAINT_LEMON, 2), 0); }
    wd_blob_ol(x + fl * 0.4f, y - 6.5f - h * 0.5f, 1.2f + h * 0.12f, 0.6f + h * 0.5f, 0,
               bead ? PAL_PAINT(PAINT_SKY, 1) : PAL_PAINT(PAINT_LEMON, 1), bead ? PAL_PAINT(PAINT_NAVY, 1) : PAL_PAINT(PAINT_TANGERINE, 1), 0);
}
static void steps(void) {
    for (int k = 0; k < 3; k++)
        wd_rect(20 + k * 7, -10 + k * 3.4f, 40 - k * 7, 3.4f, PAL_PAINT(PAINT_SILVER, 1 + (k & 1)), PAL_PAINT(PAINT_CHARCOAL, 1));
}
static void clipboard_knees(float x, float y) {
    wd_rect(x - 5, y - 2, 10, 7, PAL_PAINT(PAINT_CARAMEL, 1), PAL_PAINT(PAINT_CHOCOLATE, 1));
    wd_rect(x - 3.5f, y - 1, 7, 5.5f, PAL_WHITE, 0);
}
static float clap46(float t,float start){
    if(t<start||t>=T_FREEZE)return 0;
    float q=fmodf(t-T_HYMN,2*BEAT);return fa_beat(q,.31f,.41f,.47f,.65f)*seg(t,start,start+.35f);
}
static void stage(float ta,int crowd_on){
    float tw=clock_of(ta,T_FREEZE);ca_stage(tw);steps();
    /* One absolute clock preserves the dramatic stop; the skeleton and
     * the pet remain exceptions. No independent jitter on frozen adults. */
    Bones bj;bones_default(&bj,-40,-10,1.0f,ta*30);bones_lod=1;bj.possess=1-.30f*seg(ta,11.6f,12.4f);bj.open=1;
    float wet=fa_beat(ta,11.6f,11.85f,12.25f,12.85f),note=fmodf(fmaxf(0,ta-T_HYMN),BEAT);
    bj.hitL=.12f;bj.hitR=.16f;bj.squash=1-.045f*wet;bj.skull_tilt=.07f*wet;bj.rib_gap=.04f*(1-wet);
    if(ta>=T_HYMN&&ta<T_FREEZE){int k=(int)((ta-T_HYMN)/BEAT)%6;bj.ring[k]=(1-note/BEAT)*(1-wet);}
    bones_draw(&bj);fog_rib_light(&bj,.24f+.40f*(1-wet));fog_red_eyes(&bj,3);
    if(wet>0)for(int k=0;k<4;k++){float q=ta-11.6f-.11f*k;if(q>0)wd_blob(-40+k*1.6f-3,-39-q*8,1.2f*(1-wet*.3f),1.0f,0,PAL_GRAY_L,0);}
    ca_tray();ca_candle(-7,-18,tw,0,-1);ca_candle(0,-18,tw,0,-1);candle(ta,7,-18);
    float fz=tw,cl=clap46(fz,T_HYMN),kneel=seg(fz,15.6f,16.4f),paper=seg(fz,16.0f,16.6f);
    float pour=fa_beat(ta,10.6f,11.45f,12.0f,12.4f),pass=fa_beat(fz,9.6f,10.3f,10.7f,11.0f);
    Skin fk=sk_fuzz();Pose fu;ca_pose(&fu,-1,-10,-.60f,-.8f,-.12f);fu.kneel=.68f*kneel;
    fu.armL=.62f+.8f*cl+.35f*paper;fu.armR=.55f+.83f*cl+.55f*pass+.4f*paper;fu.elbL=-.58f;fu.elbR=-.61f;
    fu.pawL=paper>.1f?PW_HOLD:PW_PALM;fu.pawR=paper>.1f?PW_HOLD:PW_PALM;
    if(cl>.01f){rig_contact(&fu,0,-2,-23,cl,1);rig_contact(&fu,1,-1.4f,-23,cl,-1);}
    if(paper>.01f){rig_contact(&fu,0,-5,-20,paper,1);rig_contact(&fu,1,3,-20,paper,-1);}
    if(pass>0)rig_contact(&fu,1,7,-22,pass,-1);
    act_focus(&fu,lerp(-.60f,-.10f,paper),lerp(-.85f,0,paper),.60f*paper,1);
    fu.browL=.20f+.20f*paper;fu.browR=.18f+.09f*paper;fu.head_tilt=.07f*paper;fu.lid=.12f*paper;
    ca_talk(&fu,ta>=T_FREEZE?.68f:mouth_of(L_TOP,fz)+mouth_of(L_HYMN,fz)+mouth_of(L_GENTLY,fz)+mouth_of(L_CL,fz));
    rig_draw(&fk,&fu,NULL,fz*30);
    if(paper>.01f){float x=rig_hand_x[0],y=rig_hand_y[0],xx=rig_hand_x[1],yy=rig_hand_y[1];wd_quad(x,y-7,xx,yy-7,xx,yy+1,x,y+1,PAL_UI_CREAM,INK);wd_line(x+1,y-4,xx-1,yy-4,.3f,PAL_PAINT(PAINT_SKY,1));rig_grip(0,0,.6f);rig_grip(1,0,.6f);}
    if(fz>=9.6f&&ta<10.6f){float x=rig_hand_x[1],y=rig_hand_y[1];wd_blob_ol(x,y-3,2,3.4f,0,PAL_PAINT(PAINT_SKY,1),INK,WB_SHADE);wd_rect(x-.7f,y-7,1.4f,2,PAL_UI_CREAM,INK);rig_grip(1,0,.65f);}
    Skin sk=sk_sunny();sk.s=.92f;Pose u;ca_pose(&u,19,-10,-.75f,-.90f,-.10f);float glance=seg(ta,T_RIPPLE+.5f,T_RIPPLE+1.25f);
    act_focus(&u,-.77f+.32f*glance,-.9f+.2f*glance,.38f*glance,1);u.browL=.19f+.28f*glance;u.browR=.15f+.14f*glance;u.head_tilt=.05f*glance;
    u.armL=.6f+.4f*pour;u.elbL=-.60f;u.pawL=PW_HOLD;u.pawR=PW_PALM;
    if(ta>=10.3f&&ta<12.5f)rig_contact(&u,0,lerp(11,9,pour),-22-1.8f*pour,1,1);
    rig_draw(&sk,&u,NULL,ta*30);float ux=rig_hand_x[0],uy=rig_hand_y[0];
    if(ta>=10.6f&&ta<12.5f){float angle=-.72f*pour;wd_blob_ol(ux-1,uy-2,2.15f,3.4f,angle,PAL_PAINT(PAINT_SKY,1),INK,WB_SHADE);wd_plush(ux-1,uy-3,ux-2.2f-2*pour,uy-6+1.6f*pour,.65f,INK,PAL_UI_CREAM);rig_grip(0,angle,.65f);
        if(ta>=11.6f&&ta<12.4f){for(int i=0;i<5;i++){float age=fmodf((ta-11.6f)*3+.2f*i,1);float x=lerp(ux-4,-32,age),y=lerp(uy-4,-23,age)-5*sinf(age*3.14159265f);wd_blob(x,y,.58f,.75f,0,PAL_PAINT(PAINT_SKY,2),0);}}}
    Pet pet;rig_pet_rest(&pet,rig_head_x,rig_top_y+1.35f,.72f,ta*30);pet.look_x=-.7f+.45f*glance;pet.horn=1;pet.mouth=(ta>=T_HYMN&&ta<T_FREEZE&&note<.12f)?1:0;rig_shadow=0;rig_pet_draw(&pet);pa_reset();
    float bc=clock_of(ta,T_RIPPLE+.03f),steady=fa_beat(bc,7.2f,7.4f,8.6f,9.2f);
    Skin bk=sk_bloom();Pose b;ca_pose(&b,40,-3.2f,-.72f,-.85f,-.1f);b.armR=.6f+1.1f*steady;b.elbR=-.6f*steady;b.pawR=PW_PALM;b.browL=.16f+.22f*steady;b.head_tilt=.07f*steady;ca_talk(&b,mouth_of(L_STEADY,bc));rig_draw(&bk,&b,NULL,bc*30);
    Skin pk=sk_pip();Pose p;ca_pose(&p,58,5,-.63f,-.8f,.0f);p.flops_cup=1;p.pawL=PW_HOLD;p.armL=1.22f;p.elbL=-.73f;float pn=seg(ta,T_RIPPLE+.2f,T_RIPPLE+1.0f);p.head_tilt=.12f*pn;p.browL=.21f+.31f*pn;p.browR=.14f+.15f*pn;p.ears=1-.12f*pn;p.armR=.48f+.42f*clap46(ta,T_HYMN+4*BEAT);p.pawR=PW_PALM;rig_draw(&pk,&p,NULL,ta*30);
    float nc=clock_of(ta,T_RIPPLE+.06f),c=clap46(nc,T_HYMN+5*BEAT);Skin nk=sk_nana();Pose n;ca_pose(&n,75,5,-.65f,-.8f,0);n.armL=.55f+.75f*c;n.armR=.61f+.65f*c;n.elbL=-.55f;n.elbR=-.6f;n.pawL=n.pawR=PW_PALM;n.browL=.19f;n.browR=.14f;n.mshape=MO_FLAT;if(c>.01f){rig_contact(&n,0,74,-8,c,1);rig_contact(&n,1,75,-8,c,-1);}rig_draw(&nk,&n,NULL,nc*30);
    /* Mayor's eyes remain on the clipboard even when he speaks. The
     * stillness is an acting decision rather than another looping idle. */
    float mc=clock_of(ta,T_RIPPLE+.1f);Mayor m;mayor_default(&m,99,4,.90f,mc*30);m.squash=.84f;m.look_y=.90f;m.look_x=-.2f;m.flip=-1;m.expr=ta>=T_FATHER?MX_BLANK:MX_NEUTRAL;m.flutter=0;m.fan=.18f;m.still=ta>=T_RIPPLE+.1f;
    m.armL=m.armR=.8f;m.mouth=lip(LN[L_FATHER].id,(int)((ta-T_FATHER)*30),32)+lip(LN[L_NAMES].id,(int)((ta-T_NAMES)*30),71);
    mayor_near_hand(&m,95,-10,NULL,NULL);mayor_far_hand(&m,102,-10,NULL,NULL);mayor_draw(&m);clipboard_knees(99,-10);
    if(crowd_on){rig_lod=0;for(int i=0;i<10;i++){float cc=clock_of(ta,T_RIPPLE+.02f*(i%5)),cp=clap46(cc,T_HYMN+6*BEAT+.07f*i);Skin k=pa_citizen(i);k.s=.58f;Pose g;ca_pose(&g,-85+19*(i%10),36,-.12f,-.45f,-.4f);g.armL=.44f+.6f*cp;g.armR=.55f+.62f*cp;g.elbL=-.45f;g.elbR=-.44f;g.pawL=g.pawR=PW_PALM;g.browL=.17f+.05f*(i%3);g.browR=.12f;g.mshape=MO_FLAT;rig_draw(&k,&g,NULL,cc*30+i*11);}pa_reset();}
    for(int i=0;i<7;i++)say_at(i,ta,0,0);
    if(ta>=T_HYMN&&ta<T_FREEZE){int nb=(int)((ta-T_HYMN)/BEAT)%4+1;char cap[32]="[";for(int k=0;k<nb;k++)strcat(cap,k?" beep.":"beep.");strcat(cap,"]");tk_text_outline(6,6,cap,PAL_UI_CREAM,PAL_PAINT(PAINT_NAVY,0),1);}
}

#undef SHOT
#define SHOT(name, body) \
    void scene_##name(int f, int n) { float ta = (float)tk_scene_start(#name) + f / 30.0f; (void)n; body } \
    void scene_##name##_audio(double t0, double dur) { (void)t0; (void)dur; }

SHOT(a_top,    { float u = seg(f, 0, 150); wd_cam(27,-18,1.30f);(void)u; stage(ta, 1); })
SHOT(b_rhythm, { float u = seg(f, 0, 135); wd_cam(20,-18,1.45f);(void)u; stage(ta, 1); })
SHOT(c_water,  { float u = seg(f, 0, 180); wd_cam(-11,-24,2.05f);(void)u; stage(ta, 0); })
SHOT(d_kneel,  { wd_cam(5,-23,2.65f); stage(ta, 0); })
SHOT(e_father, { float u = seg(f, 0, 210); wd_cam(f<27?22:f<162?91:35,-20,f<27?1.35f:f<162?2.7f:1.45f);(void)u; stage(ta, 1);
                 if (f >= 162) { tk_post_shake((f - 162) < 3 ? 1 : 0, 0); } })
SHOT(f_still,  { float u = seg(f, 0, 225); wd_cam(3,-21,1.75f);(void)u; stage(ta, 1);
    /* A deliberate insert of the last wick as the light contracts.
     * Preserve the original scene length and Wall motif. */
    if(ta>=T_BEAD-.15f&&ta<T_WALL+.65f){wd_cam(7,-24,9.0f);ca_stage(T_FREEZE);ca_tray();candle(ta,7,-18);}
 })
SHOT(g_wait,   { float u = seg(f, 0, 180); wd_cam(-17,-24,2.25f);(void)u; stage(ta, 0);
                 float w = (float)(ta - T_WAIT);
                 if (w >= 0) { tk_rect(0, 128, TW, 22, PAL_PAINT(PAINT_JET, 1)); tk_caption(132, "We'll wait.", PAL_PAINT(PAINT_GRAPE, 2), PAL_PAINT(PAINT_JET, 1), 1); }
                 if (w >= 8 / 30.0f) tk_caption(142, "We've got all night.", PAL_PAINT(PAINT_GRAPE, 1), PAL_PAINT(PAINT_JET, 1), 1); })

/* the sign-up sheet, over his shoulder; his finger runs down and stops */
void scene_d_sheet(int f, int n) {
    tk_clear(PAL_PAINT(PAINT_NAVY, 0));
    float u = seg(f, 10, 100);
    tk_rect(50, 6, 140, 154, PAL_UI_CREAM); tk_frame(50, 6, 140, 154, PAL_PAINT(PAINT_CARAMEL, 0));
    tk_text(62, 14, "SIGN-UP", PAL_PAINT(PAINT_NAVY, 1), 1);
    static const char *N[6] = { "Nox", "", "Charlotte", "Fuzz", "Bonejangles", "" };
    for (int i = 0; i < 6; i++) { tk_line(60, 42 + i * 18, 180, 42 + i * 18, PAL_PAINT(PAINT_SKY, 1)); if (N[i][0]) tk_text(64, 32 + i * 18, N[i], PAL_PAINT(PAINT_NAVY, 1), 1); }
    tk_tri(170, 52, 188, 52, 188, 70, PAL_PAINT(PAINT_BONE, 1));       /* the folded corner */
    /* the last line: his paw covers it; we never see the name */
    int py=30+(int)(u*92);wd_cam(120,80,1);
    wd_plush(9,py+34,98,py+14,12,INK,PAL_PAINT(PAINT_CARAMEL,1));
    wd_blob_ol(110,py+10,23,12,-.15f,PAL_PAINT(PAINT_CARAMEL,1),INK,WB_SHADE);
    wd_plush(119,py+5,143,py+1,5.5f,INK,PAL_PAINT(PAINT_CARAMEL,2));
    wd_blob_ol(143,py+1,5.5f,4.8f,0,PAL_PAINT(PAINT_CARAMEL,2),INK,WB_SHADE);
    /* candle light flicker across the paper */
    tk_post_darken(13 + (int)(sinf(f * 0.7f) > 0.6f));
    (void)n;
}
void scene_d_sheet_audio(double t0, double dur) { (void)t0; (void)dur; }
SHOT(d_cl,     { wd_cam(4, -32, 3.6f); stage(ta, 0); })

/* ---- sound: one score, on the absolute clock --------------------------- */
static void babble(double t, float secs, float pitch, float vol) {
    int n = (int)(secs * 7.5f); if (n < 1) n = 1;
    for (int k = 0; k < n; k++) {
        uint32_t h = tk_hash((uint32_t)k * 31u + (uint32_t)(secs * 100) + (uint32_t)pitch);
        tk_note(t + k * secs / n, 0.07, (int)pitch + (int)(h % 5) - 2, TKV_TRI, vol);
        tk_note(t + k * secs / n, 0.05, (int)pitch + 12 + (int)(h % 5) - 2, TKV_SQ12, vol * 0.25f);
    }
}
void tk_music(void) {
    /* lines without recordings: babble (Mayor lines go in by ID) */
    babble(LN[L_TOP].at, LN[L_TOP].secs, 52, 0.25f);
    babble(LN[L_STEADY].at, LN[L_STEADY].secs, 64, 0.22f);
    babble(LN[L_GENTLY].at, LN[L_GENTLY].secs, 50, 0.2f);
    tk_note(LN[L_CL].at, 0.2, 52, TKV_TRI, 0.25f);                   /* "Cl-", cut on frame 0 */
    line_at(LN[L_FATHER].id, LN[L_FATHER].at);
    line_at(LN[L_NAMES].id, LN[L_NAMES].at);
    /* the pet's beep on every beat, steady as a clock, until the freeze */
    for (double t = T_HYMN; t < T_FREEZE - 0.01; t += BEAT) tk_note(t, 0.06, 95, TKV_SQ50, 0.14f);
    /* the hymn, sung in major; the ribs answer in minor, a hair behind, dragging */
    static const int H[16] = { 64, 64, 67, 0, 64, 64, 67, 0, 69, 67, 65, 64, 62, 64, 60, 0 };
    static const int R[16] = { 63, 63, 67, 0, 63, 63, 67, 0, 68, 67, 65, 63, 62, 63, 60, 0 };
    for (int rep = 0; rep < 1; rep++)
        for (int i = 0; i < 16; i++) {
            double t = T_HYMN + i * BEAT;
            if (H[i]) { tk_note(t, BEAT * 0.9, H[i], TKV_TRI, 0.3f); tk_note(t, BEAT * 0.9, H[i] + 12, TKV_SQ12, 0.05f); }
            double drag = 0.06 + (i >= 4 && i < 12 ? 0.05 : 0.02);
            if (R[i] && !(i >= 12 && i % 2)) tk_note(t + drag, 0.25, R[i] + 12, TKV_SINE, 0.18f);   /* trails off in bar 4 */
            if (i % 2 == 1) tk_note(t, 0.03, 70, TKV_NOISE, i >= 4 ? 0.25f : 0.12f);              /* claps on 2 and 4 */
        }
    /* he hums on under the water and the name, beeps and claps keep time */
    for (double t = T_HYMN + 16 * BEAT; t < T_FREEZE - 0.01; t += BEAT) {
        int i = (int)((t - T_HYMN) / BEAT) % 16;
        if (H[i]) tk_note(t, BEAT * 0.8, H[i], TKV_TRI, 0.12f);
        if (i % 2 == 1) tk_note(t, 0.03, 70, TKV_NOISE, 0.15f);
    }
    tk_slide(11.6, 0.6, 96, 84, TKV_NOISE, 0.12f);   /* hiss */
    tk_note(12.0, 0.1, 58, TKV_SINE, 0.2f);          /* the ribs miss a note */
    /* the bead, then the WALL motif (E-F-E-Bb), low, once */
    tk_slide(T_BEAD, 0.8, 76, 64, TKV_SINE, 0.06f);
    static const int W[4] = { 40, 41, 40, 34 };
    for (int k = 0; k < 4; k++) tk_note(T_WALL + k * 0.6, 0.55, W[k], TKV_TRI, 0.35f);
    /* {d} We'll wait. Two voices, dead flat, 8 frames apart */
    babble(T_WAIT, 1.0f, 43, 0.14f);
    babble(T_WAIT + 8 / 30.0, 1.0f, 40, 0.12f);
}

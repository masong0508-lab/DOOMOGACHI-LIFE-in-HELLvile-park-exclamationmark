/* sc22.c - SC22 (1-09) EXT. BAKE TENT - NIGHT (19:00). The bake-off: the
 * Mayor's A-plus and the blank card; the key in a muffin and the bite test;
 * the x-ray truth insert; a crimp served on page two; the egg; "...Mostly."
 * Mayor lines use his recordings (line_at). Nana has no recordings yet, so
 * her lines are bubbles with synth babble (no line_at). */
#include "tk.h"
#include "wd.h"
#include "sets.h"
#include "mayor.h"
#include "cast.h"
#include "show.h"
#include "rig.h"
#include "acting_caption.h"
#include <math.h>
#include <string.h>

#define SHOTS(X) \
    X(a_card,     1.2) \
    X(b_aplus,    6.0) \
    X(c_second,   5.0) \
    X(d_muffins,  8.0) \
    X(e_bites,    6.5) \
    X(f_xray,     0.1334) \
    X(g_key,      4.0) \
    X(h_pagetwo,  7.0) \
    X(i_egg,      8.0) \
    X(j_mostly,   6.5)
#include "scene_tl.h"

#define AT(fr) (t0 + (fr) / 30.0)
#define INK PAL_PAINT(PAINT_JET, 1)
static float seg(float f, float a, float b) { return wd_seg(f, a, b); }
static float lerp(float a, float b, float u) { return a + (b - a) * u; }
static float beat(float f,float a,float b,float c,float d){return seg(f,a,b)*(1-seg(f,c,d));}
static float spring(float f, float f0, float amp) { return wd_spring(f, f0, amp, 0.55f, 0.11f); }

/* lines (lines.csv text; Mayor = recorded takes, Nana = bubbles + babble) */
typedef struct { const char *id, *text; float secs; } Line;
static const Line M02 = { "a1_09_mayor_02", "Mm! A-plus!", 1.9f };
static const Line M01 = { "a1_09_mayor_01", "Who's the second one for?", 2.0f };
static const Line N01 = { "a1_09_nana_01", "Habit, sweet pea.", 1.4f };
static const Line N02 = { "a1_09_nana_02", "The key's in a muffin. Don't ask which. I forgot. I always forget.", 5.9f };
static const Line N03 = { "a1_09_nana_03", "Raisin.", 0.5f };
static const Line N04 = { "a1_09_nana_04", "Raisin.", 0.5f };
static const Line N05 = { "a1_09_nana_05", "...That's a button.", 1.2f };
static const Line N10 = { "a1_09_nana_10", "There it is! Mind your teeth.", 2.5f };
static const Line N06 = { "p101_sc22_crimp", "Have the crimp off mine, love. His speech'll catch the crumbs.", 4.8f };
static const Line N11 = { "a1_09_nana_11", "And this. An egg.", 2.0f };
static const Line N07 = { "a1_09_nana_07", "It's been waiting for someone.", 2.5f };
static const Line N08 = { "a1_09_nana_08", "The last one hatched into a little demon! Ha! Kidding.", 3.8f };
static const Line N09 = { "a1_09_nana_09", "...Mostly.", 0.8f };

static int hold_of(const Line *l) { return (int)(l->secs * 30) + 14; }
static void say(const Line *l, int f, int cue, float hx, float hy) {
    if (f < cue || f >= cue + hold_of(l)) return;
    fa_caption(l->text, f/30.0f, cue/30.0f, hold_of(l)/30.0f);
    (void)hx; (void)hy;
}
static float mouth(const Line *l, int f, int cue) { return lip(l->id, f - cue, (int)(l->secs * 30)); }
/* Nana's babble: soft, warm, a little sing-song */
static void babble(double t, const Line *l, float pitch) {
    int n = (int)(l->secs * 7.5f); if (n < 2) n = 2;
    for (int k = 0; k < n; k++) {
        uint32_t h = tk_hash((uint32_t)k * 31u + (uint32_t)(l->secs * 100));
        int m = (int)pitch + (int)(h % 5) - 2 + (k == n - 1 ? -3 : 0);
        tk_note(t + k * l->secs / n, 0.07, m, TKV_TRI, 0.22f);
        tk_note(t + k * l->secs / n, 0.05, m + 12, TKV_SQ12, 0.05f);
    }
}

/* ---- the set: the bake tent at night ------------------------------------ */
static void tent(float t) {
    static const uint8_t cols[] = { PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_GRAPE, 1), PAL_PAINT(PAINT_GRAPE, 2) };
    tk_vgrad(0, 0, TW, TH, cols, 3);
    /* striped canvas walls and a scalloped valance, lit warm from inside */
    for (int i = -12; i < 12; i++) wd_rect(i * 16.0f, -110, 16, 110, i & 1 ? PAL_PAINT(PAINT_MINT, 2) : PAL_PAINT(PAINT_BONE, 2), 0);
    for (int i = -12; i < 12; i++) wd_line(i * 16.0f, -110, i * 16.0f, 0, 0.5f, PAL_PAINT(PAINT_MINT, 1));
    for (int i = -24; i < 24; i++) wd_blob_ol(i * 8.0f + 4, -104, 4.4f, 3.4f, 0, i & 1 ? PAL_PAINT(PAINT_MINT, 1) : PAL_PAINT(PAINT_ROSE, 2), PAL_PAINT(PAINT_MINT, 0), 0);
    for (int i = 0; i < 9; i++) {                          /* festoon bulbs */
        float x = -96 + i * 24, y = -92 + 4 * sinf(i * 1.3f);
        wd_line(x, y - 4, x + 24, -92 + 4 * sinf((i + 1) * 1.3f) - 4, 0.4f, PAL_PAINT(PAINT_CHOCOLATE, 1));
        wd_blob_ol(x, y, 1.8f, 2.2f, 0, PAL_PAINT(PAINT_LEMON, 2), PAL_PAINT(PAINT_HONEY, 1), WB_SHADE);
    }
    /* bunting sign */
    wd_rect(-30, -86, 60, 12, PAL_PAINT(PAINT_ROSE, 2), PAL_PAINT(PAINT_ROSE, 0));
    wd_text(-25.5f, -83, "BAKE-OFF", 1.0f, PAL_PAINT(PAINT_MAGENTA, 0), 0);
    /* floor: grass mat */
    wd_rect(-200,0,400,80,PAL_RAMP(RAMP_WOOD,4),0);
    /* A warm canvas floor with seams receding toward the tables, rather
     * than the unlit flat green strip from the storyboard proof. */
    for(int i=0;i<6;i++){float y=i*5.5f+i*i*0.6f;wd_line(-200,y,200,y,0.30f,PAL_RAMP(RAMP_WOOD,3));}
    for(int i=-12;i<=12;i++)wd_line(i*12.0f,0,i*29.0f,60,0.30f,PAL_RAMP(RAMP_WOOD,3));
    for(int i=-7;i<=7;i++){float x=i*16.0f;wd_line(x-0.7f,-65,x-0.7f,-5,0.35f,PAL_PAINT(PAINT_BONE,1));}

    /* long tables of entries, far */
    for (int k = -1; k <= 1; k += 2) {
        wd_rect(k*70-23,-22,4,22,PAL_PAINT(PAINT_CARAMEL,0),INK);
        wd_rect(k*70+19,-22,4,22,PAL_PAINT(PAINT_CARAMEL,0),INK);
        wd_rect(k * 70 - 26, -26, 52, 4, PAL_PAINT(PAINT_BONE, 2), PAL_PAINT(PAINT_CARAMEL, 0));
        for (int q = 0; q < 4; q++) wd_blob_ol(k * 70 - 18 + q * 12, -29, 4, 3, 0, q & 1 ? PAL_PAINT(PAINT_CARAMEL, 2) : PAL_PAINT(PAINT_BUBBLEGUM, 2), INK, 0);
    }
}
/* Nana's stall: two of everything; pies with name cards; a dozen muffins */
static void loaf(float x, float y) {
    wd_blob_ol(x, y, 6, 3.6f, 0, PAL_PAINT(PAINT_CARAMEL, 1), INK, WB_SHADE);
    for (int k = -1; k <= 1; k++) wd_line(x + k * 2.6f - 1, y - 2, x + k * 2.6f + 1, y - 3, 0.5f, PAL_PAINT(PAINT_CARAMEL, 2));
}
static void cake(float x, float y) {
    wd_rect(x - 5, y - 6, 10, 6, PAL_PAINT(PAINT_BUBBLEGUM, 2), INK);
    wd_rect(x - 5, y - 4, 10, 1, PAL_PAINT(PAINT_CHERRY, 1), 0);
    wd_blob(x, y - 7, 1.2f, 1.2f, 0, PAL_PAINT(PAINT_CHERRY, 1), WB_OUT);
}
void pie(float x, float y, float lift) {
    y -= lift;
    wd_blob_ol(x, y, 8, 2.8f, 0, PAL_PAINT(PAINT_CARAMEL, 1), INK, WB_SHADE);
    for (int k = -2; k <= 2; k++) wd_line(x + k * 2.8f, y - 2.2f, x + k * 2.8f + 0.6f, y + 0.6f, 0.5f, PAL_PAINT(PAINT_CARAMEL, 2));
    wd_blob(x, y - 0.6f, 6.4f, 0.8f, 0, PAL_PAINT(PAINT_CHERRY, 1), 0);
}
static void namecard(float x, float y, const char *name, int stamp) {
    wd_rect(x - 8, y - 5, 16, 5, PAL_WHITE, PAL_PAINT(PAINT_SKY, 0));
    if (name) wd_text(x - 5.9f, y - 4, name, 0.5f, PAL_PAINT(PAINT_NAVY, 1), 0);
    if (stamp) { wd_blob_ol(x + 9, y - 4, 2.6f, 2.6f, -0.2f, PAL_PAINT(PAINT_CHERRY, 2), PAL_PAINT(PAINT_CHERRY, 0), 0); wd_text(x + 7.2f, y - 5.2f, "A+", 0.4f, PAL_WHITE, 0); }
}
static void muffin(float x, float y, int eyes, float t) {
    wd_quad(x - 2.4f, y - 2, x + 2.4f, y - 2, x + 1.9f, y + 1.5f, x - 1.9f, y + 1.5f, PAL_PAINT(PAINT_SKY, 2), INK);
    wd_blob_ol(x, y - 2.6f, 2.9f, 1.9f, 0, PAL_PAINT(PAINT_CARAMEL, 1), INK, WB_SHADE);
    wd_blob(x - 0.8f, y - 3, 0.4f, 0.4f, 0, PAL_PAINT(PAINT_CHOCOLATE, 1), 0);
    wd_blob(x + 1.0f, y - 2.4f, 0.4f, 0.4f, 0, PAL_PAINT(PAINT_CHOCOLATE, 1), 0);
    if (eyes) { float lx = 0.3f * sinf(t * 0.05f); wd_blob(x - 0.8f + lx, y - 0.2f, 0.45f, 0.55f, 0, INK, 0); wd_blob(x + 0.8f + lx, y - 0.2f, 0.45f, 0.55f, 0, INK, 0); }
}
static int eaten;   /* muffins gone from the tray, for the bite test */
static void stall(float t, int stamp, float pies_lift, int show_page, int muffin_eyes) {
    wd_rect(-60, -10, 120, 10, PAL_WHITE, PAL_PAINT(PAINT_SKY, 0));           /* counter with gingham */
    for (int k = 0; k < 15; k++) wd_rect(-60 + k * 8, -10, 4, 10, PAL_PAINT(PAINT_ROSE, 2), 0);
    wd_rect(-62, -12, 124, 2.4f, PAL_PAINT(PAINT_CARAMEL, 1), INK);
    loaf(-50, -15); loaf(-37, -15);
    cake(-24, -12); cake(-12, -12);
    if (show_page) {      /* page two, flattened under where the pies sat */
        wd_quad(0, -13.4f, 30, -13.4f, 30, -12.4f, 0, -12.4f, PAL_WHITE, PAL_PAINT(PAINT_SKY, 0));
    }
    if(pies_lift>=0){pie(6,-14.5f,pies_lift);pie(24,-14.5f,pies_lift);}
    namecard(6, -9.5f, "NANA", stamp); namecard(24, -9.5f, NULL, 0);
    /* the muffin tray: a dozen identical muffins */
    wd_rect(36, -14, 24, 3, PAL_GRAY_L, PAL_GRAY_D);
    for (int k = 0; k < 12; k++) if (k >= eaten) muffin(38.5f + (k % 6) * 3.9f, -16.4f - (k / 6) * 3.2f, muffin_eyes, t + k * 9);
}
static void nana_at(Nana *n, float t) {
    nana_default(n, 16, -12, 1.0f, t);    /* behind the counter */
    n->blink = fmodf(t, 101) > 97;
}
/* The baker and the visitor use the same models as the title, including
 * independent gaze and planted feet. The few old Nana fields here are
 * acting controls, not a second set of character proportions. */
static void nana_pose(Pose *p,const Nana *n){
    pose_rest(p,n->x,n->y);act_idle(p,n->t,32,0.14f);p->plant=1;p->sq=n->squash;
    p->turn=0.16f+0.34f*n->look_x;
    act_focus(p,0.58f*n->look_x,0.80f*n->look_x,n->mouth>0.06f?-0.06f:0.18f,1);
    p->eyes=EY_DOT;p->lid=0.12f;p->browL=0.10f;p->browR=0.04f;
    p->blink=fmaxf(p->blink,n->blink);p->mouth=n->mouth;p->mshape=n->mouth>0.05f?MO_OPEN:MO_SMILE;
    p->smile=0.23f;p->armL=n->armL;p->armR=n->armR;
    p->elbL=-0.20f*fmaxf(0,n->armL-0.4f);p->elbR=-0.42f*fmaxf(0,n->armR-0.4f);
    p->pawL=p->pawR=PW_PALM;
}
static void draw_baker(const Nana *n,Pose *p){
    Skin k=sk_nana();k.s=n->s;rig_lod=1;rig_draw(&k,p,NULL,n->t);
    for(int i=0;i<n->buttons;i++) {
        /* Buttons sit on the cardigan edge, outside the apron. */
        float y=rig_body_y-3.0f*n->s+i*1.72f*n->s,x=rig_body_x-5.4f*n->s+0.55f*p->turn*n->s;
        wd_blob_ol(x,y,0.60f*n->s,0.60f*n->s,0,PAL_PAINT(PAINT_HONEY,2),INK,0);
    }
    nana_mouth_x=rig_mouth_x;nana_mouth_y=rig_mouth_y;
    for(int i=0;i<2;i++){nana_hand_x[i]=rig_hand_x[i];nana_hand_y[i]=rig_hand_y[i];}
}
static void baker(const Nana *n){Pose p;nana_pose(&p,n);draw_baker(n,&p);}
static void visitor_pose(Pose *p,const Sunny *u){
    pose_rest(p,u->x,u->y);act_idle(p,u->t,81,0.12f);p->plant=1;p->sq=u->squash;p->ears=u->ears;
    p->turn=-0.46f;act_focus(p,-0.6f,0.86f*u->look_x,u->look_y,1);
    p->head_tilt=0.08f*u->look_y;p->head_dy=0.45f*u->look_y;p->blink=fmaxf(p->blink,u->blink);
    p->mshape=MO_FLAT;p->mouth=0;p->eyes=EY_DOT;p->browL=0.18f*fabsf(u->look_y);
    p->armL=0.35f+0.75f*u->page;p->elbL=-0.45f*u->page;p->pawL=PW_HOLD;p->armR=0.32f;
}
static void draw_visitor(const Sunny *u,Pose *p){
    Skin k=sk_sunny();k.s=u->s;rig_lod=1;rig_shadow=PAL_RAMP(RAMP_WOOD,3);rig_draw(&k,p,NULL,u->t);sunny_hand_x=rig_hand_x[0];sunny_hand_y=rig_hand_y[0];
}
/* Nana folds the speech into a little plate. The page number stays exposed. */
static void serving_paper(float x, float y) {
    wd_quad(x-6,y-4,x+5,y-4,x+6.5f,y,x-4.5f,y,PAL_UI_CREAM,PAL_PAINT(PAINT_SKY,0));
    wd_text(x+1.2f,y-3.8f,"2",.52f,PAL_PAINT(PAINT_NAVY,1),0);
}
static void crimp(float x, float y) {
    wd_blob_ol(x,y,3.3f,1.55f,-.16f,PAL_PAINT(PAINT_CARAMEL,2),INK,0);
    for (int i=-1; i<=1; i++) wd_line(x+i*1.5f-.4f,y-.8f,x+i*1.5f+.3f,y+.2f,.35f,PAL_PAINT(PAINT_CHOCOLATE,1));
}
static void mayor_judge(Mayor *m, float t, float x) {
    mayor_default(m, x, 0, 1.0f, t);
    m->flutter = 0.2f;
    m->blink = fmodf(t, 83) > 79;
}
static void rosette(void) {           /* JUDGE rosette on the bow tie */
    float x = mayor_head_x + 2, y = mayor_head_y + 11;
    for (int k = 0; k < 8; k++) { float a = k * 0.785f; wd_blob(x + cosf(a) * 2, y + sinf(a) * 2, 1.3f, 1.3f, 0, PAL_PAINT(PAINT_SKY, 1), 0); }
    wd_blob_ol(x, y, 1.6f, 1.6f, 0, PAL_UI_GOLD, INK, 0);
    wd_quad(x - 1.4f, y + 1, x, y + 1, x - 1, y + 5, x - 2.4f, y + 4.4f, PAL_PAINT(PAINT_SKY, 0), 0);
    wd_quad(x, y + 1, x + 1.4f, y + 1, x + 2.4f, y + 4.4f, x + 1, y + 5, PAL_PAINT(PAINT_SKY, 0), 0);
}
static void fork_in_hand(float a) {
    float x = mayor_hand_x[1], y = mayor_hand_y[1];
    float ex = x + cosf(a) * 6, ey = y + sinf(a) * 6;
    wd_tube(x, y, ex, ey, 0.4f, 0.35f, PAL_GRAY_D, PAL_GRAY, PAL_GRAY_L, PAL_WHITE);
    for (int k = -1; k <= 1; k++) wd_line(ex + k * 0.5f, ey, ex + cosf(a) * 2 + k * 0.5f, ey + sinf(a) * 2, 0.3f, PAL_GRAY);
}

/* ================================================================== A */
/* CLIPBOARD INSERT, held 1 s: the pen ticks 19:00 Bake-Off! */
void scene_a_card(int f, int n) {
    tk_clear(PAL_PAINT(PAINT_CARAMEL, 1));
    tk_rect(40, 10, 160, 150, PAL_UI_CREAM); tk_frame(40, 10, 160, 150, PAL_PAINT(PAINT_CHOCOLATE, 1));
    tk_rect(100, 4, 40, 12, PAL_GRAY_L); tk_frame(100, 4, 40, 12, PAL_GRAY_D);
    static const char *L[5] = { "18:00 Welcome!", "19:00 Bake-Off!", "20:00 Bandstand!", "21:00 (we don't do that)", "22:00 Bedtime!" };
    for (int i = 0; i < 5; i++) tk_text(56, 32 + i * 22, L[i], PAL_PAINT(PAINT_NAVY, 1), 1);
    tk_text(46, 32, "v", PAL_PAINT(PAINT_CHERRY, 1), 2);
    if (f >= 10) { int w = f >= 16 ? 10 : (f - 10) * 2; tk_line(46, 58, 46 + w / 2, 62, PAL_PAINT(PAINT_CHERRY, 1)); tk_line(46 + w / 2, 62, 46 + w, 50, PAL_PAINT(PAINT_CHERRY, 1)); tk_line(47, 58, 47 + w / 2, 62, PAL_PAINT(PAINT_CHERRY, 1)); }
}
void scene_a_card_audio(double t0, double dur) { tk_note(AT(10), 0.08, 76, TKV_NOISE, 0.15f); }

/* ================================================================== B */
/* The tent; Nana's stall, two of everything. The Mayor, JUDGE rosette and a
 * tiny fork, tastes the first pie. Eyes close. "Mm! A-plus!" STAMP. */
#define B_CUE 92
void scene_b_aplus(int f, int n) {
    float push = seg(f, 0, n);
    wd_cam(lerp(-5,1,push),-24,lerp(1.75f,2.15f,push));
    tent(f); eaten = 0;
    Nana nn; nana_at(&nn, f); nn.armL = nn.armR = 0.4f; nn.look_x = -0.6f;
    baker(&nn);
    stall(f, f >= 140, 0, 0, 0);
    Mayor m; mayor_judge(&m, f, -65);
    mayor_act_walk(&m,48*seg(f,0,40),48);
    float taste = seg(f, 52, 66);
    m.armR = lerp(0.6f, 1.2f, taste) - 0.5f * seg(f, 70, 80);
    m.lean = 0.1f * taste;
    m.expr = f >= 70 ? MX_HAPPY : MX_NEUTRAL;
    m.fan=0.35f+0.60f*beat(f,66,79,117,132);m.blink=fmaxf(m.blink,beat(f,68,75,104,112));m.lean+=0.035f*beat(f,70,85,121,134);
    m.mouth = mouth(&M02, f, B_CUE) + (f >= 66 && f < 80 ? 0.3f * fabsf(sinf(f * 0.8f)) : 0);
    /* The fork moves to the beak and returns; the stamp belongs to
     * the other hand, not a floating prop. */
    float bite=beat(f,50,65,69,82),stamp=beat(f,128,140,144,154);
    float hx,hy;mayor_hand_at(&m,1,&hx,&hy);
    mayor_near_hand(&m,lerp(hx,-11.5f,bite),lerp(hy,-24,bite),NULL,NULL);
    float sx,sy;mayor_hand_at(&m,0,&sx,&sy);
    mayor_far_hand(&m,lerp(sx,1.5f,stamp),lerp(sy,-12,stamp),NULL,NULL);
    mayor_draw(&m);rosette();fork_in_hand(-0.3f-0.60f*bite);
    if(stamp>0){float x=mayor_hand_x[0],y=mayor_hand_y[0];wd_rect(x-1.9f,y-1.7f,3.8f,3.6f,PAL_PAINT(PAINT_CHOCOLATE,1),INK);wd_rect(x-2.8f,y+1.6f,5.6f,1.3f,PAL_PAINT(PAINT_CHERRY,1),INK);}
    if (f >= 140) {
        float st = spring(f, 140, 0.4f);
        tk_text_outline((int)wd_sx(10), (int)wd_sy(-22) - (int)(st * 10), "STAMP!", PAL_WHITE, PAL_PAINT(PAINT_CHERRY, 0), 1);
        if (f < 144) tk_post_shake(1, 1);
    }
    say(&M02, f, B_CUE, mayor_head_x + 7, mayor_head_y + 2);
}
void scene_b_aplus_audio(double t0, double dur) {
    for (int k = 0; k < 5; k++) tk_note(AT(k * 8), 0.04, 45, TKV_NOISE, 0.1f);   /* footsteps */
    tk_note(AT(60), 0.06, 70, TKV_NOISE, 0.12f);   /* fork: crisp flake */
    tk_slide(AT(72), 0.6, 76, 84, TKV_SINE, 0.12f); /* transported */
    line_at(M02.id, AT(B_CUE));
    tk_sfx(AT(140), SFX_THUD, 0.5f);
}

/* ================================================================== C */
/* The stamp drifts to the second pie and stops over the blank card. */
#define C_CUE1 20
#define C_CUE2 86
void scene_c_second(int f, int n) {
    wd_cam(lerp(18, 22, seg(f, 0, n)), -28, 2.4f);
    tent(f); eaten = 0;
    Nana nn; nana_at(&nn, f); nn.armL = nn.armR = 0.4f; nn.look_x = 0.2f;
    nn.mouth = mouth(&N01, f, C_CUE2);
    if (f < C_CUE2) nn.blink = 0.6f;                 /* not looking up */
    baker(&nn);
    stall(f, 1, 0, 0, 0);
    float go = seg(f, 136, 148);
    Mayor m; mayor_judge(&m, f, 40);
    m.flip=1;mayor_act_hurry(&m,90*go,90);m.front=0.55f*(1-go);
    m.armR = 1.1f; m.lean = go > 0 ? -0.2f : 0.05f;
    m.expr = f < 76 ? MX_HAPPY : MX_WORRY;
    m.look_x = -0.4f; m.look_y = 0.6f;
    m.brow_up=0.3f*beat(f,16,30,74,87);
    m.mouth = mouth(&M01, f, C_CUE1);
    float reach=beat(f,4,20,122,136),hx,hy;mayor_hand_at(&m,0,&hx,&hy);
    mayor_far_hand(&m,lerp(hx,27.5f,reach),lerp(hy,-15.0f,reach),NULL,NULL);
    mayor_draw(&m);
    rosette();
    /* the stamp hovers over the blank card and does not come down */
    if (go < 0.3f) {
        float sx=mayor_hand_x[0],sy=mayor_hand_y[0];
        wd_rect(sx - 2.2f, sy - 4, 4.4f, 3, PAL_PAINT(PAINT_CHOCOLATE, 1), INK);
        wd_rect(sx - 3, sy - 1, 6, 1.4f, PAL_PAINT(PAINT_CHERRY, 1), INK);
    }
    bubble_side = 2; say(&M01, f, C_CUE1, mayor_head_x + 7, mayor_head_y + 2); bubble_side = 0;
    say(&N01, f, C_CUE2, nana_mouth_x + 4, nana_mouth_y);
}
void scene_c_second_audio(double t0, double dur) {
    line_at(M01.id, AT(C_CUE1));
    babble(AT(C_CUE2), &N01, 67);
    tk_sfx(AT(136), SFX_WHOOSH, 0.3f);
}

/* ================================================================== D */
/* Nana and the muffins. Twelve muffins look back. */
#define D_CUE 12
void scene_d_muffins(int f,int n){
    wd_cam(27,-17,2.15f);tent(f);eaten=0;
    Nana nn;nana_at(&nn,f);nn.x=17;nn.armR=0.45f;nn.armL=0.38f;nn.look_x=0.8f;nn.mouth=mouth(&N02,f,D_CUE);
    Pose p;nana_pose(&p,&nn);float tell=beat(f,8,28,67,87),forget=beat(f,108,127,166,190);
    p.armR+=0.88f*tell+0.60f*forget;p.elbR=-0.45f*tell-0.65f*forget;p.pawR=PW_PALM;
    act_focus(&p,0.55f-0.23f*forget,0.80f-0.65f*forget,0.12f+0.58f*tell-0.32f*forget,1);
    p.head_tilt=0.10f*forget;p.head_dy=0.5f*forget;p.browL=0.35f*forget;p.browR=0.18f*forget;
    draw_baker(&nn,&p);stall(f,1,0,0,f>=196);
    Sunny u;sunny_default(&u,47,2,0.85f,f);u.flip=-1;u.suitcase=0;u.look_x=-0.9f;u.look_y=-0.2f;
    Pose q;visitor_pose(&q,&u);float see=seg(f,184,195),head=seg(f,188,204),react=seg(f,196,211);
    q.turn=-0.46f+0.18f*head;act_focus(&q,-0.62f+0.28f*head,-0.88f+0.62f*see,0.10f+0.62f*see,1);
    q.head_tilt=0.09f*head;q.head_dy=0.5f*head;q.ears=1-0.24f*react;q.browL=0.55f*react;q.browR=0.25f*react;q.lean=0.06f*react;
    draw_visitor(&u,&q);say(&N02,f,D_CUE,0,0);(void)n;
}
void scene_d_muffins_audio(double t0, double dur) {
    babble(AT(D_CUE), &N02, 66);
    tk_slide(AT(198), 0.3, 84, 79, TKV_SINE, 0.1f);   /* twelve muffins look back */
}

/* ================================================================== E */
/* [3x@15] The bite test. Crunch, crunch, CRUNCH, each bigger and lower.
 * Nana calls each by ear. Then a button. Then [R13] the biggest CRUNCH. */
static const int BITE[4] = { 20, 35, 50, 150 };
#define E_N03 24
#define E_N04 39
#define E_N05 56
void scene_e_bites(int f,int n){
    wd_cam(30,-16,2.18f);tent(f);eaten=0;for(int k=0;k<4;k++)if(f>=BITE[k]-6)eaten++;
    Nana nn;nana_at(&nn,f);nn.x=17;nn.armL=0.38f;nn.armR=0.4f;nn.look_x=0.8f;nn.buttons=3;
    nn.mouth=mouth(&N03,f,E_N03)+mouth(&N04,f,E_N04)+mouth(&N05,f,E_N05);
    Pose p;nana_pose(&p,&nn);float button=beat(f,82,101,132,145);p.armR+=0.9f*button;p.elbR=-0.65f*button;
    rig_contact(&p,1,nn.x-0.5f,nn.y-8.0f,button,1);p.head_tilt=-0.09f*button;p.browL=0.38f*button;
    draw_baker(&nn,&p);stall(f,1,0,0,0);
    Sunny u;sunny_default(&u,47,2,0.85f,f);u.flip=-1;u.suitcase=0;u.look_x=-0.9f;u.look_y=0.25f;
    Pose q;visitor_pose(&q,&u);float reach=0,bob=0;
    for(int k=0;k<4;k++){reach=fmaxf(reach,beat(f,BITE[k]-10,BITE[k]-1,BITE[k]+3,BITE[k]+9));bob+=spring(f,BITE[k],k==3?0.15f:0.07f);}
    float inspect=beat(f,70,82,126,138),shock=seg(f,151,163);q.sq=1-bob;q.ears=0.88f+0.22f*shock;
    q.armL=0.72f+0.75f*reach;q.elbL=-0.4f-0.50f*reach;q.pawL=PW_HOLD;
    float tx=42.0f-1.1f*reach,ty=-10.0f-5.0f*reach-1.1f*inspect;
    rig_contact(&q,0,tx,ty,0.9f,1);act_focus(&q,-0.55f,-0.75f,0.38f-0.40f*shock,1);
    q.head_tilt=0.10f*inspect;q.head_dy=0.6f*reach-0.55f*shock;q.browL=0.48f*shock+0.26f*inspect;q.browR=0.16f*shock;
    draw_visitor(&u,&q);float x=sunny_hand_x,y=sunny_hand_y;
    if(f>=80&&f<130){wd_blob_ol(x,y-1.7f,1.4f,1.4f,0,PAL_PAINT(PAINT_HONEY,2),INK,0);wd_blob(x-0.4f,y-2,0.3f,0.3f,0,INK,0);wd_blob(x+0.4f,y-1.4f,0.3f,0.3f,0,INK,0);}
    else if(f<155)muffin(x,y-2,0,f);
    rig_grip(0,0,0.65f);
    static const char *W[]={"crunch","Crunch","CRUNCH","CRUNCH!"};
    for(int k=0;k<4;k++)if(f>=BITE[k]&&f<BITE[k]+11)tk_text_outline(154,16,W[k],PAL_WHITE,PAL_PAINT(PAINT_CHOCOLATE,1),1);
    if(f>=150&&f<154)tk_post_shake(1,1);
    if(f>=E_N05)say(&N05,f,E_N05,0,0);else if(f>=E_N04)say(&N04,f,E_N04,0,0);else say(&N03,f,E_N03,0,0);(void)n;
}
void scene_e_bites_audio(double t0, double dur) {
    for (int k = 0; k < 4; k++) {   /* each bigger and lower */
        tk_note(AT(BITE[k]), 0.1 + k * 0.04, 62 - k * 6, TKV_NOISE, 0.25f + k * 0.08f);
        tk_kick(AT(BITE[k]), 0.1f + k * 0.08f);
    }
    babble(AT(E_N03), &N03, 67); babble(AT(E_N04), &N04, 65); babble(AT(E_N05), &N05, 64);
    tk_slide(AT(152), 0.2, 84, 96, TKV_SQ12, 0.12f);   /* ears up */
}

/* ================================================================== F */
/* [INSERT 4] an x-ray of the muffin: the key inside has tiny horns. */
void scene_f_xray(int f, int n) {
    tk_clear(PAL_PAINT(PAINT_NAVY, 0));
    wd_cam(0, 0, 3.0f);
    wd_blob_ol(0, -6, 18, 12, 0, PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_SKY, 2), 0);
    wd_quad(-14, 2, 14, 2, 11, 20, -11, 20, PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_SKY, 2));
    uint8_t k = PAL_PAINT(PAINT_SKY, 2);
    wd_blob_ol(-7, 0, 4, 4, 0, PAL_PAINT(PAINT_NAVY, 0), k, 0);
    wd_rect(-3, -1, 14, 2.4f, k, 0); wd_rect(7, 1, 2, 3, k, 0); wd_rect(10, 1, 1.5f, 2, k, 0);
    wd_tri(-10, -3, -8.5f, -4, -11, -8, PAL_PAINT(PAINT_CHERRY, 2));     /* tiny horns */
    wd_tri(-4, -3, -5.5f, -4, -3, -8, PAL_PAINT(PAINT_CHERRY, 2));
}
void scene_f_xray_audio(double t0, double dur) { tk_note(t0, dur, 30, TKV_SQ50, 0.4f); }

/* ================================================================== G */
/* [ONE CHANGE] Sunny is holding the key: small, pink, ordinary. Tik. */
#define G_CUE 22
void scene_g_key(int f,int n){
    wd_cam(30,-16,2.18f);tent(f);eaten=4;
    Nana nn;nana_at(&nn,f);nn.x=17;nn.buttons=3;nn.look_x=0.8f;nn.mouth=mouth(&N10,f,G_CUE);
    Pose p;nana_pose(&p,&nn);float relief=beat(f,8,21,81,104);p.armR=0.4f+1.05f*relief;p.elbR=-0.48f*relief;p.pawR=PW_POINT;p.smile=0.35f+0.25f*relief;
    draw_baker(&nn,&p);stall(f,1,0,0,0);
    Sunny u;sunny_default(&u,47,2,0.85f,f);u.look_x=-0.8f;u.look_y=0.6f;u.suitcase=0;u.ears=1.12f;
    Pose q;visitor_pose(&q,&u);float show=seg(f,3,18),listen=seg(f,24,45);
    act_focus(&q,-0.52f,-0.5f-0.38f*listen,0.5f-0.65f*listen,1);q.head_tilt=0.07f*(1-listen);q.mshape=MO_SMILE;q.smile=0.25f*listen;
    rig_contact(&q,0,42,-11-2*show,1,1);q.pawL=PW_HOLD;draw_visitor(&u,&q);
    float x=sunny_hand_x,y=sunny_hand_y-1.5f;wd_blob_ol(x-2,y,1.6f,1.6f,0,PAL_PAINT(PAINT_BUBBLEGUM,1),INK,0);wd_blob(x-2,y,0.6f,0.6f,0,PAL_PAINT(PAINT_GRAPE,2),0);
    wd_rect(x-0.5f,y-0.5f,5,1.1f,PAL_PAINT(PAINT_BUBBLEGUM,1),INK);wd_rect(x+3,y+0.5f,0.9f,1.4f,PAL_PAINT(PAINT_BUBBLEGUM,1),0);rig_grip(0,0,0.7f);
    if(f>=2&&f<10)tk_star((int)wd_sx(x+3),(int)wd_sy(y-2),3,PAL_WHITE);
    say(&N10,f,G_CUE,0,0);(void)n;
}
void scene_g_key_audio(double t0, double dur) {
    tk_note(AT(2), 0.04, 100, TKV_SINE, 0.3f);   /* tik */
    babble(AT(G_CUE), &N10, 70);
}

/* ================================================================== H */
/* Both pies lifted at once; underneath, flattened, is a page. Page two. */
#define H_CUE 30
void scene_h_pagetwo(int f,int n){
    wd_cam(24,-20,2.85f);tent(f);eaten=4;
    float pick = seg(f,24,43), plate = seg(f,65,90), serve = seg(f,107,159);
    float take = seg(f,178,201);
    Nana nn; nana_at(&nn,f); nn.x=16; nn.y=-8; nn.buttons=3; nn.mouth=mouth(&N06,f,H_CUE);
    Pose p; nana_pose(&p,&nn); p.pawL=p.pawR=PW_HOLD;
    /* Left hand takes the edge off the stamped pie. Right hand slides the
     * folded sheet between the two pies and carries it all the way across. */
    float left = beat(f,4,22,91,112), right = beat(f,43,65,178,200);
    rig_contact(&p,0,lerp(9,17,plate),lerp(-16.5f,-22,plate)-2*pick,left,1);
    rig_contact(&p,1,lerp(19,27.5f,serve),lerp(-20,-13.6f,serve),right,-1);
    act_focus(&p,.25f,lerp(-.6f,.8f,serve),.48f-.6f*serve,1);
    draw_baker(&nn,&p);
    float hx=nana_hand_x[1], hy=nana_hand_y[1];
    stall(f,1,0,f<65,0);
    if (f>=24 && f<90) crimp(nana_hand_x[0],nana_hand_y[0]-1);
    Sunny u; sunny_default(&u,38,-1.5f,.85f,f); u.suitcase=0;
    Pose q; visitor_pose(&q,&u); q.pawL=PW_HOLD; q.browL=.25f*serve;
    rig_contact(&q,0,lerp(27.5f,28.6f,take),lerp(-13.6f,-10.2f,take),serve,1);
    act_focus(&q,-.55f,-.8f,.38f+.15f*serve,1); draw_visitor(&u,&q);
    if (f>=65) {
        /* The little plate is in front of both bodies. Follow the palms
         * through their overlap so the pastry keeps its weight at release. */
        float pass = seg(f,175,182);
        float x = lerp(hx,sunny_hand_x,pass), y = lerp(hy,sunny_hand_y,pass);
        serving_paper(x-2,y);
        if (f>=90) crimp(x-4,y-3.4f);
        if (f>=182) rig_grip(0,0,.65f);
    }
    say(&N06,f,H_CUE,0,0);(void)n;
}
void scene_h_pagetwo_audio(double t0, double dur) {
    tk_slide(AT(6), 0.2, 60, 67, TKV_SINE, 0.1f);
    babble(AT(H_CUE), &N06, 67);
    tk_note(AT(65), 0.10, 80, TKV_NOISE, 0.08f);   /* fold */
}

/* ================================================================== I */
/* The basket from the window: the egg in its tea towel, the lamp, the tag.
 * "And this. An egg." "It's been waiting for someone." She doesn't let go. */
#define I_CUE1 12
#define I_CUE2 84
static void basket(float x,float y,float t){
    const float z=0.76f; /* smaller, cradled below the characters' eyelines */
    wd_blob_ol(x,y+2*z,11*z,6*z,0,PAL_PAINT(PAINT_CARAMEL,1),INK,WB_SHADE);
    for(int k=-4;k<=4;k++)wd_line(x+k*2.4f*z,y-z,x+k*2.1f*z,y+7*z,0.45f*z,PAL_PAINT(PAINT_CARAMEL,0));
    wd_blob_ol(x,y-4*z,4.6f*z,6*z,0,PAL_PAINT(PAINT_BONE,2),INK,WB_SHADE);
    wd_blob(x-1.4f*z,y-6*z,0.8f*z,0.8f*z,0,PAL_PAINT(PAINT_ROSE,2),0);
    wd_blob(x+1.4f*z,y-3*z,0.7f*z,0.7f*z,0,PAL_PAINT(PAINT_MINT,2),0);
    wd_blob_ol(x,y-0.5f*z,9*z,3*z,0,PAL_WHITE,PAL_PAINT(PAINT_SKY,0),0);
    for(int k=-3;k<=3;k++)wd_line(x+k*2.4f*z,y-2.5f*z,x+k*2.4f*z,y+1.5f*z,0.4f*z,PAL_PAINT(PAINT_ROSE,2));
    /* The small lamp and tag remain, with the lamp at the near corner. */
    wd_rect(x-8.0f*z,y-6*z,z,6*z,PAL_PAINT(PAINT_HONEY,1),0);
    wd_blob_ol(x-7.5f*z,y-8*z,2.2f*z,2.2f*z,0,PAL_PAINT(PAINT_LEMON,2),PAL_PAINT(PAINT_HONEY,1),WB_SHADE);
    wd_rect(x+6*z,y+3*z,5*z,3*z,PAL_PAINT(PAINT_BONE,2),PAL_PAINT(PAINT_CARAMEL,0));(void)t;
}
void scene_i_egg(int f,int n){
    wd_cam(20,-19,2.30f);tent(f);eaten=4;
    float out=seg(f,0,20),give=seg(f,196,206),offer=seg(f,150,166),hes=beat(f,166,177,194,206),leave=seg(f,206,228);
    Nana nn;nana_at(&nn,f);nn.x=11;nn.y=-7;nn.buttons=3;nn.look_x=0.6f;nn.mouth=mouth(&N11,f,I_CUE1)+mouth(&N07,f,I_CUE2);
    Pose p;nana_pose(&p,&nn);p.armL=0.48f+0.40f*out;p.armR=0.45f+0.75f*out;p.pawR=PW_HOLD;p.pawL=PW_HOLD;
    float bx=lerp(15,22,out),by=lerp(-19,-17,out),rim=7.1f;
    rig_contact(&p,1,bx-rim,by+1,1-leave,-1);
    rig_contact(&p,0,bx-rim-1,by+3,0.5f*(1-out)*(1-give),1);
    act_focus(&p,0.42f,0.45f+0.35f*offer,0.50f-0.55f*offer+0.35f*hes,1);
    p.head_tilt=0.075f*hes;p.head_dy=0.52f*hes;p.browL=0.12f+0.40f*hes;p.browR=0.1f+0.18f*hes;p.smile=0.22f-0.17f*hes;
    draw_baker(&nn,&p);float nx=nana_hand_x[1],ny=nana_hand_y[1];stall(f,1,0,0,0);
    Sunny u;sunny_default(&u,36,0,0.85f,f);u.look_x=-0.8f;u.look_y=0.55f;u.suitcase=0;u.ears=0.95f;
    Pose q;visitor_pose(&q,&u);q.armL=0.36f+0.88f*offer;q.elbL=-0.45f*offer;q.pawL=PW_HOLD;
    rig_contact(&q,0,bx+rim+3.0f*leave,by+1+4.0f*leave,offer,1);float look=beat(f,81,102,162,177);
    act_focus(&q,-0.56f,-0.65f-0.18f*look,0.53f-0.73f*look,1);q.head_tilt=0.07f*hes;q.head_dy=-0.3f*look+0.55f*hes;q.browL=0.3f*hes;q.browR=0.15f*hes;
    draw_visitor(&u,&q);
    /* Ownership drives the basket's actual position. Both hands converge
     * on the rim while she hesitates; the recipient lowers it after release. */
    float x=lerp(nx+rim,sunny_hand_x-rim,give),y=lerp(ny-1,sunny_hand_y-1,give);
    basket(x,y,f);if(offer>0.92f)rig_grip(0,0,1.0f);
    say(&N11,f,I_CUE1,0,0);say(&N07,f,I_CUE2,0,0);(void)n;
}
void scene_i_egg_audio(double t0, double dur) {
    babble(AT(I_CUE1), &N11, 63);
    babble(AT(I_CUE2), &N07, 62);
}

/* ================================================================== J */
/* "The last one hatched into a little demon! Ha! Kidding." MUSIC OUT.
 * "...Mostly." [BUTTON +13] she tucks the tea towel tighter. */
#define J_CUE1 6
#define J_CUE2 150
void scene_j_mostly(int f, int n) {
    wd_cam(16,-30,2.9f);
    tent(f); eaten = 4;
    Nana nn; nana_at(&nn, f); nn.buttons = 3;
    nn.armL=0.42f;nn.armR=0.42f+0.7f*beat(f,10,25,75,105);
    nn.squash=1+0.035f*beat(f,88,95,106,120);
    nn.look_x=0.8f-1.05f*seg(f,116,136);
    nn.mouth = mouth(&N08, f, J_CUE1) + mouth(&N09, f, J_CUE2);
    Pose p;nana_pose(&p,&nn);float worry=seg(f,120,149),tuck=seg(f,170,181);
    p.head_tilt=0.10f*worry;p.head_dy=0.65f*worry;p.browL=0.32f*worry;p.browR=0.1f*worry;p.smile=0.32f*(1-worry);p.lid=0.15f*worry;
    rig_contact(&p,0,nn.x-4,nn.y-9,tuck,1);rig_contact(&p,1,nn.x+4,nn.y-9,tuck,-1);
    draw_baker(&nn,&p);
    stall(f, 1, 0, 0, 0);
    say(&N08, f, J_CUE1, nana_mouth_x + 4, nana_mouth_y);
    say(&N09, f, J_CUE2, nana_mouth_x + 4, nana_mouth_y);
}
void scene_j_mostly_audio(double t0, double dur) {
    babble(AT(J_CUE1), &N08, 70);
    babble(AT(J_CUE2), &N09, 60);
    tk_note(AT(178), 0.12, 72, TKV_NOISE, 0.05f);   /* the tuck */
}

/* ---- MUSIC: the NANA motif, a warm little music-box waltz; MUSIC OUT at J 128 */
void tk_music(void) {
    static const int mel[12] = { 67, 72, 76, 74, 72, 69, 67, 69, 72, 71, 67, 0 };
    double t0 = tk_scene_start("b_aplus"), t1 = tk_scene_start("j_mostly") + 128 / 30.0;
    for (int i = 0; ; i++) {
        double t = t0 + i * 0.5;
        if (t >= t1) break;
        int m = mel[i % 12];
        if (m) { tk_note(t, 0.45, m + 12, TKV_SINE, 0.22f); tk_note(t, 0.1, m + 24, TKV_TRI, 0.06f); }
        if (i % 3 == 0) tk_note(t, 1.2, 48 + (i / 3 % 2) * 5, TKV_TRI, 0.15f);
    }
}

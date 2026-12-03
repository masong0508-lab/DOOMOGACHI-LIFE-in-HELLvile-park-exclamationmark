/* sc37.c - SC37 (2-08) WHACK-AN-IMP BOOTH - NIGHT. Act Two out. Sunny looks
 * at the tent, at the eyes, at the tent; steps down into the dark. The
 * plastic imps pull their lids shut. Rivet's prize case under its caged lamp:
 * BUBBLE WAND, PARTY PUMP (over SLAUGHTER), PURRING SAW (over MEATCLEAVER).
 * TOP PRIZE. Please don't. -R. A paw on the glass. beep. */
#include "act2_common.h"
#include "panic_acting.h"
#define SHOTS(X) X(main, 27.0)
#include "scene_tl.h"
static const float T_STEP = 3.6f, T_IMPS = 7.0f, T_TILT = 11.0f, T_SIGN = 18.0f, T_PAW = 22.4f, T_BEEP = 25.0f;
static const Cut C[] = { { 0, 6, -26, 2.8f, 3.0f, 0, 0 }, { T_STEP, -10, -18, 1.6f, 1.8f, -30, 0 }, { T_IMPS, -5, -21, 2.50f, 2.62f, 4, 0 },
    { T_TILT, 0, 0, 1, 1, 0, 1 }, { T_SIGN, -8, -21, 2.65f, 2.70f, 0, 0 }, { 20.4f, -12, -13, 3.0f, 3.1f, 0, 0 }, { T_PAW, 0, 0, 1, 1, 0, 2 } };
static void night(float ta) { pa_reset(); pa_fair(ta,-34); tk_post_darken(2); }
static void booth(float ta) {
    wd_rect(-30,-24,60,24,PAL_PAINT(PAINT_GRAPE,1),INK);
    wd_quad(-30,-24,30,-24,25,-29,-25,-29,PAL_PAINT(PAINT_GRAPE,2),INK);
    wd_quad(30,-24,25,-29,25,-5,30,0,PAL_PAINT(PAINT_GRAPE,0),INK);
    wd_rect(-28,-20,54,17,PAL_PAINT(PAINT_GRAPE,0),PAL_PAINT(PAINT_GRAPE,2));
    for(int i=0;i<5;i++){float x=-23+i*11;wd_blob_ol(x,-11,4.8f,5,0,PAL_PAINT(PAINT_GRAPE,1),INK,WB_SHADE);wd_blob(x,-11,1.8f,1.8f,0,PAL_PAINT(PAINT_HONEY,1),0);}
    wd_rect(-30,-2,60,2,PAL_PAINT(PAINT_CARAMEL,0),INK);
    wd_rect(-30, -26, 60, 3, PAL_PAINT(PAINT_LEMON, 1), INK);
    for (int k = 0; k < 5; k++) {   /* imps pop up, see the fog, pull their lids shut, 2 f apart */
        float x = -24 + k * 12, t0 = T_IMPS + 0.4f + k * 0.067f;
        float up = seg(ta, T_IMPS + k * 0.067f, t0) * (1 - seg(ta, t0 + 0.8f, t0 + 0.9f));
        wd_blob(x, -26, 4, 1.4f, 0, PAL_PAINT(PAINT_JET, 2), 0);
        if (up > 0) { wd_blob_ol(x, -27 - up * 5, 3, 3, 0, PAL_PAINT(PAINT_CHERRY, 2), INK, 0); wd_tri(x - 2, -29 - up * 5, x - 1, -30 - up * 5, x - 2.5f, -32 - up * 5, PAL_WHITE); wd_tri(x + 2, -29 - up * 5, x + 1, -30 - up * 5, x + 2.5f, -32 - up * 5, PAL_WHITE);
            wd_blob(x - 1, -27.5f - up * 5, 0.5f, 0.6f, 0, INK, 0); wd_blob(x + 1, -27.5f - up * 5, 0.5f, 0.6f, 0, INK, 0); }
        if (ta >= t0 + 0.9f) wd_blob_ol(x, -26.5f, 4, 1.2f, 0, PAL_PAINT(PAINT_CHERRY, 1), INK, 0);
    }
    /* the prize case, under its caged work lamp */
    wd_rect(-14, -40, 28, 14, PAL_RAMP(RAMP_STEEL, 3), INK);
    for (int k = 0; k < 6; k++) wd_blob(-12 + k * 4.8f, -39, 0.7f, 0.7f, 0, PAL_RAMP(RAMP_STEEL, 6), WB_OUT);
    wd_rect(-12,-37,24,9,PAL_PAINT(PAINT_GRAPE,0),PAL_GRAY_L);
    /* The same three prizes seen in the following insert. */
    wd_line(-9,-30,-5,-34,.55f,PAL_PAINT(PAINT_HONEY,1));soap(-4.6f,-34.3f,1.4f,PAL_PAINT(PAINT_SKY,2));
    wd_rect(-1.8f,-33,3.5f,2.1f,PAL_PAINT(PAINT_CARAMEL,1),INK);wd_line(1.7f,-32,5,-34,.65f,PAL_RAMP(RAMP_STEEL,5));
    wd_blob_ol(8,-32.7f,2.1f,2.1f,0,PAL_RAMP(RAMP_STEEL,5),INK,WB_SHADE);
    wd_line(-11,-36,-5,-29,.22f,PAL_PAINT(PAINT_LAVENDER,1));
    wd_line(0, -60, 0, -50, 0.4f, INK); wd_blob(0, -48, 3, 2, 0, PAL_PAINT(PAINT_LEMON, 2), WB_OUT);
    for (int k = -1; k <= 1; k++) wd_line(k * 2.4f, -50, k * 3, -46, 0.3f, INK);
    /* Light stays inside the little lamp and case; no bright rectangular
     * dither veil obscuring the prizes. */
    wd_line(-10,-47,-14,-39,.22f,PAL_PAINT(PAINT_HONEY,0));wd_line(10,-47,14,-39,.22f,PAL_PAINT(PAINT_HONEY,0));
}
static void case_inside(float ta) {   /* tilt down into the case: three prizes on purple velvet, each tag held to read */
    float u = seg(ta, T_TILT, T_TILT + 13 / 30.0f);
    tk_clear(PAL_PAINT(PAINT_GRAPE, 0));
    int oy = (int)lerp(-60, 0, u * u * (3 - 2 * u));
    for (int y = 0; y < TH; y += 4) tk_rect(0, y + oy % 4, TW, 1, PAL_PAINT(PAINT_GRAPE, 1));
    wd_cam(TW / 2, TH / 2 - oy, 1);
    /* bubble wand */
    wd_tube(30, 90, 60, 60, 2, 1.6f, INK, PAL_PAINT(PAINT_LEMON, 0), PAL_PAINT(PAINT_LEMON, 1), PAL_WHITE); wd_blob_ol(66, 54, 7, 7, 0, 0, PAL_PAINT(PAINT_SKY, 2), 0);
    /* pump shotgun: bellows, drainpipe, bike bell */
    wd_rect(96, 70, 26, 14, PAL_PAINT(PAINT_CARAMEL, 1), INK); for (int k = 0; k < 4; k++) wd_line(98 + k * 6, 70, 98 + k * 6, 84, 0.6f, PAL_PAINT(PAINT_CARAMEL, 0));
    wd_tube(122, 76, 160, 62, 4, 4, INK, PAL_RAMP(RAMP_STEEL, 1), PAL_RAMP(RAMP_STEEL, 3), PAL_RAMP(RAMP_STEEL, 6)); wd_blob_ol(140, 64, 4, 3, 0, PAL_UI_GOLD, INK, WB_SHADE);
    /* welded saw */
    wd_blob_ol(196, 70, 16, 16, 0, PAL_RAMP(RAMP_STEEL, 5), INK, WB_SHADE); for (int k = 0; k < 12; k++) { float a = k * 0.5236f; wd_tri(196 + cosf(a) * 15, 70 + sinf(a) * 15, 196 + cosf(a + 0.2f) * 15, 70 + sinf(a + 0.2f) * 15, 196 + cosf(a + 0.1f) * 19, 70 + sinf(a + 0.1f) * 19, PAL_RAMP(RAMP_STEEL, 6)); }
    float r = ta - T_TILT;
    struct { int x; const char *t, *old; float at; } tags[3] = { { 6, "BUBBLE WAND", 0, 1.0f }, { 86, "PARTY PUMP", "SLAUGHTER", 2.6f }, { 164, "PURRING SAW", "MEATCLEAVER", 4.4f } };
    for (int i = 0; i < 3; i++) if (r >= tags[i].at) {
        int ty = 112 + oy;
        if (tags[i].old) { tk_rect(tags[i].x - 2, ty + 9, tk_text_w(tags[i].old, 1) + 4, 10, PAL_PAINT(PAINT_BONE, 1)); tk_text(tags[i].x, ty + 10, tags[i].old, PAL_PAINT(PAINT_CHERRY, 0), 1); }
        tk_rect(tags[i].x - 2, ty - 1, tk_text_w(tags[i].t, 1) + 4, 10, PAL_WHITE); tk_text(tags[i].x, ty, tags[i].t, PAL_PAINT(PAINT_NAVY, 1), 1);
    }
}
/* Keep the pet on the transformed head, and let Sunny look first with
 * the eyes, then turn their head. The last look is a decision, not a loop. */
static void sunny_pet(float ta,float x,float y,float scale,float look) {
    Skin k=sk_sunny();k.s=scale;Pose p;pose_rest(&p,x,y);p.plant=1;
    float step=seg(ta,T_STEP,T_IMPS+2.5f),notice=seg(ta,T_SIGN,T_SIGN+.35f);
    p.turn=.35f+.45f*step;
    if(ta<T_STEP)p.turn=.18f;
    if(ta>=T_STEP&&ta<T_IMPS+2.5f){
        act_walk_to(&p,ta,T_STEP,T_IMPS+2.5f,-70,-22,9);p.step=1;
    }
    act_focus(&p,look*.82f,look,-.18f+.45f*notice,1);
    p.ears=1+.12f*notice;p.head_tilt=-.10f*look+.07f*notice;p.head_dy=.35f*notice;
    p.mshape=MO_FLAT;p.browL=.12f+.25f*notice;p.browR=.16f+.08f*notice;p.lid=.12f*notice;
    p.armL=.31f+.26f*notice;p.armR=.45f+.36f*notice;p.elbR=-.35f-.25f*notice;
    p.pawL=PW_MITT;p.pawR=PW_PALM;p.blink=k_blinks(ta*30,16);
    if(ta>=20.4f){float reach=seg(ta,21.55f,22.4f);p.lean=.12f*reach;p.armR+=.72f*reach;p.elbR-=.24f*reach;rig_contact(&p,1,x+5.8f,y-11.0f,reach,-1);}
    rig_draw(&k,&p,NULL,ta*30);
    float px=rig_head_x,py=rig_top_y+1.3f;Pet q;rig_pet_rest(&q,px,py,.78f*scale,ta*30);
    q.look_x=look;q.look_y=.36f*notice+.45f*seg(ta,24.2f,24.7f);q.mouth=fa_beat(ta,T_BEEP,T_BEEP+.06f,T_BEEP+.22f,T_BEEP+.32f);q.horn=1;q.mood=q.mouth>.1f?2:0;q.sq=1-.10f*q.mouth;
    rig_shadow=0;rig_pet_draw(&q);rig_shadow=PAL_PAINT(PAINT_NAVY,0);
}
void scene_main(int f, int n) {
    float ta = f / 30.0f; (void)n;
    int k = cut_at(C, 7, ta, 27);
    if(ta>=T_BEEP-.8f){
        /* Return from the paw insert to the owner of that paw. The pet
         * rides Sunny's transformed head rather than appearing in space. */
        wd_cam(-8,-16,3.12f);night(ta);
        wd_rect(-7,-34,45,38,PAL_RAMP(RAMP_STEEL,3),INK);
        wd_rect(-5,-31,41,30,PAL_PAINT(PAINT_GRAPE,0),PAL_GRAY_L);
        wd_line(-4,-30,11,-15,.25f,PAL_PAINT(PAINT_LAVENDER,1));
        wd_line(2,-28,17,-13,.25f,PAL_PAINT(PAINT_LAVENDER,1));
        wd_line(8,-13,15,-20,.65f,PAL_PAINT(PAINT_HONEY,1));soap(15,-20,1.8f,PAL_PAINT(PAINT_SKY,2));
        wd_blob_ol(27,-12,3.8f,3.8f,0,PAL_RAMP(RAMP_STEEL,5),INK,WB_SHADE);
        sunny_pet(ta,-15,4,.94f,.86f);
        if(ta>=T_BEEP){fa_caption("[beep.]",ta,T_BEEP,2);}
        return;
    }
    if (k == 1) { case_inside(ta); return; }
    if (k == 2) {   /* the paw on the glass: 6 f pull back, 3 f press, 8 f settle; pad squashes flat */
        float keep = T_TILT + 6; case_inside(keep);                          /* the prizes, through the glass */
        tk_dither_rect(0, 0, TW, TH, PAL_PAINT(PAINT_LAVENDER,1), 1);
        tk_line(0, 20, 60, 0, PAL_WHITE); tk_line(10, 40, 90, 0, PAL_WHITE);  /* glass glints */
        wd_cam(TW / 2, TH / 2, 1);
        float p = ta - T_PAW, back = seg(p, 0, 0.2f), press = seg(p, 0.2f, 0.3f), settle = seg(p, 0.3f, 0.57f);
        float py = 110 + back * 14 - press * 30 + settle * 3;
        float sq = 1-.25f*fa_beat(p,.20f,.30f,.43f,.60f);
        wd_tube(170,200,130,py+12,14,12,INK,PAL_PAINT(PAINT_SKY,0),PAL_PAINT(PAINT_SKY,1),PAL_PAINT(PAINT_SKY,2));
        wd_blob_ol(130, py, 22 / sq, 20 * sq, 0, PAL_PAINT(PAINT_BONE, 2), INK, WB_SHADE);
        for(int j=0;j<4;j++) { float x=114+j*10.6f, fy=py-14*sq+(j==0||j==3?3:0); wd_blob_ol(x,fy,6.0f,7.0f*sq,(j-1.5f)*.10f,PAL_PAINT(PAINT_BONE,2),INK,WB_SHADE); wd_blob(x,fy-1,3.1f,3.2f*sq,0,PAL_PAINT(PAINT_ROSE,2),0); }
        wd_blob(130, py + 4, 9 / sq, 7 * sq, 0, PAL_PAINT(PAINT_ROSE, 2), 0);
        return;
    }
    night(ta);
    if (ta < T_STEP) {   /* the edge of the bandstand: tent, eyes, tent */
        wd_rect(-60, -2, 120, 6, PAL_PAINT(PAINT_SILVER, 1), INK);
        float look = 0.9f-1.8f*seg(ta,1.10f,1.50f)+1.8f*seg(ta,2.10f,2.52f);
        sunny_pet(ta, 6, -2, 1.0f, look);
        return;
    }
    booth(ta);
    float walk = seg(ta, T_STEP, T_IMPS + 2.5f);
    float sx = ta < T_SIGN ? lerp(-70, -22, walk) : -22;
    float sxl = .86f-1.64f*seg(ta,20.44f,20.91f)+1.64f*seg(ta,21.25f,21.74f);   /* the case, the tent, the case */
    sunny_pet(ta, sx, 4, 0.8f, sxl);
    if (ta >= T_IMPS + 0.4f && ta < T_IMPS + 1.4f) tk_text(150, 20, "clack clack clack", PAL_WHITE, 1);
    if (ta >= T_SIGN) { int x = (int)wd_sx(-14), y = (int)wd_sy(-37); if (x < 4) x = 4; if(x>116)x=116; if(y<18)y=18; tk_rect(x, y, 120, 22, PAL_WHITE); tk_frame(x, y, 120, 22, PAL_GRAY_D); tk_text(x + 4, y + 2, "TOP PRIZE.", PAL_PAINT(PAINT_NAVY, 1), 1); tk_text(x + 4, y + 12, "Please don't.  -R", PAL_PAINT(PAINT_NAVY, 1), 1); }
}
void scene_main_audio(double t0, double dur) { (void)t0; (void)dur; }
void tk_music(void) {
    riff(0, T_TILT, 0.08f, 0, 0);
    for (int k = 0; k < 6; k++) tk_note(T_STEP + 0.4 + k * 0.45, 0.04, 45, TKV_NOISE, 0.1f);
    for (int k = 0; k < 5; k++) tk_note(T_IMPS + 0.9 + k * 0.067, 0.04, 70, TKV_NOISE, 0.2f);
    static const int RV[6] = { 67, 71, 74, 77, 74, 72 };
    for (int k = 0; k < 6; k++) tk_note(T_SIGN + k * 0.3, 0.28, RV[k], TKV_SQ25, 0.14f);
    tk_note(T_SIGN, 0.3, 84, TKV_SINE, 0.2f); tk_note(T_SIGN + 1.8, 0.2, 36, TKV_NOISE, 0.3f);   /* anvil */
    tk_note(T_PAW + 0.3, 0.05, 76, TKV_NOISE, 0.1f);
    line_at("a2_08_pet_01", T_BEEP);
}

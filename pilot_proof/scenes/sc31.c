/* sc31.c - SC31 (2-02) EXT. BANDSTAND - CONTINUOUS. The possessed skull turns
 * across the crowd; breathing stops in a ripple. The tea towel twitches.
 * Nana's reflex: "...Pie, sweet pea?" The verdicts: Six. Needs salt. Four.
 * Too pink. Two. "...Six. Beat your speech." The riff winds back up; the
 * ribcage swells... SMASH CUT. No recordings exist for these lines yet:
 * bubbles + babble; the possessed verdicts are words that just appear. */
#include "panic_acting.h"

#define SHOTS(X) \
    X(a_skull,   6.0) \
    X(b_towel,   3.0) \
    X(c_pie,     6.0) \
    X(d_verdict, 6.0) \
    X(e_speech,  6.0) \
    X(f_swell,   6.0)
#include "scene_tl.h"


#define T_PIE     12.5f
#define T_SILENCE 15.0f
#define T_SIX     15.6f
#define T_SALT    16.6f
#define T_SHK     18.0f
#define T_PINK    19.6f
#define T_SPEECH  21.2f
#define T_TWO     22.3f
#define T_LOWER   23.0f
#define T_SIX2    25.8f
#define T_RIFF    27.2f
#define T_SWELL   32.3f

static void night_bandstand(float ta){pa_reset();fog_night(ta);tk_post_darken(2);}

static float skull_look(float ta) { return lerp(-1, 1, seg(ta, 0.5f, 10.5f)); }   /* one pixel at a time */
static void possessed(float ta,float s){
    float energy=ta<T_SILENCE?.62f:ta>=T_RIFF?lerp(.25f,1,seg(ta,T_RIFF,T_SWELL)):.12f;
    pa_bones(ta,skull_look(ta),energy,seg(ta,T_SWELL,T_SWELL+.33f));(void)s;
}

static void sunny_bundle(float x,float y,float ta){
    float tw=fa_beat(ta,7.1f,7.2f,7.35f,7.52f);
    float down=fa_beat(ta,6.25f,7.1f,8.35f,8.9f);
    fog_sunny(ta,x,y,.8f+.17f*tw,down);
}

static void table_pair(float ta){
    pa_reset();float slice=seg(ta,11.35f,12.2f),reject=seg(ta,T_SALT,T_SALT+.46f),retort=fa_beat(ta,T_SIX2-.25f,T_SIX2+.15f,27,27.4f);
    Skin k=sk_nana();k.s=.95f;Pose p;pose_rest(&p,21,8);p.plant=1;
    p.turn=-.63f+.94f*retort;act_focus(&p,-.83f+1.42f*retort,-.82f+1.45f*retort,.38f*reject,1);
    p.browL=.25f+.15f*reject;p.browR=.12f-.22f*retort;p.lean=.05f*reject-.035f*slice;p.head_tilt=.10f*reject-.08f*retort;
    p.mshape=MO_SAY;p.mouth=lip("a2_02_nana_01",(int)((ta-T_PIE)*30),50)+lip("a2_02_nana_02",(int)((ta-T_SIX2)*30),50);p.say=p.mouth>.55f?SAY_WIDE:SAY_SMALL;
    p.armL=.5f;p.armR=.6f;p.elbL=-.65f;p.elbR=-.45f;p.pawL=PW_HOLD;
    rig_contact(&p,0,21-6.2f-2.3f*slice+2.2f*reject,-3-4.6f*slice+2.9f*reject,slice,1);
    rig_draw(&k,&p,NULL,ta*30);
    float px=rig_hand_x[0],py=rig_hand_y[0];
    if(slice>.1f){wd_tri(px-3.7f,py-1.9f,px+2.6f,py-5.2f,px+3.2f,py+.15f,PAL_PAINT(PAINT_CARAMEL,1));wd_line(px-2.5f,py-1.9f,px+2.5f,py-4.4f,.7f,PAL_PAINT(PAINT_CHERRY,1));rig_grip(0,0,.8f);}
    /* The same hand supports the clipboard, then the cupcake, then the
     * speech. Hold the rejection for its own beat instead of shaking. */
    float cup=fa_beat(ta,T_SHK-.48f,T_SHK-.16f,T_SPEECH-.38f,T_SPEECH);
    float up=seg(ta,T_SPEECH-.25f,T_SPEECH+.3f),low=seg(ta,T_LOWER+.4f,T_LOWER+2.2f);
    Mayor m;mayor_default(&m,56,8,.93f,ta*30);m.flip=-1;m.front=.24f;m.flutter=0;m.fan=.16f+.3f*cup-.13f*low;m.still=.85f;
    m.expr=ta>=T_PINK&&ta<T_SPEECH?MX_WORRY:ta>=T_TWO?MX_GUILTY:cup>.2f||up>.2f?MX_HAPPY:MX_WORRY;
    m.look_x=-.7f+.4f*cup+.65f*retort;m.look_y=.18f+.5f*low;m.brow_up=.35f*(1-low);m.head_tilt=.08f*low;m.head_dy=.9f*low;m.sweat=.6f*low;
    m.armL=.7f;m.armR=1.2f;
    float hy=-5-3.2f*up+3.5f*low,hx=48-1.5f*cup;
    mayor_near_hand(&m,hx,hy,NULL,NULL);mayor_far_hand(&m,56,hy+1.2f,NULL,NULL);mayor_draw(&m);
    px=mayor_hand_x[1];py=mayor_hand_y[1];
    if(cup>.5f){float sh=fa_beat(ta,T_SHK,T_SHK+.08f,T_SHK+.48f,T_SHK+.7f);wd_quad(px-2.5f,py-2,px+2.5f,py-2,px+1.9f,py+1,px-1.9f,py+1,PAL_PAINT(PAINT_SKY,2),INK);wd_blob_ol(px,py-3,3,2,0,PAL_PAINT(PAINT_BUBBLEGUM,2),INK,WB_SHADE);for(int k=0;k<3;k++)wd_blob(px-1.5f+k*1.5f,py-4-sh*fmodf((ta-T_SHK)*12+k,3),.38f,.38f,0,PAL_WHITE,0);}
    else {float w=up>.5f?10:8,h=up>.5f?10:9;wd_rect(px-w*.5f,py-h+2,w,h,up>.5f?PAL_UI_CREAM:PAL_PAINT(PAINT_CARAMEL,1),INK);if(up>.5f){wd_text(px-w*.43f,py-h+3,"WELCOME",.35f,PAL_PAINT(PAINT_NAVY,1),0);wd_text(px-w*.43f,py-h+6,"SPEECH",.35f,PAL_PAINT(PAINT_NAVY,1),0);}else wd_rect(px-2,py-h+2,4,1.2f,PAL_GRAY_L,INK);}
    /* Table lip behind the raised props; the characters' hands stay above it. */
    cake_table(40,12,ta,slice>.1f);
}

static void crowd_wide(float ta,float eyes){
    Skin cast[]={sk_kevin(),sk_hattie(),sk_bloom(),sk_steamy()};
    static const float xs[]={-74,-52,-22,-63},ys[]={20,20,21,36};
    pa_reset();rig_lod=0;
    for(int i=0;i<4;i++){
        float notice=seg(ta,1.2f+i*1.1f,1.65f+i*1.1f);Pose p;Skin k=cast[i];k.s=.58f;
        pose_rest(&p,xs[i],ys[i]);p.plant=1;p.turn=.56f;p.mshape=MO_FLAT;p.eyes=EY_DOT;p.browL=.2f+.22f*notice;p.browR=.28f+.12f*eyes;
        act_focus(&p,.83f-.3f*notice,.9f-.7f*notice,-.16f-.23f*eyes,1);p.head_tilt=.06f*notice*(i&1?1:-1);p.lean=-.06f*eyes;
        p.armL=.38f;p.armR=.42f;if(i<2){p.armR=.9f;p.elbR=-.5f;p.pawR=PW_HOLD;}
        rig_draw(&k,&p,NULL,102.f+i*4);
        if(i==0){float x=rig_hand_x[1],y=rig_hand_y[1];wd_line(x,y,x+1.2f,y-4.5f,.5f,PAL_PAINT(PAINT_HONEY,1));wd_blob_ol(x+1.2f,y-5.6f,1.1f,1.1f,0,0,PAL_PAINT(PAINT_SKY,2),0);rig_grip(1,0,.65f);}
        if(i==1){float x=rig_hand_x[1],y=rig_hand_y[1];wd_line(x,y,x-3,y-14,.32f,PAL_GRAY_L);wd_blob_ol(x-3,y-18,3.2f,4.2f,0,PAL_PAINT(PAINT_MINT,2),INK,WB_SHADE);rig_grip(1,0,.65f);}
    }
    pa_reset();
}

static float crowd_eyes(float ta) { return ta < T_RIFF ? 0 : seg(ta, T_RIFF, T_SWELL); }


SHOT(a_skull, {
    wd_cam(-14,-20,1.16f);
    night_bandstand(ta);
    possessed(ta, 1.0f);
    sunny_bundle(16,17,ta);
    table_pair(ta);
    crowd_wide(ta, 0);
    /* No artificial gaze wedge: the skull and witness eyelines carry the beat. */
})
SHOT(b_towel, {
    wd_cam(16,4,3.25f);
    night_bandstand(ta);
    sunny_bundle(16,17,ta);
    if (ta >= 7.2f && ta < 7.6f) tk_text_outline((int)wd_sx(10), (int)wd_sy(14), "!", PAL_WHITE, PAL_PAINT(PAINT_NAVY, 1), 1);
})
SHOT(c_pie, {
    wd_cam(29,-11,2.15f);
    night_bandstand(ta);
    possessed(ta, 1.0f);
    table_pair(ta);
    fa_caption("...Pie, sweet pea?",ta,T_PIE,1.8f);
})
SHOT(d_verdict, {
    wd_cam(34,-12,1.95f);
    night_bandstand(ta);
    possessed(ta, 1.0f);
    table_pair(ta);
    if (ta >= T_SIX && ta < T_SALT) verdict("Six.", ta - T_SIX, 136);
    if (ta >= T_SALT && ta < T_SHK) verdict("Needs salt.", ta - T_SALT, 136);
    if (ta >= T_PINK) verdict("Four. Too pink.", ta - T_PINK, 136);
    if (ta >= T_SHK && ta < T_SHK + 0.7f) tk_text_outline(10, 18, "shk-shk-shk", PAL_WHITE, PAL_PAINT(PAINT_GRAPE, 0), 1);
})
SHOT(e_speech, {
    wd_cam(38,-11,2.35f);
    night_bandstand(ta);
    possessed(ta, 1.0f);
    table_pair(ta);
    if (ta >= T_TWO && ta < T_TWO + 1.6f) verdict("Two.", ta - T_TWO, 136);
    fa_caption("...Six. Beat your speech.",ta,T_SIX2,1.4f);
})
SHOT(f_swell, {
    float u = seg(ta, 27, 33);
    wd_cam(lerp(-14,-40,seg(u,.50f,1)),lerp(-20,-36,u),lerp(1.25f,2.65f,u*u));
    night_bandstand(ta);
    possessed(ta, 1.0f);
    table_pair(ta);
    crowd_wide(ta, crowd_eyes(ta));
    if (ta >= T_SWELL + 10 / 30.0f) tk_post_shake(((int)(ta * 30) & 1) ? 1 : -1, 0);
})

/* ---- sound ---------------------------------------------------------------- */
static void babble(double t, float secs, float pitch, float vol) {
    int n = (int)(secs * 7.5f); if (n < 1) n = 1;
    for (int k = 0; k < n; k++) {
        uint32_t h = tk_hash((uint32_t)k * 31u + (uint32_t)(secs * 100) + (uint32_t)pitch);
        tk_note(t + k * secs / n, 0.07, (int)pitch + (int)(h % 5) - 2, TKV_TRI, vol);
        tk_note(t + k * secs / n, 0.05, (int)pitch + 12 + (int)(h % 5) - 2, TKV_SQ12, vol * 0.25f);
    }
}
static void flat(double t, float secs) {   /* the possessed verdict: two flat voices, 8 f apart */
    for (int v = 0; v < 2; v++) { double tt = t + v * 8 / 30.0; int n = (int)(secs * 5) + 1; for (int k = 0; k < n; k++) tk_note(tt + k * secs / n, 0.1, v ? 38 : 41, TKV_TRI, 0.16f); }
}
void tk_music(void) {
    /* the possessed riff: minor, on the ribs, until the silence */
    static const int R[8] = { 76, 75, 72, 75, 76, 79, 75, 72 };
    for (int i = 0; ; i++) { double t = i * 0.22; if (t >= T_SILENCE) break; tk_note(t, 0.18, R[i % 8], TKV_SINE, 0.16f); if (i % 4 == 0) tk_note(t, 0.3, 45, TKV_TRI, 0.12f); }
    babble(T_PIE, 1.4f, 66, 0.22f);
    flat(T_SIX, 0.5f); flat(T_SALT, 0.9f);
    for (int k = 0; k < 3; k++) tk_note(T_SHK + k * 0.2, 0.06, 92, TKV_NOISE, 0.15f);
    flat(T_PINK, 1.2f); flat(T_TWO, 0.5f);
    tk_slide(T_LOWER + 0.4, 1.8, 67, 55, TKV_SINE, 0.08f);       /* lowered, all the way down */
    babble(T_SIX2, 1.3f, 64, 0.2f);
    /* the riff comes back one note at a time, winding up like a music box, faster each note */
    double t = T_RIFF, gap = 0.9;
    for (int i = 0; t < 33.0; i++) { tk_note(t, 0.15, R[i % 8], TKV_SINE, 0.2f); t += gap; gap *= 0.84; if (gap < 0.08) gap = 0.08; }
    tk_slide(T_SWELL, 0.5, 40, 52, TKV_SAW, 0.12f);                /* the ribcage swells */
}

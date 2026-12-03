/* title_3_pre.h - main title "Huggle Up!": the pre-chorus (bars 25-32). Included by title.c after title_kit.h and the sections before it.
 * Every shot is "static void s_NAME(float t, float len)": t = frames since the shot's first frame, len = its length.
 * A beat is 10 frames: every key lands ON its beat (G0 + t is the song frame). Whoever sings on screen sings the lip
 * track (title_lip.h); listeners keep their mouths shut; Sunny never sings. Pip is a child: no red near Pip. */
#include "title_lip.h"
/* ============================================================== PRE-CHORUS (bars 25-32): three knocks */
/* ---- helpers of this section (t3_) ---- */
/* the Wall and its plaza, with the camera height free (the feet stay in frame); shake = a jolt of the camera, world units */
static void t3_wall_base(float t, float cx, float cy, float z, float shake) {
    sky_day(); wd_cam(cx, cy + shake, z);
    ground(PAL_RAMP(RAMP_PEACH, 6), 0); for (int j = 1; j < 7; j++) wd_line(-600, j * 8.0f, 600, j * 8.0f, 0.4f, PAL_RAMP(RAMP_PEACH, 5));
    set_wall(t);
}
/* word() at a text size (1 or 2) */
static void t3_word(const char *w, float sx, float sy, float age, uint8_t c, int scale) {
    if (age < 0 || age > 16) return;
    float s = k_back(age, 0, 5, 2.2f);
    tk_text_outline((int)(sx - tk_text_w(w, scale) * 0.5f), (int)(sy - 4 * scale * s - age * 0.3f), w, c, PAL_PAINT(PAINT_JET, 1), scale);
}
/* a singer's mouth from the lip track at song frame f. Between lines the pose keeps its own mouth */
static void t3_lip(Pose *p, const unsigned char *v, const unsigned char *o, float f, float gain) {
    int lv = lip_shape(v, (int)f);
    if (lv == LV_REST) return;
    act_lip(p, lv, c01(gain * lip_open(o, (int)f)));
}
/* the breath before a line that starts on local frame `at`: shoulders up, the chest fills, the lips part */
static void t3_breath(Pose *p, float t, float at) {
    float b = k_pulse(t, at - 4, 4);
    p->shrugL += 0.6f * b; p->shrugR += 0.6f * b; p->sq *= 1 + 0.03f * b;
    if (t >= at - 2 && t < at) { p->mshape = MO_O; p->mouth = 0.12f; }
}
/* the Mayor's beak on the lead vocal */
static float t3_beak(float t) { return 0.95f * lip_open(LIPO_LEAD, (int)(G0 + t)); }
/* an impact ON frame a: 1 there, then a damped swing (k_spring peaks a frame late) */
static float t3_jolt(float t, float a, float decay, float freq) { float d = t - a; return d < 0 ? 0 : expf(-decay * d) * cosf(freq * d); }
/* a chip of stone or shell: thrown from (x, y) at (vx, vy) units a frame, falling and spinning; gone below floor_y */
static void t3_chip(float x, float y, float vx, float vy, float age, float sz, float floor_y, uint8_t c) {
    if (age < 0) return;
    float px = x + vx * age, py = y + vy * age + 0.06f * age * age, r = age * 0.45f + sz;
    if (py > floor_y) return;
    wd_tri(px + cosf(r) * sz, py + sinf(r) * sz, px + cosf(r + 2.3f) * sz, py + sinf(r + 2.3f) * sz, px + cosf(r + 4.1f) * sz * 0.8f, py + sinf(r + 4.1f) * sz * 0.8f, c);
}
/* the world point (0, 0) lands on screen (sx, sy) at zoom z: a character placed in a perspective picture */
static void t3_place(float sx, float sy, float z) { wd_cam(-(sx - 120) / z, -(sy - 80) / z, z); }

/* P1 960-999: "Knock, knock! (Who's there?)" - at the Wall. Two knocks shake it. The town bounces on; Hattie, nearest the
 * Wall, does a comic's double take, and the turn ripples back down the row on "Who's". The last one looks the wrong way first */
typedef struct { float x, y, off, amp, at, seed; int who; } T3Cit;     /* who: 0 citizen 21, 1 Steamy, 2 citizen 25, 3 Hattie */
static void p1_cit(float t, Pose *p, void *ctx) {
    const T3Cit *c = ctx; pose_rest(p, c->x, c->y);
    int hat = c->who == 3, last = c->who == 0;
    float a = c->at;                                         /* the head lands on a (it leads the body by 3 frames) */
    float tu = k_snap(t, a, 3, 0.15f), on = c01(tu);        /* the body: a .. a + 3 */
    /* the bob: its own phase and size; the two at the back bob less while the brick moves; it stops as they turn */
    float amp = c->amp * ((c->who <= 1 && (t < 5 || (t >= 10 && t < 15))) ? 0.6f : 1.0f) * (1 - c01((t - (a - 3)) / 3));
    float bt = gbeat(t) - c->off;
    if (hat && t >= 1 && t < 5) { bt = gbeat(0) - c->off; p->step = 1; }        /* 961-964: she hitches, frozen on the squash of 960 */
    if (hat && t >= 10) amp = 0;                                                 /* 970: the second knock stops her dead */
    act_bob(p, bt, amp);
    float wrong = last ? k_ease(t, a - 7, a - 5) * (1 - c01((t - (a - 1)) / 2)) : 0;   /* citizen 21: the wrong way first */
    p->turn = lerp(-0.2f, 0.95f, tu) - 0.55f * wrong;
    p->head_dx = 1.5f * on; p->lean = 0.1f * on; p->ears = 1 + 0.15f * on;
    float eyes_on = c01((t - (a - 3)) / 2);                  /* the eyes go first */
    p->look_x = eyes_on - (last ? wrong : 0);
    if (hat && t >= 2 && t < 5) p->look_x = 0.7f;            /* 962: a glance at the Wall ... and back: nothing */
    p->eyes = t >= a - 3 ? EY_WIDE : EY_HAPPY;
    if (hat && t >= 2 && t < 5) p->eyes = EY_DOT;
    if (last && wrong > 0.3f) p->eyes = EY_DOT;
    p->mshape = MO_SMILE; p->mouth = 0;
    /* "(Who's there?)": the gang track from 979; the last one has only just turned and comes in on "there" */
    float sing_at = last ? 30 : 19;
    t3_breath(p, t, sing_at);
    if (t >= sing_at - 1) t3_lip(p, LIPV_GANG, LIPO_GANG, G0 + t, hat ? 1.15f : 1.0f);
    act_hold(p, t, a + 3, c->seed);
    if (t > a + 9 && k_blinks(G0 + t, c->seed) > 0.5f) p->blink = 1;                 /* not right after the turn's own blink */
    if ((c->who == 0 && t >= 33 && t < 36) || (c->who == 1 && t >= 36 && t < 39)) p->blink = 1;
}
/* the lantern string of the plaza is tied to the Wall: each knock runs along it, nearest lantern first */
static void t3_lanterns(float x0, float x1, float y, int n, float sag, float t, float k1, float k2) {
    float px = x0, py = y;
    for (int i = 0; i <= 24; i++) {
        float u = i / 24.0f, xx = lerp(x0, x1, u), dl = (1 - u) * 7;
        float yy = y + sag * 4 * u * (1 - u) + 0.6f * sinf((G0 + t) * 0.05f + u * 6) + 1.2f * u * (1 - u) * 4 * (k_spring(t, k1 + dl, 1, 0.9f, 0.2f) + k_spring(t, k2 + dl, 1, 0.9f, 0.2f));
        wd_line(px, py, xx, yy, 0.5f, PAL_PAINT(PAINT_CHOCOLATE, 1)); px = xx; py = yy;
    }
    static const uint8_t LC[6] = { PAINT_ROSE, PAINT_LEMON, PAINT_MINT, PAINT_SKY, PAINT_TANGERINE, PAINT_LAVENDER };
    for (int i = 0; i < n; i++) {
        float u = (i + 0.5f) / n, dl = (1 - u) * 7;
        float kick = k_spring(t, k1 + dl, 0.45f, 0.75f, 0.13f) + k_spring(t, k2 + dl, 0.45f, 0.75f, 0.13f);
        float sw = 0.12f * sinf((G0 + t) * 0.07f + i * 1.7f) + kick;
        float xx = lerp(x0, x1, u), yy = y + sag * 4 * u * (1 - u) + 0.6f * sinf((G0 + t) * 0.05f + u * 6) + 1.2f * u * (1 - u) * 4 * (k_spring(t, k1 + dl, 1, 0.9f, 0.2f) + k_spring(t, k2 + dl, 1, 0.9f, 0.2f));
        float lx = xx + sinf(sw) * 5, ly = yy + cosf(sw) * 5;
        wd_line(xx, yy, lx, ly - 4, 0.4f, PAL_PAINT(PAINT_CHOCOLATE, 1));
        wd_blob_ol(lx, ly, 5.5f, 6.0f, 0, PAL_PAINT(PAINT_LEMON, 2), PAL_PAINT(PAINT_LEMON, 2), 0);
        wd_blob_ol(lx, ly, 3.2f, 3.8f, sw, PAL_PAINT(LC[i % 6], 2), INK, WB_OUT | WB_SHADE);
        wd_rect(lx - 1.2f, ly - 4.6f, 2.4f, 1.2f, PAL_PAINT(PAINT_CHOCOLATE, 1), 0);
        wd_blob_ol(lx, ly + 0.4f, 1.1f, 1.5f, 0, PAL_WHITE, PAL_WHITE, 0);
    }
}
/* the Wall's end (its thickness), seen from a camera left of it whose eye is at height ey: it recedes toward the eye line.
 * Lit by our daylight, cut in the same courses as the face (P6 shows the same end from straight on) */
static void t3_wall_end_side(float ex, float ey) {
    const float x0 = 112, top = -128, foot = 6, k = 0.74f;                  /* k: how much nearer the far edge is to the eye */
    float xf = ex + (x0 - ex) * k;
    for (int r = 0; r < 14; r++) {
        float y0 = top + 4 + r * 9.5f, y1 = y0 + 9.5f;
        if (r == 13) y1 = foot;
        float f0 = ey + (y0 - ey) * k, f1 = ey + (y1 - ey) * k;
        wd_quad(xf, f0, x0, y0, x0, y1, xf, f1, (r * 5) % 3 ? PAL_RAMP(RAMP_STONE, 5) : PAL_RAMP(RAMP_STONE, 4), 0);
        wd_line(xf, f0, x0, y0, 0.35f, PAL_RAMP(RAMP_STONE, 2));
    }
    wd_quad(xf, ey + (top - ey) * k, x0, top, x0, top + 4, xf, ey + (top + 4 - ey) * k, PAL_RAMP(RAMP_STONE, 4), 0);
    wd_line(xf, ey + (top - ey) * k, xf, ey + (foot - ey) * k, 0.4f, PAL_RAMP(RAMP_STONE, 2));
    wd_line(x0, top, x0, foot, 0.35f, PAL_RAMP(RAMP_STONE, 6));             /* the lit corner */
}
static void s_knock_wall(float t, float len) {
    float d = fmodf(t, 10), k = t < 20 ? t3_jolt(d, 0, 0.3f, 1.3f) : 0;          /* both knocks hit ON their beat */
    t3_wall_base(t, 90, -22, 2.0f, 2.0f * k);
    t3_wall_end_side(90, -22);
    /* the loose brick (a course of the Wall: row 9): pushed out of its place toward us, then back */
    float out = t < 20 ? 3.0f * expf(-0.45f * d) : 0, g = 1 + 0.05f * out;
    wd_rect(128, -38.5f, 15, 8.5f, PAL_RAMP(RAMP_STONE, 1), 0);
    wd_rect(128 - out - 7.5f * (g - 1), -38.5f + 0.4f * out - 4.25f * (g - 1), 15 * g, 8.5f * g, PAL_RAMP(RAMP_STONE, 5), PAL_RAMP(RAMP_STONE, 1));
    for (int i = 0; i < 2; i++) {
        float a = t - i * 10;
        if (a < 0) continue;
        for (int q = 0; q < 6; q++) {                            /* a spray of chips, each its own way */
            float vx = -(0.5f + 0.9f * hashf(q + 10 * i)), vy = -(0.5f + 0.8f * hashf(q + 40 + 10 * i)), sz = 1.3f + 1.1f * hashf(q + 80 + 10 * i);
            t3_chip(127, -34 + (q - 2.5f) * 1.2f, vx, vy, a, sz, 6, q & 1 ? PAL_RAMP(RAMP_STONE, 6) : PAL_RAMP(RAMP_STONE, 5));
        }
        if (a < 8) { float r = 1.5f + 2.5f * a / 8; wd_blob_ol(126 - a * 0.4f, -32 - a * 0.25f, r, r * 0.85f, 0, PAL_RAMP(RAMP_STONE, 6), PAL_RAMP(RAMP_STONE, 4), a < 4 ? WB_OUT : 0); }
    }
    t3_lanterns(0, 112, -56, 6, 5, t, 0, 10);
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    Skin sk[4] = { sk_citizen(21), sk_citizen(25), sk_steamy(), sk_hattie() };
    T3Cit c[4] = { { 43, 6, 0, 1.0f, 24, 21, 0 }, { 82, 7, 0.05f, 1.2f, 19, 25, 2 }, { 62, 12, 0.1f, 0.7f, 21, 7, 1 }, { 101, 13, 0.15f, 0.9f, 15, 3, 3 } };
    for (int i = 0; i < 4; i++) rig_play(&sk[i], p1_cit, &c[i], t, NULL);
    t3_word("KNOCK", wd_sx(124), wd_sy(-44), t, PAL_PAINT(PAINT_MAGENTA, 0), 1);
    t3_word("KNOCK", wd_sx(137), wd_sy(-53), t - 10, PAL_PAINT(PAINT_MAGENTA, 0), 1);
    word("who's", wd_sx(88), wd_sy(-34), t - 20, PAL_PAINT(PAINT_SKY, 0));          /* the gang echo, over the singers */
    word("there?", wd_sx(55), wd_sy(-35), t - 30, PAL_PAINT(PAINT_SKY, 0));
    (void)len;
}

/* P2 1000-1039: "NO-BO-DY!" - the Mayor shoots up into the lens and denies everything: three showman poses, one a beat, each
 * reached ON its beat after its anticipation. On the rest beat he stops dead; the wattle and the hat swing on; only the eyes
 * move, to the Wall */
static void t3_arms_front(Mayor *m, float far, float near) { m->armL = -far; m->armR = near; }   /* front view: the far wing mirrored */
static void p2_mayor(float t, Mayor *m, void *ctx) {
    (void)ctx; float tt = t < 0 ? 0 : t;
    mayor_default(m, 0, 6, 1.5f, G0 + t);
    m->flip = 1; m->front = 1; m->flutter = 0; m->grip = 1;
    m->fan = 1 - 0.55f * k_ease(tt, 2, 8) + 0.25f * k_ease(tt, 18, 21);         /* the display on the pop-in, then folded so the hands read */
    /* NO, on the cut: he has just shot up. Stretched on 1000, the stop on 1001, settled by 1003; the arms overshoot on 1001 */
    float sq = tt < 1 ? 1.12f : tt < 2 ? 0.94f : tt < 3 ? 0.985f : 1.0f;
    if (tt < 1) m->y += 5;
    float far = 1.95f + (tt >= 1 && tt < 4 ? 0.15f * (4 - tt) / 3 : 0), near = far;
    float dy = 0, tilt = 0, hdy = -1, brow = 1, pop = 0.3f;
    m->legL = -2; m->legR = 2;
    /* 1006-1009: in, for the next one */
    float u1 = k_ease(tt, 5, 9);
    far = lerp(far, 1.3f, u1); near = lerp(near, 1.3f, u1); sq = lerp(sq, 0.95f, u1); hdy = lerp(hdy, 0.5f, u1); pop = lerp(pop, 0, u1);
    /* BO (1010): the shrug, palms up, shoulders up, head on one side: "who, me?" */
    float u2 = k_snap(tt, 8, 2, 0.15f);
    far = lerp(far, 0.9f, u2); near = lerp(near, 0.9f, u2); sq = lerp(sq, 1.0f, u2); dy = lerp(dy, -1, u2); tilt = lerp(tilt, 0.22f, u2); hdy = lerp(hdy, -0.5f, u2); pop = lerp(pop, 0.15f, u2);
    /* 1016-1019: the near wing down and back, a crouch */
    float u3 = k_ease(tt, 15, 19);
    near = lerp(near, 0.3f, u3); sq = lerp(sq, 0.93f, u3); dy = lerp(dy, 1.5f, u3); tilt = lerp(tilt, 0, u3); hdy = lerp(hdy, 0.6f, u3);
    /* DY (1020): the thumb up beside his face, the other hand on his hip, chin up into the lens */
    float u4 = k_snap(tt, 18, 2, 0.1f);
    near = lerp(near, 2.5f, u4); far = lerp(far, 0.6f, u4); sq = lerp(sq, 1.04f, u4); dy = lerp(dy, 0, u4); hdy = lerp(hdy, -1, u4); brow = lerp(brow, 0.6f, u4);
    m->expr = tt < 19 ? MX_NEUTRAL : MX_GRIN; m->eye_pop = pop; m->brow_up = brow;
    /* 1022-1029: the showman's shimmy, on the beat ... 1030: a dead stop in the middle of it */
    if (tt >= 22 && tt < 30) m->lean = 0.05f * sinf((tt - 20) * PI / 5) * k_ease(tt, 22, 24);
    if (tt >= 30) {                                                              /* he stops; his wattle, hat and hair do not */
        float d = tt - 30; m->still = 1; m->lean = 0;
        m->wattle += 0.75f * expf(-0.22f * d) * sinf(1.05f * d + 1.3f);
        m->hat_tilt += 0.14f * expf(-0.28f * d) * sinf(0.85f * d + 1.5f);
        m->hair_kick += 1.2f * expf(-0.3f * d) * sinf(1.0f * d + 1.0f);
    }
    m->squash = sq; m->body_dy = dy; m->head_tilt = tilt; m->head_dy = hdy;
    m->mouth = tt < 30 ? t3_beak(t) : 0.55f;
    /* 1034: the eyes, and only the eyes, slide to the Wall. A bead of sweat. 1036: the thumb sinks; he starts to turn */
    if (tt >= 34) { m->expr = MX_GUILTY; m->look_x = 0.9f; m->mouth = 0.1f; m->brow_up = 0.3f; }
    m->sweat = c01((tt - 34) / 3.0f);
    float sink = k_ease(tt, 36, 40);
    near = lerp(near, 1.9f, sink); m->front = 1 - 0.25f * sink;
    float show=k_ease(tt,2,6)*(1-k_ease(tt,24,30));
    m->lean+=.035f*show-.06f*k_pulse(tt,10,7);m->head_dx+=.65f*show;
    m->body_dy+=.6f*k_pulse(tt,10,6);
    t3_arms_front(m,far-.26f*show,near+.12f*show);
}
static void s_nobody(float t, float len) {
    int k = (int)(t / 10); if (k > 3) k = 3;
    static const uint8_t BG[4][2] = { { PAL_PAINT(PAINT_LEMON, 2), PAL_UI_CREAM }, { PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_UI_CREAM },
                                      { PAL_PAINT(PAINT_LEMON, 2), PAL_WHITE }, { PAL_PAINT(PAINT_MINT, 2), PAL_UI_CREAM } };
    burst(120, 70, BG[k][0], BG[k][1], 0.3f * k, 9);
    float punch = t >= 20 && t < 22 ? 1 : t >= 22 ? 1 - k_out(t, 22, 27) : 0;    /* the one camera punch: on DY */
    wd_cam(0, -50, 1.9f + 0.15f * punch);
    if (t < 1) for (int i = 0; i < 6; i++) { int x = 58 + i * 25 + (i > 2 ? 22 : 0); tk_rect(x, 104 + (i * 37) % 30, 2, 40, PAL_WHITE); }   /* he shot up */
    mayor_lod = 1;                                                             /* one detail level for the shot: the punch must not pop lines in and out */
    Mayor m; mayor_solve(p2_mayor, NULL, t, &m);
    m.blink = t >= 25 && t < 28 ? 1 : 0;                                       /* his eyes stay on the lens; one blink inside the shimmy */
    mayor_draw(&m);
    if (t >= 21 && t < 23) tk_star((int)wd_sx(mayor_beak_x), (int)wd_sy(mayor_beak_y) - 2, 4, PAL_WHITE);
    static const char *W[3] = { "NO", "BO", "DY!" }; static const int WXP[3] = { 12, 62, 164 };
    for (int i = 0; i < 3; i++) {
        float b = 10.0f * i; if (t < b - 2) continue;
        float u = i == 0 ? 1 : k_snap(t, b - 2, 2, 0.15f);                     /* each word drops in, landing on its beat */
        tk_text_outline(WXP[i], (int)lerp(-18, 4, u), W[i], PAL_PAINT(PAINT_MAGENTA, 1), PAL_WHITE, 2);
    }
    if (t >= 20 && t < 22) tk_post_shake(0, t < 21 ? 2 : -1);
    (void)len;
}

/* P3 1040-1079: "Knock, knock! (Who's there?)" - the sealed gate. Knock 1 startles Pip into a hop back; knock 2, a flinch;
 * then a brave point at the gate on "Who's", a lean and a stamp on "there?". At the end the Mayor's umbrella pokes in */
static void p3_pip(float t, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, 150, 10); p->turn = 0.8f;
    act_hop(p, t, 4, 6, 6);                                       /* the dip on 1041-1043 is the flinch; in the air 1044-1049 */
    p->x -= 6 * k_ease(t, 4, 10);                                 /* ... backwards, away from the gate. It lands on knock 2 */
    p->armL = 0.9f; p->elbL = -1.0f; p->armR = 0.4f; p->elbR = 0.1f;   /* Mr. Flops held tight */
    p->eyes = EY_WIDE; p->look_x = 1; p->brow = 0.8f;
    p->mshape = MO_GRIN; p->smile = -0.6f; p->mouth = 0;          /* a scared grimace, the mouth shut */
    if (t >= 1 && t < 11) { p->eyes = EY_SHOCK; p->ears += 0.25f; p->smear = 0.5f; }
    float fl = (t >= 11 ? 1 : 0) * (1 - k_ease(t, 14, 18));        /* knock 2: shoulders up, head down, eyes shut, Flops squeezed */
    p->shrugL += 1.2f * fl; p->shrugR += 1.2f * fl; p->head_dy += 1.5f * fl; p->elbL -= 0.4f * fl;
    if (t >= 11 && t < 15) p->eyes = EY_CLOSED;
    /* 1060 "Who's": the point lands. 1070 "there?": a lean in and a stamp */
    float pt = k_snap(t, 17, 3, 0.15f);
    p->armR = lerp(p->armR, 1.75f, pt); p->elbR = lerp(p->elbR, 0.05f, pt);
    if (t >= 17) p->pawR = PW_POINT;
    p->lean = 0.15f * k_snap(t, 27, 3, 0.1f);
    if (t >= 27 && t < 30) p->footR = 1.5f;
    if (t >= 30 && t < 32) p->sq *= 0.97f;
    t3_breath(p, t, 19);
    if (t >= 18) {
        t3_lip(p, LIPV_GANG, LIPO_GANG, G0 + t, 1.0f);
        if (lip_shape(LIPV_GANG, (int)(G0 + t)) == LV_EE) act_say(p, SAY_WIDE, 0.25f + 0.5f * lip_open(LIPO_GANG, (int)(G0 + t)));   /* at his size the EE is a line */
    }
    act_hold(p, t, 30, 3);
    if (t >= 33 && t < 35) p->blink = 1;
    if (t >= 36) { p->look_x = -1; p->look_y = -0.3f; p->eyes = EY_WIDE; p->blink = 0; }   /* 1076: something comes in from the left ... */
    if (t >= 38) { p->look_x = 0; p->look_y = -1; p->head_tilt = -0.12f; p->ears += 0.2f; }   /* 1078: ... and over his head */
    if (t >= 39) { p->look_x = 0.7f; p->look_y = -0.5f; }
}
static void p4_mayor(float t, Mayor *m, void *ctx);
static void umbrella(float hx, float hy, float open, float rot);
#define T3_MX 172.0f                                               /* where the Mayor lands in P4 */
static void s_knock_gate(float t, float len) {
    float d = fmodf(t, 10), k = t < 20 ? t3_jolt(d, 0, 0.3f, 1.3f) : 0;
    t3_wall_base(t, 184, -26 - 6 * k_ease(t, 35, 38), 1.8f, 1.6f * k);              /* 1075: the camera tilts up a little with the Mayor's leap */
    float bump[7]; for (int i = 0; i < 7; i++) { float a = d - (i % 3); bump[i] = t < 20 && a >= 0 ? 4.5f * fabsf(sinf(a * 0.9f)) * expf(-a * 0.35f) : 0; }
    float bulge = t < 20 && d < 2 ? 1 : 0;                         /* the gate bulges toward us on the hit and the frame after */
    gate(200, 1.0f + 0.05f * bulge, bump, t < 20 ? 1.6f * fabsf(k) : 0);
    for (int i = 0; i < 3; i++) { float a = t - 1 - i * 3; if (a >= 0 && a < 12) wd_blob_ol(192 + i * 7, -66 + a * a * 0.09f + a * 0.3f, 0.6f, 0.6f, 0, PAL_RAMP(RAMP_STONE, 6), PAL_RAMP(RAMP_STONE, 6), 0); }
    t3_word("KNOCK", wd_sx(226), wd_sy(-44), t, PAL_PAINT(PAINT_MAGENTA, 0), 1);
    t3_word("KNOCK", wd_sx(226), wd_sy(-56), t - 10, PAL_PAINT(PAINT_MAGENTA, 0), 1);
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    Skin p = sk_pip(); p.s = 0.75f; rig_play(&p, p3_pip, NULL, t, NULL);
    word("who's", wd_sx(141), wd_sy(-26), t - 20, PAL_PAINT(PAINT_SKY, 0));
    word("there?", wd_sx(166), wd_sy(-35), t - 30, PAL_PAINT(PAINT_SKY, 0));
    if (t >= 35) {                                                 /* 1075-1079: the Mayor bounds in over Pip; P4 opens on his landing */
        Mayor m; mayor_play(p4_mayor, NULL, t - 40, &m);
        umbrella(mayor_hand_x[1], mayor_hand_y[1], 0, -0.48f - 0.25f * (40 - t) / 5);
    }
    (void)len;
}

/* P4 1080-1119: "Just the weather!" - a cut-in. The Mayor lands from a skip between the kid and the gate, presents the sky
 * and opens an umbrella on a cloudless day. A wisp from the keyhole politely tips his hat. Only Pip sees it; the Mayor
 * sets his hat straight with his eyes shut and never looks */
static void umbrella(float hx, float hy, float open, float rot) {
    float tx = hx + sinf(rot) * 24, ty = hy - cosf(rot) * 24;
    wd_line(hx, hy + 2, tx, ty, 0.8f, PAL_PAINT(PAINT_CHOCOLATE, 1));
    float w = 4 + 15 * open, h = 12 - 5 * open;
    for (int i = -2; i <= 2; i++) wd_blob_ol(tx + i * w * 0.38f, ty + h * 0.45f, w * 0.26f, h * 0.5f, 0, i & 1 ? PAL_WHITE : PAL_PAINT(PAINT_BUBBLEGUM, 1), INK, WB_OUT);
    wd_blob_ol(tx, ty, w, h, 0, PAL_PAINT(PAINT_BUBBLEGUM, 1), INK, WB_OUT | WB_SHADE);
    for (int i = -1; i <= 1; i++) wd_line(tx + i * w * 0.5f, ty + h * 0.6f, tx, ty - h, 0.4f, PAL_PAINT(PAINT_ROSE, 0));
    wd_blob_ol(tx, ty - h, 1.2f, 1.2f, 0, PAL_PAINT(PAINT_LEMON, 2), INK, WB_OUT);
}
/* the wisp: w 0..1 from the keyhole to the back of his hat brim; its head is the tip that pinches */
#define T3_KEYX 200.0f
#define T3_KEYY -27.0f
static void t3_wisp_at(float w, float *x, float *y) {
    float u = c01(w), v = 1 - u;                                   /* up out of the keyhole, over, and down onto the brim */
    *x = v * v * T3_KEYX + 2 * u * v * 199 + u * u * (T3_MX + 9.5f);
    *y = v * v * T3_KEYY + 2 * u * v * -68 + u * u * -29;
}
static float t3_wisp_w(float t) { return t < 15 ? 0 : t < 34 ? k_ease(t, 15, 30) : 1 - k_out(t, 34, 39); }
static void t3_wisp(float t) {
    float w = t3_wisp_w(t); if (w <= 0.001f || t >= 39) return;
    float th = k_hold(t, 2);                                       /* smoke on twos */
    for (int i = 35; i >= 0; i--) {                               /* from the thin tail at the keyhole to the head: one unbroken stroke */
        float u = w - i * 0.0225f; if (u < 0) continue;
        float x, y; t3_wisp_at(u, &x, &y);
        float f = i / 35.0f, r = 2.4f * (1 - f) + 0.75f * f;
        x += (0.3f + 1.4f * f) * sinf(th * 0.45f + i * 0.7f); y += 0.7f * f * cosf(th * 0.35f + i * 0.8f);
        uint8_t c = f < 0.25f ? PAL_PAINT(PAINT_GRAPE, 2) : f < 0.6f ? PAL_PAINT(PAINT_LAVENDER, 1) : PAL_PAINT(PAINT_LAVENDER, 2);
        wd_blob_ol(x, y, r, r * 0.8f, 0, c, PAL_PAINT(PAINT_GRAPE, 1), i < 2 ? WB_OUT : 0);
    }
}
/* the tip: three little fingers to pinch with. Drawn after the Mayor, so they close ON the brim */
static void t3_wisp_tip(float t) {
    float w = t3_wisp_w(t); if (w <= 0.6f || t >= 39) return;
    float hx, hy; t3_wisp_at(w, &hx, &hy);
    float pinch = t >= 30 && t < 34 ? 1 : 0;
    for (int q = -1; q <= 1; q++) wd_blob_ol(hx - 2.0f + q * 0.4f * (1 - pinch), hy + 1.6f + q * (1.2f - 0.7f * pinch), 0.8f, 0.75f, 0, PAL_PAINT(PAINT_GRAPE, 2), PAL_PAINT(PAINT_GRAPE, 1), WB_OUT);
}
static void p4_mayor(float t, Mayor *m, void *ctx) {
    (void)ctx; float tt = t;
    mayor_default(m, T3_MX, 12, 0.95f, G0 + t);
    m->flip = -1; m->flutter = 0; m->fan = 0.4f; m->brow_up = 0.6f; m->look_x = -0.3f;
    /* the bound in, seen at the end of P3 (1075-1079): from off the left, clear over Pip's ears, landing on 1080 */
    if (tt < 0) { float u = c01((tt + 5) / 5); m->x = lerp(T3_MX - 64, T3_MX, u); m->y -= 34 * 4 * u * (1 - u); m->footR = 2.5f * (1 - u); m->footL = 1.5f;
                  m->squash = 1.06f; m->armL = -1.2f; }
    float land = tt < 0 ? 0 : tt < 2 ? 1 : 1 - k_ease(tt, 2, 6);
    m->squash = 1 - 0.1f * land; m->body_dy = 1.5f * land;
    m->expr = MX_HAPPY; m->armR = 1.0f; m->armL = 0.45f;
    /* 1085 "the": the far hand goes up to present the sky, palm up. He fusses: it never quite rests */
    float pres = k_snap(tt, 3, 2, 0.15f) * (1 - k_ease(tt, 26, 31));
    m->armL=lerp(.45f,-2.18f,pres)+.06f*sinf(tt*.31f)*k_drift(tt,6,10);m->grip=.6f*pres;
    m->legL=-.9f;m->legR=.9f;m->lean=-.055f*pres;m->front=.22f*pres;   /* up and back: behold */
    if (tt >= 4 && tt < 9) m->expr = MX_SMUG;
    /* 1086-1087: the umbrella dips, the knees dip ... 1090 "wea-": FWUMP, a stretch, eyes shut in bliss */
    float dip = k_pulse(tt, 5, 4);
    m->armR -= 0.2f * dip; m->body_dy += 1.2f * dip;
    float snap = k_snap(tt, 8, 2, 0.25f);
    m->squash *= 1 + 0.06f * c01(snap) * (1 - 0.5f * k_ease(tt, 12, 20));
    m->armR += 0.25f * c01(snap);
    m->mouth = tt < 30 ? t3_beak(t) : 0;
    /* 1110 the wisp pinches the brim; 1112 it tips the hat forward; 1113 lets go and the hat swings back */
    float tip = tt >= 32 ? (tt < 33 ? 0.35f : 0.35f * expf(-0.35f * (tt - 33)) * cosf(0.9f * (tt - 33))) : tt >= 30 ? 0.06f * (tt - 30) : 0;
    /* 1114-1117: without looking, eyes shut and smiling, he sets it straight with his far hand, and a small nod */
    m->hat_tilt = tip * (1 - 0.8f * k_ease(tt, 35, 37));
    m->head_tilt = 0.1f * k_pulse(tt, 35, 4);
    if (tt >= 34 && tt < 38) { m->aim[0] = 1; m->aim_x[0] = m->x + 8 * m->s; m->aim_y[0] = m->y - 42 * m->s; }   /* the far hand on the brim */
}
static void p4_pip(float t, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, 136, 10); p->turn = 0.6f;
    act_idle(p, G0 + t, 5, 0.6f);
    p->armL = 0.9f; p->elbL = -1.0f;
    /* carried over from P3: still pointing; the Mayor lands right in front of the finger */
    float down = k_ease(t, 5, 11);
    p->armR = lerp(1.75f, 0.4f, down); p->elbR = 0.05f; if (t < 8) p->pawR = PW_POINT;
    p->eyes = EY_WIDE; p->mshape = MO_GRIN; p->smile = 0.2f; p->mouth = 0;
    /* 1081-1083: the head whips up to him */
    float up = k_snap(t, 0, 3, 0.15f);
    p->head_tilt = -0.18f * up; p->look_x = lerp(0.7f, 0.6f, c01(up)); p->look_y = lerp(-0.5f, -0.6f, c01(up)); p->brow = 0.6f;
    /* 1093-1096: up at the canopy. Deadpan */
    float can = k_ease(t, 13, 16);
    if (t >= 13) { p->eyes = EY_DOT; p->mshape = MO_FLAT; p->smile = 0; p->look_x = lerp(0.6f, 0.1f, can); p->look_y = -1; p->head_tilt = -0.25f * can; p->ears = 1 - 0.3f * can; }
    /* 1098-1109: the eyes follow the wisp's tip; a silent "o" from 1104 */
    if (t >= 18 && t < 32) {
        float wx, wy; t3_wisp_at(t3_wisp_w(t), &wx, &wy);
        float dx = wx - (p->x + 1), dy = wy - (p->y - 18), dl = sqrtf(dx * dx + dy * dy) + 0.01f;
        p->look_x = fmaxf(-1, fminf(1, 1.3f * dx / dl)); p->look_y = fmaxf(-1, fminf(1, 1.3f * dy / dl));
        p->ears = lerp(0.7f, 1.1f, k_ease(t, 18, 22)); p->head_tilt = -0.18f;
        if (t >= 24) { p->mshape = MO_O; p->mouth = 0.25f; }
    }
    /* 1112: wide. A dash to the Mayor, and the free paw tugs at his sleeve: "Mister!" (he never looks) */
    if (t >= 32) { p->eyes = EY_WIDE; p->look_x = 0.8f; p->look_y = -0.7f; p->mshape = MO_O; p->mouth = 0.3f; p->ears = 1.15f; p->head_tilt = -0.15f; }
    if (t >= 31) { act_walk_to(p, t, 32, 35, 136, 142, 2); p->step = 1; }
    float tug = k_snap(t, 34, 2, 0.15f);
    p->armR = lerp(p->armR, 1.62f, tug) + 0.14f * (t >= 37 ? sinf((t - 37) * 1.7f) : 0); p->elbR = lerp(p->elbR, -0.1f, tug);
    p->lean += 0.12f * tug;
    if (t >= 35) p->pawR = PW_FIST;
    if (t >= 30 && t < 36) p->blink = 0;                                       /* no idle blink at the moment Pip sees it */
}
static void s_weather(float t, float len) {
    t3_wall_base(t, 170, -21, 2.2f, 0);
    gate(200, 1.0f, NULL, 0);
    t3_wisp(t);
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    Skin p = sk_pip(); p.s = 0.75f; rig_play(&p, p4_pip, NULL, t, NULL);
    /* the Mayor on twos, except the flourish and the snap (1083-1092) and the hat (1110-1116) */
    float th = (t >= 3 && t < 13) || (t >= 30 && t < 37) ? t : k_hold(t, 2);         /* ones for the flourish (lands 1085), the snap and the hat */
    Mayor m; mayor_play(p4_mayor, NULL, th, &m);
    float open = k_snap(th, 8, 2, 0.25f);                                        /* full on 1090, over on 1091, settled by 1094 */
    float rot = -0.48f + 0.3f * k_pulse(th, 20, 9) - 0.04f * k_pulse(th, 5, 4) + 0.06f * t3_jolt(th, 37, 0.3f, 1.2f) * (t >= 37);
    umbrella(mayor_hand_x[1], mayor_hand_y[1], open, rot);
    t3_wisp_tip(t);
    t3_word("FWUMP", wd_sx(150), wd_sy(-46), t - 10, PAL_PAINT(PAINT_MAGENTA, 0), 1);
    (void)len;
}

/* P5 1120-1159: "Knock-knock-knock-knock!" - the third knock comes from inside the egg. Four cuts, one a knock, each closer.
 * The crack is born on the first knock and grows one step a knock; each knock kicks the egg up off its towel */
/* the egg's crack, as set_egg draws it, but growing in from the shell's right edge: crack 0.75 is the same line as
 * set_egg's 0.75 (edge to edge but for a margin), which P7 and P8 carry on from */
static void t3_egg_crack(float cx, float cy, float r, float rot, float crack) {
    if (crack <= 0) return;
    float pcx = wd_sx(cx), pcy = wd_sy(cy), R = r * wd_z, cs = cosf(rot), sn = sinf(rot);
    float hi = 0.9f * R, lo = R * (0.9f - 2.4f * crack);
    for (int y = (int)(pcy - R * 2.6f); y <= (int)(pcy + 2); y++)
        for (int x = (int)(pcx - R * 1.6f); x <= (int)(pcx + R * 1.6f); x++) {
            if ((unsigned)x >= TW || (unsigned)y >= TH) continue;
            float dx = x + 0.5f - pcx, dy = y + 0.5f - pcy, lx = dx * cs + dy * sn, ly = -dx * sn + dy * cs;
            float v = -(ly + R * 1.15f) / (R * 1.15f), half = R * (1.0f - 0.16f * v) * sqrtf(fmaxf(0, 1 - v * v));
            if (fabsf(lx) >= half - 0.3f || lx < lo || lx > hi) continue;
            float zz = fmodf(fabsf(lx / R * 6 + 10), 2.0f), zig = 0.08f + (zz < 1 ? zz : 2 - zz) * 0.14f;
            if (fabsf(v - zig) < 0.035f + 0.01f * crack) tk_fb[y][x] = PAL_PAINT(PAINT_CHOCOLATE, 0);
        }
}
static void t3_egg_towel(float t, float rot, float crack, float r, float lift, float land, uint8_t shade) {
    wd_blob_ol(0, 10.5f, 30 - 3 * c01(lift / 2.5f), 4.5f, 0, shade, shade, 0);          /* a soft contact shadow: it sits on something */
    float ry = 6 - land;
    wd_blob_ol(0, 8, 24, ry, 0, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 1), WB_OUT | WB_SHADE);
    for (int i = -3; i <= 3; i++) wd_line(i * 6, 8 - ry * 0.67f, i * 6.5f, 8 + ry * 0.67f, 0.5f, PAL_PAINT(PAINT_ROSE, 2));
    set_egg(0, 6 - lift, r, rot, 0, G0 + t);
    t3_egg_crack(0, 6 - lift, r, rot, crack);
}
static void s_knock_egg(float t, float len) {
    int k = (int)((G0 - 1120) / 10 + 0.5f); if (k > 3) k = 3;
    static const uint8_t BG[4][2] = { { PAL_RAMP(RAMP_PEACH, 7), PAL_RAMP(RAMP_PEACH, 6) }, { PAL_RAMP(RAMP_PASTEL_PINK, 7), PAL_RAMP(RAMP_PASTEL_PINK, 6) }, { PAL_PAINT(PAINT_LEMON, 2), PAL_UI_CREAM }, { PAL_WHITE, PAL_PAINT(PAINT_LEMON, 2) } };
    static const uint8_t SH[4] = { PAL_RAMP(RAMP_PEACH, 5), PAL_RAMP(RAMP_PASTEL_PINK, 5), PAL_PAINT(PAINT_LEMON, 1), PAL_PAINT(PAINT_LEMON, 1) };
    burst(120, 90, BG[k][0], BG[k][1], 0.2f * k + t * 0.01f, 10);
    float side = k & 1 ? -1.0f : 1.0f;
    float lift = t < 3 ? 2.5f * (1 - t / 3) * (1 - t / 3) : 0, land = t >= 3 && t < 5 ? 1 : 0;
    float tilt = 0.12f * side * t3_jolt(t, 0, 0.25f, 1.2f);
    float crack = 0.15f + 0.2f * k, r = 17;
    float cy = k == 3 ? -16.5f : -16 - k * 2.5f;                 /* the last one is centred on the crack line */
    wd_cam(0, cy - 1.0f * t3_jolt(t, 0, 0.35f, 1.3f), 1.5f + k * 0.55f);
    t3_egg_towel(t, tilt, crack, r, lift, land, SH[k]);
    /* the chip this knock breaks off: from the end of the crack, out and down */
    { float tip = r * (0.9f - 2.4f * crack), cyl = 6 - lift - 1.15f * r * 1.15f;          /* the chip leaves from the crack's growing tip */
      t3_chip(tip, cyl, side * 0.55f, -0.5f, t, 1.2f, 40, PAL_PAINT(PAINT_BONE, 2)); }
    { static const int KX[4] = { 46, -48, 70, -72 }, KY[4] = { 30, 32, 22, 20 };          /* clear of the shell's outline */
      t3_word("KNOCK", 120 + KX[k], KY[k], t, PAL_PAINT(PAINT_MAGENTA, 0), k < 2 ? 1 : 2); }
    if (t < 2) tk_post_shake(k & 1 ? 2 : -2, 0);
    (void)len;
}

/* P6 1160-1199: "(Who's there? Who's there?)" - the scope of the Wall. A long lens hangs just above its crest: the Wall comes
 * out of the bottom of the frame and runs, dead straight, to the vanishing point on the horizon. It divides everything: our
 * day on the left, their red dusk on the right; its two faces lean in to the crest, ours in daylight, theirs lit red. Both
 * sides stand at its foot and listen, smaller further down. Theirs do what ours do exactly 8 frames later (the show's
 * rule). On "Who's" a paw goes flat on our face, and 8 frames later a paw lands on theirs. Then a knock comes from behind
 * OUR side: ours freeze, theirs do not hear it, and the mirror breaks */
static uint8_t g_half[TH][TW];
/* the picture: X across (- ours, + theirs), H up, D away from us; one horizon, one vanishing point (120, T3_HZ) */
#define T3_HZ 40.0f        /* the horizon */
#define T3_F 300.0f        /* a long lens: screen px per world unit at one unit of depth */
#define T3_EYE 76.0f       /* the camera's height: just above the crest */
#define T3_WH 70.0f        /* the Wall: over twice Sunny's height, */
#define T3_WB 18.0f        /* its half thickness at the foot, */
#define T3_WT 0.18f        /* and at the coping (it is battered: the faces lean in to the crest) */
static float t3_gx(float X, float D) { return 120 + T3_F * X / D; }
static float t3_gy(float H, float D) { return T3_HZ + T3_F * (T3_EYE - H) / D; }
static float t3_zoom_at(float fy) { return (fy - T3_HZ) / T3_EYE; }       /* the zoom of someone whose feet are on row fy */
/* the Wall under a screen point: 0 none; else its height h and depth d there, face -1 ours, +1 theirs, 0 the coping */
static int t3_wall_at(float x, float y, float *h, float *d, int *face) {
    float b = y - T3_HZ, a = x - 120, aa = fabsf(a);
    if (b <= 0.05f || aa > T3_WB * b / T3_EYE) return 0;
    if (aa <= T3_WT * b / (T3_EYE - T3_WH)) { *h = T3_WH; *d = T3_F * (T3_EYE - T3_WH) / b; *face = 0; return 1; }
    float hh = (aa * T3_EYE - b * T3_WB) / (aa - b * (T3_WB - T3_WT) / T3_WH);
    *h = hh; *d = T3_F * (T3_EYE - hh) / b; *face = a < 0 ? -1 : 1; return 1;
}
/* which brick: courses 7 high, bricks 18 long, every other course offset by half */
static int t3_brick(float h, float d, int face) { int k = (int)(h / 7.0f); return face == 0 ? (int)(d / 18) * 64 : k * 4096 + (int)(d / 18 + (k & 1) * 0.5f) * 2; }
/* the Wall, drawn down from the vanishing point to row ymax (the wipe) */
static void t3_wall_long(float ymax) {
    for (int y = (int)T3_HZ + 1; y < TH && y < ymax; y++) {
        float b = y + 0.5f - T3_HZ, hw = T3_WB * b / T3_EYE + 1;
        for (int x = (int)(120 - hw); x <= (int)(120 + hw); x++) {
            if ((unsigned)x >= TW) continue;
            float h, d; int f;
            if (!t3_wall_at(x + 0.5f, y + 0.5f, &h, &d, &f)) continue;
            int key = t3_brick(h, d, f), edge = 0;
            float h2, d2; int f2;                                               /* mortar where it can be seen: the brick above or inward differs */
            if (t3_wall_at(x + 0.5f, y - 0.5f, &h2, &d2, &f2) && f2 == f && t3_brick(h2, d2, f2) != key && fabsf(h2 - h) < 2.6f && fabsf(d2 - d) < 9) edge = 1;
            int xi = f < 0 ? x + 1 : x - 1;
            if (f != 0 && t3_wall_at(xi + 0.5f, y + 0.5f, &h2, &d2, &f2) && f2 == f && t3_brick(h2, d2, f2) != key && fabsf(d2 - d) < 9 && fabsf(h2 - h) < 2.6f) edge = 1;
            int rib = f != 0 && t3_wall_at(xi + 0.5f, y + 0.5f, &h2, &d2, &f2) && f2 == f && (int)(d2 / 54) != (int)(d / 54) && d < 900;   /* a pier every 3 bricks, foot to crest: how high it is */
            uint32_t hs = tk_hash((uint32_t)key * 2654435761u + (f < 0 ? 7 : 3));
            int far = d > 1400 ? 2 : d > 700 ? 1 : 0, dith = ((x + y) & 1), odd = (int)(h / 7.0f) & 1;   /* odd: the courses in two tones */
            uint8_t c;
            if (f < 0) {                                                        /* ours: in the day */
                c = hs % 9 == 0 ? PAL_RAMP(RAMP_STONE, 5) : PAL_RAMP(RAMP_STONE, 6);
                if ((edge && far < 2) || rib) c = PAL_RAMP(RAMP_STONE, 4);
                (void)odd;
                if (h < 6 && dith) c = PAL_RAMP(RAMP_STONE, 4);                 /* the foot, in its own shade */
                if (far == 2 || (far == 1 && dith)) c = PAL_RAMP(RAMP_STONE, 6);
            } else if (f > 0) {                                                 /* theirs: lit red */
                c = hs % 6 == 0 ? PAL_PAINT(PAINT_CHERRY, 0) : PAL_RAMP(RAMP_STONE, 2);
                if ((edge && far < 2) || rib) c = PAL_RAMP(RAMP_STONE, 1);
                if (h < 5 && dith) c = PAL_PAINT(PAINT_JET, 2);
                if (far == 2 || (far == 1 && dith)) c = PAL_PAINT(PAINT_CHERRY, 0);
            } else {                                                            /* the coping, lit from the sky */
                c = edge ? PAL_RAMP(RAMP_STONE, 6) : PAL_RAMP(RAMP_STONE, 7);
            }
            tk_fb[y][x] = c;
        }
    }
    /* the crest's two edges and the two feet, as lines: they all meet at the vanishing point */
    for (int y = (int)T3_HZ + 1; y < TH && y < ymax; y++) {
        float b = y + 0.5f - T3_HZ;
        int xc = (int)(T3_WT * b / (T3_EYE - T3_WH) + 0.5f), xf = (int)(T3_WB * b / T3_EYE);
        { tk_px(120 - xc - 1, y, PAL_RAMP(RAMP_STONE, 3)); tk_px(120 + xc + 1, y, PAL_RAMP(RAMP_STONE, 1)); }
        { tk_px(120 - xf, y, PAL_RAMP(RAMP_STONE, 2)); tk_px(120 + xf, y, PAL_PAINT(PAINT_JET, 2)); }
    }
}
/* their fires backlight a silhouette: after it is drawn, its outer edge and top catch a red rim (the rig gives a pure
 * silhouette no light of its own) */
static uint8_t t3_snap[TH][TW];
static void t3_rim_after(int side, uint8_t c) {
    for (int y = 1; y < TH; y++) for (int x = 1; x < TW - 1; x++) {
        if (tk_fb[y][x] != PAL_PAINT(PAINT_JET, 1) || t3_snap[y][x] == tk_fb[y][x]) continue;
        int xo = x + side;
        if (tk_fb[y][xo] == t3_snap[y][xo] || tk_fb[y - 1][x] == t3_snap[y - 1][x]) tk_fb[y][x] = c;
    }
}
static float t3_build_y = TH;                                                  /* the wipe: the Wall (and its shadow) is there above this row */
/* one side's world, drawn on the whole frame: side -1 ours (day), +1 theirs (red dusk) */
static void t3_side(float t, int side) {
    float s = (float)side;
    if (side < 0) sky_day();
    else { const uint8_t g[4] = { PAL_PAINT(PAINT_JET, 2), PAL_PAINT(PAINT_BLOOD, 0), PAL_PAINT(PAINT_CHERRY, 0), PAL_PAINT(PAINT_CHERRY, 1) }; tk_vgrad(0, 0, TW, (int)T3_HZ, g, 4); }
    int hz = (int)T3_HZ;
    if (side < 0) {                                                            /* far away: soft hills and the pastel town */
        for (int i = 0; i < 5; i++) tk_ellipse(6 + i * 22, hz + 1, 20 - i * 2, 6 - i / 2, PAL_RAMP(RAMP_GRASS, 6));
        static const uint8_t RC[4] = { PAINT_ROSE, PAINT_TEAL, PAINT_GRAPE, PAINT_CHERRY }, WC[4] = { PAINT_LEMON, PAINT_MINT, PAINT_PEACH, PAINT_SKY };
        for (int i = 0; i < 4; i++) { int x = 12 + i * 22, w = 8 - i * 2, h = 5 - i; tk_rect(x, hz - h, w, h, PAL_PAINT(WC[i], 2)); tk_tri(x - 1, hz - h, x + w, hz - h, x + w / 2, hz - h - w / 2 - 1, PAL_PAINT(RC[i], 1)); }
        for (int i = 0; i < 2; i++) cloud(fmodf(26 + i * 50 + (G0 + t) * 0.12f, 130) - 10, 10 + i * 12, 0.6f - 0.2f * i, PAL_WHITE);
    } else {                                                                   /* their town: black roofs and spires, lit windows */
        tk_rect(124, hz - 3, 116, 3, PAL_PAINT(PAINT_CHERRY, 0));
        for (int i = 0; i < 8; i++) {
            int x = 128 + i * 14 - (i & 1) * 3, w = 5 + (i * 5) % 5, h = 4 + (i * 7) % 6 + i / 2;
            tk_rect(x, hz - h, w, h, PAL_PAINT(PAINT_JET, 1)); tk_tri(x - 1, hz - h, x + w + 1, hz - h, x + w / 2, hz - h - 4 - (i % 3) * 3, PAL_PAINT(PAINT_JET, 1));
            if ((i * 3) % 4) tk_px(x + w / 2, hz - h + 2, PAL_PAINT(PAINT_HELLFIRE, 2));
        }
    }
    /* the ground: paving that runs with the Wall to the vanishing point, its joints closer together with distance */
    for (int y = hz; y < TH; y++) {
        float b = y + 0.5f - T3_HZ, d = T3_F * T3_EYE / b, px = d / T3_F, fd = d / 110 - floorf(d / 110), pd = d * d / (T3_F * T3_EYE) / 110;
        for (int x = 0; x < TW; x++) {
            float X = (x + 0.5f - 120) * px, fx = X / 36 - floorf(X / 36);
            int line = d < 1500 && (fx < px / 36 || (pd < 0.35f && fd < pd));
            int haze = d > 2200 ? 2 : d > 1100 ? 1 : 0, dith = (x + y) & 1;
            uint8_t c;
            if (side < 0) { c = line ? PAL_RAMP(RAMP_PEACH, 5) : PAL_RAMP(RAMP_PEACH, 6); if (haze == 2 || (haze == 1 && dith)) c = PAL_RAMP(RAMP_PEACH, 7); }
            else {
                c = line ? PAL_PAINT(PAINT_CHERRY, 0) : (dith && b > 30 ? PAL_PAINT(PAINT_CHERRY, 0) : PAL_PAINT(PAINT_BLOOD, 1));
                if (line && dith) c = PAL_PAINT(PAINT_BLOOD, 1);
                if (y < t3_build_y && X > 0 && X < T3_WB + 0.75f * T3_WH && (dith || X < T3_WB + 0.6f * T3_WH)) c = PAL_PAINT(PAINT_BLOOD, 0);   /* they live in the Wall's shadow */
                if (haze == 2 || (haze == 1 && dith)) c = PAL_PAINT(PAINT_CHERRY, 0);
            }
            tk_fb[y][x] = c;
        }
    }
    /* a row of posts along the Wall: lanterns on ours, spikes with embers on theirs */
    wd_cam(120, 80, 1);                                                        /* world = screen for the pictures below */
    for (int i = 9; i >= 0; i--) {
        float D = 180 * powf(1.33f, (float)i), X = s * 70, x = t3_gx(X, D), yb = t3_gy(0, D), yt = t3_gy(30, D), w = T3_F / D;
        wd_blob_ol(x, yb, 2.2f * w, 0.7f * w, 0, side < 0 ? PAL_RAMP(RAMP_PEACH, 5) : PAL_PAINT(PAINT_JET, 2), 0, 0);
        if (side < 0) {
            wd_line(x, yb, x, yt, 0.9f * w, PAL_PAINT(PAINT_CHOCOLATE, 1));
            static const uint8_t LC[4] = { PAINT_ROSE, PAINT_LEMON, PAINT_MINT, PAINT_SKY };
            wd_line(x, yt, x + 2.2f * w, yt + 0.8f * w, 0.5f * w, PAL_PAINT(PAINT_CHOCOLATE, 1));
            wd_blob_ol(x + 2.2f * w, yt + 3.4f * w, 2.0f * w, 2.4f * w, 0, PAL_PAINT(LC[i % 4], 2), INK, w > 0.9f ? WB_OUT : 0);
        } else {
            wd_line(x, yb, x, yt + 3 * w, 1.1f * w, PAL_PAINT(PAINT_JET, 1));
            wd_tri(x - 1.4f * w, yt + 3 * w, x + 1.4f * w, yt + 3 * w, x, yt - 2 * w, PAL_PAINT(PAINT_JET, 1));
            if (fmodf(G0 + t + i * 11, 37) > 3) wd_blob_ol(x, yt + 0.5f * w, 0.9f * w + 0.3f, 0.9f * w + 0.3f, 0, PAL_PAINT(PAINT_HELLFIRE, 2), PAL_PAINT(PAINT_HELLFIRE, 2), 0);
        }
    }
    if (side > 0) for (uint32_t i = 0; i < 14; i++) {                          /* embers, drifting up out of their side */
        float y = fmodf(hashf(i) * 160 - (G0 + t) * (0.35f + 0.5f * hashf(i + 5)) + 1600, 160);
        tk_px(124 + (int)(hashf(i + 20) * 116), (int)y, PAL_PAINT(PAINT_HELLFIRE, 2));
    }
}
typedef struct { float dir, lag, front, seed; } T3Ear;
static void p6_listen(float t, Pose *p, void *ctx) {
    const T3Ear *c = ctx; float d = c->dir, tt = t - c->lag;
    pose_rest(p, 0, 0); p->turn = 0.9f * d;
    /* 1160: listening already, a paw raised by the ear, lids half down. 1170: deeper. 1180 (the front pair): head and paw to the bricks */
    float deep = k_snap(tt, 7, 3, 0.1f), press = c->front > 0 ? k_snap(tt, 17, 3, 0.1f) : 0;
    float lean = c->front > 0 ? 0.2f + 0.08f * deep - 0.06f * c01(press) : 0.12f + 0.06f * deep;
    p->lean = d * lean; p->head_tilt = d * (0.16f + 0.08f * deep + 0.1f * c01(press)); p->head_dx = d * (1.2f + 0.6f * deep + 1.6f * press);
    /* the near paw (toward us) cups the ear; on "Who's" the far paw, the one toward the Wall, goes flat on the bricks */
    float cup = 1 - 0.35f * c01(press), *na = d > 0 ? &p->armL : &p->armR, *ne = d > 0 ? &p->elbL : &p->elbR, *fa = d > 0 ? &p->armR : &p->armL, *fe = d > 0 ? &p->elbR : &p->elbL;
    *na = lerp(0.4f, 2.45f, cup); *ne = lerp(0, 1.95f, cup);
    *fa = lerp(0.5f, 1.45f, press); *fe = lerp(0.1f, 0.2f, press);
    if (press > 0.5f) { if (d > 0) p->pawR = PW_SPREAD; else p->pawL = PW_SPREAD; }
    p->eyes = EY_DOT; p->look_x = d; p->look_y = 0.2f; p->brow = 0.5f; p->mshape = MO_FLAT; p->mouth = 0;
    p->lid = 0.35f + 0.15f * c01(press);                                       /* concentrating: the lids half down */
    p->ears = 1 - 0.12f * deep - 0.25f * k_pulse(tt, 25, 4) * (c->front > 0);    /* 1185: one twitch */
    act_hold(p, t, c->lag + (c->front > 0 ? 20 : 10), c->seed);
    /* 1190: the knock, behind OUR side. Ours freeze, eyes open. Theirs do not hear it: they go on listening (the mirror breaks) */
    if (d > 0 && t >= 30) { p->eyes = EY_WIDE; p->lid = 0; p->look_x = d * 0.6f; }
    if (k_blinks(G0 + t, c->seed) > 0.5f && (d < 0 || t < 29)) p->blink = 1;
}
static void p6_sunny(float t, Pose *p, void *ctx) {
    p6_listen(t, p, ctx);
    p->ears -= 0.45f * k_pulse(t, 32, 4);                                      /* 1192: her ears flick back. Behind us? */
    float wh = k_ease(t, 36, 39);                                         /* torso finishes before the cut */
    p->turn = lerp(0.9f, -0.9f, wh);
    float glance=k_ease(t,31,34), head=k_ease(t,33,38);
    act_focus(p,lerp(0.90f,-0.90f,head),lerp(0.85f,-1,glance),0.05f,1);
    p->head_tilt=lerp(p->head_tilt,-0.08f,head);
    if (t >= 35) { p->eyes = EY_SHOCK; p->lid = 0; }            /* the eyes first; one blink, mid-whip (not the rig's three) */
    p->blink = t >= 37 && t < 38 ? 1 : t >= 30 ? 0 : p->blink;
    p->mshape = MO_FLAT; p->mouth = 0;                                         /* Sunny never sings */
}
static void p6_nana(float t, Pose *p, void *ctx) {
    p6_listen(t, p, ctx);
    p->eyes = t >= 30 ? EY_WIDE : EY_HAPPY;
    p->mshape = MO_SMILE; p->mouth = 0;
    t3_lip(p, LIPV_GANG, LIPO_GANG, G0 + t, 1.0f);                             /* Nana sings the gang's "Who's there?" */
}
/* a listener standing on the ground X units from the Wall's centre line, feet on screen row fy */
static void t3_stand(float X, float fy) { float z = t3_zoom_at(fy); t3_place(120 + X * z, fy, z); }
static void s_split_listen(float t, float len) {
    T3Ear su = { 1, 0, 1, 31 }, na = { 1, 3, 0, 32 }, sa = { -1, 8, 1, 41 }, sb = { -1, 11, 0, 42 };
    /* the wipe: the Wall runs out of the vanishing point toward us, its shadow with it, and reaches the bottom of the frame on 1163 */
    float bu = c01((t + 1) / 4.0f);
    t3_build_y = T3_HZ + 1 + 120 * bu * bu;
    t3_side(t, 1);                                                             /* theirs, then ours; the halves meet under the Wall */
    memcpy(g_half, tk_fb, sizeof g_half);
    t3_side(t, -1);
    for (int y = 0; y < TH; y++) memcpy(&tk_fb[y][TW / 2], &g_half[y][TW / 2], TW / 2);
    t3_wall_long(t3_build_y);
    /* the four listeners at its foot, the back pair further down the Wall and smaller. Their fires backlight theirs */
    const float XB = 28, FB = 100, FF = 154;
    rig_lod = 1;
    rig_shadow = PAL_PAINT(PAINT_JET, 2);
    memcpy(t3_snap, tk_fb, sizeof t3_snap);
    { Skin b = sk_shade(44); b.kind = SK_BEAR; b.s = 0.95f; t3_stand(XB, FB); rig_play(&b, p6_listen, &sb, t, NULL); }
    t3_rim_after(1, PAL_PAINT(PAINT_CHERRY, 1));
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    { Skin b = sk_nana(); t3_stand(-XB, FB); rig_play(&b, p6_nana, &na, t, NULL); }
    rig_shadow = PAL_PAINT(PAINT_JET, 2);
    memcpy(t3_snap, tk_fb, sizeof t3_snap);
    { Skin a = sk_shade(43); a.kind = SK_IMP; a.s = 0.9f; t3_stand(XB, FF); rig_play(&a, p6_listen, &sa, t, NULL); }
    t3_rim_after(1, PAL_PAINT(PAINT_CHERRY, 2));
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    { Skin a = sk_sunny(); t3_stand(-XB, FF); rig_play(&a, p6_sunny, &su, t, NULL); }
    t3_word("knock", 20, 64, t - 30, PAL_PAINT(PAINT_MAGENTA, 0), 1);           /* 1190: behind OUR side, where the egg is */
    if (t >= 3 && t < 5) tk_post_shake(0, t < 4 ? 1 : 0);
    (void)len;
}

/* P7 1200-1239: "Oh! Wait! It's just" - Sunny has the big egg up on her head, in its light; three faces lit by it, one a beat.
 * No zoom pops: one fixed zoom per cut, so the close-up detail is the same on every frame of a cut */
/* the egg rides on her head: it squashes her ears flat, her knees give under it, her arms go out to balance it, and she
 * steadies it and beams. (A plush's arms cannot reach above its head: she balances it, she cannot hold it up) */
static float t3_wob(float t) { return t < 3 ? 0 : sinf((t - 3) * 2 * PI / 7) * expf(-0.16f * (t - 3)); }
static void p7_sunny(float t, Pose *p, void *ctx) {
    (void)ctx; float tt = t < 0 ? 0 : t;
    pose_rest(p, 0, 6); p->step = 1;
    static const float SQ[10] = { 1.07f, 0.97f, 0.92f, 0.9f, 0.94f, 0.98f, 1.0f, 1.02f, 1.04f, 1.04f };
    static const float KN[10] = { 0, 0.12f, 0.22f, 0.27f, 0.2f, 0.12f, 0.05f, 0, 0, 0 };
    int i = (int)tt; if (i > 9) i = 9;
    float w = t3_wob(tt);
    p->sq = SQ[i]; p->kneel = KN[i]; p->lift = tt < 1 ? 1.5f : 0;
    p->lean = 0.05f * w;
    p->armL = 1.75f + 0.45f * w; p->armR = 1.75f - 0.45f * w; p->elbL = p->elbR = -0.25f; p->pawL = p->pawR = PW_SPREAD;   /* balancing */
    p->ears = 0.05f; p->head_dy = 0.8f * (1 - k_ease(tt, 3, 8));
    p->eyes = tt < 7 ? EY_WIDE : EY_STAR; p->look_y = -1; p->mshape = MO_SMILE; p->mouth = 0; p->blush = 0.6f;
    if (tt < 7) { p->mshape = MO_FLAT; p->sweat = 0.6f; }                               /* steady ... steady ... */
}
static void p7_nana(float t, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, -16, 6); p->turn = 0.25f;
    float up = k_ease(t, 0, 3);                                                 /* slow and round: her paws reach her cheeks on 1213 */
    p->armL = lerp(0.35f, 1.6f, up); p->armR = lerp(0.35f, 1.65f, k_ease(t, 1, 4)); p->elbL = lerp(0, 2.1f, up); p->elbR = lerp(0, 2.05f, k_ease(t, 1, 4));   /* the second paw a frame behind */
    p->sq = 1 - 0.04f * k_pulse(t, 2.5f, 4);
    p->eyes = EY_SPARKLE; p->look_x = 0.4f; p->look_y = -1; p->brow = 0.8f; p->blush = 0.7f;
    p->mshape = MO_SMILE; p->mouth = 0;
    t3_lip(p, LIPV_LEAD, LIPO_LEAD, G0 + t, 1.0f);
    act_hold(p, t, 4, 11);
}
static void p7_fuzz(float t, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, -10, 8); p->turn = 0.3f;
    float h = k_snap(t, -2, 2, 0.12f);                                           /* a paw to his heart, on the cut */
    p->armL = lerp(0.35f, 1.0f, h); p->elbL = lerp(0, -2.3f, h); p->pawL = PW_SPREAD;
    p->eyes = EY_SPARKLE; p->tears = 0.3f * k_ease(t, 1, 7); p->look_y = -1; p->brow = -0.4f;
    p->mshape = MO_SMILE; p->mouth = 0;
    t3_lip(p, LIPV_LEAD, LIPO_LEAD, G0 + t, 1.0f);
    act_hold(p, t, 2, 12);
}
static void p7_pip(float t, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, 16, 10); p->turn = -0.3f;
    float s = k_snap(t, -2, 2, 0.2f);                                            /* on the cut: Mr. Flops squeezed tight in both arms */
    p->armL = 1.3f; p->elbL = -1.5f; p->armR = lerp(0.4f, 1.2f, s); p->elbR = lerp(0, -1.6f, s);
    act_hop(p, t, 0, 5, 4);                                                      /* a hop of joy; down by 1225, with a squash */
    p->eyes = EY_STAR; p->look_y = -1; p->look_x = -0.2f; p->mshape = MO_GRIN; p->mouth = 0; p->smile = 0.8f; p->blush = 0.8f;
    act_hold(p, t, 10, 13);
}
static void p7_mayor(float t, Mayor *m, void *ctx) {
    (void)ctx; float tt = t < 0 ? 0 : t;
    mayor_default(m, 12, 4, 1.5f, G0 + t);
    m->flip = -1; m->flutter = 0; m->fan = 0.5f; m->look_x = -0.4f; m->look_y = -1; m->armR = 2.2f; m->armL = 0.5f;
    m->expr = tt < 4 ? MX_SHOCK : MX_HAPPY; m->eye_pop = tt < 4 ? 0.8f : 0; m->brow_up = tt < 4 ? 1 : 0.4f;
    float sag = k_ease(tt, 4, 8);                                                /* relief: he sags */
    m->squash = 1 - 0.05f * sag; m->body_dy = 1.0f * sag; m->armR = lerp(2.2f, 1.2f, sag);
    m->mouth = t3_beak(t);
}
static void s_oh_wait(float t, float len) {
    int k = (int)((G0 - 1200) / 10 + 0.5f); if (k > 3) k = 3;
    rig_shadow = 0;
    if (k == 0) {
        wd_cam(0, -29, 1.9f);
        burst(120, wd_sy(-48), PAL_PAINT(PAINT_LEMON, 2), PAL_WHITE, t * 0.03f, 14);       /* the light comes from the egg */
        rig_shadow = PAL_RAMP(RAMP_PEACH, 5);
        Skin s = sk_sunny(); Pose ps; rig_play(&s, p7_sunny, NULL, t, &ps);
        float tt = t < 0 ? 0 : t, er = 2.2f * ps.lean + 0.06f * t3_wob(tt - 1.5f);          /* the egg rocks a little after her */
        set_egg(rig_head_x + 26 * sinf(er) * 0.1f, rig_top_y + 1.0f, 17, er, 0.75f, G0 + t);
    } else {
        float ex = k == 1 ? 150 : k == 2 ? 120 : 96;                               /* the faces, in the egg's light: its rays come down from it, above them */
        burst((int)ex, -36, PAL_PAINT(PAINT_LEMON, 2), PAL_UI_CREAM, 0.4f * k + t * 0.015f, 12);
        if (k == 1) {
            wd_cam(-10, -12, 4.2f); Skin s = sk_nana(); s.rim = PAL_PAINT(PAINT_LEMON, 2); s.rim_side = 1; rig_play(&s, p7_nana, NULL, t, NULL);
        } else if (k == 2) {
            wd_cam(3, -9, 3.8f); Skin f = sk_fuzz(), q = sk_pip(); q.s = 0.7f; f.rim = q.rim = PAL_PAINT(PAINT_LEMON, 2);
            rig_play(&f, p7_fuzz, NULL, t, NULL); rig_play(&q, p7_pip, NULL, t, NULL);
        } else {
            wd_cam(0, -52, 2.7f);
            Mayor m; mayor_play(p7_mayor, NULL, t, &m);
            umbrella(mayor_hand_x[1], mayor_hand_y[1], 1 - k_snap(t, 3, 2, 0.2f), -0.3f - 0.25f * k_ease(t, 4, 9));   /* the weather excuse folds */
        }
    }
    (void)len;
}

/* P8 1240-1279: "our -" - the crack runs round the shell in jumps with the roll, light pours through it, and on the brass
 * hit (1270) it bursts open into the white-out that carries us to the hatch */
static void t3_crack_light(float cx, float cy, float r, float rot, float gap, float reach_k) {
    if (gap <= 0) return;
    float pcx = wd_sx(cx), pcy = wd_sy(cy), R = r * wd_z, cs = cosf(rot), sn = sinf(rot);
    float hw = gap * 0.5f / (1.15f * r), core = hw * 0.35f, reach = reach_k * 1.2f * R;
    for (int y = (int)(pcy - R * 2.6f); y <= (int)(pcy + 2); y++)
        for (int x = (int)(pcx - R * 1.6f); x <= (int)(pcx + R * 1.6f); x++) {
            if ((unsigned)x >= TW || (unsigned)y >= TH) continue;
            float dx = x + 0.5f - pcx, dy = y + 0.5f - pcy, lx = dx * cs + dy * sn, ly = -dx * sn + dy * cs;
            float v = -(ly + R * 1.15f) / (R * 1.15f), half = R * (1.0f - 0.16f * v) * sqrtf(fmaxf(0, 1 - v * v));
            if (fabsf(lx) > half || fabsf(lx) > reach) continue;
            float zz = fmodf(fabsf(lx / R * 6 + 10), 2.0f), zig = 0.08f + (zz < 1 ? zz : 2 - zz) * 0.14f;
            float e = fabsf(v - zig), lip = 1.3f / (R * 1.15f);                          /* the broken edges stay dark, a px or so */
            if (e < hw) tk_fb[y][x] = e < core ? PAL_WHITE : e < hw - lip * 0.7f ? PAL_PAINT(PAINT_LEMON, 2) : PAL_PAINT(PAINT_HONEY, 1);
            else if (e < hw + lip && fabsf(lx) < half - 0.5f) tk_fb[y][x] = PAL_PAINT(PAINT_CHOCOLATE, 0);
        }
}
static void s_crack(float t, float len) {
    float u = t / len, z = 2.6f + 1.6f * u * u, r = 18;
    float crack = t < 5 ? 0.75f : 0.84f;                                         /* 1245: edge to edge, round the shell */
    float gap = t < 10 ? 0 : t < 15 ? 0.4f : t < 20 ? 0.8f : t < 25 ? 1.2f : 1.6f;
    if (t >= 28) gap = 1.6f + 1.4f * k_snap(t, 28, 2, 0.2f);                       /* the brass: it bursts */
    int step = (int)t == 5 || (int)t == 10 || (int)t == 15 || (int)t == 20 || (int)t == 25;
    float rot = 0; for (int i = 1; i <= 5; i++) rot += (i & 1 ? 0.035f : -0.035f) * t3_jolt(t, i * 5, 0.5f, 1.4f);
    rot += 0.05f * t3_jolt(t, 30, 0.3f, 1.2f);
    burst(120, 84, PAL_RAMP(RAMP_CANDY, 5), PAL_PAINT(PAINT_LEMON, 2), t * 0.05f, 16);
    wd_cam(0, -22, z);
    for (int i = 0; i < 10; i++) {                                                 /* light from behind the egg: it grows with the gap */
        float a = i * PI / 5 + 0.15f + t * 0.01f, cy0 = -1.15f * r, wa = 0.07f + 0.012f * gap;
        float ray = r * (1.05f + 0.25f * hashf(i * 7 + (int)k_hold(t, 2))) + 5.5f * gap + (t >= 28 ? 70 * k_out(t, 28, 30) : 0);
        wd_tri(0, cy0, cosf(a - wa) * ray * 1.1f, cy0 + sinf(a - wa) * ray, cosf(a + wa) * ray * 1.1f, cy0 + sinf(a + wa) * ray, PAL_WHITE);
    }
    wd_blob_ol(0, 2, 30, 7, 0, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 1), WB_OUT | WB_SHADE);                       /* the towel, as at the hatch */
    for (int i = -4; i <= 4; i++) wd_line(i * 6, -2.5f, i * 6.5f, 6.5f, 0.5f, PAL_PAINT(PAINT_ROSE, 2));
    set_egg(0, 0, r, rot, crack, G0 + t);
    t3_crack_light(0, 0, r, rot, gap, crack);
    if (t >= 18 && t < 30) {                                                     /* 1258-1269: someone looks out through the gap; a blink on 1260 */
        float ex = 1.08f * 1.15f * r * sinf(rot), ey = -1.08f * 1.15f * r * cosf(rot), shut = t >= 20 && t < 22;   /* it moves with the shell */
        wd_blob_ol(ex, ey, 3.0f, shut ? 0.35f : 1.5f, 0, PAL_PAINT(PAINT_JET, 2), PAL_PAINT(PAINT_JET, 2), 0);
        if (!shut) { float lk = t >= 24 ? 0.6f : 0; wd_blob_ol(ex + lk, ey, 1.1f, 1.2f, 0, PAL_PAINT(PAINT_TEAL, 0), PAL_PAINT(PAINT_TEAL, 0), 0); wd_blob_ol(ex + lk - 0.35f, ey - 0.45f, 0.4f, 0.4f, 0, PAL_WHITE, PAL_WHITE, 0); }
    }
    for (int i = 1; i <= 5; i++) { float a = t - i * 5; float sd = i & 1 ? 1.0f : -1.0f; t3_chip(sd * (8 + i), -1.15f * r - 2, sd * 0.6f, -0.7f, a, 1.1f, 10, PAL_PAINT(PAINT_BONE, 2)); }
    if (step) tk_post_shake(0, 1);
    if ((int)t == 30) tk_post_shake(0, 2);
    if (t >= 30) tk_post_flash(PAL_WHITE, (int)(1.1f * (t - 30)));
    (void)len;
}

/* title.c - MAIN TITLE "Huggle Up!" (1:30.0 = 2,700 frames; song: pilot_proof/song/huggle_up.py).
 *
 * 180 BPM: a beat is 10 frames, a bar is 40. Every cut and every hit below sits on that grid.
 *   intro 0 | verse 320 | pre-chorus 960 | chorus 1280 | THE HUGGLE 1920 | ending bridge 2240 | end pose 2560
 * The board, the lyric and the reasons are in docs/show/INTRO_REDO.md.
 *
 * Acting rules (rig.h): anticipation before a move, squash on a landing, overshoot and settle after;
 * ears, tails and props follow through by themselves; feet stay planted; shadows stay on the ground.
 * Standards: no child in a frame with the truth (red) in it; a hug toward a child is a plain hug
 * the child may decline (Pip salutes instead); white flashes 3 frames at most, at a reduced level.
 */
#include "title_kit.h"
#define SHOTS(X) X(main, 90.0)
#include "scene_tl.h"

/* ============================================================== INTRO (bars 1-8): the slow fuse */
/* S1 0-79: the Wall at dawn, from its foot to its spikes. "Hee. Hee. Hee. Hee." */
static void s_wall(float t, float len) {
    float u = k_ease(t, -6, len + 14), bump = k_spring(fmodf(t, 20), 0, 1.8f, 1.1f, 0.22f);
    sky_dawn();
    wd_cam(318 - 30 * u, lerp(-14, -122, u) + bump, lerp(2.5f, 1.2f, u));
    wd_blob_ol(300, -118 + 40 * (1 - u), 50, 50, 0, PAL_PAINT(PAINT_LEMON, 2), PAL_PAINT(PAINT_PEACH, 2), WB_OUT);   /* the sun behind it */
    for (int i = 0; i < 9; i++) { float a = -PI + i * PI / 8 + 0.004f * t; wd_line(300 + cosf(a) * 56, -118 + 40 * (1 - u) + sinf(a) * 56, 300 + cosf(a) * 90, -118 + 40 * (1 - u) + sinf(a) * 90, 2.5f, PAL_PAINT(PAINT_PEACH, 2)); }
    set_wall(t);
    wd_rect(-3000, 6, 6000, 300, PAL_RAMP(RAMP_GRASS, 2), 0);
    for (uint32_t i = 0; i < 14; i++) {                   /* dust shaken loose on every hit */
        float a = fmodf(t, 20), x = 150 + hashf(i + (int)(t / 20) * 31) * 330, y0 = -120 + hashf(i * 7 + 3) * 110;
        if (a < 14) wd_blob_ol(x, y0 + a * a * 0.12f, 0.8f, 0.8f, 0, PAL_RAMP(RAMP_STONE, 6), PAL_RAMP(RAMP_STONE, 6), 0);
    }
    for (int i = 0; i < 5; i++) {                         /* birds leave the top */
        float a = t - 44 - i * 3; if (a < 0) continue;
        float bx = 250 + i * 14 + a * 1.6f, by = -132 - a * 0.9f - i * 3, w = 2.5f * sinf(a * 0.7f + i);
        wd_line(bx - 3, by - w, bx, by, 0.5f, INK); wd_line(bx, by, bx + 3, by - w, 0.5f, INK);
    }
    tk_post_darken((int)lerp(9, 14, u));
    if (t < 3) tk_post_flash(PAL_WHITE, (int)(9 - t * 3));        /* the egg's crack, from the cold open */
    if (t > 22) tk_text(8, 146, "a Dippinn Productions cartoon", PAL_WHITE, 1);
}
/* S2 80-159: the Mayor on his ladder against the sun, coat in the wind. "hee hee hee hee - HA! HA!" */
static void s_mayor_sun(float t, float len) {
    float u = k_ease(t, 0, len);
    sky3(PAL_PAINT(PAINT_ROSE, 1), PAL_PAINT(PAINT_PEACH, 2), PAL_PAINT(PAINT_LEMON, 2));
    wd_cam(lerp(-4, 0, u), lerp(-74, -80, u), lerp(1.45f, 1.8f, u));
    wd_blob_ol(8, -78, 52, 52, 0, PAL_WHITE, PAL_PAINT(PAINT_LEMON, 2), WB_OUT);
    wd_blob_ol(8, -78, 46, 46, 0, PAL_PAINT(PAINT_LEMON, 2), PAL_PAINT(PAINT_LEMON, 2), 0);
    for (int i = 0; i < 3; i++) cloud(fmodf(40 + i * 90 + t * (0.5f + 0.2f * i), 300) - 30, 30 + i * 34, 0.9f, PAL_PAINT(PAINT_PEACH, 2));
    wd_rect(-3000, 0, 6000, 200, PAL_RAMP(RAMP_GRASS, 3), 0);
    for (int k = -1; k <= 1; k += 2) wd_line(k * 7 - 10, 0, k * 4 - 10, -62, 1.6f, PAL_RAMP(RAMP_WOOD, 3));     /* the ladder */
    for (int r = 0; r < 9; r++) wd_line(-17 + r * 0.33f, -4 - r * 6.6f, -3 - r * 0.33f, -4 - r * 6.6f, 1.2f, PAL_RAMP(RAMP_WOOD, 4));
    float ha1 = 40, ha2 = 60, step = floorf(c01(t / 40.0f) * 4);                       /* four hees, two HAs */
    Mayor m; giggs(&m, -9, -62, 1.0f, t, t < ha1 ? floorf(t / 10) * 10 : t < ha2 ? ha1 : ha2);
    float raise = (step + k_back(fmodf(t, 10), 0, 6, 2.0f)) / 4; if (t >= 40) raise = 1;
    float thrust = k_antic(t, ha1 - 5, ha1 + 5, 0.3f);
    m.flutter = 1; m.fan = 0.25f + 0.75f * k_back(t, ha1, ha1 + 7, 2.4f);
    m.lean = -0.07f - 0.1f * thrust + 0.03f * sinf(t * 0.5f);
    m.squash = 1 - 0.06f * k_pulse(fmodf(t, 10), 0, 5) * (t < 40) + 0.08f * k_pulse(t, ha1, 8);
    m.armR = 0.9f + 1.0f * raise + 0.95f * thrust; m.armL = 0.5f + 0.9f * k_back(t, ha1, ha1 + 8, 2);
    m.expr = t >= ha2 ? MX_SMUG : t >= ha1 ? MX_HAPPY : MX_NEUTRAL;
    m.mouth = t >= ha1 && t < ha1 + 12 ? 0.9f : t >= ha2 && t < ha2 + 10 ? 0.7f : 0.25f * k_pulse(fmodf(t, 10), 0, 6) * (t < 40);
    m.head_tilt = 0.12f * k_back(t, ha2, ha2 + 6, 2); m.look_x = t >= ha2 ? -0.6f : 0.6f; m.brow_up = t >= ha1 ? 0.8f : 0;
    mayor_draw(&m);
    float a = PI * 0.5f - m.armR, rx = mayor_hand_x[1] + cosf(a) * 15, ry = mayor_hand_y[1] + sinf(a) * 15 - 2;
    roller(mayor_hand_x[1], mayor_hand_y[1], rx, ry);
    for (uint32_t i = 0; i < 6; i++) { float age = fmodf(t + i * 9, 54); wd_blob_ol(rx - 4 + age * 1.9f, ry + 3 + age * age * 0.02f + i, 1.2f, 0.9f, 0, PAL_PAINT(PAINT_BUBBLEGUM, 1), PAL_PAINT(PAINT_ROSE, 0), WB_OUT); }   /* pink drops in the wind */
    speedlines(PAL_WHITE, t, -1, 7, 11, 20, 150);
    if (t >= ha2 + 4) tk_star((int)wd_sx(mayor_head_x + 9), (int)wd_sy(mayor_head_y - 6), (int)(3 + 3 * k_pulse(t, ha2 + 4, 10)), PAL_WHITE);
    tk_post_darken((int)lerp(12, 15, c01(t / 30)));
}
/* S3 160-239: "LAND!" - the band comes in and the camera drops into the pastel town */
static void town_wide(float t, float cx, float cy, float z, int n_crowd) {
    sky_day(); clouds(G0 + t, 0.35f);
    wd_cam(cx, cy, z);
    hills(-420, 9, PAL_RAMP(RAMP_GRASS, 6), 60); hills(-380, 8, PAL_RAMP(RAMP_GRASS, 5), 44);
    town_row(-300, 9, 1.0f);
    ground(PAL_RAMP(RAMP_PEACH, 6), 0);
    for (int j = 1; j < 7; j++) wd_line(-600, j * 8.0f, 600, j * 8.0f, 0.4f, PAL_RAMP(RAMP_PEACH, 5));
    set_wall(t);
    fair_stall(-190, 44, PAL_PAINT(PAINT_ROSE, 2), NULL, 0); fair_stall(-128, 40, PAL_PAINT(PAINT_MINT, 2), NULL, 0); fair_stall(46, 44, PAL_PAINT(PAINT_SKY, 2), NULL, 0);
    lanterns(-230, -70, -62, 7, 5, NULL, G0 + t); lanterns(-60, 100, -62, 7, 5, NULL, G0 + t);
    wd_blob_ol(-34, 6, 26, 6, 0, PAL_RAMP(RAMP_STONE, 6), INK, WB_OUT | WB_SHADE);                           /* the fountain */
    wd_blob_ol(-34, 3, 22, 4, 0, PAL_PAINT(PAINT_SKY, 2), PAL_PAINT(PAINT_SKY, 1), WB_OUT);
    wd_rect(-36, -16, 4, 18, PAL_RAMP(RAMP_STONE, 6), INK); wd_blob_ol(-34, -18, 5, 4, 0, PAL_RAMP(RAMP_STONE, 7), INK, WB_OUT);
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    crowd(-240, -70, 20, n_crowd / 2, t, 100, 0.8f, 0.3f, 0); crowd(0, 100, 20, n_crowd - n_crowd / 2, t, 200, 0.8f, -0.3f, 0);
}
static void s_land(float t, float len) {
    float d = k_back(t, 0, 46, 1.2f);
    town_wide(t, lerp(-90, -44, d), lerp(-150, -24, d), lerp(0.85f, 1.5f, d), 12);
    mascotty(104, 18, 0.8f);
    if (t < 14) speedlines(PAL_WHITE, t * 3, 0, 0, 0, 0, 1);
    for (int i = 0; i < 24 && t < 20; i++) tk_rect(tk_hash(i * 5) % TW, (int)(tk_hash(i * 9) % TH + t * 30) % TH, 1, 14, PAL_WHITE);    /* the drop */
    if (t >= 40) tk_confetti(120, 40, (int)(t - 40), 5);
    if (t < 3) tk_post_flash(PAL_WHITE, 8 - (int)t * 3);
    (void)len;
}
/* S4 240-319: the logo. One letter a beat-quarter; "in HELLVILE PARK..." types on last */
static void peek(float t, Pose *p, void *ctx) {
    float *c = ctx; pose_rest(p, c[0], 70 - 34 * k_back(t, c[1], c[1] + 8, 1.8f)); act_bob(p, gbeat(t), 1);
    p->eyes = EY_HAPPY; p->mshape = MO_OPEN; p->mouth = 0.6f; act_cheer(p, k_antic(t, c[1] + 6, c[1] + 16, 0.2f)); p->blink = 0;
}
static void s_logo(float t, float len) {
    burst(120, 76, PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_RAMP(RAMP_PASTEL_PINK, 7), t * 0.01f, 12);
    float hop = t >= 60 ? 3 * k_pulse(fmodf(t, 10), 0, 9) : 0;
    logo(t, 3.2f, 26, 0, hop * 0.35f);
    if (t >= 56) { const char *sub = "in HELLVILE PARK..."; char b[24]; int n = (int)((t - 56) * 1.2f); if (n > 19) n = 19; memcpy(b, sub, n); b[n] = 0;
        tk_text_outline((TW - tk_text_w(sub, 1)) / 2, 52, b, PAL_PAINT(PAINT_TEAL, 0), PAL_WHITE, 1); }
    wd_cam(0, 0, 1.5f); rig_shadow = 0;
    Skin s1 = sk_sunny(), s2 = sk_pip(), s3 = sk_fuzz(), s4 = sk_nana(); s2.s = 0.8f;
    float a[2] = { -52, 6 }, b[2] = { -22, 14 }, c[2] = { 14, 22 }, d[2] = { 50, 30 };
    rig_play(&s1, peek, a, t, NULL); rig_play(&s2, peek, b, t, NULL); rig_play(&s3, peek, c, t, NULL); rig_play(&s4, peek, d, t, NULL);
    rig_pet(a[0], rig_top_y, 1, G0 + t, 0, 1, 1, 0);
    if (t > 8) tk_confetti(60, 30, (int)t - 8, 3);
    if (t > 26) tk_confetti(180, 34, (int)t - 26, 4);
    tk_sparkles(40 + (int)(t * 2) % 160, 60, (int)t % 20, 2, 30);
    (void)len;
}

/* ============================================================== VERSE (bars 9-24): the bounce */
/* V1 320-379: "Good morning, HaHaland!" - the plaza hops on the beat; the Mayor conducts with his roller */
static void s_plaza(float t, float len) {
    float u = k_ease(t, 0, len);
    wd_cam(lerp(190, 198, u), lerp(-22, -18, u), lerp(1.5f, 1.72f, u));
    set_plaza(G0 + t); rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    crowd(132, 180, 22, 4, t, 300, 1.0f, 0.4f, 0); crowd(218, 266, 22, 4, t, 400, 1.0f, -0.4f, 0);
    Mayor m; float bt = gbeat(t), ph = bt - floorf(bt);
    giggs(&m, 198, 30, 0.95f, t, floorf(t / 10) * 10);
    m.expr = MX_HAPPY; m.squash = 1 + 0.06f * sinf(PI * ph) - 0.09f * expf(-ph * 7); m.fan = 0.6f; m.flutter = 0.5f;
    m.armR = 1.9f + 0.7f * cosf(bt * PI); m.armL = 1.2f + 0.5f * cosf(bt * PI + PI); m.mouth = 0.5f * k_beat(bt); m.head_tilt = 0.08f * sinf(bt * PI);
    mayor_draw(&m);
    float a = PI * 0.5f - m.armR; roller(mayor_hand_x[1], mayor_hand_y[1], mayor_hand_x[1] + cosf(a) * 13, mayor_hand_y[1] + sinf(a) * 13);
    for (int i = 0; i < 3; i++) { float age = fmodf(t + i * 13, 40); int nx = (int)wd_sx(190 + i * 9), ny = (int)(wd_sy(-52) - age * 0.5f); if (age < 24) tk_text(nx, ny, i & 1 ? "#" : "*", PAL_PAINT(PAINT_MAGENTA, 1), 1); }
}
/* V2 380-399: "(hee hee!)" - the Giggling Fountain answers 8 frames late, as it always does */
static void s_fountain(float t, float len) {
    sky_day(); wd_cam(FOUNT_X, FOUNT_Y - 22, 2.6f + 0.1f * k_ease(t, 0, len));
    wd_rect(-300, FOUNT_Y - 60, 600, 200, PAL_RAMP(RAMP_PEACH, 6), 0);
    for (int j = 0; j < 8; j++) wd_line(-300, FOUNT_Y - 60 + j * 9.0f, 300, FOUNT_Y - 60 + j * 9.0f, 0.4f, PAL_RAMP(RAMP_PEACH, 5));
    set_fountain(G0 + t, t >= 8 ? 1 : 0, G0 + 8);
    word("hee", wd_sx(FOUNT_X - 14), wd_sy(FOUNT_Y - 44), t - 8, PAL_PAINT(PAINT_SKY, 0)); word("hee!", wd_sx(FOUNT_X + 14), wd_sy(FOUNT_Y - 48), t - 18, PAL_PAINT(PAINT_SKY, 0));
}
/* V3 400-449: "The sky is made of candy," - Sunny looks up; Kevin's cloud on a stick; only the third eye blinks */
static void v3_sunny(float t, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, -20, 0); p->turn = 0.5f;
    float up = k_antic(t, 4, 16, 0.25f);
    p->head_tilt = -0.28f * up; p->look_y = -up; p->look_x = 0.6f * up; p->ears = 1 - 0.5f * k_pulse(t, 4, 9); p->sq = 1 - 0.06f * k_pulse(t, 2, 8) + 0.04f * up;
    p->mshape = MO_O; p->mouth = up; p->eyes = up > 0.8f ? EY_STAR : EY_DOT; p->armR = 0.35f + 0.9f * k_back(t, 22, 32, 2); p->elbR = 0.4f;
    p->blink = t > 36 && t < 39;
}
static void v3_kevin(float t, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, 26, 0); p->turn = -0.5f; act_bob(p, gbeat(t), 0.6f);
    p->armL = 2.5f + 0.1f * sinf(t * 0.3f); p->elbL = 0.2f; p->eyes = EY_CLOSED; p->mshape = MO_CAT; p->blink = 0;
}
static void s_candy(float t, float len) {
    float u = k_ease(t, 0, len);
    sky_day(); clouds(G0 + t, 0.5f);
    wd_cam(2, lerp(-30, -44, u), lerp(1.9f, 2.1f, u));
    hills(-200, 8, PAL_RAMP(RAMP_GRASS, 6), 50); ground(PAL_RAMP(RAMP_PEACH, 6), 0);
    fair_stall(40, 40, PAL_PAINT(PAINT_ROSE, 2), NULL, 0);
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    Skin k = sk_kevin(), s = sk_sunny(); Pose pk;
    rig_play(&k, v3_kevin, NULL, t, &pk);
    float hx = rig_hand_x[0], hy = rig_hand_y[0];
    wd_line(hx, hy, hx - 2, hy - 20, 0.8f, PAL_RAMP(RAMP_WOOD, 5));
    float wob = 0.5f * sinf(t * 0.3f);
    for (int i = 0; i < 6; i++) { float a = i * 1.047f; wd_blob_ol(hx - 2 + cosf(a) * 6 + wob, hy - 27 + sinf(a) * 4.5f, 5.5f, 4.6f, 0, PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_PAINT(PAINT_ROSE, 1), WB_OUT | WB_SHADE); }
    wd_blob_ol(hx - 2 + wob, hy - 27, 8.5f, 6.5f, 0, PAL_RAMP(RAMP_PASTEL_PINK, 7), PAL_RAMP(RAMP_PASTEL_PINK, 7), 0);
    rig_play(&s, v3_sunny, NULL, t, NULL);
    if (t > 30) tk_sparkles((int)wd_sx(hx - 2), (int)wd_sy(hy - 27), (int)(t - 30), 9, 14);
}
/* V4 450-479: the crowd bobs; Mascotty, in the middle of it, does not */
static void s_mascotty(float t, float len) {
    float u = k_ease(t, 0, len);
    sky_day(); wd_cam(lerp(-6, 0, u), -24, lerp(1.9f, 2.3f, u));
    hills(-200, 8, PAL_RAMP(RAMP_GRASS, 6), 50); ground(PAL_RAMP(RAMP_PEACH, 6), 0);
    lanterns(-80, 80, -66, 8, 5, NULL, G0 + t);
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    crowd(-70, -16, 0, 4, t, 510, 0.9f, 0.3f, 0); crowd(16, 70, 0, 4, t, 520, 0.9f, -0.3f, 0);
    mascotty(0, 4, 1.0f);
    crowd(-56, -22, 12, 2, t, 530, 1.0f, 0.4f, 0); crowd(24, 58, 12, 2, t, 540, 1.0f, -0.4f, 0);
}
/* V5 480-519: "five hundred friendly" - Nana sets out two of everything, and waves a floury paw */
static void pie(float x, float y, float sq) {
    wd_blob_ol(x, y - 2 * sq, 7, 3.2f * sq, 0, PAL_PAINT(PAINT_HONEY, 1), INK, WB_OUT | WB_SHADE); wd_blob_ol(x, y - 3.2f * sq, 5.6f, 2.0f * sq, 0, PAL_PAINT(PAINT_CHERRY, 1), PAL_PAINT(PAINT_CHERRY, 0), WB_OUT);
    wd_rect(x - 7, y - 1.5f, 14, 2, PAL_GRAY_L, INK);
}
static void v5_nana(float t, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, 0, -4);
    float put = k_antic(t, 2, 14, 0.3f), wave = k_antic(t, 18, 28, 0.2f);
    p->armL = 1.9f - 0.9f * put; p->elbL = -0.4f; p->sq = 1 - 0.05f * k_pulse(t, 12, 6);
    p->armR = 0.4f + 2.3f * wave; p->elbR = 0.5f * wave * sinf((t - 18) * 0.8f);
    p->eyes = wave > 0.5f ? EY_HAPPY : EY_DOT; p->mshape = MO_OPEN; p->mouth = 0.5f * wave; p->lean = -0.06f * wave; p->blink = k_blink(G0 + t, 3);
    act_bob(p, gbeat(t), 0.5f);
}
static void s_nana(float t, float len) {
    float u = k_ease(t, 0, len);
    fair_backdrop(G0 + t, -100, 100); wd_cam(lerp(-4, 0, u), -30, lerp(2.0f, 2.2f, u));
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    fair_stall(0, 62, PAL_PAINT(PAINT_LAVENDER, 2), "NANA'S BAKES", 1);
    Skin n = sk_nana(); rig_play(&n, v5_nana, NULL, t, NULL);
    float hx = rig_hand_x[1], hy = rig_hand_y[1];
    wd_rect(-31, -12, 62, 12, PAL_PAINT(PAINT_LAVENDER, 2), INK);
    pie(14, -12, 1); float drop = k_out(t, 8, 14);
    pie(-14, -12 - 16 * (1 - drop), 1 - 0.3f * k_pulse(t, 14, 5));
    if (t > 22) for (uint32_t i = 0; i < 7; i++) { float age = t - 22 - i * 1.5f; if (age > 0 && age < 16) wd_blob_ol(hx + (hashf(i) - 0.5f) * age * 1.4f, hy - 4 - age * 0.5f + hashf(i + 9) * 4, 1.6f - age * 0.08f, 1.4f - age * 0.07f, 0, PAL_WHITE, PAL_PAINT(PAINT_BONE, 1), WB_OUT); }
    word("x2", wd_sx(-14), wd_sy(-30), t - 15, PAL_PAINT(PAINT_MAGENTA, 0));
}
/* V6 520-559: "-ly neighbors" - FREE HUGS. Father Fuzz opens his arms; Pip, on patrol, salutes instead */
static void v6_fuzz(float t, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, 22, 0); p->turn = -0.4f;
    float open = k_antic(t, 4, 15, 0.35f), down = k_ease(t, 25, 36);
    p->armL = p->armR = 0.4f + 1.5f * open - 1.0f * down; p->elbL = p->elbR = 0.3f * open;
    p->sq = 1 - 0.07f * k_pulse(t, 3, 6) + 0.05f * open - 0.04f * down; p->lean = 0.08f * k_pulse(t, 3, 6) - 0.1f * open;
    p->eyes = open > 0.5f && down < 0.3f ? EY_HAPPY : EY_DOT; p->mshape = MO_OPEN; p->mouth = 0.7f * open * (1 - down);
    if (down > 0.5f) { p->armR = 1.9f; p->elbR = 1.2f; p->eyes = EY_HAPPY; p->mshape = MO_SMILE; }     /* thumbs up: fair enough */
    p->blink = k_blink(G0 + t, 5);
}
static void v6_pip(float t, Pose *p, void *ctx) {
    (void)ctx; float go1 = c01(t / 13.0f), go2 = c01((t - 28) / 12.0f);
    pose_rest(p, -64 + 46 * go1 + 60 * go2 * go2, 6); p->turn = 0.9f;
    float mv = (t < 13 || t > 28) ? 1 : 0;
    if (mv) { act_walk(p, t / 6.0f, 1.5f); p->lift += 1.2f * fabsf(sinf(t / 6.0f * 2 * PI)); }
    else { float sal = k_antic(t, 14, 21, 0.25f); p->sq = 1 - 0.14f * k_pulse(t, 13, 5); p->armR = 0.4f + 2.3f * sal; p->elbR = -1.3f * sal; p->turn = 0.3f; p->head_tilt = -0.1f * sal; p->eyes = EY_DOT; p->brow = -0.4f; p->mshape = MO_FLAT; }
    p->armL = 0.9f; p->elbL = -1.0f;
}
static void s_hugs(float t, float len) {
    float u = k_ease(t, 0, len);
    fair_backdrop(G0 + t, -100, 100); wd_cam(lerp(-8, 4, u), -28, 2.1f);
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    fair_stall(22, 48, PAL_PAINT(PAINT_SKY, 2), "FREE HUGS", 1);
    Skin f = sk_fuzz(), p = sk_pip(); p.s = 0.62f;
    rig_play(&f, v6_fuzz, NULL, t, NULL);
    wd_rect(-2, -12, 48, 12, PAL_PAINT(PAINT_SKY, 2), INK);
    rig_play(&p, v6_pip, NULL, t, NULL);
    if (t >= 16 && t < 30) tk_star((int)wd_sx(rig_hand_x[1] + 2), (int)wd_sy(rig_hand_y[1] - 3), 3, PAL_WHITE);
}
/* V7 560-609: "and the paint is always handy!" - GIGGLE goes over the old N, with a wind-up and a slam */
static void banner_set(float t, const Banner *b) { set_sky_dawn(G0 + t, 0.25f); set_wall(t); set_bandstand(G0 + t, b, 0); set_fountain(G0 + t, 0, 0); set_ladder(); }
static void s_paint(float t, float len) {
    float u = k_ease(t, 0, len);
    wd_cam(lerp(-73, -69, u), -60, lerp(2.2f, 2.45f, u));
    Banner b = { 0 }; b.n_scale = 1.2f;
    float wind = k_ease(t, 6, 17), slam = k_out(t, 18, 25);
    if (t < 18) b.n_amt = 1; else if (t < 26) { b.n_amt = 1; b.rolling = 1; b.roll_y = lerp(N_CY - 14, N_CY + 14, slam); } else { b.n_amt = 0; b.wet = 1; }
    banner_set(t, &b);
    Mayor m; giggs(&m, LADDER_X + 1, -34.5f, 1.0f, t, t < 18 ? 2 : 25);
    float rx = N_CX, ry = t < 18 ? lerp(N_CY + 4, N_CY - 18, wind) : lerp(N_CY - 16, N_CY + 14, slam);
    m.look_x = 1; m.flutter = 0.4f;
    m.eye_pop = 0.8f * expf(-t * 0.25f); m.expr = t < 6 ? MX_SHOCK : t < 26 ? MX_ANGRY : MX_SMUG;
    m.lean = t < 18 ? -0.16f * wind : 0.14f * (1 - k_ease(t, 26, 36)); m.squash = t < 18 ? 1 - 0.1f * wind : 1 + 0.08f * k_pulse(t, 18, 8);
    m.fan = 0.3f + 0.7f * wind * (1 - k_ease(t, 28, 40));
    if (t >= 30) { m.head_dy = 0.8f * sinf((t - 30) * 0.6f) * (t < 42); m.mouth = 0.35f * fabsf(sinf((t - 30) * 0.5f)) * (t < 44); ry = lerp(N_CY + 14, N_CY + 2, k_ease(t, 28, 38)); }
    m.armR = aim_arm(&m, rx, ry); mayor_draw(&m); roller(mayor_hand_x[1], mayor_hand_y[1], rx, ry);
    if (t >= 22 && t < 26) tk_post_shake(0, 2);
    word("SQUEAK", wd_sx(N_CX + 14), wd_sy(N_CY - 16), t - 19, PAL_PAINT(PAINT_MAGENTA, 0));
}
/* V8 610-639: the N comes back, red. A cupcake balloon goes over it. He checks whether we saw */
static void s_balloon(float t, float len) {
    wd_cam(-66, -61, 2.5f + 0.2f * k_ease(t, 0, len));
    Banner b = { 0 }; b.n_scale = 1.3f; b.n_amt = k_back(t, 0, 8, 2.2f); b.n_red = 1; b.drip = 7 * k_ease(t, 4, 14);
    banner_set(t, &b);
    float cover = k_back(t, 10, 17, 1.6f), pat = k_pulse(t, 18, 5);
    Mayor m; giggs(&m, LADDER_X + 1, -34.5f, 1.0f, t, 17);
    m.look_x = t < 22 ? 1.0f : -1.0f; m.expr = t < 10 ? MX_SHOCK : t < 22 ? MX_SQUINT : MX_WORRY; m.eye_pop = 0.9f * expf(-t * 0.2f);
    m.lean = 0.12f * cover; m.squash = 1 - 0.05f * pat; m.head_tilt = t >= 22 ? -0.1f * k_back(t, 22, 27, 2) : 0;
    float tx = lerp(-80, BAL_X, cover), ty = lerp(-46, N_CY - 2, cover);
    m.armR = aim_arm(&m, tx - 6, ty + 2); mayor_draw(&m);
    if (cover > 0.02f) set_balloon(tx, ty, -0.15f, 1 - 0.18f * pat, 0.03f * sinf(t * 0.5f), cover < 1 ? mayor_hand_x[1] : BAL_X + 2.5f, cover < 1 ? mayor_hand_y[1] : BAN_Y1 - 1, G0 + t);
    if (t >= 23) { float dy = fmodf((t - 23) * 0.5f, 6); wd_blob_ol(mayor_head_x - 9, mayor_head_y - 6 + dy, 1.1f, 1.6f, 0, PAL_PAINT(PAINT_SKY, 2), INK, WB_OUT); }
    word("pat pat", wd_sx(BAL_X), wd_sy(N_CY - 20), t - 18, PAL_PAINT(PAINT_MAGENTA, 0));
}
/* V9 640-699: "Somebody new in town?" - the bus brakes; Sunny hops off; the suitcase lands 8 frames late */
static void v9_sunny(float t, Pose *p, void *ctx) {
    (void)ctx; float out = c01((t - 20) / 12.0f);
    pose_rest(p, 22 + 22 * out, 0); p->turn = 0.3f;
    act_jump(p, t, 20, 12, 12);
    float look = k_ease(t, 36, 44);
    p->look_x = lerp(0.8f, -0.4f, look); p->head_tilt = 0.1f * sinf((t - 36) * 0.25f) * look;
    p->eyes = t > 44 ? EY_STAR : EY_DOT; p->mshape = MO_O; p->mouth = t > 34 ? 0.5f : 0; p->blink = (t > 40 && t < 43);
    p->armL = 0.35f + 0.5f * k_spring(t, 32, 1, 0.6f, 0.15f);
}
static void s_bus(float t, float len) {
    float in = k_out(t, -4, 14), brake = k_spring(t, 14, 0.09f, 0.7f, 0.18f);
    sky_day(); clouds(G0 + t, 0.4f);
    wd_cam(18 + 6 * k_ease(t, 20, len), -30, 1.75f);
    hills(-260, 9, PAL_RAMP(RAMP_GRASS, 6), 56); town_row(60, 4, 0.8f); ground(PAL_RAMP(RAMP_PEACH, 6), 0);
    for (int j = 1; j < 7; j++) wd_line(-600, j * 8.0f, 600, j * 8.0f, 0.4f, PAL_RAMP(RAMP_PEACH, 5));
    wd_rect(64, -50, 2, 50, PAL_PAINT(PAINT_TEAL, 0), 0); wd_rect(54, -62, 22, 13, PAL_WHITE, INK); wd_text(56.5f, -60, "BUS", 0.95f, PAL_PAINT(PAINT_MAGENTA, 0), 0);
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    float bx = lerp(-190, -18, in) - 150 * k_ease(t, 40, 58) * k_ease(t, 40, 58);
    if (t < 20) { for (int i = 0; i < 5; i++) wd_blob_ol(bx - 36 - i * 7 - t, -3 - i, 4 - i * 0.5f, 3 - i * 0.4f, 0, PAL_WHITE, PAL_GRAY_L, WB_OUT); }
    bus(bx, 0, 1 - brake, -brake * 1.6f + (t >= 40 ? -0.03f : 0));
    Skin s = sk_sunny();
    if (t >= 20) rig_play(&s, v9_sunny, NULL, t, NULL);
    float sc = t - 28;                                                   /* the suitcase, late */
    if (sc >= 0) { float fall = c01(sc / 8.0f), y = lerp(-30, 0, fall * fall) - fabsf(k_spring(sc, 8, 6, 0.8f, 0.2f)), sqz = 1 - 0.3f * k_pulse(sc, 8, 4);
        wd_rect(24, y - 9 * sqz, 11, 9 * sqz, PAL_PAINT(PAINT_CARAMEL, 1), INK); wd_rect(24, y - 6 * sqz, 11, 1.2f, PAL_PAINT(PAINT_CARAMEL, 0), 0); wd_blob_ol(31, y - 3 * sqz, 1.6f, 1.6f, 0, PAL_PAINT(PAINT_ROSE, 2), PAL_PAINT(PAINT_ROSE, 2), 0);
        wd_line(27, y - 9 * sqz, 32, y - 9 * sqz - 2, 1.0f, PAL_PAINT(PAINT_CHOCOLATE, 1)); word("BOING", wd_sx(30), wd_sy(-16), sc - 8, PAL_PAINT(PAINT_MAGENTA, 0)); }
    word("SKREE", wd_sx(bx + 20), wd_sy(-46), t - 8, PAL_PAINT(PAINT_TEAL, 0));
}
/* V10 700-719: "(hello!)" - a wall of waving paws */
static void v10_w(float t, Pose *p, void *ctx) {
    float *c = ctx; pose_rest(p, c[0], c[1]); float w = k_back(t, c[2], c[2] + 6, 2.2f);
    p->armR = 0.4f + 2.4f * w; p->elbR = 0.6f * sinf((t - c[2]) * 1.0f) * w; p->armL = 0.4f + 2.4f * w * (c[3] > 0.5f); p->elbL = -0.6f * sinf((t - c[2]) * 1.0f) * w;
    p->eyes = EY_HAPPY; p->mshape = MO_OPEN; p->mouth = 0.8f * w; p->sq = 1 + 0.08f * w - 0.1f * k_pulse(t, c[2] - 3, 4); p->turn = c[0] < 0 ? 0.3f : -0.3f;
}
static void s_hello(float t, float len) {
    burst(120, 150, PAL_PAINT(PAINT_LEMON, 2), PAL_UI_CREAM, t * 0.02f, 10);
    wd_cam(0, -22, 2.3f); rig_shadow = 0;
    Skin sk[6] = { sk_citizen(3), sk_hattie(), sk_steamy(), sk_citizen(8), sk_bloom(), sk_citizen(11) };
    for (int i = 0; i < 6; i++) { float c[4] = { -46 + i * 18.5f, 6 + (i & 1) * 7, (float)(i % 3), (float)(i & 1) }; rig_play(&sk[i], v10_w, c, t, NULL); }
    (void)len;
}
/* V11 720-799: "Here's your muffin, here's your key!" - a bite, a crunch, and the key (it has little horns) */
static void v11_nana(float t, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, -24, 0); p->turn = 0.6f; float give = k_antic(t, 0, 12, 0.25f);
    p->armR = 0.4f + 1.25f * give; p->elbR = 0.2f; p->lean = 0.1f * give; p->eyes = EY_HAPPY; p->mshape = MO_OPEN; p->mouth = 0.5f * k_pulse(fmodf(t, 10), 0, 9) * (t < 44);
    p->blink = 0; act_bob(p, gbeat(t), 0.4f);
}
static void v11_sunny(float t, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, 22, 0); p->turn = -0.6f;
    float take = k_ease(t, 12, 20), bite = k_antic(t, 26, 34, 0.3f), crunch = k_spring(t, 34, 1, 0.9f, 0.16f);
    p->armL = 0.4f + 1.3f * take + 0.9f * bite; p->elbL = -0.9f * bite; p->head_tilt = 0.12f * bite - 0.25f * crunch; p->lean = -0.06f * take;
    p->sq = 1 + 0.1f * crunch; p->ears = 1 - 0.5f * fabsf(crunch) + 0.3f * (t > 34);
    p->eyes = t < 34 ? EY_HAPPY : t < 62 ? EY_WIDE : EY_DOT; p->mshape = t >= 34 && t < 62 ? MO_WOBBLE : MO_OPEN; p->mouth = t > 24 && t < 34 ? 0.9f : 0; p->sweat = t > 36 && t < 62;
}
static void key_w(float x, float y, float s) {
    wd_blob_ol(x, y, 2.4f * s, 2.4f * s, 0, PAL_UI_GOLD, INK, WB_OUT); wd_blob_ol(x, y, 1.0f * s, 1.0f * s, 0, INK, INK, 0);
    wd_rect(x + 2 * s, y - 0.6f * s, 6.5f * s, 1.3f * s, PAL_UI_GOLD, INK); wd_rect(x + 6 * s, y + 0.6f * s, 1.1f * s, 1.8f * s, PAL_UI_GOLD, INK); wd_rect(x + 7.6f * s, y + 0.6f * s, 1.0f * s, 1.3f * s, PAL_UI_GOLD, INK);
    for (int q = -1; q <= 1; q += 2) wd_tri(x + q * 0.8f * s, y - 2.2f * s, x + q * 2.2f * s, y - 1.6f * s, x + q * 2.4f * s, y - 4.2f * s, PAL_PAINT(PAINT_CHERRY, 1));
}
static void s_muffin(float t, float len) {
    if (t >= 46 && t < 50) {                                              /* the x-ray: 4 frames, as the rules ask */
        tk_clear(PAL_PAINT(PAINT_NAVY, 0)); wd_cam(0, 0, 3.4f);
        wd_blob_ol(0, 0, 22, 19, 0, PAL_PAINT(PAINT_COBALT, 1), PAL_PAINT(PAINT_SKY, 2), WB_OUT); wd_blob_ol(0, 5, 10, 5, 0, PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_SKY, 2), WB_OUT);
        key_w(-5, 5, 1.2f); tk_text(8, 8, "X-RAY", PAL_PAINT(PAINT_SKY, 2), 1); return; }
    float u = k_ease(t, 0, len);
    fair_backdrop(G0 + t, -100, 100); wd_cam(0, -26, lerp(2.3f, 2.6f, u));
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    Skin n = sk_nana(), s = sk_sunny();
    rig_play(&n, v11_nana, NULL, t, NULL); float nx = rig_hand_x[1], ny = rig_hand_y[1];
    rig_play(&s, v11_sunny, NULL, t, NULL); float sx = rig_hand_x[0], sy = rig_hand_y[0];
    float held = k_ease(t, 12, 20), mx = lerp(nx + 2, sx - 1, held), my = lerp(ny - 3, sy - 3, held);
    if (t < 34) { wd_blob_ol(mx, my + 1.5f, 3.2f, 2.4f, 0, PAL_PAINT(PAINT_CARAMEL, 2), INK, WB_OUT); wd_blob_ol(mx, my - 1.2f, 4.2f, 3.2f, 0, PAL_PAINT(PAINT_CHOCOLATE, 2), INK, WB_OUT | WB_SHADE); }
    else if (t < 62) key_w(rig_mouth_x - 4, rig_mouth_y + 0.5f, 0.6f);
    else key_w(sx - 2, sy - 3 - 6 * k_pulse(t, 62, 10), 0.7f);
    word("CRUNCH", wd_sx(20), wd_sy(-52), t - 34, PAL_PAINT(PAINT_MAGENTA, 0));
    if (t >= 62) tk_sparkles((int)wd_sx(sx), (int)wd_sy(sy - 6), (int)(t - 62), 4, 10);
}
/* V12 800-879: "We saved a little egg for you," - the basket, the tea towel, the tag */
static void s_egg_gift(float t, float len) {
    float u = k_ease(t, 0, len), uu = u * u * (3 - 2 * u);
    wd_cam(lerp(4, 20, u), lerp(-14, 7, u), lerp(1.3f, 3.1f, uu));
    set_bakery(G0 + t, 0, k_ease(t, 8, 30), k_ease(t, 24, 36), G0 + t - 40);
    float px = lerp(74, 34, k_ease(t, 2, 14)) + 40 * k_ease(t, 34, 48), py = lerp(4, 9, k_ease(t, 2, 14));
    if (t < 48) set_paw(px, py, G0 + t);
    float wob = t >= 60 ? k_spring(t, 60, 1.5f, 0.9f, 0.12f) : 0;                 /* it wobbles on "you" */
    if (t >= 60) word("?", wd_sx(22 + wob * 3), wd_sy(-6), t - 61, PAL_PAINT(PAINT_MAGENTA, 0));
    (void)wob;
}
/* V13 880-919: "what's inside?" - everyone leans in, one head a beat */
static void egg_table(float t, float rot, float crack, float r) {
    wd_rect(-70, 8, 140, 60, PAL_RAMP(RAMP_WOOD, 4), PAL_RAMP(RAMP_WOOD, 2));
    wd_blob_ol(0, 8, 24, 6, 0, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 1), WB_OUT | WB_SHADE);
    for (int i = -3; i <= 3; i++) wd_line(i * 6, 4, i * 6.5f, 12, 0.5f, PAL_PAINT(PAINT_ROSE, 2));
    set_egg(0, 6, r, rot, crack, G0 + t);
}
static void v13_lean(float t, Pose *p, void *ctx) {
    float *c = ctx; float in = k_back(t, c[2], c[2] + 9, 1.4f), jerk = c[3] > 0 ? k_spring(t, c[3], 1, 0.75f, 0.14f) + (t >= c[3] ? 1 : 0) * 0.35f : 0;
    pose_rest(p, c[0] + (c[0] < 0 ? -40 : 40) * (1 - in), c[1]);
    p->turn = c[0] < 0 ? 0.8f : -0.8f; float dir = c[0] < 0 ? 1.0f : -1.0f;
    p->lean = dir * (0.32f * in - 0.5f * jerk); p->head_dx = dir * 2 * in; p->look_x = dir; p->look_y = 0.5f;
    p->eyes = jerk != 0 ? EY_WIDE : EY_DOT; p->mshape = MO_O; p->mouth = 0.4f + 0.5f * (jerk != 0); p->ears = 1 - 0.6f * fabsf(jerk); p->sq = 1 + 0.1f * fabsf(jerk);
    p->brow = 0.6f; p->armL = p->armR = 0.4f + 1.4f * (jerk != 0);
}
static void leaners(float t, float knock) {
    Skin s = sk_sunny(), n = sk_nana(), f = sk_fuzz(), pp = sk_pip(); pp.s = 0.7f;
    float a[4] = { -44, 30, 0, knock }, b[4] = { 46, 30, 10, knock ? knock + 1 : 0 }, c[4] = { -66, 10, 20, knock ? knock + 2 : 0 }, d[4] = { 68, 12, 26, knock ? knock + 3 : 0 };
    rig_shadow = 0;
    rig_play(&f, v13_lean, c, t, NULL); rig_play(&n, v13_lean, b, t, NULL); rig_play(&s, v13_lean, a, t, NULL); rig_play(&pp, v13_lean, d, t, NULL);
}
static void s_lean_in(float t, float len) {
    sky3(PAL_RAMP(RAMP_PEACH, 7), PAL_RAMP(RAMP_PEACH, 6), PAL_RAMP(RAMP_PASTEL_PINK, 6));
    wd_cam(0, -14, 1.9f + 0.15f * k_ease(t, 0, len));
    egg_table(t, 0.03f * sinf(t * 0.5f) * k_ease(t, 20, 40), 0, 17);
    leaners(t, 0);
}
/* V14 920-959: "We'll see!" - the egg knocks back. Everybody jumps (in a ripple) */
static void s_egg_knock(float t, float len) {
    sky3(PAL_RAMP(RAMP_PEACH, 7), PAL_RAMP(RAMP_PEACH, 6), PAL_RAMP(RAMP_PASTEL_PINK, 6));
    float k1 = 20, hit = k_spring(t, k1, 1, 1.0f, 0.2f);
    wd_cam(0, -14 - 1.5f * hit, 2.05f);
    egg_table(t, 0.16f * hit, 0, 17 * (1 + 0.05f * k_pulse(t, k1, 4)));
    leaners(t + 60, k1 + 60);
    word("KNOCK", wd_sx(34), wd_sy(-40), t - k1, PAL_PAINT(PAINT_MAGENTA, 0));
    if (t >= k1 && t < k1 + 3) tk_post_shake(0, 2);
    (void)len;
}

/* ============================================================== PRE-CHORUS (bars 25-32): three knocks */
/* P1 960-999: "Knock, knock! (Who's there?)" - at the Wall. Two knocks; then every head turns */
static void p1_cit(float t, Pose *p, void *ctx) {
    float *c = ctx; pose_rest(p, c[0], c[1]); float tu = k_antic(t, 20 + c[2], 27 + c[2], 0.3f);
    p->turn = lerp(-0.2f, 0.95f, tu); p->head_dx = 1.5f * tu; p->ears = 1 + 0.2f * tu; p->eyes = tu > 0.6f ? EY_WIDE : EY_HAPPY; p->look_x = tu;
    p->mshape = tu > 0.6f ? MO_O : MO_OPEN; p->mouth = 0.5f; p->sq = 1 + 0.07f * k_pulse(t, 22 + c[2], 6);
    if (t < 20) act_bob(p, gbeat(t), 1); else p->lean = 0.1f * tu;
}
static void wall_base(float t, float cx, float z, float shake) {
    sky_day(); wd_cam(cx, -34 + shake, z);
    ground(PAL_RAMP(RAMP_PEACH, 6), 0); for (int j = 1; j < 7; j++) wd_line(-600, j * 8.0f, 600, j * 8.0f, 0.4f, PAL_RAMP(RAMP_PEACH, 5));
    set_wall(t);
}
static void s_knock_wall(float t, float len) {
    float k = k_spring(fmodf(t, 10), 0, 2.0f, 1.3f, 0.3f) * (t < 20);
    wall_base(t, 96, 1.9f, k);
    lanterns(0, 112, -70, 6, 5, NULL, G0 + t);
    float out = t < 20 ? fabsf(k) * 0.8f : 0;
    wd_rect(128 - out, -34, 15, 8.5f, PAL_RAMP(RAMP_STONE, 5), PAL_RAMP(RAMP_STONE, 1));                      /* one brick is loose */
    for (int i = 0; i < 2; i++) { float a = t - i * 10; if (a >= 0 && a < 12) for (int q = 0; q < 5; q++) wd_blob_ol(122 - a * (0.6f + q * 0.25f), -30 + (q - 2) * 3 + a * a * 0.05f, 1.6f - a * 0.1f, 1.4f - a * 0.1f, 0, PAL_RAMP(RAMP_STONE, 6), PAL_RAMP(RAMP_STONE, 4), WB_OUT);
        word("KNOCK", wd_sx(120), wd_sy(-52 - i * 8), a, PAL_PAINT(PAINT_MAGENTA, 0)); }
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    Skin sk[4] = { sk_citizen(21), sk_steamy(), sk_citizen(25), sk_hattie() };
    for (int i = 0; i < 4; i++) { float c[3] = { 30 + i * 20, 8 + (i & 1) * 8, (float)(3 - i) }; rig_play(&sk[i], p1_cit, c, t, NULL); }
    if (t >= 20) { tk_text_outline(22, 22, "who's", PAL_WHITE, INK, 1); if (t >= 30) tk_text_outline(56, 22, "there?", PAL_WHITE, INK, 1); }
    (void)len;
}
/* P2 1000-1039: "NO-BO-DY!" - the Mayor steps into the lens. Three poses, one a beat; then the sweat */
static void s_nobody(float t, float len) {
    int k = (int)(t / 10); if (k > 3) k = 3;
    float a = t - k * 10, pop = k_back(a, 0, 5, 2.4f);
    burst(120, 96, k & 1 ? PAL_RAMP(RAMP_PASTEL_PINK, 6) : PAL_PAINT(PAINT_LEMON, 2), PAL_UI_CREAM, 0.3f * k, 9);
    wd_cam(0, -60, 2.3f + 0.25f * k_pulse(a, 0, 5) * (k < 3));
    Mayor m; giggs(&m, 0, 6 + 60 * (1 - k_back(t, -2, 4, 1.5f)), 1.5f, t, (float)k * 10);
    m.flip = 1; m.expr = k < 3 ? MX_HAPPY : MX_WORRY; m.squash = 1 + 0.07f * (1 - pop); m.fan = k == 0 ? pop : 0.5f; m.flutter = 0.7f; m.brow_up = 0.8f;
    m.mouth = k < 3 ? 0.9f * (1 - a / 10) : 0.15f;
    if (k == 0) { m.armL = 1.6f * pop; m.armR = 1.6f * pop; }                              /* arms wide: nothing behind me */
    else if (k == 1) { m.armL = 1.6f - 0.7f * pop; m.armR = 1.6f - 0.7f * pop; m.head_tilt = 0.22f * pop; m.lean = 0.06f * pop; }   /* a shrug */
    else if (k == 2) { m.armL = 0.6f; m.armR = 0.9f + 1.7f * pop; m.head_tilt = -0.1f; m.eye_pop = 0.3f; }                         /* thumb up */
    else { m.armL = 0.5f; m.armR = 2.4f - 1.6f * k_ease(a, 0, 8); m.look_x = k_ease(a, 2, 6); m.eye_pop = 0.4f; }                   /* ...and a glance back */
    mayor_draw(&m);
    static const char *W[3] = { "NO", "BO", "DY!" };
    for (int i = 0; i <= k && i < 3; i++) { float b = t - i * 10, sc = k_back(b, 0, 4, 3); tk_text_outline(22 + i * 62 + (i == 2 ? 6 : 0), (int)(20 - 4 * sc + i * 6), W[i], PAL_PAINT(PAINT_MAGENTA, 1), PAL_WHITE, 3); }
    if (k == 3) { float dy = a * 0.9f; wd_blob_ol(mayor_head_x + 13, mayor_head_y - 8 + dy, 1.8f, 2.6f, 0, PAL_PAINT(PAINT_SKY, 2), INK, WB_OUT); }
    if (a < 2 && k < 3) tk_post_shake((int)(2 - a), 0);
    (void)len;
}
/* P3 1040-1079: "Knock, knock! (Who's there?)" - the sealed gate. Seven padlocks jump; Pip points */
static void p3_pip(float t, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, 150, 10); p->turn = 0.8f;
    float pt = k_antic(t, 18, 25, 0.3f);
    act_jump(p, t, 2, 7, 5); act_jump(p, t, 12, 7, 5); act_jump(p, t, 28, 8, 7);
    p->armR = 0.4f + 1.35f * pt; p->elbR = 0.1f; p->eyes = EY_WIDE; p->look_x = 1; p->mshape = MO_OPEN; p->mouth = 0.4f + 0.5f * pt; p->armL = 0.9f; p->elbL = -1.0f; p->brow = 0.8f;
}
static void gate_set(float t, float knock_until, float cx, float z) {
    float k = t < knock_until ? k_spring(fmodf(t, 10), 0, 1.6f, 1.3f, 0.3f) : 0;
    wall_base(t, cx, z, k);
    float bump[7]; for (int i = 0; i < 7; i++) { float a = fmodf(t, 10) - (i % 3); bump[i] = t < knock_until && a >= 0 ? 3.2f * fabsf(sinf(a * 0.9f)) * expf(-a * 0.35f) : 0; }
    gate(200, 1.0f, bump, t < knock_until ? 1.6f * fabsf(k) : 0);
}
static void s_knock_gate(float t, float len) {
    gate_set(t, 20, 184, 2.0f);
    for (int i = 0; i < 2; i++) word("KNOCK", wd_sx(200), wd_sy(-74 - i * 6), t - i * 10, PAL_PAINT(PAINT_MAGENTA, 0));
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    Skin p = sk_pip(); p.s = 0.75f; rig_play(&p, p3_pip, NULL, t, NULL);
    if (t >= 20) { tk_text_outline(16, 26, "who's", PAL_WHITE, INK, 1); if (t >= 30) tk_text_outline(50, 26, "there?", PAL_WHITE, INK, 1); }
    (void)len;
}
/* P4 1080-1119: "Just the weather!" - an umbrella, on a cloudless day. A wisp from the keyhole tips his hat */
static void umbrella(float hx, float hy, float open, float rot) {
    float tx = hx + sinf(rot) * 24, ty = hy - cosf(rot) * 24;
    wd_line(hx, hy + 2, tx, ty, 0.8f, PAL_PAINT(PAINT_CHOCOLATE, 1));
    float w = 4 + 15 * open, h = 12 - 5 * open;
    for (int i = -2; i <= 2; i++) wd_blob_ol(tx + i * w * 0.38f, ty + h * 0.45f, w * 0.26f, h * 0.5f, 0, i & 1 ? PAL_WHITE : PAL_PAINT(PAINT_BUBBLEGUM, 1), INK, WB_OUT);
    wd_blob_ol(tx, ty, w, h, 0, PAL_PAINT(PAINT_BUBBLEGUM, 1), INK, WB_OUT | WB_SHADE);
    for (int i = -1; i <= 1; i++) wd_line(tx + i * w * 0.5f, ty + h * 0.6f, tx, ty - h, 0.4f, PAL_PAINT(PAINT_ROSE, 0));
    wd_blob_ol(tx, ty - h, 1.2f, 1.2f, 0, PAL_PAINT(PAINT_LEMON, 2), INK, WB_OUT);
}
static void p4_pip(float t, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, 152, 10); p->turn = 0.5f; float up = k_ease(t, 12, 20);
    p->head_tilt = -0.25f * up; p->look_y = -up; p->eyes = EY_DOT; p->mshape = MO_FLAT; p->brow = -0.3f * up; p->armL = 0.9f; p->elbL = -1.0f; p->ears = 1 - 0.3f * up;
}
static void s_weather(float t, float len) {
    gate_set(t, 0, 180, 2.0f);
    float w = c01((t - 12) / 22.0f);                                       /* the wisp: out of the keyhole, up, and over to his hat */
    for (int i = 0; i < 9; i++) { float u = w - i * 0.05f; if (u <= 0) continue; float x = 200 - 30 * u * u, y = -27 - 26 * sinf(u * PI * 0.8f) + 2 * sinf(t * 0.3f + i); wd_blob_ol(x, y, 2.6f - i * 0.2f, 2.2f - i * 0.18f, 0, PAL_PAINT(PAINT_GRAPE, 2), PAL_PAINT(PAINT_GRAPE, 1), WB_OUT); }
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    Skin p = sk_pip(); p.s = 0.75f; rig_play(&p, p4_pip, NULL, t, NULL);
    Mayor m; float snap = k_back(t, 9, 14, 2.8f), tip = k_spring(t, 32, 0.5f, 0.7f, 0.14f);
    giggs(&m, 168, 12, 0.95f, t, 10); m.flip = -1;
    m.expr = t < 10 ? MX_NEUTRAL : MX_HAPPY; m.armR = 1.3f + 0.9f * snap; m.squash = 1 - 0.06f * k_pulse(t, 6, 4) + 0.05f * k_pulse(t, 10, 5);
    m.mouth = t >= 10 && t < 30 ? 0.6f * fabsf(sinf(t * 0.6f)) : 0; m.hat_tilt = tip + (t >= 32 ? 0.25f * (1 - k_ease(t, 36, 40)) : 0); m.armL = t >= 34 ? 0.5f + 2.3f * k_back(t, 34, 39, 1.5f) : 0.5f; m.fan = 0.4f;
    m.look_x = -0.3f; m.brow_up = 0.6f;
    mayor_draw(&m);
    umbrella(mayor_hand_x[1], mayor_hand_y[1], snap, -0.1f);
    word("FWUMP", wd_sx(160), wd_sy(-66), t - 10, PAL_PAINT(PAINT_MAGENTA, 0));
    (void)len;
}
/* P5 1120-1159: "Knock-knock-knock-knock!" - the third knock comes from inside the egg. Four cuts, each closer */
static void s_knock_egg(float t, float len) {
    int k = (int)((G0 - 1120) / 10 + 0.5f);
    static const uint8_t BG[4][2] = { { PAL_RAMP(RAMP_PEACH, 7), PAL_RAMP(RAMP_PEACH, 6) }, { PAL_RAMP(RAMP_PASTEL_PINK, 7), PAL_RAMP(RAMP_PASTEL_PINK, 6) }, { PAL_PAINT(PAINT_LEMON, 2), PAL_UI_CREAM }, { PAL_WHITE, PAL_PAINT(PAINT_LEMON, 2) } };
    burst(120, 90, BG[k][0], BG[k][1], 0.2f * k + t * 0.01f, 10);
    float hit = k_spring(t, 0, 1, 1.2f, 0.25f);
    wd_cam(0, -16 - k * 2.5f - hit, 1.5f + k * 0.55f);
    egg_table(t, 0.12f * hit * (k & 1 ? -1 : 1), 2.0f + k * 2.2f, 17 * (1 + 0.04f * fabsf(hit)));
    word("KNOCK", 120 + (k & 1 ? 46 : -46), 30 + k * 4, t, PAL_PAINT(PAINT_MAGENTA, 0));
    if (t < 2) tk_post_shake(k & 1 ? 2 : -2, 0);
    (void)len;
}
/* P6 1160-1199: "(Who's there? Who's there?)" - the brick wipe splits the screen: both sides listen, mirrored */
static uint8_t g_half[TH][TW];
static void p6_listen(float t, Pose *p, void *ctx) {
    float *c = ctx; pose_rest(p, c[0], c[1]); float dir = c[2];
    float ph = fmodf(t, 20), in = k_antic(ph, 0, 7, 0.25f) - k_ease(ph, 10, 16);
    p->turn = dir * 0.9f; p->lean = dir * 0.22f * in; p->head_tilt = dir * 0.2f * in; p->head_dx = dir * 1.5f * in; p->look_x = dir;
    p->armR = dir > 0 ? 0.4f + 1.6f * in : 0.4f; p->armL = dir < 0 ? 0.4f + 1.6f * in : 0.4f; p->elbR = p->elbL = 0.9f * in;      /* a paw cupped to the ear */
    p->eyes = EY_DOT; p->mshape = in < 0.3f ? MO_O : MO_FLAT; p->mouth = 0.5f; p->ears = 1; p->brow = 0.5f;
}
static void s_split_listen(float t, float len) {
    /* right: Hellvile, the same people-shaped shadows, the same move */
    sky3(PAL_PAINT(PAINT_JET, 2), PAL_PAINT(PAINT_BLOOD, 0), PAL_PAINT(PAINT_CHERRY, 0)); wd_cam(-52, -26, 2.0f); ground(PAL_PAINT(PAINT_BLOOD, 0), 0);
    for (uint32_t i = 0; i < 12; i++) { float y = fmodf(hashf(i) * 160 - t * (0.4f + hashf(i + 5)) + 1600, 160); tk_px(130 + (int)(hashf(i + 20) * 110), (int)y, PAL_PAINT(PAINT_HELLFIRE, 2)); }
    rig_shadow = 0;
    for (int i = 0; i < 3; i++) { Skin s = sk_shade(40 + i); s.s = i == 1 ? 1.0f : 0.9f; float cs[3] = { -30 + i * 25.0f, 6 + (i & 1) * 2, -1 }; rig_play(&s, p6_listen, cs, t, NULL); }
    memcpy(g_half, tk_fb, sizeof g_half);
    /* left: HaHaland, round the egg's table, ears to the Wall */
    sky_day(); wd_cam(52, -26, 2.0f); ground(PAL_RAMP(RAMP_PEACH, 6), 0);
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    Skin a = sk_sunny(), b = sk_nana(), c = sk_fuzz();
    float ca[3] = { 30, 6, 1 }, cb[3] = { 4, 4, 1 }, cc[3] = { -20, 8, 1 };
    rig_play(&c, p6_listen, cc, t, NULL); rig_play(&b, p6_listen, cb, t, NULL); rig_play(&a, p6_listen, ca, t, NULL);
    for (int y = 0; y < TH; y++) memcpy(&tk_fb[y][TW / 2], &g_half[y][TW / 2], TW / 2);
    brick_strip(k_out(t, -2, 6), 12);
    (void)len;
}
/* P7 1200-1239: "Oh! Wait! It's just" - Sunny lifts the egg; three faces lit by it, one a beat */
static void p7_lift(float t, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, 0, 8); float up = k_antic(t, 0, 7, 0.4f);
    p->sq = 1 - 0.2f * k_pulse(t, 0, 4) + 0.12f * up; act_cheer(p, c01(up)); p->eyes = EY_STAR; p->mshape = MO_OPEN; p->mouth = 0.9f; p->look_y = -1; p->head_tilt = 0; p->ears = 1.1f;
}
static void s_oh_wait(float t, float len) {
    int k = (int)((G0 - 1200) / 10 + 0.5f); float pop = k_back(t, 0, 5, 2.4f);
    burst(120, k == 0 ? 40 : -20, PAL_PAINT(PAINT_LEMON, 2), PAL_WHITE, t * 0.03f + k, 14);
    rig_shadow = 0;
    if (k == 0) {
        wd_cam(0, -38, 2.2f); Skin s = sk_sunny(); rig_play(&s, p7_lift, NULL, t, NULL);
        float ex = (rig_hand_x[0] + rig_hand_x[1]) * 0.5f, ey = rig_top_y + 3;
        set_egg(ex, ey, 7.5f, 0.1f * k_spring(t, 5, 1, 1, 0.2f), 9, G0 + t);
    } else if (k == 1) {
        wd_cam(0, -30, 3.3f * (0.8f + 0.2f * pop)); Skin s = sk_nana(); Pose p; pose_rest(&p, 0, 6); p.eyes = EY_WIDE; p.look_y = -1; p.mshape = MO_O; p.mouth = 0.7f; p.armL = p.armR = 2.3f; p.elbL = p.elbR = -1.4f; p.sq = 0.92f + 0.08f * pop; rig_draw(&s, &p, NULL, G0 + t);
    } else if (k == 2) {
        wd_cam(0, -26, 3.0f * (0.8f + 0.2f * pop)); Skin f = sk_fuzz(), q = sk_pip(); q.s = 0.7f; Pose p; pose_rest(&p, -10, 8); p.eyes = EY_STAR; p.look_y = -1; p.look_x = 0.4f; p.mshape = MO_OPEN; p.mouth = 0.8f; p.sq = 0.92f + 0.08f * pop; p.turn = 0.3f; rig_draw(&f, &p, NULL, G0 + t);
        pose_rest(&p, 16, 10); p.eyes = EY_STAR; p.look_y = -1; p.mshape = MO_OPEN; p.mouth = 0.9f; p.armR = 2.7f; p.armL = 0.9f; p.elbL = -1; p.lift = 5 * k_pulse(t, 0, 10); p.turn = -0.3f; rig_draw(&q, &p, NULL, G0 + t);
    } else {
        wd_cam(0, -56, 2.7f * (0.8f + 0.2f * pop)); Mayor m; giggs(&m, 0, 4, 1.5f, t, 0); m.expr = MX_SHOCK; m.eye_pop = 0.8f; m.look_y = -1; m.mouth = 0.5f; m.armR = 2.4f; m.hat_tilt = 0.15f; mayor_draw(&m);
        umbrella(mayor_hand_x[1], mayor_hand_y[1], 1, 0.25f);
    }
    (void)len;
}
/* P8 1240-1279: "our -" the crack runs round the shell, light pours out; the snare roll */
static void s_crack(float t, float len) {
    float u = t / len;
    burst(120, 70, PAL_WHITE, PAL_PAINT(PAINT_LEMON, 2), t * 0.05f, 16);
    speedlines(PAL_WHITE, t * 1.5f, 1, 10, 3, 0, 160);
    float sh = 3.0f * u;
    wd_cam(sinf(t * 2.3f) * sh * 0.3f, -22 + cosf(t * 3.1f) * sh * 0.3f, 2.6f + 1.6f * u * u);
    set_egg(0, 0, 18, 0.05f * sinf(t * 1.9f) * (1 + 2 * u), 9 + 30 * u, G0 + t);
    for (int i = 0; i < 8; i++) { float a = i * PI / 4 + t * 0.02f, r0 = 12 + 3 * sinf(t * 0.5f + i), r1 = r0 + 30 * u; wd_line(cosf(a) * r0, -20 + sinf(a) * r0, cosf(a) * r1, -20 + sinf(a) * r1, 1.2f + 2 * u, PAL_WHITE); }
    if (t >= len - 8) tk_post_flash(PAL_WHITE, (int)(1.4f * (t - (len - 8))));
}

/* ============================================================== CHORUS (bars 33-48) */
/* C1 1280-1319: "BOREagotchi TIME! (hey!)" - the hatch, on the downbeat */
static void s_hatch(float t, float len) {
    float pose = t >= 20 ? k_back(t, 20, 26, 2.6f) : 0;
    burst(120, 84, t >= 20 ? PAL_PAINT(PAINT_LEMON, 2) : PAL_RAMP(RAMP_PASTEL_PINK, 6), t >= 20 ? PAL_UI_PINK : PAL_RAMP(RAMP_PASTEL_PINK, 7), t * 0.02f, 12);
    wd_cam(0, -20 - 2 * pose, 3.0f + 0.5f * pose);
    float up = k_back(t, 0, 7, 2.2f), hop = t >= 30 ? 5 * k_pulse(t, 30, 9) : 0;
    wd_blob_ol(0, 6, 15, 4, 0, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 1), WB_OUT | WB_SHADE);                       /* the towel */
    for (int i = 0; i < 7; i++) {                                                                               /* the shell flies apart */
        float a = -PI * 0.95f + i * PI * 0.15f, sp = 2.2f + (i % 3) * 0.8f, x = cosf(a) * sp * t, y = -12 + sinf(a) * sp * t + 0.12f * t * t;
        float r = t * 0.3f + i; if (y > 60) continue;
        wd_tri(x + cosf(r) * 5, y + sinf(r) * 5, x + cosf(r + 2.1f) * 5, y + sinf(r + 2.1f) * 5, x + cosf(r + 4.2f) * 5, y + sinf(r + 4.2f) * 5, PAL_PAINT(PAINT_BONE, 2));
    }
    wd_quad(-9, 4, 9, 4, 7, -1, -7, -1, PAL_PAINT(PAINT_BONE, 2), INK);                                         /* the bottom half stays */
    for (int i = -2; i <= 2; i++) wd_tri(i * 3.4f - 1.7f, -1, i * 3.4f + 1.7f, -1, i * 3.4f, -3.4f, PAL_PAINT(PAINT_BONE, 2));
    rig_shadow = 0;
    rig_pet(0, 2 - 9 * up - hop, 2.4f, G0 + t, 0, 1 + 0.25f * (1 - up) * (t < 8) - 0.18f * k_pulse(t, 20, 5), t >= 20 ? 1 : t > 8 ? 2 : 0, 0);
    if (t < 6) tk_post_flash(PAL_WHITE, (int)(10 - t * 2));
    if (t >= 20) { tk_sparkles(120, 70, (int)(t - 20), 7, 46); tk_hearts(120, 50, (int)(t - 20), 3); }
    if (t >= 30) { bubble_side = 1; bubble("beep.", 5, (int)wd_sx(5), (int)wd_sy(-16 - hop)); bubble_side = 0; }
    (void)len;
}
/* C2 1320-1359: "Feed it, hug it, watch it run!" - three cuts in a bar */
static void c2_hug(float t, Pose *p, void *ctx) { (void)ctx; pose_rest(p, -8, 8); p->turn = 0.6f; float u = k_back(t, -2, 4, 2); act_hug(p, u, 1); p->eyes = EY_CLOSED; p->mshape = MO_SMILE; p->head_tilt = 0.2f * u; p->blush = 1; p->sq = 1 - 0.05f * k_pulse(t, 3, 5); }
static void c2_chase(float t, Pose *p, void *ctx) { (void)ctx; float go = k_antic(t, 2, 14, 0.25f); pose_rest(p, -40 + 60 * go, 8); p->turn = 1; act_run(p, t / 7.0f, c01(go * 2)); p->eyes = EY_WIDE; p->mshape = MO_OPEN; p->mouth = 0.8f; act_cheer(p, 0.25f); }
static void s_feed(float t, float len) {
    int k = (int)((G0 - 1320) / 10 + 0.5f); if (k > 2) k = 2;
    static const uint8_t BG[3][2] = { { PAL_PAINT(PAINT_MINT, 2), PAL_UI_MINT }, { PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_RAMP(RAMP_PASTEL_PINK, 7) }, { PAL_PAINT(PAINT_SKY, 2), PAL_WHITE } };
    rig_shadow = 0;
    if (k == 0) {                                          /* a muffin, in an arc, into a mouth that opens too wide */
        burst(120, 90, BG[0][0], BG[0][1], t * 0.03f, 9); wd_cam(0, -14, 3.6f);
        float u = c01(t / 6.0f), mx = lerp(-26, 0, u), my = lerp(-6, -10, u) - 16 * 4 * u * (1 - u) * 0.5f;
        rig_pet(0, 0, 2.6f, G0 + t, -0.5f, t < 6 ? 1.0f + 0.1f * u : 1 - 0.22f * k_pulse(t, 6, 4), t < 6 ? 4 : 1, 0);
        if (t < 6) { wd_blob_ol(mx, my + 1.5f, 2.6f, 2.0f, 0, PAL_PAINT(PAINT_CARAMEL, 2), INK, WB_OUT); wd_blob_ol(mx, my - 1, 3.4f, 2.6f, 0, PAL_PAINT(PAINT_CHOCOLATE, 2), INK, WB_OUT | WB_SHADE); }
        word("CHOMP", 170, 40, t - 6, PAL_PAINT(PAINT_MAGENTA, 0));
    } else if (k == 1) {                                   /* a hug: cheek to cheek, and it squashes */
        burst(120, 90, BG[1][0], BG[1][1], -t * 0.03f, 9); wd_cam(0, -14, 3.2f);
        float u = k_back(t, -2, 4, 2);
        rig_pet(7, 6, 2.0f, G0 + t, -1, 1 - 0.2f * u, 1, 0);
        Skin s = sk_sunny(); rig_play(&s, c2_hug, NULL, t, NULL);
        heart_w(14, -22 - t * 0.8f, 2.5f + 0.2f * t, PAL_UI_RED);
    } else {                                               /* and it is gone: Sunny goes after it, ears last */
        speedlines(PAL_WHITE, t, 1, 14, 5, 0, 160);
        sky_day(); speedlines(PAL_WHITE, t, 1, 12, 5, 10, 120); wd_cam(0, -18, 2.4f); ground(PAL_RAMP(RAMP_PEACH, 6), 12);
        rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
        float px = 10 + t * t * 0.55f; rig_pet(px, 10 - 3 * fabsf(sinf(t * 0.9f)), 1.5f, G0 + t, 1, 1.15f, 1, 0);
        for (int i = 0; i < 4; i++) wd_blob_ol(px - 8 - i * 6, 8 - i, 3 - i * 0.6f, 2.2f - i * 0.4f, 0, PAL_WHITE, PAL_GRAY_L, WB_OUT);
        Skin s = sk_sunny(); rig_play(&s, c2_chase, NULL, t, NULL);
    }
    (void)len;
}
/* C3 1360-1399: "BOREagotchi TIME! (hey!)" - the run. The cast joins one a beat; everyone jumps on "hey" */
static void c3_run(float t, Pose *p, void *ctx) {
    float *c = ctx; float in = k_out(t, c[2], c[2] + 9);
    pose_rest(p, c[0] - 130 * (1 - in), c[1]); p->turn = 1;
    act_run(p, (G0 + t) / 8.0f + c[3], 1); act_jump(p, t, 28, 10, 13 + c[3] * 6);
    p->eyes = EY_HAPPY; p->mshape = MO_OPEN; p->mouth = 0.7f; if (t >= 26 && t < 40) act_cheer(p, k_ease(t, 26, 30));
}
static void run_world(float t, float sp, uint8_t gnd) {
    float sc = t * sp;                                   /* the shot is short: the world is long enough, nothing wraps */
    sky_day(); clouds((G0 + t) * 3, 0.3f);
    wd_cam(sc * 0.25f, -30, 1.5f); hills(-200, 10, PAL_RAMP(RAMP_GRASS, 6), 60);
    wd_cam(-40 + sc * 0.6f, -30, 1.9f); town_row(-160, 9, 1.0f);
    wd_cam(-90 + sc, -26, 2.0f); ground(gnd, 0);
    for (int i = -3; i < 6; i++) { wd_rect(i * 100 - 1, -52, 2.4f, 52, PAL_PAINT(PAINT_TEAL, 0), 0); wd_blob_ol(i * 100, -54, 3, 3, 0, PAL_PAINT(PAINT_LEMON, 2), INK, WB_OUT); wd_rect(i * 100 + 20, 3, 34, 1.6f, PAL_RAMP(RAMP_PEACH, 5), 0); }
    wd_cam(0, -26, 2.0f);
}
static void s_run(float t, float len) {
    run_world(t, 7, PAL_RAMP(RAMP_PEACH, 6));
    speedlines(PAL_WHITE, t, 1, 8, 9, 6, 60);
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    Skin f = sk_fuzz(), n = sk_nana(), p = sk_pip(), s = sk_sunny(), h = sk_hattie(); p.s = 0.7f;
    float cf[4] = { -42, 4, 16, 0.3f }, cn[4] = { -22, 0, 8, 0.55f }, ch[4] = { -62, 8, 22, 0.8f }, cp[4] = { 0, 10, 2, 0.15f }, cs[4] = { 22, 6, -30, 0 };
    rig_play(&h, c3_run, ch, t, NULL); rig_play(&f, c3_run, cf, t, NULL); rig_play(&n, c3_run, cn, t, NULL);
    Pose ps; rig_play(&s, c3_run, cs, t, &ps);
    rig_pet(rig_head_x + 1, rig_top_y + 1.5f - 1.5f * fabsf(sinf((G0 + t) * 0.4f)), 1.0f, G0 + t, 1, 1, 1, 0);
    rig_play(&p, c3_run, cp, t, NULL);
    if (t >= 30) tk_text_outline(170, 20, "HEY!", PAL_PAINT(PAINT_LEMON, 2), PAL_PAINT(PAINT_MAGENTA, 0), 2);
    (void)len;
}
/* C4 1400-1439: "Half the park and all the fun!" - crane up: a Wall, and the same run on the other side of it.
 * Both sides run AT the Wall, toward each other. HaHaland is always screen left, Hellvile screen right. */
static void c4_run(float t, Pose *p, void *ctx) {
    float *c = ctx; pose_rest(p, c[0] + c[2] * t * 1.3f, c[1]); p->turn = c[2]; act_run(p, (G0 + t) / 8.0f + c[3], 1); p->eyes = EY_HAPPY; p->mshape = MO_OPEN; p->mouth = 0.6f;
}
static void park_two_halves(float t, float cx, float cy, float z) {
    sky_day(); wd_cam(cx, cy, z);
    wd_rect(0, -1000, 3000, 1400, PAL_PAINT(PAINT_JET, 2), 0);
    wd_rect(0, -1000, 3000, 940, PAL_PAINT(PAINT_BLOOD, 0), 0); wd_dither(0, -420, 3000, 360, PAL_PAINT(PAINT_CHERRY, 0), 7);
    for (int i = 0; i < 7; i++) { wd_rect(30 + i * 54, -40 - (i * 13) % 26, 30, 46 + (i * 13) % 26, PAL_PAINT(PAINT_JET, 1), 0); wd_rect(48 + i * 54, -30 - (i * 13) % 26, 4, 5, PAL_PAINT(PAINT_HELLFIRE, 2), 0); wd_tri(30 + i * 54, -40 - (i * 13) % 26, 60 + i * 54, -40 - (i * 13) % 26, 45 + i * 54, -58 - (i * 13) % 26, PAL_PAINT(PAINT_JET, 1)); }
    hills(-770, 9, PAL_RAMP(RAMP_GRASS, 6), 56); town_row(-362, 7, 1.0f);
    wd_rect(-3000, 0, 3000, 400, PAL_RAMP(RAMP_PEACH, 6), 0); wd_rect(0, 0, 3000, 400, PAL_PAINT(PAINT_BLOOD, 0), 0); wd_dither(0, 0, 3000, 400, PAL_PAINT(PAINT_CHERRY, 0), 5);
    lanterns(-190, -20, -64, 8, 6, NULL, G0 + t);
    wd_rect(-11, -150, 22, 156, PAL_RAMP(RAMP_STONE, 4), PAL_RAMP(RAMP_STONE, 1));                             /* the Wall */
    for (int r = 0; r < 16; r++) { wd_line(-11, -150 + r * 9.6f, 11, -150 + r * 9.6f, 0.5f, PAL_RAMP(RAMP_STONE, 1)); wd_line((r & 1) ? -3.5f : 3.5f, -150 + r * 9.6f, (r & 1) ? -3.5f : 3.5f, -140.4f + r * 9.6f, 0.5f, PAL_RAMP(RAMP_STONE, 1)); }
    for (int c = 0; c < 3; c++) wd_tri(-11 + c * 7.3f, -150, -3.7f + c * 7.3f, -150, -7.3f + c * 7.3f, -158, PAL_RAMP(RAMP_STONE, 2));
}
static void s_two_halves(float t, float len) {
    float u = k_ease(t, 0, len - 6);
    park_two_halves(t, lerp(-84, 0, u), lerp(-24, -58, u), lerp(1.9f, 0.82f, u));
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    Skin sk[5] = { sk_hattie(), sk_fuzz(), sk_nana(), sk_pip(), sk_sunny() }; sk[3].s = 0.7f;
    for (int i = 0; i < 5; i++) { float c[4] = { -150 + i * 18.0f, 6 + (i & 1) * 4, 1, i * 0.23f }; rig_play(&sk[i], c4_run, c, t, NULL); }
    rig_shadow = 0;
    for (int i = 0; i < 5; i++) { Skin s = sk_shade(60 + i); float c[4] = { 150 - i * 18.0f, 6 + (i & 1) * 4, -1, i * 0.23f }; rig_play(&s, c4_run, c, t, NULL); }
}
/* C5-C7 1440-1474: "Smile, smile, smile!" - three faces smiling a little too hard */
static void s_smile(float t, float len) {
    int k = G0 < 1445 ? 0 : G0 < 1455 ? 1 : 2; float pop = k_back(t, 0, 5, 2.6f);
    static const uint8_t BG[3][2] = { { PAL_PAINT(PAINT_MINT, 2), PAL_WHITE }, { PAL_PAINT(PAINT_LEMON, 2), PAL_UI_CREAM }, { PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_WHITE } };
    burst(120, 80, BG[k][0], BG[k][1], k * 0.4f + t * 0.02f, 11);
    rig_shadow = 0;
    if (k == 0) { wd_cam(2, -58, 2.9f * (0.75f + 0.25f * pop)); Mayor m; giggs(&m, 0, 0, 1.5f, t, 0); m.expr = MX_HAPPY; m.mouth = 0.85f; m.brow_up = 1; m.eye_pop = 0.25f; m.fan = 1; m.head_tilt = 0.06f * sinf(t * 2.0f); mayor_draw(&m); }
    else { Skin s = k == 1 ? sk_nana() : sk_hattie(); wd_cam(0, -24, 4.2f * (0.75f + 0.25f * pop));
        Pose p; pose_rest(&p, 0, 6); p.eyes = k == 1 ? EY_HAPPY : EY_WIDE; p.mshape = MO_GRIN; p.mouth = 0.9f; p.blush = 1; p.head_tilt = k == 1 ? 0.1f : -0.1f; p.blink = k == 2 && ((int)t % 5 == 3); p.sweat = k == 2; p.look_x = 0; rig_draw(&s, &p, NULL, G0 + t); }
    tk_star(k == 1 ? 60 : 184, 40, (int)(3 + 4 * k_pulse(t, 2, 8)), PAL_WHITE);
    (void)len;
}
/* C8 1475-1519: "There's NO-thing to SEE here!" - first person. The filter drops on "NO-"; the sticker lands on "SEE" */
static char cor_cell(int x, int y) { return (y == 3 && x >= 1 && x <= 12) ? '.' : '#'; }
static uint8_t cor_wall(char c, int mx, int my, float u, float v) {
    (void)c; (void)my;
    if (v > 0.86f) return PAL_PAINT(PAINT_BUBBLEGUM, 1);
    if (v < 0.12f) return PAL_PAINT(PAINT_ROSE, 0);
    return ((int)(u * 6) + mx) & 1 ? PAL_RAMP(RAMP_PASTEL_PINK, 6) : PAL_UI_CREAM;
}
static uint8_t cor_floor(float wx, float wy) { return ((int)(wx * 2) + (int)(wy * 2)) & 1 ? PAL_PAINT(PAINT_MINT, 2) : PAL_UI_MINT; }
static uint8_t cor_ceil(float wx, float wy) { (void)wy; return ((int)(wx * 2)) & 1 ? PAL_PAINT(PAINT_LAVENDER, 2) : PAL_PAINT(PAINT_SKY, 2); }
static const FpMap COR = { cor_cell, cor_wall, cor_floor, cor_ceil, PAL_RAMP(RAMP_PASTEL_PINK, 7), 0.05f };
static void s_corridor(float t, float len) {
    float no = 5, see = 25, here = 35;
    fp_camera(2.0f + t * 0.035f, 3.5f, 0, sinf(t * 0.5f) * 1.5f);
    fp_render(&COR);
    for (int y = FP_VH; y < TH; y++) for (int x = 0; x < TW; x++) tk_fb[y][x] = tk_fb[FP_VH - 1 - (y - FP_VH) / 2][x];          /* fill under the view */
    if (t < no) { float d = 1.5f - t * 0.2f; if (fp_sprite(2.0f + t * 0.035f + d, 3.5f, 0.45f, 0.02f)) puff_demon(0, 0, 2.2f, G0 + t, -1); }
    float truth = t >= no && t < see ? 1 : 0;
    if (truth > 0) tk_post_hellify(16);
    if (t >= no) { tk_gibs(120, 76, (int)(t - no), 7); fp_lens_blood((int)((int)(t - no) / 2 * 2), 3); }
    if (t >= no && t < no + 12) word("SPLAT", 60, 40, t - no, PAL_WHITE);
    if (t >= see) {
        float sc = lerp(2.4f, 1.0f, k_back(t, see, see + 5, 2.0f)), wob = k_spring(t, see + 5, 0.12f, 0.9f, 0.2f);
        sticker(120, 74, sc, 0.26f + wob, t >= here);
        if (t >= here) { float dr = (t - here) * 0.9f; tk_rect(92, 112, 2, (int)dr, PAL_UI_RED); tk_rect(91, 112 + (int)dr, 4, 2, PAL_UI_RED); }
        if (t < see + 3) tk_post_shake(0, (int)(3 - (t - see)));
    }
    (void)len;
}
/* C9 1520-1559: "Lovely, lovely" - the Mayor strolls under an umbrella in the sunshine; the storm is behind the Wall */
static void storm(float t, float x0) {
    for (int i = 0; i < 7; i++) wd_blob_ol(x0 + i * 26 + 3 * sinf(t * 0.04f + i), -150 - (i % 3) * 9, 24, 13, 0, PAL_PAINT(PAINT_GRAPE, i & 1), PAL_PAINT(PAINT_GRAPE, 0), 0);
    for (int k = 0; k < 2; k++) { float a = t - (k ? 31 : 11); if (a >= 0 && a < 3) { float lx = x0 + 60 + k * 50; wd_line(lx, -140, lx - 6, -126, 1.2f, PAL_PAINT(PAINT_LEMON, 2)); wd_line(lx - 6, -126, lx + 2, -124, 1.2f, PAL_PAINT(PAINT_LEMON, 2)); wd_line(lx + 2, -124, lx - 5, -110, 1.2f, PAL_PAINT(PAINT_LEMON, 2)); } }
    for (uint32_t i = 0; i < 26; i++) { float x = x0 + hashf(i) * 180, y = -136 + fmodf(hashf(i + 30) * 40 + t * 3.5f, 30); wd_line(x, y, x - 1, y + 4, 0.4f, PAL_PAINT(PAINT_LAVENDER, 1)); }
}
static void s_lovely(float t, float len) {
    float u = t / len;
    sky_day(); clouds(G0 + t, 0.3f);
    wd_cam(64 + 16 * u, -80, 0.98f);
    storm(G0 + t, 116);
    hills(-160, 6, PAL_RAMP(RAMP_GRASS, 6), 56); ground(PAL_RAMP(RAMP_PEACH, 6), 0); for (int j = 1; j < 7; j++) wd_line(-600, j * 8.0f, 600, j * 8.0f, 0.4f, PAL_RAMP(RAMP_PEACH, 5));
    set_wall(t);
    lanterns(-40, 110, -74, 7, 6, NULL, G0 + t);
    wd_blob_ol(-20, -128, 13, 13, 0, PAL_PAINT(PAINT_LEMON, 2), PAL_WHITE, WB_OUT);
    Mayor m; float bt = gbeat(t), st = fabsf(sinf(bt * PI));
    giggs(&m, 20 + 44 * u, -2, 1.25f, t, floorf(t / 20) * 20); m.flip = 1;
    m.expr = MX_HAPPY; m.blink = 1; m.step = st; m.squash = 1 - 0.04f * st; m.lean = 0.05f; m.head_tilt = 0.1f * sinf(bt * PI); m.armR = 1.9f; m.armL = 0.5f + 0.3f * sinf(bt * PI); m.mouth = 0.2f; m.fan = 0.4f; m.flutter = 0.3f;
    mayor_draw(&m);
    umbrella(mayor_hand_x[1], mayor_hand_y[1], 1, 0.12f * sinf(t * 0.16f) + 0.5f * k_spring(fmodf(t, 20), 0, 1, 0.8f, 0.2f));
    for (int i = 0; i < 2; i++) { float age = fmodf(t + i * 17, 34); if (age < 22) tk_text((int)wd_sx(mayor_head_x + 12 + age * 0.4f), (int)wd_sy(mayor_head_y - 8) - (int)(age * 0.6f), "#", PAL_PAINT(PAINT_MAGENTA, 1), 1); }
}
/* C10 1560-1599: "weather all year!" - along the top of the Wall. Something small and crowned peeks over, and ducks */
static void s_peek(float t, float len) {
    float u = t / len, up = k_back(t, 12, 19, 1.6f) - k_ease(t, 31, 34);
    sky_day(); clouds(G0 + t, 0.5f);
    wd_cam(250 + 26 * u, -124, 2.5f);
    storm(G0 + t + 40, 150);
    float cx = 296, cy = -124 - 13 * up;                                               /* a little crowned cloud */
    if (up > 0.02f) {
        for (int i = 0; i < 5; i++) wd_blob_ol(cx + (i - 2) * 4.2f, cy + (i & 1) * 1.6f, 4.6f, 3.8f, 0, PAL_PAINT(PAINT_VAPE_PURPLE, 2), PAL_PAINT(PAINT_GRAPE, 0), WB_OUT);
        wd_blob_ol(cx, cy, 8, 4.6f, 0, PAL_PAINT(PAINT_VAPE_PURPLE, 2), PAL_PAINT(PAINT_VAPE_PURPLE, 2), 0);
        for (int i = -1; i <= 1; i++) wd_tri(cx + i * 2.6f - 1.3f, cy - 4, cx + i * 2.6f + 1.3f, cy - 4, cx + i * 2.6f, cy - 7.5f, PAL_UI_GOLD);
        wd_rect(cx - 4, cy - 4.6f, 8, 1.4f, PAL_UI_GOLD, 0);
        float lk = t < 24 ? -1.0f : 1.0f;
        for (int q = -1; q <= 1; q += 2) { wd_blob_ol(cx + q * 2.6f, cy, 1.5f, 1.8f, 0, PAL_WHITE, PAL_WHITE, 0); wd_blob_ol(cx + q * 2.6f + lk * 0.6f, cy + 0.2f, 0.7f, 0.9f, 0, INK, INK, 0); }
    }
    set_wall(t);
    lanterns(180, 320, -150, 6, 5, NULL, G0 + t);
    if (t >= 30 && t < 40) word("!", wd_sx(cx + 12), wd_sy(-140), t - 30, PAL_WHITE);
}
/* C11 1600-1639: "BOREagotchi TIME! (hey!)" - the toy itself: the pet on its little screen, moving on fours */
static void s_toy(float t, float len) {
    burst(120, 80, PAL_PAINT(PAINT_SKY, 2), PAL_WHITE, t * 0.015f, 12);
    float bt = gbeat(t), bob = 2 * k_pulse(fmodf(t, 10), 0, 9);
    int oy = (int)(-bob);
    tk_ellipse(120, 84 + oy, 62, 72, PAL_PAINT(PAINT_ROSE, 0)); tk_ellipse(120, 82 + oy, 60, 70, PAL_PAINT(PAINT_BUBBLEGUM, 1)); tk_ellipse(104, 48 + oy, 22, 14, PAL_PAINT(PAINT_BUBBLEGUM, 2));
    tk_rect(76, 42 + oy, 88, 66, PAL_PAINT(PAINT_ROSE, 0)); tk_rect(79, 45 + oy, 82, 60, PAL_UI_MINT);
    static const char *IC = "@ * # ~ +";  tk_text(86, 48 + oy, IC, PAL_PAINT(PAINT_TEAL, 0), 1);
    int step4 = (int)(t / 4), px = 120 + ((step4 % 4) == 1 ? 10 : (step4 % 4) == 3 ? -10 : 0);
    float hop = t >= 20 ? 12 * k_pulse(t, 20, 9) + 7 * k_pulse(t, 30, 8) : 0;
    wd_cam(0, 0, 1); rig_shadow = 0;
    rig_pet((float)px - 120, 99 + oy - hop - 80, 2.8f, (float)step4 * 4, 0, (step4 & 1) ? 0.92f : 1.05f, t >= 20 ? 1 : 0, 0);
    for (int i = 0; i < 3; i++) { int down = ((int)bt % 3) == i && fmodf(t, 10) < 4; tk_circle(96 + i * 24, 126 + oy + (down ? 1 : 0), 6, PAL_PAINT(PAINT_ROSE, 0)); tk_circle(96 + i * 24, 124 + oy + (down ? 2 : 0), 5, i == 1 ? PAL_PAINT(PAINT_LEMON, 2) : PAL_WHITE); }
    if (t >= 20) { for (int i = 0; i < 3; i++) tk_heart(92 + i * 28, (int)(60 + oy - (t - 20) * 0.5f + (i & 1) * 6), 3, PAL_UI_RED); }
    tk_text_outline(8, 8, "feed", PAL_WHITE, PAL_PAINT(PAINT_MAGENTA, 0), 1); tk_text_outline(200, 8, "hug", PAL_WHITE, PAL_PAINT(PAINT_MAGENTA, 0), 1); tk_text_outline(8, 144, "clean", PAL_WHITE, PAL_PAINT(PAINT_MAGENTA, 0), 1); tk_text_outline(194, 144, "love", PAL_WHITE, PAL_PAINT(PAINT_MAGENTA, 0), 1);
    (void)len;
}
/* C12 1640-1679: "Clean it, love it, hold it tight!" */
static void c12_sweep(float t, Pose *p, void *ctx) { (void)ctx; pose_rest(p, -14, 8); p->turn = 0.7f; float sw = sinf(t * 1.1f); p->armR = 1.0f + 0.4f * sw; p->armL = 1.2f - 0.3f * sw; p->elbR = -0.5f; p->elbL = -0.8f; p->lean = 0.14f + 0.05f * sw; p->eyes = EY_SQUINT; p->mshape = MO_WOBBLE; p->sweat = 1; }
static void c12_squeeze(float t, Pose *p, void *ctx) { (void)ctx; pose_rest(p, -7, 8); p->turn = 0.5f; float u = k_back(t, -2, 5, 1.6f), ex = k_pulse(t, 10, 8); act_hug(p, u, 1); p->lean += 0.06f * ex; p->eyes = EY_CLOSED; p->mshape = MO_SMILE; p->head_tilt = 0.24f * u; p->blush = 1; p->sq = 1 - 0.04f * u - 0.07f * ex; p->ears = 1 - 0.3f * ex; }
static void s_clean(float t, float len) {
    int k = G0 < 1645 ? 0 : G0 < 1655 ? 1 : 2;
    static const uint8_t BG[3][2] = { { PAL_PAINT(PAINT_SKY, 2), PAL_WHITE }, { PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_WHITE }, { PAL_PAINT(PAINT_LEMON, 2), PAL_UI_CREAM } };
    burst(120, 90, BG[k][0], BG[k][1], t * 0.03f * (k & 1 ? -1 : 1), 9); rig_shadow = 0;
    if (k == 0) {                                          /* what a pet leaves behind, and it sparkles */
        wd_cam(0, -10, 3.0f); Skin s = sk_sunny(); rig_play(&s, c12_sweep, NULL, t, NULL);
        float bx = rig_hand_x[1] + 9, by = 8;
        wd_line(rig_hand_x[1], rig_hand_y[1], bx, by - 3, 1.0f, PAL_RAMP(RAMP_WOOD, 5)); wd_quad(bx - 3, by - 3, bx + 3, by - 3, bx + 5, by + 2, bx - 5, by + 2, PAL_PAINT(PAINT_LEMON, 1), INK);
        float gone = k_ease(t, 5, 9);
        if (gone < 1) { for (int i = 0; i < 3; i++) wd_blob_ol(20, 8 - i * 2.6f * (1 - gone), (4 - i * 1.1f) * (1 - gone), 1.9f, 0, PAL_PAINT(PAINT_CHOCOLATE, 2), INK, WB_OUT); }
        tk_sparkles((int)wd_sx(20), (int)wd_sy(2), (int)t + 4, 6, 12);
        rig_pet(31, 8, 1.2f, G0 + t, -1, 1, 1, 0);
    } else if (k == 1) {                                   /* heart eyes */
        wd_cam(0, -8, 4.6f); float u = k_back(t, 0, 5, 2.2f);
        rig_pet(0, 0, 2.2f * (0.8f + 0.2f * u), G0 + t, 0, 1 - 0.06f * k_pulse(t, 0, 5), 1, 0);
        for (int q = -1; q <= 1; q += 2) heart_w(q * 3.8f, -10, 2.2f * u, PAL_UI_RED);
        tk_hearts(120, 50, (int)t + 6, 5);
    } else {                                               /* the squeeze: its eyes pop a little */
        wd_cam(0, -14, 3.3f); float ex = k_pulse(t, 10, 8);
        rig_pet(8, 6, 2.0f, G0 + t, -1, 0.8f - 0.12f * ex, ex > 0.3f ? 2 : 1, 0);
        Skin s = sk_sunny(); rig_play(&s, c12_squeeze, NULL, t, NULL);
        if (t >= 10) { heart_w(12, -26 - (t - 10) * 0.7f, 3.2f, PAL_UI_RED); word("squeak", 176, 44, t - 10, PAL_PAINT(PAINT_MAGENTA, 0)); }
    }
    (void)len;
}
/* C13 1680-1719: "BOREagotchi TIME! (hey!)" - the Bubble Wand: a back-swing, a swing, and every puff pops on a beat */
static void c13_wand(float t, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, -34, 6); p->turn = 0.9f; float sw = k_antic(t, 0, 9, 0.5f), sw2 = k_antic(t, 20, 28, 0.5f) * (t >= 20);
    float a = t < 20 ? sw : sw2; p->armR = 0.7f + 1.4f * a; p->elbR = 0.2f; p->lean = -0.12f + 0.28f * a; p->legR = 2 * a; p->legL = -1.5f * a; p->sq = 1 - 0.06f * k_pulse(t, 0, 4) - 0.06f * k_pulse(t, 20, 4);
    p->eyes = EY_HAPPY; p->mshape = MO_OPEN; p->mouth = 0.7f; p->armL = 0.9f; p->elbL = -0.8f;
}
static void s_bubbles(float t, float len) {
    fair_backdrop(G0 + t, -100, 100); wd_cam(0, -30, 2.0f + 0.1f * k_ease(t, 0, len));
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    Skin s = sk_sunny(); rig_play(&s, c13_wand, NULL, t, NULL);
    float wx = rig_hand_x[1] + 6, wy = rig_hand_y[1] - 7;
    wd_line(rig_hand_x[1], rig_hand_y[1], wx, wy, 0.9f, PAL_PAINT(PAINT_BUBBLEGUM, 1)); wd_blob_ol(wx + 1, wy - 2, 3.4f, 3.4f, 0, PAL_PAINT(PAINT_SKY, 2), PAL_PAINT(PAINT_BUBBLEGUM, 0), WB_OUT);
    rig_pet(rig_head_x - 1, rig_top_y + 1.5f, 1.0f, G0 + t, 1, 1 - 0.1f * k_pulse(fmodf(t, 10), 0, 5), 2, 0);
    for (int i = 0; i < 3; i++) {                           /* three puffs, bubbled at 8, 12, 16; popped on beats 3, 4 and the next 1 */
        float born = 8 + i * 4, pop = 20 + i * 10, hx = 14 + i * 22, hy = -22 - (i & 1) * 12;
        if (t < pop) { float u = c01((t - born) / 8.0f), bx = lerp(wx, hx, u), by = lerp(wy, hy, u) - 3 * sinf(t * 0.4f + i);
            if (t < born + 8) puff_demon(hx, hy, 1.3f, G0 + t + i * 9, -1);
            if (t >= born) { float r = lerp(2, 9, u) * (1 + 0.06f * sinf(t * 0.9f + i)); if (u >= 1) puff_demon(bx, by, 1.2f, G0 + t + i * 9, -1);
                int sx = (int)wd_sx(bx), sy = (int)wd_sy(by), rr = (int)(r * wd_z); tk_ring(sx, sy, rr, PAL_PAINT(PAINT_SKY, 2)); tk_ring(sx, sy, rr - 1, PAL_WHITE); tk_px(sx - rr / 2, sy - rr / 2, PAL_WHITE); tk_px(sx - rr / 2 + 1, sy - rr / 2 + 1, PAL_WHITE); } }
        else { hug_puff(hx, hy - 3 * sinf(pop * 0.4f + i), t - pop, 70 + i); word("POP", wd_sx(hx), wd_sy(hy - 16), t - pop, PAL_PAINT(PAINT_MAGENTA, 0)); }
    }
    if (t >= 30) tk_text_outline(14, 18, "HEY!", PAL_PAINT(PAINT_LEMON, 2), PAL_PAINT(PAINT_MAGENTA, 0), 2);
}
/* C14 1720-1759: "It won't bite you! ...Well, it might!" - the smile, the lean back, the chomp, the horn */
static void s_bite(float t, float len) {
    burst(120, 86, PAL_RAMP(RAMP_PASTEL_PINK, 7), PAL_UI_CREAM, t * 0.01f, 10);
    wd_cam(4, -14, 3.0f); rig_shadow = 0;
    float back = k_ease(t, 23, 29), lunge = k_out(t, 30, 33), ret = k_ease(t, 34, 38);
    float px = -14 - 5 * back + 30 * lunge - 26 * ret, horn = k_back(t, 36, 42, 3.0f) * (t >= 36);
    int mood = t < 23 ? 1 : t < 30 ? 0 : t < 34 ? 4 : t < 36 ? 2 : 1;
    if (t < 31) { float dx = 16, dy = -12; puff_demon(dx, dy, 1.5f, G0 + t, -1);
        if (t >= 8 && t < 22) { wd_blob_ol(dx - 3, dy + 4.5f + 1.5f * sinf(t * 1.3f), 1.2f, 2.2f, 0, PAL_PAINT(PAINT_ROSE, 1), INK, WB_OUT); word("nyeh", wd_sx(dx + 6), wd_sy(dy - 14), t - 8, PAL_WHITE); } }
    else tk_confetti((int)wd_sx(14), (int)wd_sy(-12), (int)(t - 31), 9);
    rig_pet(px, 4, 2.6f, G0 + t, t < 30 ? 1 : 0, t < 30 ? 1 - 0.14f * back : t < 34 ? 1.25f - 0.3f * ret : 1 - 0.12f * k_pulse(t, 35, 5), mood, horn);
    word("CHOMP", wd_sx(16), wd_sy(-30), t - 30, PAL_PAINT(PAINT_MAGENTA, 0));
    if (t >= 30 && t < 32) tk_post_shake(2, 0);
    if (t >= 37) tk_star((int)wd_sx(px + 4), (int)wd_sy(-14), (int)(2 + 3 * k_pulse(t, 37, 8)), PAL_WHITE);
    (void)len;
}
/* C15 1760-1799: "When the lanterns all go" - evening comes down in one sweep; the cast under the lantern string */
static void c15_cast(float t, Pose *p, void *ctx) {
    float *c = ctx; float hud = c[3] > 0 ? k_ease(t, c[3], c[3] + 26) : 0;
    pose_rest(p, lerp(c[0], c[2], hud), c[1]); p->turn = c[0] < c[2] ? 0.5f : -0.5f;
    float up = k_antic(t, 8 + c[4], 18 + c[4], 0.2f);
    p->head_tilt = (p->turn > 0 ? -1 : 1) * 0.2f * up * (1 - hud); p->look_y = -up * (1 - hud); p->look_x = hud * 1.0f; p->eyes = hud > 0.4f ? EY_WIDE : EY_DOT; p->mshape = MO_O; p->mouth = 0.4f * up + 0.4f * hud;
    p->ears = 1 - 0.5f * hud; p->sq = 1 - 0.05f * hud; p->blink = k_blink(G0 + t, c[0]); if (hud > 0 && hud < 1) act_walk(p, t / 7.0f, 1);
    p->armL = p->armR = 0.4f + 0.7f * hud; p->elbL = p->elbR = -1.0f * hud; p->brow = 0.7f * hud;
}
static void night_plaza(float t, float dusk, const float *lit, float cx, float z) {
    if (dusk < 0.5f) sky_dusk(); else sky_night(G0 + t);
    wd_cam(cx, -34, z);
    hills(-200, 9, dusk < 0.5f ? PAL_RAMP(RAMP_GRASS, 5) : PAL_RAMP(RAMP_GRASS, 2), 56); town_row(-180, 5, 1.0f);
    ground(PAL_RAMP(RAMP_PEACH, 5), 0); for (int j = 1; j < 7; j++) wd_line(-600, j * 8.0f, 600, j * 8.0f, 0.4f, PAL_RAMP(RAMP_PEACH, 4));
    set_wall(t);
    tk_post_darken((int)lerp(15, 9, dusk));
    lanterns(-70, 106, -70, 4, 7, lit, (G0 + t) * (1 + dusk));
}
static void night_cast(float t, float hud0) {
    rig_shadow = 0;
    Skin f = sk_fuzz(), n = sk_nana(), s = sk_sunny(), p = sk_pip(); p.s = 0.7f;
    float cp[5] = { -62, 12, -66, hud0, 3 }, cf[5] = { -40, 6, -46, hud0, 0 }, cn[5] = { -8, 8, -24, hud0, 5 }, cs[5] = { 22, 10, -4, hud0, 8 };
    rig_play(&p, c15_cast, cp, t, NULL); rig_play(&f, c15_cast, cf, t, NULL); rig_play(&n, c15_cast, cn, t, NULL); rig_play(&s, c15_cast, cs, t, NULL);
    rig_pet(rig_head_x, rig_top_y + 1.5f, 1.0f, G0 + t, 1, 1, hud0 > 0 ? 3 : 0, 0);
}
static void s_dusk(float t, float len) {
    float u = k_ease(t, 0, len);
    night_plaza(t, u * 0.45f, NULL, lerp(4, 10, u), 1.5f);
    night_cast(t, 0);
}
/* C16 1800-1839: "out" - four lanterns, one a beat, from the Wall side. Eyes open in the fog. The cast draws together */
static void s_out(float t, float len) {
    float lit[4]; int n_out = 0;
    for (int i = 0; i < 4; i++) { lit[3 - i] = t < i * 10 ? 1 : 0; n_out += t >= i * 10; }
    night_plaza(t, 0.5f + 0.12f * n_out, lit, 10, 1.5f);
    for (int i = 0; i < 4; i++) { float a = t - i * 10; if (a >= 0 && a < 14) { wd_blob_ol(lant_x[3 - i] + a * 0.2f, lant_y[3 - i] - 5 - a * 0.7f, 1.6f + a * 0.12f, 1.3f + a * 0.1f, 0, PAL_GRAY_L, PAL_GRAY, WB_OUT); word("pff", wd_sx(lant_x[3 - i]), wd_sy(lant_y[3 - i] - 12), a, PAL_WHITE); } }
    fog(0.14f * n_out + 0.02f * fmodf(t, 10) * 0.3f, G0 + t, 0, n_out >= 4 ? 8 : n_out >= 3 ? 4 : n_out >= 2 ? 2 : n_out);
    night_cast(t + 100, 100);
    (void)len;
}
/* C17 1840-1879: "here's what we" - Father Fuzz rolls up his plush sleeves, one a beat */
static void c17_fuzz(float t, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, 0, 10);
    float l = k_pulse(t, 8, 9), r = k_pulse(t, 18, 9), set = k_back(t, 28, 34, 2);
    p->armR = 0.9f + 0.5f * l; p->elbR = -1.5f * l; p->armL = 0.9f + 0.5f * r; p->elbL = -1.5f * r;
    if (t >= 28) { p->armL = p->armR = 0.9f + 0.3f * set; p->elbL = p->elbR = -1.7f; }                        /* paws on hips */
    p->sq = 1 - 0.05f * (l + r) + 0.04f * set; p->brow = -0.7f; p->eyes = EY_DOT; p->mshape = t >= 28 ? MO_SMILE : MO_FLAT; p->head_dy = -0.6f * set; p->look_x = 0.5f * (1 - set); p->blink = t > 24 && t < 27;
}
static void s_sleeves(float t, float len) {
    sky_night(G0 + t); wd_cam(4, -22, 3.0f + 0.25f * k_ease(t, 0, len));
    ground(PAL_RAMP(RAMP_PEACH, 3), 12); tk_post_darken(10);
    fog(0.42f, G0 + t, 0, 6);
    rig_shadow = 0; Skin f = sk_fuzz(); rig_play(&f, c17_fuzz, NULL, t, NULL);
    for (int i = 0; i < 2; i++) word(i ? "shff" : "shff", wd_sx(i ? -12 : 12), wd_sy(-18), t - 10 - i * 10, PAL_WHITE);
    (void)len;
}
/* C18 1880-1919: "DO" - he opens his arms. A big wind-up; the light comes from him */
static void c18_fuzz(float t, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, 0, 10);
    float open = k_antic(t, 0, 15, 0.55f);
    p->armL = p->armR = 0.9f + 1.25f * open; p->elbL = p->elbR = open < 0 ? -1.7f : -1.7f * (1 - c01(open)) + 0.25f * c01(open);
    p->sq = 1 - 0.2f * k_pulse(t, 0, 8) + 0.1f * c01(open); p->lean = 0; p->head_tilt = 0; p->eyes = open > 0.7f ? EY_HAPPY : EY_DOT; p->brow = open > 0.7f ? 0.5f : -0.7f;
    p->mshape = MO_OPEN; p->mouth = c01(open); p->lift = 2.5f * k_pulse(t, 8, 10);
}
static void s_arms(float t, float len) {
    float glow = k_ease(t, 8, 22), push = k_ease(t, 22, len);
    sky_night(G0 + t);
    if (glow > 0) burst(120, 76, PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_LEMON, glow > 0.6f ? 2 : 1), t * 0.02f, 12);
    wd_cam(0, -22, 2.5f + 1.2f * push * push);
    ground(PAL_RAMP(RAMP_PEACH, 3), 12);
    if (glow < 0.9f) { tk_post_darken((int)lerp(10, 15, glow)); fog(0.42f * (1 - glow), G0 + t, 0, glow < 0.5f ? 6 : 0); }
    rig_shadow = 0; Skin f = sk_fuzz(); rig_play(&f, c18_fuzz, NULL, t, NULL);
    if (t >= 26) speedlines(PAL_WHITE, t * 2, 1, 6, 4, 0, 160);
}
/* ============================================================== THE HUGGLE (bars 49-56)
 * The owner's motif, sung by everyone, as a fast waltz: eight cells of three beats, one second each.
 * One hug a cell: contact on 1, the squeeze on 2, the whirl on 3. Every hug relights a lantern. */
static void hug_top(float t, int k, int dark) {             /* the lantern string: lantern k comes back on at beat 1 */
    float lit[8]; for (int i = 0; i < 8; i++) lit[i] = i < k || (i == k && t >= 3) ? 1 : 0;
    float cx = wd_cx, cy = wd_cy, z = wd_z;
    wd_cam(0, 0, 1.0f); lanterns(-126, 126, -78, 8, 5, lit, G0 + t);
    if (t >= 3 && t < 14) tk_star((int)wd_sx(lant_x[k]), (int)wd_sy(lant_y[k]), (int)(3 + 5 * k_pulse(t, 3, 10)), dark ? PAL_PAINT(PAINT_HELLFIRE, 2) : PAL_WHITE);
    wd_cam(cx, cy, z);
}
static void hug_bg(float t, int k) {
    static const uint8_t BG[6][2] = { { PAL_PAINT(PAINT_GRAPE, 1), PAL_PAINT(PAINT_NAVY, 1) }, { PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_TEAL, 0) }, { PAL_PAINT(PAINT_GRAPE, 2), PAL_PAINT(PAINT_GRAPE, 1) },
                                      { PAL_PAINT(PAINT_ROSE, 1), PAL_PAINT(PAINT_GRAPE, 2) }, { PAL_PAINT(PAINT_BUBBLEGUM, 1), PAL_PAINT(PAINT_ROSE, 2) }, { PAL_PAINT(PAINT_LEMON, 2), PAL_RAMP(RAMP_PASTEL_PINK, 6) } };
    int i = k > 5 ? 5 : k;
    burst(120, 90, BG[i][0], BG[i][1], (G0 + t) * 0.035f, 10);    /* the carousel turns; it gets lighter with every hug */
}
/* one hugger: ctx = { x, y, side(+1 hugs to the right), seed } */
static void hugger(float t, Pose *p, void *ctx) {
    float *c = ctx; float in = k_back(t, -4, 3, 1.4f), sq = k_pulse(t, 9, 8), whirl = k_ease(t, 19, 29);
    pose_rest(p, c[0] - c[2] * 14 * (1 - in), c[1]);
    act_hug(p, c01(in), (int)c[2]);
    p->sq = 1 - 0.07f * k_pulse(t, 1, 5) - 0.1f * sq + 0.06f * k_pulse(t, 20, 9); p->lift = 4.5f * k_pulse(t, 20, 9);
    p->lean += c[2] * (0.06f * sq - 0.3f * sinf(whirl * PI));
    p->eyes = EY_CLOSED; p->mshape = sq > 0.3f ? MO_OPEN : MO_SMILE; p->mouth = 0.6f * sq; p->blush = 1; p->head_tilt = c[2] * 0.18f; p->ears = 1 - 0.4f * sq;
}
/* H1 1920: "Hug-gle up!" - Father Fuzz and a Puff Demon. It was only frightened: it turns into hearts */
static void s_hug1(float t, float len) {
    hug_bg(t, 0); wd_cam(0, -22, 2.8f); rig_shadow = 0;
    float c[4] = { -7, 10, 1, 1 }; Skin f = sk_fuzz();
    if (t < 20) puff_demon(9 - 3 * k_pulse(t, 9, 8), -8 + 2 * k_pulse(t, 9, 8), 1.9f - 0.3f * k_pulse(t, 9, 8), t < 9 ? G0 + t : 0, -1);
    rig_play(&f, hugger, c, t, NULL);
    if (t >= 20) hug_puff(9, -10, t - 20, 11);
    if (t >= 9 && t < 20) { heart_w(16, -26 - (t - 9) * 0.5f, 2.5f, PAL_UI_PINK); }
    hug_top(t, 0, 0); (void)len;
}
/* H2 1950: "Hug-gle up!" - Nana and Sunny, and a cloud of flour */
static void s_hug2(float t, float len) {
    hug_bg(t, 1); wd_cam(0, -22, 2.7f); rig_shadow = 0;
    float a[4] = { -9, 10, 1, 2 }, b[4] = { 10, 10, -1, 3 }; Skin n = sk_nana(), s = sk_sunny();
    rig_play(&n, hugger, a, t, NULL); rig_play(&s, hugger, b, t, NULL);
    rig_pet(rig_head_x, rig_top_y + 2 - 7 * k_pulse(t, 20, 9), 1.0f, G0 + t, -1, 1 - 0.25f * k_pulse(t, 9, 8), 1, 0);
    for (uint32_t i = 0; i < 9; i++) { float age = t - 2 - (i % 3); if (age > 0 && age < 18) wd_blob_ol((hashf(i) - 0.5f) * age * 2.4f, -16 - age * 0.6f + hashf(i + 9) * 10, 2.2f - age * 0.1f, 1.9f - age * 0.09f, 0, PAL_WHITE, PAL_PAINT(PAINT_BONE, 1), WB_OUT); }
    hug_top(t, 1, 0); (void)len;
}
/* H3 1980: "Snug-gle up!" - Dr. Bloom and Bonejangles. His ribs play a note on every squeeze */
static void s_hug3(float t, float len) {
    hug_bg(t, 2); wd_cam(0, -26, 2.5f); rig_shadow = 0;
    float sq = k_pulse(t, 9, 8), in = k_back(t, -4, 3, 1.4f);
    Bones b; bones_default(&b, 9 + 10 * (1 - in), 12, 0.85f, G0 + t); b.squash = 1 - 0.14f * sq + 0.08f * k_pulse(t, 20, 9); b.jaw = sq + k_pulse(t, 20, 9); b.hitL = 0.5f + 0.5f * sq; b.hitR = 0.5f + 0.5f * k_pulse(t, 20, 9); b.look = -0.8f; bones_draw(&b);
    float c[4] = { -8, 12, 1, 4 }; Skin d = sk_bloom(); rig_play(&d, hugger, c, t, NULL);
    for (int i = 0; i < 3; i++) { float age = t - 1 - i * 10; if (age >= 0 && age < 14) tk_text((int)wd_sx(18 + i * 3), (int)(wd_sy(-36) - age * 1.2f), i == 1 ? "#" : "*", i == 0 ? PAL_PAINT(PAINT_LEMON, 2) : i == 1 ? PAL_PAINT(PAINT_MINT, 2) : PAL_PAINT(PAINT_SKY, 2), 1); }
    word("plink", wd_sx(20), wd_sy(-46), t - 9, PAL_WHITE);
    hug_top(t, 2, 0); (void)len;
}
/* H4 2010: "Snug-gle up!" - Pip hugs Mr. Flops (Pip's own choice). Behind, the Mayor hugs his clipboard, stiffly */
static void h4_pip(float t, Pose *p, void *ctx) {
    (void)ctx; float sq = k_pulse(t, 9, 8); pose_rest(p, -10, 12);
    p->armL = 1.3f; p->elbL = -1.5f; p->armR = 1.2f; p->elbR = -1.6f; p->sq = 1 - 0.08f * k_pulse(t, 1, 5) - 0.1f * sq + 0.07f * k_pulse(t, 20, 9); p->lift = 5 * k_pulse(t, 20, 9);
    p->lean = 0.25f * sinf(k_ease(t, 19, 29) * 2 * PI); p->eyes = EY_CLOSED; p->mshape = MO_SMILE; p->blush = 1; p->head_tilt = -0.2f; p->ears = 1 - 0.4f * sq;
}
static void s_hug4(float t, float len) {
    hug_bg(t, 3); wd_cam(0, -20, 2.9f); rig_shadow = 0;
    Mayor m; giggs(&m, 22, 12, 0.8f, t, 9); m.flip = -1; m.expr = MX_WORRY; m.armR = 1.5f; m.armL = 1.4f; m.squash = 1 - 0.05f * k_pulse(t, 9, 8); m.look_x = 0.6f * sinf(t * 0.2f); m.flutter = 0; m.fan = 0.2f;
    mayor_draw(&m);
    wd_rect(mayor_hand_x[1] - 5, mayor_hand_y[1] - 8, 8, 10, PAL_UI_CREAM, PAL_PAINT(PAINT_CARAMEL, 0)); wd_rect(mayor_hand_x[1] - 3, mayor_hand_y[1] - 9, 4, 2, PAL_GRAY, INK);
    Skin p = sk_pip(); p.s = 0.9f; rig_play(&p, h4_pip, NULL, t, NULL);
    if (t >= 9) heart_w(-12, -30 - (t - 9) * 0.5f, 2.2f, PAL_UI_RED);
    hug_top(t, 3, 0); (void)len;
}
/* H5 2040: "All of us" - the whole town in one pile, bouncing in three. Mascotty is in the middle, arms down */
static void h5_one(float t, Pose *p, void *ctx) {
    float *c = ctx; pose_rest(p, c[0], c[1]); float bt = (G0 + t - 2040) / 10.0f, ph = bt - floorf(bt);
    act_hug(p, 1, (int)c[2]); p->sq = 1 + 0.07f * sinf(PI * ph) - 0.11f * expf(-ph * 7); p->lean += 0.06f * sinf(bt * PI * 2 / 3 + c[3]);
    p->eyes = ((int)c[3] & 1) ? EY_CLOSED : EY_HAPPY; p->mshape = MO_OPEN; p->mouth = 0.5f + 0.4f * k_beat(bt); p->blush = 1; p->head_tilt = c[2] * 0.12f;
}
static void pile(float t, int shade, float cx) {
    Skin cast[9] = { sk_citizen(71), sk_hattie(), sk_fuzz(), sk_nana(), sk_bloom(), sk_steamy(), sk_kevin(), sk_citizen(75), sk_sunny() };
    static const float X[9] = { -52, -40, -27, -13, 14, 27, 40, 52, 0 }, Y[9] = { 6, 12, 5, 13, 13, 5, 12, 6, 20 };
    for (int i = 0; i < 9; i++) {
        Skin s = shade ? sk_shade(80 + i) : cast[i]; if (shade) s.s = cast[i].s;
        float c[4] = { cx + X[i], Y[i], X[i] < 0 ? 1.0f : -1.0f, (float)i };
        if (i == 8) { if (!shade) mascotty(cx, 14, 0.95f); else { Skin q = sk_shade(99); q.kind = SK_BEAR; Pose p; pose_rest(&p, cx, 14); rig_draw(&q, &p, NULL, 0); } c[0] = cx + 16; c[2] = -1; }
        rig_play(&s, h5_one, c, t, NULL);
    }
}
static void s_hug5(float t, float len) {
    hug_bg(t, 4); wd_cam(0, -20, 1.85f + 0.1f * k_ease(t, 0, len)); rig_shadow = 0;
    pile(t, 0, 0);
    Skin p = sk_pip(); p.s = 0.7f; Pose pp; pose_rest(&pp, -66, 16); pp.armL = 1.3f; pp.elbL = -1.5f; pp.armR = 1.2f; pp.elbR = -1.6f; pp.eyes = EY_HAPPY; pp.sq = 1 - 0.08f * expf(-fmodf(t, 10) * 0.7f); rig_draw(&p, &pp, NULL, G0 + t);
    hug_top(t, 4, 0);
}
/* H6 2070: "IN -" (three beats held) - the pet lands on top of the pile; the camera rises toward the top of the Wall */
static void s_hug6(float t, float len) {
    float u = k_ease(t, 6, len);
    hug_bg(t, 5); wd_cam(0, lerp(-22, -46, u), lerp(2.2f, 1.5f, u)); rig_shadow = 0;
    pile(t, 0, 0);
    float land = k_out(t, 0, 6), hop = k_spring(t, 6, 5, 0.8f, 0.2f);
    rig_pet(16, lerp(-90, -24, land) - fabsf(hop), 1.5f, G0 + t, 0, t < 6 ? 1.2f : 1 - 0.2f * k_pulse(t, 6, 5), 1, 1);
    if (t >= 8) { heart_w(16, -48 - (t - 8) * 0.6f, 4 + 0.15f * (t - 8), PAL_UI_RED); bubble_side = 1; bubble("beep.", 5, (int)wd_sx(22), (int)wd_sy(-34)); bubble_side = 0; }
    hug_top(t, 5, 0);
}
/* H7 2100: "No-bo-dy's" - over the Wall. The same pile, the same bounce, on the other side; two bowls on a table */
static void hell_side(float t, float cx, float cy, float z) {
    sky3(PAL_PAINT(PAINT_JET, 2), PAL_PAINT(PAINT_BLOOD, 0), PAL_PAINT(PAINT_CHERRY, 0)); wd_cam(cx, cy, z);
    for (int i = 0; i < 6; i++) { wd_rect(-140 + i * 52, -44 - (i * 13) % 22, 28, 50 + (i * 13) % 22, PAL_PAINT(PAINT_JET, 1), 0); wd_rect(-132 + i * 52, -32 - (i * 13) % 22, 4, 5, PAL_PAINT(PAINT_HELLFIRE, 2), 0); }
    ground(PAL_PAINT(PAINT_BLOOD, 0), 0); wd_dither(-3000, 0, 6000, 400, PAL_PAINT(PAINT_CHERRY, 0), 5);
    for (uint32_t i = 0; i < 14; i++) { float y = fmodf(hashf(i) * 160 - (G0 + t) * (0.4f + hashf(i + 5)) + 16000, 160); tk_px((int)(hashf(i + 20) * TW), (int)y, PAL_PAINT(PAINT_HELLFIRE, 2)); }
}
static void s_hug7(float t, float len) {
    hell_side(t, 0, -22, 1.85f); rig_shadow = 0;
    wd_rect(58, -8, 30, 3, PAL_PAINT(PAINT_JET, 1), PAL_PAINT(PAINT_CHERRY, 1)); wd_rect(60, -5, 2, 12, PAL_PAINT(PAINT_JET, 1), 0); wd_rect(84, -5, 2, 12, PAL_PAINT(PAINT_JET, 1), 0);
    for (int i = 0; i < 2; i++) { wd_blob_ol(66 + i * 13, -10, 4, 2.2f, 0, PAL_PAINT(PAINT_JET, 1), PAL_PAINT(PAINT_HELLFIRE, 1), WB_OUT); wd_line(66 + i * 13, -13, 66 + i * 13 + sinf(t * 0.2f + i), -18, 0.4f, PAL_GRAY); }
    pile(t, 1, 0);
    float lit[8] = { 0 }; lit[6] = t >= 3; float cx = wd_cx, cy = wd_cy, z = wd_z; wd_cam(0, 0, 1.0f);
    lanterns(-126, 126, -78, 8, 5, lit, G0 + t); if (t >= 3 && t < 14) tk_star((int)wd_sx(lant_x[6]), (int)wd_sy(lant_y[6]), (int)(3 + 5 * k_pulse(t, 3, 10)), PAL_PAINT(PAINT_HELLFIRE, 2));
    wd_cam(cx, cy, z); (void)len;
}
/* H8 2130: "OUT!" - the brick wipe: both piles, and a paw on each side of the same brick */
static void h8_reach(float t, Pose *p, void *ctx) {
    float *c = ctx; pose_rest(p, c[0], c[1]); float r = k_antic(t, 0, 10, 0.2f);
    p->turn = c[2]; p->lean = c[2] * 0.2f * r; p->armR = c[2] > 0 ? 0.4f + 1.25f * r : 0.5f; p->armL = c[2] < 0 ? 0.4f + 1.25f * r : 0.5f; p->eyes = EY_CLOSED; p->mshape = MO_SMILE; p->head_tilt = c[2] * 0.2f * r; p->ears = 0.8f;
}
static void s_hug8(float t, float len) {
    hell_side(t, -36, -20, 1.9f); rig_shadow = 0;                             /* right half: their side */
    pile(t, 1, 30);
    { Skin s = sk_shade(91); float c[3] = { -26, 14, -1 }; rig_play(&s, h8_reach, c, t, NULL); }
    memcpy(g_half, tk_fb, sizeof g_half);
    hug_bg(t, 5); wd_cam(36, -20, 1.9f);                                      /* left half: ours */
    pile(t, 0, -30);
    { Skin s = sk_citizen(77); float c[3] = { 26, 14, 1 }; rig_play(&s, h8_reach, c, t, NULL); }
    hug_top(t, 7, 0);
    for (int y = 0; y < TH; y++) memcpy(&tk_fb[y][TW / 2], &g_half[y][TW / 2], TW / 2);
    brick_strip(k_out(t, -3, 5), 12);
    int by = 86 + (t >= 20 && t < 23 ? -1 : 0);
    tk_rect(TW / 2 - 12, by, 24, 10, PAL_RAMP(RAMP_STONE, 6)); tk_frame(TW / 2 - 12, by, 24, 10, PAL_RAMP(RAMP_STONE, 1));          /* the one brick */
    (void)len;
}
/* H9 2160-2239: the turnaround - closer and closer on that brick; then night comes back, and the paw lets go */
static void s_brick(float t, float len) {
    float u = k_ease(t, 0, 36), night = k_ease(t, 40, len), z = lerp(2.4f, 5.2f, u);
    sky_day(); wd_cam(0, -30, z);
    wd_rect(-200, -200, 400, 400, PAL_RAMP(RAMP_STONE, 4), 0);
    for (int r = -6; r < 7; r++) for (int c = -5; c < 6; c++) { float bx = c * 16 + (r & 1) * 8, by = -30 + r * 9.5f; wd_rect(bx - 7.5f, by - 4.2f, 15, 8.5f, (c * 7 + r * 3) % 5 == 0 ? PAL_RAMP(RAMP_STONE, 3) : PAL_RAMP(RAMP_STONE, 4), PAL_RAMP(RAMP_STONE, 1)); }
    float bump = k_spring(t, 0, 1.2f, 1.1f, 0.2f) + k_spring(t, 20, 1.2f, 1.1f, 0.2f) + k_spring(t, 10, 0.5f, 1.1f, 0.25f);
    wd_rect(-7.5f - bump * 0.4f, -34.2f - bump * 0.4f, 15 + bump * 0.8f, 8.5f + bump * 0.8f, PAL_RAMP(RAMP_STONE, 6), PAL_RAMP(RAMP_STONE, 1));
    wd_line(-7.5f, -34.5f, 7.5f, -34.5f, 0.3f, PAL_WHITE);
    float away = k_ease(t, 46, 72);                                            /* a plush paw, flat on it */
    float px = -22 - 40 * away, py = -24 + 14 * away;
    wd_plush(px - 22, py + 12, px, py, 5.5f, INK, PAL_PAINT(PAINT_TANGERINE, 1));
    wd_blob_ol(px + 4, py - 2, 6.5f, 6.0f, 0, PAL_PAINT(PAINT_HONEY, 2), INK, WB_OUT | WB_SHADE);
    for (int i = -1; i <= 1; i++) wd_blob_ol(px + 8.5f, py - 2 + i * 3.6f, 2.2f, 1.9f, 0, PAL_PAINT(PAINT_HONEY, 2), INK, WB_OUT);
    if (t < 30) for (int i = 0; i < 2; i++) word("knock", wd_sx(-2), wd_sy(-46), t - i * 20, PAL_WHITE);
    tk_post_darken((int)lerp(15, 7, night));
}

/* ============================================================== ENDING BRIDGE (bars 57-64) */
/* B1 2240-2319: "Somewhere past the paint and the padlocks," - held. The Wall at night; the Mayor, alone, wings still */
static void night_wall(float t, float cx, float cy, float z, float dark) {
    sky_night(G0 + t); wd_cam(cx, cy, z);
    ground(PAL_RAMP(RAMP_PEACH, 3), 0); for (int j = 1; j < 7; j++) wd_line(-600, j * 8.0f, 600, j * 8.0f, 0.4f, PAL_RAMP(RAMP_PEACH, 2));
    set_wall(t); gate(200, 1.0f, NULL, 0);
    float lit[6] = { 0, 0, 1, 0, 0, 0 }; lanterns(-10, 112, -72, 6, 6, lit, G0 + t);
    tk_post_darken((int)dark);
}
static void s_alone(float t, float len) {
    float u = k_ease(t, -10, len + 10);
    night_wall(t, lerp(196, 106, u), -40, 1.7f, 10);
    Mayor m; giggs(&m, 84, 10, 1.0f, t, -99); m.flip = 1; m.flutter = 0; m.fan = 0.05f; m.expr = MX_WORRY; m.look_y = 0.8f; m.look_x = 0.3f; m.head_dy = 1.2f; m.head_tilt = 0.08f; m.armR = 1.0f; m.blink = (t > 50 && t < 54);
    m.squash = 1 + 0.012f * sinf(t * 0.12f);
    mayor_draw(&m);
    float hx = mayor_hand_x[1], hy = mayor_hand_y[1];                          /* a child's drawing: a cloud on a string */
    wd_quad(hx - 1, hy - 9, hx + 9, hy - 10, hx + 10, hy + 1, hx, hy + 2, PAL_UI_CREAM, PAL_PAINT(PAINT_CARAMEL, 0));
    wd_blob_ol(hx + 4.5f, hy - 6, 2.6f, 1.7f, 0, PAL_PAINT(PAINT_LAVENDER, 2), PAL_PAINT(PAINT_GRAPE, 1), WB_OUT); wd_line(hx + 4.5f, hy - 4.3f, hx + 3, hy, 0.3f, PAL_PAINT(PAINT_GRAPE, 1));
    wd_rect(104, 2, 5, 6, PAL_GRAY_L, INK); wd_rect(103.5f, 1, 6, 1.4f, PAL_PAINT(PAINT_BUBBLEGUM, 1), INK);                      /* the paint can, the roller put down */
    wd_line(100, 8, 110, -16, 0.9f, PAL_PAINT(PAINT_HONEY, 1)); wd_rect(107, -19, 7, 3.4f, PAL_PAINT(PAINT_BUBBLEGUM, 1), PAL_PAINT(PAINT_ROSE, 0));
    tk_post_darken(13);
}
/* B2 2320-2399: "somebody's humming along..." - held. A small purple firework answers from the other side; he hums one note */
static void s_answer(float t, float len) {
    float u = k_ease(t, 0, len);
    night_wall(t, lerp(118, 124, u), lerp(-84, -90, u), lerp(0.84f, 0.9f, u), 11);
    float rise = c01((t - 12) / 20.0f);
    if (t >= 12 && t < 32) { float y = lerp(-126, -168, k_out(t, 12, 32)); wd_line(188, y + 8, 188, y, 0.6f, PAL_PAINT(PAINT_VAPE_PURPLE, 2)); wd_blob_ol(188, y, 1.2f, 1.2f, 0, PAL_WHITE, PAL_WHITE, 0); }
    firework(188, -168, t - 32, 0, PAL_PAINT(PAINT_VAPE_PURPLE, 2), PAL_PAINT(PAINT_LAVENDER, 2), 15);
    for (int i = 0; i < 3; i++) { float age = t - 50 - i * 10; if (age >= 0 && age < 28) { int nx = (int)wd_sx(150 + i * 12), ny = (int)(wd_sy(-134) - age * 0.6f); tk_circle(nx, ny, 2, PAL_PAINT(PAINT_VAPE_PURPLE, 2)); tk_rect(nx + 1, ny - 7, 1, 7, PAL_PAINT(PAINT_VAPE_PURPLE, 2)); } }
    Mayor m; float lift = k_antic(t, 34, 46, 0.2f), hum = k_pulse(t, 64, 14);
    giggs(&m, 84, 10, 1.0f, t, 40); m.flip = 1; m.flutter = 0.6f * lift; m.fan = 0.05f + 0.3f * lift; m.expr = lift > 0.5f ? MX_NEUTRAL : MX_WORRY;
    m.look_y = lerp(0.8f, -1, lift); m.look_x = 0.9f * lift; m.head_dy = 1.2f * (1 - lift); m.head_tilt = -0.14f * lift; m.armR = 1.0f - 0.5f * lift; m.mouth = 0.5f * hum; m.brow_up = lift;
    mayor_draw(&m);
    if (t >= 64 && t < 90) { int nx = (int)wd_sx(mayor_head_x + 12 + (t - 64) * 0.3f), ny = (int)(wd_sy(mayor_head_y - 4) - (t - 64) * 0.5f); tk_circle(nx, ny, 2, PAL_UI_PINK); tk_rect(nx + 1, ny - 7, 1, 7, PAL_UI_PINK); }
    rig_shadow = 0; Skin s = sk_sunny(); Pose p; pose_rest(&p, 34, 16); p.turn = 0.9f; p.look_x = 1; p.look_y = -0.6f * rise; p.head_tilt = -0.15f * rise; p.eyes = EY_DOT; p.ears = 1; rig_draw(&s, &p, NULL, G0 + t);
    rig_pet(rig_head_x, rig_top_y + 1.5f, 1.0f, G0 + t, 1, 1, 0, 1);
    tk_post_darken(13);
}
/* B3 2400-2439: "So set one more place" - Nana sets a second bowl, and smooths the cloth */
static void long_table(float x0, float x1) {
    wd_rect(x0, -14, x1 - x0, 5, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 1));
    for (float x = x0; x < x1; x += 9) wd_blob_ol(x + 4.5f, -9, 4.5f, 3, 0, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 1), WB_OUT);
    for (float x = x0 + 6; x < x1; x += 40) wd_rect(x, -9, 3, 20, PAL_RAMP(RAMP_WOOD, 3), 0);
}
static void bowl(float x, float y, int kind, float sq) {
    if (kind == 0) { wd_blob_ol(x, y - 2 * sq, 5.5f, 3 * sq, 0, PAL_PAINT(PAINT_SKY, 2), INK, WB_OUT | WB_SHADE); wd_blob_ol(x, y - 3.4f * sq, 4.2f, 1.5f * sq, 0, PAL_PAINT(PAINT_PEACH, 2), PAL_PAINT(PAINT_PEACH, 1), WB_OUT); }
    else if (kind == 1) { wd_blob_ol(x, y - 2 * sq, 5.5f, 3 * sq, 0, PAL_PAINT(PAINT_CHARCOAL, 1), INK, WB_OUT | WB_SHADE); wd_blob_ol(x, y - 3.4f * sq, 4.2f, 1.5f * sq, 0, PAL_PAINT(PAINT_BONE, 2), PAL_PAINT(PAINT_BONE, 0), WB_OUT); wd_line(x - 2, y - 4 * sq, x + 3, y - 6 * sq, 0.7f, PAL_PAINT(PAINT_BONE, 2)); }
    else if (kind == 2) { wd_blob_ol(x, y - 1.6f, 3.2f, 2.2f * sq, 0, PAL_PAINT(PAINT_CARAMEL, 2), INK, WB_OUT); wd_blob_ol(x, y - 4.2f * sq, 4.0f, 3.0f * sq, 0, PAL_UI_PINK, INK, WB_OUT | WB_SHADE); wd_blob_ol(x, y - 7.4f * sq, 1.2f, 1.2f, 0, PAL_UI_RED, INK, WB_OUT); }
    else { wd_rect(x - 1.2f, y - 8 * sq, 2.4f, 8 * sq, PAL_PAINT(PAINT_BONE, 2), INK); wd_blob_ol(x, y - 10 * sq + 0.4f * sinf(x), 1.2f, 2.2f, 0, PAL_PAINT(PAINT_LEMON, 2), PAL_PAINT(PAINT_TANGERINE, 1), WB_OUT); }
}
static void b3_nana(float t, Pose *p, void *ctx) {
    (void)ctx; pose_rest(p, -14, 6); p->turn = 0.5f; float put = k_antic(t, 2, 14, 0.3f), sm = k_ease(t, 20, 26);
    p->armR = 1.6f - 0.5f * put + 0.2f * sm * sinf((t - 20) * 0.5f); p->elbR = -0.2f; p->armL = 0.9f; p->elbL = -0.9f; p->lean = 0.1f * put; p->sq = 1 - 0.05f * k_pulse(t, 12, 6);
    p->eyes = sm > 0.5f ? EY_CLOSED : EY_DOT; p->look_x = 0.6f; p->look_y = 0.6f; p->mshape = MO_SMILE; p->blink = k_blink(G0 + t, 2);
}
static void s_place(float t, float len) {
    float lit[6] = { 1, 1, 1, 0, 0, 0 };
    sky_night(G0 + t); wd_cam(4 + 6 * k_ease(t, 0, len), -24, 2.6f); ground(PAL_RAMP(RAMP_PEACH, 3), 0); tk_post_darken(12);
    lanterns(-60, 70, -58, 6, 5, lit, G0 + t);
    rig_shadow = 0; Skin n = sk_nana(); rig_play(&n, b3_nana, NULL, t, NULL);
    long_table(-50, 90);
    bowl(-4, -14, 0, 1);
    float d = k_out(t, 8, 14); bowl(16, -14 - 14 * (1 - d), 1, 1 - 0.3f * k_pulse(t, 14, 5));
    word("x2", wd_sx(16), wd_sy(-32), t - 15, PAL_WHITE);
}
/* B4 2440-2479: "at the table" - down the table: one thing a beat, each set down by a different hand */
static void s_table(float t, float len) {
    float lit[8] = { 1, 1, 1, 1, 0, 0, 0, 0 }; for (int i = 4; i < 8; i++) lit[i] = t >= (i - 4) * 10 + 2;
    sky_night(G0 + t); wd_cam(lerp(-20, 60, t / len), -24, 2.3f); ground(PAL_RAMP(RAMP_PEACH, 3), 0); tk_post_darken(13);
    lanterns(-90, 150, -62, 8, 6, lit, G0 + t);
    long_table(-80, 160);
    bowl(-42, -14, 0, 1); bowl(-24, -14, 1, 1);
    static const uint8_t ARM[4] = { PAINT_TEAL, PAINT_BONE, PAINT_CHARCOAL, PAINT_SKY }, PAW[4] = { PAINT_BONE, PAINT_BONE, PAINT_CARAMEL, PAINT_WHITE };
    for (int i = 0; i < 4; i++) {
        float a = t - i * 10, x = 0 + i * 26; if (a < -6) continue;
        float d = k_out(a, -6, 0), up = k_ease(a, 3, 10), hy = lerp(-64, -24, d) - 44 * up;
        bowl(x, -14 - 10 * (1 - c01(d)), i == 0 ? 2 : i == 1 ? 1 : i == 2 ? 3 : 2, 1 - 0.3f * k_pulse(a, 0, 5));
        if (hy > -64) { wd_plush(x + 4, hy - 26, x + 1, hy - 4, 3.2f, INK, PAL_PAINT(ARM[i], 1)); wd_blob_ol(x + 1, hy - 2, 3.4f, 3.2f, 0, PAL_PAINT(PAW[i], 2), INK, WB_OUT | WB_SHADE); }
        if (a >= 0) word(i == 1 ? "clack" : "tink", wd_sx(x), wd_sy(-34), a, PAL_WHITE);
    }
}
/* B5 2480-2559: "for whoever, whoever's" - eight flashes, a quarter bar each: the night this show is about */
static void s_flash(float t, float len) {
    int k = (int)((G0 - 2480) / 10 + 0.5f); float pop = k_back(t, 0, 5, 2.2f);
    static const uint8_t BG[8] = { PAINT_ROSE, PAINT_GRAPE, PAINT_COBALT, PAINT_TEAL, PAINT_CHARCOAL, PAINT_TANGERINE, PAINT_NAVY, PAINT_ROSE };
    burst(120, 80, PAL_PAINT(BG[k], 1), PAL_PAINT(BG[k], 2), k * 0.5f + t * 0.03f, 8);
    speedlines(PAL_WHITE, t * 2 + k * 7, (k & 1) ? 1 : -1, 6, 40 + k, 0, 160);
    rig_shadow = 0; float z = 0.8f + 0.2f * pop;
    switch (k) {
    case 0: { wd_cam(0, 0, 3.0f * z); wd_rect(-30, -14, 60, 28, PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_PAINT(PAINT_ROSE, 0)); wd_text(-9, -9, "N", 3.0f, PAL_UI_RED, PAL_PAINT(PAINT_CHERRY, 0)); wd_rect(2, 12, 2, 6 + t, PAL_UI_RED, 0); } break;   /* the N that bleeds back */
    case 1: { wd_cam(0, -10, 3.4f * z); wd_rect(-30, 0, 60, 4, PAL_RAMP(RAMP_WOOD, 4), INK); for (int i = 0; i < 3; i++) { wd_rect(-13 + i * 12, -12, 3, 12, PAL_PAINT(PAINT_BONE, 2), INK); if (i) wd_blob_ol(-11.5f + i * 12, -15 + 0.5f * sinf(t + i), 1.6f, 2.8f, 0, i == 2 ? PAL_PAINT(PAINT_SKY, 1) : PAL_PAINT(PAINT_LEMON, 2), INK, WB_OUT); else wd_line(-11.5f, -13, -10, -20 - t * 0.4f, 0.4f, PAL_GRAY_L); } } break;   /* three candles */
    case 2: { wd_cam(0, 0, 3.2f * z); wd_blob_ol(0, 0, 22, 19, 0, PAL_PAINT(PAINT_COBALT, 1), PAL_PAINT(PAINT_SKY, 2), WB_OUT); wd_blob_ol(0, 5, 10, 5, 0, PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_SKY, 2), WB_OUT); key_w(-5, 5, 1.2f); } break;   /* the key in the muffin */
    case 3: { wd_cam(0, -8, 3.6f * z); wd_blob_ol(0, 0, 13, 8, 0, PAL_PAINT(PAINT_MINT, 2), INK, WB_OUT | WB_SHADE); wd_blob_ol(0, -5, 11, 4, 0, PAL_UI_RED, PAL_PAINT(PAINT_CHERRY, 0), WB_OUT); wd_blob_ol(15, -1, 4, 5, 0, PAL_PAINT(PAINT_MINT, 2), INK, WB_OUT); wd_blob_ol(0, 8, 9, 3, 0, PAL_PAINT(PAINT_MINT, 1), INK, WB_OUT); } break;   /* the teacup that stayed red */
    case 4: { wd_cam(0, -24, 2.6f * z); Bones b; bones_default(&b, 0, 14, 1.0f, G0 + t); b.possess = 1; b.jaw = 0.4f; b.hitL = b.hitR = 0.2f; bones_draw(&b); } break;   /* "...Clack." */
    case 5: { wd_cam(0, 0, 2.6f * z); wd_rect(-34, -14, 68, 28, PAL_WHITE, INK); for (int i = 0; i < 11; i++) wd_blob_ol(-30 + i * 6, -14, 3, 2.2f, 0, i & 1 ? PAL_WHITE : PAL_PAINT(PAINT_ROSE, 2), INK, WB_OUT); wd_text(-29, -5, "BAKE TEN", 1.25f, PAL_PAINT(PAINT_TEAL, 0), 0); wd_text(24 + t * 0.4f, 6 + 14 * k_out(t, 0, 7), "T", 1.25f, PAL_PAINT(PAINT_TEAL, 0), PAL_WHITE); } break;   /* BAKE TEN(T) */
    case 6: { wd_cam(0, -30, 1.9f * z); wd_rect(20, -80, 60, 120, PAL_RAMP(RAMP_STONE, 4), PAL_RAMP(RAMP_STONE, 1)); for (int r = 0; r < 12; r++) wd_line(20, -80 + r * 10, 80, -80 + r * 10, 0.4f, PAL_RAMP(RAMP_STONE, 1));
              float lx = -30 + t * 2.2f, ly = -52 - t * 1.4f; wd_blob_ol(lx, ly, 5.5f, 6.5f, 0.1f * sinf(t * 0.4f), PAL_PAINT(PAINT_LEMON, 2), INK, WB_OUT | WB_SHADE); wd_text(lx - 2, ly - 3.5f, "1", 0.9f, PAL_PAINT(PAINT_MAGENTA, 0), 0); wd_line(lx, ly + 6.5f, lx - 2, ly + 14, 0.4f, PAL_PAINT(PAINT_CHOCOLATE, 1)); } break;   /* Sunny's lost "1" */
    default: { sky_night(G0 + t); wd_cam(0, -60, 1.5f); wd_rect(-12, -40, 24, 100, PAL_RAMP(RAMP_STONE, 4), PAL_RAMP(RAMP_STONE, 1)); firework(34, -78, t + 14, 1, PAL_UI_PINK, PAL_WHITE, 24); firework(-36, -70, t + 4, 0, PAL_PAINT(PAINT_VAPE_PURPLE, 2), PAL_PAINT(PAINT_LAVENDER, 2), 11); }   /* a pink heart, and a purple answer */
    }
    (void)len;
}

/* ============================================================== END POSE (bars 65-67.5) */
/* the whole cast, for the jump and for the pose: ctx = { x, y, jump air, seed, kind } */
static void e_cast(float t, Pose *p, void *ctx) {
    float *c = ctx; pose_rest(p, c[0], c[1]); p->turn = c[0] < 0 ? 0.3f : -0.3f;
    act_jump(p, t, 2, c[2], 20 + c[3] * 2);
    float land = 2 + c[2], held = k_back(t, land, land + 7, 2.2f);
    act_cheer(p, t < land ? k_ease(t, 0, 6) : 0.55f + 0.45f * held);
    if (t >= land && ((int)c[3] & 1)) { p->armL = 0.9f; p->elbL = -1.6f; }            /* every other one: a paw on the hip */
    p->eyes = t < land ? EY_STAR : EY_HAPPY; p->mshape = MO_OPEN; p->mouth = 0.9f; p->lean = (c[0] < 0 ? 1 : -1) * 0.06f * held; p->blush = 1;
}
static void end_cast(float t, int with_mascot) {
    Skin sk[8] = { sk_kevin(), sk_steamy(), sk_fuzz(), sk_nana(), sk_sunny(), sk_pip(), sk_bloom(), sk_hattie() }; sk[5].s = 0.62f; for (int q = 0; q < 8; q++) sk[q].s *= 1.22f;
    static const float X[8] = { -70, -52, -32, -14, 6, 26, 40, 60 }, Y[8] = { 0, 12, 0, 14, 20, 24, 2, 12 }, AIR[8] = { 30, 26, 22, 20, 18, 24, 28, 32 };
    rig_shadow = PAL_RAMP(RAMP_PASTEL_PINK, 5);
    Mayor m; float ml = 2 + 24; giggs(&m, -94, 4, 0.9f, t, ml); m.flip = 1; m.expr = MX_HAPPY; m.fan = 1; m.armR = m.armL = 2.6f; m.mouth = 0.8f; m.squash = 1 - 0.2f * k_pulse(t, -5, 7) + 0.14f * k_pulse(t, 2, 24) - 0.2f * k_pulse(t, ml, 5);
    m.y -= 22 * (t >= 2 && t < ml ? 4 * ((t - 2) / 24) * (1 - (t - 2) / 24) : 0); mayor_draw(&m);
    Bones b; bones_default(&b, 100, 6, 0.85f, G0 + t); b.jaw = 1; b.hitL = b.hitR = 0.2f + 0.8f * k_pulse(fmodf(t, 10), 0, 8); b.squash = 1 - 0.15f * k_pulse(t, -5, 7) - 0.15f * k_pulse(t, 28, 5);
    b.y -= 20 * (t >= 2 && t < 28 ? 4 * ((t - 2) / 26) * (1 - (t - 2) / 26) : 0); bones_draw(&b);
    if (with_mascot) mascotty(72, 26, 0.9f);
    static const int ORD[8] = { 0, 7, 2, 6, 1, 3, 5, 4 };
    for (int q = 0; q < 8; q++) { int i = ORD[q]; float c[4] = { X[i], Y[i], AIR[i], (float)i }; rig_play(&sk[i], e_cast, c, t, NULL);
        if (i == 4) rig_pet(rig_head_x, rig_top_y + 1.5f, 1.1f, G0 + t, 0, 1 - 0.15f * k_pulse(t, 20, 5), 1, 1); }
}
/* E1 2560-2599: "NEXT!" - everybody jumps; they land one after another on "BORE-a-got-chi" */
static void s_jump(float t, float len) {
    burst(120, 100, PAL_PAINT(PAINT_LEMON, 2), PAL_RAMP(RAMP_PASTEL_PINK, 6), t * 0.02f, 14);
    wd_cam(0, -30 - 6 * k_pulse(t, 0, 24), 1.25f);
    wd_rect(-3000, 0, 6000, 300, PAL_RAMP(RAMP_PASTEL_PINK, 6), 0);
    end_cast(t, 0);
    if (t < 4) tk_post_flash(PAL_WHITE, (int)(8 - t * 2));
    tk_confetti(60, 10, (int)t, 3); tk_confetti(180, 16, (int)t, 8);
    (void)len;
}
/* E2 2600-2699: "TIME!" - the logo slams; the frame splits on the Wall; the roller covers the drip; the drip comes back; "beep." */
static void s_pose(float t, float len) {
    float slam = k_out(t, 0, 4), bounce = k_spring(t, 4, 5, 0.9f, 0.2f);
    burst(120, 100, PAL_PAINT(PAINT_LEMON, 2), PAL_RAMP(RAMP_PASTEL_PINK, 6), (40 + t) * 0.02f, 14);
    wd_cam(0, -30, 1.25f);
    wd_rect(-3000, 0, 6000, 300, PAL_RAMP(RAMP_PASTEL_PINK, 6), 0);
    end_cast(t + 40, 1);
    /* the Wall line: the left edge of the frame is the other side, and they are posing too */
    for (int y = 0; y < TH; y++) for (int x = 206; x < TW; x++) { uint8_t c = tk_fb[y][x]; tk_fb[y][x] = (c == PAL_PAINT(PAINT_LEMON, 2)) ? PAL_PAINT(PAINT_BLOOD, 0) : (c == PAL_RAMP(RAMP_PASTEL_PINK, 6)) ? PAL_PAINT(PAINT_JET, 2) : PAL_PAINT(PAINT_JET, 1); }
    tk_rect(201, 0, 5, TH, PAL_RAMP(RAMP_STONE, 4)); tk_rect(205, 0, 1, TH, PAL_RAMP(RAMP_STONE, 1)); for (int y = 0; y < TH; y += 9) tk_rect(201, y, 5, 1, PAL_RAMP(RAMP_STONE, 1));
    int ly = (int)(lerp(-34, 22, slam) - fabsf(bounce));
    logo(999, 1, ly, 0, 0);
    if (t >= 10) { const char *sub = "in HELLVILE PARK..."; char b[24]; int n = (int)((t - 10) * 1.2f); if (n > 19) n = 19; memcpy(b, sub, n); b[n] = 0; tk_text_outline((TW - tk_text_w(sub, 1)) / 2, ly + 24, b, PAL_PAINT(PAINT_TEAL, 0), PAL_WHITE, 1); }
    /* the drip under the logo, the pink roller over it, and the drip again */
    float roll = c01((t - 20) / 26.0f), back = k_ease(t, 50, 62);
    int dx = 152, d0 = ly + 17;
    if (t >= 6 && roll < 0.56f) tk_rect(dx, d0, 3, (int)(10 * k_ease(t, 6, 16)), PAL_UI_RED);
    if (back > 0) { tk_rect(dx, d0, 3, (int)(12 * back), PAL_UI_RED); tk_rect(dx - 1, d0 + (int)(12 * back), 5, 2, PAL_UI_RED); }
    if (t >= 20 && roll < 1) { int rx = (int)lerp(-10, 250, roll); tk_rect(rx - 5, d0 - 3, 10, 18, PAL_PAINT(PAINT_BUBBLEGUM, 1)); tk_frame(rx - 5, d0 - 3, 10, 18, PAL_PAINT(PAINT_ROSE, 0)); tk_line(rx, d0 + 15, rx + 8, d0 + 40, PAL_PAINT(PAINT_HONEY, 1));
        if (roll > 0.05f && roll < 0.5f) word("squeak", (float)rx, (float)d0 - 8, t - 22, PAL_PAINT(PAINT_MAGENTA, 0)); }
    if (t < 3) tk_post_shake(0, (int)(3 - t));
    if (t < 4) tk_post_flash(PAL_WHITE, (int)(6 - t * 2));
    if (t < 20) tk_confetti(120, 30, (int)t, 6);
    if (t >= 60) { bubble_side = 1; bubble("beep.", 5, 132, 96); bubble_side = 0; }
    if (t >= 62 && t < 92) tk_star(196, (int)(60 + (t - 62) * 1.6f), 3, PAL_PAINT(PAINT_VAPE_PURPLE, 2));
    if (t >= len - 6) tk_post_fade((int)((t - (len - 6)) * 2.7f));
}
/* ============================================================== timeline */
typedef void (*ShotFn)(float t, float len);
typedef struct { int f0; ShotFn fn; } Shot;
static const Shot CUT[] = {
    { 0, s_wall }, { 80, s_mayor_sun }, { 160, s_land }, { 240, s_logo },
    { 320, s_plaza }, { 380, s_fountain }, { 400, s_candy }, { 450, s_mascotty }, { 480, s_nana }, { 520, s_hugs },
    { 560, s_paint }, { 610, s_balloon }, { 640, s_bus }, { 700, s_hello }, { 720, s_muffin }, { 800, s_egg_gift },
    { 880, s_lean_in }, { 920, s_egg_knock },
    { 960, s_knock_wall }, { 1000, s_nobody }, { 1040, s_knock_gate }, { 1080, s_weather },
    { 1120, s_knock_egg }, { 1130, s_knock_egg }, { 1140, s_knock_egg }, { 1150, s_knock_egg }, { 1160, s_split_listen },
    { 1200, s_oh_wait }, { 1210, s_oh_wait }, { 1220, s_oh_wait }, { 1230, s_oh_wait }, { 1240, s_crack },
    { 1280, s_hatch }, { 1320, s_feed }, { 1330, s_feed }, { 1340, s_feed }, { 1360, s_run }, { 1400, s_two_halves },
    { 1440, s_smile }, { 1450, s_smile }, { 1460, s_smile }, { 1475, s_corridor }, { 1520, s_lovely }, { 1560, s_peek },
    { 1600, s_toy }, { 1640, s_clean }, { 1650, s_clean }, { 1660, s_clean }, { 1680, s_bubbles }, { 1720, s_bite },
    { 1760, s_dusk }, { 1800, s_out }, { 1840, s_sleeves }, { 1880, s_arms },
    { 1920, s_hug1 }, { 1950, s_hug2 }, { 1980, s_hug3 }, { 2010, s_hug4 }, { 2040, s_hug5 }, { 2070, s_hug6 }, { 2100, s_hug7 }, { 2130, s_hug8 }, { 2160, s_brick },
    { 2240, s_alone }, { 2320, s_answer }, { 2400, s_place }, { 2440, s_table },
    { 2480, s_flash }, { 2490, s_flash }, { 2500, s_flash }, { 2510, s_flash }, { 2520, s_flash }, { 2530, s_flash }, { 2540, s_flash }, { 2550, s_flash },
    { 2560, s_jump }, { 2600, s_pose },
    { 2700, NULL },
};
#define NCUT ((int)(sizeof CUT / sizeof CUT[0]) - 1)
void scene_main(int f, int n) {
    (void)n; int i = 0;
    while (i + 1 < NCUT && f >= CUT[i + 1].f0) i++;
    if (f >= CUT[NCUT].f0) { tk_clear(PAL_PAINT(PAINT_JET, 2)); return; }
    G0 = (float)CUT[i].f0; rig_shadow = 0; bubble_side = 0;
    CUT[i].fn((float)(f - CUT[i].f0), (float)(CUT[i + 1].f0 - CUT[i].f0));
}
void scene_main_audio(double t0, double dur) { (void)t0; (void)dur; }
/* The song is mixed in by assemble_title.sh. These are only the picture's own sounds, each on its frame. */
void tk_music(void) {
    static const struct { int f, sfx; float vol; } FX[] = {
        { 0, SFX_POP, 0.5f }, { 0, SFX_THUD, 0.5f },                                  /* the crack */
        { 388, SFX_SPARKLE, 0.25f }, { 398, SFX_SPARKLE, 0.25f },                    /* the fountain, late */
        { 579, SFX_SQUEAK, 0.4f }, { 628, SFX_POP, 0.3f },                           /* the roller, the balloon */
        { 648, SFX_WHOOSH, 0.35f }, { 676, SFX_BOING, 0.45f },                       /* the bus, the suitcase */
        { 754, SFX_THUD, 0.3f }, { 766, SFX_BLIP, 0.35f },                           /* the crunch, the x-ray */
        { 940, SFX_THUD, 0.5f },
        { 960, SFX_THUD, 0.55f }, { 970, SFX_THUD, 0.55f }, { 1040, SFX_THUD, 0.55f }, { 1050, SFX_THUD, 0.55f },
        { 1090, SFX_WHOOSH, 0.35f }, { 1120, SFX_THUD, 0.4f }, { 1130, SFX_THUD, 0.45f }, { 1140, SFX_THUD, 0.5f }, { 1150, SFX_THUD, 0.55f },
        { 1280, SFX_POP, 0.6f }, { 1280, SFX_SPARKLE, 0.4f }, { 1310, SFX_BEEP, 0.5f },
        { 1326, SFX_POP, 0.4f }, { 1480, SFX_SPLAT, 0.55f }, { 1500, SFX_THUD, 0.6f }, { 1500, SFX_POP, 0.5f }, { 1510, SFX_SPARKLE, 0.3f },
        { 1700, SFX_POP, 0.45f }, { 1710, SFX_POP, 0.45f }, { 1720, SFX_POP, 0.45f }, { 1750, SFX_THUD, 0.5f }, { 1756, SFX_POP, 0.35f },
        { 1800, SFX_WHOOSH, 0.2f }, { 1810, SFX_WHOOSH, 0.2f }, { 1820, SFX_WHOOSH, 0.2f }, { 1830, SFX_WHOOSH, 0.2f },
        { 1940, SFX_SPARKLE, 0.3f }, { 2078, SFX_BEEP, 0.45f },
        { 2600, SFX_THUD, 0.6f }, { 2622, SFX_SQUEAK, 0.4f }, { 2650, SFX_BLIP, 0.35f },
    };
    for (unsigned i = 0; i < sizeof FX / sizeof FX[0]; i++) tk_sfx(FX[i].f / 30.0, FX[i].sfx, FX[i].vol);
}

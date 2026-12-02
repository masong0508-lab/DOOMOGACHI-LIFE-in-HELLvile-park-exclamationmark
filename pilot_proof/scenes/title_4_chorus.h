/* title_4_chorus.h - main title "Huggle Up!": the chorus (bars 33-48). Included by title.c after title_kit.h and the sections before it.
 * Every shot is "static void s_NAME(float t, float len)": t = frames since the shot's first frame, len = its length. */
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
    rig_lod_z = 4.2f; mayor_lod = 1;                   /* pop-in cuts: the settled zoom's detail from the first frame, not the overshoot's */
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
    wd_cam(0, -30, 2.0f + 0.1f * k_ease(t, 0, len)); fair_backdrop(G0 + t, -100, 100);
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
    rig_lod_z = 3.7f;                                  /* the push-in ends at 3.7: its detail from the start */
    wd_cam(0, -22, 2.5f + 1.2f * push * push);
    ground(PAL_RAMP(RAMP_PEACH, 3), 12);
    if (glow < 0.9f) { tk_post_darken((int)lerp(10, 15, glow)); fog(0.42f * (1 - glow), G0 + t, 0, glow < 0.5f ? 6 : 0); }
    rig_shadow = 0; Skin f = sk_fuzz(); rig_play(&f, c18_fuzz, NULL, t, NULL);
    if (t >= 26) speedlines(PAL_WHITE, t * 2, 1, 6, 4, 0, 160);
}

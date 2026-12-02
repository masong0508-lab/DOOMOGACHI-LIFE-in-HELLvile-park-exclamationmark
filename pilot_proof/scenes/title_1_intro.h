/* title_1_intro.h - main title "Huggle Up!": the intro (bars 1-8). Included by title.c after title_kit.h and the sections before it.
 * Every shot is "static void s_NAME(float t, float len)": t = frames since the shot's first frame, len = its length. */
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


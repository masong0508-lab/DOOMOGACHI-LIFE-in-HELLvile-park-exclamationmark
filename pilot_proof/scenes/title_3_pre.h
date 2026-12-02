/* title_3_pre.h - main title "Huggle Up!": the pre-chorus (bars 25-32). Included by title.c after title_kit.h and the sections before it.
 * Every shot is "static void s_NAME(float t, float len)": t = frames since the shot's first frame, len = its length. */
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
    rig_lod_z = k == 1 ? 3.3f : k == 2 ? 3.0f : 0; if (k == 3) mayor_lod = 1;     /* the settled zoom of the pop-in, not its overshoot */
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


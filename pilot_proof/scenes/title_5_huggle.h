/* title_5_huggle.h - main title "Huggle Up!": THE HUGGLE, twice (bars 49-62). Included by title.c after title_kit.h and the sections before it.
 * Every shot is "static void s_NAME(float t, float len)": t = frames since the shot's first frame, len = its length. */
/* ============================================================== THE HUGGLE, twice (bars 49-62)
 * The owner's motif, sung by everyone, as a fast waltz: eight cells of three beats, one second each.
 * One hug a cell: contact on 1, the squeeze on 2, the whirl on 3. Every hug relights a lantern.
 * The first time (cells 1-8) it is the town, and it ends at the top of the Wall: they heard.
 * The second time (cells 9-16) both sides sing it: a split screen, ours left, theirs right, their lanterns red. */
static void hug_top(float t, int k, int dark) {             /* the lantern string: lantern k comes back on at beat 1 */
    float lit[8]; for (int i = 0; i < 8; i++) lit[i] = i < k || (i == k && t >= 3) ? 1 : 0;
    float cx = wd_cx, cy = wd_cy, z = wd_z;
    wd_cam(0, 0, 1.0f); lanterns(-126, 126, -78, 8, 5, lit, G0 + t);
    if (k < 8 && t >= 3 && t < 14) tk_star((int)wd_sx(lant_x[k]), (int)wd_sy(lant_y[k]), (int)(3 + 5 * k_pulse(t, 3, 10)), dark ? PAL_PAINT(PAINT_HELLFIRE, 2) : PAL_WHITE);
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
    rig_lod_z = 2.2f;                                  /* the crane-up: the pile keeps the detail it starts with */
    hug_bg(t, 5); wd_cam(0, lerp(-22, -46, u), lerp(2.2f, 1.5f, u)); rig_shadow = 0;
    pile(t, 0, 0);
    float land = k_out(t, 0, 6), hop = k_spring(t, 6, 5, 0.8f, 0.2f);
    rig_pet(16, lerp(-90, -24, land) - fabsf(hop), 1.5f, G0 + t, 0, t < 6 ? 1.2f : 1 - 0.2f * k_pulse(t, 6, 5), 1, 1);
    if (t >= 8) { heart_w(16, -48 - (t - 8) * 0.6f, 4 + 0.15f * (t - 8), PAL_UI_RED); bubble_side = 1; bubble("beep.", 5, (int)wd_sx(22), (int)wd_sy(-34)); bubble_side = 0; }
    hug_top(t, 5, 0);
}
/* ---- the other side of the Wall, as HaHaland never sees it: red dusk, black roofs, embers */
static void hell_side(float t, float cx, float cy, float z) {
    sky3(PAL_PAINT(PAINT_JET, 2), PAL_PAINT(PAINT_BLOOD, 0), PAL_PAINT(PAINT_CHERRY, 0)); wd_cam(cx, cy, z);
    for (int i = 0; i < 6; i++) { wd_rect(-140 + i * 52, -44 - (i * 13) % 22, 28, 50 + (i * 13) % 22, PAL_PAINT(PAINT_JET, 1), 0); wd_rect(-132 + i * 52, -32 - (i * 13) % 22, 4, 5, PAL_PAINT(PAINT_HELLFIRE, 2), 0); }
    ground(PAL_PAINT(PAINT_BLOOD, 0), 0); wd_dither(-3000, 0, 6000, 400, PAL_PAINT(PAINT_CHERRY, 0), 5);
    for (uint32_t i = 0; i < 14; i++) { float y = fmodf(hashf(i) * 160 - (G0 + t) * (0.4f + hashf(i + 5)) + 16000, 160); tk_px((int)(hashf(i + 20) * TW), (int)y, PAL_PAINT(PAINT_HELLFIRE, 2)); }
}
static void h8_reach(float t, Pose *p, void *ctx) {
    float *c = ctx; pose_rest(p, c[0], c[1]); float r = k_antic(t, 0, 10, 0.2f);
    p->turn = c[2]; p->lean = c[2] * 0.2f * r; p->armR = c[2] > 0 ? 0.4f + 1.25f * r : 0.5f; p->armL = c[2] < 0 ? 0.4f + 1.25f * r : 0.5f; p->eyes = EY_CLOSED; p->mshape = MO_SMILE; p->head_tilt = c[2] * 0.2f * r; p->ears = 0.8f;
}
/* a head-shaped shadow with small horns and lit eyes, looking over the top of the Wall */
static void peeker(float x, float up, float t, int happy, uint8_t eye) {
    float y = -126 - 9 * up;
    for (int q = -1; q <= 1; q += 2) wd_tri(x + q * 3, y - 4, x + q * 7, y - 3, x + q * 7.5f, y - 11, PAL_PAINT(PAINT_JET, 1));
    wd_blob_ol(x, y + 3, 9.5f, 8.5f, 0, PAL_PAINT(PAINT_JET, 1), PAL_PAINT(PAINT_JET, 1), 0);
    for (int q = -1; q <= 1; q += 2) {
        if (fmodf(t + x, 47) < 3) continue;
        if (happy) { wd_line(x + q * 3.6f - 1.5f, y + 2.6f, x + q * 3.6f, y + 1.2f, 0.7f, eye); wd_line(x + q * 3.6f, y + 1.2f, x + q * 3.6f + 1.5f, y + 2.6f, 0.7f, eye); }
        else wd_blob_ol(x + q * 3.6f, y + 2, 1.3f, 1.5f, 0, eye, eye, 0);
    }
}
static void over_the_wall(float t, float cx, float cy, float z) {      /* the sky behind the Wall belongs to them */
    hug_bg(t, 5); wd_cam(cx, cy, z);
    wd_rect(112, -420, 420, 292, PAL_PAINT(PAINT_JET, 2), 0); wd_dither(112, -230, 420, 102, PAL_PAINT(PAINT_BLOOD, 0), 8); wd_dither(112, -170, 420, 42, PAL_PAINT(PAINT_CHERRY, 0), 5);
}
/* H7 2100: "No-bo-dy's" - up over the pile to the top of the Wall. Behind the spikes, eyes come up: a pair a beat */
static void s_hug7(float t, float len) {
    float u = k_ease(t, -4, len);
    rig_lod_z = 2.2f;                                  /* the camera closes in: the pile keeps one level of detail */
    over_the_wall(t, lerp(30, 182, u), lerp(-34, -120, u), lerp(1.7f, 2.2f, u)); rig_shadow = 0;
    for (int i = 0; i < 3; i++) { float a = t - i * 10; if (a >= 0) peeker(160 + i * 26, k_back(a, 0, 6, 1.8f), G0 + t, 0, i == 1 ? PAL_PAINT(PAINT_HELLFIRE, 2) : PAL_UI_RED); }
    set_wall(t);
    pile(t, 0, 0);
    hug_top(t, 6, 0); (void)len;
}
/* H8 2130: "OUT!" - they heard. A small red lantern goes up on a stick behind the Wall, and lights */
static void s_hug8(float t, float len) {
    over_the_wall(t, 184, -121, 2.2f + 0.25f * k_ease(t, 0, len)); rig_shadow = 0;
    float up = k_back(t, 0, 8, 1.6f), lit = t >= 10;
    float lx = 199, ly = -131 - 12 * up + 0.8f * sinf(t * 0.4f);
    wd_line(lx + 5, -122, lx, ly + 6, 0.7f, PAL_PAINT(PAINT_JET, 1));
    if (lit) wd_blob_ol(lx, ly, 7.5f, 8, 0, PAL_PAINT(PAINT_CHERRY, 0), PAL_PAINT(PAINT_CHERRY, 0), 0);
    wd_blob_ol(lx, ly, 4.2f, 5, 0.1f * sinf(t * 0.3f), lit ? PAL_PAINT(PAINT_HELLFIRE, 2) : PAL_PAINT(PAINT_CHARCOAL, 1), PAL_PAINT(PAINT_JET, 1), WB_OUT | (lit ? WB_SHADE : 0));
    wd_rect(lx - 1.5f, ly - 6, 3, 1.4f, PAL_PAINT(PAINT_JET, 1), 0);
    for (int i = 0; i < 3; i++) peeker(160 + i * 26, 1 + 0.12f * k_pulse(t, 10 + i * 2, 6), G0 + t, lit && t >= 14 + i * 2, i == 1 ? PAL_PAINT(PAINT_HELLFIRE, 2) : PAL_UI_RED);
    set_wall(t);
    if (lit && t < 22) tk_star((int)wd_sx(lx), (int)wd_sy(ly), (int)(3 + 6 * k_pulse(t, 10, 12)), PAL_PAINT(PAINT_HELLFIRE, 2));
    hug_top(t, 7, 0);
}

/* ============ the second time round (cells 9-16): both sides at once. The brick wipe stays up:
 * HaHaland screen left, Hellvile screen right, the same hug mirrored. Their lanterns light red, one a cell. */
static void their_lanterns(float t, int k) {
    for (int i = 0; i < 8; i++) { int on = i < k || (i == k && t >= 3); int x = 136 + i * 13, y = 9 + ((i * 5) % 3);
        tk_line(x - 6, 4, x + 7, 4, PAL_PAINT(PAINT_JET, 1));
        if (on) tk_circle(x, y, 5, PAL_PAINT(PAINT_CHERRY, 0));
        tk_circle(x, y, 3, on ? PAL_PAINT(PAINT_HELLFIRE, 2) : PAL_PAINT(PAINT_CHARCOAL, 1)); }
    if (k < 8 && t >= 3 && t < 14) tk_star(136 + k * 13, 9 + ((k * 5) % 3), (int)(3 + 4 * k_pulse(t, 3, 10)), PAL_PAINT(PAINT_HELLFIRE, 2));
}
static void split_done(float t, float strip) {            /* right half from the saved frame; the strip of bricks over the seam */
    for (int y = 0; y < TH; y++) memcpy(&tk_fb[y][TW / 2], &g_half[y][TW / 2], TW / 2);
    brick_strip(strip, 12); (void)t;
}
static void stiff(float t, Pose *p, void *ctx) {           /* the Mayor's hugger: she is simply there, arms round him. She does not move */
    (void)t; (void)ctx; pose_rest(p, 10, 12); p->armL = 1.5f; p->armR = 1.5f; p->elbL = -1.1f; p->elbR = -1.1f;
}
static void s_hugpair(float t, float len) {
    int k = (int)((G0 - F_HUG2) / 30 + 0.5f); if (k > 3) k = 3;
    float sq = k_pulse(t, 9, 8);
    /* right: theirs */
    hell_side(t, -24, -22, 2.5f); rig_shadow = 0;
    { Skin a = sk_shade(120 + k * 2), b = sk_shade(121 + k * 2); a.s = k == 2 ? 1.15f : 0.95f; b.s = k == 2 ? 0.62f : 0.9f;
      float ca[4] = { -9, 10, 1, 21 }, cb[4] = { 10, 10 + (k == 2 ? 2 : 0), -1, 22 };
      if (k == 3) puff_demon(9 - 3 * sq, -7 + 2 * sq, 1.7f - 0.3f * sq, t < 9 ? G0 + t : 0, -1); else rig_play(&b, hugger, cb, t, NULL);
      rig_play(&a, hugger, ca, t, NULL); }
    their_lanterns(t, k);
    memcpy(g_half, tk_fb, sizeof g_half);
    /* left: ours */
    hug_bg(t, 5); wd_cam(24, -22, 2.5f);
    if (k == 0) {                                          /* Steamy and an armful of ducks; one of them faces the Wall */
        float c[4] = { -4, 10, 1, 31 }; Skin s = sk_steamy(); rig_play(&s, hugger, c, t, NULL);
        for (int i = 0; i < 4; i++) { float dx = rig_hand_x[1] - 2 + (i % 2) * 5 - 2 * sq, dy = rig_hand_y[1] - 1 - (i / 2) * 4 + sq;
            wd_blob_ol(dx, dy, 2.6f, 2.2f - 0.5f * sq, 0, PAL_PAINT(PAINT_LEMON, 2), INK, WB_OUT | WB_SHADE); wd_blob_ol(dx + (i == 3 ? 1.6f : -1.6f), dy - 2.2f, 1.6f, 1.5f, 0, PAL_PAINT(PAINT_LEMON, 2), INK, WB_OUT);
            wd_blob_ol(dx + (i == 3 ? 3.2f : -3.2f), dy - 2.0f, 0.9f, 0.5f, 0, PAL_PAINT(PAINT_TANGERINE, 1), INK, WB_OUT); }
        word("squeak", wd_sx(8), wd_sy(-40), t - 9, PAL_PAINT(PAINT_MAGENTA, 0));
    } else if (k == 1) {                                   /* Hattie and Kevin. Even the third eye shuts */
        float a[4] = { -9, 10, 1, 32 }, b[4] = { 10, 10, -1, 33 }; Skin h = sk_hattie(), kv = sk_kevin(); rig_play(&h, hugger, a, t, NULL); rig_play(&kv, hugger, b, t, NULL);
    } else if (k == 2) {                                   /* the Mayor is hugged. He did not ask */
        Skin ms = sk_mascotty(); ms.s = 0.95f; rig_play(&ms, stiff, NULL, 0, NULL);
        Mayor m; giggs(&m, -3, 13, 0.85f, t, 9); m.flip = 1; m.expr = t < 9 ? MX_SHOCK : MX_WORRY; m.eye_pop = 0.8f * expf(-t * 0.15f); m.look_x = sinf(t * 0.35f); m.flutter = 0; m.fan = 0.1f; m.armL = m.armR = 0.3f; m.squash = 1 - 0.05f * sq; m.hat_tilt = 0.12f;
        mayor_draw(&m);
        wd_plush(4, -6, -12, -4 - sq, 2.6f, INK, PAL_PAINT(PAINT_SKY, 1)); wd_blob_ol(-13, -4 - sq, 2.6f, 2.5f, 0, PAL_WHITE, INK, WB_OUT | WB_SHADE);        /* her arms, round him */
        wd_plush(4, 0, -10, 2 - sq, 2.6f, INK, PAL_PAINT(PAINT_SKY, 1)); wd_blob_ol(-11, 2 - sq, 2.6f, 2.5f, 0, PAL_WHITE, INK, WB_OUT | WB_SHADE);
        if (t >= 12) { float dy = fmodf((t - 12) * 0.5f, 6); wd_blob_ol(mayor_head_x - 9, mayor_head_y - 6 + dy, 1.1f, 1.6f, 0, PAL_PAINT(PAINT_SKY, 2), INK, WB_OUT); }
    } else {                                               /* Sunny and the pet: cheek to cheek */
        float c[4] = { -7, 10, 1, 34 }; Skin s = sk_sunny(); rig_pet(8, 9, 2.0f, G0 + t, -1, 1 - 0.22f * sq - 0.1f * k_pulse(t, 1, 5), 1, 1); rig_play(&s, hugger, c, t, NULL);
        if (t >= 9) heart_w(12, -26 - (t - 9) * 0.5f, 2.6f, PAL_UI_RED);
    }
    hug_top(t, 8, 0);
    split_done(t, 1.0f); (void)len;
}
static void both_piles(float t, float z, int reach) {
    hell_side(t, -36, -20, z); rig_shadow = 0;
    pile(t, 1, 30);
    if (reach) { Skin s = sk_shade(91); float c[3] = { -26, 14, -1 }; rig_play(&s, h8_reach, c, t, NULL); }
    memcpy(g_half, tk_fb, sizeof g_half);
    hug_bg(t, 5); wd_cam(36, -20, z);
    pile(t, 0, -30);
    if (reach) { Skin s = sk_citizen(77); float c[3] = { 26, 14, 1 }; rig_play(&s, h8_reach, c, t, NULL); }
}
/* H13 2280: "All of us" - both piles, bouncing on the same three */
static void s_hug13(float t, float len) { both_piles(t, 1.9f, 0); hug_top(t, 8, 0); their_lanterns(t, 4); split_done(t, 1.0f); their_lanterns(t, 4); (void)len; }
/* H14 2310: "IN -" (three beats held) - a pet on top of each pile. Theirs says it a little lower */
static void s_hug14(float t, float len) {
    float z = 1.9f + 0.15f * k_ease(t, 0, len), land = k_out(t, 0, 6), hop = fabsf(k_spring(t, 6, 5, 0.8f, 0.2f));
    rig_lod_z = 2.05f;                                 /* the slow push-in crosses 2 px a unit: one level for the shot */
    hell_side(t, -36, -20, z); rig_shadow = 0; pile(t, 1, 30);
    puff_demon(46, lerp(-90, -30, land) - hop, 1.3f, G0 + t, -1);
    if (t >= 10) { bubble_side = -1; bubble("beep.", 5, (int)wd_sx(38), (int)wd_sy(-30)); bubble_side = 0; }
    memcpy(g_half, tk_fb, sizeof g_half);
    hug_bg(t, 5); wd_cam(36, -20, z); pile(t, 0, -30);
    rig_pet(-14, lerp(-90, -24, land) - hop, 1.5f, G0 + t, 1, t < 6 ? 1.2f : 1 - 0.2f * k_pulse(t, 6, 5), 1, 1);
    if (t >= 8) { heart_w(-14, -48 - (t - 8) * 0.6f, 4 + 0.15f * (t - 8), PAL_UI_RED); bubble_side = 1; bubble("beep.", 5, (int)wd_sx(-8), (int)wd_sy(-34)); bubble_side = 0; }
    hug_top(t, 8, 0); split_done(t, 1.0f); their_lanterns(t, 5);
}
/* H15 2340: "No-bo-dy's" - from the edge of each pile, a paw goes out to the Wall */
static void s_hug15(float t, float len) { both_piles(t, 1.9f, 1); hug_top(t, 8, 0); split_done(t, 1.0f); their_lanterns(t, 6); (void)len; }
/* H16 2370: "OUT!" - two paws, flat on the two faces of one brick */
static void s_hug16(float t, float len) {
    float press = k_back(t, 0, 7, 1.6f), push = 0.3f * k_ease(t, 0, len);
    for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) tk_fb[y][x] = x < TW / 2 ? (((x + y) / 8) & 1 ? PAL_RAMP(RAMP_PASTEL_PINK, 6) : PAL_PAINT(PAINT_LEMON, 2)) : (((x - y + 320) / 8) & 1 ? PAL_PAINT(PAINT_BLOOD, 0) : PAL_PAINT(PAINT_JET, 2));
    wd_cam(0, -2, 3.3f + push); rig_shadow = 0;
    wd_rect(-13, -90, 26, 180, PAL_RAMP(RAMP_STONE, 4), PAL_RAMP(RAMP_STONE, 1));
    for (int r = -9; r < 10; r++) { wd_line(-13, r * 9.5f + 4.6f, 13, r * 9.5f + 4.6f, 0.4f, PAL_RAMP(RAMP_STONE, 1)); if (r & 1) wd_line(0, r * 9.5f - 4.9f, 0, r * 9.5f + 4.6f, 0.4f, PAL_RAMP(RAMP_STONE, 1)); }
    float glow = k_pulse(t, 7, 14);
    wd_rect(-13, -4.9f, 26, 9.5f, glow > 0.3f ? PAL_WHITE : PAL_RAMP(RAMP_STONE, 6), PAL_RAMP(RAMP_STONE, 1));               /* the one brick */
    float lx = -15 - 12 * (1 - press), rx = 15 + 12 * (1 - press);
    wd_plush(lx - 30, 16, lx - 4, 2, 6.0f, INK, PAL_PAINT(PAINT_TANGERINE, 1)); wd_blob_ol(lx - 2, 0, 7, 6.6f, 0, PAL_PAINT(PAINT_HONEY, 2), INK, WB_OUT | WB_SHADE);
    for (int i = -1; i <= 1; i++) wd_blob_ol(lx + 3.6f, i * 3.8f, 2.3f, 2.0f, 0, PAL_PAINT(PAINT_HONEY, 2), INK, WB_OUT);
    wd_plush(rx + 30, 16, rx + 4, 2, 6.0f, PAL_PAINT(PAINT_JET, 1), PAL_PAINT(PAINT_JET, 1)); wd_blob_ol(rx + 2, 0, 7, 6.6f, 0, PAL_PAINT(PAINT_JET, 1), PAL_PAINT(PAINT_CHERRY, 0), WB_OUT);
    for (int i = -1; i <= 1; i++) wd_tri(rx - 2, i * 3.8f - 1.6f, rx - 2, i * 3.8f + 1.6f, rx - 6.5f, i * 3.8f, PAL_PAINT(PAINT_JET, 1));
    if (t >= 9) { heart_w(-30, -16 - (t - 9) * 0.5f, 2.6f, PAL_UI_RED); heart_w(30, -16 - (t - 9) * 0.5f, 2.6f, PAL_PAINT(PAINT_HELLFIRE, 2)); }
    hug_top(t, 8, 0); their_lanterns(t, 7);
}

/* T 2400-2479: the turnaround - closer and closer on that brick; then night comes back, and the paw lets go */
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


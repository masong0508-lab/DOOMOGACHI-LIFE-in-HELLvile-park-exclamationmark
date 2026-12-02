/* title_7_end.h - main title "Huggle Up!": the end pose (bars 71-73.5). Included by title.c after title_kit.h and the sections before it.
 * Every shot is "static void s_NAME(float t, float len)": t = frames since the shot's first frame, len = its length. */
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

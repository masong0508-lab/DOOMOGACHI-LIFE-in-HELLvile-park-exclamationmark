/* title_6_bridge.h - main title "Huggle Up!": the ending bridge (bars 63-70). Included by title.c after title_kit.h and the sections before it.
 * Every shot is "static void s_NAME(float t, float len)": t = frames since the shot's first frame, len = its length. */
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
    float u = k_ease(t, 0, len);
    night_wall(t, lerp(114, 148, u), -36, lerp(2.0f, 1.45f, u), 10);
    /* The answer has already happened during the huggle. Now the Mayor
     * looks at the shared brick and decides to make room. */
    Mayor m; giggs(&m, 84, 10, 1.0f, t, -99); m.flip = 1; m.flutter = 0; m.fan = 0.05f; m.expr = u > 0.72f ? MX_NEUTRAL : MX_WORRY; m.look_y = lerp(0.6f, -0.3f, u); m.look_x = 0.8f; m.head_dy = 1.2f * (1-u); m.head_tilt = lerp(0.08f, -0.07f, u); m.armR = 1.0f; m.blink = (t > 50 && t < 54);
    m.squash = 1 + 0.012f * sinf(t * 0.12f);
    m.legL=-.8f;m.legR=.8f;m.lean=.075f*(1-u);m.body_dy=.9f*(1-u);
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
    night_wall(t, lerp(118, 140, u), lerp(-76, -87, u), lerp(0.96f, 0.88f, u), 11);
    /* One answer lights a growing row on our side. Nothing beyond the
     * sealed Wall is revealed: only a light rises above its crest. */
    float lit[6] = {1, 1, 1, t >= 20, t >= 40, t >= 60};
    lanterns(-10, 112, -72, 6, 6, lit, G0 + t);
    float rise = c01((t - 12) / 20.0f);
    if (t >= 12 && t < 32) { float y = lerp(-126, -168, k_out(t, 12, 32)); wd_line(188, y + 8, 188, y, 0.6f, PAL_PAINT(PAINT_VAPE_PURPLE, 2)); wd_blob_ol(188, y, 1.2f, 1.2f, 0, PAL_WHITE, PAL_WHITE, 0); }
    firework(188, -168, t - 32, 0, PAL_PAINT(PAINT_VAPE_PURPLE, 2), PAL_PAINT(PAINT_LAVENDER, 2), 15);
    for (int i = 0; i < 3; i++) { float age = t - 50 - i * 10; if (age >= 0 && age < 28) { int nx = (int)wd_sx(150 + i * 12), ny = (int)(wd_sy(-134) - age * 0.6f); tk_circle(nx, ny, 2, PAL_PAINT(PAINT_VAPE_PURPLE, 2)); tk_rect(nx + 1, ny - 7, 1, 7, PAL_PAINT(PAINT_VAPE_PURPLE, 2)); } }
    Mayor m; float lift = k_antic(t, 34, 46, 0.2f), hum = k_pulse(t, 64, 14);
    giggs(&m, 84, 10, 1.0f, t, 40); m.flip = 1; m.flutter = 0.6f * lift; m.fan = 0.05f + 0.3f * lift; m.expr = lift > 0.5f ? MX_NEUTRAL : MX_WORRY;
    m.legL=-.8f;m.legR=.8f;m.lean=.065f*(1-lift);m.body_dy=.85f*(1-lift);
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
    (void)ctx; pose_rest(p, -14, 6); p->turn = 0.5f; float put = k_antic(t, -2, 10, 0.25f), sm = k_ease(t, 12, 26);
    p->armR = 1.6f - 0.5f * put + 0.2f * sm * sinf((t - 20) * 0.5f); p->elbR = -0.2f; p->armL = 0.9f; p->elbL = -0.9f; p->lean = 0.1f * put; p->sq = 1 - 0.08f * k_pulse(t, 10, 6);
    p->eyes = sm > 0.5f ? EY_CLOSED : EY_DOT; p->look_x = 0.6f; p->look_y = 0.6f; p->mshape = MO_SMILE; p->blink = k_blink(G0 + t, 2);
}
static void s_place(float t, float len) {
    float lit[6] = { 1, 1, 1, 0, 0, 0 };
    sky_night(G0 + t); wd_cam(4, -22, 2.45f); ground(PAL_RAMP(RAMP_PEACH, 3), 0); tk_post_darken(12);
    lanterns(-60, 70, -58, 6, 5, lit, G0 + t);
    rig_shadow = 0; Skin n = sk_nana(); rig_play(&n, b3_nana, NULL, t, NULL);
    long_table(-50, 90);
    bowl(-4, -14, 0, 1);
    float d = k_ease(t, 0, 10), yy = -14 - 10 * (1 - d);
    /* The hand carries the bowl into the set-down. On contact the bowl
     * stops and the arm lifts away; no disconnected floating prop. */
    float reach = 1 - k_ease(t, 10, 20), bx = lerp(3, 16, d);
    if (reach > 0) {
        wd_plush(bx + 13, yy - 17 - 12 * (1 - reach), bx + 3, yy - 1,
                 3.2f, INK, PAL_PAINT(PAINT_ROSE, 1));
        wd_blob_ol(bx + 3, yy - 1, 2.8f, 2.4f, 0,
                   PAL_PAINT(PAINT_BONE, 2), INK, WB_OUT | WB_SHADE);
    }
    bowl(bx, yy, 1, 1 - 0.2f * k_pulse(t, 10, 5));
    word("tink", wd_sx(16), wd_sy(-31), t - 10, PAL_WHITE);
}
/* B4 2440-2479: "at the table" - down the table: one thing a beat, each set down by a different hand */
static void s_table(float t, float len) {
    float lit[8] = { 1, 1, 1, 1, 0, 0, 0, 0 }; for (int i = 4; i < 8; i++) lit[i] = t >= (i - 4) * 10 + 2;
    sky_night(G0 + t); wd_cam(lerp(-20, 60, k_ease(t, 0, len)), -24, 2.3f); ground(PAL_RAMP(RAMP_PEACH, 3), 0); tk_post_darken(13);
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
    int k = (int)((G0 - F_FLASH) / 10 + 0.5f);
    static const uint8_t BG[8] = { PAINT_ROSE, PAINT_GRAPE, PAINT_COBALT, PAINT_TEAL, PAINT_CHARCOAL, PAINT_TANGERINE, PAINT_NAVY, PAINT_ROSE };
    burst(120, 80, PAL_PAINT(BG[k], 1), PAL_PAINT(BG[k], 2), k * 0.5f + t * 0.03f, 8);
    speedlines(PAL_WHITE, t * 2 + k * 7, (k & 1) ? 1 : -1, 6, 40 + k, 0, 160);
    rig_shadow = 0; float z = 1.0f;
    bones_lod = 0; mayor_lod = 0; /* cut on the beat; keep each insert at its own fixed framing */
    switch (k) {
    case 0: { wd_cam(0, 0, 3.0f * z); wd_rect(-30, -14, 60, 28, PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_PAINT(PAINT_ROSE, 0)); wd_text(-9, -9, "N", 3.0f, PAL_UI_RED, PAL_PAINT(PAINT_CHERRY, 0)); wd_rect(2, 12, 2, 6 + t, PAL_UI_RED, 0); } break;   /* the N that bleeds back */
    case 1: { wd_cam(0, -10, 3.4f * z); wd_rect(-30, 0, 60, 4, PAL_RAMP(RAMP_WOOD, 4), INK); for (int i = 0; i < 3; i++) { wd_rect(-13 + i * 12, -12, 3, 12, PAL_PAINT(PAINT_BONE, 2), INK); if (i) wd_blob_ol(-11.5f + i * 12, -15 + 0.5f * sinf(t + i), 1.6f, 2.8f, 0, i == 2 ? PAL_PAINT(PAINT_SKY, 1) : PAL_PAINT(PAINT_LEMON, 2), INK, WB_OUT); else wd_line(-11.5f, -13, -10, -20 - t * 0.4f, 0.4f, PAL_GRAY_L); } } break;   /* three candles */
    case 2: { wd_cam(0, 0, 3.2f * z); wd_blob_ol(0, 0, 22, 19, 0, PAL_PAINT(PAINT_COBALT, 1), PAL_PAINT(PAINT_SKY, 2), WB_OUT); wd_blob_ol(0, 5, 10, 5, 0, PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_SKY, 2), WB_OUT); key_w(-5, 5, 1.2f); } break;   /* the key in the muffin */
    case 3: { wd_cam(0, -8, 3.6f * z); wd_blob_ol(0, 0, 13, 8, 0, PAL_PAINT(PAINT_MINT, 2), INK, WB_OUT | WB_SHADE); wd_blob_ol(0, -5, 11, 4, 0, PAL_UI_RED, PAL_PAINT(PAINT_CHERRY, 0), WB_OUT); wd_blob_ol(15, -1, 4, 5, 0, PAL_PAINT(PAINT_MINT, 2), INK, WB_OUT); wd_blob_ol(0, 8, 9, 3, 0, PAL_PAINT(PAINT_MINT, 1), INK, WB_OUT); } break;   /* the teacup that stayed red */
    case 4: { wd_cam(0, -24, 2.6f * z); Bones b; bones_default(&b, 0, 14, 1.0f, G0 + t); b.possess = 1; b.jaw = 0.4f; b.hitL = b.hitR = 0.2f; bones_draw(&b); } break;   /* "...Clack." */
    case 5: { wd_cam(0, 0, 2.6f * z); wd_rect(-34, -14, 68, 28, PAL_WHITE, INK); for (int i = 0; i < 11; i++) wd_blob_ol(-30 + i * 6, -14, 3, 2.2f, 0, i & 1 ? PAL_WHITE : PAL_PAINT(PAINT_ROSE, 2), INK, WB_OUT); wd_text(-29, -5, "BAKE TEN", 1.25f, PAL_PAINT(PAINT_TEAL, 0), 0); wd_text(24 + t * 0.4f, 6 + 14 * k_out(t, 0, 7), "T", 1.25f, PAL_PAINT(PAINT_TEAL, 0), PAL_WHITE); } break;   /* BAKE TEN(T) */
    case 6: { wd_cam(0, -30, 1.9f * z); wd_rect(20, -80, 60, 120, PAL_RAMP(RAMP_STONE, 4), PAL_RAMP(RAMP_STONE, 1)); for (int r = 0; r < 12; r++) wd_line(20, -80 + r * 10, 80, -80 + r * 10, 0.4f, PAL_RAMP(RAMP_STONE, 1));
              float lx = -30 + t * 2.2f, ly = -52 - t * 1.4f; wd_blob_ol(lx, ly, 5.5f, 6.5f, 0.1f * sinf(t * 0.4f), PAL_PAINT(PAINT_LEMON, 2), INK, WB_OUT | WB_SHADE); wd_text(lx - 2, ly - 3.5f, "1", 0.9f, PAL_PAINT(PAINT_MAGENTA, 0), 0); wd_line(lx, ly + 6.5f, lx - 2, ly + 14, 0.4f, PAL_PAINT(PAINT_CHOCOLATE, 1)); } break;   /* Sunny's lost "1" */
    default: { sky_night(G0 + t); wd_cam(0, -60, 1.5f); wd_rect(-12, -40, 24, 100, PAL_RAMP(RAMP_STONE, 4), PAL_RAMP(RAMP_STONE, 1)); firework(-36, -78, t + 14, 1, PAL_UI_PINK, PAL_WHITE, 24); firework(34, -70, t + 4, 0, PAL_PAINT(PAINT_VAPE_PURPLE, 2), PAL_PAINT(PAINT_LAVENDER, 2), 11); }   /* a pink heart, and a purple answer */
    }
    (void)len;
}


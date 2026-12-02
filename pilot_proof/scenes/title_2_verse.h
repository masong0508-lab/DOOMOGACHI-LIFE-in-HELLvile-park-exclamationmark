/* title_2_verse.h - main title "Huggle Up!": the verse (bars 9-24). Included by title.c after title_kit.h and the sections before it.
 * Every shot is "static void s_NAME(float t, float len)": t = frames since the shot's first frame, len = its length. */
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
    rig_lod_z = 2.3f;                                  /* the detail of the closest moment, for the whole push-in */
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
    wd_cam(lerp(-4, 0, u), -30, lerp(2.0f, 2.2f, u)); fair_backdrop(G0 + t, -100, 100);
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
    wd_cam(lerp(-8, 4, u), -28, 2.1f); fair_backdrop(G0 + t, -100, 100);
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
    mayor_lod = 0;                                     /* the push-in crosses the Mayor's detail zoom: no detail in this shot */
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
    wd_cam(0, -26, lerp(2.3f, 2.6f, u)); fair_backdrop(G0 + t, -100, 100);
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
    rig_lod_z = 2.05f;                                 /* the slow push-in crosses 2 px a unit: one level for the whole shot */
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


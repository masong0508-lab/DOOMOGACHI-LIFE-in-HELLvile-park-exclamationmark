/* title_5_huggle.h - main title "Huggle Up!": THE HUGGLE, twice (bars 49-62). Included by title.c after title_kit.h and the sections before it.
 * Every shot is "static void s_NAME(float t, float len)": t = frames since the shot's first frame, len = its length. */
/* ============================================================== THE HUGGLE, twice (bars 49-62)
 * The owner's motif, sung by everyone, as a fast waltz: eight cells of three beats, one second each.
 * One hug a cell: offer, contact, a held squeeze, then a small release. Every hug relights a lantern.
 * The first time (cells 1-8) it is the town, and it ends at the top of the Wall: they heard.
 * The second time (cells 9-16) both sides sing it across one continuous perspective set: ours left, theirs right. */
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
/* Contact is posed, not a loose oscillation. The hands move once toward
 * the other body, remain there through the squeeze, and ease back. c =
 * {rest x, feet y, side, identity}; identity 3/34 denotes silent Sunny. */
static void hugger(float t, Pose *p, void *ctx) {
    float *c=ctx, side=c[2], tt=fmaxf(0,t);
    float approach=k_ease(tt,0,7), release=k_ease(tt,20,29);
    float hold=approach*(1-release), sq=k_pulse(tt,8,12);
    pose_rest(p,c[0],c[1]);
    act_walk_to(p,tt,0,8,c[0]-side*3,c[0]+side*3.0f,2);
    p->turn=side*(0.48f+0.16f*hold); p->lean=side*(0.035f+0.085f*hold-0.035f*release);
    p->sq*=1-0.07f*k_pulse(tt,5,6)-0.055f*sq;
    p->head_tilt=side*0.08f*hold; p->head_dx=-side*0.55f*hold;
    p->eyes=tt<5?EY_DOT:tt<21?EY_CLOSED:EY_HAPPY;
    p->look_x=side*0.8f; p->mshape=MO_SMILE; p->mouth=0; p->blush=0.7f*hold; p->ears=1-0.15f*sq;
    /* Lower arm wraps in front of the partner, upper one reaches around
     * their shoulder. Different heights preserve a readable silhouette. */
    int near=side>0?0:1, far=1-near;
    p->armL=lerp(0.45f,1.30f,hold); p->armR=lerp(0.55f,1.48f,hold);
    p->elbL=-0.7f*hold; p->elbR=-0.5f*hold;
    p->pawL=p->pawR=hold>0.72f?PW_PALM:hold>0.18f?PW_SPREAD:PW_MITT;
    rig_contact(p,near,c[0]+side*6.4f,c[1]-11.8f+0.7f*sq,hold,(int)side);
    rig_contact(p,far,c[0]+side*11.4f,c[1]-17.0f+0.7f*sq,hold,(int)side);
    if ((int)c[3]!=3 && (int)c[3]!=34 && tt<5)
        act_lip(p,lip_shape(LIPV_ANY,(int)(G0+tt)),lip_open(LIPO_ANY,(int)(G0+tt))*0.6f);
}
/* H1 1920: "Hug-gle up!" - Father Fuzz and a Puff Demon. It was only frightened: it turns into hearts */
static void s_hug1(float t, float len) {
    hug_bg(t, 0); wd_cam(0, -17, 2.4f); rig_shadow = 0;
    float c[4] = { -7, 10, 1, 1 }; Skin f = sk_fuzz();
    if (t < 20) puff_demon(9 - 3 * k_pulse(t, 9, 8), -8 + 2 * k_pulse(t, 9, 8), 1.9f - 0.3f * k_pulse(t, 9, 8), t < 9 ? G0 + t : 0, -1);
    rig_play(&f, hugger, c, t, NULL);
    if (t >= 20) hug_puff(9, -10, t - 20, 11);
    if (t >= 9 && t < 20) { heart_w(16, -26 - (t - 9) * 0.5f, 2.5f, PAL_UI_PINK); }
    hug_top(t, 0, 0); (void)len;
}
/* H2 1950: "Hug-gle up!" - Nana and Sunny, and a cloud of flour */
static void s_hug2(float t, float len) {
    hug_bg(t, 1); wd_cam(0, -16, 2.45f); rig_shadow = 0;
    float a[4] = { -12, 10, 1, 2 }, b[4] = { 12, 10, -1, 3 }; Skin n = sk_nana(), s = sk_sunny();
    rig_play(&n, hugger, a, t, NULL); rig_play(&s, hugger, b, t, NULL);
    rig_pet(rig_head_x, rig_top_y + 2 - 7 * k_pulse(t, 20, 9), 1.0f, G0 + t, -1, 1 - 0.25f * k_pulse(t, 9, 8), 1, 0);
    for (uint32_t i = 0; i < 9; i++) { float age = t - 2 - (i % 3); if (age > 0 && age < 18) wd_blob_ol((hashf(i) - 0.5f) * age * 2.4f, -16 - age * 0.6f + hashf(i + 9) * 10, 2.2f - age * 0.1f, 1.9f - age * 0.09f, 0, PAL_WHITE, PAL_PAINT(PAINT_BONE, 1), WB_OUT); }
    hug_top(t, 1, 0); (void)len;
}
/* H3 1980: "Snug-gle up!" - Dr. Bloom and Bonejangles. His ribs play a note on every squeeze */
static void s_hug3(float t, float len) {
    hug_bg(t, 2); wd_cam(0, -19, 2.25f); rig_shadow = 0;
    float sq = k_pulse(t, 9, 8), in = k_ease(t, 0, 8);
    Bones b; bones_default(&b, 9 + 10 * (1 - in), 12, 0.85f, G0 + t); b.squash = 1 - 0.14f * sq + 0.08f * k_pulse(t, 20, 9); b.jaw = sq + k_pulse(t, 20, 9); b.hitL = 0.5f + 0.5f * sq; b.hitR = 0.5f + 0.5f * k_pulse(t, 20, 9); b.look = -0.8f; bones_draw(&b);
    float c[4] = { -8, 12, 1, 4 }; Skin d = sk_bloom(); rig_play(&d, hugger, c, t, NULL);
    for (int i = 0; i < 3; i++) { float age = t - 1 - i * 10; if (age >= 0 && age < 14) tk_text((int)wd_sx(18 + i * 3), (int)(wd_sy(-36) - age * 1.2f), i == 1 ? "#" : "*", i == 0 ? PAL_PAINT(PAINT_LEMON, 2) : i == 1 ? PAL_PAINT(PAINT_MINT, 2) : PAL_PAINT(PAINT_SKY, 2), 1); }
    word("plink", wd_sx(20), wd_sy(-46), t - 9, PAL_WHITE);
    hug_top(t, 2, 0); (void)len;
}
/* H4 2010: "Snug-gle up!" - Pip hugs Mr. Flops (Pip's own choice). Behind, the Mayor hugs his clipboard, stiffly */
static void h4_pip(float t, Pose *p, void *ctx) {
    (void)ctx; float sq=k_pulse(t,8,12), in=k_ease(t,0,8), out=k_ease(t,21,29);
    pose_rest(p,-10,12); p->plant=1; p->turn=0.16f;
    p->armL=1.10f; p->elbL=-1.55f; p->pawL=PW_HOLD;
    p->armR=lerp(0.45f,1.3f,in*(1-out)); p->elbR=-1.6f*in*(1-out);
    p->pawR=PW_PALM; p->sq=1-0.08f*sq; p->lean=-0.04f*sq;
    p->eyes=t<5?EY_DOT:EY_HAPPY; p->mshape=MO_SMILE; p->blush=0.65f; p->head_tilt=-0.10f*in; p->ears=1-0.1f*sq;
}
static void s_hug4(float t, float len) {
    hug_bg(t, 3); wd_cam(0, -15, 2.45f); rig_shadow = 0;
    Mayor m; giggs(&m, 22, 12, 0.8f, t, 9); m.flip = -1; m.expr = MX_WORRY; m.armR = 1.5f; m.armL = 1.4f; m.squash = 1 - 0.05f * k_pulse(t, 9, 8); m.look_x = lerp(0.65f, -0.35f, k_ease(t, 10, 18)); m.flutter = 0; m.fan = 0.2f;
    mayor_draw(&m);
    wd_rect(mayor_hand_x[1] - 5, mayor_hand_y[1] - 8, 8, 10, PAL_UI_CREAM, PAL_PAINT(PAINT_CARAMEL, 0)); wd_rect(mayor_hand_x[1] - 3, mayor_hand_y[1] - 9, 4, 2, PAL_GRAY, INK);
    Skin p = sk_pip(); p.s = 0.9f; rig_play(&p, h4_pip, NULL, t, NULL);
    if (t >= 9) heart_w(-12, -30 - (t - 9) * 0.5f, 2.2f, PAL_UI_RED);
    hug_top(t, 3, 0); (void)len;
}
/* H5 2040: "All of us" - the whole town in one pile, bouncing in three. Mascotty is in the middle, arms down */
static void h5_one(float t, Pose *p, void *ctx) {
    float *c=ctx, side=c[2], bt=(G0+t-2040)/10.0f, ph=bt-floorf(bt);
    pose_rest(p,c[0],c[1]); p->plant=1; p->turn=0.22f*side;
    p->sq=1+0.028f*sinf(PI*ph)-0.045f*expf(-ph*7); p->lean=side*0.07f;
    int near=side>0?0:1, far=1-near;
    p->armL=1.05f; p->armR=1.15f; p->elbL=-1.05f; p->elbR=-0.95f;
    p->pawL=p->pawR=PW_PALM;
    rig_contact(p,near,c[0]+side*3.2f,c[1]-11.4f,0.92f,(int)side);
    rig_contact(p,far,c[0]+side*10.0f,c[1]-14.0f,0.92f,(int)side);
    p->eyes=((int)c[3]&1)?EY_CLOSED:EY_HAPPY;
    p->mshape=MO_SMILE; p->mouth=0; p->blush=0.7f; p->head_tilt=side*0.08f;
    if ((int)c[3]!=8 && lip_singing(LIPV_ANY,(int)(G0+t),0)) act_lip(p,lip_shape(LIPV_ANY,(int)(G0+t)),lip_open(LIPO_ANY,(int)(G0+t))*0.55f);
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
    hug_bg(t, 4); wd_cam(-3, -13, 1.55f); rig_shadow = 0;
    pile(t, 0, 0);
    Skin p = sk_pip(); p.s = 0.7f; Pose pp; pose_rest(&pp, -66, 16); pp.armL = 1.3f; pp.elbL = -1.5f; pp.armR = 1.2f; pp.elbR = -1.6f; pp.eyes = EY_HAPPY; pp.sq = 1 - 0.08f * expf(-fmodf(t, 10) * 0.7f); rig_draw(&p, &pp, NULL, G0 + t);
    hug_top(t, 4, 0);
}
/* H6 2070: "IN -" (three beats held) - the pet lands on top of the pile; the camera rises toward the top of the Wall */
static void s_hug6(float t, float len) {
    float u = k_ease(t, 6, len);
    rig_lod_z = 2.2f;                                  /* the crane-up: the pile keeps the detail it starts with */
    hug_bg(t, 5); wd_cam(0, lerp(-12, -42, u), lerp(1.55f, 1.5f, u)); rig_shadow = 0;
    pile(t, 0, 0);
    float land = k_out(t, 0, 6), hop = k_spring(t, 6, 5, 0.8f, 0.2f);
    rig_pet(16, lerp(-90, -24, land) - fabsf(hop), 1.5f, G0 + t, 0, t < 6 ? 1.2f : 1 - 0.2f * k_pulse(t, 6, 5), 1, 1);
    if (t >= 8) { heart_w(16, -48 - (t - 8) * 0.6f, 4 + 0.15f * (t - 8), PAL_UI_RED); bubble_side = 1; bubble("beep.", 5, (int)wd_sx(22), (int)wd_sy(-34)); bubble_side = 0; }
    hug_top(t, 5, 0);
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

/* ============ SECOND PASS: one shared physical set, never a split-screen.
 * The view is tight on the Wall and the people beside it. The far right is
 * only darkness, silhouettes and lights. It is not a Hellvile establishing shot. */
static void hq(float ax,float ay,float bx,float by,float cx,float cy,float dx,float dy,uint8_t c) {
    tk_tri((int)ax,(int)ay,(int)bx,(int)by,(int)cx,(int)cy,c);
    tk_tri((int)ax,(int)ay,(int)cx,(int)cy,(int)dx,(int)dy,c);
}
/* Project a point along the wall's length. q=1 at the foreground, q=0
 * at its distant vanishing point. Both sides and brick courses share it. */
static float hug2_shift; /* framing is set explicitly for every shot */
static void hw_point(float q,float across,float h,float *x,float *y) {
    *x=hug2_shift+128.0f+q*(across-128.0f); *y=26.0f+q*(154.0f-h-26.0f);
}
static void hw_line(float q0,float a0,float h0,float q1,float a1,float h1,uint8_t c) {
    float x,y,X,Y; hw_point(q0,a0,h0,&x,&y); hw_point(q1,a1,h1,&X,&Y);
    tk_line((int)x,(int)y,(int)X,(int)Y,c);
}
static void hw_quad(float q0,float q1,float a0,float a1,float h0,float h1,uint8_t c) {
    float x[4],y[4]; hw_point(q0,a0,h0,&x[0],&y[0]); hw_point(q1,a1,h0,&x[1],&y[1]);
    hw_point(q1,a1,h1,&x[2],&y[2]); hw_point(q0,a0,h1,&x[3],&y[3]);
    hq(x[0],y[0],x[1],y[1],x[2],y[2],x[3],y[3],c);
}
static void hug2_bg(float t) {
    sky3(PAL_PAINT(PAINT_NAVY,1),PAL_PAINT(PAINT_LAVENDER,2),PAL_RAMP(RAMP_PASTEL_PINK,6));
    /* Near-side ground; one horizon, a receding paved path and real
     * converging lines. Opposite side is just dark ground and reflected light. */
    int mid=128+(int)hug2_shift;
    hq(0,52,mid,26,mid,160,0,160,PAL_RAMP(RAMP_PEACH,4));
    hq(mid,26,240,54,240,160,mid,160,PAL_PAINT(PAINT_JET,2));
    for(int y=0;y<54;y++) for(int x=mid;x<TW;x++) if(x>mid+(y-26)*0.1f)
        tk_fb[y][x]= y<26?PAL_PAINT(PAINT_JET,1):PAL_PAINT(PAINT_BLOOD,0);
    for(int i=0;i<8;i++) {
        float q=1.0f/(1.0f+i*0.55f), y=26+q*128;
        tk_line(0,(int)y,mid-9,(int)y,PAL_RAMP(RAMP_PEACH,3));
        tk_line(mid+8,(int)y,239,(int)y,PAL_PAINT(PAINT_CHARCOAL,0));
    }
    for(int x=-32;x<280;x+=36) tk_line(mid,26,x,159,x<mid?PAL_RAMP(RAMP_PEACH,3):PAL_PAINT(PAINT_CHARCOAL,0));
    /* Local porch lamps, nothing of the other town's architecture. */
    for (int i=0;i<10;i++) {
        int x=mid+12+(int)(hashf(i+80)*(TW-mid-14)), y=35+(int)(hashf(i+21)*106);
        if (sinf((G0+t)*0.06f+i)>0.2f) tk_px(x,y,PAL_PAINT(PAINT_HELLFIRE,2));
    }
}
static void hug2_wall(void) {
    /* A tall sealed wall projects from the vanishing point to the foreground.
     * Near end, cap, lit left face and shadowed right face are distinct. */
    const float left=108,right=135,top=208;
    hw_quad(0.015f,1,left,left,0,top,PAL_RAMP(RAMP_STONE,4));
    hw_quad(0.015f,1,right,right,0,top,PAL_RAMP(RAMP_STONE,2));
    float ax,ay,bx,by,cx,cy,dx,dy;
    hw_point(1,left,0,&ax,&ay); hw_point(1,right,0,&bx,&by);
    hw_point(1,right,top,&cx,&cy); hw_point(1,left,top,&dx,&dy);
    hq(ax,ay,bx,by,cx,cy,dx,dy,PAL_RAMP(RAMP_STONE,3));
    /* Courses and staggered joints converge with depth, not a tiled wipe. */
    for(int r=0;r<14;r++) {
        float h=r*16.0f;
        hw_line(0.018f,left,h,1,left,h,PAL_RAMP(RAMP_STONE,1));
        hw_line(0.018f,right,h,1,right,h,PAL_RAMP(RAMP_STONE,1));
        hw_line(1,left,h,1,right,h,PAL_RAMP(RAMP_STONE,1));
        for(int j=0;j<15;j++) {
            float q=1.0f/(1.0f+(j+0.5f*(r&1))*0.54f);
            hw_line(q,left,h,q,left,h+16,PAL_RAMP(RAMP_STONE,2));
            hw_line(q,right,h,q,right,h+16,PAL_RAMP(RAMP_STONE,1));
        }
        hw_line(1,((r&1)?117:126),h,1,((r&1)?117:126),h+16,PAL_RAMP(RAMP_STONE,1));
    }
    hw_line(0.015f,left,0,1,left,0,PAL_RAMP(RAMP_STONE,1));
    hw_line(0.015f,right,0,1,right,0,PAL_RAMP(RAMP_STONE,1));
    hw_line(1,left,0,1,left,top,PAL_RAMP(RAMP_STONE,5));
    hw_line(1,right,0,1,right,top,PAL_RAMP(RAMP_STONE,1));
}
static void hug2_lights(float t,int k) {
    for(int side=0;side<2;side++) {
        int left=side?138+(int)hug2_shift:2,right=side?239:108+(int)hug2_shift;
        int prevx=left,prevy=5;
        for(int i=0;i<8;i++) {
            int x=left+(int)((right-left)*(i+0.5f)/8), y=9+(int)(4*sinf((i+0.5f)*PI/8));
            int on=side?(i<k||(i==k&&t>=3)):1;
            tk_line(prevx,prevy,x,y-3,side?PAL_PAINT(PAINT_CHARCOAL,0):PAL_PAINT(PAINT_CHOCOLATE,1));
            if(on) tk_circle(x,y,4,side?PAL_PAINT(PAINT_CHERRY,0):PAL_PAINT(PAINT_HONEY,2));
            tk_circle(x,y,2,on?(side?PAL_PAINT(PAINT_HELLFIRE,2):PAL_PAINT(PAINT_LEMON,2)):PAL_PAINT(PAINT_CHARCOAL,1));
            if(side && i==k && t>=3 && t<13) tk_star(x,y,3+(int)(3*k_pulse(t,3,10)),PAL_PAINT(PAINT_HELLFIRE,2));
            prevx=x;prevy=y-3;
        }
    }
}
static void hug2_cam(int right,float z) { wd_cam((120-(right?185+0.45f*hug2_shift:52+0.48f*hug2_shift))/z,-9,z); }
static void shade_pair(float t,int k) {
    hug2_cam(1,hug2_shift>0?1.25f:1.95f); rig_shadow=0;
    Skin a=sk_shade(120+k*2),b=sk_shade(121+k*2); a.s=0.87f;b.s=0.82f;
    float ca[4]={-11,20,1,21},cb[4]={11,20,-1,22};
    rig_play(&b,hugger,cb,t,NULL);rig_play(&a,hugger,ca,t,NULL);
}
/* The Mayor demonstrates his own rather official version of a huggle.
 * No unprovided dialogue is invented. The clipboard is a visual cue; Nana
 * politely recoils, hand up, eyebrows askew, mouth closed. No giant grimace. */
static void h11_nana(float t,Pose *p,void *ctx) {
    (void)ctx; float look=k_ease(t,1,6), recoil=k_ease(t,7,12), settle=k_ease(t,17,26);
    pose_rest(p,14,21);p->plant=1;p->turn=-0.52f;p->lean=0.02f+0.17f*recoil-0.035f*settle;
    p->head_dx=1.25f*recoil;p->head_tilt=0.08f*recoil;
    p->look_x=-0.85f+0.25f*settle;p->look_y=0.25f*look;
    p->eyes=EY_DOT;p->lid=0.18f*recoil;p->browL=0.48f*recoil;p->browR=-0.15f*recoil;
    p->mshape=MO_FLAT;p->smile=-0.12f*recoil;p->mouth=0;
    p->armL=0.48f+0.95f*recoil;p->elbL=0.15f-0.55f*recoil;p->pawL=recoil>0.25f?PW_PALM:PW_MITT;
    p->armR=0.42f;p->elbR=-0.75f*recoil;
    rig_contact(p,0,5.4f,8.5f,0.86f*recoil,-1);
    p->sq=1-0.055f*k_pulse(t,7,8);
}
static void h11_definition(float t) {
    float show=k_ease(t,0,8), point=k_ease(t,9,14)*(1-k_ease(t,22,28));
    Mayor m; giggs(&m,-15,21,0.72f,t,8);m.flip=1;m.front=0.38f;
    m.expr=MX_SMUG;m.look_x=0.72f;m.look_y=0.35f;m.flutter=0;m.fan=0.16f;
    m.armR=0.8f+0.55f*show;m.armL=0.45f+0.7f*point;m.mouth=0.26f*lip_open(LIPO_ANY,(int)(G0+t));
    /* The board follows the original near-hand anchor. The other wing
     * points toward it instead of gesturing independently. */
    float hx,hy; mayor_hand_at(&m,1,&hx,&hy);
    mayor_far_hand(&m,hx-3.0f*point,hy-2.0f*point,NULL,NULL);
    mayor_draw(&m);hx=mayor_hand_x[1];hy=mayor_hand_y[1];
    wd_rect(hx-6.0f,hy-8.0f,11.0f,8.5f,PAL_UI_CREAM,INK);
    wd_rect(hx-2.3f,hy-9.0f,4,1.8f,PAL_GRAY,INK);
    wd_line(hx-4,hy-5,hx+3,hy-5,0.4f,PAL_PAINT(PAINT_CARAMEL,0));
    wd_line(hx-4,hy-3,hx+1,hy-3,0.4f,PAL_PAINT(PAINT_CARAMEL,0));
    /* A compact visual definition insert above their heads. */
    tk_rect(6,21,95,15,PAL_UI_CREAM);tk_frame(6,21,95,15,PAL_PAINT(PAINT_CHOCOLATE,1));
    tk_text(12,24,"HUGGLE",PAL_PAINT(PAINT_MAGENTA,0),1);
    tk_line(58,28,68,28,PAL_PAINT(PAINT_CHOCOLATE,1));tk_line(68,28,64,25,PAL_PAINT(PAINT_CHOCOLATE,1));
    tk_line(93,28,83,28,PAL_PAINT(PAINT_CHOCOLATE,1));tk_line(83,28,87,25,PAL_PAINT(PAINT_CHOCOLATE,1));
    Skin n=sk_nana();n.s=0.85f;rig_play(&n,h11_nana,NULL,t,NULL);
}
static void s_hugpair(float t,float len) {
    int k=(int)((G0-F_HUG2)/30+0.5f);if(k>3)k=3;
    hug2_shift=k==2?38:0;
    hug2_bg(t); shade_pair(t,k); hug2_cam(0,k==2?2.25f:2.05f);rig_shadow=0;
    float sq=k_pulse(t,8,12);
    if(k==0) {
        float c[4]={-6,20,1,31};Skin a=sk_steamy();rig_play(&a,hugger,c,t,NULL);
        /* Ducks are held by one actual paw; the other arm cups them. */
        float hx=rig_hand_x[1],hy=rig_hand_y[1];
        for(int i=0;i<3;i++) {float dx=hx-3+(i%2)*4,dy=hy-1-(i/2)*3;
            wd_blob_ol(dx,dy,2.5f,2.1f-0.25f*sq,0,PAL_PAINT(PAINT_LEMON,2),INK,WB_OUT|WB_SHADE);
            wd_blob_ol(dx-1.5f,dy-2,1.4f,1.4f,0,PAL_PAINT(PAINT_LEMON,2),INK,WB_OUT);
            wd_blob_ol(dx-2.8f,dy-1.8f,0.8f,0.5f,0,PAL_PAINT(PAINT_TANGERINE,1),INK,WB_OUT);}
        word("squeak",wd_sx(3),wd_sy(-25),t-9,PAL_PAINT(PAINT_MAGENTA,0));
    } else if(k==1) {
        float a[4]={-12,20,1,32},b[4]={12,20,-1,33}; Skin h=sk_hattie(),v=sk_kevin();
        rig_play(&h,hugger,a,t,NULL);rig_play(&v,hugger,b,t,NULL);
    } else if(k==2) { h11_definition(t); }
    else {
        float c[4]={-9,20,1,34};Skin a=sk_sunny();
        rig_pet(8,12,1.65f,G0+t,-1,1-0.1f*sq,1,1);rig_play(&a,hugger,c,t,NULL);
        if(t>=9)heart_w(12,-17-(t-9)*0.38f,2.2f,PAL_UI_RED);
    }
    hug2_wall();hug2_lights(t,k);(void)len;
}
static void h2_reach(float t,Pose *p,void *ctx) {
    float *c=ctx,side=c[2],r=k_ease(t,2,12);pose_rest(p,c[0],c[1]);p->plant=1;
    p->turn=side*0.55f;p->lean=side*0.12f*r;p->eyes=EY_DOT;p->look_x=side;
    p->mshape=MO_SMILE;int h=side>0?1:0;
    if(h){p->armR=0.6f+1.0f*r;p->pawR=PW_PALM;}else{p->armL=0.6f+1.0f*r;p->pawL=PW_PALM;}
    rig_contact(p,h,c[0]+side*10,c[1]-15,r,(int)side);
}
static void both_piles(float t,int pets,int reach) {
    hug2_shift=0;hug2_bg(t);rig_shadow=0;
    /* Pull back just enough to read each silhouette, not a new town view.
     * The same physical Wall geometry stays on screen at every cut. */
    for(int side=1;side>=0;side--) {
        hug2_cam(side,0.89f); pile(t,side,0);
        if(pets) {
            float land=k_out(t,0,7), yy=lerp(-64,-22,land)-fabsf(k_spring(t,7,3,0.75f,0.25f));
            if(side) {Skin q=sk_shade(99);q.s=0.6f;Pose p;pose_rest(&p,0,yy);rig_draw(&q,&p,NULL,0);}
            else rig_pet(10,yy,1.25f,G0+t,1,1-0.15f*k_pulse(t,7,5),1,1);
        }
        if(reach) {
            hug2_cam(side,1.25f); Skin a=side?sk_shade(91):sk_citizen(77);float c[3]={side?-30:30,28,side?-1:1};
            rig_play(&a,h2_reach,c,t,NULL);
        }
    }
    hug2_wall();
}
static void s_hug13(float t,float len){both_piles(t,0,0);hug2_lights(t,4);(void)len;}
static void s_hug14(float t,float len){both_piles(t,1,0);hug2_lights(t,5);(void)len;}
static void s_hug15(float t,float len){both_piles(t,0,1);hug2_lights(t,6);(void)len;}
/* Close contact insert: one joined wrist, one palm and small crease lines.
 * The fingers don't grow, switch sides, or sprout from the brick. */
static void brick_paw(float x,float y,int side,int shade,float lift) {
    uint8_t sleeve=shade?PAL_PAINT(PAINT_JET,1):PAL_PAINT(PAINT_TANGERINE,1);
    uint8_t fur=shade?PAL_PAINT(PAINT_JET,1):PAL_PAINT(PAINT_HONEY,2),ol=shade?PAL_PAINT(PAINT_CHARCOAL,0):INK;
    float wx=x-side*5.2f,wy=y+1.5f+lift,ex=x-side*17,ey=y+10+lift;
    wd_line(ex-side*20,ey+10,ex,ey,11,ol);wd_line(ex,ey,wx,wy,10,ol);
    wd_line(ex-side*20,ey+10,ex,ey,9.5f,sleeve);wd_line(ex,ey,wx,wy,8.4f,sleeve);
    wd_blob_ol(x-side*1.4f,y+lift,5.1f,5.9f,0,fur,ol,WB_OUT|WB_SHADE);
    wd_blob_ol(x-side*3.9f,y+3.6f+lift,2.7f,2.8f,side*0.42f,fur,ol,WB_OUT);
    if(!shade) for(int q=-1;q<=1;q+=2)wd_line(x+side*2.7f,y+q*1.8f+lift,x+side*1.0f,y+q*1.4f+lift,0.45f,wd_dk(fur));
}
static void s_hug16(float t,float len) {
    float press=k_ease(t,0,8), release=k_ease(t,24,29); sky_dusk();wd_cam(0,-2,3.0f);
    wd_rect(0,-90,100,200,PAL_PAINT(PAINT_JET,2),0);
    /* Close-up cross-section, opposite faces, solid brick between palms. */
    wd_rect(-10,-90,20,180,PAL_RAMP(RAMP_STONE,4),PAL_RAMP(RAMP_STONE,1));
    wd_quad(-10,-90,-5,-94,-5,90,-10,90,PAL_RAMP(RAMP_STONE,5),0);
    wd_quad(5,-94,10,-90,10,90,5,90,PAL_RAMP(RAMP_STONE,2),0);
    for(int i=-10;i<10;i++){wd_line(-10,i*10,10,i*10,0.35f,PAL_RAMP(RAMP_STONE,1));if(i&1)wd_line(0,i*10,0,i*10+10,0.35f,PAL_RAMP(RAMP_STONE,1));}
    wd_rect(-10,-5,20,10,t>=9?PAL_RAMP(RAMP_STONE,6):PAL_RAMP(RAMP_STONE,4),PAL_RAMP(RAMP_STONE,1));
    float x=14+8*(1-press)+3*release;
    brick_paw(-x,0,1,0,0);brick_paw(x,0,-1,1,0);
    if(t>=9){heart_w(-30,-16-(t-9)*0.35f,2.3f,PAL_UI_RED);heart_w(30,-16-(t-9)*0.35f,2.3f,PAL_PAINT(PAINT_HELLFIRE,2));}
    hug2_shift=0;hug2_lights(t,7);(void)len;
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
    brick_paw(px+5,py-2,1,0,0);
    if (t < 30) for (int i = 0; i < 2; i++) word("knock", wd_sx(-2), wd_sy(-46), t - i * 20, PAL_WHITE);
    tk_post_darken((int)lerp(15, 7, night));
}


/* Title finale, frames 2800-2939. One continuous cast action across the
 * two shots. The launch prepares the final hit; TIME lands on frame 2840;
 * the pet's one word is on 2900. No new voices or score time. */
static void e_cast(float t, Pose *p, void *ctx) {
    float *c = ctx;
    int i = (int)c[3], f = F_END + (int)t;
    float land = 10 + c[2];
    float settle = k_ease(t, land, land + 10);
    float hit = k_pulse(t, 40, 6);
    pose_rest(p, c[0], c[1]);
    p->turn = c[0] < -18 ? 0.22f : -0.22f;
    act_idle(p, t, i + 21, 0.45f);
    act_jump(p, t, 10, c[2], 13 + (i % 3) * 3);
    float cheer = 0.30f + 0.70f * k_ease(t, 7, 17) - 0.50f * settle + 0.3f * hit;
    act_cheer(p, cheer);
    if (t >= land && (i & 1)) {
        p->armL = lerp(p->armL, 0.85f, settle);
        p->elbL = lerp(p->elbL, -1.3f, settle);
    }
    p->eyes = t >= 10 && t < land ? EY_STAR : EY_HAPPY;
    p->mshape = MO_SMILE; p->mouth = 0;
    /* Sunny never speaks or sings. Other cast members follow the real
     * choir's timing, then return to a closed smile during the ring-out. */
    if (i != 4 && lip_singing(LIPV_ANY, f, 0))
        act_lip(p, lip_shape(LIPV_ANY, f), lip_open(LIPO_ANY, f));
    p->lean += (c[0] < -18 ? 1 : -1) * 0.045f * settle;
    p->blush = 1;
    p->sq *= 1 - 0.045f * hit;
    if (t >= 7 && t < land + 5) p->step = 1;
}
/* The right-hand silhouettes are intentionally dark/neutral here: Pip
 * is on our side. This is not a wide view of Hellvile. The Wall never opens. */
static void end_wall(float t) {
    tk_rect(199, 0, 41, TH, PAL_PAINT(PAINT_JET, 2));
    tk_tri(209, 0, 240, 0, 240, 63, PAL_PAINT(PAINT_NAVY, 1));
    tk_tri(209, 80, 240, 44, 240, 108, PAL_PAINT(PAINT_GRAPE, 0));
    for (int i = 0; i < 3; ++i) {
        int x = 216 + i * 10;
        float jump = (t >= 10 && t < 34) ? sinf((t - 10) * PI / 24) * (7 + i) : 0;
        int y = 132 - (int)jump;
        tk_ellipse(x, y + 7 + (int)jump, 5, 2, PAL_BLACK);
        tk_ellipse(x, y - 11, 6, 7, PAL_PAINT(PAINT_JET, 1));
        tk_ellipse(x, y, 5, 9, PAL_PAINT(PAINT_JET, 1));
        tk_line(x - 4, y - 5, x - 8, y - 12, PAL_PAINT(PAINT_JET, 1));
        tk_line(x + 4, y - 5, x + 8, y - 12, PAL_PAINT(PAINT_JET, 1));
        tk_rect(x - 2, y - 13, 1, 1, PAL_PAINT(PAINT_LAVENDER, 2));
        tk_rect(x + 2, y - 13, 1, 1, PAL_PAINT(PAINT_LAVENDER, 2));
    }
    tk_rect(193, 0, 6, TH, PAL_RAMP(RAMP_STONE, 4));
    tk_rect(198, 0, 1, TH, PAL_RAMP(RAMP_STONE, 1));
    for (int y = 0; y < TH; y += 9) tk_rect(193, y, 6, 1, PAL_RAMP(RAMP_STONE, 1));
}
static void end_cast(float t) {
    Skin sk[8] = { sk_kevin(), sk_steamy(), sk_fuzz(), sk_nana(), sk_sunny(), sk_pip(), sk_bloom(), sk_hattie() };
    sk[5].s = 0.58f;
    for (int i = 0; i < 8; ++i) sk[i].s *= 1.04f;
    static const float X[8] = {-67,-50,-29,-10,12,34,52,71};
    static const float Y[8] = {5,21,0,13,27,32,4,17};
    static const float AIR[8] = {23,22,24,20,18,18,22,24};
    static const int ORD[8] = {2,6,0,7,3,1,4,5};
    float j = t >= 10 && t < 34 ? 4*((t-10)/24)*(1-(t-10)/24) : 0;
    rig_shadow = PAL_RAMP(RAMP_PASTEL_PINK, 5);
    Mayor m; giggs(&m, -91, 3, 0.78f, t, 34);
    m.flip=1;m.expr=MX_HAPPY;m.fan=.7f;m.armL=1.25f+.70f*j;m.armR=1.52f+.72f*j;
    m.legL=-.8f;m.legR=.8f;m.lean=.04f*j-.025f*k_pulse(t,34,5);
    m.mouth=lip_open(LIPO_ANY, F_END+(int)t)*0.8f;
    m.squash=1-0.15f*k_pulse(t,6,8)-0.18f*k_pulse(t,34,5);
    m.y -= 16*j; mayor_draw(&m);
    Bones b; bones_default(&b,90,0,0.72f,F_END+t);
    b.jaw=lip_open(LIPO_ANY,F_END+(int)t); b.hitL=b.hitR=0.2f+0.65f*k_pulse(t,40,6);
    b.squash=1-0.12f*k_pulse(t,6,8)-0.16f*k_pulse(t,34,5); b.y-=14*j; bones_draw(&b);
    mascotty(91,26,0.76f); /* no clock, no pose change */
    for (int q=0;q<8;++q) {
        int i=ORD[q]; float c[4]={X[i],Y[i],AIR[i],(float)i};
        rig_play(&sk[i],e_cast,c,t,NULL);
        if(i==4) {
            float beep=k_pulse(t,100,6);
            rig_pet(rig_head_x,rig_top_y+1.5f,1.0f,F_END+t,0,1-0.1f*beep,1,1);
        }
    }
}
static void end_stage(float t) {
    /* Build light toward the final chord, then keep the end card legible. */
    burst(100,91,PAL_PAINT(PAINT_LEMON,2),PAL_RAMP(RAMP_PASTEL_PINK,6),0.14f+0.05f*k_ease(t,0,40),12);
    wd_cam(20,-43,0.87f);
    wd_rect(-3000,0,6000,300,PAL_RAMP(RAMP_PASTEL_PINK,6),0);
    end_wall(t);
    end_cast(t);
}
static void s_jump(float t,float len) {
    end_stage(t);
    /* This is the lift, not a second full-screen impact. */
    if (t>=10 && t<34) speedlines(PAL_WHITE,t*0.4f,1,4,61,5,54);
    if (t>=20) {
        float u=k_ease(t,20,38);
        tk_text_outline(21,(int)lerp(-18,25,u),"BOREagotchi",PAL_PAINT(PAINT_BUBBLEGUM,2),PAL_PAINT(PAINT_MAGENTA,0),2);
    }
    (void)len;
}
static void s_pose(float t,float len) {
    end_stage(t+40);
    /* The word TIME arrives ON the hit, then settles. The first word
     * continues from the previous shot rather than falling a second time. */
    int ly=25, ty=25-(int)(8*k_spring(t,0,1,0.8f,0.25f));
    tk_text_outline(21,ly,"BOREagotchi",PAL_PAINT(PAINT_BUBBLEGUM,2),PAL_PAINT(PAINT_MAGENTA,0),2);
    tk_text_outline(159,ty,"TIME!",PAL_PAINT(PAINT_LEMON,2),PAL_PAINT(PAINT_MAGENTA,0),2);
    const char *sub="in HELLVILE PARK...";
    if(t>=4) tk_text_outline((TW-tk_text_w(sub,1))/2,47,sub,PAL_PAINT(PAINT_TEAL,0),PAL_WHITE,1);
    /* Roller gag remains, but the red drip becomes a magenta paint drip
     * in this shared child-safe group shot. Motion is over before beep. */
    int dx=120,d0=ly+15;
    float roll=k_ease(t,20,40), back=k_ease(t,43,53);
    if(t>=7 && roll<0.55f) tk_rect(dx,d0,2,(int)(7*k_ease(t,7,16)),PAL_PAINT(PAINT_MAGENTA,0));
    if(t>=43) tk_rect(dx,d0,2,(int)(7*back),PAL_PAINT(PAINT_MAGENTA,0));
    if(t>=20 && t<40) {
        int rx=(int)lerp(65,175,roll);
        tk_rect(rx-5,d0-2,10,10,PAL_PAINT(PAINT_BUBBLEGUM,1));
        tk_frame(rx-5,d0-2,10,10,PAL_PAINT(PAINT_ROSE,0));
        tk_line(rx,d0+8,rx+5,d0+20,PAL_PAINT(PAINT_HONEY,1));
    }
    if(t<3) { tk_post_shake(0,(int)(2-t)); tk_post_flash(PAL_WHITE,(int)(4-t)); }
    if(t>=3 && t<22) { tk_confetti(55,52,(int)t,3); tk_confetti(145,54,(int)t,8); }
    if(t>=60) { bubble_side=1; bubble("beep.",5,110,84); bubble_side=0; }
    if(t>=len-6) tk_post_fade((int)((t-(len-6))*2.7f));
}

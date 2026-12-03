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
/* Huggles share an acting clock and partner-relative targets. The inside
 * arm wraps across the partner's near chest, outside arm rests closer to
 * its own ribs. Elbows have fixed sides, and the heads stay outside one
 * another's silhouettes. Pair composition puts both foreground arms over
 * the partner bodies rather than allowing the second body to erase them. */
typedef struct HugPose { float cx,y,side,scale,other_scale,delay; int id,held; } HugPose;
static float hug_hold(float t,int held) {
    return held ? 1 : k_ease(t,3,10)*(1-k_ease(t,21,29));
}
static void linked_hug(float t,Pose *p,void *ctx) {
    HugPose *c=ctx; float side=c->side,tt=fmaxf(0,t),a=c->scale,b=c->other_scale;
    float hold=hug_hold(tt-c->delay,c->held),step=c->held?1:k_ease(tt,0,9);
    float gap=(a+b)*(3.75f+1.2f*(1-step));
    float sq=c->held ? 0.030f*k_pulse(fmodf(G0+tt+c->delay*2,30),9,10) : 0.05f*k_pulse(tt-c->delay,10,10);
    float x=c->cx-side*gap,y=c->y;
    pose_rest(p,x,y);
    if(!c->held) act_walk_to(p,tt,0,9,c->cx-side*(a+b)*4.95f,c->cx-side*(a+b)*3.75f,1);
    else p->plant=1;
    p->turn=side*(0.62f-0.14f*hold);p->lean=side*(0.025f+0.035f*hold);
    p->head_dx=-side*(0.45f+1.6f*hold); p->head_tilt=-side*0.065f*hold;
    p->head_dy=-0.2f*hold; p->sq=1-sq;p->ears=1-0.10f*hold;
    p->eyes=hold>0.83f?EY_CLOSED:hold>0.25f?EY_HAPPY:EY_DOT;
    float acknowledge=c->held?1:k_ease(tt-c->delay,0,5), release=c->held?0:k_ease(tt,23,29);
    act_focus(p,side*(0.42f+0.40f*acknowledge-0.22f*hold-0.18f*release),side*(0.85f-0.45f*hold),0.08f+0.25f*hold,1);
    p->head_tilt+=side*0.045f*acknowledge*(1-hold);
    p->mshape=MO_SMILE;p->smile=0.28f*hold;p->blush=0.55f*hold;
    int inside=side>0?1:0,outside=1-inside;
    p->hug_front=inside+1;
    p->armL=p->armR=0.34f; p->elbL=p->elbR=0.05f;
    if(inside){p->armR=0.65f+0.85f*hold;p->elbR=-0.8f*hold;p->pawR=PW_PALM;}
    else{p->armL=0.65f+0.85f*hold;p->elbL=-0.8f*hold;p->pawL=PW_PALM;}
    /* Stagger the contact heights so the two paws don't merge into one. */
    float py=y-(side>0?9.8f:13.0f)*b;
    rig_contact(p,inside,c->cx+side*3.2f*b,py,hold,(int)-side);
    rig_contact(p,outside,x+side*0.2f*a,y-10.3f*a,hold*0.65f,(int)side);
    if(c->id!=3 && c->id!=34 && hold<0.32f)
        act_lip(p,lip_shape(LIPV_ANY,(int)(G0+tt)),lip_open(LIPO_ANY,(int)(G0+tt))*0.5f);
}
static void pair_hug(Skin *a,Skin *b,float cx,float y,float t,int ia,int ib,int held) {
    HugPose ca={cx,y,1,a->s,b->s,0,ia,held},cb={cx,y,-1,b->s,a->s,1.5f,ib,held};
    int old=rig_hug_layer;
    rig_hug_layer=RIG_HUG_BODY;rig_play(a,linked_hug,&ca,t,NULL);rig_play(b,linked_hug,&cb,t,NULL);
    rig_hug_layer=RIG_HUG_FORE;rig_play(b,linked_hug,&cb,t,NULL);rig_play(a,linked_hug,&ca,t,NULL);
    rig_hug_layer=old;
}
/* Unequal partner or a prop: a planted, readable reach to the actual
 * partner surface. The other hand stays nearer the character's body. */
static void hugger(float t,Pose *p,void *ctx) {
    float *c=ctx,side=c[2],tt=fmaxf(0,t),hold=hug_hold(tt,0),sq=k_pulse(tt,10,9);
    pose_rest(p,c[0],c[1]);act_walk_to(p,tt,0,8,c[0]-side*2,c[0]+side*2,1);
    p->turn=side*0.62f;p->lean=side*0.055f*hold;p->sq=1-0.06f*sq;
    p->head_tilt=-side*0.06f*hold;p->head_dx=-side*0.8f*hold;
    act_focus(p,side*(0.46f+0.36f*k_ease(tt,1,7)-0.16f*hold),side*(0.90f-0.36f*hold),0.18f*hold,1);
    p->eyes=hold>0.7f?EY_CLOSED:EY_DOT;p->mshape=MO_SMILE;p->blush=0.5f*hold;
    int inside=side>0?1:0,outside=1-inside;
    p->armL=0.46f+0.55f*hold;p->armR=0.50f+0.75f*hold;p->elbL=-0.45f*hold;p->elbR=-0.65f*hold;
    p->pawL=p->pawR=PW_PALM;p->hug_front=inside+1;
    rig_contact(p,inside,c[0]+side*9.5f,c[1]-13.5f+0.4f*sq,hold,(int)-side);
    rig_contact(p,outside,c[0]+side*1.5f,c[1]-10.3f,hold*0.65f,(int)side);
    if((int)c[3]!=3&&(int)c[3]!=34&&hold<0.3f)act_lip(p,lip_shape(LIPV_ANY,(int)(G0+tt)),lip_open(LIPO_ANY,(int)(G0+tt))*0.6f);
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
    Skin n=sk_nana(),s=sk_sunny(); pair_hug(&n,&s,0,10,t,2,3,0);
    /* The body pass leaves the second character's head anchor intact. */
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
/* H4 2010: a declaration, a child's tiny take, then a voluntary toy hug.
 * Three beats: read the board, look up and question, draw Flops close. */
static void h4_pip(float t,Pose *p,void *ctx) {
    (void)ctx;float tt=fmaxf(0,t),look=k_ease(tt,4,11),ask=k_ease(tt,9,14)*(1-k_ease(tt,17,22));
    float hug=k_ease(tt,17,24),sq=k_pulse(tt,22,7);
    pose_rest(p,-12,12);p->plant=1;p->turn=0.28f+0.43f*look-0.50f*hug;
    /* The eyes find the declaration first, the torso follows; a small
     * recoil settles before the voluntary hug rather than snapping. */
    float recoil=k_ease(tt,7,11)*(1-k_ease(tt,13,19));
    p->lean=0.025f*look-0.05f*recoil-0.04f*hug;p->head_tilt=-0.11f*look+0.10f*recoil+0.19f*hug;
    p->head_dy=-0.65f*look+0.35f*recoil+0.6f*hug;p->head_dx=-.45f*recoil;
    float glance=k_ease(tt,2,6), up=k_ease(tt,6,11), toy=k_ease(tt,16,21);
    act_focus(p,0.37f+0.48f*glance-0.70f*toy,0.70f+0.20f*up-0.85f*toy,0.22f-1.02f*up+1.58f*toy,1);
    p->blink=k_pulse(tt,8,3);p->browL=0.20f*ask;p->browR=0.38f*ask;
    p->eyes=hug>0.76f?EY_HAPPY:EY_DOT;p->mshape=ask>0.45f?MO_O:MO_SMILE;p->mouth=0.10f*ask;
    p->ears=1-0.14f*ask-0.08f*sq-.07f*recoil;p->sq=1-0.045f*sq-.025f*recoil;p->blush=0.32f+0.26f*hug;
    p->armL=0.95f;p->elbL=-1.15f;p->pawL=PW_HOLD;p->flops_cup=1;
    p->armR=0.40f+0.85f*ask+0.75f*hug;p->elbR=-0.65f*ask-0.95f*hug;p->pawR=ask>0.5f?PW_PALM:PW_HOLD;
    rig_contact(p,0,-14.0f,2.4f-1.5f*hug,1,1);
    rig_contact(p,1,-9.0f+3.8f*ask-3.2f*hug,1.2f-0.7f*ask,0.82f*(ask+hug),-1);
}
static void h4_board(const Mayor *m) {
    float hx=mayor_hand_x[1],hy=mayor_hand_y[1];(void)m;
    wd_rect(hx-7,hy-8,10,10,PAL_UI_CREAM,INK);wd_rect(hx-3.7f,hy-9,4,2,PAL_GRAY,INK);
    /* readable miniature declaration: title, two figures, and one arrow */
    wd_text(hx-6.0f,hy-7.0f,"HUGGLE",0.20f,PAL_PAINT(PAINT_CHOCOLATE,1),0);
    wd_blob(hx-4,hy-3,0.8f,0.9f,0,PAL_PAINT(PAINT_ROSE,1),0);
    wd_blob(hx+0.2f,hy-3,0.8f,0.9f,0,PAL_PAINT(PAINT_TEAL,1),0);
    wd_line(hx-3.5f,hy-1.5f,hx-0.5f,hy-1.5f,0.35f,PAL_PAINT(PAINT_CHOCOLATE,1));
}
static void s_hug4(float t,float len) {
    hug_bg(t,3);wd_cam(0,-16,2.45f);rig_shadow=0;
    float show=k_ease(t,0,5),explain=k_ease(t,3,8)*(1-k_ease(t,16,22));
    Mayor m;giggs(&m,22,12,0.8f,t,9);m.flip=-1;m.front=0.28f;m.expr=MX_SMUG;
    m.armR=1.0f+0.48f*show;m.armL=0.35f+0.7f*explain;m.fan=0.12f;m.flutter=0;
    m.look_x=lerp(-0.65f,-0.92f,k_ease(t,5,14));m.look_y=0.35f+0.40f*k_ease(t,8,16);
    m.head_dy=.55f*k_pulse(t,5,6)+.7f*explain;m.mouth=.23f*lip_open(LIPO_ANY,(int)(G0+t))*(1-k_ease(t,16,20));
    m.legL=-.6f;m.legR=.6f;m.lean=.045f*show+.025f*explain;m.body_dy=.65f*explain;
    m.head_tilt=.08f*explain-.04f*k_ease(t,18,23);m.front=.28f+.14f*explain;
    float hx,hy;mayor_hand_at(&m,1,&hx,&hy);
    if(explain>0.02f)mayor_far_hand(&m,hx-2.5f*explain,hy-2.0f*explain,NULL,NULL);
    mayor_draw(&m);h4_board(&m);
    Skin p=sk_pip();p.s=0.82f;rig_play(&p,h4_pip,NULL,t,NULL);
    if(t>=23)heart_w(-13,-30-(t-23)*0.32f,1.8f,PAL_UI_PINK);
    hug_top(t,3,0);(void)len;
}
/* H5/H6: a group of distinct embracing pairs, not a heap of intersecting
 * torsos. Rear row first, then front row and silent Sunny. Mascotty is
 * a completely stationary fixture. Reuse the same held pose in H6/H7. */
static void pile(float t,int shade,float cx) {
    Skin cast[9]={sk_citizen(71),sk_hattie(),sk_fuzz(),sk_nana(),sk_bloom(),sk_steamy(),sk_kevin(),sk_citizen(75),sk_sunny()};
    for(int i=0;i<9;i++){float sz=cast[i].s*0.83f;if(shade)cast[i]=sk_shade(80+i);cast[i].s=sz;}
    pair_hug(&cast[2],&cast[3],cx-19,0,t,2,4,1);
    pair_hug(&cast[4],&cast[5],cx+19,0,t,5,6,1);
    if(!shade)mascotty(cx,6,0.79f);else{Skin q=sk_shade(99);q.kind=SK_BEAR;q.s=0.79f;Pose p;pose_rest(&p,cx,6);rig_draw(&q,&p,NULL,0);}
    pair_hug(&cast[0],&cast[1],cx-45,16,t,0,1,1);
    pair_hug(&cast[6],&cast[7],cx+45,16,t,6,7,1);
    Pose u;pose_rest(&u,cx+4,23);u.plant=1;u.eyes=EY_HAPPY;u.armL=0.92f;u.armR=0.78f;u.elbL=-1.0f;u.elbR=-0.75f;u.blush=0.55f;rig_draw(&cast[8],&u,NULL,t);
    if(!shade){Skin p=sk_pip();p.s=0.62f;Pose pp;pose_rest(&pp,cx-14,24);pp.plant=1;pp.armL=1.04f;pp.elbL=-1.14f;pp.armR=1.15f;pp.elbR=-1.2f;pp.pawL=PW_HOLD;pp.pawR=PW_PALM;pp.flops_cup=1;pp.eyes=EY_HAPPY;rig_contact(&pp,0,cx-15.3f,16.7f,1,1);rig_contact(&pp,1,cx-12.0f,16.6f,1,-1);rig_draw(&p,&pp,NULL,t);}
}
static void s_hug5(float t,float len){hug_bg(t,4);wd_cam(-3,-11,1.55f);rig_shadow=0;pile(t,0,0);hug_top(t,4,0);(void)len;}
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
    pair_hug(&a,&b,0,20,t,21,22,0);
}
/* The Mayor demonstrates his own rather official version of a huggle.
 * No unprovided dialogue is invented. The clipboard is a visual cue; Nana
 * politely recoils, hand up, eyebrows askew, mouth closed. No giant grimace. */
static void h11_nana(float t,Pose *p,void *ctx) {
    (void)ctx; float look=k_ease(t,1,6), recoil=k_ease(t,7,12), settle=k_ease(t,17,26);
    pose_rest(p,14,21);p->plant=1;p->turn=-0.52f;p->lean=0.02f+0.17f*recoil-0.035f*settle;
    p->head_dx=1.25f*recoil;p->head_tilt=0.08f*recoil;
    act_focus(p,-0.66f-0.14f*look+0.32f*recoil-0.10f*settle,-0.85f+0.25f*settle,0.25f*look,1);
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
    m.legL=-.7f;m.legR=.7f;m.lean=.04f*point;m.body_dy=.45f*point;m.head_tilt=.06f*point;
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
typedef struct Cradle { float x,y,s; int silent; } Cradle;
static void cradle_pose(float t,Pose *p,void *ctx) {
    Cradle *c=ctx;float q=k_ease(t,3,11),squeeze=k_pulse(t,12,10),release=k_ease(t,23,29);
    pose_rest(p,c->x,c->y);p->plant=1;p->turn=0.05f+0.14f*q;p->lean=-0.035f*q;p->sq=1-0.05f*squeeze;
    act_focus(p,0.24f-0.15f*q,0.10f*(1-q),0.70f*q,1);p->eyes=q>0.85f&&release<0.4f?EY_HAPPY:EY_DOT;p->mshape=MO_SMILE;p->head_dy=0.45f*q;
    p->armL=0.85f;p->elbL=-1.1f;p->armR=0.94f;p->elbR=-1.2f;p->pawL=PW_HOLD;p->pawR=PW_PALM;p->hug_front=2;
    float y=c->y-(9.0f+2.1f*q-0.9f*release)*c->s;
    rig_contact(p,0,c->x-3.2f*c->s,y,1,1);rig_contact(p,1,c->x+3.2f*c->s,y-0.5f*c->s,1,-1);
    if(!c->silent&&q<0.5f)act_lip(p,lip_shape(LIPV_ANY,(int)(G0+t)),lip_open(LIPO_ANY,(int)(G0+t))*0.5f);
}
static void s_hugpair(float t,float len) {
    int k=(int)((G0-F_HUG2)/30+0.5f);if(k>3)k=3;
    hug2_shift=k==2?38:0;
    hug2_bg(t); shade_pair(t,k); hug2_cam(0,k==2?2.25f:2.05f);rig_shadow=0;
    float sq=k_pulse(t,8,12);
    if(k==0) {
        Skin a=sk_steamy();Cradle c={0,20,a.s,0};
        rig_hug_layer=RIG_HUG_BODY;rig_play(&a,cradle_pose,&c,t,NULL);
        float hx=(rig_hand_x[0]+rig_hand_x[1])*0.5f,hy=(rig_hand_y[0]+rig_hand_y[1])*0.5f-1.2f;
        for(int i=0;i<3;i++){float dx=hx-3+(i%2)*4,dy=hy-1-(i/2)*3;
            wd_blob_ol(dx,dy,2.5f,2.1f-0.25f*sq,0,PAL_PAINT(PAINT_LEMON,2),INK,WB_OUT|WB_SHADE);
            wd_blob_ol(dx-1.5f,dy-2,1.4f,1.4f,0,PAL_PAINT(PAINT_LEMON,2),INK,WB_OUT);
            wd_blob_ol(dx-2.8f,dy-1.8f,0.8f,0.5f,0,PAL_PAINT(PAINT_TANGERINE,1),INK,WB_OUT);}
        rig_hug_layer=RIG_HUG_FORE;rig_play(&a,cradle_pose,&c,t,NULL);rig_hug_layer=RIG_ALL;
        word("squeak",wd_sx(3),wd_sy(-25),t-9,PAL_PAINT(PAINT_MAGENTA,0));
    } else if(k==1) {
        Skin h=sk_hattie(),v=sk_kevin();pair_hug(&h,&v,0,20,t,32,33,0);
    } else if(k==2) { h11_definition(t); }
    else {
        Skin a=sk_sunny();Cradle c={0,20,a.s,1};
        rig_hug_layer=RIG_HUG_BODY;rig_play(&a,cradle_pose,&c,t,NULL);
        float hx=(rig_hand_x[0]+rig_hand_x[1])*0.5f,hy=(rig_hand_y[0]+rig_hand_y[1])*0.5f+0.8f;
        rig_pet(hx,hy+3.1f,1.03f,G0+t,0,1-0.09f*sq,1,1);
        rig_hug_layer=RIG_HUG_FORE;rig_play(&a,cradle_pose,&c,t,NULL);rig_hug_layer=RIG_ALL;
        if(t>=9)heart_w(10,-19-(t-9)*0.38f,2.2f,PAL_UI_PINK);
    }
    hug2_wall();hug2_lights(t,k);(void)len;
}
static void h2_reach(float t,Pose *p,void *ctx) {
    float *c=ctx,side=c[2],r=k_ease(t,2,12);pose_rest(p,c[0],c[1]);p->plant=1;
    p->turn=side*0.55f;p->lean=side*0.12f*r;p->eyes=EY_DOT;
    act_focus(p,side*(0.52f+0.30f*r),side*0.90f,0.20f*r,1);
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


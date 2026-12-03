/* sc40.c - SC40 (3-01) ACT CARD / FUN FAIR - NIGHT (CUTE MODE). Bedtime!
 * crossed out. A flat side view: Sunny marches right with the bubble wand,
 * the pet on their head, conducting bubbles that swallow demons; pops to
 * hearts. Two TRUTH 4 inserts (no child). Steamy hooks a bubbled demon:
 * "...Nope. Don't know that one either." Blub. On past FREE HUGS to the tent. */
#include "act2_common.h"
#include "panic_acting.h"
#define SHOTS(X) X(main, 40.0)
#include "scene_tl.h"
#define BEAT (60.0f / 140.0f)
static const float W1 = 3.0f, TR1 = 7.6f, W2 = 12.0f, TR2 = 16.4f, T_DUCK = 19.5f, ST1 = 23.6f, T_BLUB = 26.4f, W3 = 28.0f, T_END = 36.0f;
static const Cut C[] = { { 0, 0, 0, 1, 1, 0, 1 }, { W1, 0, -24, 2.2f, 2.3f, 0, 0 }, { 6.0f, 0, -19, 2.75f, 2.90f, 0, 0 }, { W2, 0, -24, 2.0f, 2.2f, 0, 0 },
    { T_DUCK, 0, -14, 3.0f, 3.4f, 0, 2 }, { ST1 - 0.2f, 0, -18, 4.2f, 4.6f, 0, 2 }, { W3, 0, -26, 1.6f, 1.8f, 0, 0 }, { 33.0f, 0, -30, 1.3f, 1.4f, 0, 0 } };
static float sunny_x(float ta) { return (ta - W1) * 16; }   /* marching right at a constant pace */
static void cute_bg(float ta, float cx) {
    static const uint8_t c[] = { PAL_PAINT(PAINT_LAVENDER, 2), PAL_PAINT(PAINT_LAVENDER, 1) };
    tk_vgrad(0, 0, TW, TH, c, 2);
    for(int i=-12;i<40;i++){float x=i*36.f; if(fabsf(x-cx)>280)continue; wd_rect(x-16,-64,32,26,PAL_PAINT(PAINT_LAVENDER,1),0);wd_tri(x-19,-64,x+19,-64,x,-78,PAL_PAINT(PAINT_GRAPE,1));wd_line(x-18,-80,x+18,-80,.25f,PAL_PAINT(PAINT_GRAPE,1));wd_blob_ol(x,-78,1.7f,2.5f,0,PAL_PAINT(PAINT_GRAPE,1),INK,0);}
    wd_rect(cx - 400, 0, 800, 100, PAL_RAMP(RAMP_GRASS, 5), 0);
    wd_rect(cx - 400, 0, 800, 2, PAL_RAMP(RAMP_GRASS, 6), 0);
    for(int i=-12;i<90;i++){float x=i*11.f;if(fabsf(x-cx)>240)continue;wd_line(x,3,x+4,5,.22f,PAL_RAMP(RAMP_GRASS,4));}
    for (int k = -6; k < 30; k++) { float x = k * 70.0f; if (x < cx - 300 || x > cx + 300) continue;
        int kind = (k % 4 + 4) % 4; uint8_t col = kind == 0 ? PAL_PAINT(PAINT_MINT, 2) : kind == 1 ? PAL_PAINT(PAINT_ROSE, 2) : kind == 2 ? PAL_PAINT(PAINT_LEMON, 2) : PAL_PAINT(PAINT_SKY, 2);
        fair_stall(x,40,col,NULL,0);
        for(int j=0;j<3;j++)wd_blob_ol(x-16+j*16,-13,2.4f,2.4f,0,PAL_PAINT(PAINT_LAVENDER,1),PAL_PAINT(PAINT_GRAPE,0),WB_SHADE);
        wd_rect(x-21,-7,42,2,PAL_PAINT(PAINT_CARAMEL,1),INK);
        for(int j=0;j<4;j++)wd_line(x-16+j*10,-5,x-16+j*10,0,.25f,PAL_PAINT(PAINT_LAVENDER,1)); }
    if (cx > 260) { wd_rect(400, -20, 40, 20, PAL_PAINT(PAINT_ROSE, 2), INK); tk_text((int)wd_sx(402), (int)wd_sy(-18), "FREE HUGS", PAL_PAINT(PAINT_MAGENTA, 0), 1); }
    if (cx > 400) fair_tent(560, 70, 60, PAL_PAINT(PAINT_MINT, 1));
}
/* The three wave origins are fixed in the fair's world. Bubbles carry
 * their birth positions, not the current position of the marching actor. */
static float route_x(float ta){return sunny_x(ta<W3?ta:ta-(W3-T_DUCK));}
static float wand_x,wand_y;
static void bubbles(float ta,float sx,float t0,float t1) {
    (void)sx;
    if(ta<t0||ta>t1+2)return;
    for(int i=0;i<10;i++){
        float born=t0+i*BEAT*2;if(ta<born||born>t1)continue;
        float age=ta-born, x=route_x(born)+13+age*22,y=-18-5*sinf(age*2+i)-age*3;
        float pop=2*BEAT;
        if(age<pop){float r=lerp(2.1f,6.1f,seg(age,0,.20f));
            wd_blob(x,y,r,r,0,PAL_PAINT(PAINT_LAVENDER,2),0);
            if(i%2==0&&age>.18f)puff_demon(x,y+1.5f,.62f,ta*30,-1);
            soap(x,y,r,PAL_PAINT(PAINT_SKY,2));wd_blob(x-r*.35f,y-r*.46f,.8f,.6f,0,PAL_WHITE,0);
        }else if(age<pop+.8f){float q=age-pop;tk_heart((int)wd_sx(x)-3,(int)wd_sy(y)+(int)(q*22),1,PAL_PAINT(PAINT_ROSE,2));
            if(q<.14f)for(int j=0;j<5;j++){float a=j*1.256637f;wd_blob(x+cosf(a)*(4+q*20),y+sinf(a)*(4+q*20),.65f,.65f,0,PAL_WHITE,0);}}
    }
}
static void march(float ta,float sx){
    Skin k=sk_sunny();k.s=.91f;Pose p;pose_rest(&p,sx,0);p.plant=1;p.turn=.78f;
    float phase=(ta-W1)/BEAT,beat=.5f+.5f*sinf(phase*3.14159265f),pink=fa_beat(ta,TR2+.14f,TR2+.42f,TR2+1.0f,TR2+1.35f);
    float lookdown=fa_beat(ta,TR1+.14f,TR1+.40f,TR1+1.0f,TR1+1.4f);
    act_stride(&p,sx,8.0f,0);p.step=1;act_focus(&p,.85f-.25f*pink,.9f,.64f*lookdown+.38f*pink,1);
    p.lean=.06f;p.head_tilt=-.045f*beat+.09f*lookdown;p.browL=.15f+.22f*pink;p.browR=.15f+.14f*lookdown;
    p.mshape=MO_FLAT;p.pawR=PW_HOLD;p.armR=1.0f+.4f*beat;p.elbR=-.66f;p.gripR=.75f;
    rig_contact(&p,1,sx+5.5f, -10.5f-1.6f*beat,.90f,-1);
    /* The spare prizes are carried on a visible shoulder strap, on the
     * far side of the silhouette. Their placement follows the torso. */
    wd_tube(sx-6, -7, sx-10,-24,1.8f,1.8f,INK,PAL_RAMP(RAMP_STEEL,1),PAL_RAMP(RAMP_STEEL,3),PAL_RAMP(RAMP_STEEL,5));
    wd_blob_ol(sx-8,-20,3.7f,4.1f,0,PAL_RAMP(RAMP_STEEL,3),INK,WB_SHADE);
    wd_rect(sx-10,-12,5.0f,6.4f,PAL_PAINT(PAINT_CARAMEL,1),INK);
    rig_draw(&k,&p,NULL,ta*30);
    wd_line(sx-3.4f,-16,sx+2.7f,-6.6f,.55f,PAL_PAINT(PAINT_CARAMEL,0));
    float x=rig_hand_x[1],y=rig_hand_y[1],dx=5.7f,dy=-5.3f-2.1f*beat;
    wand_x=x+dx;wand_y=y+dy;
    wd_tube(x,y,wand_x,wand_y,.56f,.43f,INK,PAL_PAINT(PAINT_LEMON,0),PAL_PAINT(PAINT_LEMON,1),PAL_WHITE);
    soap(wand_x,wand_y,2.3f,PAL_PAINT(PAINT_SKY,2));rig_grip(1,atan2f(dy,dx),.68f);
    float px=rig_head_x,py=rig_top_y+1.3f;Pet q;rig_pet_rest(&q,px,py,.72f,ta*30);q.horn=1;q.mouth=0;q.look_x=.7f;q.look_y=lookdown;q.sq=1-.08f*beat;
    rig_shadow=0;rig_pet_draw(&q);rig_shadow=PAL_PAINT(PAINT_NAVY,0);
}
static void truth_insert(int which) {
    tk_clear(PAL_PAINT(PAINT_NAVY, 0)); wd_cam(0, -10, 4);
    if (!which) { for (int k = 0; k < 12; k++) wd_blob(cosf(k) * 8, -10 + sinf(k) * 6, 3, 2, 0, PAL_PAINT(PAINT_CHERRY, k & 1), 0); wd_blob_ol(0, -2, 4, 4.6f, 0.3f, PAL_PAINT(PAINT_CHERRY, 0), INK, WB_SHADE); wd_tube(1, -6, 3, -10, 1, 0.8f, INK, PAL_PAINT(PAINT_CHERRY, 0), PAL_PAINT(PAINT_CHERRY, 1), PAL_PAINT(PAINT_CHERRY, 2)); }
    else { wd_blob_ol(0, -10, 9, 9, 0, PAL_PAINT(PAINT_CHERRY, 0), PAL_PAINT(PAINT_SKY, 2), 0); wd_line(-9, -10, 9, -10, 0.6f, PAL_PAINT(PAINT_NAVY, 0)); }
}
static void steamy_tub(float ta) {
    wd_cam(0, -14, ta < ST1 - 0.2f ? lerp(3.0f, 3.4f, seg(ta, T_DUCK, ST1)) : lerp(4.2f, 4.6f, seg(ta, ST1, W3)));
    cute_bg(ta, 0);
    wd_blob_ol(0, 0, 24, 6, 0, PAL_PAINT(PAINT_SKY, 1), INK, 0);
    float sink = seg(ta, T_BLUB, T_BLUB + 0.8f);
    float hx=-10,hy=10+sink*32;
    Skin k=sk_steamy();k.s=1.04f;Pose p;pose_rest(&p,hx,hy);p.plant=1;p.turn=.4f;
    float inspect=fa_beat(ta,T_DUCK+.6f,T_DUCK+1.6f,T_BLUB,T_BLUB+.3f);
    act_focus(&p,.65f+.20f*inspect,.90f,.34f*inspect,1);p.head_tilt=.12f*inspect;p.browL=.30f*inspect;p.browR=-.08f*inspect;p.eyes=EY_DOT;p.lid=.16f*inspect;
    p.armR=.83f+.42f*inspect;p.elbR=-.60f;p.pawR=PW_HOLD;p.armL=.38f;
    p.mouth=lip("a3_01_steamy_01",(int)((ta-ST1)*30),66);p.mshape=p.mouth>.05f?MO_OPEN:MO_FLAT;
    rig_contact(&p,1,hx+6.7f,hy-11.2f,1,-1);
    rig_shadow=0;rig_draw(&k,&p,NULL,ta*30);
    float handx=rig_hand_x[1],handy=rig_hand_y[1],duckx=rig_head_x,ducky=rig_top_y+1.4f;
    ducky=fminf(ducky,.2f);
    wd_blob_ol(duckx,ducky,2.7f,1.8f,0,PAL_PAINT(PAINT_LEMON,1),INK,WB_SHADE);
    wd_blob_ol(duckx+1.8f,ducky-1.9f,1.55f,1.6f,0,PAL_PAINT(PAINT_LEMON,2),INK,0);
    wd_tri(duckx+3,ducky-2,duckx+4.5f,ducky-1.5f,duckx+3,ducky-.8f,PAL_PAINT(PAINT_TANGERINE,1));
    wd_rect(-30,2,52,25,PAL_PAINT(PAINT_SKY,1),INK);
    wd_line(-29,2,21,2,.55f,PAL_PAINT(PAINT_SKY,2));
    for(int j=0;j<5;j++){float x=-26+j*10;wd_line(x,5,x+5,5,.3f,PAL_PAINT(PAINT_SKY,2));}
    wd_blob_ol(18,-1,3,2,0,PAL_PAINT(PAINT_LEMON,1),INK,WB_SHADE);wd_blob_ol(20,-3,1.5f,1.7f,0,PAL_PAINT(PAINT_LEMON,2),INK,0);wd_tri(21,-3,23,-2.5f,21,-2,PAL_PAINT(PAINT_TANGERINE,1));             /* the duck nobody knows, facing the Wall */
    float lift = seg(ta, T_DUCK + 1.2f, T_DUCK + 2.2f);
    float bx = lerp(-40, 8, seg(ta, T_DUCK, T_DUCK + 1.4f)), by = lerp(-12, -18, lift);
    if (ta < T_BLUB) { wd_line(handx,handy,bx,by+3,.60f,PAL_PAINT(PAINT_CARAMEL,0));rig_grip(1,atan2f(by+3-handy,bx-handx),.65f); soap(bx, by, 6, PAL_PAINT(PAINT_SKY, 2)); puff_demon(bx, by + 2, 0.8f, 0, -1); }
    else if (ta < T_BLUB + 0.6f) { tk_heart((int)wd_sx(bx) - 3, (int)wd_sy(by), 1, PAL_PAINT(PAINT_ROSE, 2)); wd_blob(bx + 2, by, 2, 2, 0, PAL_WHITE, WB_OUT); }
    fa_caption("...Nope. Don't know that one either.",ta,ST1,2.2f);
    if (ta >= T_BLUB + 0.6f && ta < T_BLUB + 1.2f) tk_text_outline((int)wd_sx(hx)-8,(int)wd_sy(-7),"blub",PAL_WHITE,PAL_PAINT(PAINT_GRAPE,0),1);
}
void scene_main(int f, int n) {
    float ta = f / 30.0f; (void)n;
    int k = cut_at(C, 8, ta, 40);
    if (k == 1) {
        tk_clear(PAL_PAINT(PAINT_CARAMEL, 1)); tk_rect(40, 10, 160, 150, PAL_UI_CREAM); tk_frame(40, 10, 160, 150, PAL_PAINT(PAINT_CHOCOLATE, 1));
        static const char *L[5] = { "18:00 Welcome!", "19:00 Bake-Off!", "20:00 Bandstand!", "21:00 (we don't do that)", "22:00 Bedtime!" };
        for (int i = 0; i < 5; i++) tk_text(56, 32 + i * 22, L[i], PAL_PAINT(PAINT_NAVY, 1), 1);
        if(ta>1.4f)tk_text(108,111,"weather",PAL_PAINT(PAINT_CHERRY,0),1);
        for (int s = 0; s < 3; s++) { float w = seg(ta, 0.5f + s * 0.25f + (s ? 0.17f : 0), 0.65f + s * 0.25f + (s ? 0.17f : 0)) * 56; tk_line(98, 125 + s * 2, 98 + (int)w, 121 + s * 2 + s, PAL_PAINT(PAINT_CHERRY, 0)); }
        return;
    }
    if ((ta >= TR1 && ta < TR1 + 4 / 30.0f) || (ta >= TR2 && ta < TR2 + 4 / 30.0f)) { truth_insert(ta >= TR2); return; }
    if (k == 2) { pa_reset();steamy_tub(ta); return; }
    pa_reset();float sx=route_x(ta);
    wd_cam(sx+(ta>=33?54:ta>=6&&ta<W2?15:25)+wd_cx,wd_cy,wd_z);
    cute_bg(ta, sx);
    if (ta >= W2 && ta < T_DUCK) {   /* the teacups, still turning backwards; the red one still red */
        float tx = sunny_x(W2) + 70; wd_blob_ol(tx, 0, 30, 6, 0, PAL_PAINT(PAINT_LAVENDER, 1), INK, 0);
        for (int c = 0; c < 3; c++) { float a = -ta * 2 + c * 2.1f; wd_quad(tx + cosf(a) * 20 - 6, -8, tx + cosf(a) * 20 + 6, -8, tx + cosf(a) * 20 + 5, 0, tx + cosf(a) * 20 - 5, 0, c == 0 ? PAL_PAINT(PAINT_CHERRY, 1) : PAL_PAINT(PAINT_MINT, 2), INK); }
    }
    if (ta < 6.5f) {   /* behind Sunny at the start: Rivet's prize case, open, glass cracked, velvet empty */
        float cx = 24;
        wd_rect(cx - 12, -14, 24, 14, PAL_RAMP(RAMP_STEEL, 3), INK); for (int r = 0; r < 5; r++) wd_blob(cx - 10 + r * 5, -13, 0.6f, 0.6f, 0, PAL_RAMP(RAMP_STEEL, 6), WB_OUT);
        wd_rect(cx - 10, -12, 20, 8, PAL_PAINT(PAINT_GRAPE, 0), 0);
        wd_quad(cx - 12, -14, cx + 12, -14, cx + 10, -30, cx - 14, -30, PAL_RAMP(RAMP_STEEL, 2), INK);   /* the lid, up */
        wd_line(cx - 4, -12, cx + 2, -8, 0.3f, PAL_WHITE); wd_line(cx + 2, -8, cx - 1, -5, 0.3f, PAL_WHITE); wd_line(cx + 2, -8, cx + 7, -7, 0.3f, PAL_WHITE);   /* the crack */
    }
    if (ta >= W3 + 2) {   /* ahead, the demons pile onto the bake tent */
        { float tx0 = route_x(39.0f) + 52; fair_tent(tx0, 70, 60, PAL_PAINT(PAINT_MINT, 1)); }
        for (int i = 0; i < 9; i++) { float t0 = W3 + 2 + i * 0.5f; if (ta < t0) continue; float u = seg(ta, t0, t0 + 1.2f);
            float tx = route_x(39.0f) + 52; float x = lerp(tx - 60 + i * 6, tx + (i % 3 - 1) * 10, u), y = lerp(-2, -64 - (i / 3) * 10, u) - 14 * sinf(u * 3.14f); puff_demon(x, y, 1.0f, ta * 30 + i * 7, 1); }
    }
    march(ta, sx);
    float t0 = ta < W2 ? W1 + 0.5f : ta < T_DUCK ? W2 + 0.3f : W3 + 0.2f;
    bubbles(ta, sx, t0, t0 + 6);
    if (ta >= TR1 + 4 / 30.0f && ta < W2) { wd_blob(sunny_x(TR1) + 30, -2, 1.6f + 0.4f * fabsf(sinf(ta * 8)), 1.6f, 0, PAL_PAINT(PAINT_CHERRY, 0), 0); }   /* one heart is beating */
    if (ta >= TR2 + 4 / 30.0f && ta < T_DUCK) for (int i = 0; i < 3; i++) soap(sx + 16 + i * 9, -18 - i, 4, PAL_PAINT(PAINT_ROSE, 2));   /* the bubbles come out faintly pink */
    
}
void scene_main_audio(double t0, double dur) { (void)t0; (void)dur; }
void tk_music(void) {
    tk_note(0, 0.3, 84, TKV_SINE, 0.3f); tk_note(0.12, 0.3, 79, TKV_SINE, 0.25f); for (int s = 0; s < 3; s++) tk_slide(0.5 + s * 0.42, 0.15, 72, 76, TKV_NOISE, 0.1f);
    static const int H[8] = { 84, 88, 91, 88, 89, 93, 91, 0 };       /* the cute HOOK: glockenspiel + music box */
    for (int i = 0; ; i++) { double t = W1 + i * BEAT / 2; if (t >= 39) break; if ((t >= TR1 && t < TR1 + 0.14) || (t >= TR2 && t < TR2 + 0.14)) continue; if (H[i % 8]) { tk_note(t, 0.2, H[i % 8], TKV_SINE, 0.12f); tk_note(t, 0.08, H[i % 8] + 12, TKV_TRI, 0.04f); } }
    for (double t = W1 + 2 * BEAT; t < 34; t += 2 * BEAT) { if (t >= T_DUCK && t < W3) continue; tk_slide(t, 0.05, 90, 96, TKV_SINE, 0.08f); }   /* pops on the beat */
    tk_slide(TR1, 0.13, 40, 50, TKV_NOISE, 0.4f); tk_note(TR1 + 0.2, 0.15, 40, TKV_SINE, 0.3f); tk_note(TR1 + 0.45, 0.15, 40, TKV_SINE, 0.3f);   /* wet pop; ba-dum */
    tk_slide(TR2, 0.13, 40, 50, TKV_NOISE, 0.4f); tk_note(TR2 + 0.2, 0.05, 92, TKV_SINE, 0.15f);
    babble_line(ST1, 2.2f, 68, 0.2f); tk_slide(T_BLUB + 0.6, 0.3, 60, 48, TKV_SINE, 0.15f);
}

/* sc45.c - SC45 (3-06) BANDSTAND STEPS - NIGHT. Silent by design. Sunny brings
 * Nana's recipe tin up through drifting hearts. The crowd comes out; the Mayor
 * crawls out top hat first. Tunk. The keepsakes. WHO'S BRINGING WHAT? The
 * column: Nox, Giggs (+1, folded), Charlotte (her thumb), Fuzz, Bonejangles
 * (plink), Clinker: a poem (will rate yours). The looks. Fuzz stands. */
#include "act2_common.h"
#include "clergy_acting.h"
#include <stdio.h>
#define SHOTS(X) X(main, 35.0)
#include "scene_tl.h"
static const float GIVE = 6.0f, LID = 9.0f, OPEN = 12.0f, N0 = 14.0f, LOOKS = 27.6f, STAND = 31.0f;
static const Cut C[] = { { 0, 23, 1, 1.38f, 1.38f, 0, 0 }, { 4.0f, -49, 5, 2.5f, 2.5f, 0, 0 }, { GIVE, 35, -1, 2.3f, 2.3f, 0, 0 }, { LID, 0, 0, 1, 1, 0, 1 },
    { N0, 0, 0, 1, 1, 0, 2 }, { LOOKS, 2, -10, 1.65f, 1.65f, 0, 0 }, { STAND, 10, -19, 2.15f, 2.15f, 0, 0 } };
static const char *NAMES[6] = { "Nox: bone soup (2 bowls)", "Giggs: cupcakes (+1)", "Charlotte: cookies (sorry)", "Fuzz: hugs", "Bonejangles: music", "Clinker: a poem (will rate yours)" };
static void sheet(float ta) {
    tk_clear(PAL_PAINT(PAINT_NAVY, 0)); tk_rect(8, 0, 224, 160, PAL_UI_CREAM); tk_frame(8, 0, 224, 160, PAL_PAINT(PAINT_CARAMEL, 0));
    wd_cam(120, 80, 1);
    float scroll = seg(ta, N0+4.2f, N0+6.0f) * 12;
    int y0 = 8 - (int)scroll;
    tk_text(30, y0, "MIDSUMMER MINGLE", PAL_PAINT(PAINT_MAGENTA, 0), 1); tk_text(30, y0 + 10, "WHO'S BRINGING WHAT?", PAL_PAINT(PAINT_MAGENTA, 0), 1);
    for (int i = 0; i < 6; i++) {
        float at = N0 + 0.6f + i * 0.87f + (i == 5 ? 1.2f : 0); if (ta < at) continue;
        int y = y0 + 30 + i * 18;
        const char *s = NAMES[i]; char buf[40]; snprintf(buf, sizeof buf, "%s", s);
        if (i == 1 && ta >= at + 1.0f) buf[strcspn(buf, "(")] = '\0';   /* the corner folded down over the (+1) */
        tk_text(16, y, buf, PAL_PAINT(PAINT_NAVY, 1), 1); tk_line(14, y + 10, 226, y + 10, PAL_PAINT(PAINT_SKY, 1));
        if (i == 1 && ta >= at + 0.6f && ta < at + 1.2f) { wd_cam(120,80,1); float hx=lerp(250,140,fa_beat(ta,at+.60f,at+.77f,at+1.0f,at+1.20f));
            wd_plush(248,y+17,hx+4,y+3,6,INK,PAL_PAINT(PAINT_CARAMEL,1));
            wd_blob_ol(hx,y+2,7,5,-.15f,PAL_PAINT(PAINT_CARAMEL,2),INK,WB_SHADE); }   /* a plump little hand darts in: fwip */
        if (i == 1 && ta >= at + 1.0f) tk_tri(111, y - 2, 142, y - 2, 142, y + 10, PAL_PAINT(PAINT_BONE, 1));
    }
    /* Nana covers Charlotte's name until Clinker's handwriting appears. */
    float thumb = fa_beat(ta, N0 + 2.64f, N0 + 3.10f, N0 + 6.35f, N0 + 7.20f);
    if (thumb > 0) {
        float x = lerp(-12, 38, thumb);
        float y = y0 + 30 + 2 * 18 + 4;
        wd_plush(x - 47, y + 16, x - 3, y + 1, 7, INK, PAL_PAINT(PAINT_BONE, 1));
        wd_blob_ol(x, y, 8, 5, -.3f, PAL_PAINT(PAINT_BONE, 2), INK, WB_SHADE);
    }
}
static void keepsakes(float ta) {
    tk_clear(PAL_PAINT(PAINT_NAVY, 0)); tk_rect(40, 20, 160, 120, PAL_PAINT(PAINT_SKY, 1)); tk_rect(46, 26, 148, 108, PAL_PAINT(PAINT_SKY, 0));
    if (ta >= LID + 0.6f) {
        tk_circle(80, 60, 8, PAL_PAINT(PAINT_ROSE, 2)); tk_line(80, 68, 80, 90, PAL_RAMP(RAMP_GRASS, 3));        /* a dried lantern-flower */
        for (int k = 0; k < 20; k++) tk_px(110 + k, 60 + (int)(sinf(k * 0.6f) * 4), PAL_PAINT(PAINT_LEMON, 1));    /* a curl of ribbon */
        tk_tri(150, 70, 166, 70, 158, 54, PAL_GRAY_L);                                                            /* a horn-shaped cookie cutter */
        tk_rect(70, 100, 100, 14, PAL_WHITE); tk_text(74, 103, "Charlotte's turn: #9", PAL_PAINT(PAINT_NAVY, 1), 1);
    } else tk_rect(40, 20 - (int)(seg(ta, LID, LID + 0.4f) * 30), 160, 10, PAL_PAINT(PAINT_SKY, 2));
    if(ta>=OPEN){float u=seg(ta,OPEN,OPEN+1.0f);u=u*u*(3-2*u);int yy=140-(int)(u*115);
        wd_cam(120,80,1);wd_plush(10,157,64,yy+92,7,INK,PAL_PAINT(PAINT_BONE,1));
        tk_rect(60,yy,120,100,PAL_UI_CREAM);tk_frame(60,yy,120,100,PAL_PAINT(PAINT_CARAMEL,0));
        tk_text(68,yy+7,"MIDSUMMER MINGLE",PAL_PAINT(PAINT_NAVY,1),1);for(int i=0;i<6;i++)tk_line(67,yy+26+i*11,172,yy+26+i*11,PAL_PAINT(PAINT_SKY,1));
        wd_blob_ol(63,yy+91,6,4,-.4f,PAL_PAINT(PAINT_BONE,2),INK,WB_SHADE);
    }
}
static void tin45(float x,float y){
    wd_rect(x-4.5f,y-3.3f,9,5.7f,PAL_PAINT(PAINT_SKY,1),INK);
    wd_quad(x-4.5f,y-3.3f,x-2.8f,y-4.4f,x+6.2f,y-4.4f,x+4.5f,y-3.3f,PAL_PAINT(PAINT_SKY,2),INK);
    wd_line(x-3.7f,y+.9f,x+3.6f,y+.9f,.35f,PAL_PAINT(PAINT_NAVY,1));
    wd_blob_ol(x+.5f,y-3.8f,1.4f,.85f,0,PAL_WHITE,INK,0);
}
void scene_main(int f,int n){
    float t=f/30.f;(void)n;
    int k=cut_at(C,7,t,35);if(k==1){keepsakes(t);return;}if(k==2){sheet(t);return;}
    ca_stage(t);pa_bones(t,-.18f*seg(t,LOOKS+.1f,LOOKS+.7f),.08f,0);ca_tray();
    for(int i=0;i<3;i++)ca_candle(-7+i*7,-18,t,i==2,-1);
    /* The table blocks the Mayor until he has actually emerged. */
    float emerge=seg(t,3.0f,5.0f),look=seg(t,LOOKS+.8f,LOOKS+1.3f);
    Mayor m;mayor_default(&m,lerp(-50,-66,emerge),24,.87f,t*30);m.flip=1;m.flutter=0;m.fan=.18f;
    m.squash=.64f+.34f*emerge;m.body_dy=5*(1-emerge);m.hat_tilt=.17f*(1-emerge);m.expr=MX_WORRY;m.look_x=.7f*look;m.look_y=-.15f;
    m.armR=.7f+.3f*(1-emerge);m.armL=.45f;m.lean=.1f*(1-emerge);
    if(emerge>.08f)mayor_draw(&m);cake_table(-48,24,t,0);
    /* Returning adults have distinct hesitations and occupy fixed lanes. */
    if(t<GIVE||t>=LOOKS){rig_lod=0;for(int i=0;i<7;i++){
        float at=.4f+.24f*i,st=seg(t,at,at+2.2f),r=seg(t,LOOKS+.14f*i,LOOKS+.14f*i+.52f);
        Skin sk=pa_citizen(i+7);sk.s=.63f;Pose p;ca_pose(&p,92,28,-.7f,-.8f,0);
        act_walk_to(&p,t,at,at+2.2f,114+i*8,49+11*(i%5),5);p.y=28+8*(i/5);p.browL=.16f+.24f*r;p.browR=.13f+.14f*r;p.head_tilt=.05f*r;
        p.armL=.4f+.23f*(1-st);p.mshape=MO_FLAT;rig_draw(&sk,&p,NULL,t*30+i*11);
    }pa_reset();}
    float rise=seg(t,STAND,STAND+.75f),read=seg(t,LOOKS+.15f,LOOKS+.65f);
    Skin ff=sk_fuzz();Pose q;ca_pose(&q,3,-10,-.56f,-.75f,.6f*(1-rise));q.kneel=.68f*(1-rise);q.armL=.7f+.4f*rise;q.elbL=-.62f;q.pawL=PW_HOLD;
    act_focus(&q,lerp(.47f,-.53f,read),lerp(.8f,-.7f,read),.25f+.37f*(1-rise),1);q.browL=.28f+.13f*rise;q.browR=.17f;q.head_dy=.8f*(1-rise);
    rig_draw(&ff,&q,NULL,t*30);if(t>=STAND){float x=rig_hand_x[0],y=rig_hand_y[0];wd_rect(x-3,y-6,6,7,PAL_UI_CREAM,INK);rig_grip(0,0,.6f);}
    Skin fb=sk_bloom();Pose bl;ca_pose(&bl,18,-10,-.72f,-.8f,.15f);bl.kneel=.38f;bl.browL=.12f+.25f*read;bl.head_tilt=.08f*read;rig_draw(&fb,&bl,NULL,t*30);
    /* Nana waits in place. Sunny approaches, slows, then offers the tin.
     * Both partners aim at the same contact target; actual rendered palm
     * centres are sampled and the tin stays with its owner until transfer. */
    float offer=seg(t,GIVE-.85f,GIVE+.08f),release=seg(t,GIVE+.25f,GIVE+.72f);
    Skin nana=sk_nana();nana.s=.98f;Pose nn;ca_pose(&nn,24,20,.72f,.85f,.22f);nn.armR=.65f+.65f*offer;nn.elbR=-.62f;nn.pawR=PW_HOLD;nn.pawL=PW_PALM;
    act_focus(&nn,lerp(.75f,-.65f,read),lerp(.9f,-.85f,read),.36f*(1-read),1);nn.browL=.24f+.12f*read;nn.smile=.27f*(1-read);
    rig_contact(&nn,1,32,7.6f,offer*(1-release),-1);rig_contact(&nn,0,27,9,offer,1);
    rig_draw(&nana,&nn,NULL,t*30);float nx=rig_hand_x[1],ny=rig_hand_y[1];if(t>=GIVE+.22f){tin45(nx,ny-1);rig_grip(1,0,.8f);}
    Skin sunny=sk_sunny();sunny.s=.92f;Pose u;ca_pose(&u,80,20,-.75f,-.85f,.10f);
    act_walk_to(&u,t,0,GIVE-.55f,80,42,7);u.turn=-.76f;u.armL=.8f;u.elbL=-.68f;u.armR=.65f;u.elbR=-.62f;u.pawL=PW_HOLD;u.pawR=PW_HOLD;
    rig_contact(&u,0,lerp(u.x-5.2f,32,offer),lerp(9.8f,7.6f,offer),1-release,1);
    rig_contact(&u,1,lerp(u.x+1.2f,36,offer),lerp(10.6f,8.7f,offer),1-release,-1);
    act_focus(&u,-.80f,-.9f,.40f*(1-read),1);u.browL=.20f+.15f*read;u.head_tilt=.055f*offer;
    rig_draw(&sunny,&u,NULL,t*30);if(t<GIVE+.22f){tin45(rig_hand_x[0],rig_hand_y[0]-1);rig_grip(0,0,.8f);}
    Pet pet;rig_pet_rest(&pet,rig_head_x,rig_top_y+1.4f,.72f,t*30);pet.look_x=-.65f;pet.horn=1;rig_shadow=0;rig_pet_draw(&pet);pa_reset();
    Skin pk=sk_pip();Pose pp;ca_pose(&pp,65,28,-.6f,-.84f,-.1f);pp.flops_cup=1;pp.pawL=PW_HOLD;pp.armL=1.25f;pp.elbL=-.75f;pp.browL=.15f+.27f*read;pp.ears=1-.15f*read;rig_draw(&pk,&pp,NULL,t*30);
    /* Sparse falling hearts remain in the background, not over faces. */
    if(t<6)for(int i=0;i<7;i++){uint32_t h=tk_hash(i*7u);float x=-92+(h%185),y=-70+fmodf((h>>8)%54+t*7,60);tk_heart((int)wd_sx(x),(int)wd_sy(y),1,PAL_PAINT(PAINT_ROSE,2));}
}
void scene_main_audio(double t0, double dur) { (void)t0; (void)dur; }
void tk_music(void) {
    tk_note(0, 0.08, 72, TKV_NOISE, 0.08f);                         /* pff: a heart lands on the lid */
    tk_note(LID + 0.4, 0.08, 40, TKV_NOISE, 0.2f);                  /* tunk */
    static const int NM[8] = { 67, 72, 76, 74, 72, 69, 67, 0 };      /* NANA motif, 2 bars, to "Bonejangles: music" */
    for (int i = 0; i < 8; i++) if (NM[i]) tk_note(N0 + i * 0.5, 0.45, NM[i] + 12, TKV_SINE, 0.14f);
    for (int i = 0; i < 6; i++) tk_note(N0 + 0.6 + i * 0.87 + (i == 5 ? 1.2 : 0), 0.04, 88, TKV_SINE, 0.1f);
    tk_note(N0 + 0.6 + 0.87 + 0.6, 0.06, 80, TKV_NOISE, 0.12f);    /* fwip */
    tk_note(N0 + 0.6 + 4 * 0.87, 0.3, 79, TKV_SINE, 0.15f);          /* plink */
    tk_slide(LOOKS - 1, 0.3, 50, 47, TKV_NOISE, 0.08f);              /* the skull creaks a pixel */
    static const int H[8] = { 64, 64, 67, 0, 64, 64, 67, 0 }; for (int i = 0; i < 12; i++) if (H[i % 8]) tk_note(STAND - 1 + i * 0.43, 0.4, H[i % 8], TKV_TRI, 0.06f);
}

/* end.c - SC57-58 TAG "Morning" (35 s), SC59 END CREDITS (30 s), SC60 the
 * post-credits button at the sealed gate (10 s): "...needs salt." */
#include "act4_common.h"
#include "act4b_common.h"
#define SHOTS(X) X(tag, 35.0) X(credits, 30.0) X(button, 10.0)
#include "scene_tl.h"
static const float N4 = 18.0f, N5 = 21.0f, N1 = 24.0f, N2 = 28.6f, N3 = 30.4f;
static void cottage(float ta, float knock) {
    static const uint8_t c[] = { PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_UI_CREAM }; tk_vgrad(0, 0, TW, TH, c, 2);
    wd_rect(-200, 10, 400, 100, PAL_PAINT(PAINT_CARAMEL, 2), 0);
    for (int k = 0; k < 10; k++) wd_line(-200, 12 + k * 8.0f, 200, 12 + k * 8.0f, 0.4f, PAL_PAINT(PAINT_CARAMEL, 1));
    float w = knock > 0 ? sinf(knock * 30) * expf(-knock * 4) * 0.08f : 0;   /* the jelly door */
    wd_quad(-46, -40, -18, -40, -18 + w * 40, 10, -46 + w * 40, 10, PAL_PAINT(PAINT_BUBBLEGUM, 1), PAL_PAINT(PAINT_ROSE, 0));
    wd_blob(-22, -14, 1.4f, 1.4f, 0, PAL_UI_GOLD, WB_OUT);
    wd_rect(20, -40, 40, 30, PAL_PAINT(PAINT_SKY, 2), PAL_WHITE); wd_line(40, -40, 40, -10, 0.6f, PAL_WHITE); wd_rect(16, -10, 48, 3, PAL_WHITE, PAL_PAINT(PAINT_CARAMEL, 0));   /* the window sill */
    wd_rect(28, -36, 4, 26, PAL_PAINT(PAINT_SILVER, 1), 0);   /* the Wall, far off through the window */
}
void scene_tag(int f, int n) {
    float ta = f / 30.0f; (void)n;pa_reset();
    float knock = -1; for (int k = 0; k < 3; k++) if (ta >= 14.0f + k * 0.5f) knock = ta - 14.0f - k * 0.5f;
    int part2 = ta >= 13.0f;
    wd_cam(part2 ? -10 : lerp(-30, 20, seg(ta, 2, 10)), -16, part2 ? lerp(2.2f, 2.6f, seg(ta, 13, 35)) : 2.0f);
    cottage(ta, knock);
    Skin sk=sk_sunny();sk.s=.85f;Pose p;
    ca_pose(&p,part2?-10:-36,8,part2?-.62f:.8f,part2?-.85f:.9f,0);
    if(!part2)act_walk_to(&p,ta*30,90,240,-36,30,3.5f);
    p.armR=.40f;p.armL=.45f;p.elbL=-.50f;p.elbR=-.50f;
    float hear=fa_beat(ta,14,14.2f,15.3f,16.2f),look=seg(ta,27.9f,29.1f);
    if(part2){p.head_tilt=-.10f*hear+.09f*look;p.browL=.22f+.16f*hear;p.browR=.17f+.13f*look;act_focus(&p,lerp(-.62f,.45f,look),lerp(-.85f,.9f,look),-.15f*look,1);}
    p.mshape=MO_SMILE;p.blink=k_blinks(ta*30,8);act_idle(&p,ta*30,5,.20f);rig_draw(&sk,&p,NULL,ta*30);
    float px=rig_head_x,py=rig_top_y+1.1f;
    if(!part2&&ta<6){float hx=rig_hand_x[1],hy=rig_hand_y[1];wd_rect(hx-4,hy,8,7,PAL_PAINT(PAINT_CARAMEL,1),INK);wd_line(hx-1.5f,hy,hx-1.5f,hy-1.7f,.55f,INK);wd_line(hx+1.5f,hy,hx+1.5f,hy-1.7f,.55f,INK);wd_line(hx-1.5f,hy-1.7f,hx+1.5f,hy-1.7f,.55f,INK);}
    float hop=seg(ta,9,10);Pet pet;rig_pet_rest(&pet,lerp(px,32,hop),lerp(py,-10,hop)-5*sinf(hop*3.14159265f),.7f,ta*30);
    pet.look_x=ta>=N2-.4f?-.6f:1;pet.horn=seg(ta,N2-.4f,N2);pet.sq=1-.12f*fa_beat(ta,8.75f,9,9.1f,9.35f)-.10f*fa_beat(ta,9.85f,10,10.1f,10.3f);
    for(int j=0;j<2;j++)if(ta>=8.4f)wd_blob_ol(32+j*10,-12,3.6f,2.4f,0,PAL_PAINT(PAINT_BONE,2),INK,0);
    rig_shadow=0;rig_pet_draw(&pet);
    if(part2&&ta>=16){
        Skin nk=sk_nana();nk.s=.85f;Pose np;ca_pose(&np,-34,8,.55f,.85f,0);float show=seg(ta,N1-.5f,N1+.3f);
        np.armR=.48f+.65f*show;np.elbR=-.65f;np.armL=.55f+.35f*show;np.elbL=-.8f;np.pawL=np.pawR=PW_HOLD;np.blink=k_blinks(ta*30,20);np.mshape=MO_SMILE;
        float speak=0;const float cue[]={N4,N5,N1,N2,N3},len[]={1.2f,1,1.6f,.5f,1.4f};const char *line[]={"Morning, sweet pea.","Just muffin.","Somebody returned my dish.","Ah.","...He's teething."};
        for(int i=0;i<5;i++)if(ta>=cue[i]&&ta<cue[i]+len[i])speak=.4f*fabsf(sinf((ta-cue[i])*12));
        act_focus(&np,.55f+.2f*look,.65f+.3f*look,-.25f*look,1);np.browL=.18f+.2f*look;np.browR=.12f;np.head_tilt=-.08f*look;if(speak>.02f)ca_talk(&np,speak);rig_draw(&nk,&np,NULL,ta*30);
        if(ta>=N1){float hx=rig_hand_x[1],hy=rig_hand_y[1];wd_blob_ol(hx+3,hy,6,2,0,PAL_PAINT(PAINT_SILVER,2),INK,0);wd_blob(hx+3,hy-1,1.6f,1.2f,0,PAL_PAINT(PAINT_CHOCOLATE,0),0);rig_grip(1,0,.65f);}
        for(int i=0;i<5;i++)fa_caption(line[i],ta,cue[i],len[i]);
    }
    pa_reset();
    if (ta < 0.4f) tk_post_fade((int)(16 * (1 - ta / 0.4f)));
    if (knock >= 0 && knock < 0.3f) tk_text(150, 20, "bwomp", PAL_WHITE, 1);
}
void scene_tag_audio(double t0, double dur) {
    static const int H[8] = { 72, 74, 76, 79, 76, 74, 72, 0 }; for (int i = 0; i < 24; i++) if (H[i % 8]) tk_note(t0 + i * 0.5, 0.45, H[i % 8] + 12, TKV_SINE, 0.12f);
    tk_note(t0 + 0.5, 0.05, 80, TKV_NOISE, 0.15f);
    for (int k = 0; k < 3; k++) tk_slide(t0 + 14 + k * 0.5, 0.2, 48, 42, TKV_SINE, 0.25f);
    babble_line(t0 + N4, 1.2f, 64, 0.2f); babble_line(t0 + N5, 1.0f, 64, 0.2f); babble_line(t0 + N1, 1.6f, 63, 0.2f); babble_line(t0 + N2, 0.5f, 62, 0.2f); babble_line(t0 + N3, 1.4f, 60, 0.2f);
    for (int k = 0; k < 3; k++) tk_note(t0 + N3 + 2.0, 0.6, 72 + k * 4 - 1, TKV_SINE, 0.15f);   /* the ITS_FINE sting */
}
void scene_credits(int f, int n) {
    float ta = f / 30.0f; (void)n;
    tk_clear(PAL_UI_CREAM);
    if (ta < 4) { tk_caption(60, "MINGLE NIGHT", PAL_PAINT(PAINT_NAVY, 1), PAL_WHITE, 2); tk_rect(52, 58, 4, 10, PAL_PAINT(PAINT_BUBBLEGUM, 1)); return; }   /* one last curl of pink off the M */
    static const char *R[] = { "BOREagotchi TIME!", "Episode 101  \"Mingle Night\"", "", "Written by [TBD]", "Created by [TBD]", "", "MAYOR GIGGS ....... the creator", "NANA PUDDIN", "PIP", "FATHER FUZZ", "BONEJANGLES", "CLINKER", "DR. BLOOM", "STEAMY", "KEVIN", "HATTIE HAHA", "MISS LULLA", "GURGLE", "", "SUNNY ....... (silent)", "THE PET ....... beep.", "MASCOTTY ....... (still)", "", "Music: Doomtastic Times", "", "Thank you for not screaming." };
    int nr = (int)(sizeof R / sizeof R[0]); float y0 = TH - (ta - 4) * (TH + (nr-1)*14 - 72) / 24.5f;
    for (int i = 0; i < nr; i++) { int y = (int)(y0 + i * 14); if (y < -10 || y > TH) continue; int w = tk_text_w(R[i], 1); tk_text((TW - w) / 2, y, R[i], PAL_PAINT(PAINT_NAVY, 1), 1); }
}
void scene_credits_audio(double t0, double dur) {
    static const int H[16] = { 72, 76, 79, 72, 77, 81, 79, 0, 72, 76, 79, 84, 83, 79, 77, 76 };   /* the chorus hook, on the music box */
    for (int i = 0; i < 120; i++) { double t = t0 + i * 0.25; if (t > t0 + dur - 0.5) break; if (H[i % 16]) tk_note(t, 0.3, H[i % 16] + 12, TKV_SINE, 0.14f); }
}
void scene_button(int f, int n) {
    float ta = f / 30.0f; (void)n;
    static const uint8_t c[] = { PAL_PAINT(PAINT_NAVY, 0), PAL_PAINT(PAINT_NAVY, 1) }; tk_vgrad(0, 0, TW, TH, c, 2);
    float boing = ta >= 161 / 30.0f ? sinf((ta - 161 / 30.0f) * 20) * expf(-(ta - 161 / 30.0f) * 6) : 0;
    wd_cam(0, -30, 2.2f);
    wd_rect(-200, 0, 400, 60, PAL_RAMP(RAMP_GRASS, 1), 0);
    wd_rect(-60, -70, 120, 70, PAL_PAINT(PAINT_SILVER, 0), 0);
    wd_rect(-14 - boing * 2, -60, 28 + boing * 4, 60, PAL_PAINT(PAINT_CHARCOAL, 1), INK);
    for (int k = 0; k < 7; k++) { float j = 0; for (int g = 0; g < 3; g++) if (ta >= (118 + g * 15) / 30.0f && ta < (124 + g * 15) / 30.0f) j = (g + 1) * 0.6f * ((k & 1) ? 1 : -1); wd_blob_ol(-6 + (k % 2) * 12 + j, -54 + k * 7, 2, 2.4f, 0, PAL_UI_GOLD, INK, 0); }
    wd_rect(-5, -26, 10, 7, PAL_PAINT(PAINT_JET, 2), PAL_GRAY);
    float u = seg(ta, 0, 3.0f);   /* the LOST PROPERTY lantern drifts over the Wall and sinks out of sight */
    if (ta < 3.4f) { float lx = lerp(-80, -30, u), ly = lerp(-90, -66, u) + seg(ta, 2.6f, 3.4f) * 20; wd_blob_ol(lx, ly, 3, 3.6f, 0, PAL_PAINT(PAINT_BONE, 2), PAL_PAINT(PAINT_CARAMEL, 0), 0); wd_text(lx - 2.5f, ly + 5, "1", 0.6f, PAL_PAINT(PAINT_BUBBLEGUM, 1), 0); }
    if (ta >= 103 / 30.0f && ta < 110 / 30.0f) tk_text(6, TH - 10, "[wet crunch]", PAL_WHITE, 1);
    if (ta >= 110 / 30.0f && ta < 160 / 30.0f) tk_text(6, TH - 10, "[GURGLE: gurgle.]", PAL_WHITE, 1);
    if (ta >= 180 / 30.0f && ta < 222 / 30.0f) { tk_window(30, 112, 180, 36, TKW_MINT); tk_text(40, 106, "GURGLE", PAL_WHITE, 1); tk_text(44, 126, "...needs salt.", PAL_PAINT(PAINT_NAVY, 1), 1); }
}
void scene_button_audio(double t0, double dur) {
    for (int k = 0; k < 20; k++) tk_note(t0 + k * 0.5, 0.04, 100, TKV_SQ12, 0.03f);   /* crickets */
    tk_note(t0 + 103 / 30.0, 0.15, 45, TKV_NOISE, 0.3f);
    for (int g = 0; g < 3; g++) { tk_slide(t0 + (110 + g * 15) / 30.0, 0.4, 30 + g * 2, 26, TKV_SAW, 0.2f + g * 0.08f); tk_note(t0 + (118 + g * 15) / 30.0, 0.06, 80, TKV_NOISE, 0.1f + g * 0.05f); }
    tk_sfx(t0 + 161 / 30.0, SFX_BOING, 0.5f);
    tk_slide(t0 + 180 / 30.0, 0.3, 36, 30, TKV_SAW, 0.2f); tk_note(t0 + 6.4, 0.2, 34, TKV_TRI, 0.2f); tk_note(t0 + 6.7, 0.2, 31, TKV_TRI, 0.2f);
}
void tk_music(void) {}

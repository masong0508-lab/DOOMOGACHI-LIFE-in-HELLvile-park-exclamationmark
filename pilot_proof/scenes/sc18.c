/* sc18.c - SC18 (1-05) THE MIDSUMMER GIGGLE, FACE PAINTING - DUSK, 9 s.
 * Sunny stops with the wet page. Kevin thinks he knows what Sunny is looking at.
 * Only the third eye blinks: tik. "Nobody asks about the third one." The page goes
 * up higher. Button: two of his eyes look helpfully to the bandstand; the third
 * looks at the Wall, and Kevin doesn't notice. */
#include "fair_acting.h"
#include "fair_set.h"
#include "story_props.h"
#define SHOTS(X) X(a_easel, 2.5) X(b_tik, 0.6667) X(c_third, 4.8333) X(d_eyes, 1.0)
#include "scene_tl.h"
static const float T1 = 0.07f, T_TIK = 2.67f, T2 = 3.27f, T3 = 6.84f, T_PAGE = 7.1f, T_EYES = 8.0f, T_AWAY = 8.2f;
#define KX (-9.0f)
#define SX 25.0f
static void kevin_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = f / 30, shield = 1 - seg(t, 0.95f, 1.35f), invite = fa_beat(t, 1.05f, 1.4f, 2.35f, T2 - 0.05f);
    float first = fa_beat(t, T2 + 0.35f, T2 + 0.6f, T2 + 1.35f, T2 + 1.6f), third = fa_beat(t, T2 + 1.95f, T2 + 2.3f, T3 - 0.1f, T3 + 0.25f), shy = seg(t, T3 - 0.05f, T3 + 0.35f), away = seg(t, T_AWAY, T_AWAY + 0.17f);
    pose_rest(p, KX, 11); p->plant = 1; act_idle(p, f, 8, 0.20f); p->turn = 0.36f + 0.12f * invite - 0.10f * shy;
    act_focus(p, 0.50f + 0.14f * invite - 0.20f * third - 0.10f * shy, 0.72f - 0.45f * third - 0.15f * shy, 0.02f - 0.15f * invite + 0.40f * shy, 1);
    if (t >= T_EYES) { p->look_x = lerp(0.35f, -0.95f, away); p->look_y = lerp(0.05f, -0.55f, away); }
    p->head_tilt = 0.05f * shield - 0.09f * invite + 0.05f * third + 0.10f * shy * (1 - away); p->head_dy = 0.7f * shy * (1 - away) + 0.4f * shield; p->lean = -0.04f * shield + 0.05f * invite - 0.03f * shy;
    p->eyes = EY_DOT; p->browL = 0.30f * invite + 0.25f * first; p->browR = 0.25f * invite + 0.22f * shy; p->scowl = -0.35f * (third + shy * 0.7f) * (1 - away); p->blush = 0.45f * shy;
    p->blink = fa_beat(t, T_TIK - 0.02f, T_TIK, T_TIK + 0.11f, T_TIK + 0.14f);                       /* the third eye's, and only the third eye's */
    p->mouth = lip("a1_05_kevin_01", (int)((t - T1) * 30), 72) + lip("a1_05_kevin_02", (int)((t - T2) * 30), 99) + lip("a1_05_kevin_03", (int)((t - T3) * 30), 36);
    p->mshape = p->mouth > 0.05f ? MO_OPEN : MO_SMILE; p->smile = 0.30f - 0.28f * third - 0.05f * shy + 0.15f * away;
    p->pawL = PW_HOLD; p->armL = 0.7f; p->elbL = 0.5f; rig_contact(p, 0, KX + lerp(-6.4f, -0.8f, shield), 11 - lerp(9.6f, 13.6f, shield), 1, 1);        /* the palette, held like a shield */
    p->pawR = PW_HOLD; p->armR = 0.5f; p->elbR = -0.5f;                                                /* the brush: these two... and this one */
    float bx = lerp(8.6f, 6.4f, first), by = lerp(9.0f, 15.0f, first); bx = lerp(bx, 4.6f, third); by = lerp(by, 16.8f, third);
    rig_contact(p, 1, KX + bx + 1.2f * invite, 11 - by - 1.5f * invite, 1, -1);
}
static void palette(float x, float y, float a) {
    static const uint8_t col[6] = { PAL_PAINT(PAINT_CHERRY, 1), PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_LEMON, 1), PAL_PAINT(PAINT_MINT, 1), PAL_PAINT(PAINT_GRAPE, 1), PAL_WHITE };
    float c = cosf(a), s = sinf(a);
    wd_blob_ol(x, y, 6.6f, 5.0f, a, PAL_PAINT(PAINT_CARAMEL, 2), FS_INK, WB_OUT | WB_SHADE); wd_blob_ol(x + 3.6f * c - 2.2f * s, y + 3.6f * s + 2.2f * c, 1.3f, 1.1f, a, PAL_PAINT(PAINT_TEAL, 1), PAL_PAINT(PAINT_CARAMEL, 0), WB_OUT);
    for (int j = 0; j < 6; j++) { float r = 2.4f + j * 0.72f, px = 4.2f * cosf(r), py = 2.9f * sinf(r); wd_blob(x + px * c - py * s, y + px * s + py * c, 1.15f, 0.95f, a, col[j], 0); }
}
static void kevin(float t) {
    rig_eye3 = 1; float third = fa_beat(t, T2 + 1.95f, T2 + 2.3f, T3 + 1.1f, T3 + 1.3f), wall = seg(t, T_AWAY + 0.05f, T_AWAY + 0.20f);
    rig_eye3_x = lerp(lerp(0.35f, 0.05f, third), 0.98f, wall); rig_eye3_y = lerp(0.1f - 0.6f * third, 0.05f, wall);
    Skin k = sk_kevin(); k.s = 1.08f; rig_play(&k, kevin_pose, NULL, t * 30, NULL); rig_eye3 = 0;
    float sh = 1 - seg(t, 0.95f, 1.35f); palette(rig_hand_x[0] - lerp(2.2f, 0.6f, sh), rig_hand_y[0] - 0.4f, lerp(-0.25f, 0.12f, sh)); rig_grip(0, 0, 0.8f);
    float x = rig_hand_x[1], y = rig_hand_y[1], up = fa_beat(t, T2 + 0.35f, T2 + 0.6f, T3 - 0.1f, T3 + 0.25f), a = lerp(-1.0f, -2.1f, up), dx = cosf(a), dy = sinf(a);
    wd_line(x - dx * 3, y - dy * 3, x + dx * 6.4f, y + dy * 6.4f, 0.9f, FS_INK); wd_line(x - dx * 3, y - dy * 3, x + dx * 6.2f, y + dy * 6.2f, 0.55f, PAL_PAINT(PAINT_CARAMEL, 1));
    wd_blob_ol(x + dx * 7, y + dy * 7, 1.0f, 1.8f, a + 1.57f, PAL_PAINT(PAINT_ROSE, 1), FS_INK, WB_OUT | WB_SHADE); rig_grip(1, a, 0.65f);
}
static void sunny_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = f / 30, eyes = seg(t, 1.3f, 1.55f), tik = fa_beat(t, T_TIK + 0.05f, T_TIK + 0.17f, T2 + 0.3f, T2 + 0.6f), third = fa_beat(t, T2 + 2.0f, T2 + 2.3f, T3 + 0.05f, T3 + 0.25f), up = seg(t, T_PAGE, T_PAGE + 0.35f);
    pose_rest(p, SX, 14); if (t < 0.5f) act_walk_to(p, f, -18, 13, SX + 14, SX, 4); else { p->plant = 1; act_idle(p, f, 81, 0.12f); }
    p->turn = -0.48f; p->lean = -0.03f * tik; act_focus(p, -0.56f - 0.10f * third, -0.62f - 0.22f * eyes, -0.05f - 0.62f * eyes * fmaxf(tik, third) - 0.25f * eyes, 1);
    p->head_tilt = 0.10f * tik + 0.13f * third - 0.05f * up; p->head_dy = -0.6f * tik - 0.4f * up; p->ears = 1 + 0.14f * tik; p->sq *= 1 + 0.02f * up;
    p->eyes = EY_DOT; p->browL = 0.20f * tik + 0.15f * third + 0.32f * up; p->browR = 0.10f * tik + 0.30f * up; p->mshape = MO_FLAT; p->blink = fmaxf(k_pulse(f, 1.25f * 30, 4), fmaxf(k_pulse(f, (T2 + 1.7f) * 30, 4), k_pulse(f, (T_PAGE - 0.05f) * 30, 4)));
    p->armR = 0.43f; p->elbR = -0.14f; p->pawR = PW_HOLD; p->armL = 0.9f; p->pawL = PW_HOLD;
    rig_contact(p, 0, p->x - lerp(9.4f, 8.6f, up), p->y - lerp(12.0f, 17.6f, up) + 0.3f * sinf(t * 2.2f), 1, 1);
}
static void sunny(float t) {
    Skin u = sk_sunny(); u.s = 0.9f; rig_play(&u, sunny_pose, NULL, t * 30, NULL); fa_case(u.s); sp_ticket(rig_hand_x[1] + 2.4f, rig_hand_y[1] + 1.6f, 0.68f, 0.12f, 1); rig_grip(1, 0, 0.8f * u.s);
    float up = seg(t, T_PAGE, T_PAGE + 0.35f); sp_page_one(rig_hand_x[0], rig_hand_y[0], 0.86f, -0.08f - 0.34f * up + 0.04f * sinf(t * 2.3f), 0.40f + 0.08f * sinf(t * 2.9f) + 0.25f * k_pulse(t, T_PAGE + 0.1f, 0.5f) - 0.15f * up, t, 14.5f - rig_hand_y[0]); rig_grip(0, 0, 0.7f);
}
/* faces somebody has already had done: a tiger, a butterfly, a star, a clown */
static void samples(float x, float y, int n) {
    static const uint8_t fur[4] = { PAL_PAINT(PAINT_HONEY, 2), PAL_WHITE, PAL_PAINT(PAINT_SKY, 2), PAL_WHITE };
    for (int k = 0; k < n; k++) {
        float a = x + k * 13.5f; wd_line(a, y - 7, a, y - 4, 0.3f, PAL_PAINT(PAINT_CHOCOLATE, 1)); wd_blob_ol(a, y, 4.6f, 4.4f, 0, fur[k], FS_INK, WB_OUT | WB_SHADE);
        if (k == 0) for (int q = -1; q <= 1; q += 2) for (int j = 0; j < 3; j++) wd_line(a + q * 4.2f, y - 1.6f + j * 1.7f, a + q * 2.2f, y - 1.2f + j * 1.5f, 0.6f, PAL_PAINT(PAINT_TANGERINE, 0));
        if (k == 1) for (int q = -1; q <= 1; q += 2) { wd_blob(a + q * 1.9f, y - 0.9f, 1.7f, 1.5f, q * 0.5f, PAL_PAINT(PAINT_GRAPE, 1), 0); wd_blob(a + q * 1.7f, y + 1.3f, 1.2f, 1.0f, -q * 0.5f, PAL_PAINT(PAINT_ROSE, 1), 0); }
        if (k == 2) for (int j = 0; j < 5; j++) { float r = j * 1.2566f - 1.5708f; wd_tri(a + 1.4f + cosf(r) * 2.4f, y - 0.8f + sinf(r) * 2.4f, a + 1.4f + cosf(r + 1.9f), y - 0.8f + sinf(r + 1.9f), a + 1.4f + cosf(r - 1.9f), y - 0.8f + sinf(r - 1.9f), PAL_UI_GOLD); }
        if (k == 3) { wd_blob_ol(a, y + 0.6f, 1.2f, 1.1f, 0, PAL_PAINT(PAINT_CHERRY, 1), FS_INK, WB_OUT); for (int q = -1; q <= 1; q += 2) wd_blob(a + q * 2.8f, y + 1.4f, 1.0f, 0.9f, 0, PAL_PAINT(PAINT_ROSE, 2), 0); }
        for (int q = -1; q <= 1; q += 2) wd_blob(a + q * 1.6f, y - 0.8f, 0.55f, 0.75f, 0, FS_INK, 0);
    }
}
static void easel(int px) {
    float x = -47, y = -35, w = 30, h = 26;
    wd_line(x + 6, 13, x + w / 2, y - 3, 1.2f, PAL_PAINT(PAINT_CARAMEL, 0)); wd_line(x + w - 6, 13, x + w / 2, y - 3, 1.2f, PAL_PAINT(PAINT_CARAMEL, 0)); wd_line(x + 7, 2, x + w - 7, 2, 0.8f, PAL_PAINT(PAINT_CARAMEL, 0));
    wd_rect(x, y, w, h, PAL_UI_CREAM, PAL_PAINT(PAINT_CARAMEL, 0)); wd_rect(x + 1.4f, y + 1.4f, w - 2.8f, h - 2.8f, PAL_UI_CREAM, PAL_PAINT(PAINT_TANGERINE, 1));
    static const char *L[3] = { "ANY FACE", "(within", "reason)" };
    for (int k = 0; k < 3; k++) tk_text((int)wd_sx(x + w / 2) - tk_text_w(L[k], px) / 2, (int)wd_sy(y + 4) + k * 8 * px + (k ? 2 * px : 0), L[k], k ? PAL_PAINT(PAINT_NAVY, 1) : PAL_PAINT(PAINT_MAGENTA, 0), px);
}
static void set18(float t, int label) {
    fs_fair(t + 20, -8, FS_WALL); fs_stall(-4, 88, -44, PAL_PAINT(PAINT_TANGERINE, 1), label ? "FACE PAINTING" : NULL, label); samples(-34, -30, 4); samples(20, -30, 2); easel(1);
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
}
SHOT(a_easel, { wd_cam(-3, -20.5f, 2.0f); rig_lod = 1; set18(ta, 1); kevin(ta); sunny(ta); rig_lod = -1; fa_caption("Yep. Three eyes. Go on, you can look.", ta, T1, 2.43f); })
/* close: two eyes that don't blink, and one that does */
SHOT(b_tik, {
    wd_cam(KX + 1.6f, -16.5f, 7.0f); rig_lod = 2; set18(ta, 0); kevin(ta); rig_lod = -1;
    if (ta >= T_TIK && ta < T_TIK + 0.30f) tk_text_outline(150, 18, "tik", PAL_WHITE, PAL_PAINT(PAINT_NAVY, 0), 2);
})
SHOT(c_third, {
    wd_cam(7, -9.5f, 2.5f + 0.12f * seg(ta, T2 + 1.8f, T3)); rig_lod = 1; set18(ta, 0); kevin(ta); sunny(ta); rig_lod = -1;
    fa_caption("Everyone asks about the first two. Nobody asks about the third one.", ta, T2, 3.35f); fa_caption("He's very sensitive.", ta, T3, 1.16f);
})
SHOT(d_eyes, { wd_cam(KX + 1.6f, -16.0f, 6.0f); rig_lod = 2; set18(ta, 0); kevin(ta); rig_lod = -1; })
void tk_music(void) {
    hahaland_bed(0, 9, 0.07f, 0, 0);
    tk_note(0.1, 0.03, 48, TKV_NOISE, 0.05f); tk_note(0.36, 0.03, 48, TKV_NOISE, 0.05f);
    babble_line(T1, 2.4f, 58, 0.2f); tk_note(T_TIK, 0.04, 98, TKV_SINE, 0.24f); tk_note(T_TIK + 0.11, 0.03, 93, TKV_SINE, 0.08f);
    babble_line(T2, 3.3f, 56, 0.2f); babble_line(T3, 1.2f, 55, 0.18f);
    tk_slide(T_PAGE + 0.05, 0.25, 66, 74, TKV_NOISE, 0.05f);                            /* the page, higher */
    tk_note(T_AWAY, 0.04, 86, TKV_SINE, 0.07f); tk_note(T_AWAY + 0.20, 0.35, 46, TKV_TRI, 0.10f);      /* two go one way, one goes the other */
}

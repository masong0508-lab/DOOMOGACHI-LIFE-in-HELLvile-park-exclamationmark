/* sc49.c - SC49 (4-01) ACT CARD / BANDSTAND. 23:00 ________ (blank). The freeze holds.
 * Nana: "Cl..." Her eyes go to the Mayor; the Mayor looks at the sky. Sunny opens their mouth:
 * nothing comes. Then Sunny does the one thing Sunny has done all night: takes the sheet out of
 * Father Fuzz's frozen paw and holds it up for someone else to read (the pose of 1-08).
 * (docs/show/ep101/STORY_PASS.md, F4.) Only the possessed bones, the bead of flame and Sunny move. */
#include "act4b_common.h"
#define SHOTS(X) X(main, 20.0)
#include "scene_tl.h"
static const float NA = 4.4f, MAY = 7.0f, SUN = 9.6f, WALK = 13.2f, TAKE = 15.6f, UP = 16.6f;
static void card(void) {
    tk_clear(PAL_PAINT(PAINT_CARAMEL, 1)); tk_rect(40, 6, 160, 154, PAL_UI_CREAM); tk_frame(40, 6, 160, 154, PAL_PAINT(PAINT_CHOCOLATE, 1));
    static const char *L[6] = { "18:00 Welcome!", "19:00 Bake-Off!", "20:00 Bandstand!", "21:00 (we don't do that)", "22:00 weather", "23:00 ________" };
    for (int i = 0; i < 6; i++) { tk_text(56, 22 + i * 22, L[i], PAL_PAINT(PAINT_NAVY, 1), 1); if (i < 3) tk_text(44, 22 + i * 22, "v", PAL_PAINT(PAINT_CHERRY, 1), 1); }
    tk_text(180, 150, "ereh", PAL_PAINT(PAINT_BONE, 1), 1);   /* back to front, too faint to read */
}
/* Sunny: the breath that comes to nothing, the walk up the steps, the take, the sheet held high */
static void sunny49(float t, Pose *p, void *ctx) {
    (void)ctx; float ta = t / 30;
    float walk = k_ease(ta, WALK, TAKE - 0.5f);
    pose_rest(p, lerp(X_SUNNY, X_FUZZ + 15, walk), lerp(Y_GROUND, Y_STAGE + 4, walk)); p->turn = -0.8f;
    if (walk > 0 && walk < 1) act_walk(p, (ta - WALK) * 2.2f, 1);
    float in = k_antic(ta, SUN, SUN + 0.5f, 0.3f) - k_ease(ta, SUN + 1.9f, SUN + 2.6f);                  /* the breath in; then it goes */
    p->sq = 1 + 0.07f * in; p->ears = 1 + 0.15f * in - 0.75f * k_ease(ta, SUN + 1.9f, SUN + 2.8f) + 0.75f * k_ease(ta, WALK - 0.4f, WALK);
    p->mshape = MO_O; p->mouth = 0.8f * c01(in); p->look_x = -1; p->brow = 0.6f * in;
    if (ta > SUN + 2.6f && ta < WALK) { p->look_y = 0.7f; p->head_tilt = 0.1f; p->mshape = MO_FLAT; }    /* looks at the ground */
    float reach = k_antic(ta, TAKE - 0.5f, TAKE, 0.25f), up = k_antic(ta, UP, UP + 0.5f, 0.3f);
    p->armL = 0.4f + 1.1f * reach * (1 - c01(up)); p->lean = -0.14f * reach * (1 - c01(up));
    if (ta >= UP) { p->turn = lerp(-0.8f, 0, c01(up)); act_cheer(p, c01(up)); p->sq = 1 - 0.1f * k_pulse(ta, UP, 0.2f) + 0.06f * up; p->ears = 1.15f; p->eyes = EY_DOT; p->brow = 0.8f; p->look_x = -0.6f; p->mshape = MO_FLAT; p->lean = 0; }
    p->blink = (ta > SUN + 3.0f && ta < SUN + 3.12f);
}
static void cast49(float ta, int hold_sheet_by) {             /* 0 Fuzz has the sheet, 1 Sunny has it */
    Skin f = sk_fuzz(), b = sk_bloom(), n = sk_nana(), s = sk_sunny(); n.s = 0.9f; s.s = 0.82f;
    float cf[3] = { hold_sheet_by == 0, -1, TAKE * 30 }, cb[1] = { -1 }, cn[2] = { -1, ta >= NA + 0.9f ? 1.0f : 0.0f };
    Pose q; fuzz4(ta * 30, &q, cf); rig_draw(&f, &q, NULL, 0);
    float fx = rig_hand_x[1], fy = rig_hand_y[1];
    bloom4(0, &q, cb); rig_draw(&b, &q, NULL, 0);
    nana4(0, &q, cn); rig_draw(&n, &q, NULL, 0);
    if (ta >= NA && ta < NA + 1.3f) { bubble_side = 1; bubble("Cl...", 5, (int)wd_sx(rig_mouth_x), (int)wd_sy(rig_mouth_y)); bubble_side = 0; }
    mayor4(ta, ta >= MAY - 0.4f ? k_ease(ta, MAY - 0.4f, MAY + 0.2f) : 0, -1);
    if (!hold_sheet_by) sheet4(fx - 3, fy - 2, fx + 4, fy - 3, -9, 0);
    rig_play(&s, sunny49, NULL, ta * 30, NULL);
    if (hold_sheet_by) { float pull = k_spring(ta * 30, TAKE * 30, 2.5f, 0.8f, 0.2f);
        if (ta < UP) sheet4(rig_hand_x[0] - 4 + pull, rig_hand_y[0] - 2, rig_hand_x[0] + 3 + pull, rig_hand_y[0] - 3, -9, 0);
        else sheet4(rig_hand_x[0] + 1, rig_hand_y[0] - 1, rig_hand_x[1] - 1, rig_hand_y[1] - 1, -11, 1); }
    float pl = ta >= SUN + 2.2f && ta < WALK ? 1 : 0, pk = ta >= UP + 0.6f ? 1 : 0;                       /* the pet looks into Sunny's face; later, toward Pip */
    rig_pet(rig_head_x + pl * 2.6f, rig_top_y + 1.5f + pl * 3, 0.8f, ta * 30, pk ? 1 : pl ? -1 : 0, 1, 0, 0.4f);
}
void scene_main(int f, int n) {
    float ta = f / 30.0f; (void)n; rig_shadow = 0;
    if (ta < 3.0f) { card(); return; }
    bead4 = 0;
    if (ta < MAY - 0.5f) { float u = k_ease(ta, 3.0f, MAY); wd_cam(lerp(30, 40, u), lerp(-10, -6, u), lerp(1.32f, 1.6f, u)); }           /* the frozen town; push to Nana */
    else if (ta < SUN - 0.4f) { float u = k_ease(ta, MAY - 0.5f, SUN); wd_cam(X_MAYOR - 2, lerp(-8, -14, u), lerp(3.4f, 3.7f, u)); }     /* the Mayor: the sky */
    else if (ta < WALK - 0.3f) { float u = k_ease(ta, SUN - 0.4f, WALK); wd_cam(X_SUNNY - 1, lerp(2, 0, u), lerp(3.8f, 4.2f, u)); }      /* Sunny: nothing comes */
    else { float u = k_ease(ta, WALK - 0.3f, UP + 0.4f), v = k_ease(ta, UP + 0.5f, 20.0f); wd_cam(lerp(40, 4, u), lerp(2, -16, u) - 3 * v, lerp(2.0f, 2.9f, u) + 0.4f * v); }   /* with Sunny, up the steps */
    stage4(ta, 1);
    cast49(ta, ta >= TAKE);
    if (ta >= MAY && ta < SUN - 0.4f) { float a = (ta - MAY) * 30; wd_blob_ol(X_MAYOR - 8 + 2 * sinf(a * 0.1f), -24 + a * 0.22f, 1.6f, 0.6f, 0.4f * sinf(a * 0.1f), PAL_WHITE, PAL_GRAY, WB_OUT); }   /* one feather comes down */
    if (ta >= 19.0f) tk_text(6, 6, "(sniff)", PAL_WHITE, 1);
}
void scene_main_audio(double t0, double dur) { (void)t0; (void)dur; }
void tk_music(void) {
    tk_note(0, 0.4, 83, TKV_SINE, 0.25f); tk_note(NA, 0.2, 60, TKV_TRI, 0.12f);
    for (int i = 0; i < 4; i++) tk_note(WALK + 0.2 + i * 0.45, 0.05, 50, TKV_NOISE, 0.05f);     /* four soft steps on the boards */
    tk_sfx(TAKE, SFX_WHOOSH, 0.12f); tk_note(UP + 0.3, 1.6, 72, TKV_SINE, 0.07f);                 /* paper; one held note under the sheet */
    tk_note(19.0, 0.2, 70, TKV_NOISE, 0.08f);
}

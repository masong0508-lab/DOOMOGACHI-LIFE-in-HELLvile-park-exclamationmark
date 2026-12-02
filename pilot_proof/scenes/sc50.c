/* sc50.c - SC50 (4-02). A sniff. Pip, the only one still breathing: "My eyes are just doing a rain."
 * Up on the boards Sunny is holding the sheet as high as it will go. "...It's just a NAME." Pip marches
 * up the steps, Mr. Flops dragged by one ear. MUTE ALL. "CLINKER! The name is CLINKER! It says so RIGHT
 * HERE!" - and RIGHT HERE is the sheet in Sunny's paws. The purple drains; the bead swells gold; the town
 * thaws in a ripple. (docs/show/ep101/STORY_PASS.md, F4: the newcomer holds it up, the child reads it out.) */
#include "act4b_common.h"
#define SHOTS(X) X(main, 30.0)
#include "scene_tl.h"
static const float P1 = 2.6f, LOOK = 5.0f, P2 = 7.0f, CLIMB = 9.0f, MUTE = 12.6f, P3 = 12.8f, DRAIN = 17.6f, BEAD = 19.6f, THAW = 21.0f, TURN = 24.0f;
static const float PX0 = 56, PX1 = X_FUZZ + 2, PY1 = Y_STAGE + 8;
/* Pip: the cry, the decision, the march, the three jabs at the sheet, and Mr. Flops held properly at the end */
static void pip50(float t, Pose *p, void *ctx) {
    (void)ctx; float ta = t / 30, climb = c01((ta - CLIMB) / (MUTE - 0.5f - CLIMB));
    pose_rest(p, lerp(PX0, PX1, climb), lerp(Y_GROUND, PY1, climb)); p->turn = -0.7f;
    p->armL = 1.3f; p->elbL = -1.5f; p->armR = 1.2f; p->elbR = -1.6f;                                    /* Mr. Flops in a two-armed headlock */
    float sob = ta < P2 ? 0.05f * fabsf(sinf(ta * 7.5f)) : 0, wipe = k_pulse(ta, 4.0f, 0.9f);
    p->sq = 1 - sob; p->head_dy = 1.2f * sob * 20; p->ears = 0.45f + 0.1f * sinf(ta * 7.5f); p->eyes = EY_CLOSED; p->mshape = MO_WOBBLE; p->blush = 1;
    if (wipe > 0) { p->armR = 1.2f + 1.3f * wipe; p->elbR = -1.6f; p->head_tilt = 0.15f * wipe; }      /* a paw across the nose */
    if (ta >= LOOK) { float up = k_antic(ta, LOOK, LOOK + 0.4f, 0.2f); p->eyes = EY_DOT; p->look_x = -1; p->look_y = -0.8f * up; p->head_tilt = 0.14f * up; p->ears = 0.45f + 0.5f * up; p->mshape = MO_O; p->mouth = 0.3f; }
    if (ta >= P2 - 0.3f) { float set = k_antic(ta, P2 - 0.3f, P2 + 0.2f, 0.3f); p->brow = -0.8f * set; p->ears = 1.0f; p->sq = 1 + 0.06f * set; p->mshape = MO_OPEN; p->mouth = ta < P2 + 1.3f ? 0.5f + 0.4f * fabsf(sinf(ta * 11)) : 0.1f; p->look_y = -0.5f; }
    if (climb > 0 && climb < 1) { act_walk(p, (ta - CLIMB) * 3.2f, 1.6f); p->lift += 1.6f * fabsf(sinf((ta - CLIMB) * 3.2f * 2 * PI)); p->lean = -0.12f; p->armL = 0.5f; p->elbL = 0; p->mshape = MO_FLAT; p->mouth = 0; }   /* a march: one paw drags Mr. Flops */
    if (ta >= MUTE - 0.5f) {
        p->turn = -0.4f; p->look_y = -0.7f; p->armL = 0.9f; p->elbL = -1.0f; p->brow = -0.5f;
        float j1 = k_antic(ta, P3, P3 + 0.25f, 0.5f) - k_ease(ta, P3 + 0.5f, P3 + 0.7f), j2 = k_antic(ta, P3 + 0.9f, P3 + 1.15f, 0.5f) - k_ease(ta, P3 + 1.5f, P3 + 1.7f), j3 = k_antic(ta, P3 + 1.9f, P3 + 2.15f, 0.6f);
        float j = j1 + j2 + j3 * (1 - k_ease(ta, DRAIN, DRAIN + 0.6f));
        p->armR = 0.6f + 2.1f * j; p->elbR = 0.2f; p->lean = -0.14f * j; p->sq = 1 + 0.08f * j; p->lift = 2.2f * c01(j) * (ta < DRAIN);
        p->eyes = ta < DRAIN ? EY_ANGRY : EY_DOT; p->mshape = MO_OPEN; p->mouth = ta >= P3 && ta < P3 + 2.9f ? 0.6f + 0.4f * fabsf(sinf(ta * 12)) : 0.15f; p->ears = 1.1f;
    }
    if (ta >= TURN) { float h = k_back(ta, TURN, TURN + 0.5f, 1.6f); p->armL = lerp(0.9f, 1.3f, h); p->elbL = lerp(-1.0f, -1.5f, h); p->armR = lerp(0.6f, 1.2f, h); p->elbR = lerp(0.2f, -1.6f, h); p->eyes = EY_CLOSED; p->mshape = MO_SMILE; p->brow = 0; p->head_tilt = 0.18f * h; p->turn = 0; }
}
/* Sunny: the sheet up, then down to Pip's height (a knee), a hard nod on every "CLINKER", then up on the thaw */
static void sunny50(float t, Pose *p, void *ctx) {
    (void)ctx; float ta = t / 30; pose_rest(p, X_FUZZ + 15, Y_STAGE + 4);
    float down = k_ease(ta, MUTE - 1.0f, MUTE - 0.3f), up = k_back(ta, THAW, THAW + 0.5f, 1.4f);
    act_cheer(p, 1 - 0.55f * down * (1 - up)); p->kneel = down * (1 - up); p->turn = 0.5f * down * (1 - up);
    p->ears = 1.15f; p->brow = 0.6f; p->mshape = MO_FLAT; p->look_x = 0.7f * down; p->look_y = 0.5f * down;
    p->sq = 1 + 0.015f * sinf(ta * 2.2f);                                                                 /* the arms are getting tired */
    float nod = k_pulse(ta, P3 + 0.1f, 0.35f) + k_pulse(ta, P3 + 1.0f, 0.35f) + k_pulse(ta, P3 + 2.0f, 0.4f);
    p->head_dy = 2.2f * nod; p->head_tilt = 0.1f * nod;
    if (ta >= THAW) { p->eyes = EY_HAPPY; p->mshape = MO_OPEN; p->mouth = 0.5f * c01(up); p->kneel = 0; }
}
static void cast50(float ta) {
    Skin f = sk_fuzz(), b = sk_bloom(), n = sk_nana(), s = sk_sunny(), q = sk_pip(); n.s = 0.9f; s.s = 0.82f; q.s = 0.62f;
    float th = ta >= THAW ? THAW : -1;
    float cf[3] = { 0, th >= 0 ? th + 0.5f : -1, 0 }, cb[1] = { th >= 0 ? th + 0.3f : -1 }, cn[2] = { th >= 0 ? th + 0.9f : -1, 1 };
    Pose pz;
    if (th >= 0) rig_play(&f, fuzz4, cf, ta * 30, NULL); else { fuzz4(0, &pz, cf); rig_draw(&f, &pz, NULL, 0); }
    if (th >= 0) rig_play(&b, bloom4, cb, ta * 30, NULL); else { bloom4(0, &pz, cb); rig_draw(&b, &pz, NULL, 0); }
    if (th >= 0) rig_play(&n, nana4, cn, ta * 30, NULL); else { nana4(0, &pz, cn); rig_draw(&n, &pz, NULL, 0); }
    mayor4(ta, 1, th >= 0 ? th + 1.2f : -1);
    rig_play(&s, sunny50, NULL, ta * 30, NULL);
    float shx0 = rig_hand_x[0] + 1, shy0 = rig_hand_y[0] - 1, shx1 = rig_hand_x[1] - 1, shy1 = rig_hand_y[1] - 1;
    rig_pet(rig_head_x, rig_top_y + 1.5f, 0.8f, ta * 30, ta < MUTE ? 1 : 0.6f, 1 - 0.1f * k_pulse(ta, P3 + 2.0f, 0.3f), ta >= THAW ? 1 : 0, 0.4f);
    sheet4(shx0, shy0, shx1, shy1, -11, 1);
    rig_play(&q, pip50, NULL, ta * 30, NULL);
    float mx = rig_mouth_x, my = rig_mouth_y;
    if (ta < P2) for (int k = 0; k < 2; k++) { float a = fmodf(ta * 5 + k * 2.5f, 5); wd_blob_ol(rig_head_x - 2.5f + k * 5, rig_head_y + 1 + a, 0.5f, 0.8f, 0, PAL_PAINT(PAINT_SKY, 2), PAL_PAINT(PAINT_SKY, 1), WB_OUT); }   /* tears */
    say_at_world("My eyes are just doing a rain.", ta, P1, 1.8f, mx, my, 1);
    say_at_world("...It's just a NAME.", ta, P2, 1.2f, mx, my, 1);
    say_at_world("CLINKER! The name is CLINKER! It says so RIGHT HERE!", ta, P3, 2.8f, mx, my, 2);
}
void scene_main(int f, int n) {
    float ta = f / 30.0f; (void)n; rig_shadow = 0;
    float poss = 1 - k_ease(ta, DRAIN, DRAIN + 0.9f);
    bead4 = k_ease(ta, BEAD, BEAD + 1.0f);
    if (ta < LOOK) { float u = k_ease(ta, 0, LOOK); wd_cam(PX0 + 2, lerp(8, 6, u), lerp(4.2f, 4.7f, u)); }                               /* Pip, close */
    else if (ta < P2 - 0.3f) { float u = k_ease(ta, LOOK, P2); wd_cam(lerp(26, 20, u), lerp(-6, -10, u), lerp(1.7f, 2.0f, u)); }        /* what Pip sees: the sheet, held up */
    else if (ta < CLIMB) { wd_cam(PX0 + 2, 6, 4.9f); }                                                                                   /* the decision */
    else if (ta < MUTE - 0.2f) { float c = c01((ta - CLIMB) / (MUTE - 0.5f - CLIMB)); wd_cam(lerp(PX0, PX1 + 8, c), lerp(8, -8, c), 2.5f); }   /* the march, tracked */
    else if (ta < DRAIN) { float u = k_ease(ta, MUTE - 0.2f, DRAIN); float sh = ta >= P3 && ta < P3 + 2.8f ? 0.5f * sinf(ta * 40) : 0; wd_cam(X_FUZZ + 9 + sh, lerp(-10, -11, u), lerp(3.4f, 3.9f, u)); }   /* the name */
    else if (ta < BEAD) { float u = k_ease(ta, DRAIN, BEAD); wd_cam(X_BONES + 4, -30, lerp(2.6f, 3.0f, u)); }                            /* the purple goes */
    else if (ta < THAW) { wd_cam(4, -19, 6.0f); }                                                                                        /* the bead of flame */
    else { float u = k_ease(ta, THAW, 30.0f); wd_cam(lerp(26, 22, u), lerp(-8, -10, u), lerp(1.45f, 1.7f, u)); }                         /* the thaw, wide */
    stage4(ta, poss);
    if (ta >= BEAD && ta < THAW) return;                                                                  /* the flame alone: the bead swells and turns gold */
    cast50(ta);
    if (ta < 0.8f) tk_text(6, 6, "(sniff)", PAL_WHITE, 1);
    if (ta >= DRAIN && ta < DRAIN + 1.2f) for (uint32_t i = 0; i < 10; i++) { float a = (ta - DRAIN) * 30 - i; if (a > 0) wd_blob_ol(X_BONES + (tk_hash(i) % 16) - 8.0f, -30 - a * 0.9f, 1.6f - a * 0.04f, 1.6f - a * 0.04f, 0, PAL_PAINT(PAINT_GRAPE, 2), PAL_PAINT(PAINT_GRAPE, 1), WB_OUT); }   /* it leaves as breath */
}
void scene_main_audio(double t0, double dur) { (void)t0; (void)dur; }
void tk_music(void) {
    tk_note(0.1, 0.2, 70, TKV_NOISE, 0.08f);
    tk_slide(1.0, MUTE - 1.0, 33, 35, TKV_SAW, 0.05f);
    babble_line(P1, 1.8f, 80, 0.18f); babble_line(P2, 1.2f, 82, 0.2f); babble_line(P3, 2.8f, 84, 0.28f);
    for (int i = 0; i < 8; i++) tk_note(CLIMB + 0.1 + i * 0.3125, 0.05, 52 + (i & 1) * 2, TKV_NOISE, 0.06f);     /* eight small steps */
    static const int T[6] = { 72, 76, 79, 77, 76, 72 }; for (int i = 0; i < 6; i++) tk_note(17.0 + i * 0.5, 0.45, T[i], TKV_SINE, 0.12f);   /* TRUE NAME */
    for (int k = 0; k < 3; k++) tk_note(20.6, 4.0, 60 + k * 4 - (k == 2), TKV_TRI, 0.05f);   /* the choir, soft */
}

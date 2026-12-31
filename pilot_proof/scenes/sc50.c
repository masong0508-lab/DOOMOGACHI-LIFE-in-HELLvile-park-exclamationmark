/* sc50.c - SC50 (4-02) EXT. BANDSTAND - CONTINUOUS. One small clock is still running among a hundred stopped ones.
 * Pip looks from face to face, reads what anybody could read, and says it. The light leaves the ribs, the bead turns
 * gold, the grown-ups start again; and Mr. Flops, who was towed up the steps by one ear, is held properly.
 * Pip stays on the far side of Sunny and Fuzz: nothing of the breath ever comes near them. The voice is alone in the mix
 * from T_MUTE to the motif. Every shot is a pure function of its frame. */
#include "tk.h"
#include "wd.h"
#include "sets.h"
#include "mayor.h"
#include "cast.h"
#include "show.h"
#include "story_props.h"
#include "freeze_set.h"
#include "chalk.h"
#include <math.h>
#include <string.h>
#define SHOTS(X) X(a_pip, 1.6) X(b_nana, 0.8667) X(c_mayor, 0.8667) X(d_fuzz, 0.7667) X(e_sheet, 0.9) X(f_rain, 3.0) X(g_name, 1.5) X(h_march, 1.5) X(i_shout, 1.1) \
    X(j_wide, 1.1) X(k_jab, 1.3667) X(l_hold, 0.5333) X(m_drain, 1.3) X(n_flame, 1.1) X(o_thaw, 2.1) X(p_adults, 2.3) X(q_fuzz, 3.1) X(r_lower, 1.5) X(s_flops, 3.5)
#include "scene_tl.h"
#undef SHOT
#define SHOT(name, ...) \
    void scene_##name(int f, int n) { float ta = (float)tk_scene_start(#name) + f / 30.0f; (void)n; G0 = ta - f / 30.0f; __VA_ARGS__ } \
    void scene_##name##_audio(double t0, double dur) { (void)t0; (void)dur; }
static float G0;
static float tm50(float f) { float t = f / 30; return t > G0 ? t : G0; }
#define bump fz_bump
static const float T_RAIN = 5.0f, T_NAME = 8.0f, T_GO = 9.5f, T_DOWN = 10.42f, T_MUTE = 11.0f, T_CALL = 11.2f, T_IS = 12.14f, T_SAYS = 13.22f, T_DRAIN = 15.3f, T_GOLD = 16.55f, T_THAW = 17.72f, T_BLOOM = 19.75f, T_NANA = 19.98f, T_MAYOR = 20.33f, T_FUZZ = 22.02f, T_TURN = 23.45f, T_LAP = 25.0f, T_PICK = 26.55f, T_HUG = 27.35f;
static const float JAB[3] = { 13.64f, 13.94f, 14.25f };
enum { X_BY = 15, X_UP = 31 };
static float ASIDE;                                                /* from down there Sunny stands further to the side */
static int NOPIP;                                                  /* we stand where Pip stands */

/* ------------------------------------------------ what Pip says: when, which shape, how loud */
typedef struct { float at, len; int shape; float open; } Syl;
static const Syl SYL[] = {
    { 5.08f, 0.17f, SAY_SMALL, 0.5f }, { 5.32f, 0.22f, SAY_WIDE, 0.55f }, { 5.62f, 0.14f, SAY_SMALL, 0.4f }, { 5.84f, 0.2f, SAY_SMALL, 0.5f }, { 6.36f, 0.16f, SAY_ROUND, 0.45f }, { 6.56f, 0.15f, SAY_SMALL, 0.4f }, { 6.77f, 0.12f, SAY_SMALL, 0.35f }, { 6.95f, 0.50f, SAY_WIDE, 0.5f },
    { 8.18f, 0.18f, SAY_SMALL, 0.5f }, { 8.42f, 0.2f, SAY_SMALL, 0.55f }, { 8.68f, 0.13f, SAY_SMALL, 0.45f }, { 8.86f, 0.55f, SAY_WIDE, 0.95f },
    { 11.2f, 0.30f, SAY_WIDE, 1.0f }, { 11.53f, 0.48f, SAY_WIDE, 0.95f }, { 12.14f, 0.13f, SAY_SMALL, 0.6f }, { 12.30f, 0.17f, SAY_WIDE, 0.75f }, { 12.50f, 0.12f, SAY_SMALL, 0.6f }, { 12.65f, 0.24f, SAY_WIDE, 1.0f }, { 12.92f, 0.24f, SAY_WIDE, 0.95f },
    { 13.22f, 0.13f, SAY_SMALL, 0.6f }, { 13.40f, 0.18f, SAY_WIDE, 0.7f }, { 13.62f, 0.24f, SAY_ROUND, 0.9f }, { 13.92f, 0.26f, SAY_WIDE, 1.0f }, { 14.24f, 0.28f, SAY_WIDE, 1.0f } };
static float loud(float t) { for (unsigned i = 0; i < sizeof SYL / sizeof *SYL; i++) if (t >= SYL[i].at && t < SYL[i].at + SYL[i].len) return SYL[i].open * seg(t, SYL[i].at - 0.03f, SYL[i].at + 0.05f) * (1 - 0.6f * seg(t, SYL[i].at + SYL[i].len - 0.07f, SYL[i].at + SYL[i].len)); return 0; }
static void mouth50(Pose *p, float t) { for (unsigned i = 0; i < sizeof SYL / sizeof *SYL; i++) if (t >= SYL[i].at && t < SYL[i].at + SYL[i].len) { act_say(p, SYL[i].shape, loud(t)); return; } }
static void words(float t) { fa_caption("My eyes are just doing a rain.", t, T_RAIN, 2.6f); fa_caption("...It's just a NAME!", t, T_NAME, 1.5f); fa_caption("CLINKER!", t, T_CALL, 0.94f); fa_caption("The name is CLINKER!", t, T_IS, 1.08f); fa_caption("It says so RIGHT HERE!", t, T_SAYS, 1.45f); }

/* ------------------------------------------------ the page: high up, then down where a child can read it, then in the lap */
static float jab(float t) { float j = 0; for (int k = 0; k < 3; k++) j = fmaxf(j, t < JAB[k] ? k_ease(t, JAB[k] - 0.10f, JAB[k]) * (k == 0 || t > JAB[k - 1] + 0.08f) : 1 - k_ease(t, JAB[k] + 0.07f, JAB[k] + 0.19f)); return t > JAB[2] ? 1 : j; }
static float jump(float t) { float j = 0; for (int k = 0; k < 3; k++) j += k_spring(t * 30, JAB[k] * 30, 1, 0.75f, 0.30f); return t < JAB[0] ? 0 : j; }
static float down50(float t) { return k_back(t, T_DOWN, T_DOWN + 0.40f, 1.1f); }
static float lap(float t) { return k_ease(t, T_LAP + 0.15f, T_LAP + 0.75f); }
static void page_at(float t, float *x, float *y, float *s, float *a) { float d = down50(t), l = lap(t), sw = 1 - d; *x = X_BY + ASIDE + 0.35f * sinf(t * 5) * sw + 6.7f * d - 2.8f * l; *y = -40.5f + 26.4f * d + 1.5f * l; *s = 1.2f - 0.15f * d - 0.14f * l; *a = 0.03f * sinf(t * 5) * sw + 0.05f * d - 0.13f * l + 0.05f * jump(t); }
/* where the paws hold it: at the lower corners while it is up, by its edges when it is down */
static void hold_at(float t, int q, float *hx, float *hy) { float px, py, s, a, d = down50(t), l = lap(t); page_at(t, &px, &py, &s, &a); float u = (q ? 1 : -1) * 4.2f * s, v = lerp(0.4f, q ? -1.2f : -2.6f + 1.2f * l, d); *hx = px + u * cosf(a) - v * sinf(a); *hy = py + u * sinf(a) + v * cosf(a); }
static void sunny_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm50(f), d = down50(t), px, py, s, a; page_at(t, &px, &py, &s, &a); ca_pose(p, X_BY + ASIDE + 2.6f * d, Y_STAGE, 0, 0, 0); p->plant = 1; p->turn = 0.12f * d; p->kneel = 0.95f * d; p->lean = 0.05f * d; p->sq = 1.05f - 0.05f * d; p->ears = 0.55f + 0.40f * d; p->mshape = MO_FLAT; p->browL = p->browR = 0.42f - 0.10f * d; p->pawL = p->pawR = d < 0.5f ? PW_FIST : PW_HOLD; p->shrugL = p->shrugR = 1 - d; p->armL = p->armR = 0.9f - 0.3f * d;
    act_focus(p, lerp(0.22f, 0.45f, d), 0.85f, lerp(0.35f, 0.30f, d), 1); if (d < 0.05f) p->head_dy = 0.6f;
    float jy = jump(t); p->sq -= 0.02f * jy; p->ears += 0.10f * jy;
    if (t > T_MUTE && t < 15.1f) { float b = seg(t, T_CALL, T_CALL + 0.10f) * (1 - 0.6f * seg(t, 11.9f, 12.2f)); p->ears -= 0.16f * b; p->browL = p->browR = 0.32f + 0.22f * b; }
    if (t >= T_FUZZ) { float g = k_ease(t, T_FUZZ + 0.35f, T_FUZZ + 0.6f) * (1 - k_ease(t, T_TURN + 0.55f, T_TURN + 0.8f)); act_focus(p, lerp(0.45f, -0.55f, g), lerp(0.85f, -0.85f, g), lerp(0.30f, 0.15f, g), 1); p->browL = p->browR = 0.30f; p->smile = 0.35f * seg(t, T_TURN + 0.9f, T_TURN + 1.3f); }
    if (t >= T_LAP) { act_focus(p, 0.45f, 0.85f, 0.42f, 1); p->smile = 0.35f + 0.25f * seg(t, T_HUG, T_HUG + 0.5f); p->browL = p->browR = 0.30f - 0.12f * seg(t, T_HUG, T_HUG + 0.6f); }
    float hx, hy; hold_at(t, 0, &hx, &hy); rig_contact(p, 0, d < 0.5f ? p->x - 11.8f : hx, d < 0.5f ? p->y - 18 : hy, 1, 1); hold_at(t, 1, &hx, &hy); rig_contact(p, 1, d < 0.5f ? p->x + 11.8f : hx, d < 0.5f ? p->y - 18 : hy, 1, -1);
    act_idle(p, f, 12, 0.22f); p->blink = bump(t, 10.38f, 0.12f) + bump(t, 14.86f, 0.12f) + bump(t, T_FUZZ + 0.38f, 0.12f) + bump(t, T_TURN + 0.58f, 0.12f) + bump(t, 26.1f, 0.13f) + bump(t, 28.6f, 0.15f);
}
static uint8_t GOLD;                                              /* the flame is gold again: everybody near it has a warm edge */
static Skin lit(Skin k, int side) { if (GOLD) { k.rim = PAL_PAINT(PAINT_HONEY, 2); k.rim_side = side; } return k; }
static void draw_sunny(float t) {
    Skin k = lit(sk_sunny(), -1); k.s = 0.92f; rig_play(&k, sunny_pose, NULL, t * 30, NULL); float hx = rig_head_x, ty = rig_top_y, px, py, s, a, wx[2] = { rig_hand_x[0], rig_hand_x[1] }, wy[2] = { rig_hand_y[0], rig_hand_y[1] }; const uint8_t fur = PAL_PAINT(PAINT_BONE, 2), cloth = PAL_PAINT(PAINT_SKY, 1); page_at(t, &px, &py, &s, &a);
    fz_sheet(px, py, s, a, 0.12f + 0.05f * sinf(t * 3) + 0.5f * jump(t), 0);
    for (int q = 0; q < 2; q++) { float ax, ay; hold_at(t, q, &ax, &ay); float dx = ax - wx[q], dy = ay - wy[q]; if (dx * dx + dy * dy > 3.2f) { wd_line(wx[q], wy[q], ax, ay, 3.7f, INK); wd_blob_ol(wx[q], wy[q], 1.9f, 1.9f, 0, cloth, INK, WB_OUT); wd_line(wx[q], wy[q], ax, ay, 2.9f, cloth); wd_blob(wx[q], wy[q], 1.8f, 1.8f, 0, cloth, 0); } else { ax = wx[q]; ay = wy[q]; } wd_blob_ol(ax, ay, 2.1f, 2.0f, 0, fur, INK, WB_OUT | WB_SHADE); }
    Pet q; rig_pet_rest(&q, hx, ty + 1.35f, 0.66f, t * 30); q.horn = 1; float sh = bump(t, T_CALL, 0.35f) + 0.6f * bump(t, 12.64f, 0.3f); q.look_x = 0.9f; q.look_y = 0.6f; q.lean = 0.14f - 0.20f * sh; q.sq = 1 - 0.12f * sh; if (t >= T_FUZZ) q.look_x = lerp(0.9f, -0.8f, k_ease(t, T_FUZZ + 0.25f, T_FUZZ + 0.45f) * (1 - k_ease(t, T_TURN + 0.5f, T_TURN + 0.7f))); if (t > T_HUG + 0.5f) q.mood = 1; rig_shadow = 0; rig_pet_draw(&q); pa_reset();
}

/* ------------------------------------------------ Mr. Flops: in a headlock, by one ear, and at last by the middle */
static void on_ear(float x, float y, float a, float sway) { const float s = 0.62f, c = cosf(a) * s, d = sinf(a) * s, u = -1.9f + 0.9f * sway, v = -10.7f; sp_flops(x - (u * c - v * d), y - (u * d + v * c), s, a, 1, sway, -1, 0); }
static float climb(float t) { return seg(t, T_GO + 0.06f, T_MUTE - 0.10f); }
static float step_y(float x) { return x > 47 ? lerp(0.2f, Y_GROUND, (x - 47) / 11) : x > 45.5f ? lerp(-3.2f, 0.2f, seg(x, 45.5f, 47)) : x > 37 ? -3.2f : x > 35.5f ? lerp(-6.6f, -3.2f, seg(x, 35.5f, 37)) : -6.6f; }
static void pip_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm50(f), m = loud(t);
    if (t < T_GO) {                                               /* a fierce two-armed headlock, one paw over his eyes, so that he doesn't have to see */
        ca_pose(p, X_PIP, Y_GROUND, 0, 0, 0); p->plant = 1; p->pawL = p->pawR = PW_HOLD; act_cry(p, 0.85f); p->ears = 0.86f; float sob = bump(t, 0.10f, 0.22f) + 0.7f * bump(t, 0.42f, 0.2f) + 0.6f * bump(t, 6.10f, 0.22f) + 0.5f * bump(t, 7.62f, 0.25f); p->sq = 1 - 0.05f * sob; p->head_dy = 0.7f * sob; p->shrugL = p->shrugR = 0.5f * sob;
        if (t < 5) { float up = k_ease(t, 1.02f, 1.22f); act_focus(p, lerp(-0.10f, 0.50f, up), lerp(-0.35f, 0.85f, up), lerp(0.45f, -0.70f, up), 1); p->turn = 0.18f * up; p->head_pitch = -0.30f * up; }
        else if (t < T_NAME) { float chin = seg(t, 5.0f, 5.25f) * (1 - 0.7f * seg(t, 6.2f, 6.9f)), a = k_ease(t, 7.64f, 7.74f), b = k_ease(t, 7.84f, 7.95f); act_focus(p, lerp(lerp(-0.12f, 0.45f, a), -0.5f, b), lerp(lerp(-0.2f, 0.8f, a), -0.9f, b), lerp(-0.10f, -0.65f, a), 1); p->head_pitch = -0.22f * chin - 0.2f * a; p->browL = p->browR = 0.55f - 0.25f * chin; p->sq += 0.03f * chin; }
        else { float k = seg(t, 8.80f, 8.92f), w = k_ease(t, 8.05f, 8.17f); act_focus(p, lerp(-0.5f, 0.50f, w), lerp(-0.9f, 0.85f, w), -0.70f, 1); p->turn = 0.22f * w; p->head_pitch = -0.30f - 0.10f * k; p->ears = 0.95f + 0.25f * k - 0.10f * bump(t, 8.86f, 0.5f); p->sq = 1 - 0.05f * bump(t, 8.74f, 0.14f) + 0.05f * k * (1 - seg(t, 9.3f, 9.5f)); p->browL = p->browR = 0.55f; p->lift = 0.7f * bump(t, 8.84f, 0.28f); }
        rig_contact(p, 0, p->x - 3.3f, p->y - 7.0f, 1, 1); rig_contact(p, 1, p->x + 0.6f, p->y - 4.6f, 1, -1); mouth50(p, t); act_idle(p, f, 21, 0.2f); p->blink = bump(t, 0.72f, 0.12f) + bump(t, 6.13f, 0.12f) + bump(t, 7.70f, 0.09f) + bump(t, 8.09f, 0.10f); return;
    }
    float c = climb(t), st = c * 7; pose_rest(p, X_PIP, Y_GROUND); act_walk_to(p, t * 30, (T_GO + 0.06f) * 30, (T_MUTE - 0.10f) * 30, X_PIP, X_UP, 8); p->y = step_y(p->x); p->flops_cup = 0; p->turn = -0.24f; act_focus(p, -0.55f, -0.85f, -0.25f, 1); p->mshape = MO_POUT; p->browL = p->browR = 0.05f; p->scowl = 0.55f; p->tears = 0.6f; p->ears = 1.08f - 0.10f * fabsf(sinf(st * 3.1416f)); p->pawL = PW_FIST; p->pawR = PW_HOLD; if (c > 0 && c < 1) p->lift = 1.1f * fabsf(sinf(st * 3.1416f));
    rig_contact(p, 1, p->x + 4.6f, p->y - 5.4f - 0.5f * sinf(st * 3.1416f), 1, -1);
    if (t >= T_MUTE - 0.1f) {
        float in = seg(t, T_MUTE - 0.02f, T_MUTE + 0.13f) * (1 - seg(t, T_CALL - 0.03f, T_CALL + 0.03f)), sh = t < 15 ? seg(t, T_CALL - 0.02f, T_CALL + 0.05f) * (1 - seg(t, 14.5f, 14.7f)) : 0, wide = t > T_IS && t < T_SAYS ? 1 : 0; act_focus(p, -0.40f + 0.75f * wide * bump(t, T_IS, 1.0f), -0.75f + 1.2f * wide * bump(t, T_IS, 1.0f), -0.45f, 1);
        p->sq = 1 + 0.07f * in + 0.05f * sh * m - 0.02f * sh; p->head_pitch = -0.18f * in - 0.34f * sh; p->lift = 0.9f * bump(t, T_CALL - 0.02f, 0.3f) + 0.7f * bump(t, 12.63f, 0.28f); p->lean = 0.07f * in - 0.09f * sh; p->ears = 1.05f - 0.30f * sh * m; p->browL = p->browR = 0.32f; p->scowl = 0.35f * sh; p->tears = 0.8f; p->mshape = MO_WOBBLE; p->shrugL = p->shrugR = 0.6f * in; p->pawL = t < T_SAYS ? PW_FIST : PW_POINT; mouth50(p, t);
        if (t < T_SAYS) rig_contact(p, 0, p->x - 4.6f, p->y - 6.6f + 1.6f * sh * m, 1, 1); else { float px, py, s, a; page_at(t, &px, &py, &s, &a); rig_contact(p, 0, lerp(p->x - 4.8f, px + 2.6f, jab(t)), lerp(p->y - 8.6f, py - 0.6f, jab(t)), 1 - seg(t, 16, 17), 1); }
        if (t > 14.5f && t < 16) { float pant = sinf((t - 14.55f) * 12.6f); p->sq = 1 + 0.025f * pant; p->shrugL = p->shrugR = 0.3f + 0.3f * pant; p->browL = p->browR = 0.45f; p->mshape = MO_O; p->mouth = 0.18f; act_focus(p, -0.45f, -0.8f, -0.35f, 1); }
    }
    if (t >= T_FUZZ - 0.2f) {                                     /* still crying. Fuzz turns; the page goes down; Mr. Flops hangs by one ear */
        float w = k_ease(t, T_TURN + 0.62f, T_TURN + 0.82f), dn = k_ease(t, T_PICK - 0.75f, T_PICK - 0.55f), u = k_ease(t, T_PICK, T_PICK + 0.55f), h = seg(t, T_HUG, T_HUG + 0.4f); act_cry(p, 0.85f - 0.25f * h); p->scowl = 0; p->turn = -0.12f; act_focus(p, lerp(lerp(-0.35f, -0.52f, w), lerp(0.42f, -0.05f, u), dn), lerp(lerp(-0.6f, -0.95f, w), lerp(0.75f, -0.10f, u), dn), lerp(lerp(-0.25f, -0.35f, w), lerp(0.70f, 0.55f, u), dn), 1);
        float sob = 0.8f * bump(t, 22.9f, 0.22f) + 0.7f * bump(t, 24.6f, 0.2f) + 0.8f * bump(t, 25.32f, 0.22f) + 0.5f * bump(t, 28.75f, 0.24f); p->sq = 1 - 0.045f * sob - 0.03f * bump(t, T_HUG, 0.3f); p->head_dy = 0.6f * sob + 0.7f * h; p->ears = 0.90f - 0.08f * h; p->shrugL = p->shrugR = 0.5f * sob + 0.35f * h; p->lean = 0.05f * dn * (1 - u); p->pawL = p->pawR = PW_HOLD;
        rig_contact(p, 0, lerp(p->x - 4.4f, p->x - 1.6f - 0.3f * h, k_ease(t, T_PICK + 0.10f, T_PICK + 0.45f)), lerp(p->y - 4.8f, p->y - 3.9f, u), 1, 1); rig_contact(p, 1, lerp(p->x + 4.6f, p->x + 1.7f, u), lerp(p->y - 5.4f, p->y - 3.7f, u) - 2.2f * sinf(3.1416f * u), 1, -1); if (h > 0.3f) p->smile = 0.2f; act_idle(p, f, 21, 0.2f);
        p->blink = bump(t, 24.3f, 0.12f) + bump(t, 25.9f, 0.12f) + (t > T_HUG + 0.12f ? seg(t, T_HUG + 0.12f, T_HUG + 0.24f) * (1 - bump(t, 28.95f, 0.75f)) : 0);
    }
}
static void draw_pip(float t) {
    if (NOPIP) return;
    pa_reset(); Skin k = lit(gn_pip_skin(), -1); sp_save(); rig_play(&k, pip_pose, NULL, t * 30, NULL); float hx = rig_head_x, hy = rig_head_y; sp_only(0, 0, 0, 0); nf_wax(hx + 4.3f, hy - 3.7f, k.s, -0.42f); rig_play(&k, pip_pose, NULL, t * 30, NULL);
    float bx = rig_body_x, by = rig_body_y, x0 = rig_hand_x[0], y0 = rig_hand_y[0], x1 = rig_hand_x[1], y1 = rig_hand_y[1]; const uint8_t w = PAL_WHITE;
    if (t < T_GO) { sp_flops(bx - 0.9f, by + 1.0f, 0.62f, -0.72f, 1, 0.15f * sinf(t * 6), -1, 0); wd_blob_ol(x1, y1, 1.15f, 1.05f, 0, w, INK, WB_OUT | WB_SHADE); wd_blob_ol(x0 + 0.3f, y0, 1.45f, 1.10f, -0.6f, w, INK, WB_OUT | WB_SHADE); return; }
    float u = k_ease(t, T_PICK, T_PICK + 0.55f), c = climb(t); if (u < 0.55f) { float st = c * 7, dr = seg(t, T_GO, T_GO + 0.2f), a = lerp(-0.2f, -0.98f, dr) + (c > 0 && c < 1 ? 0.16f * sinf(st * 6.28f) : 0) + 0.18f * k_spring(t * 30, (T_MUTE - 0.1f) * 30, 1, 0.5f, 0.12f) - 0.35f * bump(t, T_CALL, 0.4f) - 0.2f * bump(t, 12.62f, 0.4f); a = lerp(a, -0.15f, u / 0.55f); on_ear(x1, y1, a, 0.4f * sinf(st * 6.28f) * (c < 1)); wd_blob_ol(x1, y1, 1.15f, 1.05f, 0, w, INK, WB_OUT | WB_SHADE); return; }
    float v = (u - 0.55f) / 0.45f, h = seg(t, T_HUG, T_HUG + 0.4f); sp_flops(lerp(bx + 2.4f, bx + 0.5f, v), lerp(by - 0.6f, by + 2.1f - 0.2f * h, v), 0.62f, lerp(-0.12f, 0.42f, v), 1 - v, 0.4f * (1 - v), -1, 0); wd_blob_ol(x1, y1, 1.15f, 1.05f, 0, w, INK, WB_OUT | WB_SHADE); wd_blob_ol(x0, y0, 1.15f, 1.05f, 0, w, INK, WB_OUT | WB_SHADE);
}

/* ------------------------------------------------ Father Fuzz: stopped in the middle of "Cl-"; then his empty paw; then the small person beside him */
static void fuzz_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm50(f), u = seg(t, T_FUZZ, T_FUZZ + 0.45f), pw = k_ease(t, T_FUZZ + 0.35f, T_FUZZ + 0.75f) * (1 - k_ease(t, T_TURN + 0.05f, T_TURN + 0.5f)), v = k_ease(t, T_TURN, T_TURN + 0.6f); ca_pose(p, X_FUZZ, Y_STAGE, lerp(-0.1f, 0.42f, v), 0, 0.6f); p->kneel = 0.68f; act_focus(p, lerp(lerp(-0.1f, -0.42f, pw), 0.62f, v), lerp(lerp(0, -0.80f, pw), 0.90f, v), lerp(lerp(0.60f, 0.80f, pw), 0.35f, v), 1);
    p->armL = 0.97f - 0.4f * u; p->armR = 0.95f - 0.4f * u; p->elbL = -0.58f; p->elbR = -0.61f; p->pawL = pw > 0.4f ? PW_PALM : PW_HOLD; p->pawR = PW_HOLD; rig_contact(p, 0, lerp(-5, -12.6f, pw), lerp(-18.5f, -22.0f, pw), 1 - 0.7f * v, 1); rig_contact(p, 1, 3, -18.5f, 1 - 0.8f * v, -1);
    p->browL = 0.40f + 0.10f * pw - 0.10f * v; p->browR = 0.27f + 0.18f * pw; p->head_tilt = 0.07f - 0.17f * v; p->lid = 0.12f * (1 - u); p->mshape = u > 0.6f ? MO_FLAT : MO_SAY; p->say = SAY_WIDE; p->mouth = u > 0.6f ? 0 : 0.68f * (1 - u / 0.6f); p->sq = 1 + 0.045f * bump(t, T_FUZZ, 0.4f); if (u > 0.01f) act_idle(p, (t - T_FUZZ) * 30, 17, 0.24f * u); p->smile = 0.35f * seg(t, T_TURN + 1.0f, T_TURN + 1.4f); if (v > 0.9f && p->mshape == MO_FLAT) p->mshape = MO_SMILE; p->blink = bump(t, T_FUZZ + 0.08f, 0.13f) + bump(t, T_TURN + 0.10f, 0.13f) + bump(t, 27.6f, 0.13f);
}
static void bloom50(float t) {                                    /* she looks where everybody ought to have looked */
    if (t < T_FUZZ) { fz_bloom(t, t < T_BLOOM ? -1 : T_BLOOM); return; }
    float n = k_ease(t, T_FUZZ + 1.0f, T_FUZZ + 1.25f); Skin b = sk_bloom(); Pose p; ca_pose(&p, X_BLOOM, -3.2f, 0, 0, 0); act_focus(&p, lerp(-0.32f, -0.42f, n), lerp(-0.85f, -0.80f, n), lerp(-0.1f, 0.75f, n), 1); p.armL = 0.5f; p.armR = 0.44f; p.browL = 0.16f + 0.16f * n; p.browR = 0.10f + 0.20f * n; act_idle(&p, (t - T_BLOOM) * 30, 21, 0.34f); p.blink = bump(t, T_FUZZ + 1.02f, 0.13f) + bump(t, 25.6f, 0.13f) + bump(t, 28.1f, 0.13f); p.mshape = n > 0.5f ? MO_SMILE : MO_FLAT; p.smile = 0.3f * n; rig_draw(&b, &p, NULL, (t - T_BLOOM) * 30);
}
static void nana50(float t) {                                     /* her eyes come back from the Mayor, and the place beside her is empty */
    if (t < T_NANA) { fz_nana(t, -1, 1, 0, SAY_SMALL); return; }
    float n = seg(t, T_NANA, T_NANA + 0.35f), a = k_ease(t, T_NANA + 0.42f, T_NANA + 0.62f), b = k_ease(t, T_NANA + 1.10f, T_NANA + 1.32f); Skin k = sk_nana(); Pose p; ca_pose(&p, X_NANA, Y_GROUND, -0.24f, 0, 0); act_focus(&p, lerp(lerp(-0.1f, -0.45f, a), -0.55f, b), lerp(lerp(0.92f, -0.85f, a), -0.95f, b), lerp(lerp(0.05f, 0.85f, a), -0.30f, b), 1); p.armL = 0.55f; p.armR = 0.61f; p.elbL = -0.55f; p.elbR = -0.6f; p.pawL = p.pawR = PW_HOLD; p.sq = 1 + 0.05f * bump(t, T_NANA, 0.40f) - 0.02f * bump(t, T_NANA + 1.1f, 0.25f); p.browL = p.browR = 0.35f + 0.18f * b; p.mshape = b > 0.5f ? MO_O : MO_FLAT; p.mouth = 0.15f; act_idle(&p, (t - T_NANA) * 30, 4, 0.28f * n); p.blink = bump(t, T_NANA + 0.08f, 0.13f) + bump(t, T_NANA + 0.40f, 0.10f);
    rig_contact(&p, 1, p.x + 2.2f, p.y - 14.5f, b, -1); rig_draw(&k, &p, NULL, (t - T_NANA) * 30);
}

/* ------------------------------------------------ everybody, in one picture */
static float gold50(float t) { return k_ease(t, T_GOLD, T_GOLD + 0.8f); }
static void flame50(float t) {
    float g = gold50(t), l = 1 - g, wob = 0.06f * sinf(t * 17) + 0.04f * sinf(t * 29), pop = k_spring(t * 30, (T_GOLD + 0.62f) * 30, 0.5f, 0.45f, 0.14f), mute = t > T_MUTE && t < T_DRAIN ? 0 : 1;
    if (g < 0.22f) { fz_flame(0.56f + 1.2f * g, 0.62f + g, 0.95f * l + 0.10f * sinf(t * 19) * mute, 1); return; } fz_flame(lerp(0.8f, 2.35f, g) + (t > T_GOLD + 0.62f ? pop : 0), lerp(0.7f, 1.18f, g), 0.7f * l * l + wob * g, 0);
}
static void all50(float t) {
    pa_reset(); GOLD = t > T_GOLD + 0.4f; fz_stage(t); fz_glow(GOLD ? 2.3f : 0.6f, !GOLD); fz_steps(); fz_bones(t, seg(t, T_DRAIN, T_DRAIN + 0.7f), t >= T_MUTE && t < T_DRAIN);
    { Skin k = lit(sk_fuzz(), 1); if (t < T_FUZZ) { a4_fuzz(t, -1, 0, 0); } else rig_play(&k, fuzz_pose, NULL, t * 30, NULL); }
    fz_tray(24.5f); flame50(t); pa_reset(); bloom50(t); draw_sunny(t); nana50(t); fz_mayor(t, t < T_MAYOR ? -1 : T_MAYOR, 1); pa_reset(); draw_pip(t); pa_reset();
}
/* the tips of Pip's ears, from behind: we stand where they stand. turn -1..1 = where they point */
static void ears50(float turn, float up) {
    Skin k = gn_pip_skin(); wd_cam(120, 80, 1); float X = 120 + 30 * turn; for (int q = 0; q < 2; q++) { float r = (q ? 0.13f : -0.13f) + 0.34f * turn, x = X + (q ? 19 : -19), y = 153 - 4 * up; if (!q) nf_wax(x - 13, y - 5, 3.4f, 3.56f + r); wd_blob_ol(x + 30 * sinf(r), y - 30 * cosf(r), 11.5f, 33, r, k.fur, INK, WB_OUT | WB_SHADE); wd_blob(x + 24 * sinf(r) + 3.5f, y - 24 * cosf(r), 3.4f, 22, r, k.furd, 0); }
    wd_blob_ol(X - 4 * turn, 188 - 3 * up, 50, 43, 0, k.fur, INK, WB_OUT | WB_SHADE);
}
#define EARS(at, from, to) float e = k_back(ta, (at) + 0.03f, (at) + 0.20f, 1.5f); ears50(lerp(from, to, e), 1 + 0.4f * bump(ta, (at) + 0.05f, 0.25f))

SHOT(a_pip, { wd_cam(X_PIP + 1, -9.0f, 4.4f); all50(ta); })
SHOT(b_nana, { NOPIP = 1; wd_cam(X_NANA - 1, -14.0f, 5.4f); all50(ta); NOPIP = 0; EARS(1.6f, 0, 0.12f); })
SHOT(c_mayor, { NOPIP = 1; wd_cam(X_MAYOR - 2, -23.0f, 4.5f); all50(ta); NOPIP = 0; EARS(2.4667f, 0.12f, 0.55f); })
SHOT(d_fuzz, { NOPIP = 1; ASIDE = 7; wd_cam(-3, -24.0f, 4.9f); all50(ta); NOPIP = 0; ASIDE = 0; EARS(3.3333f, 0.55f, -0.55f); })

/* ------------------------------------------------ the sheet, for anybody who can read */
static const char *const ROW[5] = { "Nox: bone soup (2 bowls)", "Giggs: cupcakes", "Charlotte: cookies (sorry)", "Fuzz: hugs", "Bonejangles: music" };
#define COAL PAL_PAINT(PAINT_JET, 1), PAL_PAINT(PAINT_CHARCOAL, 1)
/* a paw at a corner of the page, with its sleeve: (x, y) the paw, (sx, sy) where the sleeve comes from */
static void corner(float x, float y, float sx, float sy, float r, int side) { const uint8_t fur = PAL_PAINT(PAINT_BONE, 2), cl = PAL_PAINT(PAINT_SKY, 1); wd_tube(sx, sy, x + (sx - x) * 0.12f, y + (sy - y) * 0.12f, r * 1.05f, r * 0.80f, INK, PAL_PAINT(PAINT_SKY, 0), cl, PAL_PAINT(PAINT_SKY, 2)); wd_blob_ol(x, y, r, r * 0.95f, 0, fur, INK, WB_OUT | WB_SHADE); wd_blob_ol(x - side * r * 0.45f, y - r * 0.75f, r * 0.42f, r * 0.62f, side * 0.35f, fur, INK, WB_OUT | WB_SHADE); }
SHOT(e_sheet, {
    static const uint8_t N[4] = { PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_NAVY, 0), PAL_PAINT(PAINT_NAVY, 0) }; tk_vgrad(0, 0, TW, TH, N, 4); wd_cam(120, 80, 1); float sw = 1.6f * sinf(ta * 5), b = 0.8f * sinf(ta * 3); int ox = (int)floorf(sw + 0.5f); nf_halo(120, 60, 60, 150, PAL_PAINT(PAINT_NAVY, 1), 0.5f);
    wd_quad(34 + sw, -12, 206 + sw, -12, 216 + sw, 124 + b, 24 + sw, 124 + b, PAL_UI_CREAM, PAL_PAINT(PAINT_CARAMEL, 0)); wd_quad(196 + sw, -12, 206 + sw, -12, 216 + sw, 124 + b, 203 + sw, 124 + b, PAL_PAINT(PAINT_BONE, 1), 0);
    for (int i = 0; i < 5; i++) { int y = 3 + i * 17; tk_text(39 - i + ox, y, ROW[i], PAL_PAINT(PAINT_NAVY, 1), 1); tk_line(36 - i + ox, y + 9, 196 + i + ox, y + 9, PAL_PAINT(PAINT_SKY, 1)); }
    tk_line(29 + ox, 113, 202 + ox, 113, PAL_PAINT(PAINT_SKY, 1)); { float x = ch_line("Clinker:", 35 + sw, 110, 1.75f, 2.7f, COAL) + 5; x = ch_line("a", x, 110, 1.35f, 2.2f, COAL) + 4; x = ch_line("poem", x, 110, 1.15f, 2.0f, COAL) + 4; x = ch_line("(will", x, 110.5f, 0.95f, 1.35f, PAL_PAINT(PAINT_JET, 1), 0) + 3; x = ch_line("rate", x, 110.5f, 0.84f, 1.25f, PAL_PAINT(PAINT_JET, 1), 0) + 3; ch_line("yours)", x, 111, 0.74f, 1.2f, PAL_PAINT(PAINT_JET, 1), 0); }
    corner(24 + sw, 128 + b, 58, 190, 15, -1); corner(214 + sw, 128 + b, 184, 190, 15, 1);
    /* the pet sits in front of the name. It looks at us; it looks at the page; it gets out of the way */
    float d = k_back(ta, 4.36f, 4.56f, 1.2f); Pet q; rig_pet_rest(&q, 70 - 22 * d + sw * 0.5f, 140 + 34 * d, 4.9f, ta * 30); q.horn = 1; q.look_x = lerp(0.4f, 0.9f, seg(ta, 4.24f, 4.30f)); q.look_y = lerp(0.8f, -0.7f, seg(ta, 4.24f, 4.30f)); q.lean = -0.30f * d; q.blink = bump(ta, 4.22f, 0.09f); rig_shadow = 0; rig_pet_draw(&q); pa_reset();
})
SHOT(f_rain, { wd_cam(X_PIP - 0.5f, -8.8f, 6.2f); all50(ta); words(ta); })
SHOT(g_name, { wd_cam(X_PIP + 8, -14.5f, 3.35f); all50(ta); words(ta); })
SHOT(h_march, { float c = climb(ta); wd_cam(lerp(X_PIP + 2, 25.5f, k_ease(ta, T_GO + 0.1f, T_MUTE)), lerp(-10, -20.5f, k_ease(ta, T_GO + 0.15f, T_MUTE)), 3.2f); (void)c; all50(ta); })
SHOT(i_shout, { wd_cam(27.5f, -19.6f, 4.7f); all50(ta); words(ta); if (ta >= T_CALL && ta < T_CALL + 0.067f) tk_post_shake(0, 1); })
SHOT(j_wide, { wd_cam(28, -22, 1.5f); all50(ta); words(ta); })
/* so. RIGHT. HERE. The paper jumps; the paws at its corners do not let go */
SHOT(k_jab, {
    tk_clear(PAL_PAINT(PAINT_NAVY, 0)); wd_cam(120, 80, 1); float j = jab(ta); float s = jump(ta); float dx = -1.5f * s; float dy = -5.0f * s;
    wd_quad(-20 + dx, -20 + dy, 262 + dx, -20 + dy, 258 + dx, 138 + dy * 0.6f, -16 + dx, 138 + dy * 0.6f, PAL_UI_CREAM, PAL_PAINT(PAINT_CARAMEL, 0)); nf_halo(248, 146, 10, 84, PAL_PAINT(PAINT_BONE, 1), 0.7f); wd_quad(-20, 139 + dy * 0.6f, 260, 139 + dy * 0.6f, 260, 180, -20, 180, PAL_PAINT(PAINT_NAVY, 0), 0);
    int ix = (int)floorf(dx + 0.5f); int iy = (int)floorf(dy + 0.5f); tk_text(30 + ix, 8 + iy, "Fuzz: hugs", PAL_PAINT(PAINT_NAVY, 1), 1); tk_line(24 + ix, 19 + iy, 239, 19 + iy, PAL_PAINT(PAINT_SKY, 1)); tk_text(30 + ix, 34 + iy, "Bonejangles: music", PAL_PAINT(PAINT_NAVY, 1), 1); tk_line(24 + ix, 45 + iy, 239, 45 + iy, PAL_PAINT(PAINT_SKY, 1)); tk_line(24 + ix, 104 + iy, 239, 104 + iy, PAL_PAINT(PAINT_SKY, 1));
    { float x = ch_line("Clinker:", 28 + dx, 99 + dy, 4.2f, 5.6f, COAL) + 12; ch_line("a", x, 99 + dy, 3.2f, 4.4f, COAL); }
    corner(8 + dx, 124 + dy * 0.7f, -40, 196, 19, -1);
    /* the paw: three times, right under it */
    float px = lerp(152, 112, j); float py = lerp(156, 121, j) + dy * 0.5f; const uint8_t w = PAL_WHITE; const uint8_t cl = PAL_PAINT(PAINT_SKY, 1); wd_tube(px + 150, py + 84, px + 52, py + 32, 25, 18, INK, PAL_PAINT(PAINT_SKY, 0), cl, PAL_PAINT(PAINT_SKY, 2)); wd_blob_ol(px + 54, py + 33, 8, 19, 0.5f, PAL_PAINT(PAINT_SKY, 2), INK, WB_OUT);
    wd_blob_ol(px + 11, py + 4, 15, 8.6f, 0.36f, w, INK, WB_OUT | WB_SHADE); wd_blob_ol(px + 33, py + 19, 23, 19, 0.5f, w, INK, WB_OUT | WB_SHADE); wd_blob(px + 18, py + 7.5f, 11, 6.6f, 0.4f, w, 0); wd_blob_ol(px + 24, py + 30, 9, 6.2f, 0.5f, w, INK, WB_OUT | WB_SHADE);
    for (int k = 0; k < 3; k++) { float a = ta - JAB[k]; if (a >= 0 && a < 0.11f) for (int q = 0; q < 4; q++) { float an = 2.5f + q * 0.62f; wd_line(110 + cosf(an) * (13 + a * 60), 122 + sinf(an) * (11 + a * 55), 110 + cosf(an) * (19 + a * 95), 122 + sinf(an) * (16 + a * 85), 1.6f, PAL_PAINT(PAINT_CARAMEL, 0)); } }
    words(ta);
})
SHOT(l_hold, { wd_cam(22.0f, -21.5f, 3.5f); all50(ta); words(ta); })
SHOT(m_drain, { wd_cam(X_BONES + 1, -31, 3.5f); all50(ta); })
SHOT(n_flame, { fz_close(ta, 1 - gold50(ta), 0, flame50); })

/* ------------------------------------------------ breath, blink, ears: a ripple through the town */
static float th(int i) { return T_THAW + 0.017f * fabsf(FZ_CX[i] - 2) + (i < 6 ? 0 : 0.16f); }
static void thaw_pose(float f, Pose *p, void *ctx) {
    int i = *(int *)ctx; float t = tm50(f), a = th(i); fz_held_pose(f, p, ctx); if (t < a) return; float u = seg(t, a, a + 0.5f), n = k_ease(t, a + 0.5f, a + 0.75f), to = FZ_CX[i] < 0 ? 0.6f : -0.6f; p->sq = 1 + 0.055f * bump(t, a, 0.42f) - 0.02f * bump(t, a + 0.42f, 0.3f); p->ears = 1 + 0.22f * bump(t, a + 0.10f, 0.3f); p->shrugL = p->shrugR = 0.6f * bump(t, a, 0.42f); p->head_tilt *= 1 - u; p->lean *= 1 - u; p->look_x = lerp(p->look_x, i % 3 == 1 ? to : 0.1f, n); p->look_y = lerp(p->look_y, i % 3 == 1 ? 0 : -0.35f, n); p->browL = p->browR = 0.25f + 0.12f * n; p->mshape = n > 0.5f && i % 2 ? MO_SMILE : MO_FLAT; act_idle(p, (t - a) * 30, 30 + i * 5, 0.3f * u); p->blink = (i == 4 ? 0.55f * (1 - seg(t, a, a + 0.1f)) : 0) + bump(t, a + 0.12f, 0.14f);
}
SHOT(o_thaw, {
    wd_cam(-3, -4, 2.05f); pa_reset(); dk_fair(24.5f, -999); dk_string(24.5f); fz_dim(1, 0); fz_faces(thaw_pose, ta, 6, FZ_N, 0); fz_dim(0, 2); nf_halo(wd_cx - 47, wd_cy + 18, 6, 46, PAL_RAMP(RAMP_WOOD, 2), 0.7f); fz_faces(thaw_pose, ta, 0, 6, 0); pa_reset();
    const float X = 23; const float Y = 122; wd_cam(120, 80, 1); float w = 0.07f * sinf(ta * 17) + 0.05f * sinf(ta * 29); wd_rect(X - 8, Y + 4, 16, 60, PAL_UI_CREAM, INK); wd_rect(X - 7.4f, Y + 4, 4.5f, 60, PAL_PAINT(PAINT_BONE, 1), 0); wd_blob_ol(X, Y + 4, 8, 2.4f, 0, PAL_WHITE, INK, 0); wd_line(X, Y + 4, X + 0.3f, Y - 3, 1.5f, INK);
    wd_blob_ol(X + 7 * w, Y - 14, 6.8f, 13, w, PAL_PAINT(PAINT_HONEY, 1), PAL_PAINT(PAINT_TANGERINE, 0), 0); wd_tri(X - 5.4f, Y - 19, X + 5.8f, Y - 19, X + 40 * w, Y - 39, PAL_PAINT(PAINT_HONEY, 1)); wd_blob(X + 6 * w, Y - 11, 4.4f, 9, w, PAL_PAINT(PAINT_LEMON, 1), 0); wd_blob(X + 5 * w, Y - 8, 2.4f, 5, w, PAL_WHITE, 0);
})
SHOT(p_adults, { wd_cam(85.5f, -17.5f, 3.25f); all50(ta); })
SHOT(q_fuzz, { wd_cam(13, -22.5f, 3.2f); all50(ta); })
SHOT(r_lower, { wd_cam(20.5f, -21.0f, 3.5f); all50(ta); })
SHOT(s_flops, { wd_cam(31, -15.5f, 5.6f); all50(ta); })

/* ------------------------------------------------ sound: the bed, small feet, nothing, one voice, nothing; then a name in six notes and a soft choir */
static void ring_out(double t, int m, float len, int wave, float v) { static const float L[4] = { 0.28f, 0.52f, 0.76f, 1 }, V[4] = { 0.34f, 0.28f, 0.22f, 0.16f }; for (int k = 0; k < 4; k++) tk_note(t, len * L[k], m, wave, v * V[k]); }
static void swell(double t, float len, int m, float v) { tk_note(t, len, m, TKV_SINE, v * 0.30f); tk_note(t + 0.25, len - 0.45, m, TKV_SINE, v * 0.35f); tk_note(t + 0.55, len - 1.1, m, TKV_TRI, v * 0.35f); }
void tk_music(void) {
    tk_slide(0.10, 0.10, 86, 92, TKV_NOISE, 0.13f); tk_slide(0.42, 0.14, 84, 94, TKV_NOISE, 0.15f); tk_slide(6.10, 0.12, 86, 93, TKV_NOISE, 0.13f); tk_slide(7.62, 0.16, 84, 94, TKV_NOISE, 0.13f);
    tk_slide(1.5, T_MUTE - 1.5, 33, 35, TKV_SAW, 0.05f); tk_slide(3.4, T_MUTE - 3.4, 40, 41, TKV_TRI, 0.05f); for (int k = 0; k < 14; k++) { float t = 1.7f + k * 0.62f + 0.16f * (k * 5 % 3); if (t < T_MUTE - 0.05f) tk_note(t, 0.018, 88 + (k * 5) % 7, TKV_TRI, 0.12f); }
    babble_line(T_RAIN, 2.6f, 80, 0.18f); babble_line(T_NAME + 0.1f, 1.35f, 82, 0.22f); babble_line(T_CALL, 0.85f, 84, 0.30f); babble_line(T_IS, 1.03f, 84, 0.29f); babble_line(T_SAYS, 1.30f, 85, 0.30f);
    tk_slide(T_GO, 0.10, 80, 70, TKV_NOISE, 0.14f); for (int k = 0; k < 7; k++) { double t = T_GO + 0.06 + (k + 0.9) * 1.34 / 8; tk_note(t, 0.05, 60 + (k & 1) * 3, TKV_SQ25, 0.10f); tk_note(t, 0.03, 66, TKV_NOISE, 0.13f); }     /* bup, bup, bup */
    static const int N[6] = { 72, 76, 79, 77, 76, 72 }; for (int i = 0; i < 6; i++) { ring_out(15.1 + i * 0.40, N[i], i == 5 ? 1.9f : 0.75f, TKV_SINE, 0.30f); ring_out(15.1 + i * 0.40, N[i] + 12, 0.4f, TKV_SINE, 0.07f); }                         /* TRUE NAME */
    { static const int C[5][4] = { { 48, 55, 60, 64 }, { 53, 57, 60, 65 }, { 52, 55, 60, 67 }, { 53, 57, 60, 65 }, { 48, 55, 60, 64 } }; static const float A[6] = { 17.5f, 20.0f, 22.4f, 25.0f, 27.3f, 30.0f }; for (int c = 0; c < 5; c++) for (int v = 0; v < 4; v++) swell(A[c] + 0.05 * v, A[c + 1] - A[c] + (c < 4 ? 0.25f : -0.25f), C[c][v], 0.085f); }                       /* the CHOIR, soft */
    for (int i = 0; i < FZ_N; i++) tk_slide(th(i), 0.16, 70 + i % 5, 78 + i % 5, TKV_NOISE, 0.05f);                                     /* a hundred small breaths */
    for (int s = 0; s < 3; s++) { double t = T_MAYOR + (s == 0 ? 0 : s == 1 ? 7 / 30.0 : 13 / 30.0); for (int k = 0; k < (s == 2 ? 14 : 2); k++) tk_note(t + k * 0.05, 0.022, 62 + (k & 1) * 3, TKV_NOISE, 0.085f * (s == 2 ? 1 - k / 18.0f : 1)); }                      /* his wings catch */
    tk_note(T_TURN + 0.30, 0.05, 48, TKV_NOISE, 0.10f); for (int k = 0; k < 3; k++) tk_note(T_LAP + 0.2 + k * 0.12, 0.03, 78 + k, TKV_NOISE, 0.08f); tk_slide(25.32, 0.13, 86, 93, TKV_NOISE, 0.10f); tk_slide(T_PICK + 0.05, 0.3, 64, 72, TKV_NOISE, 0.06f); tk_note(T_HUG + 0.05, 0.08, 52, TKV_NOISE, 0.10f); tk_slide(28.75, 0.16, 84, 92, TKV_NOISE, 0.08f);
}

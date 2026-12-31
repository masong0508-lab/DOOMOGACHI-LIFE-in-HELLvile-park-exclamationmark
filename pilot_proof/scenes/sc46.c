/* sc46.c - SC46 (3-07) EXT. BANDSTAND - NIGHT. Act Three goes out: TRY 3. The pet's beep holds the beat, the hymn holds
 * the tune, and this time Pip, Nana and the whole crowd hold the claps. Water. Then the name: "Cl-". FREEZE. "Father."
 * "We don't say their names over here. Not ever." One clock after another stops. The last flame is a blue bead.
 * "We'll wait. We've got all night." One performance on one clock, on the marks of SC49 (act4b_common.h), seen by many
 * cameras: the freeze is one frame for everybody. Every shot is a pure function of its frame. */
#include "tk.h"
#include "wd.h"
#include "sets.h"
#include "mayor.h"
#include "cast.h"
#include "show.h"
#include "act4b_common.h"
#include "giggle_night.h"
#include "dark_set.h"
#include "bake_set.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define SHOTS(X) X(a_top, 2.6) X(b_bar1, 2.4667) X(d_pip, 0.9667) X(e_crowd, 1.0667) X(f_steady, 1.1333) X(g_tall, 1.2667) X(h_flask, 1.5) X(i_pour, 2.2) X(j_grow, 2.3) \
                 X(k_kneel, 2.3) X(l_sheet, 5.5) X(m_cl, 1.9) X(n_father, 3.7) X(o_ever, 1.3) X(p_ripple, 0.6) X(q_pip, 1.7) X(r_sunny, 1.0) X(s_bead, 1.4) X(t_town, 3.1) X(u_wait, 7.0)
#include "scene_tl.h"
#undef SHOT
#define SHOT(name, ...) \
    void scene_##name(int f, int n) { float ta = (float)tk_scene_start(#name) + f / 30.0f; (void)n; G0 = ta - f / 30.0f; __VA_ARGS__ } \
    void scene_##name##_audio(double t0, double dur) { (void)t0; (void)dur; }
static float G0;
static float tm46(float f) { float t = f / 30; return t > G0 ? t : G0; }
#define BEAT (60.0f / 140.0f)
static const float T_HYMN = 2.6f, T_FREEZE = 24.5f, T_FATHER = 25.4f, T_NAMES = 26.4f, T_EVER = 28.95f, T_BEAD = 33.5f, T_WALL = 34.4f, T_WAIT = 40.2f, T_WAIT2 = 41.75f;
static const float T_POUR = 12.0f, T_POUR2 = 12.7f, T_KNEEL = 15.6f, T_UNFOLD = 16.35f;
static float c01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static float bump(float t, float a, float len) { return t <= a || t >= a + len ? 0 : sinf(3.14159265f * (t - a) / len); }
static float bar(float n, float beat) { return T_HYMN + (n * 4 + beat) * BEAT; }

/* ------------------------------------------------ who claps when: on two and four, in time with the pet. late = how far behind; 1 = the paws have met */
static float claps(float t, float from, float late, float *hit) {
    float c = 0; if (hit) *hit = -1; if (t > 9.6f + T_HYMN + 20) return 0; int n = (int)floorf((t - late - T_HYMN - BEAT) / (2 * BEAT) + 0.5f);
    for (int k = n - 1; k <= n + 1; k++) { float at = T_HYMN + BEAT + k * 2 * BEAT + late, d = t - at; if (k < 0 || at - late < from - 0.01f || at > T_FREEZE) continue; float v = d < -0.17f ? 0 : d < 0 ? k_ease(d, -0.17f, 0) : d < 0.06f ? 1 : 1 - k_ease(d, 0.06f, 0.24f); if (v > c) c = v; if (hit && d >= 0 && d < 0.2f) *hit = d; }
    return c;
}
/* the bandleader pulls and Fuzz's claps start to slip, until he hears somebody behind him who is on the beat */
static float drift(float t) { return 0.15f * seg(t, bar(1, 0) - 0.05f, bar(1, 0.5f)) * (1 - seg(t, bar(1, 2.2f), bar(1, 2.8f))); }
static float pull(float t) { return 0.55f * seg(t, 3.4f, 4.6f) + 0.45f * seg(t, bar(2, 0), bar(2, 1)) - seg(t, bar(3, 0), bar(3, 2)); }      /* how hard the ribs pull */

/* ------------------------------------------------ the words */
typedef struct { const char *s; float at, len; } Cap;
static void words(float t) {
    static const Cap W[] = { { "Okay. All three.", 0.2f, 1.2f }, { "From the top.", 1.4f, 1.0f }, { "Come in close,", 2.6f, 1.7f }, { "come in close,", 4.3f, 1.75f }, { "hold the one who's", 6.05f, 1.35f }, { "...Steady.", 7.4f, 0.8f },
        { "frightened most.", 8.2f, 1.3f }, { "Gently.", 10.2f, 0.85f }, { "Cl-", 24.3f, 0.9f }, { "Father.", 25.4f, 0.85f }, { "We don't say their names over here.", 26.4f, 2.5f }, { "Not ever.", 28.95f, 1.15f } };
    for (int k = 0; k < (int)(sizeof W / sizeof W[0]); k++) if (W[k].at >= G0 - 0.7f || W[k].at + W[k].len > G0 + 0.45f) fa_caption(W[k].s, t, W[k].at, W[k].len);
}
static void beeps(float t) {                                      /* one per beat, four to the bar; at the end of the bar the row is empty again */
    if (t < T_HYMN || t >= T_FREEZE) return;
    int b = (int)((t - T_HYMN) / BEAT + 0.001f), nb = b % 4 + 1; char s[40] = "["; for (int k = 0; k < nb; k++) strcat(s, k ? " beep." : "beep."); if (nb == 4) strcat(s, "]");
    tk_text_outline(42, 5, s, PAL_UI_CREAM, PAL_PAINT(PAINT_NAVY, 0), 1);
}

/* ------------------------------------------------ the last flame: pulled at, then tall; it likes the water; then it is a blue bead */
#define FLX 7.0f
#define FLY (-23.6f)
static float flame_h(float t) { float h = 2.3f + 0.8f * seg(t, bar(3, 1), bar(3, 3)) + 1.1f * seg(t, 13.2f, 14.1f); return t < T_BEAD ? h : lerp(h, 0.62f, k_ease(t, T_BEAD, T_BEAD + 26 / 30.0f)); }
static void flame46(float t, float lodz) {
    float s = t < T_FREEZE ? t : T_FREEZE, h = flame_h(t), p = pull(s) * (s < 9.5f), wob = t < T_FREEZE ? 0.07f * sinf(s * 17) + 0.05f * sinf(s * 29) : 0, dead = seg(t, T_BEAD + 0.45f, T_BEAD + 0.85f), lean = -1.25f * p + wob * (1 + p) + 0.20f * dead; int blue = t >= T_BEAD + 0.62f;
    float w = lerp(1.15f, 0.62f, dead) * (1 + 0.10f * (h - 2.3f)) * (h > 1 ? 1 : 0.75f + 0.25f * h), cx = FLX + sinf(lean) * h * 0.55f, cy = FLY - cosf(lean) * h * 0.55f + (blue ? 0.1f : 0); (void)lodz;
    wd_line(FLX, FLY + 0.6f, FLX + 0.05f, FLY - 0.4f, 0.34f, INK);
    if (blue) { float m = wd_z < 3.4f ? 1.75f / wd_z : 0, rx = fmaxf(w * 0.95f, m), ry = fmaxf(h * 1.05f, m * 1.25f); if (m > 0) nf_halo(cx, cy - ry * 0.3f, rx * 1.2f, rx * 4.6f, PAL_PAINT(PAINT_COBALT, 0), 0.8f); wd_blob_ol(cx, FLY - ry * 0.55f, rx, ry, lean, PAL_PAINT(PAINT_COBALT, 1), PAL_PAINT(PAINT_NAVY, 1), 0); wd_blob(cx, FLY - ry * 0.40f, rx * 0.6f, ry * 0.55f, lean, PAL_PAINT(PAINT_SKY, 2), 0); return; }
    float tx = FLX + sinf(lean) * h * 1.65f, ty = FLY - cosf(lean) * h * 1.65f; wd_blob_ol(cx, cy, w, h * 0.72f, lean, PAL_PAINT(PAINT_HONEY, 1), PAL_PAINT(PAINT_TANGERINE, 0), 0); wd_tri(cx - w * 0.78f * cosf(lean), cy - w * 0.78f * sinf(lean) - h * 0.2f, cx + w * 0.78f * cosf(lean), cy + w * 0.78f * sinf(lean) - h * 0.2f, tx, ty, PAL_PAINT(PAINT_HONEY, 1));
    wd_blob(cx, cy + h * 0.10f, w * 0.62f, h * 0.52f, lean, PAL_PAINT(PAINT_LEMON, 1), 0); wd_blob(cx, cy + h * 0.24f, w * 0.34f, h * 0.28f, lean, PAL_WHITE, 0);
}
static void lamp_light(float t) {                                 /* what the flame gives the stage */
    float h = flame_h(t), k = h / 2.3f; if (t > T_BEAD + 0.62f) { nf_halo(FLX, FLY, 2.5f, 12, PAL_PAINT(PAINT_NAVY, 1), 0.55f); return; }
    nf_halo(FLX, FLY - 2, 8 * k, 30 * k, PAL_RAMP(RAMP_WOOD, 0), 0.75f); nf_halo(FLX, FLY - 2, 4 * k, 16 * k, PAL_RAMP(RAMP_WOOD, 1), 0.65f);
}

/* ------------------------------------------------ the bandleader */
static void ribs(float t, float wet, float shake) {
    Bones b; bones_default(&b, X_BONES, Y_STAGE, 1, t * 30); bones_lod = 1; b.open = 1; b.possess = 1 - 0.30f * wet; b.hitL = 0.12f; b.hitR = 0.16f; b.rib_gap = 0.04f; float q = t < T_FREEZE ? 0.35f : 0.55f; bones_act_twitch(&b, t * 30, q * (1 - 0.5f * wet));
    if (t >= T_HYMN && t < 9.6f) { float bt = (t - T_HYMN - 0.06f) / BEAT; int k = (int)floorf(bt); if (k >= 0) { b.ring[k % 6] = 1 - (bt - k); if (k & 1) b.hitL = 1 - (bt - k) * 2.2f; else b.hitR = 1 - (bt - k) * 2.2f; } b.lean = -0.05f * pull(t); }
    if (shake > 0) { b.rib_dx += 0.9f * shake * sinf(t * 61); b.jaw += 0.5f * shake; b.skull_tilt += 0.10f * shake * sinf(t * 47); }
    bones_draw(&b); fog_rib_light(&b, 0.24f + 0.30f * (1 - wet)); if (wet > 0) for (int i = 0; i < 6; i++) { float x, y, on = seg(wet, i / 6.0f, i / 6.0f + 0.2f), w = (6.5f - fabsf(i - 2.5f) * 0.6f); if (on < 0.1f) continue; fog_bone_point(&b, b.rib_dx * ((i & 1) ? 1 : -0.7f), -(31 - (2.5f + (i - 2.5f) * 1.04f) * 2.6f), &x, &y); wd_blob(x, y, w * 0.9f, 0.86f, 0, PAL_PAINT(PAINT_LAVENDER, 0), 0); wd_blob(x - 0.6f, y - 0.2f, w * 0.55f, 0.32f, 0, PAL_PAINT(PAINT_SKY, 2), 0); }
    fog_red_eyes(&b, 3);
}
static void waves(float t) {                                      /* the pull, seen: the same rings every bar, and they run towards him */
    static const uint8_t B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; float p = pull(t); if (p < 0.06f || t >= 9.6f || t < T_HYMN) return;
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) {
        float x = wd_cx + (i + 0.5f - TW * 0.5f) / wd_z - X_BONES, y = (wd_cy + (j + 0.5f - TH * 0.5f) / wd_z + 36) * 1.25f, r = sqrtf(x * x + y * y); if (x < 2 || r < 10 || r > 62) continue; float g = 1 - fabsf(y) / (x * 1.1f + 4), v = sinf(6.2832f * (r / 15 - t * 1.75f)); if (g <= 0 || v < 0.30f) continue;
        if ((v - 0.30f) / 0.70f * p * g * (1 - r / 64) * 26 > B[(j & 3) * 4 + (i & 3)] + 0.5f) tk_fb[j][i] = PAL_PAINT(PAINT_GRAPE, 0);
    }
}

/* ------------------------------------------------ Fuzz: a coach before the match */
static float sings(float t) {                                     /* 1 = the mouth is open: the hymn, note by note; later he hums */
    static const uint8_t H[16] = { 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 0 }; float b = (t - T_HYMN) / BEAT; int k = (int)floorf(b); if (k < 0 || k > 15) return 0; if (!H[k]) return b - k < 0.45f ? 0.5f : 0; return 0.45f + 0.5f * sinf(3.14159265f * fminf(1, (b - k) * 1.15f));
}
static void lips(Pose *p, float m, int rest) { if (m > 0.05f) act_say(p, m > 0.42f ? SAY_WIDE : SAY_SMALL, fminf(1, m * 1.5f)); else { p->mshape = rest; p->mouth = 0; } }
static void fuzz_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm46(f); if (t > T_FREEZE) t = T_FREEZE; float lt = drift(t), c = claps(t, bar(0, 1), lt, NULL), beat = (t - T_HYMN) / BEAT; ca_pose(p, X_FUZZ, Y_STAGE, -0.24f, -0.8f, -0.12f); p->pawL = p->pawR = PW_PALM; p->plant = 1;
    if (t < T_HYMN) {                                             /* one breath, shoulders up; three; and in */
        float br = fa_beat(t, 0.0f, 0.18f, 0.30f, 0.5f), three = k_back(t, 0.78f, 0.95f, 1.6f) * (1 - seg(t, 1.42f, 1.6f)), set = bump(t, 2.28f, 0.3f), m = (t >= 0.2f && t < 0.62f) || (t >= 0.78f && t < 1.32f) || (t >= 1.42f && t < 2.2f) ? lip("sc46_scratch", (int)((t - (t < 0.7f ? 0.2f : t < 1.35f ? 0.78f : 1.42f)) * 30), 24) : 0;
        p->sq = 1 + 0.05f * br - 0.04f * set; p->browL = p->browR = -0.10f; p->scowl = 0.15f; act_focus(p, lerp(-0.45f, 0.10f, three), lerp(-0.85f, -0.1f, three), 0, 1); p->head_tilt = -0.05f * three; p->pawL = three > 0.4f ? PW_SPREAD : PW_FIST; p->pawR = PW_FIST; rig_contact(p, 0, p->x - lerp(5.6f, 9.0f, three), p->y - lerp(9.5f, 20.5f, three), 1, 1); rig_contact(p, 1, p->x + 5.6f, p->y - 9.5f - 1.4f * set, 1, -1); lips(p, m, MO_FLAT); act_idle(p, f, 17, 0.2f); p->blink = bump(t, 1.38f, 0.12f); return;
    }
    if (t < 9.55f) {
        float slip = seg(t, bar(1, 0), bar(1, 0.8f)) * (1 - seg(t, bar(1, 3), bar(2, 0.5f))), heard = seg(t, bar(1, 1.25f), bar(1, 1.7f)) * (1 - seg(t, bar(2, 0.4f), bar(2, 1))), proud = seg(t, bar(2, 1.6f), bar(3, 0.2f));
        act_bob(p, beat, 0.55f); act_focus(p, lerp(lerp(-0.45f, -0.30f, slip), 0.72f, heard), lerp(lerp(-0.85f, -0.6f, slip), 0.95f, heard), lerp(0, 0.25f, heard), 1); p->browL = p->browR = 0.15f + 0.45f * slip - 0.05f * proud; p->lean = -0.07f * slip * pull(t) + 0.02f * proud; p->sq *= 1 + 0.035f * proud; p->ears = 0.75f + 0.3f * proud; p->eyes = t > bar(3, 0.5f) && t < bar(3, 2.8f) ? EY_CLOSED : EY_DOT; p->smile = 0.5f * proud; p->sweat = 0.8f * slip * (1 - heard); lips(p, sings(t), proud > 0.5f ? MO_SMILE : MO_FLAT);
        rig_contact(p, 0, p->x - lerp(6.8f, 1.0f, c), p->y - lerp(9.8f, 12.0f, c), 1, 1); rig_contact(p, 1, p->x + lerp(6.8f, 1.0f, c), p->y - lerp(9.8f, 12.0f, c), 1, -1); p->blink = bump(t, bar(2, 2.5f), 0.12f); return;
    }
    if (t < 15.5f) {                                              /* he hums; the flask; then only looking */
        float take = fa_beat(t, 9.62f, 9.86f, 9.92f, 10.12f), give = fa_beat(t, 9.96f, 10.24f, 10.50f, 10.86f), away = seg(t, 11.0f, 11.3f), gold = seg(t, 13.35f, 13.8f), m = t >= 10.2f && t < 10.8f ? lip("sc46_scratch", (int)((t - 10.2f) * 30), 18) : 0; act_bob(p, beat, 0.25f);
        act_focus(p, lerp(lerp(0.55f, -0.55f, away), -0.10f, gold), lerp(lerp(0.80f, -0.8f, away), 0.35f, gold), lerp(lerp(0.35f, 0.05f, away), 0.70f, gold), 1); p->browL = p->browR = 0.30f + 0.20f * gold; p->smile = 0.35f + 0.25f * gold; p->head_pitch = 0.18f * gold; lips(p, m, MO_SMILE); p->turn = lerp(0.20f, -0.22f, away);
        p->pawL = PW_HOLD; p->pawR = PW_HOLD; rig_contact(p, 0, p->x - 3.0f, p->y - 9.0f, 1, 1); rig_contact(p, 1, lerp(lerp(p->x + 4.6f, p->x + 2.2f, take), p->x + 11.0f, give), lerp(lerp(p->y - 9.0f, p->y - 5.4f, take), p->y - 12.8f, give), 1, -1); p->blink = bump(t, 11.0f, 0.14f) + bump(t, 14.4f, 0.14f); return;
    }
    {   /* down on one knee; the sheet, to the light; and the breath */
        float kn = k_ease(t, T_KNEEL, T_KNEEL + 0.55f), un = seg(t, T_UNFOLD, T_UNFOLD + 0.35f), up = k_back(t, T_UNFOLD + 0.25f, T_UNFOLD + 0.65f, 1.2f), in = seg(t, 24.0f, 24.27f), say = t >= 24.3f; ca_pose(p, X_FUZZ, Y_STAGE, -0.10f, 0, 0.60f); p->kneel = 0.68f * kn; p->sq = 1 - 0.05f * bump(t, T_KNEEL + 0.42f, 0.28f) + 0.045f * in * !say - 0.02f * say; p->browL = lerp(0.28f, 0.40f, un); p->browR = lerp(0.25f, 0.27f, un); p->lid = 0.12f * un; p->head_tilt = 0.07f * un; p->pawL = p->pawR = PW_HOLD;
        act_focus(p, lerp(-0.10f, -0.10f, un), lerp(0.35f, 0, un), lerp(0.70f, 0.60f, un), 1); p->smile = 0.2f * (1 - un); if (say) { p->mshape = MO_SAY; p->say = SAY_WIDE; p->mouth = 0.68f; } else if (in > 0.1f) act_say(p, SAY_SMALL, 0.5f * in); else p->mshape = MO_FLAT;
        float y = lerp(-15.0f, -18.5f, up); rig_contact(p, 0, lerp(-2.0f, -5.0f, un), y, 1, 1); rig_contact(p, 1, lerp(0.4f, 3.0f, un), y, 1, -1); p->blink = bump(t, 16.1f, 0.13f) + bump(t, 23.55f, 0.13f);
    }
}
static void draw_fuzz(float t) {
    float lit = t < T_BEAD ? flame_h(t < T_FREEZE ? t : T_FREEZE) : 0; Skin k = sk_fuzz(); if (lit > 2.6f) { k.rim = PAL_PAINT(PAINT_HONEY, 2); k.rim_side = t < T_KNEEL ? 1 : 1; } rig_play(&k, fuzz_pose, NULL, t * 30, NULL);
    if (t >= T_UNFOLD) { float un = seg(t, T_UNFOLD, T_UNFOLD + 0.35f); if (un > 0.9f) a4_held_sheet(0); else { float x = (rig_hand_x[0] + rig_hand_x[1]) / 2, y = (rig_hand_y[0] + rig_hand_y[1]) / 2, w = lerp(2.2f, 4.0f, un); wd_quad(x - w, y - 5.0f, x + w, y - 5.0f, x + w, y + 0.4f, x - w, y + 0.4f, PAL_UI_CREAM, PAL_PAINT(PAINT_CARAMEL, 0)); wd_line(x, y - 5, x, y + 0.4f, 0.3f, PAL_PAINT(PAINT_BONE, 0)); rig_grip(0, 0, 0.62f); rig_grip(1, 0, 0.62f); } }
    else if (t > 9.80f && t < 10.52f) { float x = rig_hand_x[1], y = rig_hand_y[1]; wd_blob_ol(x + 0.4f, y - 2.2f, 2.1f, 2.7f, 0, PAL_PAINT(PAINT_SKY, 1), INK, WB_OUT | WB_SHADE); wd_rect(x - 0.4f, y - 6.1f, 1.6f, 1.5f, PAL_UI_CREAM, INK); rig_grip(1, 0, 0.62f); }
}

/* ------------------------------------------------ Sunny, and the metronome */
static const float T_GO = 10.72f, T_BACK = 14.10f; enum { X_POUR = -20 };
static int away(float t) { return t > T_GO && t < T_BACK + 1.25f; }
static void sunny_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm46(f); ca_pose(p, X_SUNNY, Y_STAGE, -0.24f, -0.9f, -0.1f); p->pawL = p->pawR = PW_HOLD; p->plant = 1; float g = G0 > 24 ? seg(t, 32.72f, 32.95f) : 0, take = seg(t, 10.18f, 10.42f) * (t < 11.0f), at = seg(t, 15.7f, 16.6f) * (t < T_FREEZE), nod = bump(t, 1.95f, 0.30f), gone = away(t);
    if (gone) { pose_rest(p, X_SUNNY, Y_STAGE); if (t < 12.5f) act_walk_to(p, f, T_GO * 30, (T_GO + 1.1f) * 30, X_SUNNY, X_POUR, 6); else act_walk_to(p, f, T_BACK * 30, (T_BACK + 1.2f) * 30, X_POUR, X_SUNNY, 6); p->pawL = p->pawR = PW_HOLD; p->armL += 0.15f; p->armR += 0.15f; }
    act_focus(p, lerp(lerp(lerp(-0.45f, -0.62f, take), -0.52f, at), -0.62f, g), lerp(lerp(-0.90f, -0.80f, take), -0.75f, at), lerp(lerp(-0.10f + 0.9f * nod, 0.40f, take), lerp(0.20f, 0.30f, g), at > 0 || g > 0), 1); p->browL = 0.20f + 0.22f * g; p->browR = 0.16f + 0.10f * g; p->head_dy = 0.7f * nod; p->mshape = MO_FLAT; if (t >= T_HYMN && t < T_FREEZE && !gone) act_bob(p, (t - T_HYMN) / BEAT, 0.30f);
    if (gone && t < 12) act_focus(p, -0.70f, -0.90f, -0.25f, 1);
    if (gone && t > 12) {                                          /* the paw still held out; up at the ribs, then at the flame; and back */
        float fl = k_ease(t, 13.62f, 13.80f), wk = seg(t, T_BACK, T_BACK + 0.15f) * (1 - seg(t, T_BACK + 1.0f, T_BACK + 1.2f)); act_focus(p, lerp(lerp(-0.55f, 0.62f, fl), 0.70f, wk), lerp(-0.70f, 0.90f, fl), lerp(-0.70f, 0.12f, fl), 1); p->turn = 0.24f * lerp(-1, 1, fl); p->browL = p->browR = 0.28f + 0.15f * fl; p->smile = 0.45f * fl; p->mshape = fl > 0.5f ? MO_SMILE : MO_FLAT; float o = 1 - seg(t, 13.45f, 13.75f); rig_contact(p, 0, p->x - 6.5f, p->y - 12.0f, o, 1);
    }
    if (!gone) { p->armL = 0.55f; p->armR = 0.5f; } if (take > 0) { rig_contact(p, 0, lerp(p->x - 5, X_FUZZ + 11.2f, take * (1 - seg(t, 10.62f, 10.8f))), lerp(p->y - 8, p->y - 12.0f, take), 1, 1); rig_contact(p, 1, lerp(p->x + 5, p->x - 3.2f, take), lerp(p->y - 8, p->y - 11.2f, take), 1, -1); p->lean = -0.05f * take; }
    p->ear_one[0] = -0.62f * k_back(t, 32.74f, 32.98f, 1.5f) * (G0 > 24);      /* one ear, toward the sheet */
    act_idle(p, f, 12, 0.25f); p->blink = bump(t, 0.9f, 0.13f) + bump(t, 10.6f, 0.13f) + bump(t, 13.56f, 0.12f) + bump(t, 17.0f, 0.13f) + bump(t, 31.9f, 0.13f) + bump(t, 39.0f, 0.13f) + bump(t, 43.8f, 0.13f);
}
static void pet46(float t, float look, float lookd, float s) {
    float n = t >= T_HYMN && t < T_FREEZE ? fmodf(t - T_HYMN, BEAT) : 1, hop = n < 0.16f ? sinf(3.14159265f * n / 0.16f) : 0; Pet q; rig_pet_rest(&q, rig_head_x, rig_top_y + 1.35f - 0.7f * hop, 0.72f * s, t * 30); q.look_x = look; q.look_y = lookd; q.horn = 1; q.mouth = n < 0.13f ? 1 : 0; uint8_t keep = rig_shadow; rig_shadow = 0; rig_pet_draw(&q); rig_shadow = keep;
    if (n < 0.13f && wd_z > 2) for (int k = -1; k <= 1; k++) { float a = -1.57f + k * 0.62f, x = rig_head_x + cosf(a) * 7.2f, y = rig_top_y - 1.5f + sinf(a) * 7.0f; wd_line(x, y, x + cosf(a) * 1.8f, y + sinf(a) * 1.8f, 0.55f, PAL_UI_CREAM); }
}
static void draw_sunny(float t) {
    Skin k = sk_sunny(); k.s = 0.92f; if (t < T_BEAD && flame_h(t) > 2.6f) { k.rim = PAL_PAINT(PAINT_HONEY, 2); k.rim_side = -1; } rig_play(&k, sunny_pose, NULL, t * 30, NULL);
    if (t > 12 && away(t)) { float x = rig_hand_x[1] + 0.3f, y = rig_hand_y[1]; wd_blob_ol(x, y + 0.6f, 2.0f, 2.5f, 0, PAL_PAINT(PAINT_SKY, 1), INK, WB_OUT | WB_SHADE); wd_rect(x - 0.8f, y - 3.1f, 1.6f, 1.5f, PAL_UI_CREAM, INK); rig_grip(1, 0, 0.62f); }
    if (t >= 10.40f && t < 11.0f) { float x = (rig_hand_x[0] + rig_hand_x[1]) / 2, y = rig_hand_y[0]; wd_blob_ol(x + 0.4f, y - 1.8f, 2.1f, 2.7f, 0, PAL_PAINT(PAINT_SKY, 1), INK, WB_OUT | WB_SHADE); wd_rect(x - 0.4f, y - 5.7f, 1.6f, 1.5f, PAL_UI_CREAM, INK); rig_grip(0, 0, 0.62f); rig_grip(1, 0, 0.62f); }
    float down = G0 > 24 ? seg(t, 32.55f, 32.72f) * (1 - seg(t, 33.35f, 33.45f)) : 0; pet46(t, lerp(-0.65f, 0, down), 0.95f * down, 1);
}

/* ------------------------------------------------ the ones who hold it up. stop(k) = when that clock stands still */
static const float ST_NANA = 31.02f, ST_BLOOM = 31.17f, ST_MAYOR = 31.36f;
static float held(float t, float stop, float *amt) { *amt = t < stop ? 1 - 0.0f * stop : 0; return t < stop ? t : stop; }
static void bloom_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float am, t = held(tm46(f), ST_BLOOM, &am), two = k_back(t, 7.05f, 7.25f, 1.4f) * (1 - seg(t, 8.9f, 9.3f)), sure = seg(t, 7.35f, 7.5f) * (1 - seg(t, 8.9f, 9.3f)), m = t >= 7.42f && t < 8.05f ? lip("sc46_scratch", (int)((t - 7.42f) * 30), 19) : 0, c = claps(t, bar(3, 1), 0.01f, NULL) * (1 - two);
    ca_pose(p, X_BLOOM, -3.2f, -0.72f, -0.85f, -0.1f); act_focus(p, lerp(-0.72f, -0.40f, two), lerp(-0.85f, -0.45f, two), lerp(-0.1f, -0.55f, two), 1); p->browL = 0.16f + 0.45f * sure; p->browR = 0.10f + 0.45f * sure; p->lid = 0.15f * (1 - sure); p->armL = 0.5f; p->armR = 0.6f; p->pawR = PW_PALM; p->head_tilt = 0.06f * two;
    if (two > 0.01f) { p->pawR = PW_FIST; rig_contact(p, 1, lerp(p->x + 5, p->x + 9.2f, two), lerp(p->y - 8, p->y - 15.2f, two), 1, -1); } else if (c > 0.01f) { rig_contact(p, 0, p->x - lerp(5, 0.9f, c), p->y - 11, c, 1); rig_contact(p, 1, p->x + lerp(5, 0.9f, c), p->y - 11, c, -1); }
    lips(p, m, MO_FLAT); act_idle(p, t * 30, 21, 0.34f * am); if (G0 > 28) { p->lean += 0.03f * sinf(t * 3.6f + 2); p->head_tilt += 0.05f * sinf(t * 3.6f + 1.4f); } if (t >= T_HYMN && t < T_FREEZE) act_bob(p, (t - T_HYMN) / BEAT, 0.18f); p->blink = am > 0 ? bump(t, 7.3f, 0.10f) + bump(t, 30.2f, 0.13f) : 0;
}
static void draw_bloom(float t) {
    Skin k = sk_bloom(); rig_play(&k, bloom_pose, NULL, t * 30, NULL); float two = k_back(t, 7.05f, 7.25f, 1.4f) * (1 - seg(t, 8.9f, 9.3f)); if (two < 0.5f || t > 9.3f) return; float x = rig_hand_x[1], y = rig_hand_y[1];
    float a = -0.42f, l = 5.0f * c01(two * 2 - 1), c = cosf(a), n = sinf(a), be = fmodf(t - T_HYMN, BEAT), hit = be < 0.14f ? 1 - be / 0.14f : 0; y += 0.5f * hit;
    for (int q = -1; q <= 1; q += 2) wd_tube(x - 0.75f * q * n, y + 0.75f * q * c, x - 0.75f * q * n + c * (l - 0.5f * (q > 0)), y + 0.75f * q * c + n * (l - 0.5f * (q > 0)), 0.98f, 0.86f, INK, PAL_PAINT(PAINT_MINT, 0), PAL_PAINT(PAINT_MINT, 1), PAL_PAINT(PAINT_MINT, 2));
    wd_blob(x, y, 1.7f, 1.5f, 0, PAL_PAINT(PAINT_MINT, 1), 0); if (be < 0.24f && l > 4) for (int k = -2; k <= 2; k++) { float g = a + 0.36f * k, r = 1.8f + 9 * be, u = x + c * l + 0.6f, v = y + n * l; wd_line(u + cosf(g) * r, v + sinf(g) * r, u + cosf(g + 0.22f) * r, v + sinf(g + 0.22f) * r, 0.42f, PAL_UI_CREAM); }
}
static void pip_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm46(f), c = claps(t, bar(1, 1), 0, NULL), on = t >= bar(1, 0) && t < T_FREEZE; ca_pose(p, X_PIP, Y_GROUND, -0.24f, -0.8f, 0); act_focus(p, -0.45f, -0.75f, -0.35f, 1); p->head_pitch = -0.20f; p->ears = 1.0f; p->browL = p->browR = 0.35f; p->mshape = MO_FLAT; p->plant = 1; p->pawL = p->pawR = PW_HOLD;
    if (on) { act_bob(p, (t - T_HYMN) / BEAT, 0.8f); p->browL = p->browR = -0.05f; p->scowl = 0.25f; p->mshape = MO_POUT; p->ears = 1.08f; }      /* counting is serious */
    rig_contact(p, 0, p->x - lerp(4.4f, 0.6f, c), p->y - lerp(4.8f, 6.6f, c), 1, 1); rig_contact(p, 1, p->x + lerp(4.4f, 0.6f, c), p->y - lerp(4.8f, 6.6f, c), 1, -1);
    if (G0 > 24) {                                                /* from one grown-up's face to the next: ears first, then the eyes. Nobody's is moving */
        static const float A[4] = { 31.55f, 31.85f, 32.15f, 60 }, Y[4] = { -0.45f, 0.35f, 0.72f, -0.55f }, L[4] = { -0.75f, 0.55f, 0.95f, -0.9f }, U[4] = { -0.35f, -0.75f, -0.45f, -0.5f }; float y = Y[0], l = L[0], u = U[0], e = 0; for (int k = 0; k < 3; k++) { float a = k_back(t, A[k] + 0.03f, A[k] + 0.17f, 1.3f), b = k_back(t, A[k] - 0.03f, A[k] + 0.09f, 1.8f); y = lerp(y, Y[k + 1], a); l = lerp(l, L[k + 1], a); u = lerp(u, U[k + 1], a); e = lerp(e, L[k + 1], b); }
        act_focus(p, y, l, u, 1); p->turn = 0.24f * y; p->head_tilt = 0.10f * e; p->ears = 1.10f; p->ear_one[0] = p->ear_one[1] = 0.42f * e; p->browL = p->browR = 0.55f; p->mshape = MO_O; p->mouth = 0.12f; rig_contact(p, 0, p->x - 2.0f, p->y - 5.2f, 1, 1); rig_contact(p, 1, p->x + 1.4f, p->y - 5.4f, 1, -1);
    }
    act_idle(p, f, 21, 0.12f); p->blink = bump(t, 32.12f, 0.10f) + bump(t, 30.45f, 0.12f) + bump(t, 1.5f, 0.12f);
}
static void draw_pip(float t) {
    Skin k = gn_pip_skin(); sp_save(); rig_play(&k, pip_pose, NULL, t * 30, NULL); float hx = rig_head_x, hy = rig_head_y; sp_only(0, 0, 0, 0); nf_wax(hx + 4.3f, hy - 3.7f, k.s, -0.42f); rig_play(&k, pip_pose, NULL, t * 30, NULL);
    sp_flops(rig_body_x - 4.2f, rig_body_y + 1.1f, 0.62f, -0.95f, 1, 0.3f * sinf((t < T_FREEZE ? t : T_FREEZE) * 7.3f), -1, 0); for (int h = 0; h < 2; h++) wd_blob_ol(rig_hand_x[h], rig_hand_y[h], 1.1f, 1.05f, 0, PAL_WHITE, INK, WB_OUT | WB_SHADE);
    float hit; claps(t, bar(1, 1), 0, &hit); if (hit >= 0 && hit < 0.12f && wd_z > 2) for (int q = -1; q <= 1; q += 2) for (int j = 0; j < 2; j++) { float a = -1.57f + q * (0.5f + 0.55f * j), x = rig_hand_x[0] + 0.6f, y = rig_hand_y[0]; wd_line(x + cosf(a) * 2.6f, y + sinf(a) * 2.4f, x + cosf(a) * (3.4f + hit * 9), y + sinf(a) * (3.2f + hit * 9), 0.45f, PAL_UI_CREAM); }
}
static void nana_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float am, t = held(tm46(f), ST_NANA, &am), see = seg(t, bar(1, 1.6f), bar(1, 2.1f)) * (1 - seg(t, bar(2, 0.3f), bar(2, 0.9f))), c = claps(t, bar(1, 3), 0.03f, NULL), on = seg(t, bar(1, 2.2f), bar(1, 3)); ca_pose(p, X_NANA, Y_GROUND, -0.24f, -0.8f, 0); act_focus(p, lerp(-0.45f, -0.55f, see), lerp(-0.80f, -0.95f, see), lerp(-0.1f, 0.85f, see), 1); p->head_pitch = 0.25f * see; p->armL = 0.55f; p->armR = 0.61f; p->elbL = -0.55f; p->elbR = -0.6f; p->pawL = p->pawR = PW_PALM; p->browL = 0.19f + 0.2f * on; p->browR = 0.14f + 0.2f * on; p->mshape = on > 0.5f && t < T_FREEZE ? MO_SMILE : MO_FLAT; p->smile = 0.3f * on * (t < T_FREEZE);
    if (c > 0.01f) { rig_contact(p, 0, p->x - lerp(6, 0.9f, c), p->y - lerp(9, 12, c), c, 1); rig_contact(p, 1, p->x + lerp(6, 0.9f, c), p->y - lerp(9, 12, c), c, -1); } if (on > 0 && t < T_FREEZE) act_bob(p, (t - T_HYMN) / BEAT, 0.35f); act_idle(p, t * 30, 4, 0.30f * am); if (G0 > 28) { p->lean += 0.03f * sinf(t * 4.1f); p->head_tilt += 0.05f * sinf(t * 4.1f - 0.6f); } p->blink = am > 0 ? bump(t, bar(1, 1.5f), 0.13f) + bump(t, 30.3f, 0.12f) : 0;
}
/* the Mayor, off to one side, sitting; the clipboard flat on his knees. He does not look up from it. Not once */
static void mayor46(float t0) {
    float am, t = held(t0, ST_MAYOR, &am), m = 0; if (t0 < ST_MAYOR) { if (t0 >= T_FATHER && t0 < T_FATHER + 0.62f) m = lip("sc46_scratch", (int)((t0 - T_FATHER) * 30), 19) * 0.7f; if (t0 >= T_NAMES && t0 < T_NAMES + 2.35f) m = lip("sc46_scratch", (int)((t0 - T_NAMES) * 30), 70) * 0.75f; if (t0 >= T_EVER && t0 < T_EVER + 0.7f) m = lip("sc46_scratch", (int)((t0 - T_EVER) * 30), 21) * 0.7f; }
    Mayor y; mayor_default(&y, X_MAYOR, 4, 0.90f, t * 30); y.flip = -1; y.squash = 0.84f + 0.018f * sinf(t * 1.9f) * (1 - seg(t, 30.9f, 31.0f)) + 0.045f * seg(t, 30.95f, ST_MAYOR); y.look_y = 0.90f; y.look_x = -0.2f; y.head_dy = 0.5f + 0.35f * m; y.expr = t0 >= T_FATHER ? MX_BLANK : MX_NEUTRAL; y.brow_up = 0; y.flutter = 0; y.fan = 0.18f; y.still = t0 >= T_FATHER ? 1 : 0; y.armL = y.armR = 0.8f; y.mouth = m; y.blink = am > 0 ? bump(t, 25.9f, 0.16f) + bump(t, 28.72f, 0.18f) : 0;
    pa_hay(X_MAYOR + 1, 4.6f); mayor_near_hand(&y, 95, -10, NULL, NULL); mayor_far_hand(&y, 102, -10, NULL, NULL); mayor_draw(&y);
    wd_quad(93.2f, -12.4f, 104.4f, -12.0f, 105.4f, -5.2f, 92.4f, -5.6f, PAL_PAINT(PAINT_CARAMEL, 1), INK); wd_quad(94.6f, -11.3f, 103.0f, -11.0f, 103.7f, -6.3f, 94.0f, -6.6f, PAL_UI_CREAM, 0); wd_rect(97.2f, -12.9f, 3.4f, 1.3f, PAL_PAINT(PAINT_SILVER, 1), INK); for (int k = 0; k < 3; k++) wd_line(95.4f, -10.0f + k * 1.3f, 101.6f - k, -9.9f + k * 1.3f, 0.25f, PAL_PAINT(PAINT_NAVY, 1));
}
static void floor46(float t) {
    ca_stage(t < T_FREEZE ? t : T_FREEZE); lamp_light(t); for (int i = 0; i < 3; i++) wd_rect(20 + i * 7, -10 + i * 3.4f, 40 - i * 7, 3.4f, PAL_PAINT(PAINT_SILVER, i & 1), PAL_PAINT(PAINT_CHARCOAL, 1));
}
static void tray46(float t) { ca_tray(); for (int k = 0; k < 3; k++) ca_candle(-7 + k * 7, -18, t < T_FREEZE ? t : T_FREEZE, 0, -1); flame46(t, wd_z); }
static void small_ones(float t) {                                 /* the front row, seen over their hats */
    int keep = rig_lod; rig_lod = 0; for (int i = 0; i < 10; i++) { float am, s = held(t, 30.2f + 0.033f * i, &am), c = claps(s, bar(2, 1), 0.033f * abs(i - 7), NULL); Skin k = pa_citizen(i); k.s = 0.58f; Pose g; ca_pose(&g, -85 + 19 * i, 36, -0.12f, -0.45f, -0.4f); g.armL = 0.44f + 0.6f * c; g.armR = 0.55f + 0.62f * c; g.elbL = -0.45f; g.elbR = -0.44f; g.browL = 0.17f + 0.05f * (i % 3); g.browR = 0.12f; act_idle(&g, s * 30, 7 + i * 9, 0.7f * am); if (t >= bar(2, 0) && t < T_FREEZE) act_bob(&g, (t - T_HYMN) / BEAT, 0.5f); g.blink = 0; rig_draw(&k, &g, NULL, s * 30); }
    rig_lod = keep; pa_reset();
}
enum { W_ROW = 1, W_NOFUZZ = 2 };
static void all46(float t, int o) {
    pa_reset(); floor46(t); float wet = seg(t, T_POUR, T_POUR2 + 0.1f), sh = bump(t, 13.24f, 0.42f); waves(t); ribs(t, wet, sh); if (away(t)) { draw_sunny(t); pa_reset(); } draw_fuzz(t); tray46(t); if (!away(t)) draw_sunny(t); draw_bloom(t); draw_pip(t); Skin k = sk_nana(); rig_play(&k, nana_pose, NULL, t * 30, NULL); mayor46(t); if (o & W_ROW) small_ones(t); pa_reset();
}
/* ------------------------------------------------ from the stage: the crowd that would not join in at 2-06 */
enum { C_N = 12 };
static const uint8_t C_WHO[C_N] = { 18, 3, 21, 30, 12, 7, 2, 22, 32, 20, 29, 15 };
static const float C_X[C_N] = { -46, -27, -8, 11, 30, 49, -56, -37, -18, 1, 20, 40 };
static float c_y(int i) { return i < 6 ? 22.0f : 8.0f; }
static float c_late(int i) { return 0.034f * (C_X[i] + 56) / 19 * 1.25f + (i >= 6 ? 0.02f : 0); }
static int COLD;
static void crowd_pose(float f, Pose *p, void *ctx) {
    int i = *(int *)ctx; float am, t = held(tm46(f), 30.36f + 0.030f * i, &am), c = claps(t, bar(2, 1), c_late(i), NULL); pose_rest(p, C_X[i], c_y(i)); p->plant = 1; float g = C_X[i] < 0 ? 0.35f : -0.3f; act_focus(p, g, g * 1.8f, -0.55f, 1); p->head_pitch = -0.18f; p->mshape = MO_FLAT; p->browL = p->browR = 0.25f; p->armL = 0.55f; p->armR = 0.55f;
    if (t < T_FREEZE) { act_bob(p, (t - T_HYMN) / BEAT, 0.7f); float in = seg(t, bar(2, 0.6f) + c_late(i), bar(2, 1.1f) + c_late(i)); p->mshape = in > 0.5f ? MO_SMILE : MO_FLAT; p->smile = 0.45f * in; p->browL = p->browR = 0.25f + 0.25f * in; }
    float w = t < T_FREEZE ? seg(t, bar(2, 0.55f) + c_late(i), bar(2, 0.8f) + c_late(i)) : 1; if (t >= T_FREEZE) c = 0.35f + 0.1f * (i % 3);
    rig_contact(p, 0, p->x - lerp(5.6f, 0.8f, c), p->y - lerp(9.6f, 12.4f, c), w, 1); rig_contact(p, 1, p->x + lerp(5.6f, 0.8f, c), p->y - lerp(9.6f, 12.4f, c), w, -1); p->pawL = p->pawR = PW_HOLD; if (t >= T_FREEZE) { p->lean += 0.05f * sinf(t * 4.6f + i * 1.9f); p->head_tilt += 0.09f * sinf(t * 5.4f + i * 2.7f); p->look_x += 0.3f * sinf(t * 3.1f + i); p->blink = i == 4 ? 0.55f : 0; } else { act_idle(p, t * 30, 31 + i * 7, 0.2f * am); p->blink = 0; }
}
static uint8_t DIM46[TH][TW];
static void dim46(int on, int n) { if (on) { memcpy(DIM46, tk_fb, sizeof DIM46); return; } for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) if (tk_fb[j][i] != DIM46[j][i]) for (int k = 0; k < n; k++) tk_fb[j][i] = wd_dk(tk_fb[j][i]); }
static void crowd(float t, int a, int b) {
    for (int i = a; i < b; i++) { Skin k = sk_citizen(C_WHO[i]); k.s = i < 6 ? 0.98f : 0.86f; if (i < 6) { k.rim = COLD ? PAL_PAINT(PAINT_COBALT, 1) : PAL_PAINT(PAINT_HONEY, 1); k.rim_side = C_X[i] < 0 ? 1 : -1; } rig_shadow = PAL_PAINT(PAINT_JET, 0); rig_play(&k, crowd_pose, &i, t * 30, NULL);
        float hit; claps(t, bar(2, 1), c_late(i), &hit); if (hit >= 0 && hit < 0.10f && t < T_FREEZE) for (int q = -1; q <= 1; q += 2) for (int j = 0; j < 2; j++) { float an = -1.57f + q * (0.45f + 0.6f * j), x = C_X[i], y = c_y(i) - 12.4f * k.s; wd_line(x + cosf(an) * 3.6f, y + sinf(an) * 3.2f, x + cosf(an) * (4.8f + hit * 14), y + sinf(an) * (4.4f + hit * 14), 0.62f, PAL_UI_CREAM); } }
}
SHOT(e_crowd, { wd_cam(-3, -4.0f, 2.05f); pa_reset(); COLD = 0; dk_fair(ta, -999); dk_string(ta); dim46(1, 0); crowd(ta, 6, C_N); dim46(0, 1); nf_halo(-3, 30, 20, 62, PAL_RAMP(RAMP_WOOD, 2), 0.6f); crowd(ta, 0, 6); pa_reset(); words(ta); beeps(ta); })

/* ------------------------------------------------ the water, close: a paw, a thin thread, the ribs one after the other */
static void arm46(float x, float y, float sx, float sy, float a, int hold) {      /* a blue sleeve from the right edge and the paw at its end. Close-up units (pixels) */
    const uint8_t fur = PAL_PAINT(PAINT_BONE, 2), cl = PAL_PAINT(PAINT_SKY, 1), dk = PAL_PAINT(PAINT_SKY, 0); float ex = lerp(x, sx, 0.30f), ey = lerp(y, sy, 0.30f);
    wd_tube(ex, ey, sx, sy, 15, 24, INK, dk, cl, PAL_PAINT(PAINT_SKY, 2)); wd_blob_ol(ex, ey, 9, 16, atan2f(sy - y, sx - x), PAL_WHITE, INK, WB_OUT | WB_SHADE); wd_tube(x, y, ex, ey, 12, 11.5f, INK, PAL_PAINT(PAINT_BONE, 1), fur, PAL_WHITE); (void)a; (void)hold;
}
static void cup46(float x, float y, float tip, float fill, float t) {              /* the paw, hollow, seen from the side; tip = how far it has turned over */
    const uint8_t fur = PAL_PAINT(PAINT_BONE, 2), sh = PAL_PAINT(PAINT_BONE, 1); float c = cosf(-tip), s = sinf(-tip);
#define CU(a, b) (x + (a) * c - (b) * s), (y + (a) * s + (b) * c)
    wd_blob_ol(CU(6, 6), 19, 14, -tip, fur, INK, WB_OUT | WB_SHADE);
    if (fill > 0.02f) { wd_blob_ol(CU(-1, -3), 14.5f * (0.5f + 0.5f * fill), 4.4f, -tip * 0.4f, PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_COBALT, 1), 0); wd_blob(CU(-4, -4), 6 * fill, 1.5f, -tip * 0.4f, PAL_PAINT(PAINT_SKY, 2), 0); if (((int)(t * 15)) & 1) wd_blob(CU(3, -3.4f), 2.4f * fill, 0.9f, 0, PAL_WHITE, 0); }
    wd_blob_ol(CU(-12, 3), 7, 8.5f, -tip - 0.3f, fur, INK, WB_OUT); wd_blob_ol(CU(-6, 8), 8.5f, 7, -tip, fur, INK, WB_OUT); wd_blob_ol(CU(4, 9), 9, 7.5f, -tip, fur, INK, WB_OUT); wd_blob(CU(3, 10), 12, 6.5f, -tip, fur, 0); wd_blob(CU(-9, 6.5f), 6, 4.5f, -tip, fur, 0); wd_blob(CU(6, 14), 11, 3.2f, -tip, sh, 0); wd_blob_ol(CU(17, -5), 6, 8, -tip + 0.5f, fur, INK, WB_OUT | WB_SHADE);
#undef CU
}
static float RIBY(int i) { return 72 + i * 21.0f; }
static float rib_w(int i) { return 62 - fabsf(i - 2.0f) * 5; }
static void close_ribs(float t) {
    float wet = (t - T_POUR - 0.10f) / (T_POUR2 - T_POUR), sh = bump(t, 12.76f, 0.44f); const float X = 74; static const uint8_t N[4] = { PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_CHOCOLATE, 0), PAL_PAINT(PAINT_CHOCOLATE, 0) }; tk_vgrad(0, 0, TW, TH, N, 4); wd_cam(120, 80, 1);
    for (int k = 0; k < 9; k++) { float a = k * 0.7f + t * (1.3f + 0.2f * (k % 3)), r = 58 + 9 * sinf(t * 3 + k * 2.1f); wd_blob(X + cosf(a) * r, 106 + sinf(a) * r * 0.92f, 17, 21, a, PAL_PAINT(PAINT_GRAPE, wet > 0.75f ? 0 : 1), 0); }      /* what is in there; it goes one shade down */
    wd_blob(X, 106, 55, 70, 0, PAL_PAINT(PAINT_GRAPE, 0), 0); wd_tube(X, 34, X, 164, 7, 7, INK, PAL_PAINT(PAINT_BONE, 0), PAL_PAINT(PAINT_BONE, 1), PAL_PAINT(PAINT_BONE, 2));
    float bt = (t - T_HYMN - 0.06f) / BEAT; int kb = (int)floorf(bt); float ph = bt - kb;
    for (int i = 0; i < 5; i++) {
        float on = c01(wet * 5.2f - i), y = RIBY(i) + sh * 2.6f * sinf(t * 74 + i * 1.7f), x = X + sh * 3.4f * sinf(t * 61 + i * 2.3f) * (i & 1 ? 1 : -1), w = rib_w(i); int miss = kb == 24, lit = kb % 5 == i && ph < 0.42f && !miss; if (miss && i == 2) y += 5.0f * sinf(3.14159f * c01(ph * 1.3f));
        wd_rect(x - w, y - 7, 2 * w, 14, PAL_PAINT(PAINT_BONE, 2), INK); wd_blob_ol(x - w, y, 6, 7.6f, 0, PAL_PAINT(PAINT_BONE, 2), INK, WB_OUT); wd_blob_ol(x + w, y, 6, 7.6f, 0, PAL_PAINT(PAINT_BONE, 2), INK, WB_OUT); wd_rect(x - w + 1, y - 6.4f, 2 * w - 2, 12.8f, PAL_PAINT(PAINT_BONE, 2), 0); wd_rect(x - w, y + 2.6f, 2 * w, 3.8f, PAL_PAINT(PAINT_BONE, 1), 0);
        uint8_t g = on > 0.5f ? PAL_PAINT(PAINT_LAVENDER, 0) : PAL_PAINT(PAINT_LAVENDER, lit ? 2 : 1), g2 = on > 0.5f ? PAL_PAINT(PAINT_GRAPE, 2) : PAL_PAINT(PAINT_LAVENDER, 2); wd_blob(x, y - 0.4f, w * 0.86f, 3.6f, 0, g, 0); wd_blob(x, y - 1.2f, w * 0.60f, 1.5f, 0, g2, 0); if (lit && on < 0.5f) wd_blob(x, y - 1, w * 0.36f, 1.3f, 0, PAL_UI_CREAM, 0);
        if (on > 0) {                                              /* wet: a shine along the top edge, and drops that hang from the lower one */
            float a = c01(on * 1.6f); wd_blob(x + 30 - 34 * a, y - 6.2f, 36 * a + 5, 1.7f, 0, PAL_PAINT(PAINT_SKY, 1), 0); wd_blob(x + 28 - 34 * a, y - 6.8f, 24 * a + 2, 0.8f, 0, PAL_WHITE, 0);
            for (int k = 0; k < 4; k++) { float q = t * 1.4f + k * 0.27f + i * 0.4f, u = q - floorf(q), dx = x + 40 - k * 27 - i * 5; if (t < T_POUR + 0.2f + 0.12f * i) continue; wd_blob(dx, y + 8 + 11 * u * u, 1.3f, 1.9f + u, 0, PAL_PAINT(PAINT_SKY, 1), 0); wd_blob(dx - 0.4f, y + 7.4f + 11 * u * u, 0.6f, 0.8f, 0, PAL_WHITE, 0); }
        }
    }
    for (int k = 0; k < 8; k++) {                                 /* steam: soft rounds that climb, sway and thin out */
        float t0 = T_POUR + 0.16f + k * 0.12f, d = t - t0; if (d < 0 || d > 1.0f) continue; float x0 = X + 40 - (k * 37) % 88, y0 = RIBY(k % 4) - 9;
        for (int j = 0; j < 4; j++) { float u = d - j * 0.09f; if (u < 0) continue; float r = 3.0f + 10 * u - j * 0.6f; if (r < 1) continue; nf_halo(x0 + 6 * sinf(u * 5.5f + k * 1.7f) * (0.4f + u), y0 - 62 * u * (1 - 0.28f * u), r * 0.45f, r, u < 0.5f ? PAL_PAINT(PAINT_SILVER, 2) : PAL_PAINT(PAINT_LAVENDER, 1), 1.0f - 0.85f * u); }
    }
}
static void pour46(float t) {
    close_ribs(t); float in = k_back(t, 11.02f, 11.24f, 1.1f), up = seg(t, 11.62f, 11.90f), out = seg(t, 12.92f, 13.2f), tip = 0.95f * k_ease(t, T_POUR - 0.10f, T_POUR + 0.18f) * (1 - seg(t, T_POUR2 + 0.02f, T_POUR2 + 0.2f)), fill = seg(t, 11.24f, 11.62f) * (1 - seg(t, T_POUR + 0.02f, T_POUR2));
    float px = lerp(lerp(280, 168, in), 122, up) + 26 * out, py = lerp(lerp(86, 74, in), 34, up) + 2.0f * bump(t, 11.24f, 0.2f) - 5 * out, fx = lerp(290, 194, k_back(t, 11.0f, 11.2f, 1.1f)) + 110 * seg(t, 11.70f, 11.98f), fy = 28 + 10 * seg(t, 11.70f, 11.98f);
    if (t > T_POUR && t < T_POUR2 + 0.16f) {                      /* twenty-one frames of water: from the edge of the paw to the first rib, gently */
        float a = c01((t - T_POUR) / 0.12f), b = c01((t - T_POUR2) / 0.14f), x0 = px - 18, y0 = py + 8, x1 = 96, y1 = RIBY(0) - 6, w = 5.2f * (1 - b * 0.7f); for (int k = 0; k < 10; k++) { float u = k / 10.0f, v = (k + 1) / 10.0f; if (v > a || u < b) continue; float xa = lerp(x0, x1, u * (2 - u)), xb = lerp(x0, x1, v * (2 - v)), ya = lerp(y0, y1, u * u), yb = lerp(y0, y1, v * v), ww = w * (1 - 0.35f * u) + 0.5f * sinf(t * 40 + k); wd_line(xa, ya, xb, yb, ww + 2, PAL_PAINT(PAINT_COBALT, 1)); } for (int k = 0; k < 10; k++) { float u = k / 10.0f, v = (k + 1) / 10.0f; if (v > a || u < b) continue; float xa = lerp(x0, x1, u * (2 - u)), xb = lerp(x0, x1, v * (2 - v)), ya = lerp(y0, y1, u * u), yb = lerp(y0, y1, v * v), ww = w * (1 - 0.35f * u); wd_line(xa, ya, xb, yb, ww, PAL_PAINT(PAINT_SKY, 1)); wd_line(xa - 0.8f, ya, xb - 0.8f, yb, ww * 0.35f, ((k + (int)(t * 30)) % 4) ? PAL_PAINT(PAINT_SKY, 2) : PAL_WHITE); }
        if (a >= 1) for (int k = 0; k < 5; k++) { float q = fmodf(t * 5.5f + k * 0.37f, 1), d = (k - 2) * 5.5f; wd_blob(x1 + d * (0.6f + q), y1 - 7 * sinf(3.14f * q), 1.2f, 1.2f, 0, k & 1 ? PAL_WHITE : PAL_PAINT(PAINT_SKY, 2), 0); }
    }
    if (px < 262) { arm46(px + 14, py + 7, 262, py + 58, 0, 0); cup46(px, py, tip, fill, t); }
    if (fx < 264) {                                               /* the flask, in the other paw, tipped over the hollow */
        float ti = -1.95f * seg(t, 11.12f, 11.26f) * (1 - seg(t, 11.60f, 11.74f)), c = cosf(ti), s = sinf(ti);
#define FL(a, b) (fx + (a) * c - (b) * s), (fy + (a) * s + (b) * c)
        float mx = fx + 19 * s, my = fy - 19 * c; if (t > 11.24f && t < 11.64f) { float e = c01((t - 11.24f) / 0.08f); wd_line(mx, my, mx - 2, lerp(my, py - 3, e), 3.4f, PAL_PAINT(PAINT_COBALT, 1)); wd_line(mx, my, mx - 2, lerp(my, py - 3, e), 2.0f, PAL_PAINT(PAINT_SKY, 2)); }
        wd_quad(FL(-5, -18), FL(5, -18), FL(5, -9), FL(-5, -9), PAL_UI_CREAM, INK); wd_blob_ol(FL(0, 4), 13, 15, ti, PAL_PAINT(PAINT_SKY, 1), INK, WB_OUT | WB_SHADE); wd_blob(FL(-4, 0), 3, 5.5f, ti, PAL_PAINT(PAINT_SKY, 2), 0);
        arm46(fx + 17, fy + 6, 274, fy + 26, 0, 1); wd_blob_ol(fx + 9, fy + 5, 11, 9.5f, -0.2f, PAL_PAINT(PAINT_BONE, 2), INK, WB_OUT | WB_SHADE); wd_blob_ol(fx + 1, fy + 1, 4.6f, 4.2f, 0, PAL_PAINT(PAINT_BONE, 2), INK, WB_OUT); wd_blob_ol(fx + 1, fy + 9, 4.6f, 4.2f, 0, PAL_PAINT(PAINT_BONE, 2), INK, WB_OUT);
#undef FL
    }
}
SHOT(i_pour, { pour46(ta); beeps(ta); })

/* ------------------------------------------------ the sheet of SC45, over his shoulder, in the light of one candle */
static const char *const ROW46[6] = { "Nox: bone soup (2 bowls)", "Giggs: cupcakes", "Charlotte: cookies (sorry)", "Fuzz: hugs", "Bonejangles: music", "Clinker: a poem (will rate yours)" };
static void sheet46(float t) {
    static const uint8_t N[4] = { PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_CHOCOLATE, 0), PAL_PAINT(PAINT_CHOCOLATE, 0) }; tk_vgrad(0, 0, TW, TH, N, 4); wd_cam(120, 80, 1); int fl = (int)(tk_hash((uint32_t)(t * 9) * 13u + 5) % 3), up = (int)(30 * k_ease(t, 22.14f, 22.56f) + 0.5f); const int X1 = 208;
    nf_halo(225, 44, 16, 74, PAL_RAMP(RAMP_WOOD, 2), 0.9f); tk_rect(0, 0, X1, TH, PAL_UI_CREAM); nf_halo(216, 46, 30 + fl, 120 + fl * 3, PAL_PAINT(PAINT_LEMON, 2), 0.95f);
    static const uint8_t B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };                    /* away from the flame the paper goes warm, then dim */
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) { if (i >= X1) { if (tk_fb[j][i] == PAL_PAINT(PAINT_LEMON, 2)) tk_fb[j][i] = PAL_RAMP(RAMP_WOOD, 2); continue; } float d = sqrtf((i - 216.0f) * (i - 216.0f) + (j - 46.0f) * (j - 46.0f) * 1.25f), v = (d - 124 - fl * 2) / 80; if (v * 16 > B[(j & 3) * 4 + (i & 3)] + 0.5f) tk_fb[j][i] = PAL_PAINT(PAINT_BONE, 1); }
    wd_rect(X1 - 1, -20, 1.6f, 200, PAL_PAINT(PAINT_CARAMEL, 0), 0);
    int y0 = 17 - up; tk_text(24, y0, "MIDSUMMER MINGLE", PAL_PAINT(PAINT_MAGENTA, 0), 1); tk_text(24, y0 + 10, "WHO'S BRINGING WHAT?", PAL_PAINT(PAINT_MAGENTA, 0), 1);
    for (int i = 0; i < 6; i++) { int y = y0 + 28 + i * 23; tk_text(5, y, ROW46[i], PAL_PAINT(PAINT_NAVY, 1), 1); tk_line(3, y + 10, 203, y + 10, PAL_PAINT(PAINT_SKY, 1)); if (i == 1) { tk_tri(102, y, 134, y, 134, y + 9, PAL_PAINT(PAINT_BONE, 1)); tk_line(102, y, 134, y + 9, PAL_PAINT(PAINT_BONE, 0)); } }
    /* the candle he holds it up to */
    wd_rect(216, 82, 20, 90, PAL_UI_CREAM, INK); wd_rect(216.6f, 82, 5, 90, PAL_PAINT(PAINT_BONE, 1), 0); wd_blob_ol(226, 82, 10, 3, 0, PAL_WHITE, INK, 0); wd_blob_ol(232, 91, 2.4f, 8, 0, PAL_UI_CREAM, INK, WB_OUT); wd_line(226, 82, 226.4f, 73, 1.6f, INK); float le = 0.06f * sinf(t * 17) + 0.05f * sinf(t * 29), h = 38 + fl * 1.5f, cx = 226 + le * 18;
    wd_blob_ol(cx, 58, 9.5f, h * 0.5f, le, PAL_PAINT(PAINT_HONEY, 1), PAL_PAINT(PAINT_TANGERINE, 0), 0); wd_tri(cx - 7.5f, 50, cx + 7.5f, 50, 226 + le * 70, 22 - fl, PAL_PAINT(PAINT_HONEY, 1)); wd_blob(cx, 62, 6.2f, 13, le, PAL_PAINT(PAINT_LEMON, 1), 0); wd_blob(cx, 66, 3.4f, 7.5f, le, PAL_WHITE, 0);
    /* the finger: down the names, a rest at the folded corner, a tap on his own; and on the last line it lies flat, over the name */
    static const float A[6] = { 17.92f, 18.95f, 19.80f, 20.55f, 21.20f, 21.96f }, FX[7] = { 250, 35, 106, 69, 39, 81, 5 }, FY[7] = { 0, 0, 1, 2, 3, 4, 5 }; float x = FX[0], y = 210, press = 0, flat = k_ease(t, 21.96f, 22.14f); for (int k = 0; k < 6; k++) { float e = k_ease(t, A[k], A[k] + (k == 0 ? 0.32f : k == 5 ? 0.18f : 0.26f)), ty = y0 + 28 + FY[k + 1] * 23 + (k == 5 ? 4.5f : 8.5f); y = lerp(y, ty, e) - (k ? 3.0f * sinf(3.14159f * e) * (e > 0 && e < 1) : 0); x = lerp(x, FX[k + 1], e); press = fmaxf(press, bump(t, A[k] + (k == 0 ? 0.30f : k == 5 ? 0.55f : 0.24f), 0.14f)); }
    y -= 2.4f * bump(t, 20.92f, 0.16f); float a = lerp(0.42f, 0.07f, flat), c = cosf(a), s = sinf(a); const uint8_t fu = PAL_PAINT(PAINT_CARAMEL, 1), hi = PAL_PAINT(PAINT_CARAMEL, 2), dk = PAL_PAINT(PAINT_CARAMEL, 0);
#define PW(u, v) (x + (u) * c - (v) * s), (y + (u) * s + (v) * c)
    float sx = 3.0f - 1.6f * press; for (int j = 0; j < TH; j++) for (int i = 0; i < X1; i++) { float u = (i - x - sx) * c + (j - y - sx) * s, v = -(i - x - sx) * s + (j - y - sx) * c; int in = (u > -4 && u < 30 && fabsf(v) < 5.6f) || (u >= 26 && (u - 46) * (u - 46) / 700 + v * v / 260 < 1) || (u > 50 && fabsf(v) < 13 + (u - 50) * 0.08f); if (in && (tk_fb[j][i] == PAL_UI_CREAM || tk_fb[j][i] == PAL_PAINT(PAINT_LEMON, 2))) tk_fb[j][i] = PAL_PAINT(PAINT_BONE, 1); }
    wd_tube(PW(58, 2), PW(290, 6), 14, 32, INK, PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_JET, 1), PAL_PAINT(PAINT_CHARCOAL, 1)); wd_blob_ol(PW(62, 2), 6, 15, a, PAL_WHITE, INK, WB_OUT | WB_SHADE); wd_blob_ol(PW(44, 2), 20, 14.5f, a, fu, INK, WB_OUT | WB_SHADE); for (int k = 2; k >= 0; k--) wd_blob_ol(PW(29 + k * 1.5f, 3.5f + k * 5.4f), 7, 4.3f, a, fu, INK, WB_OUT | WB_SHADE);
    wd_tube(PW(2, 0), PW(34, -4 + 3 * flat), 4.7f + 0.8f * flat, 6.2f, INK, dk, fu, hi); wd_blob(PW(40, -2), 14, 9, a, fu, 0); wd_blob(PW(36, -7), 10, 2.4f, a - 0.1f, hi, 0); wd_blob_ol(PW(35, -10), 9, 4.6f, a - 0.55f, fu, INK, WB_OUT | WB_SHADE); wd_blob(PW(41, -7), 6, 4, a, fu, 0); wd_blob_ol(PW(0.5f, -0.6f), 2.6f, 2.2f, a, PAL_PAINT(PAINT_CHOCOLATE, 1), INK, 0);
#undef PW
}
SHOT(l_sheet, { sheet46(ta); beeps(ta); })

/* ------------------------------------------------ the flame, alone with the paper it was lighting */
static void bead_state(float t, int g) {
    float d = k_ease(t, T_BEAD, T_BEAD + 26 / 30.0f); static const uint8_t N[4] = { PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_CHOCOLATE, 0) }; tk_vgrad(0, 0, TW, TH, N, 4); wd_cam(4.6f, -24.6f, 9);
    nf_halo(FLX, FLY - 2, 5 * (1 - d) + 0.5f, 15 * (1 - d) + 2, g == 2 ? PAL_PAINT(PAINT_NAVY, 1) : PAL_RAMP(RAMP_WOOD, 2), 0.95f); if (g < 2) nf_halo(FLX, FLY - 2, 2.5f * (1 - d), 8 * (1 - d), PAL_RAMP(RAMP_WOOD, 3), 0.8f);
    static const uint8_t P[3] = { PAL_UI_CREAM, PAL_PAINT(PAINT_BONE, 0), PAL_PAINT(PAINT_NAVY, 2) }, L[3] = { PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_LAVENDER, 0), PAL_PAINT(PAINT_NAVY, 1) }, W[3] = { PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_NAVY, 0) }, F[3] = { PAL_PAINT(PAINT_CARAMEL, 1), PAL_PAINT(PAINT_CARAMEL, 0), PAL_PAINT(PAINT_CHOCOLATE, 0) };
    wd_quad(-9.4f, -36, 2.6f, -36, 2.9f, -20.4f, -9.1f, -19.8f, P[g], INK); for (int k = 0; k < 6; k++) { float y = -33.4f + k * 2.3f; wd_rect(-9.2f, y + 0.9f, 11.6f, 0.14f, L[g], 0); if (k < 5) for (int j = 0; j < 6 - (k * 5) % 4; j++) wd_rect(-8.4f + j * 1.35f, y - 0.25f, 0.95f, 0.55f, W[g], 0); }
    wd_blob_ol(1.6f, -20.2f, 2.5f, 2.0f, -0.15f, F[g], INK, WB_OUT | (g < 2 ? WB_SHADE : 0)); wd_blob_ol(0.4f, -21.6f, 1.2f, 0.95f, -0.3f, F[g], INK, WB_OUT); wd_blob_ol(-7.6f, -20.0f, 2.5f, 2.0f, 0.1f, F[g], INK, WB_OUT | (g < 2 ? WB_SHADE : 0));
    static const uint8_t T[3] = { PAL_PAINT(PAINT_TANGERINE, 0), PAL_PAINT(PAINT_RUST, 0), PAL_PAINT(PAINT_CHOCOLATE, 0) }, C[3] = { PAL_UI_CREAM, PAL_PAINT(PAINT_BONE, 1), PAL_PAINT(PAINT_LAVENDER, 0) }, K[3] = { PAL_PAINT(PAINT_BONE, 1), PAL_PAINT(PAINT_BONE, 0), PAL_PAINT(PAINT_NAVY, 2) }; wd_rect(-40, -18.0f, 90, 12, T[g], INK); wd_rect(-40, -17.9f, 90, 0.30f, g ? T[g] : PAL_PAINT(PAINT_HONEY, 1), 0);
    for (int k = 0; k < 3; k++) { float x = -7 + k * 7; wd_rect(x - 1.35f, -23.2f, 2.7f, 5.4f, C[g], INK); wd_rect(x - 1.25f, -23.1f, 0.8f, 5.2f, K[g], 0); wd_blob_ol(x, -23.2f, 1.35f, 0.42f, 0, g < 2 ? PAL_WHITE : PAL_PAINT(PAINT_LAVENDER, 1), INK, 0); if (k < 2) { wd_line(x, -23.2f, x + 0.35f, -24.3f, 0.28f, INK); wd_blob(x + 0.35f, -24.3f, 0.2f, 0.2f, 0, PAL_PAINT(PAINT_CHARCOAL, 1), 0); } }
    wd_blob_ol(8.1f, -21.9f, 0.38f, 1.2f, 0, C[g], INK, WB_OUT); flame46(t, 9);
}
static void bead_close(float t) {                                 /* the light goes down in three steps, each one sinking into the next */
    static const uint8_t B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; float d = k_ease(t, T_BEAD, T_BEAD + 26 / 30.0f), m = seg(d, 0.18f, 0.48f) + seg(d, 0.60f, 0.90f); int g = m >= 2 ? 2 : (int)m; bead_state(t, g); float q = m - g; if (g > 1 || q < 0.02f) return;
    static uint8_t A[TH][TW]; memcpy(A, tk_fb, sizeof A); bead_state(t, g + 1); for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) if (q * 16 <= B[(j & 3) * 4 + (i & 3)] + 0.5f) tk_fb[j][i] = A[j][i];
}
SHOT(s_bead, { bead_close(ta); })

/* ------------------------------------------------ everybody stands still, the Wall behind them; at the edge of the frame one thing does not */
static void bones_near(float t) {                                 /* himself, close to us and against the fair: only a shape, with his own light on its edge */
    static uint8_t S[TH][TW]; const uint8_t KEY = PAL_PAINT(PAINT_SLIME, 2); memcpy(S, tk_fb, sizeof S); memset(tk_fb, KEY, sizeof S); wd_cam(-57.4f, -42.0f, 4.7f); Bones b; bones_default(&b, X_BONES, Y_STAGE, 1, t * 30); bones_lod = 1; b.open = 1; b.possess = 0; b.hitL = 0.12f; b.hitR = 0.16f; b.rib_gap = 0.10f; b.lean = 0.04f; bones_act_twitch(&b, t * 30, 1.0f); bones_draw(&b);
    static uint8_t D[TH][TW]; memcpy(D, tk_fb, sizeof D);
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) { uint8_t c = D[j][i]; if (c == KEY) { tk_fb[j][i] = S[j][i]; continue; } int e = (i > 0 && D[j][i - 1] == KEY) || (j > 0 && D[j - 1][i] == KEY), red = c == PAL_PAINT(PAINT_CHERRY, 0) || c == PAL_PAINT(PAINT_CHERRY, 1) || c == PAL_PAINT(PAINT_CHERRY, 2) || c == PAL_PAINT(PAINT_BLOOD, 1) || c == PAL_PAINT(PAINT_BLOOD, 2); tk_fb[j][i] = e ? PAL_PAINT(PAINT_GRAPE, 1) : red && i < 170 ? PAL_PAINT(PAINT_BLOOD, 0) : PAL_PAINT(PAINT_JET, 0); }
}
static void bead_near(float t) {                                  /* the last candle, close to us: the whole light there is */
    const float X = 23, Y = 122; wd_cam(120, 80, 1); float f = 0.6f * sinf(t * 21) + 0.4f * sinf(t * 33); wd_rect(X - 8, Y + 4, 16, 60, PAL_PAINT(PAINT_LAVENDER, 1), INK); wd_rect(X - 7.4f, Y + 4, 4.5f, 60, PAL_PAINT(PAINT_LAVENDER, 0), 0); wd_blob_ol(X, Y + 4, 8, 2.4f, 0, PAL_PAINT(PAINT_LAVENDER, 2), INK, 0); wd_line(X, Y + 4, X + 0.3f, Y - 3, 1.5f, INK);
    wd_blob_ol(X + 0.3f, Y - 6, 4.2f + 0.25f * f, 5.6f + 0.4f * f, 0, PAL_PAINT(PAINT_COBALT, 1), PAL_PAINT(PAINT_NAVY, 1), 0); wd_blob(X + 0.3f, Y - 4.8f, 2.2f, 3.0f, 0, PAL_PAINT(PAINT_SKY, 2), 0);
}
static void frozen(float t, float cx, float cy, float z, float wall) { wd_cam(cx, cy, z); pa_reset(); COLD = t > T_BEAD; dk_fair(T_FREEZE, wall); dk_string(T_FREEZE); dim46(1, 0); crowd(t, 6, C_N); dim46(0, COLD ? 2 : 1); if (!COLD) nf_halo(-3, 30, 20, 62, PAL_RAMP(RAMP_WOOD, 2), 0.6f); else { nf_halo(wd_cx - 97 / wd_z, wd_cy + 37 / wd_z, 5, 40, PAL_PAINT(PAINT_COBALT, 0), 0.6f); } crowd(t, 0, 6); pa_reset(); }
SHOT(p_ripple, { frozen(ta, -3, -4.0f, 2.05f, -999); })
SHOT(t_town, { frozen(ta, -3, -13, 1.62f, -34); bead_near(ta); bones_near(ta); })
SHOT(a_top, { wd_cam(1, -25.5f, 2.35f); all46(ta, 0); words(ta); })
SHOT(b_bar1, { wd_cam(1, -25.5f, 2.35f); all46(ta, 0); words(ta); beeps(ta); })
SHOT(d_pip, { wd_cam(65, -7, 3.5f); all46(ta, 0); words(ta); beeps(ta); })
SHOT(f_steady, { wd_cam(33, -20, 3.3f); all46(ta, 0); words(ta); beeps(ta); })
SHOT(g_tall, { wd_cam(2, -25.5f, 3.1f); all46(ta, 0); words(ta); beeps(ta); })
SHOT(h_flask, { wd_cam(9, -23, 3.3f); all46(ta, 0); words(ta); beeps(ta); })
SHOT(j_grow, { wd_cam(-7, -26.5f, 2.75f); all46(ta, 0); beeps(ta); })
SHOT(k_kneel, { wd_cam(4, -22, 2.9f); all46(ta, 0); beeps(ta); })
SHOT(m_cl, { wd_cam(1, -22.5f, 4.2f); all46(ta, 0); words(ta); beeps(ta); })
SHOT(n_father, { wd_cam(97, -17, 3.6f); all46(ta, 0); words(ta); })
SHOT(o_ever, { wd_cam(98, -21, 5.6f); all46(ta, 0); words(ta); })
SHOT(q_pip, { wd_cam(70, -12, 2.65f); all46(ta, 0); })
SHOT(r_sunny, { wd_cam(14, -26, 4.0f); all46(ta, 0); })
SHOT(u_wait, {
    wd_cam(-15, -25, 2.25f); all46(ta, 0); if (ta >= T_WAIT && ta < T_WAIT2) verdict("We'll wait.", ta - T_WAIT, 128); if (ta >= T_WAIT2 && ta < 44.0f) { verdict("We've got", ta - T_WAIT2, 119); verdict("all night.", ta - T_WAIT2, 138); }
})
/* ------------------------------------------------ sound: one score on the scene's clock */
static void ring_out(double t, int m, float len, int wave, float v) { static const float L[4] = { 0.28f, 0.52f, 0.76f, 1 }, V[4] = { 0.34f, 0.28f, 0.22f, 0.16f }; for (int k = 0; k < 4; k++) tk_note(t, len * L[k], m, wave, v * V[k]); }
static void clap(double t, float v, int k) { tk_note(t, 0.022, 74 + k % 5, TKV_NOISE, v); tk_note(t, 0.012, 62 + k % 3, TKV_TRI, v * 0.5f); }
void tk_music(void) {
    babble_line(0.2, 0.42, 52, 0.22f); babble_line(0.78, 0.54, 52, 0.22f); babble_line(1.42, 0.78, 52, 0.22f); babble_line(7.42, 0.63, 64, 0.20f); babble_line(10.2, 0.60, 50, 0.17f);
    for (int k = 0; T_HYMN + k * BEAT < T_FREEZE - 0.01; k++) { double t = T_HYMN + k * BEAT; float v = t < 9.5 ? 0.13f : 0.10f; tk_note(t, 0.06, 95, TKV_SQ50, v); }                      /* the pet: the clock */
    static const int H[16] = { 64, 64, 67, 0, 64, 64, 67, 0, 69, 67, 65, 64, 62, 64, 60, 0 }, R[16] = { 63, 63, 67, 0, 63, 63, 67, 0, 68, 67, 65, 63, 62, 63, 60, 0 };
    for (int i = 0; i < 16; i++) {                               /* the hymn in major; the ribs in minor, a hair behind; in bar four they run out of things to say */
        double t = T_HYMN + i * BEAT; if (H[i]) { tk_note(t, BEAT * 0.9, H[i], TKV_TRI, 0.28f); tk_note(t, BEAT * 0.9, H[i] + 12, TKV_SQ12, 0.045f); }
        double late = 0.06 + (i >= 4 && i < 12 ? 0.06 : 0.02); float v = i < 12 ? 0.17f : 0.13f - 0.05f * (i - 12); if (R[i] && v > 0.02f) { ring_out(t + late, R[i] + 12, 0.30f, TKV_SINE, v * 2); if (i >= 4 && i < 12) tk_note(t + late, 0.2, R[i], TKV_SINE, v * 0.5f); }
    }
    for (int k = 0; T_HYMN + BEAT + k * 2 * BEAT < T_FREEZE - 0.01; k++) {                                  /* two and four: him alone, him slipping, then somebody small, somebody woolly, and everybody */
        double t = T_HYMN + BEAT + k * 2 * BEAT; clap(t + drift((float)t), 0.15f, 0); if (k >= 2) clap(t, 0.11f, 4); if (k >= 3) clap(t + 0.03, 0.10f, 1); if (k == 4 || k == 5) for (int i = 0; i < C_N; i++) clap(t + c_late(i), 0.075f, i); if (k > 5) for (int i = 0; i < 4; i++) clap(t + 0.007 * i, 0.055f, i * 3);
    }
    for (int k = 16; T_HYMN + k * BEAT < T_FREEZE - 0.01; k++) if (H[k % 16]) tk_note(T_HYMN + k * BEAT, BEAT * 0.8, H[k % 16], TKV_TRI, 0.085f);                                      /* he hums on */
    for (int k = 0; k < 7; k++) tk_note(11.26 + k * 0.05, 0.035, 84 + (k * 5) % 7 + k, TKV_SINE, 0.05f);                                                                            /* the hollow of the paw fills */
    for (int k = 0; k < 15; k++) tk_note(T_POUR + 0.06 + k * 0.045, 0.03, 91 + (k * 7) % 9, TKV_SINE, 0.035f);
    tk_slide(T_POUR + 0.12, 0.75, 98, 88, TKV_NOISE, 0.075f); tk_slide(T_POUR + 0.6, 0.8, 92, 78, TKV_NOISE, 0.035f);      /* and is emptied; a soft hiss */
    for (int k = 0; k < 6; k++) tk_note(12.78 + k * 0.055, 0.04, 86 + (k * 11) % 8, TKV_TRI, 0.05f);
    tk_slide(12.886, 0.16, 58, 51, TKV_SINE, 0.17f);                               /* the bones shudder; one note does not come */
    { static const int C[4] = { 60, 64, 67, 72 }; for (int k = 0; k < 4; k++) ring_out(13.24 + k * 0.07, C[k], 2.0f, TKV_TRI, 0.10f); }                                              /* the flame grows */
    tk_note(16.0, 0.08, 38, TKV_TRI, 0.14f); for (int k = 0; k < 5; k++) tk_note(16.36 + k * 0.06, 0.03, 80 + (k * 3) % 5, TKV_NOISE, 0.05f);                                        /* a knee; paper */
    { static const float A[6] = { 18.24f, 19.21f, 20.06f, 20.81f, 21.46f, 22.14f }; for (int k = 0; k < 6; k++) tk_note(A[k], 0.03, 68, TKV_NOISE, 0.045f); tk_note(21.0, 0.03, 66, TKV_NOISE, 0.05f); tk_slide(22.14, 0.4, 74, 80, TKV_NOISE, 0.03f); }
    tk_slide(24.0, 0.27, 84, 90, TKV_NOISE, 0.035f); tk_note(24.3, 0.2, 52, TKV_TRI, 0.25f); tk_note(24.3, 0.05, 80, TKV_NOISE, 0.08f);                                             /* a breath; "Cl-", cut off. After it nothing */
    line_at("a3_07_mayor_01", T_FATHER); babble_line(T_NAMES, 2.3, 47, 0.17f); babble_line(T_EVER, 0.65, 45, 0.17f);
    tk_slide(T_BEAD, 0.86, 76, 62, TKV_SINE, 0.05f); tk_note(T_BEAD + 0.86, 0.03, 90, TKV_NOISE, 0.03f);
    { static const int W[4] = { 40, 41, 40, 34 }; for (int k = 0; k < 4; k++) { double t = T_WALL + k * 0.78; float l = k < 3 ? 0.80f : 1.25f; ring_out(t, W[k], l, TKV_TRI, 0.34f); ring_out(t, W[k] - 12, l, TKV_TRI, 0.20f); ring_out(t, W[k] + 12, l * 0.7f, TKV_SINE, 0.08f); } }      /* the WALL motif, low, once */
    for (int v = 0; v < 2; v++) { double o = v * 8 / 30.0; for (int k = 0; k < 2; k++) tk_note(T_WAIT + o + k * 0.36, 0.30, v ? 38 : 41, TKV_TRI, v ? 0.13f : 0.17f); for (int k = 0; k < 4; k++) tk_note(T_WAIT2 + o + k * 0.30, 0.25, v ? 38 : 41, TKV_TRI, v ? 0.13f : 0.17f); }      /* two voices, dead flat, eight frames apart */
}

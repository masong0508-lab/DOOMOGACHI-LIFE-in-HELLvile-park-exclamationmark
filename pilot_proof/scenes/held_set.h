/* held_set.h - THE TOWN, HELD: the eleven neighbours in front of the bandstand, stopped in the middle of a party. We look from the stage, and the
 * only light they have is the light of his ribs. SC30, SC31. Nobody here is a child. A frame can be drawn alone: the scene sets the hd_ values before it draws. */
#ifndef PILOT_HELD_SET_H
#define PILOT_HELD_SET_H
#include "lantern_set.h"
#define HD_STOP 2.0f                     /* every clock in the picture says this */
static float hd_k = 0.6f;                /* how much of his light gets here */
static float hd_slice;                   /* number 7 has a bite on a fork. 1 = the eyes go to it */
static float hd_wide[GN_N];              /* 0..1: how wide their eyes are */
static float hd_chest[GN_N];             /* -1..1: they breathe. 0 = they do not */
static float hd_mx[GN_N], hd_my[GN_N];   /* where the mouths are, after a draw */
static inline void hd_soap(float x, float y, float r) { const int X = (int)wd_sx(x), Y = (int)wd_sy(y), R = (int)(r * wd_z); tk_ring(X, Y, R, PAL_PAINT(PAINT_SKY, 2)); if (R > 3) { tk_px(X - R / 2, Y - R / 2, PAL_WHITE); tk_px(X - R / 2 + 1, Y - R / 2, PAL_WHITE); tk_px(X - R / 2, Y - R / 2 + 1, PAL_WHITE); tk_px(X + R / 2, Y + R / 2, PAL_PAINT(PAINT_ROSE, 2)); } }
static inline float hd_from_him(float x, float y) { const float dx = (x - 120) / 250, dy = (y - 92) / 150; return hd_k * (1.05f - 0.70f * sqrtf(dx * dx + dy * dy)); }
static inline float hd_at_the_back(float x, float y) { return 0.42f * hd_from_him(x, y); }
static inline float hd_back_row(float x, float y) { return 0.72f * hd_from_him(x, y); }
static inline float hd_none(float x, float y) { (void)x; (void)y; return 0; }
static inline void hd_fair(float cx, float cy, float z) { wd_cam(cx, cy, z); rig_lod = z >= 2 ? 1 : 0; gn_wall = -97; gn_wall_dx = 0; gn_fair(HD_STOP); fg_light(HL_THINGS, hd_none, hd_at_the_back, 0); dk_string(HD_STOP); }
static inline void hd_feet(float x, float y, float w) { wd_blob(x, y, w, w * 0.17f, 0, PAL_PAINT(PAINT_JET, 0), 0); }
/* 0 1 2 3 = the back row; 4 5 6 and 7 8 9 10 = the front one. Nobody breathes and nobody blinks */
static inline void hd_pose(float f, Pose *p, void *ctx) {
    const int i = *(int *)ctx; (void)f; gn_rest(p, i, HD_STOP * 30); const float side = GN_X[i] < 0 ? 1 : -1, x = GN_X[i], y = gn_y(i); p->blink = 0; p->eyes = EY_DOT; p->pupil = -0.45f; p->browL = p->browR = 0.55f; p->turn = 0.16f * side; act_focus(p, 0.20f * side, 0.22f * side, -0.10f, 1); p->mshape = MO_O; p->mouth = 0.25f; p->smile = 0; p->scowl = -0.60f; p->drag = -1; p->step = 1;
    switch (i) {
    case 0: p->armL = 2.6f; p->armR = 2.4f; p->lean = -0.08f; p->mshape = MO_GRIN; p->mouth = 0.5f; break;                                                     /* hooray */
    case 1: p->armL = 1.4f; p->armR = 2.0f; p->footL = 3; p->lean = 0.10f; p->hips = 1.2f; p->mshape = MO_SMILE; p->smile = 0.5f; break;                      /* one foot of a dance */
    case 2: p->armL = 1.9f; p->armR = 1.5f; p->footR = 3; p->lean = -0.10f; p->hips = -1.2f; p->mshape = MO_SMILE; p->smile = 0.5f; break;
    case 3: p->armL = 0.9f; p->elbL = 1.3f; p->mshape = MO_FLAT; break;
    case 5: p->pawR = PW_HOLD; rig_contact(p, 1, x + 7.6f, y - 13.0f, 1, -1); act_focus(p, 0.34f, 0.5f, -0.05f, 1); p->mouth = 0.45f; break;                  /* the wand is halfway to the mouth */
    case 6: p->pawL = PW_HOLD; rig_contact(p, 0, x - 8.6f, y - 12.5f, 1, 1); p->mshape = MO_SMILE; p->smile = 0.35f; break;                                   /* a balloon */
    case 7: p->pawL = PW_HOLD; p->pawR = PW_PALM; rig_contact(p, 0, x - 7.6f, y - 11.4f, 1, 1); rig_contact(p, 1, x + 5.6f, y - 9.2f, 1, -1); p->blush = 0.8f; p->mshape = MO_O; p->mouth = 0.55f; p->pupil = -0.6f; act_focus(p, -0.10f * hd_slice, lerp(0.12f, -0.55f, hd_slice), lerp(-0.12f, 0.85f, hd_slice), 1); p->browL = p->browR = lerp(0.6f, 0.9f, hd_slice); break;
    case 8: p->armR = 1.3f; p->mshape = MO_GRIN; p->mouth = 0.4f; break;
    default: break;
    }
    if (hd_chest[i] != 0) { p->sq *= 1 + 0.016f * hd_chest[i]; p->head_dy -= 0.35f * hd_chest[i]; p->lean += 0.010f * hd_chest[i]; }
    if (hd_wide[i] > 0) { const float w = hd_wide[i]; p->browL += 0.40f * w; p->browR += 0.40f * w; p->pupil -= 0.30f * w; p->ears += 0.10f * w; if (w > 0.3f) { p->eyes = w > 0.8f ? EY_SHOCK : EY_WIDE; p->pupil = lerp(0.35f, -0.65f, seg(w, 0.3f, 1)); } p->mouth += 0.20f * w; }
}
static inline void hd_one(int i) {
    gn_faces(hd_pose, HD_STOP, i, i + 1); hd_mx[i] = rig_mouth_x; hd_my[i] = rig_mouth_y;
    if (i == 5) { const float x = rig_hand_x[1], y = rig_hand_y[1]; wd_line(x + 0.8f, y + 3.0f, x - 1.2f, y - 4.2f, 0.9f, PAL_PAINT(PAINT_HONEY, 1)); wd_blob_ol(x - 1.9f, y - 6.6f, 2.5f, 2.5f, 0, PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_HONEY, 1), WB_OUT); wd_blob(x - 2.6f, y - 7.3f, 0.7f, 0.9f, 0.4f, PAL_WHITE, 0); rig_grip(1, -1.3f, 0.9f); }
    if (i == 6) { const float x = rig_hand_x[0], y = rig_hand_y[0]; wd_line(x, y + 2, x - 0.01f, -37, 0.35f, PAL_GRAY_L); wd_blob_ol(x, -44.5f, 6.2f, 7.4f, 0, PAL_PAINT(PAINT_ROSE, 1), FS_INK, WB_OUT | WB_SHADE); wd_tri(x - 1.1f, -36.2f, x + 1.1f, -36.2f, x, -38, PAL_PAINT(PAINT_ROSE, 0)); wd_blob(x - 2.2f, -47.0f, 1.3f, 2.0f, 0.3f, PAL_WHITE, 0); rig_grip(0, 1.57f, 0.5f); }
    if (i == 7) {                                                         /* the last bite of a slice, and the plate it came from */
        float x = rig_hand_x[1], y = rig_hand_y[1]; wd_blob_ol(x + 0.4f, y - 1.0f, 5.2f, 1.15f, 0, PAL_WHITE, FS_INK, WB_OUT | WB_SHADE); for (int k = 0; k < 4; k++) wd_blob(x - 2.6f + k * 1.7f, y - 1.4f - 0.3f * (k & 1), 0.45f, 0.35f, 0, k & 1 ? PAL_PAINT(PAINT_BUBBLEGUM, 2) : PAL_RAMP(RAMP_PEACH, 6), 0);
        x = rig_hand_x[0]; y = rig_hand_y[0]; const float mx = rig_mouth_x - 3.4f, my = rig_mouth_y + 0.7f; wd_line(x - 2.2f, y + 2.6f, mx - 1.0f, my + 1.6f, 0.85f, FS_INK); wd_line(x - 2.2f, y + 2.6f, mx - 1.0f, my + 1.6f, 0.5f, PAL_GRAY_L);
        wd_quad(mx - 2.7f, my - 1.6f, mx + 2.7f, my - 2.0f, mx + 2.4f, my + 1.9f, mx - 2.5f, my + 2.0f, PAL_RAMP(RAMP_PEACH, 6), FS_INK); wd_quad(mx - 2.5f, my - 0.1f, mx + 2.4f, my - 0.4f, mx + 2.35f, my + 0.5f, mx - 2.45f, my + 0.8f, PAL_PAINT(PAINT_CHERRY, 1), 0); wd_quad(mx - 2.9f, my - 2.5f, mx + 2.9f, my - 2.9f, mx + 2.8f, my - 1.5f, mx - 2.8f, my - 1.2f, PAL_PAINT(PAINT_BUBBLEGUM, 2), FS_INK); wd_blob(mx - 1.4f, my - 0.9f, 0.7f, 0.9f, 0, PAL_PAINT(PAINT_BUBBLEGUM, 2), 0);
        rig_grip(0, -0.9f, 0.75f);
    }
}
static inline void hd_row(int a, int b, FgLight l) { hl_begin(); for (int i = a; i < b; i++) hd_one(i); fg_light(HL_FACES, NULL, l, 1); }
/* the whole picture. Sunny stands between the two halves of the front row; the scene draws them, because Sunny is the only one who is not held */
#define HD_SX (-7.0f)
#define HD_SY 21.0f
static inline void hd_town(float cx, float cy, float z, void (*sunny)(void)) {
    gn_riders = 0; hd_fair(cx, cy, z); nf_lean = 0; hl_begin(); nf_lost(HD_STOP, GN_ONE, gn_wire(GN_ONE), 0.56f, 0, 0, 1, 0); fg_light(HL_THINGS, NULL, hd_at_the_back, 1); for (int i = 0; i < 11; i++) if (i != 1 && i != 2) hd_feet(GN_X[i], gn_y(i) + 0.6f, 7); hd_feet(HD_SX, HD_SY + 0.2f, 8); hd_feet(GN_X[1] + 2, gn_y(1) + 0.6f, 5); hd_feet(GN_X[2] - 2, gn_y(2) + 0.6f, 5);
    hd_row(0, 4, hd_back_row); hd_soap(-38.5f, 2.5f, 2.6f); hd_soap(-31.0f, -4.5f, 1.9f); hd_soap(-43.5f, -3.2f, 1.4f); if (sunny) { hl_begin(); sunny(); fg_light(HL_FACES, NULL, hd_from_him, 1); } hd_row(4, 11, hd_from_him);
}
/* what they breathe out: it is cold where the fog came from. Somebody breathes out at t0, at t0 + per, and so on, until the moment end; then there is no more of it */
static inline void hd_mist(int i, float t, float t0, float per, float end) {
    fg_clear(); int any = 0;
    for (int k = 0; k < 24; k++) { const float e = t0 + k * per; if (e >= end || e > t) break; const float u = (t - e) / 1.15f; if (u >= 1) continue; const float go = 1 - (1 - u) * (1 - u), side = GN_X[i] < 0 ? 1 : -1; for (int q = 0; q < 3; q++) fg_one(hd_mx[i] + side * (1.2f + (2.9f + 0.9f * q) * go), hd_my[i] + 0.9f - (1.0f + 1.1f * q) * go, 0.50f + (1.25f - 0.15f * q) * go, 1.35f, (1 - u) * (0.95f - 0.2f * q)); any = 1; }
    if (any) { fg_ty = 200; fg_th = 300; fg_t0 = 4.4f; fg_more = NULL; fg_cut(fg_bank_tone, 1.1f * wd_z, 1.3f, 0.2f, -0.9f, 0.9f, 1.2f); }
}
#endif

/* gate_set.h - AFTER THE NAME (SC52, SC51): the Wall and the sealed gate at night, the small breath that goes home to
 * it, the last candle in a paw, and Father Fuzz and Sunny on the step, mid-hug, as SC52 leaves them and SC51 keeps them.
 * The gate is the main title's gate (title_kit.h), in the same place in the Wall, with a lock of its own under the grille.
 * Nothing here has a memory: a frame can be drawn alone. t is in seconds. */
#ifndef PILOT_GATE_SET_H
#define PILOT_GATE_SET_H
#include "freeze_set.h"
#define GT_X 200.0f                       /* the gate, in the bandstand's own units: far to the south */
#define GT_KEY (-17.0f)                   /* the height of its keyhole */
#define GT_ST(i) PAL_RAMP(RAMP_STONE, i)

/* ================================================================ the Wall: blocks of 16 x 9.5, as in the set; s = scale */
static inline void gt_wall(float x0, float x1, float y, float h, float s) {
    wd_rect(x0, y - h, x1 - x0, h, GT_ST(0), 0); const float bw = 16 * s, bh = 9.5f * s;
    for (int r = 0; r * bh < h; r++) for (int c = -1; c * bw < x1 - x0; c++) {
        float a = x0 + c * bw + (r & 1) * bw * 0.5f, b = a + bw - 0.9f * s, u = y - h + r * bh + 0.5f * s, v = u + bh - 0.9f * s; if (a < x0) a = x0; if (b > x1) b = x1; if (v > y) v = y; if (b <= a) continue;
        uint32_t q = tk_hash((uint32_t)(r * 131 + (c + 40) * 17)); wd_rect(a, u, b - a, v - u, GT_ST(q % 5 == 0 ? 2 : 1), 0); if (q % 7 < 3) wd_rect(a, u, b - a, 0.5f * s, GT_ST(2), 0);
    }
    for (float x = x0; x < x1; x += 12 * s) wd_tri(x, y - h, x + 12 * s, y - h, x + 6 * s, y - h - 9 * s, GT_ST(1));
}
/* the sealed gate: an iron door in an arch of stone, the sign, the grille with its shutter shut, seven padlocks, and the
 * old lock with its keyhole. (cx, y) = the middle of its foot. smudge 0..1 = chalk on the lip of the keyhole */
static float gt_rattle[7][2];                                          /* every padlock, moved a little (SC60). All zero anywhere else */
static inline void gt_gate(float cx, float y, float s, float smudge) {
    const uint8_t iron = PAL_PAINT(PAINT_JET, 2), bar = PAL_PAINT(PAINT_CHARCOAL, 0), ed = PAL_PAINT(PAINT_CHARCOAL, 1), gold = PAL_PAINT(PAINT_CARAMEL, 0), gl = PAL_PAINT(PAINT_HONEY, 0); const float px = s * wd_z;
#define GX(u) (cx + (u) * s)
#define GY(v) (y + (v) * s)
    for (int i = 0; i <= 10; i++) { float a = 3.14159265f * i / 10, r = 20.2f; wd_blob_ol(GX(cosf(a) * r), GY(-52 - sinf(a) * r * 0.90f), 4.2f * s, 3.6f * s, -a + 1.5708f, GT_ST(i & 1 ? 2 : 3), GT_ST(0), WB_OUT); }
    for (int k = 0; k < 6; k++) for (int q = -1; q <= 1; q += 2) wd_rect(GX(q > 0 ? 17 : -24), GY(-52 + k * 8.7f), 7 * s, 8.5f * s, GT_ST(k & 1 ? 3 : 2), GT_ST(0));
    wd_blob_ol(cx, GY(-52), 17 * s, 15 * s, 0, iron, INK, WB_OUT); wd_rect(GX(-17), GY(-52), 34 * s, 52 * s, iron, INK);
    for (int k = -2; k <= 2; k++) { wd_rect(GX(k * 7 - 0.7f), GY(-62 + (k * k) * 1.6f), 1.4f * s, (62 - (k * k) * 1.6f) * s, bar, 0); if (px > 1.6f) wd_rect(GX(k * 7 - 0.7f), GY(-62 + (k * k) * 1.6f), 0.4f * s, (62 - (k * k) * 1.6f) * s, ed, 0); }
    for (int k = 0; k < 2; k++) { float v = k ? -5.6f : -35.6f; wd_rect(GX(-16.6f), GY(v), 33.2f * s, 3.0f * s, bar, INK); if (px > 1.2f) for (int q = -3; q <= 3; q++) wd_blob(GX(q * 5), GY(v + 1.5f), 0.7f * s, 0.7f * s, 0, ed, 0); }
    /* the sign */
    wd_quad(GX(-9.4f), GY(-47.6f), GX(9.2f), GY(-46.8f), GX(9.4f), GY(-37.8f), GX(-9.0f), GY(-38.2f), PAL_PAINT(PAINT_BONE, 1), INK);
    if (px * 18.6f >= 40) { int X = (int)(wd_sx(cx) + 0.5f), Y = (int)(wd_sy(GY(-42.6f)) + 0.5f); const uint8_t red = PAL_PAINT(PAINT_BLOOD, 2); if (px * 18.6f >= 76) { tk_text(X - 27, Y - 10, "KEEP OUT.", red, 1); tk_text(X - 24, Y + 1, "FOREVER.", red, 1); } else { sp_tiny(X - 17, Y - 6, "KEEP OUT.", red); sp_tiny(X - 15, Y + 1, "FOREVER.", red); } }
    else for (int k = 0; k < 2; k++) wd_rect(GX(-7 + k), GY(-45.6f + k * 3.6f), (13 - k * 2) * s, 1.7f * s, PAL_PAINT(PAINT_BLOOD, 2), 0);
    /* the small barred grille; behind the bars its shutter is shut */
    wd_rect(GX(-6), GY(-30.6f), 12 * s, 7.6f * s, ed, INK); wd_rect(GX(-5), GY(-29.6f), 10 * s, 5.6f * s, PAL_PAINT(PAINT_JET, 0), 0); for (int k = 0; k < 3; k++) wd_rect(GX(-4.8f), GY(-29.2f + k * 1.8f), 9.6f * s, 1.2f * s, bar, 0); for (int k = 0; k < 4; k++) wd_rect(GX(-4.1f + k * 2.4f), GY(-29.8f), 0.9f * s, 6.0f * s, PAL_GRAY_D, 0);
    /* the lock: a plate, a keyhole, a lip under it */
    wd_rect(GX(-4.2f), GY(GT_KEY - 5.0f), 8.4f * s, 9.6f * s, ed, INK); if (px > 1.6f) { wd_rect(GX(-3.8f), GY(GT_KEY - 4.7f), 7.6f * s, 0.6f * s, PAL_GRAY_D, 0); for (int q = -1; q <= 1; q += 2) for (int k = 0; k < 2; k++) wd_blob(GX(q * 3.1f), GY(GT_KEY - 3.7f + k * 7.0f), 0.5f * s, 0.5f * s, 0, bar, 0); }
    wd_blob(cx, GY(GT_KEY - 0.9f), 1.45f * s, 1.55f * s, 0, PAL_PAINT(PAINT_JET, 0), 0); wd_quad(GX(-0.6f), GY(GT_KEY), GX(0.6f), GY(GT_KEY), GX(1.15f), GY(GT_KEY + 2.6f), GX(-1.15f), GY(GT_KEY + 2.6f), PAL_PAINT(PAINT_JET, 0), 0);
    wd_rect(GX(-2.6f), GY(GT_KEY + 2.7f), 5.2f * s, 0.95f * s, PAL_GRAY_D, INK);
    if (smudge > 0) for (int i = 0; i < 26; i++) { uint32_t h = tk_hash(i * 71u + 9); if ((h % 100) * 0.01f > smudge) continue; float u = ((int)((h >> 8) % 100) - 50) * 0.042f; wd_rect(GX(u), GY(GT_KEY + 2.25f + (h >> 16) % 10 * 0.05f), 0.5f * s, 0.42f * s, i & 1 ? PAL_UI_CREAM : PAL_PAINT(PAINT_BONE, 1), 0); }
    for (int k = 0; k < 7; k++) { float u = GX((k % 2 ? 11.6f : -11.6f) + gt_rattle[k][0]), v = GY(-52 + k * 6.9f + gt_rattle[k][1]); wd_blob_ol(u, v - 2.2f * s, 1.6f * s, 1.9f * s, 0, iron, PAL_GRAY_D, WB_OUT); wd_rect(u - 2.2f * s, v - 1.8f * s, 4.4f * s, 3.8f * s, gold, INK); wd_rect(u - 1.9f * s, v - 1.5f * s, 3.8f * s, 0.8f * s, gl, 0); wd_blob(u, v + 0.3f * s, 0.6f * s, 0.6f * s, 0, INK, 0); }
#undef GX
#undef GY
}

/* ================================================================ the breath: a small tired puff, no bigger than a muffin, with no face.
 * (x, y) = its middle, r = its size (3 = a muffin). sag 0..1 = how it hangs, tilt in radians, sx / sy stretch it. pink 0..1: a little colour in the top of it */
static inline void gt_puff(float x, float y, float r, float sag, float tilt, float sx, float sy, float pink) {
    static const float L[7][4] = { { -0.80f, 0.10f, 0.50f, 0.46f }, { 0.82f, 0.20f, 0.48f, 0.42f }, { -0.34f, -0.42f, 0.60f, 0.52f }, { 0.40f, -0.34f, 0.54f, 0.48f }, { 0.02f, 0.10f, 0.92f, 0.62f }, { -0.36f, 0.46f, 0.34f, 0.36f }, { 0.34f, 0.54f, 0.32f, 0.36f } };
    if (r * wd_z < 1.2f) return;
    const float c = cosf(tilt), d = sinf(tilt), o = 0.95f / wd_z; const uint8_t ol = PAL_PAINT(PAINT_GRAPE, 0), dk = PAL_PAINT(PAINT_LAVENDER, 0), m = PAL_PAINT(PAINT_LAVENDER, 1), hi = pink > 0.5f ? PAL_RAMP(RAMP_PASTEL_PINK, 6) : pink > 0.15f ? PAL_RAMP(RAMP_PASTEL_PINK, 7) : PAL_PAINT(PAINT_LAVENDER, 2);
    float X[7], Y[7], A[7], B[7]; for (int i = 0; i < 7; i++) { float u = L[i][0] * sx, v = L[i][1] * sy; if (i > 4) v += 0.30f * sag; else if (i < 2) v += 0.20f * sag; else if (i < 4) v += 0.10f * sag; X[i] = x + (u * c - v * d) * r; Y[i] = y + (u * d + v * c) * r; A[i] = L[i][2] * sx * r; B[i] = L[i][3] * sy * r * (i > 4 ? 1 + 0.25f * sag : i > 1 ? 1 - 0.10f * sag : 1); }
    for (int i = 0; i < 7; i++) wd_blob(X[i], Y[i], A[i] + o, B[i] + o, tilt, ol, 0);
    for (int i = 0; i < 7; i++) wd_blob(X[i], Y[i], A[i], B[i], tilt, dk, 0);
    static const int F[5] = { 0, 1, 4, 2, 3 }; for (int q = 0; q < 5; q++) { int i = F[q]; wd_blob(X[i] - 0.10f * r * sx, Y[i] - 0.13f * r * sy, A[i] * 0.82f, B[i] * 0.78f, tilt, m, 0); }
    for (int i = 2; i < 4; i++) wd_blob(X[i] - 0.18f * r * sx, Y[i] - 0.22f * r * sy, A[i] * 0.50f, B[i] * 0.42f, tilt, hi, 0);
}
/* the thin line of chalk dust behind it: each grain hangs where it was let go, sinks and is gone. path = where the breath is at a time */
static inline void gt_dust(float t, float t0, float t1, float every, float life, float drop, float r, void (*path)(float, float *, float *)) {
    for (int k = 0; ; k++) {
        float b = t0 + k * every, a = t - b; if (b > t || b > t1) break; if (a > life) continue; uint32_t h = tk_hash((uint32_t)k * 97u + 31u); if (a / life > 0.35f + 0.65f * ((h & 255) / 255.0f)) continue;
        float x, y; path(b, &x, &y); x += ((int)((h >> 8) % 100) - 50) * 0.008f * r; y += r * (0.55f + ((h >> 16) % 10) * 0.03f) + drop * a * (1 - 0.25f * a / life); int X = (int)floorf(wd_sx(x)), Y = (int)floorf(wd_sy(y)); uint8_t c = h % 3 ? PAL_PAINT(PAINT_BONE, a > life * 0.5f ? 0 : 1) : PAL_UI_CREAM; tk_px(X, Y, c); if (wd_z > 5 && h % 4 == 0) tk_px(X + 1, Y, c);
    }
}

/* ================================================================ the last candle in a paw. (x, y) = where it is held, a = how it tips, h / lean = its flame */
static inline void gt_candle(float x, float y, float a, float h, float lean) {
    const float c = cosf(a), d = sinf(a);
#define CQ(u, v) x + (u) * c - (v) * d, y + (u) * d + (v) * c
    wd_quad(CQ(-1.35f, 1.6f), CQ(1.35f, 1.6f), CQ(1.35f, -3.6f), CQ(-1.35f, -3.6f), PAL_PAINT(PAINT_BONE, 2), INK); wd_quad(CQ(-0.9f, 1.2f), CQ(-0.4f, 1.2f), CQ(-0.4f, -3.2f), CQ(-0.9f, -3.2f), PAL_WHITE, 0);
#undef CQ
    fz_flame_at(x + 3.95f * d, y - 3.95f * c, h, h * 0.50f, lean, 0);
}
static inline void gt_glow(float x, float y, float k) { nf_halo(x, y, 8 * k, 30 * k, PAL_RAMP(RAMP_WOOD, 0), 0.75f); nf_halo(x, y, 4 * k, 16 * k, PAL_RAMP(RAMP_WOOD, 1), 0.65f); }
/* one of his mallets, loose: (x, y) = the middle of its ball, a = where the stick points */
static inline void gt_mallet(float x, float y, float a) { wd_tube(x + cosf(a) * 1.2f, y + sinf(a) * 1.2f, x + cosf(a) * 8.2f, y + sinf(a) * 8.2f, 0.45f, 0.45f, INK, PAL_PAINT(PAINT_CARAMEL, 0), PAL_PAINT(PAINT_CARAMEL, 1), PAL_PAINT(PAINT_CARAMEL, 2)); wd_blob_ol(x, y, 1.7f, 1.7f, 0, PAL_PAINT(PAINT_CHERRY, 1), INK, WB_OUT | WB_SHADE); }
/* where they came to lie: on the top step, side by side */
#define GT_M0X 21.6f
#define GT_M1X 25.2f
static inline void gt_mallets_lie(void) { gt_mallet(GT_M0X, -11.6f, 0.03f); gt_mallet(GT_M1X, -11.5f, 0.06f); }
/* Bonejangles as it left him: folded over his own knees, his arms on the floor, nobody at home (SC52's last pose of him, SC51's first) */
static inline void gt_heap(Bones *b) { bones_default(b, X_BONES, Y_STAGE, 1, 0); bones_lod = 1; b->open = 1; b->eyes_out = 1; b->rib_gap = -0.03f; b->squash = 0.90f; b->hip_dy = 8.2f; b->lean = 1.0f; b->skull_tilt = 0.72f; b->skull_dx = 0.9f; b->skull_dy = 0.9f; b->jaw = 0.22f; b->look = 0.3f; b->slack = 1; }

/* ================================================================ the two of them on the step: seat on the second slab, feet on the third */
#define HG_FX 39.5f
#define HG_SX 54.0f                       /* mid-hug; before it 56: Sunny leans in rather than slides, so both faces stay in sight */
#define HG_Y (-3.2f)
#define HG_OUTX 25.4f                     /* the candle, at the end of a straight arm */
#define HG_OUTY (-17.2f)
static inline void hg_seat(Pose *p, float u) { p->plant = 1; p->kneel = 0.95f * u; p->plantLx = -1.0f * u; p->plantRx = 1.0f * u; p->soleL = p->soleR = 0.85f * u; p->footL = p->footR = -0.7f * u; }
/* hold 0..1 = the hug is on him; stiff = the surprise; accept = his free arm comes round; out = the candle goes straight out. cx, cy = the paw with the candle before that */
static inline void hg_fuzz(Pose *p, float t, float hold, float stiff, float accept, float out, float cx, float cy) {
    ca_pose(p, HG_FX, HG_Y, 0.23f * (1 - hold), 0, 0); hg_seat(p, 1); p->turn = 0.18f * (1 - hold) - 0.10f * hold; act_focus(p, lerp(0.20f, -0.06f + 0.10f * accept, hold), 0.10f * hold + 0.25f * accept, lerp(0.7f, 0.05f + 0.30f * accept, hold), 1);
    p->sq = 1 - 0.02f * hold + 0.05f * stiff; p->head_dx = -1.3f * hold + 0.5f * accept; p->head_tilt = -0.05f * hold + 0.13f * accept; p->browL = p->browR = 0.30f + 0.34f * stiff - 0.10f * accept; p->pawL = PW_HOLD; p->pawR = PW_PALM; p->armL = 1.3f; p->armR = 0.9f; p->mshape = accept > 0.5f ? MO_SMILE : MO_FLAT; p->smile = 0.4f * accept;
    rig_contact(p, 0, lerp(cx, HG_OUTX, out), lerp(cy, HG_OUTY, out), 1, 1); rig_contact(p, 1, lerp(HG_FX + 5.6f, HG_SX - 0.6f, accept), lerp(HG_Y - 5.2f, HG_Y - 7.6f, accept) + 0.6f * k_pulse(accept, 0, 1), 1, -1); p->hug_front = accept > 0.35f ? 2 : 0; p->shrugR -= 2.6f * accept; act_idle(p, t * 30, 17, 0.22f * accept); p->blink = 0;
}
static inline void hg_sunny(Pose *p, float t, float x, float hold) {
    ca_pose(p, x, HG_Y, -0.5f, -0.8f, 0); hg_seat(p, 1); p->turn = -0.28f - 0.26f * hold; act_focus(p, -0.62f, -0.80f, lerp(-0.05f, 0.1f, hold), 1); p->lean = -0.12f * hold; p->head_dx = -0.8f * hold; p->head_dy = 0.7f * hold; p->head_tilt = -0.14f * hold; p->ears = 1 - 0.10f * hold; p->browL = p->browR = 0.24f; p->mshape = MO_SMILE; p->smile = 0.3f * hold; p->blush = 0.2f * hold;
    p->pawL = p->pawR = PW_PALM; p->armL = 0.44f + 0.9f * hold; p->armR = 0.45f + 0.4f * hold; p->elbL = -0.45f; p->elbR = -0.45f; rig_contact(p, 0, lerp(x - 5.2f, HG_FX + 1.4f, hold), lerp(HG_Y - 4.8f, HG_Y - 8.6f, hold), 1, 1); rig_contact(p, 1, lerp(x + 5.0f, x - 3.0f, hold), lerp(HG_Y - 4.8f, HG_Y - 7.2f, hold), 1, -1); p->hug_front = hold > 0.35f ? 1 : 0; act_idle(p, t * 30, 12, 0.22f); p->blink = 0;
}
static inline Skin hg_skin(int who) { Skin k = who ? sk_sunny() : sk_fuzz(); if (who) k.s = 0.92f; k.rim = PAL_PAINT(PAINT_HONEY, 2); k.rim_side = -1; return k; }
/* both, arms round each other; then the pet on Sunny's head, and the candle last */
static inline void hg_draw(const Pose *fp, const Pose *sp, Pet *pet, float t, float h, float lean) {
    Skin fk = hg_skin(0), sk = hg_skin(1); int old = rig_hug_layer; float cx, cy, hx, ty; pa_reset(); rig_hug_layer = RIG_HUG_BODY; rig_draw(&fk, fp, NULL, t * 30); cx = rig_hand_x[0]; cy = rig_hand_y[0]; rig_draw(&sk, sp, NULL, t * 30); hx = rig_head_x; ty = rig_top_y; rig_hug_layer = RIG_HUG_FORE; if (sp->hug_front) rig_draw(&sk, sp, NULL, t * 30); if (fp->hug_front) rig_draw(&fk, fp, NULL, t * 30); rig_hug_layer = old;
    if (pet) { Pet q = *pet; Pet b; rig_pet_rest(&b, hx, ty + 1.35f, 0.66f, t * 30); q.x = b.x; q.y = b.y; q.s = b.s; q.t = b.t; if (q.sq == 0) q.sq = b.sq; q.horn = 1; rig_shadow = 0; rig_pet_draw(&q); pa_reset(); }
    gt_candle(cx, cy + 0.2f, 0, h, lean); wd_blob_ol(cx, cy + 1.0f, 2.0f, 1.45f, 0, fk.fur, INK, WB_OUT | WB_SHADE);
}
static inline float hg_lick(float t) { return 0.07f * sinf(t * 9.1f) + 0.04f * sinf(t * 17.3f); }              /* a flame that nobody shakes */

/* ================================================================ from the steps to the gate: over the two of them, into the dark. (gx, gy) = the gate's foot in pixels, gs = pixels to a unit */
static inline void gt_sky(float t, int y1) {
    static const uint8_t N[4] = { PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_NAVY, 0), PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_GRAPE, 0) }; tk_vgrad(0, 0, TW, y1 + 14, N, 4);
    for (int i = 0; i < 46; i++) { uint32_t h = tk_hash(431u + i * 97u); int x = (int)(h % TW), y = (int)((h >> 9) % (uint32_t)(y1 > 8 ? y1 - 6 : 2)), tw = ((int)(t * 3) + i) % 11 == 0; tk_px(x, y, tw ? PAL_PAINT(PAINT_NAVY, 2) : i % 7 == 0 ? PAL_UI_CREAM : PAL_PAINT(PAINT_LAVENDER, i & 1)); }
}
static inline void gt_board(float x, float y, float len, float a, float w) { float c = cosf(a), d = sinf(a); wd_quad(x, y, x + len * c, y + len * d, x + len * c - w * 0.2f, y + len * d + w, x - w * 0.2f, y + w, PAL_RAMP(RAMP_WOOD, 1), INK); wd_line(x + 1, y + w * 0.3f, x + len * c * 0.96f, y + len * d + w * 0.3f, 0.6f, PAL_RAMP(RAMP_WOOD, 2)); }
static inline void gt_far(float t, float gx, float gy, float gs, float wallh) {
    int top = (int)(gy - wallh); gt_sky(t, top); wd_cam(120, 80, 1); nf_halo(gx, gy - wallh, 10, 90, PAL_PAINT(PAINT_GRAPE, 0), 0.45f); gt_wall(-10, 250, gy, wallh, gs); gt_gate(gx, gy, gs, 0);
    static const uint8_t G[3] = { PAL_RAMP(RAMP_GRASS, 0), PAL_RAMP(RAMP_GRASS, 0), PAL_PAINT(PAINT_JET, 1) }; tk_vgrad(0, (int)gy, TW, TH - (int)gy, G, 3); wd_quad(gx - 13 * gs, gy, gx + 13 * gs, gy, gx - 10, 160, gx - 88, 160, PAL_RAMP(RAMP_WOOD, 0), 0);      /* the old path to it */
    for (int i = 0; i < 34; i++) { uint32_t h = tk_hash(i * 53u + 77); int x = (int)(h % TW), y = (int)gy + 3 + (int)((h >> 9) % 50); tk_line(x, y, x + (i & 1 ? 1 : -1), y - 2 - (y - (int)gy) / 18, PAL_RAMP(RAMP_GRASS, 1)); }
}

/* ================================================================ the same gate seen along the Wall, from close by. The Wall is on the left and runs away from us.
 * A point of it: u = how far away, v = how high (units); GP_U = the middle of the gate; w = how far to the side of us the Wall is. All in screen pixels */
#define GP_U 66.0f
static const struct { float vx, hy, f, w, e; } GP = { 118, 57, 120, 39, 41 };
static inline float gp_x(float u, float in) { return GP.vx - GP.f * (GP.w + in) / u; }
static inline float gp_y(float u, float v) { return GP.hy - GP.f * (v - GP.e) / u; }
static inline void gp_quad(float in, float u0, float v0, float u1, float v1, uint8_t c, uint8_t ol) { wd_quad(gp_x(u0, in), gp_y(u0, v0), gp_x(u1, in), gp_y(u1, v0), gp_x(u1, in), gp_y(u1, v1), gp_x(u0, in), gp_y(u0, v1), c, ol); }
static inline void gp_stones(float from, float to) {
    for (int r = 0; r < 14; r++) for (float u = 20 + (r & 1) * 8; u < to; u += 16) { float a = u + 0.4f, b = u + 15.6f; if (b < from) continue; if (a < from) a = from; if (b > to) b = to; if (b - a < 1) continue; uint32_t q = tk_hash((uint32_t)(r * 131 + (int)(u * 0.125f) * 17)); gp_quad(0, a, r * 9.5f + 0.4f, b, r * 9.5f + 9.0f, GT_ST(q % 5 == 0 ? 2 : 1), 0); if (q % 7 < 3 && u < 120) gp_quad(0, a, r * 9.5f + 8.5f, b, r * 9.5f + 9.0f, GT_ST(2), 0); }
}
static inline void gt_gate_along(float smudge) {
    const uint8_t iron = PAL_PAINT(PAINT_JET, 2), bar = PAL_PAINT(PAINT_CHARCOAL, 0), ed = PAL_PAINT(PAINT_CHARCOAL, 1), gold = PAL_PAINT(PAINT_CARAMEL, 0); const float U = GP_U, D = 3; wd_cam(120, 80, 1);
    gp_quad(0, 26, 0, 1600, 128, GT_ST(0), 0); gp_stones(26, 190);
    for (int r = 0; r < 14; r++) for (float u = 190; u < 900; u *= 1.16f) { uint32_t q = tk_hash((uint32_t)(r * 131 + (int)u * 7)); if (q % 4) gp_quad(0, u, r * 9.5f + 0.4f, u * 1.16f, r * 9.5f + (u < 420 ? 8.4f : 9.0f), GT_ST(q % 9 == 0 ? 2 : 1), 0); }      /* further off, only the courses */
    for (float u = 150; u < 420; u += 12) wd_tri(gp_x(u, 0), gp_y(u, 127), gp_x(u + 12, 0), gp_y(u + 12, 127), gp_x(u + 6, 0), gp_y(u + 6, 138), GT_ST(1));
#define DQ(u0, v0, u1, v1, c, ol) gp_quad(D, U + (u0), v0, U + (u1), v1, c, ol)
    for (int i = 0; i < 17; i++) { float a = -17 + i * 2, m = a + 1, top = 52 + 15 * sqrtf(1 - m * m / 290.0f); DQ(a, 0, a + 2.05f, top, iron, 0); }                                 /* the door, set back in its arch */
    for (int k = -2; k <= 2; k++) { float top = 62 - (k * k) * 1.6f; DQ(k * 7 - 0.7f, 0, k * 7 + 0.7f, top, bar, 0); DQ(k * 7 - 0.7f, 0, k * 7 - 0.2f, top, ed, 0); }
    for (int k = 0; k < 2; k++) DQ(-16.6f, k ? 2.6f : 32.6f, 16.6f, k ? 5.6f : 35.6f, bar, INK);
    DQ(-9.4f, 38.0f, 9.4f, 47.4f, PAL_PAINT(PAINT_BONE, 1), INK); for (int k = 0; k < 2; k++) DQ(-7 + k, 44.0f - k * 3.6f, 6 - k, 45.7f - k * 3.6f, PAL_PAINT(PAINT_BLOOD, 2), 0);
    DQ(-6, 23, 6, 30.6f, ed, INK); DQ(-5, 24, 5, 29.6f, PAL_PAINT(PAINT_JET, 0), 0); for (int k = 0; k < 4; k++) DQ(-4.1f + k * 2.4f, 23.8f, -3.2f + k * 2.4f, 29.8f, PAL_GRAY_D, 0);
    DQ(-4.2f, 12.4f, 4.2f, 22.0f, ed, INK); { float x = gp_x(U, D), y = gp_y(U, 17.9f); wd_blob(x, y, 1.7f, 2.7f, 0, PAL_PAINT(PAINT_JET, 0), 0); DQ(-1.0f, 14.4f, 1.0f, 17.6f, PAL_PAINT(PAINT_JET, 0), 0); }
    DQ(-2.8f, 13.0f, 2.8f, 14.4f, PAL_GRAY_D, INK);
    if (smudge > 0) { int x = (int)gp_x(U, D), y = (int)gp_y(U, 14.7f); tk_rect(x - 2, y, 4, 1, PAL_PAINT(PAINT_BONE, 1)); tk_rect(x - 1, y - 1, 2, 1, PAL_UI_CREAM); tk_px(x + 2, y + 1, PAL_PAINT(PAINT_BONE, 1)); tk_px(x - 3, y + 2, PAL_PAINT(PAINT_BONE, 0)); }
    for (int k = 0; k < 7; k++) { float u = k % 2 ? 11.6f : -11.6f, v = 52 - k * 6.9f; wd_blob_ol(gp_x(U + u, D), gp_y(U + u, v + 2.4f), 1.9f, 3.4f, 0, iron, PAL_GRAY_D, WB_OUT); DQ(u - 2.2f, v - 2.2f, u + 2.2f, v + 1.8f, gold, INK); DQ(u - 1.9f, v + 0.6f, u + 1.9f, v + 1.4f, PAL_PAINT(PAINT_HONEY, 0), 0); }
#undef DQ
    /* the stone the door is set in: the far side of the opening shows its depth, the near side covers the door's edge */
    wd_quad(gp_x(U + 17, D), gp_y(U + 17, 0), gp_x(U + 17, 0), gp_y(U + 17, 0), gp_x(U + 17, 0), gp_y(U + 17, 54), gp_x(U + 17, D), gp_y(U + 17, 54), PAL_PAINT(PAINT_JET, 1), 0);
    gp_quad(0, 26, 0, U - 17, 128, GT_ST(0), 0); gp_stones(26, U - 24);
    for (int k = 0; k < 6; k++) for (int q = 0; q < 2; q++) gp_quad(0, q ? U + 17 : U - 24, k * 8.7f, q ? U + 24 : U - 17, k * 8.7f + 8.5f, GT_ST(k & 1 ? 3 : 2), GT_ST(0));
    for (int i = 0; i < 10; i++) { float a = 3.14159265f * i / 10, b = 3.14159265f * (i + 1) / 10; float u[4] = { U + 17 * cosf(a), U + 24 * cosf(a), U + 24 * cosf(b), U + 17 * cosf(b) }, v[4] = { 52 + 15 * sinf(a), 52 + 21.5f * sinf(a), 52 + 21.5f * sinf(b), 52 + 15 * sinf(b) }; wd_quad(gp_x(u[0], 0), gp_y(u[0], v[0]), gp_x(u[1], 0), gp_y(u[1], v[1]), gp_x(u[2], 0), gp_y(u[2], v[2]), gp_x(u[3], 0), gp_y(u[3], v[3]), GT_ST(i & 1 ? 2 : 3), GT_ST(0)); }
}
/* the breath goes through the keyhole a little at a time. left 1..0 = how much of it is still on this side; go 0..1 = one small push: a tongue of it slips across and in.
 * (hx, hy) = the hole. It stays a whole puff all the time, only a smaller one */
static inline void gt_puff_in(float hx, float hy, float y0, float r, float sag, float left, float go, float pink) {
    float q = sqrtf(left > 0 ? left : 0), R = r * (0.30f + 0.70f * q), x = hx - (R * 1.12f + 2.1f * q + 0.1f), y = lerp(hy, y0, q), e = sinf(3.14159265f * go); if (left <= 0.001f) { R = 0; x = hx; y = hy; }
    if (go > 0 && go < 1) {
        const uint8_t ol = PAL_PAINT(PAINT_GRAPE, 0), m = PAL_PAINT(PAINT_LAVENDER, 1), dk = PAL_PAINT(PAINT_LAVENDER, 0); const float o = 0.9f / wd_z, xe = x + R * 0.72f, w = 0.35f + 0.24f * R; float px[7], py[7], pr[7]; int n = 0;
        for (int i = 0; i < 7; i++) { float u = go * 1.9f - 0.9f * i / 6; if (u <= 0 || u >= 1) continue; px[n] = lerp(xe, hx, u); py[n] = lerp(y + 0.15f * R, hy, u) - 0.9f * sinf(3.14159265f * u); pr[n] = w * (1 - 0.55f * u) * (0.6f + 0.4f * e); n++; }
        for (int i = 0; i < n; i++) wd_blob(px[i], py[i], pr[i] * 1.25f + o, pr[i] + o, 0, ol, 0);
        for (int i = 0; i < n; i++) wd_blob(px[i], py[i], pr[i] * 1.25f, pr[i], 0, dk, 0);
        for (int i = 0; i < n; i++) wd_blob(px[i], py[i] - 0.15f * pr[i], pr[i] * 1.05f, pr[i] * 0.7f, 0, m, 0);
    }
    if (R > 0) gt_puff(x + 0.25f * e, y, R, sag, 0.05f + 0.10f * e, 1 + 0.10f * e, 1 - 0.09f * e, pink);
}
#endif

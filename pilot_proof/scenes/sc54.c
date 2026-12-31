/* sc54.c - SC54 (4-06) THE MINGLE CRATE. "I didn't cry." "I did a little." "...Not even one teeny firework?"
 * He looks at the crate, at the Wall, and at his own paw, which is on his pocket already. The sparkler he took "to keep safe"
 * in SC23 comes out again. "One. A small one. For the patrol." Then: "Patrol! Three steps back!", and one for Mr. Flops.
 * Fuzz's last candle lights it, it lights Pip's face, and that was all he meant to do. DO NOT OPEN: he opens it.
 * The first half belongs to PIP's tune, plucked, a third slower than at 19:40. From "For the patrol" on it's the MAYOR's, at 75: one bar is
 * 3.2 s, its three quick notes are 8 frames apart, and they are the three steps. The bar lines carry the rest: it catches on bar 1, the lid
 * creaks on bar 2, the dust comes off in bar 3, Sunny has the rocket on bar 4. SC55 goes on with bar 5. */
#include "gate_set.h"
#include "pocket.h"
#include "crate_acting.h"
#include "launch_props.h"
#define SHOTS(X) X(a_empty, 2.0) X(b_cry, 2.5) X(c_ask, 3.1) X(c_wall, 0.6) X(c_down, 0.7) X(d_pocket, 1.8) X(e_one, 2.2) X(f_patrol, 1.3) X(g_hop, 0.8) X(h_steps, 3.7) \
    X(i_light, 1.5) X(j_face, 0.8) X(k_mind, 1.7) X(l_open, 1.6) X(m_nest, 1.7) X(n_pink, 2.5) X(o_arms, 1.8) X(p_off, 1.7)
#include "scene_tl.h"
#undef SHOT
#define SHOT(name, ...) \
    void scene_##name(int f, int n) { float ta = (float)tk_scene_start(#name) + f / 30.0f; (void)n; G0 = ta - f / 30.0f; __VA_ARGS__ } \
    void scene_##name##_audio(double t0, double dur) { (void)t0; (void)dur; }
static float G0;
static float tm(float f) { return fmaxf(f / 30, G0); }
#define bump fz_bump
#define BAR(k) (16.4f + 3.2f * (k))
#define NT(k) (0.266667f * (k))                                        /* a third of a beat: the grid of all of it */
static const float P1 = 2.05f, P2 = 3.27f, P3 = 4.70f, T_OUT = 6.5f, L_CR = 6.80f, L_WALL = 7.32f, L_DOWN = 8.36f, T_CRINK = 10.0f, M1 = 10.85f, M2 = 11.78f, M3 = 12.95f, T_EARS = 14.0f, T_HOP = 14.2f, P4 = 15.0f,
    T_S4 = 17.6f, T_NANA = 18.266667f, T_LIT = 19.6f, T_GIVE = 21.70f, T_OPEN = 22.8f, T_TAKE = 25.2f, T_BLOW = 26.40f, T_PINK = 26.8f, T_SHUT = 28.4f, T_ARMS = 29.2f;
#define MX 7.0f                                                        /* he has come down: he stands on the grass, and looks up at Pip */
#define MY 5.0f
#define MS 0.90f
#define FX (-19.0f)                                                    /* Fuzz */
#define NX 95.0f                                                       /* Nana */

static float mouth54(float t) {                                        /* his lines. Quiet, so the beak never opens far */
    static const struct { const char *id; float a, d; } L[3] = { { "a4_06_mayor_01", 10.85f, 0.50f }, { "a4_06_mayor_02", 11.78f, 0.90f }, { "a4_06_mayor_03", 12.95f, 1.05f } }; float m = 0;
    for (int i = 0; i < 3; i++) { float u = t - L[i].a; if (u >= 0 && u < L[i].d + 0.1f) m = fmaxf(m, lip(L[i].id, (int)(u * 30 + 0.5f), (int)(L[i].d * 30))); } return 0.62f * m;
}
static void words54(float t) {
    fa_caption("I didn't cry.", t, 2.0f, P2 - 2.0f); fa_caption("I did a little.", t, P2, 1.20f); fa_caption("...Not even one teeny firework?", t, P3, 1.85f);
    fa_caption("One.", t, M1, 0.86f); fa_caption("A small one.", t, M2, 1.10f); fa_caption("For the patrol.", t, M3, 1.20f); fa_caption("Patrol! Three steps back!", t, P4, 1.34f);
}
static float pmouth(float t) { return lip("sc54_scratch", (int)((t - P1) * 30 + 0.5f), 28) + lip("sc54_scratch", (int)((t - P2) * 30 + 0.5f), 29) + lip("sc54_scratch", (int)((t - P3) * 30 + 0.5f), 48) + lip("sc54_scratch", (int)((t - P4) * 30 + 0.5f), 38); }

/* ------------------------------------------------ the bandstand, emptied. The last candle is the light, until the sparkler is */
static void night54(float t, float gx, float gy, float lit) {          /* (gx, gy) = the flame; lit = the sparkler burns, somebody else draws its light */
    (void)t; pa_reset(); ca_stage(24.5f); if (lit <= 0) gt_glow(gx, gy, 1); fz_steps(); lp_boards();
}
static void light54(float x, float y, float t, float k) { lp_light(x, y, k * lp_flick(t)); fz_steps(); lp_boards(); }

/* ------------------------------------------------ the Mayor. Not the host any more: small movements, the fan folded */
static float down54(float t) { return fz_c01((t - 1.10f) / 0.50f); }
static void him(float f, Mayor *m, void *ctx) {
    (void)ctx; float t = tm(f); mayor_default(m, MX, MY, MS, f); m->flip = 1; m->front = 0.42f; m->expr = MX_NEUTRAL; m->fan = 0.16f; m->flutter = 0.05f; m->armL = 0.30f; m->armR = 0.22f; m->mouth = mouth54(t);
    if (G0 < 1.9f) {                                                   /* along the stage, and off its edge with one flap */
        float w = fz_c01(t / 1.10f), u = down54(t), hit = t > 1.60f ? k_spring(f, 48, 1, 1.1f, 0.17f) : 0; m->x = -31; m->y = Y_STAGE; m->front = 0.30f; mayor_act_walk(m, 29.0f * w, 29.0f);
        if (u > 0) { float fl = sinf(3.14159f * u); m->x = lerp(-2, MX, u); m->y = lerp(Y_STAGE, MY, u * u) - 7.5f * fl; m->armL = 0.3f + 1.7f * fl + 0.5f * sinf(t * 38) * fl; m->armR = 0.22f + 1.7f * fl + 0.5f * sinf(t * 38) * fl; m->fan = 0.16f + 0.5f * fl; m->footL = m->footR = 1.2f * fl; }
        m->squash *= 1 - 0.07f * bump(t, 1.0f, 0.12f) - 0.11f * hit; m->look_x = 0.7f; m->look_y = -0.4f; m->head_pitch = -0.12f * u; return;
    }
    if (G0 < 8.8f) {                                                   /* he looks up at the question. Crate. Wall. And down */
        float cr = seg(t, L_CR, L_CR + 0.12f), wl = seg(t, L_WALL, L_WALL + 0.20f), dn = seg(t, L_DOWN, L_DOWN + 0.20f), up = 1 - cr, ask = bump(t, P3 + 0.75f, 0.6f); m->look_x = lerp(lerp(0.80f, 0.95f, cr), lerp(1, -0.25f, dn), wl); m->look_y = lerp(lerp(-0.85f, 0.30f, cr), lerp(-0.20f, 1, dn), wl);
        m->head_pitch = lerp(lerp(-0.30f, 0, cr), lerp(-0.12f, 0.0f, dn), wl); m->head_dy = lerp(0, 1.5f, dn) + 0.5f * cr * (1 - wl); m->head_tilt = 0.05f * ask * up + 0.05f * cr * (1 - wl); m->front = lerp(0.42f, 0.0f, wl * (1 - dn)); m->head_dx = 1.3f * wl * (1 - dn); m->front = lerp(m->front, 0.48f, dn); m->brow_up = 0.45f * up + 0.15f * cr + 0.5f * bump(t, L_DOWN + 0.16f, 0.5f);
        m->blink = fmaxf(fmaxf(bump(t, L_CR - 0.02f, 0.16f), bump(t, L_WALL - 0.02f, 0.18f)), bump(t, L_DOWN - 0.02f, 0.18f)); m->still = 0.6f; return;
    }
    if (G0 < 12.7f) {                                                  /* "One." To it, not to Pip. "A small one." To Pip */
        float in = seg(t, 10.7f, 10.9f), pp = seg(t, 11.45f, 11.68f), nod = bump(t, M1 + 0.02f, 0.44f), sm = seg(t, M2 - 0.05f, M2 + 0.15f); m->front = 0.52f; m->look_x = lerp(0.85f, 0.75f, pp); m->look_y = lerp(0.35f, -0.85f, pp); m->head_dy = lerp(0.9f, 0, pp) + 0.8f * nod; m->head_pitch = -0.24f * pp; m->head_tilt = lerp(0.04f, -0.03f, pp);
        m->brow_up = 0.2f * in + 0.35f * pp + 0.25f * bump(t, M2 + 0.2f, 0.5f); m->expr = sm > 0.5f ? MX_FIXED : MX_NEUTRAL; m->blink = fmaxf(bump(t, 11.43f, 0.18f), bump(t, M1 - 0.12f, 0.16f)); m->armL = 0.34f; m->fan = 0.16f + 0.10f * sm; return;
    }
    if (G0 < 15) {                                                     /* "For the patrol." A paw to the brim: he means it */
        float sal = seg(t, M3 + 0.28f, M3 + 0.50f) * (1 - seg(t, 14.25f, 14.55f)), hop = seg(t, T_HOP, T_HOP + 0.2f), ld = seg(t, T_HOP + 0.25f, T_HOP + 0.6f); m->front = 0.46f; m->lean = 0.07f * seg(t, M3 - 0.1f, M3 + 0.25f) * (1 - hop); m->expr = MX_FIXED; m->look_x = 0.95f; m->look_y = lerp(-0.80f, 0.1f, ld); m->head_pitch = -0.22f * (1 - ld); m->brow_up = 0.45f; m->fan = 0.30f; m->head_dy = 0.6f * bump(t, M3 + 0.55f, 0.5f); m->armL = 0.34f; (void)sal; m->squash = 1 - 0.03f * bump(t, 13.9f, 0.3f); return;
    }
}
/* the wing that does something. i = 1 near (screen right), 0 far */
static void hand54(Mayor *m, int near, float x, float y, float w) { float ax, ay; if (w <= 0) return; mayor_hand_at(m, near, &ax, &ay); x = lerp(ax, x, w); y = lerp(ay, y, w); if (near) mayor_near_hand(m, x, y, NULL, NULL); else mayor_far_hand(m, x, y, NULL, NULL); }

/* ------------------------------------------------ the others: left of him, by the light */
static void bones54(float t) {
    Bones b; bones_default(&b, -60, Y_STAGE, 1, 0); bones_lod = 1; b.open = 1; b.jaw = 0.10f; b.look = 0.7f; b.skull_tilt = 0.05f; b.hip_dy = 1.0f + 0.12f * sinf(t * 1.7f); b.hitL = b.hitR = 0.10f; bones_draw(&b);
}
static void sunny54(float t, float x) {
    Skin k = sk_sunny(); k.s = 0.92f; k.rim = PAL_PAINT(PAINT_HONEY, 2); k.rim_side = 1; Pose p; ca_pose(&p, x, 5.4f, 0.34f, 0.8f, -0.25f); p.browL = p.browR = 0.32f; act_idle(&p, t * 30, 12, 0.3f); rig_draw(&k, &p, NULL, t * 30); Pet q; memset(&q, 0, sizeof q); rig_pet_rest(&q, rig_head_x, rig_top_y + 1.35f, 0.66f, t * 30); q.horn = 1; q.look_x = 0.8f; q.look_y = -0.3f; rig_shadow = 0; rig_pet_draw(&q); pa_reset();
}
/* Fuzz. side 0/1 = the paw with the candle, (cx, cy) = where it is; out = both arms straight out; (rx, ry, rw) = the other paw */
static float fz_px[2], fz_py[2];
typedef struct { float x; int side; float cx, cy, out, gaze, gy, wide; int still; float rx, ry, rw, lean, shut, hit; } Fz;
static void fuzz_s(float t, Fz z) {
    Skin k = sk_fuzz(); k.rim = PAL_PAINT(PAINT_HONEY, 2); k.rim_side = z.side ? 1 : -1; Pose p; ca_pose(&p, z.x, 5, 0.30f * z.gaze, z.gaze, z.gy); p.browL = p.browR = 0.22f + 0.35f * z.wide; if (!z.still) act_idle(&p, t * 30, 17, 0.3f); if (z.wide > 0.5f) { p.eyes = EY_WIDE; p.mshape = MO_FLAT; p.blink = 0; }
    p.pawL = p.pawR = PW_HOLD; p.lean = z.lean; p.sq = 1 - 0.07f * z.hit; if (z.shut > 0.5f) p.eyes = EY_SQUINT; if (z.out < 1) rig_contact(&p, z.side, z.cx, z.cy, 1 - z.out, z.side ? -1 : 1); if (z.rw > 0) rig_contact(&p, 1 - z.side, z.rx, z.ry, z.rw, z.side ? 1 : -1);
    if (z.out > 0) { p.armL = lerp(p.armL, 1.60f, z.out); p.armR = lerp(p.armR, 1.60f, z.out); p.elbL = lerp(p.elbL, 0, z.out); p.elbR = lerp(p.elbR, 0, z.out); p.shrugL = p.shrugR = 0.4f * fminf(1, z.out); }
    rig_draw(&k, &p, NULL, z.still ? 0 : t * 30); for (int i = 0; i < 2; i++) { fz_px[i] = rig_hand_x[i]; fz_py[i] = rig_hand_y[i]; }
    float hx = rig_hand_x[z.side], hy = rig_hand_y[z.side]; gt_candle(hx, hy + 0.2f, 0, 2.35f + 0.08f * sinf(t * 13), hg_lick(t)); wd_blob_ol(hx, hy + 1.0f, 2.0f, 1.45f, 0, k.fur, INK, WB_OUT | WB_SHADE);
}
static void fuzz54(float t, float gaze, float gy) { Fz z; memset(&z, 0, sizeof z); z.x = FX; z.side = 1; z.cx = FX + 9.6f; z.cy = -7.6f; z.gaze = gaze; z.gy = gy; fuzz_s(t, z); }
static void nana54(float t, float x, float y, float look, float gy) { Skin k = sk_nana(); Pose p; ca_pose(&p, x, y, 0.4f * look, look, gy); p.mshape = MO_SMILE; p.smile = 0.25f; p.armL = p.armR = 0.5f; act_idle(&p, t * 30, 21, 0.3f); rig_draw(&k, &p, NULL, t * 30); }

/* ------------------------------------------------ Pip, up there */
static void pip54(float t, int close) {
    Pose p; const float up = 1 - seg(t, 24, 25); (void)up; float swing = 1 - 0.75f * seg(t, 3.0f, 3.5f), did = fa_beat(t, 3.05f, 3.30f, 4.35f, 4.60f), ask = fa_beat(t, P3 - 0.12f, P3 + 0.15f, 13.9f, 14.0f), teeny = bump(t, P3 + 0.62f, 0.8f), ear = seg(t, T_EARS, T_EARS + 0.09f), pop = t > T_EARS ? k_spring(t * 30, T_EARS * 30, 1, 1.05f, 0.15f) : 0;
    cr_sit(&p, CR_PX, t, 0.9f * swing * (1 - 0.6f * seg(t, T_OUT, T_OUT + 0.4f))); p.browL = p.browR = lerp(0.24f, 0.50f, fmaxf(did, ask)); p.ears = lerp(0.86f, 0.55f, did) * (1 - ask) + ask * 0.78f; p.ears = lerp(p.ears, 1.12f + 0.10f * pop, ear); p.lid = 0.30f * (1 - did) * (1 - ask);
    float g = lerp(lerp(-0.12f, 0.05f, did), -0.80f, ask), gy = lerp(lerp(-0.12f, 0.85f, did), 0.55f, ask); act_focus(&p, lerp(lerp(-0.10f, 0, did), -0.42f, ask), g, gy, 1); p.head_pitch = lerp(lerp(-0.16f * bump(t, P1 - 0.1f, 1.1f), 0.40f, did), 0.10f, ask); p.head_tilt = lerp(0, -0.10f, teeny) + 0.05f * did; p.shrugL = p.shrugR = 0.9f * teeny - 0.5f * did; p.sq = 1 - 0.03f * did + 0.05f * ear + 0.05f * pop;
    float m = pmouth(t); p.mshape = MO_FLAT; if (m > 0.03f) { p.mshape = MO_SAY; p.say = SAY_SMALL; p.mouth = fminf(1, m * (t > P2 ? 0.75f : 1)); } if (ear > 0.5f) { p.eyes = EY_WIDE; p.mshape = MO_OPEN; p.mouth = 0.55f; p.lid = 0; }
    p.blink = fmaxf(bump(t, 3.06f, 0.16f), fmaxf(bump(t, 4.36f, 0.16f), bump(t, 7.9f, 0.16f)));
    cr_lap(&p, CR_PX, CR_PY); if (did > 0) { p.contact_y[0] -= 0.3f * did; p.contact_y[1] -= 0.3f * did; } cr_draw(&p, t * 30, 1); Skin k = gn_pip_skin(); cr_lap_flops(lerp(0.30f, 0.12f, did) * (1 - ask), 0.2f * sinf(t * 2.2f) - 0.4f * teeny - 0.5f * ear, k.fur); (void)close;
}

SHOT(a_empty, {
    wd_cam(21, -28, 1.33f); night54(ta, FX + 9, -15, 0); set_crate(CR_X, CR_Y, 1, 1); bones54(ta); Mayor m; mayor_solve(him, NULL, ta * 30, &m); float u = down54(ta);
    if (u <= 0) mayor_draw(&m);
    sunny54(ta, -44); fuzz54(ta, 0.5f, -0.2f); if (u > 0) { wd_blob(m.x, MY + 0.8f, 9 * (0.6f + 0.4f * u), 1.3f, 0, PAL_PAINT(PAINT_JET, 0), 0); mayor_draw(&m); } pa_reset(); pip54(ta, 0); nana54(ta, NX, 4.4f, -0.8f, -0.1f); words54(ta);
})
SHOT(b_cry, { float z = 4.5f + 0.25f * seg(ta, 2.0f, 4.5f); wd_cam(CR_PX, -37.6f, z); night54(ta, FX + 9, -15, 0); set_crate(CR_X, CR_Y, 1, 1); pip54(ta, 1); words54(ta); })
/* the question, and what he does with it. Nobody helps him */
static void ask54(float t) {
    wd_cam(27, -25.4f, 2.95f); night54(t, FX + 9, -15, 0); set_crate(CR_X, CR_Y, 1, 1); fuzz54(t, 0.6f, -0.2f); Mayor m; mayor_solve(him, NULL, t * 30, &m); hand54(&m, 1, MX - 1.0f, MY - 13.5f, seg(t, 7.0f, 7.5f)); wd_blob(MX, MY + 0.8f, 9, 1.3f, 0, PAL_PAINT(PAINT_JET, 0), 0); mayor_draw(&m); pa_reset(); pip54(t, 1); words54(t);
}
SHOT(c_ask, { ask54(ta); })
SHOT(c_wall, { tk_clear(PAL_PAINT(PAINT_JET, 0)); gt_sky(ta, 70); wd_cam(120, 80, 1); nf_halo(60, 58, 10, 110, PAL_PAINT(PAINT_GRAPE, 0), 0.40f); gt_wall(-10, 250, 186, 124, 2.0f); })          /* what he sees over there: stones, and nothing above them */
SHOT(c_down, { ask54(ta); })
/* his paw is on the pocket already. HOLD 21. Crinkle */
SHOT(d_pocket, {
    float in = seg(ta, T_CRINK - 0.03f, T_CRINK + 0.12f); float out = seg(ta, T_CRINK + 0.20f, T_CRINK + 0.62f); int shut = ta < T_CRINK + 0.03f; float br = 0.8f * sinf(ta * 2.2f); float dy = br + 2.0f * bump(ta, T_CRINK, 0.2f); float tug = 10 * seg(ta, T_CRINK + 0.20f, T_CRINK + 0.34f) * (1 - seg(ta, T_CRINK + 0.36f, T_CRINK + 0.50f));
    float wx = lerp(lerp(92, 98, in), 232, out * out); float wy = lerp(lerp(98, 86, in), -56, out * out) + dy; pk_cloth(dy);
    if (shut) pk_shut(dy, 0); else { pk_back(dy); sp_save(); float x = PK_X + 7; float y = PK_Y + dy + 12 - tug; wd_quad(x - 15, y - 16, x + 14, y - 19, x + 16, y + 20, x - 13, y + 23, PAL_GRAY_L, PAL_GRAY_D); wd_line(x - 14, y + 2, x + 15, y - 1, 1, PAL_GRAY); if (out <= 0.02f) sp_sparkler(PK_X - 8, PK_Y + dy + 58, 6.4f, -1.46f, SPK_WRAPPED, 0); sp_only(0, 0, TW, PK_CUT(dy)); pk_front(dy); if (out > 0.02f) { sp_save(); sp_sparkler(wx - 20, wy + 34 - 6 * out, 6.4f, -1.46f - 0.25f * out, SPK_WRAPPED, 0); if (out < 0.35f) { sp_only(0, 0, TW, PK_CUT(dy)); pk_front(dy); } } }
    pk_coat(); sp_wing_s(wx, wy, lerp(2.62f, 2.50f, in), 1.35f, 230);
})
/* he holds it up in front of him, still in its paper */
static void hold54(Mayor *m, float x, float y, float a) { hand54(m, 1, x, y, 1); mayor_draw(m); }
static void stick54(float a, int state, float t) { float hx = mayor_hand_x[1], hy = mayor_hand_y[1]; sp_sparkler(hx, hy - 0.4f, 0.92f, a, state, t); wd_blob_ol(hx, hy + 0.3f, 1.9f, 1.35f, 0, PAL_PAINT(PAINT_CARAMEL, 1), INK, WB_OUT | WB_SHADE); }
SHOT(e_one, {
    wd_cam(9.5f, -25.6f, 4.1f); night54(ta, FX + 9, -15, 0); set_crate(CR_X, CR_Y, 1, 1); Mayor m; mayor_solve(him, NULL, ta * 30, &m); float in = k_ease(ta, 10.62f, 10.92f); float lift = seg(ta, M2 - 0.05f, M2 + 0.2f); hold54(&m, MX + 12.0f + 1.2f * lift, lerp(MY - 8, MY - 18.0f - 1.8f * lift - 0.8f * bump(ta, M1, 0.4f), in), 0); stick54(lerp(-1.1f, -1.36f, in) + 0.08f * lift, SPK_WRAPPED, ta); pa_reset(); words54(ta);
})
SHOT(f_patrol, {
    wd_cam(25, -26.5f, 3.10f); night54(ta, FX + 9, -15, 0); set_crate(CR_X, CR_Y, 1, 1); Mayor m; mayor_solve(him, NULL, ta * 30, &m); float sal = seg(ta, M3 + 0.28f, M3 + 0.50f); hand54(&m, 0, MX - 9.6f, MY - 32.0f, sal); wd_blob(MX, MY + 0.8f, 9, 1.3f, 0, PAL_PAINT(PAINT_JET, 0), 0); hold54(&m, MX + 14, MY - 20.5f, 0); stick54(-1.28f, SPK_WRAPPED, ta); pa_reset(); pip54(ta, 1); words54(ta);
})
/* ------------------------------------------------ "Patrol! Three steps back!" */
static float back54(float t, float *lift, int *leg, float *hit) {       /* where Pip stands: 8 f apart, backwards, and one more later */
    static const float A[4] = { 16.4f, 16.666667f, 16.933333f, 17.6f }; float x = 61; *lift = 0; *leg = 0; *hit = 0; for (int k = 0; k < 4; k++) { float a = A[k] - 0.20f, u = fz_c01((t - a) / 0.20f); if (t < a) break; x += 7.4f * u * u * (3 - 2 * u); *lift = u < 1 ? sinf(3.14159f * u) : 0; *leg = k & 1; *hit = u >= 1 ? k_spring(t * 30, A[k] * 30, 1, 1.15f, 0.22f) : 0; } return x;
}
static void ground54(float t, float *hx, float *hy) {                   /* Pip from the hop on */
    Pose p; float lift, hit; int leg; float x = back54(t, &lift, &leg, &hit), y = 6; Skin k = gn_pip_skin(); float s = 0.66f, gx, gy, a = 0.12f, sway = 0, good = 1; int air = 0;
    if (t < T_HOP + 0.60f) {                                           /* off the crate, off the step, and down */
        float w = seg(t, T_HOP - 0.02f, T_HOP + 0.05f), u = fz_c01((t - T_HOP - 0.05f) / 0.24f), v = fz_c01((t - T_HOP - 0.35f) / 0.25f); pose_rest(&p, lerp(lerp(CR_PX, 57.5f, u), 61, v), lerp(lerp(CR_PY, -10, u * u), 6, v * v) - 7.0f * sinf(3.14159f * u) - 5.0f * sinf(3.14159f * v)); air = (u > 0 && u < 1) || v > 0; (void)w;
        p.eyes = EY_WIDE; p.mshape = MO_OPEN; p.mouth = 0.6f; p.ears = 1.1f; p.turn = 0.25f; act_focus(&p, 0.2f, 0.5f, 0.5f, 1); float fl = fmaxf(sinf(3.14159f * u), sinf(3.14159f * v)); p.armL = 0.5f + 1.5f * fl; p.armR = 0.5f + 0.9f * fl; p.elbL = p.elbR = 0; p.footL = p.footR = 1.2f * fl; p.sq = 1 + 0.07f * fl - 0.13f * bump(t, T_HOP + 0.29f, 0.10f); a = -0.1f - 1.5f * fl; sway = 0.6f * fl;
    } else {
        float land = k_spring(t * 30, (T_HOP + 0.6f) * 30, 1, 1.1f, 0.18f), of = seg(t, P4 - 0.10f, P4 + 0.08f), stop = fa_beat(t, P4 - 0.04f, P4 + 0.10f, 16.02f, 16.22f), wide = fa_beat(t, 16.05f, 16.2f, 17.0f, 17.2f), fl = fa_beat(t, 17.04f, 17.16f, 17.74f, 17.95f), ok = seg(t, 17.95f, 18.15f);
        pose_rest(&p, x, y - 1.3f * lift); p.eyes = EY_DOT; p.browL = p.browR = lerp(0.35f, -0.10f, of * (1 - fl)); p.scowl = 0.25f * of * (1 - fl) * (1 - ok); p.ears = 1.04f + 0.10f * hit; p.turn = -0.28f; act_focus(&p, lerp(-0.30f, 0.28f, fl), lerp(-0.75f, 0.70f, fl), lerp(-0.12f, 1, fl), 1); p.head_tilt = 0.10f * fl; p.head_pitch = -0.14f * of * (1 - fl) + 0.35f * fl; p.lean = 0.05f * of * (1 - fl);
        p.sq = 1 - 0.14f * land * (t < P4 + 0.2f) - 0.08f * hit + 0.03f * lift; if (leg) p.footR = 3.4f * lift; else p.footL = 3.4f * lift; p.armR = 0.45f; p.armL = 0.40f;
        p.armL = lerp(p.armL, 2.35f, stop); p.elbL = lerp(-0.2f, 0.10f, stop); p.armL = lerp(p.armL, 1.35f, wide); p.armR = lerp(p.armR, 1.35f, wide); if (ok > 0) p.mshape = MO_SMILE; else p.mshape = MO_FLAT; float m = pmouth(t); if (m > 0.03f) { p.mshape = MO_SAY; p.say = SAY_WIDE; p.mouth = fminf(1, 1.15f * m); } if (ok > 0) p.smile = 0.5f * ok;
        a = 0.12f + 0.36f * wide + 0.25f * hit * wide - 0.75f * bump(t, 17.38f, 0.30f); sway = 0.4f * hit; p.blink = bump(t, 17.08f, 0.13f);      /* the fourth is his: his feet go first */
    }
    /* Mr. Flops hangs from the other paw here: the side Nana is on */
    if (air) rig_shadow = 0;
    sp_save(); rig_draw(&k, &p, NULL, t * 30); float hx0 = rig_head_x, hy0 = rig_head_y; sp_only(0, 0, 0, 0); nf_wax(hx0 + 4.3f, hy0 - 3.7f, k.s, -0.42f); rig_draw(&k, &p, NULL, t * 30); rig_shadow = PAL_PAINT(PAINT_NAVY, 0); sp_flops_grip(s, a, 0, &gx, &gy); sp_flops(rig_hand_x[1] - gx, rig_hand_y[1] - gy, s, a, good, sway, 0, 0); rig_grip(1, 0.5f, 0.7f); if (hx) { *hx = hx0; *hy = hy0; }
}
SHOT(g_hop, {
    wd_cam(48, -21, 2.25f); night54(ta, FX + 9, -15, 0); set_crate(CR_X, CR_Y, 1, 1); Mayor m; mayor_solve(him, NULL, ta * 30, &m); hand54(&m, 0, MX - 9.6f, MY - 32.0f, 1 - seg(ta, 14.25f, 14.5f)); wd_blob(MX, MY + 0.8f, 9, 1.3f, 0, PAL_PAINT(PAINT_JET, 0), 0); hold54(&m, MX + 14, MY - 20.5f, 0); stick54(-1.28f, SPK_WRAPPED, ta); pa_reset(); nana54(ta, NX, 4.4f, -0.8f, -0.1f); ground54(ta, NULL, NULL);
})
static void nana_steps(float t) {                                       /* she says nothing. She takes one too */
    Skin k = sk_nana(); Pose p; float u = fz_c01((t - T_NANA + 0.24f) / 0.24f), hit = t > T_NANA ? k_spring(t * 30, T_NANA * 30, 1, 1.0f, 0.2f) : 0, look = fa_beat(t, 17.78f, 17.92f, 19, 19.2f), lf = u < 1 ? sinf(3.14159f * u) : 0; ca_pose(&p, NX + 5 + 5.0f * u * u * (3 - 2 * u), 4.4f, lerp(-0.45f, -0.30f, look), lerp(-0.85f, -0.75f, look), lerp(0.25f, 0.45f, look)); p.mshape = MO_SMILE; p.smile = 0.25f + 0.35f * seg(t, T_NANA, T_NANA + 0.2f); p.armL = p.armR = 0.5f - 0.12f * lf; p.footR = 2.2f * lf; p.sq = 1 - 0.04f * hit; p.blink = fmaxf(bump(t, 17.8f, 0.16f), bump(t, 15.7f, 0.16f)); rig_draw(&k, &p, NULL, t * 30);
}
SHOT(h_steps, { wd_cam(82, -12.6f, 3.25f); night54(ta, FX + 9, -15, 0); set_crate(CR_X, CR_Y, 1, 1); nana_steps(ta); ground54(ta, NULL, NULL); words54(ta); })
/* ================================================================ the second half: it is lit */
#define F2 (-25.0f)                                                    /* Fuzz, while he minds it */
#define M2X 12.0f                                                      /* the Mayor, as far away from the thing as his wing is long */
#define M3X 9.0f                                                       /* up on the stage, beside the crate */
#define T_BACK 30.0f                                                   /* he has it back */
static float lid54(float t) {                                          /* three creaks and it falls open; at the end he shuts it */
    float a = 0.10f * seg(t, T_OPEN, T_OPEN + 0.10f) + 0.11f * seg(t, T_OPEN + NT(1), T_OPEN + NT(1) + 0.10f) + 0.12f * seg(t, T_OPEN + NT(2), T_OPEN + NT(2) + 0.10f), f = fz_c01((t - 23.44f) / 0.18f); a = lerp(a, 1, f * f); if (t > 23.62f) a -= 0.05f * fabsf(k_spring(t * 30, 23.62f * 30, 1, 1.0f, 0.2f));
    if (t > 28.06f) { float p = seg(t, 28.06f, 28.24f), d = fz_c01((t - 28.24f) / 0.16f); a = lerp(lerp(1, 0.72f, p), 0, d * d); if (t >= T_SHUT) a = 0.035f * fabsf(k_spring(t * 30, T_SHUT * 30, 1, 1.2f, 0.25f)); } return a;
}
static void crate54(float t) { float a = lid54(t); lp_lid(CR_X, CR_Y, a); if (a > 0.03f) lp_inside(CR_X, CR_Y, a); set_crate(CR_X, CR_Y, 1, 1); if (a > 0.03f) lp_straw_edge(CR_X, CR_Y); }
static void him2(float f, Mayor *m, void *ctx) {
    (void)ctx; float t = tm(f); mayor_default(m, M2X, MY, MS, f); m->flip = 1; m->front = 0.42f; m->expr = MX_NEUTRAL; m->fan = 0.16f; m->flutter = 0.05f; m->armL = 0.30f; m->armR = 0.22f;
    if (G0 < 19) {                                                     /* he turns to Fuzz. The rest of him would rather stay */
        float in = seg(t, 18.72f, 19.10f), li = k_back(t, T_LIT, T_LIT + 0.14f, 0.4f) * (t >= T_LIT), ok = seg(t, 19.86f, 20.08f); m->flip = -1; m->front = 0.36f; m->lean = -0.07f * in - 0.10f * li + 0.09f * ok; m->head_dx = -1.6f * in - 1.6f * li + 1.4f * ok; m->look_x = 1; m->look_y = 0.25f; m->expr = t < T_LIT + 0.28f && in > 0.5f ? MX_SQUINT : t < T_LIT + 0.28f ? MX_NEUTRAL : MX_HAPPY; m->fan = 0.16f + 0.55f * li * (1 - 0.5f * ok); m->flutter = 0.05f + 0.6f * li * (1 - ok); m->brow_up = 0.2f + 0.5f * ok; m->squash = 1 - 0.03f * in + 0.04f * li * (1 - ok); m->hat_tilt = -0.05f * li; m->sweat = 0.6f * in; m->armL = 0.55f; m->reachL = 0; return;
    }
    if (G0 < 22) {                                                     /* DO NOT OPEN, it says. Well */
        float lk = seg(t, 21.34f, 21.50f), bk = seg(t, 21.80f, 21.98f), u = fz_c01((t - 22.18f) / 0.36f), cr = bump(t, 22.02f, 0.18f), hit = t > 22.54f ? k_spring(f, 22.54f * 30, 1, 1.1f, 0.18f) : 0, fl = sinf(3.14159f * u); m->front = lerp(lerp(0.30f, 0.46f, lk), 0.30f, bk); m->look_x = lerp(lerp(0.95f, -1, lk), 0.95f, bk); m->look_y = lerp(lerp(0.12f, 0.5f, lk), -0.1f, bk); m->blink = fmaxf(bump(t, 21.10f, 0.16f), bump(t, 21.34f, 0.15f)); m->lean = -0.10f * lk * (1 - bk); m->brow_up = 0.35f * lk * (1 - bk);
        m->x = lerp(M2X, M3X, u); m->y = lerp(MY, Y_STAGE, 1 - (1 - u) * (1 - u)) - 5.5f * fl; m->squash = 1 - 0.09f * cr - 0.09f * hit; m->armL = lerp(0.30f, 1.9f + 0.5f * sinf(t * 38), fl); m->armR = lerp(0.22f, 1.9f + 0.5f * sinf(t * 38), fl); m->fan = 0.16f + 0.5f * fl; m->footL = m->footR = 1.2f * fl; return;
    }
    m->x = M3X; m->y = Y_STAGE;
    if (G0 < 24) {                                                     /* it hasn't been open for years */
        float j = 0; for (int k = 0; k < 3; k++) j += bump(t, T_OPEN + NT(k) - 0.02f, 0.20f); float f1 = k_back(t, 23.52f, 23.72f, 0.4f) * (t > 23.52f), in = seg(t, 23.98f, 24.24f), wt = bump(t, 23.70f, 0.24f); m->front = 0.28f; m->look_x = 0.9f; m->look_y = lerp(0.35f, 0.7f, in); m->expr = t < 23.55f ? MX_SQUINT : t < 23.95f ? MX_SHOCK : MX_NEUTRAL; m->lean = 0.06f - 0.05f * j - 0.13f * f1 * (1 - in) + 0.10f * in; m->squash = 1 + 0.035f * j - 0.05f * wt; m->head_dx = -1.0f * f1 * (1 - in) + 1.4f * in; m->head_dy = 0.8f * in + 0.5f * j; m->fan = 0.16f + 0.35f * j + 0.45f * f1 * (1 - in); m->hair_kick = -0.4f * f1 * (1 - in); m->brow_up = 0.5f * in; m->eye_pop = 0.25f * f1 * (1 - in); return;
    }
    if (G0 < 28) {                                                     /* dust. And under it, pink */
        float br = seg(t, 26.10f, 26.34f) * (1 - seg(t, T_BLOW - 0.04f, T_BLOW + 0.10f)), bl = seg(t, T_BLOW - 0.02f, T_BLOW + 0.12f) * (1 - seg(t, 26.80f, 26.92f)), see = seg(t, 26.95f, 27.14f), away = seg(t, 27.72f, 27.90f), push = bump(t, 28.04f, 0.40f); m->front = 0.34f; m->look_x = lerp(0.80f, 0.95f, away); m->look_y = lerp(0.10f, 0.0f, away); m->squash = 1 + 0.045f * br - 0.035f * bl; m->lean = -0.05f * br + 0.05f * bl + 0.05f * push; m->head_dy = -0.5f * br + 0.3f * bl; m->head_dx = -0.8f * br + 0.8f * bl;
        m->mouth = 0.25f * br + 0.32f * bl; m->expr = bl > 0.4f || br > 0.5f ? MX_SQUINT : see > 0.5f && away < 0.5f ? MX_HAPPY : MX_NEUTRAL; m->brow_up = 0.75f * see * (1 - away) + 0.2f * br; m->head_tilt = 0.07f * see * (1 - away); m->blink = fmaxf(bump(t, 27.72f, 0.16f), bump(t, 28.38f, 0.16f)); m->fan = 0.16f + 0.12f * see + 0.10f * br; return;
    }
    {                                                                  /* down into two arms; then his own light back */
        float dn = seg(t, 28.60f, 29.10f) * (1 - seg(t, 29.40f, 29.62f)), lk = seg(t, 29.50f, 29.68f), rc = seg(t, 29.66f, T_BACK - 0.02f) * (1 - seg(t, T_BACK + 0.04f, T_BACK + 0.24f)); m->front = lerp(0.40f, 0.52f, lk); m->look_x = lerp(0.85f, -0.95f, lk); m->look_y = lerp(0.75f, 0.70f, lk); m->lean = 0.17f * dn - 0.12f * rc; m->body_dy = 3.2f * dn + 1.6f * rc; m->squash = 1 - 0.05f * dn - 0.04f * rc; m->head_dy = 0.8f * dn; m->expr = MX_HAPPY; m->brow_up = 0.35f; m->blink = fmaxf(bump(t, 29.30f, 0.18f), bump(t, 29.50f, 0.15f)); m->fan = 0.22f;
    }
}
static void lit_stick(int near, float a, float t, float s) { float hx = mayor_hand_x[near], hy = mayor_hand_y[near]; sp_sparkler(hx, hy - 0.4f, s, a, SPK_LIT, t); wd_blob_ol(hx, hy + 0.3f, 1.9f, 1.35f, 0, PAL_PAINT(PAINT_CARAMEL, 1), INK, WB_OUT | WB_SHADE); }

static void light_it(float t) {
    const float cx = F2 + 13.2f, cy = -11.4f, to = k_ease(t, 18.70f, 19.08f), on = t >= T_LIT, gr = on ? k_back(t, T_LIT, T_LIT + 0.20f, 0.30f) : 0, off = seg(t, 19.76f, 20.0f), warm = seg(t, 19.10f, T_LIT), a = lerp(2.70f, 2.92f, to) - 0.55f * off;
    float hx = lerp(cx + 13, cx + 8.9f, to) + 1.6f * off + 0.10f * sinf(t * 55) * warm * !on, hy = lerp(cy - 13, cy - 7.7f, to) - 2.4f * off, tx = hx + 8.65f * cosf(a), ty = hy - 0.4f + 8.65f * sinf(a);
    wd_cam(-6.5f, -21.0f, 3.35f); night54(t, cx, cy - 5, on); if (on) light54(tx, ty, t, gr); crate54(t);
    Fz z; memset(&z, 0, sizeof z); z.x = F2; z.side = 1; z.cx = cx; z.cy = cy; z.gaze = 0.75f; z.gy = -0.05f; z.wide = seg(t, 19.0f, 19.2f) * (t < T_LIT) + (t > 19.82f); z.shut = t >= T_LIT && t < 19.82f; z.lean = -0.05f * to - 0.08f * gr; z.hit = on ? k_spring(t * 30, T_LIT * 30, 1, 1.2f, 0.2f) : 0; fuzz_s(t, z);
    Mayor m; mayor_solve(him2, NULL, t * 30, &m); wd_blob(m.x, MY + 0.8f, 9, 1.3f, 0, PAL_PAINT(PAINT_JET, 0), 0); hand54(&m, 1, hx, hy, 1); mayor_draw(&m); float mx = mayor_hand_x[1], my = mayor_hand_y[1];
    sp_sparkler(mx, my - 0.4f, 0.92f, a, on ? SPK_LIT : SPK_BARE, t); wd_blob_ol(mx, my + 0.3f, 1.9f, 1.35f, 0, PAL_PAINT(PAINT_CARAMEL, 1), INK, WB_OUT | WB_SHADE);
    if (!on && warm > 0) { wd_blob(mx + 8.65f * cosf(a), my - 0.4f + 8.65f * sinf(a), 0.4f + 0.45f * warm, 0.4f + 0.45f * warm, 0, PAL_PAINT(PAINT_TANGERINE, 2), 0); wd_blob(mx + 8.65f * cosf(a), my - 0.4f + 8.65f * sinf(a), 0.2f + 0.3f * warm, 0.2f + 0.3f * warm, 0, PAL_PAINT(PAINT_LEMON, 2), 0); }
    if (on) lp_sparks(mx + 8.65f * cosf(a), my - 0.4f + 8.65f * sinf(a), t, T_LIT, 1.05f);
    pa_reset();
}
SHOT(i_light, { light_it(ta); })

/* four steps away. That is all he meant to do */
static void face54(float t) {
    wd_cam(90.6f, -6.6f, 7.2f); night54(t, -300, 0, 1); wd_cam(90.6f, -6.6f, 7.2f); const int dk = t < 20.29f ? 2 : t < 20.42f ? 1 : 0; const float o = seg(t, 20.40f, 20.56f), sm = seg(t, 20.60f, 20.80f); fz_dim(1, 0);
    Pose p; pose_rest(&p, 90.6f, 6); p.eyes = EY_WIDE; p.turn = -0.16f; act_focus(&p, -0.18f, -0.45f, -0.10f, 1); p.browL = p.browR = 0.35f + 0.25f * o; p.ears = 1.0f + 0.10f * o; p.mshape = MO_FLAT; if (o > 0.3f) { p.mshape = MO_O; p.mouth = 0.5f; } if (sm > 0.35f) { p.mshape = MO_OPEN; p.mouth = 0.45f + 0.25f * sm; p.smile = 0.5f * sm; } p.sq = 1 + 0.02f * o; p.head_dy = -0.3f * o; p.pawL = p.pawR = PW_HOLD;
    rig_contact(&p, 0, 88.0f, 3.0f, 1, 1); rig_contact(&p, 1, 93.6f, 3.2f, 1, -1); Skin k = gn_pip_skin(); if (!dk) { k.rim = PAL_PAINT(PAINT_HONEY, 2); k.rim_side = -1; } rig_shadow = 0; sp_save(); rig_draw(&k, &p, NULL, t * 30); float hx = rig_head_x, hy = rig_head_y; sp_only(0, 0, 0, 0); nf_wax(hx + 4.3f, hy - 3.7f, k.s, -0.42f); rig_draw(&k, &p, NULL, t * 30);
    float x0 = rig_hand_x[0], y0 = rig_hand_y[0], x1 = rig_hand_x[1], y1 = rig_hand_y[1]; sp_flops(rig_body_x + 0.5f, rig_body_y + 4.3f, 0.62f, 0.10f, 0.0f, 0.2f, -1, 0); wd_blob_ol(x0, y0, 1.15f, 1.05f, 0, k.fur, INK, WB_OUT | WB_SHADE); wd_blob_ol(x1, y1, 1.15f, 1.05f, 0, k.fur, INK, WB_OUT | WB_SHADE); if (dk) fz_dim(0, dk);
    if (!dk) for (int e = -1; e <= 1; e += 2) {                        /* and there it is, in both eyes */
        float ex = hx + e * 2.02f - 0.72f, ey = hy + 0.10f, r = 0.52f + 0.14f * sinf(t * 47 + e); wd_line(ex - r, ey, ex + r, ey + 0.01f, 0.01f, PAL_PAINT(PAINT_HONEY, 2)); wd_line(ex, ey - r, ex + 0.01f, ey + r, 0.01f, PAL_PAINT(PAINT_HONEY, 2)); wd_blob(ex, ey, 0.20f, 0.20f, 0, PAL_WHITE, 0);
    }
    for (int i = 0; i < 7; i++) { uint32_t h = tk_hash(i * 77u + 31); float u = (t - 20.24f - (h % 40) * 0.01f) / 0.62f; if (u <= 0 || u >= 1) continue; float x = 76.0f + (h >> 7) % 40 * 0.1f + 7.0f * u, y = -17.0f + (h >> 18) % 150 * 0.1f + 2.4f * u * u, r = 0.24f * (1 - u); wd_blob(x, y, r + 0.05f, r + 0.05f, 0, i & 1 ? PAL_PAINT(PAINT_LEMON, 2) : PAL_UI_GOLD, 0); } pa_reset();
}
SHOT(j_face, { face54(ta); })

/* he looks at the crate; and Fuzz minds it. Fuzz minds it very well */
static void mind54(float t) {
    const float gv = seg(t, 21.36f, T_GIVE - 0.02f), out = t < T_GIVE + 0.04f ? 0 : k_back(t, T_GIVE + 0.04f, 22.0f, 0.22f); const int his = t < T_GIVE; float hx = lerp(M2X - 13.5f, F2 + 12.8f, gv), hy = lerp(MY - 21, -11.8f, gv) - 1.8f * bump(gv, 0, 1);
    float a = lerp(-1.95f, -1.50f, gv), sx = his ? hx : F2 + 13.4f, sy = his ? hy : -10.4f; wd_cam(1, -23.5f, 2.45f); night54(t, sx, sy, 1); light54(sx + 8.6f * cosf(a), sy + 8.6f * sinf(a), t, 1); crate54(t);
    Fz z; memset(&z, 0, sizeof z); z.x = F2; z.side = 0; z.cx = F2 - 6.0f; z.cy = -8.6f; z.rx = F2 + 12.4f; z.ry = -11.0f; z.rw = seg(t, 21.40f, 21.62f) * (1 - fminf(1, out)); z.out = out; z.still = t > 22.0f; z.gaze = t < T_GIVE ? 0.8f : t < 22.14f ? 0.7f : t < 22.40f ? -0.95f : t < 22.58f ? 0.95f : 0; z.gy = t < T_GIVE ? -0.05f : t < 22.58f ? -0.35f : 0; z.wide = t > T_GIVE; 
    Mayor m; mayor_solve(him2, NULL, t * 30, &m); if (his) { hand54(&m, 0, hx, hy, 1); mayor_draw(&m); fuzz_s(t, z); lit_stick(0, a, t, 0.92f); }
    else { hand54(&m, 0, hx, hy, 1 - seg(t, T_GIVE + 0.02f, T_GIVE + 0.22f)); wd_blob(m.x, m.y > 0 ? MY + 0.8f : Y_STAGE + 0.6f, 9, 1.3f, 0, PAL_PAINT(PAINT_JET, 0), 0); mayor_draw(&m); fuzz_s(t, z); sp_sparkler(fz_px[1], fz_py[1] - 0.4f, 0.92f, a, SPK_LIT, t); Skin k = sk_fuzz(); wd_blob_ol(fz_px[1], fz_py[1] + 0.6f, 2.0f, 1.45f, 0, k.fur, INK, WB_OUT | WB_SHADE); }
    float bx = his ? mayor_hand_x[0] : fz_px[1], by = (his ? mayor_hand_y[0] : fz_py[1]) - 0.4f; lp_sparks(bx + 8.65f * cosf(a), by + 8.65f * sinf(a), t, T_LIT, 1.0f); pa_reset();
}
SHOT(k_mind, { mind54(ta); })

/* it comes open in three goes */
SHOT(l_open, {
    wd_cam(29.5f, -36.5f, 2.9f); night54(ta, 0, 0, 1); light54(F2 + 13.9f, -19, ta, 1); float a = lid54(ta); float ey = lp_lid_y(CR_Y, a); crate54(ta); Mayor m; mayor_solve(him2, NULL, ta * 30, &m); float hold = 1 - seg(ta, 23.50f, 23.60f); float face = seg(ta, 23.60f, 23.70f) * (1 - seg(ta, 23.90f, 24.06f)); float rim = seg(ta, 23.98f, 24.18f);
    hand54(&m, 1, lerp(23.4f, 21.6f, rim), lerp(ey + 0.6f, -30.6f, rim), fmaxf(hold, rim)); hand54(&m, 0, lerp(20.8f, M3X + 3.5f, face), lerp(ey + 1.0f, -36.0f, face), fmaxf(hold * (ta < 23.55f), face)); lp_dust(CR_X, CR_TOP + 1.5f, ta - 23.60f, 19, 22, 30); wd_blob(m.x, Y_STAGE + 0.6f, 9, 1.2f, 0, PAL_PAINT(PAINT_JET, 0), 0); mayor_draw(&m); pa_reset();
})
/* what's in it. All of them say so themselves; he takes the smallest */
static void nest54(float t) {
    wd_cam(120, 80, 1); tk_clear(PAL_PAINT(PAINT_JET, 1)); const uint8_t w0 = PAL_PAINT(PAINT_CHOCOLATE, 0), w1 = PAL_PAINT(PAINT_CHOCOLATE, 1), w2 = PAL_PAINT(PAINT_CHOCOLATE, 2);
    for (int k = 0; k < 260; k++) { uint32_t h = tk_hash(k * 59u + 13); float x = (h % 250) - 5, y = 14 + (h >> 9) % 146, a = ((h >> 17) % 100) * 0.0314f, L = 9 + (h >> 24) % 12; wd_line(x - L * cosf(a), y - L * 0.6f * sinf(a), x + L * cosf(a), y + L * 0.6f * sinf(a), 1.6f, k % 4 == 0 ? PAL_PAINT(PAINT_HONEY, 0) : k % 4 == 1 ? PAL_PAINT(PAINT_CARAMEL, 0) : k % 4 == 2 ? w1 : PAL_PAINT(PAINT_RUST, 0)); }
    static const float R[5][4] = { { 22, 100, 10.0f, -1.72f }, { 66, 92, 11.5f, -1.52f }, { 160, 90, 12.5f, -1.63f }, { 205, 98, 10.5f, -1.47f }, { 240, 92, 9.5f, -1.60f } }; for (int k = 0; k < 5; k++) lp_rocket(R[k][0], R[k][1], R[k][2], R[k][3], 0);
    for (int k = 0; k < 120; k++) { uint32_t h = tk_hash(k * 83u + 41); float x = (h % 250) - 5, y = 116 + (h >> 9) % 46 - 10 * (x > 88 && x < 138), a = ((h >> 17) % 100) * 0.012f - 0.6f, L = 8 + (h >> 24) % 11; wd_line(x - L * cosf(a), y - L * sinf(a), x + L * cosf(a), y + L * sinf(a), 1.6f, k % 3 == 0 ? PAL_PAINT(PAINT_HONEY, 1) : k % 3 == 1 ? PAL_PAINT(PAINT_HONEY, 0) : PAL_PAINT(PAINT_CARAMEL, 1)); }
    float in = k_ease(t, 24.40f, 24.66f), sl = k_ease(t, 24.86f, T_TAKE - 0.04f), up = k_ease(t, T_TAKE + 0.16f, 25.90f), pat = 5 * bump(t, 24.66f, 0.18f), pin = seg(t, T_TAKE - 0.04f, T_TAKE + 0.04f), rx = 112 - 70 * up, ry = 92 - 150 * up * up - 2 * pin, ra = -1.30f - 0.5f * up;
    lp_rocket(rx, ry, 5.6f, ra, t < T_TAKE + 0.05f ? 0 : 0.21f); if (up < 0.4f) for (int k = 0; k < 16; k++) { uint32_t h = tk_hash(k * 91u + 7); float x = 98 + (h % 34), y = 122 + (h >> 9) % 18, a = ((h >> 17) % 100) * 0.012f - 0.6f; wd_line(x - 8 * cosf(a), y - 8 * sinf(a), x + 8 * cosf(a), y + 8 * sinf(a), 1.6f, PAL_PAINT(PAINT_HONEY, k & 1)); }
    float hx = lerp(lerp(-60, 134, in), rx - 13, sl), hy = lerp(lerp(-70, 52 + pat, in), ry - 15, sl); if (up > 0) { hx = rx - 13; hy = ry - 15; } sp_wing_s(hx, hy, 0.82f, 1.02f, 230);
    if (t > T_TAKE + 0.05f) for (int k = 0; k < 9; k++) { uint32_t h = tk_hash(k * 45u + 19); float u = (t - T_TAKE - 0.12f - (h % 20) * 0.01f) / 0.55f; if (u <= 0 || u >= 1) continue; float x = 104 - 40 * u * (0.4f + (h >> 6) % 10 * 0.08f) + (h >> 11) % 22, y = 96 - 50 * u + 95 * u * u, a = (h >> 16) % 60 * 0.1f + 5 * u; wd_line(x - 5 * cosf(a), y - 5 * sinf(a), x + 5 * cosf(a), y + 5 * sinf(a), 1.6f, PAL_PAINT(PAINT_HONEY, k & 1)); }
    wd_rect(-2, -2, 244, 13, w2, INK); wd_rect(-2, 11, 244, 5, w0, 0); for (int k = 0; k < 3; k++) wd_blob(28 + k * 92, 4.5f, 2, 2, 0, w0, 0); wd_rect(-2, 0, 244, 1, w1, 0);
}
SHOT(m_nest, { nest54(ta); })
/* he blows, away from everybody. Under the dust it's pink */
static void pink54(float t) {
    wd_cam(18.5f, -37.0f, 3.25f); night54(t, 0, 0, 1); light54(F2 + 13.9f, -19, t, 1); crate54(t); Mayor m; mayor_solve(him2, NULL, t * 30, &m);
    float cl = lerp(0.21f, 1, fz_c01((t - T_BLOW - 0.03f) / 0.45f)), see = seg(t, 26.95f, 27.16f), sw = k_ease(t, 27.46f, 27.88f), ps = seg(t, 27.86f, 28.06f), rx = lerp(lerp(M3X + 16.0f, M3X + 14.0f, see), M3X - 10.5f, sw), ry = lerp(lerp(-37.0f, -35.5f, see), -27.5f, sw) + 6.5f * bump(sw, 0, 1), ra = lerp(lerp(-0.95f, -1.25f, see), -1.85f, sw);
    float ey = lp_lid_y(CR_Y, lid54(t)); hand54(&m, 0, rx - 0.5f, ry + 1.6f, seg(sw, 0.42f, 0.55f)); if (sw < 0.6f) hand54(&m, 1, rx, ry + 1.6f, 1); else hand54(&m, 1, 22.6f + 0.8f * ps, ps < 1 ? lerp(ry, ey + 0.8f, ps) : fminf(ey + 0.6f, -29.4f), 1); mayor_draw(&m); int hd = sw < 0.5f; lp_rocket(rx, ry, 1.0f, ra, cl); wd_blob_ol(mayor_hand_x[hd], mayor_hand_y[hd] + 0.4f, 1.8f, 1.35f, 0, PAL_PAINT(PAINT_CARAMEL, 1), INK, WB_OUT | WB_SHADE);
    for (int k = 0; k < 26; k++) { uint32_t h = tk_hash(k * 67u + 5); float u = (t - T_BLOW - k * 0.017f) / (0.55f + (h % 30) * 0.01f); if (u <= 0 || u >= 1) continue; float e = 1 - (1 - u) * (1 - u), x = rx + 1 + (15 + (h >> 6) % 90 * 0.1f) * e, y = ry - 2 - ((h >> 12) % 100 * 0.12f - 2) * e, r = (0.5f + (h >> 20) % 12 * 0.09f) * (0.6f + 1.4f * u) * (1 - u * u); wd_blob(x, y, r * 1.2f, r, 0, k & 1 ? PAL_GRAY_L : PAL_GRAY, 0); }
    lp_dust(CR_X, CR_TOP + 0.5f, t - T_SHUT, 19, 6, 16); pa_reset();
}
SHOT(n_pink, { pink54(ta); })

/* ------------------------------------------------ two arms, held out before he has asked */
static void arms54(float t) {
    const int his = t < T_ARMS, back = t >= T_BACK; const float dn = k_ease(t, 28.56f, T_ARMS), hit = t >= T_ARMS ? k_spring(t * 30, T_ARMS * 30, 1, 1.0f, 0.16f) : 0, hug = seg(t, T_ARMS + 0.18f, T_ARMS + 0.46f), to = seg(t, 29.62f, T_BACK - 0.02f), up = k_ease(t, T_BACK + 0.02f, 30.28f); const float SX = 34.0f;
    float rx = lerp(M3X + 9, SX - 11.0f, dn), ry = lerp(-26, -5.6f, dn) - 1.5f * bump(dn, 0, 1), ra = lerp(-0.9f, -0.10f, dn); if (!his) { rx = lerp(SX - 11.0f, SX + 0.4f, hug); ry = lerp(-5.6f + 0.9f * hit, -4.6f, hug) - 1.2f * bump(hug, 0, 1); ra = lerp(-0.10f, -0.62f, hug); }
    float px = F2 + 13.4f, py = -10.4f, hx = lerp(lerp(M3X - 7, px, to), M3X - 14.5f, up), hy = lerp(lerp(-26, py - 2.6f, to), -30, up), sx = back ? hx : px, sy = back ? hy : py, a = lerp(-1.50f, -1.75f, up); wd_cam(5, -25.5f, 2.45f); night54(t, sx, sy, 1); light54(sx + 8.6f * cosf(a), sy + 8.6f * sinf(a), t, 1); crate54(t);
    Mayor m; mayor_solve(him2, NULL, t * 30, &m); hand54(&m, 0, hx, hy, to); if (his || t < T_ARMS + 0.3f) hand54(&m, 1, lerp(rx, M3X + 12, seg(t, T_ARMS + 0.06f, T_ARMS + 0.3f)), lerp(ry - 1.6f, -22, seg(t, T_ARMS + 0.06f, T_ARMS + 0.3f)), 1 - seg(t, T_ARMS + 0.2f, T_ARMS + 0.3f)); wd_blob(m.x, Y_STAGE + 0.6f, 9, 1.2f, 0, PAL_PAINT(PAINT_JET, 0), 0); mayor_draw(&m);
    Fz z; memset(&z, 0, sizeof z); z.x = F2; z.side = 0; z.out = 1; z.still = 1; z.wide = 1; z.gaze = t < 29.2f ? 0 : t < T_BACK + 0.12f ? 0.95f : 0.6f; z.gy = t < 29.2f ? 0 : -0.4f; fuzz_s(t, z); Skin fk = sk_fuzz();
    if (!back) sp_sparkler(fz_px[1], fz_py[1] - 0.4f, 0.92f, a, SPK_LIT, t);
    wd_blob_ol(fz_px[1], fz_py[1] + 0.6f, 2.0f, 1.45f, 0, fk.fur, INK, WB_OUT | WB_SHADE); if (to > 0.9f || back) { if (back) lit_stick(0, a, t, 0.92f); else wd_blob_ol(mayor_hand_x[0], mayor_hand_y[0] + 0.3f, 1.9f, 1.35f, 0, PAL_PAINT(PAINT_CARAMEL, 1), INK, WB_OUT | WB_SHADE); }
    /* Sunny: both arms out, both palms up; and then round it */
    Skin k = sk_sunny(); k.s = 0.92f; k.rim = PAL_PAINT(PAINT_HONEY, 2); k.rim_side = -1; Pose p; ca_pose(&p, SX, 6, -0.26f, lerp(-0.7f, 0.0f, hug), lerp(-0.55f, 0.9f, seg(t, 28.9f, 29.2f))); p.browL = p.browR = 0.45f; p.eyes = hug > 0.5f ? EY_HAPPY : EY_DOT; p.mshape = MO_SMILE; p.smile = 0.6f; p.sq = 1 - 0.06f * hit + 0.03f * (1 - dn); p.pawL = p.pawR = PW_HOLD; p.head_pitch = -0.2f * (1 - dn) + 0.25f * hug; p.head_tilt = 0.09f * hug; p.ears = 1.05f - 0.1f * hug;
    rig_contact(&p, 0, lerp(SX - 13.0f, SX - 4.4f, hug), lerp(-4.0f + 0.9f * hit, -2.4f, hug), 1, 1); rig_contact(&p, 1, lerp(SX - 6.0f, SX + 4.4f, hug), lerp(-3.4f + 0.9f * hit, -5.4f, hug), 1, -1); rig_draw(&k, &p, NULL, t * 30); float lx = rig_hand_x[0], ly = rig_hand_y[0], qx = rig_hand_x[1], qy = rig_hand_y[1], hx0 = rig_head_x, ty = rig_top_y;
    lp_rocket(rx, ry, 1.0f, ra, 1); if (!his) { wd_blob_ol(lx, ly + 0.2f, 1.7f, 1.3f, 0, k.fur, INK, WB_OUT | WB_SHADE); wd_blob_ol(qx, qy + 0.2f, 1.7f, 1.3f, 0, k.fur, INK, WB_OUT | WB_SHADE); } else wd_blob_ol(mayor_hand_x[1], mayor_hand_y[1] + 0.3f, 1.9f, 1.35f, 0, PAL_PAINT(PAINT_CARAMEL, 1), INK, WB_OUT | WB_SHADE);
    Pet q; memset(&q, 0, sizeof q); rig_pet_rest(&q, hx0, ty + 1.35f, 0.66f, t * 30); q.horn = 1; q.look_x = lerp(-0.7f, 0.1f, dn); q.look_y = lerp(-0.4f, 0.9f, dn); q.mood = hug > 0.5f; rig_shadow = 0; rig_pet_draw(&q); pa_reset(); float bx = back ? mayor_hand_x[0] : fz_px[1], by = (back ? mayor_hand_y[0] : fz_py[1]) - 0.4f; lp_sparks(bx + 8.65f * cosf(a), by + 8.65f * sinf(a), t, T_LIT, 1.0f); pa_reset();
}
SHOT(o_arms, { arms54(ta); })

/* ------------------------------------------------ off they go, straight at us. He goes first. The light goes before him */
static void spot(float sx, float sy, float z) { wd_cam((120 - sx) / z, (80 - sy) / z, z); }          /* from here on (0, 0) is a pair of feet at (sx, sy) on the screen */
static void march(Pose *p, float t, float per, float ph) { float u = (t - T_BACK) / per + ph, k = floorf(u), l = sinf(3.14159f * (u - k)); if ((int)k & 1) p->footL += 2.8f * l; else p->footR += 2.8f * l; p->y -= 0.7f * l; p->hips += ((int)k & 1 ? 0.5f : -0.5f) * l; p->sq *= 1 - 0.03f * expf(-(u - k) * 6); }
static void paw(float x, float y, uint8_t c) { wd_blob_ol(x, y, 1.7f, 1.3f, 0, c, INK, WB_OUT | WB_SHADE); }
static void off54(float t) {
    const float w = (t - 30.3f) / 1.7f, u0 = (t - T_BACK) / 0.4f, kk = floorf(u0), l0 = sinf(3.14159f * (u0 - kk)), mz = lerp(1.90f, 2.50f, w), mx = lerp(143, 147, w), my = lerp(138, 157, w), a = -2.05f, hx = -16.5f, hy = -31 + 0.7f * l0, tx = mx + (hx + 8.65f * cosf(a)) * mz, ty = my + (hy - 0.4f + 8.65f * sinf(a)) * mz; const int odd = (int)kk & 1;
    wd_cam(10, -25, 1.12f); night54(t, 0, 0, 1); wd_cam(120, 80, 1); lp_light(tx, ty, 2.15f * lp_flick(t)); wd_cam(10, -25, 1.12f); fz_steps(); lp_boards(); set_crate(CR_X, CR_Y, 1, 1);
    { spot(lerp(184, 187, w), lerp(112, 115, w), lerp(1.02f, 1.10f, w)); Bones b; bones_default(&b, 0, 0, 1, 0); bones_lod = 1; b.open = 1; b.jaw = 0.1f; b.look = -0.5f; b.hip_dy = 1 - 0.7f * l0; b.footL = odd ? 2.2f * l0 : 0; b.footR = odd ? 0 : 2.2f * l0; b.hitL = b.hitR = 0.12f; bones_draw(&b); }      /* he goes last */
    { spot(lerp(31, 26, w), lerp(119, 125, w), lerp(1.30f, 1.52f, w)); Skin k = sk_fuzz(); k.rim = PAL_PAINT(PAINT_HONEY, 2); k.rim_side = 1; Pose p; ca_pose(&p, 0, 0, 0.1f, 0.4f, 0.1f); p.eyes = EY_WIDE; p.mshape = MO_FLAT; p.browL = p.browR = 0.5f; p.armL = p.armR = 1.60f; p.elbL = p.elbR = 0; p.pawL = p.pawR = PW_HOLD; march(&p, t, 0.4f, 0); rig_draw(&k, &p, NULL, 0); float x = rig_hand_x[0], y = rig_hand_y[0]; gt_candle(x, y + 0.2f, 0, 2.35f, hg_lick(t)); wd_blob_ol(x, y + 1.0f, 2.0f, 1.45f, 0, k.fur, INK, WB_OUT | WB_SHADE); }
    {                                                                  /* Nana, and Pip by the paw: four steps behind */
        spot(lerp(217, 223, w), lerp(119, 126, w), lerp(1.36f, 1.56f, w)); Skin k = sk_nana(); k.rim = PAL_PAINT(PAINT_HONEY, 2); k.rim_side = -1; Pose p; ca_pose(&p, 0, 0, -0.2f, -0.5f, 0.1f); p.mshape = MO_SMILE; p.smile = 0.4f; march(&p, t, 0.4f, 0); p.armR = 0.5f; rig_contact(&p, 0, -9.0f, -8.2f, 1, 1); rig_draw(&k, &p, NULL, t * 30); float x = rig_hand_x[0], y = rig_hand_y[0];
        Skin j = gn_pip_skin(); j.rim = PAL_PAINT(PAINT_HONEY, 2); j.rim_side = -1; Pose c; pose_rest(&c, -14.6f, 0.8f); c.eyes = EY_WIDE; c.mshape = MO_OPEN; c.mouth = 0.4f; c.browL = c.browR = 0.3f; c.ears = 1.08f; act_focus(&c, -0.1f, -0.4f, -0.2f, 1); march(&c, t, 0.2f, 0); rig_contact(&c, 1, x - 0.4f, y + 0.3f, 1, -1); c.armL = 0.35f; float hx0, hy0; sp_save(); rig_draw(&j, &c, NULL, t * 30); hx0 = rig_head_x; hy0 = rig_head_y; sp_only(0, 0, 0, 0); nf_wax(hx0 + 4.3f, hy0 - 3.7f, j.s, -0.42f); rig_draw(&j, &c, NULL, t * 30); float s = 0.66f, gx, gy, b = 0.14f * sinf(t * 15.7f); sp_flops_grip(s, b, 0, &gx, &gy); sp_flops(rig_hand_x[0] - gx, rig_hand_y[0] - gy, s, b, 0.9f, 0.3f * sinf(t * 15.7f), 0, 0); rig_grip(0, 0.5f, 0.7f);
    }
    {                                                                  /* Sunny, a good way behind the light, with the thing in both arms */
        spot(lerp(73, 68, w), lerp(124, 133, w), lerp(1.52f, 1.86f, w)); Skin k = sk_sunny(); k.s = 0.92f; k.rim = PAL_PAINT(PAINT_HONEY, 2); k.rim_side = 1; Pose p; ca_pose(&p, 0, 0, 0.1f, 0.5f, -0.1f); p.mshape = MO_SMILE; p.smile = 0.5f; p.browL = p.browR = 0.35f; p.pawL = p.pawR = PW_HOLD; march(&p, t, 0.4f, 0); rig_contact(&p, 0, -4.4f, p.y - 8.4f, 1, 1); rig_contact(&p, 1, 4.4f, p.y - 11.4f, 1, -1); rig_draw(&k, &p, NULL, t * 30); float lx = rig_hand_x[0], ly = rig_hand_y[0], qx = rig_hand_x[1], qy = rig_hand_y[1], hx0 = rig_head_x, ty0 = rig_top_y;
        lp_rocket(0.4f, p.y - 10.6f, 1.0f, -0.62f, 1); paw(lx, ly + 0.2f, k.fur); paw(qx, qy + 0.2f, k.fur); Pet q; memset(&q, 0, sizeof q); rig_pet_rest(&q, hx0, ty0 + 1.35f, 0.66f, t * 30); q.horn = 1; q.look_x = 0.6f; rig_shadow = 0; rig_pet_draw(&q); pa_reset();
    }
    Mayor m; mayor_default(&m, 0, 0, MS, t * 30); m.flip = -1; m.front = 1; m.fan = 0.42f; m.flutter = 0.1f; m.armL = -0.24f; m.expr = MX_HAPPY; m.brow_up = 0.3f; m.footL = odd ? 3.0f * l0 : 0; m.footR = odd ? 0 : 3.0f * l0; m.body_dy = 0.9f - 1.5f * l0; m.lean = (odd ? 0.02f : -0.02f) * l0; m.head_dy = 0.5f * (1 - l0); m.hat_tilt = (odd ? 0.02f : -0.02f) * l0;
    spot(mx, my, mz); wd_blob(0, 0.8f, 9, 1.4f, 0, PAL_PAINT(PAINT_JET, 0), 0); hand54(&m, 1, hx, hy, 1); mayor_draw(&m); lit_stick(1, a, t, 0.92f); lp_sparks(mayor_hand_x[1] + 8.65f * cosf(a), mayor_hand_y[1] - 0.4f + 8.65f * sinf(a), t, T_LIT, 1.0f); pa_reset();
}
SHOT(p_off, { off54(ta); })

/* ------------------------------------------------ sound */
static void ring_out(double t, int m, float len, int wave, float v) { static const float L[4] = { 0.28f, 0.52f, 0.76f, 1 }, V[4] = { 0.34f, 0.28f, 0.22f, 0.16f }; for (int k = 0; k < 4; k++) tk_note(t, len * L[k], m, wave, v * V[k]); }
static void crinkle(double t, int n, float vol) { for (int k = 0; k < n; k++) { uint32_t h = tk_hash(k * 91u + (uint32_t)(t * 100)); tk_note(t + k * 0.026 + (h % 10) * 0.001, 0.018 + (h >> 5) % 12 * 0.001, 78 + (h >> 9) % 14, TKV_NOISE, vol * (0.6f + (h >> 14) % 40 * 0.01f)); } }
/* PIP's tune, plucked: nobody is walking to it any more, so it takes its time */
static void pizz(double t0, double t1, double step, float vol) {
    static const int PM[8] = { 79, 83, 86, 83, 81, 79, 76, 0 }, BS[4] = { 55, 62, 60, 62 };
    for (int i = 0; ; i++) { double t = t0 + i * step; if (t >= t1) break; int m = PM[i % 8]; if (m) { tk_note(t, 0.09, m, TKV_TRI, vol); tk_note(t, 0.04, m + 12, TKV_SINE, vol * 0.35f); } if (i % 4 == 0) tk_note(t, 0.13, BS[i / 4 % 4], TKV_TRI, vol * 0.8f); }
}
/* HIS tune, at 75. The three quick notes are three steps; the rest is a man thinking about it */
static void slow54(int bar, float from, float v) {
    static const float A[6] = { 0, 0.266667f, 0.533333f, 0.8f, 1.6f, 2.4f }; static const int M[6] = { 72, 72, 72, 76, 79, 84 }; const float b = BAR(bar);
    for (int i = 0; i < 6; i++) { float t = b + A[i]; if (t < from) continue; ring_out(t, M[i], i < 3 ? 0.42f : 1.05f, TKV_SINE, 0.24f * v); tk_note(t, i < 3 ? 0.10 : 0.20, M[i], TKV_TRI, 0.055f * v); }
    for (int i = 0; i < 4; i++) { float t = b + i * 0.8f; if (t < from) continue; ring_out(t, i & 1 ? 43 : bar & 1 ? 45 : 48, 0.7f, TKV_TRI, 0.17f * v); if (i & 1) { ring_out(t, 60, 0.6f, TKV_SINE, 0.07f * v); ring_out(t, 64, 0.6f, TKV_SINE, 0.07f * v); } }
}
/* it burns. near = how close to us */
static void burning(double t0, double t1, float near) { for (int k = 0; t0 + k * 0.045 < t1; k++) { uint32_t h = tk_hash(k * 61u + (uint32_t)(t0 * 64)); double t = t0 + k * 0.045 + (h % 30) * 0.001; tk_note(t, 0.012 + (h >> 5) % 10 * 0.001, 88 + (h >> 9) % 16, TKV_NOISE, near * (0.045f + (h >> 14) % 50 * 0.0016f)); if (k % 5 == 0) tk_note(t, 0.24, 98, TKV_NOISE, near * 0.022f); } }
void tk_music(void) {
    static const struct { const char *id; float at, len, pitch, vol; } S[7] = { { "a4_06_pip_01", 2.05f, 0.95f, 80, 0.24f }, { "a4_06_pip_02", 3.27f, 1.0f, 77, 0.20f }, { "a4_06_pip_03", 4.70f, 1.62f, 79, 0.20f }, { "a4_06_mayor_01", 10.85f, 0.40f, 62, 0.22f }, { "a4_06_mayor_02", 11.78f, 0.78f, 63, 0.23f }, { "a4_06_mayor_03", 12.95f, 0.90f, 62, 0.23f }, { "a4_06_pip_04", 15.0f, 1.20f, 82, 0.27f } };
    for (int k = 0; k < 7; k++) { line_at(S[k].id, S[k].at); babble_line(S[k].at, S[k].len, S[k].pitch, S[k].vol); }
    pizz(0.20, T_OUT - 0.05, 0.35, 0.115f); for (int k = 0; k < 4; k++) slow54(k == 0 ? 0 : k, 0, k == 0 ? 0.85f : 1); slow54(4, 0, 1); slow54(-1, T_EARS - 0.01f, 0.8f);
    /* along the stage, off its edge */
    for (int k = 0; k < 4; k++) tk_note(0.12 + k * 0.27, 0.03, 52 + (k & 1) * 2, TKV_NOISE, 0.13f);
    for (int k = 0; k < 3; k++) tk_slide(1.10 + k * 0.15, 0.10, 58, 48, TKV_NOISE, 0.13f);
    tk_note(1.60, 0.07, 38, TKV_NOISE, 0.18f); tk_note(1.60, 0.10, 45, TKV_TRI, 0.14f);
    /* the pocket; and up */
    crinkle(T_CRINK, 9, 0.36f); crinkle(T_CRINK + 0.36, 7, 0.26f); tk_slide(T_CRINK + 0.36, 0.20, 66, 84, TKV_NOISE, 0.11f); crinkle(10.72, 5, 0.12f); crinkle(M2 - 0.04, 3, 0.08f);
    tk_slide(M3 + 0.30, 0.10, 60, 72, TKV_NOISE, 0.09f); tk_slide(T_EARS, 0.09, 79, 91, TKV_SINE, 0.20f); tk_note(T_EARS + 0.09, 0.16, 91, TKV_SINE, 0.13f);
    /* down: the step, the grass. Three, and one for him. And one of hers */
    tk_slide(T_HOP + 0.02, 0.10, 64, 78, TKV_TRI, 0.13f); tk_note(T_HOP + 0.29, 0.05, 50, TKV_NOISE, 0.16f); tk_slide(T_HOP + 0.36, 0.09, 66, 80, TKV_TRI, 0.12f); tk_note(T_HOP + 0.60, 0.06, 42, TKV_NOISE, 0.18f); tk_note(T_HOP + 0.60, 0.08, 57, TKV_TRI, 0.14f);
    { static const float A[4] = { 16.4f, 16.666667f, 16.933333f, 17.6f }; for (int k = 0; k < 4; k++) { tk_note(A[k], 0.045, 44, TKV_NOISE, k == 3 ? 0.13f : 0.20f); tk_note(A[k], 0.05, k == 3 ? 67 : 60, TKV_TRI, k == 3 ? 0.10f : 0.14f); } } tk_note(T_NANA, 0.07, 38, TKV_NOISE, 0.14f); tk_note(T_NANA, 0.09, 48, TKV_TRI, 0.12f);
    /* Fsss */
    tk_slide(18.74, 0.28, 62, 74, TKV_NOISE, 0.05f); for (int k = 0; k < 5; k++) tk_note(19.12 + k * 0.085 - k * k * 0.004, 0.016, 92 + k, TKV_NOISE, 0.05f + 0.012f * k);
    tk_slide(T_LIT, 0.16, 74, 104, TKV_NOISE, 0.30f); for (int k = 0; k < 6; k++) tk_note(T_LIT + 0.14 + k * 0.075, 0.09, 102 - k * 2, TKV_NOISE, 0.19f - 0.025f * k); ring_out(T_LIT + 0.02, 96, 0.7f, TKV_SINE, 0.16f); ring_out(T_LIT + 0.02, 100, 0.6f, TKV_SINE, 0.12f);
    burning(T_LIT + 0.3, 20.2, 1.2f); burning(20.2, 21.0, 0.65f); burning(21.0, 22.7, 1.0f); burning(22.7, 28.5, 0.55f); burning(28.5, 30.3, 0.95f); burning(30.3, 32.0, 1.1f); ring_out(20.62, 88, 0.5f, TKV_SINE, 0.13f); ring_out(20.72, 91, 0.6f, TKV_SINE, 0.13f);
    /* he minds it */
    tk_slide(21.74, 0.24, 62, 74, TKV_NOISE, 0.08f); tk_note(22.0, 0.05, 62, TKV_TRI, 0.16f); tk_note(22.0, 0.05, 69, TKV_TRI, 0.11f); for (int k = 0; k < 2; k++) tk_slide(22.18 + k * 0.17, 0.11, 58, 48, TKV_NOISE, 0.12f); tk_note(22.54, 0.06, 46, TKV_NOISE, 0.15f);
    /* years of not being opened */
    for (int k = 0; k < 3; k++) for (int j = 0; j < 4; j++) tk_slide(T_OPEN + NT(k) + j * 0.030, 0.034, 45 + k * 3 + j * 2, 47 + k * 3 + j * 2, TKV_SAW, 0.085f);
    tk_note(23.62, 0.09, 36, TKV_NOISE, 0.30f); tk_note(23.62, 0.13, 40, TKV_TRI, 0.26f); tk_note(23.72, 0.05, 40, TKV_NOISE, 0.12f); tk_slide(23.64, 0.50, 78, 58, TKV_NOISE, 0.12f);
    /* not that one; not that one either */
    crinkle(24.64, 5, 0.09f); tk_note(24.74, 0.04, 58, TKV_TRI, 0.10f); crinkle(25.02, 4, 0.09f); tk_note(T_TAKE, 0.03, 74, TKV_NOISE, 0.13f); tk_slide(T_TAKE + 0.18, 0.40, 70, 86, TKV_NOISE, 0.10f); crinkle(T_TAKE + 0.24, 8, 0.10f);
    tk_slide(26.12, 0.22, 80, 88, TKV_NOISE, 0.06f); tk_slide(T_BLOW, 0.46, 86, 72, TKV_NOISE, 0.17f); ring_out(T_PINK, 91, 0.9f, TKV_SINE, 0.17f); ring_out(T_PINK + 0.10, 96, 0.9f, TKV_SINE, 0.15f); crinkle(27.62, 3, 0.07f);
    for (int j = 0; j < 4; j++) tk_slide(28.08 + j * 0.035, 0.038, 54 - j * 2, 52 - j * 2, TKV_SAW, 0.06f);
    tk_note(T_SHUT, 0.08, 38, TKV_NOISE, 0.30f); tk_note(T_SHUT, 0.12, 43, TKV_TRI, 0.26f); tk_note(T_SHUT + 0.09, 0.03, 46, TKV_NOISE, 0.10f);
    /* fmp. It is held */
    tk_note(T_ARMS, 0.07, 50, TKV_NOISE, 0.15f); tk_note(T_ARMS, 0.09, 55, TKV_TRI, 0.13f); crinkle(T_ARMS + 0.2, 5, 0.09f); tk_note(T_BACK, 0.03, 72, TKV_NOISE, 0.11f); tk_slide(T_BACK + 0.03, 0.22, 64, 76, TKV_NOISE, 0.08f);
    for (int k = 1; k < 5; k++) { double t = T_BACK + k * 0.4; tk_note(t, 0.05, 40, TKV_NOISE, 0.15f); tk_note(t + 0.012, 0.03, 46, TKV_NOISE, 0.08f); for (int j = 0; j < 2; j++) tk_note(t + 0.02 + j * 0.2, 0.02, 60, TKV_NOISE, 0.05f); tk_note(t + 0.05, 0.02, 84, TKV_SQ12, 0.035f); }
}

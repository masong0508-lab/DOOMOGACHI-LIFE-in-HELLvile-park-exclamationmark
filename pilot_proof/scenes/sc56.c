/* sc56.c - SC56 (4-08) LAUNCH HILL. PROTECTED HOLD 3 of 3, the end of the act. One firework goes up, and one comes back.
 * There are two places. From behind them: the whole park and the Wall down the middle of it (hill_set.h); they are dark shapes, and the
 * light gives them an edge. And from in front: their faces. The light is counted pixel by pixel, so it comes and goes softly, and the
 * same light falls on both sides of the Wall.
 * At 10.0 s the score goes, and it does not come back. The bars of the walk (SC54, SC55) run up to there. What he hums at the end is the tune he
 * hummed on the ladder at dawn (music.c, the owner's Mingle, in C minor). At dawn he stopped on the last note but one. */
#include "gate_set.h"
#include "giggle_night.h"
#include "hill_set.h"
#include "acting_caption.h"
#include "mingle.h"
#define SHOTS(X) X(a_hill, 2.6) X(b_line, 1.8) X(c_stand, 2.6) X(d_fuse, 3.0) X(e_bloom, 2.0) X(f_faces, 6.0) X(g_nine, 3.9) X(h_split, 2.7) X(i_answer, 4.6) X(j_heads, 3.6) X(k_sparks, 4.2) X(l_hum, 4.6) X(m_hold, 6.4)
#include "scene_tl.h"
#undef SHOT
#define SHOT(name, ...) \
    void scene_##name(int f, int n) { float ta = (float)tk_scene_start(#name) + f / 30.0f; (void)n; __VA_ARGS__ } \
    void scene_##name##_audio(double t0, double dur) { (void)t0; (void)dur; }
#define bump fz_bump
#define V56 19.125f                                                    /* he walks as in SC55 */
#define T_THERE 4.1f                                                   /* he is at the stand */
#define T_CLUNK 5.95f
#define T_FUSE 7.6f
#define T_OUT 9.05f                                                    /* it was only a small one */
#define T_GO 10.0f
#define T_BLOOM (10 + 26 / 30.0f)
#define T_OH 12.15f
#define T_BLEED 19.0f
#define T_WIPE 21.9f
#define T_SINK 24.6f
#define T_UP 27.34f
#define T_THUMP 28.0f
#define T_IRIS 45.6f
#define HX 120.0f
#define HY 37.0f
#define HR_ 28.0f
#define QX 152.0f
#define QY 55.0f
#define STX 96.0f
#define STY 122.0f
static uint8_t P2(int a, int b) { return PAL_PAINT(a, b); }
static void hand56(Mayor *m, int near, float x, float y, float w) { float ax, ay; if (w <= 0) return; mayor_hand_at(m, near, &ax, &ay); x = lerp(ax, x, w); y = lerp(ay, y, w); if (near) mayor_near_hand(m, x, y, NULL, NULL); else mayor_far_hand(m, x, y, NULL, NULL); }
static void spot(float sx, float sy, float z) { wd_cam((120 - sx) / z, (80 - sy) / z, z); }          /* from here on (0, 0) is a pair of feet at (sx, sy) on the screen */

/* ------------------------------------------------ how much light there is. It always comes over 12 frames */
static float pink(float t) { float a = t - T_BLOOM; if (a < 0) return 0; float v = seg(a, 0, 0.42f); v *= 1 - 0.18f * seg(t, 13, 18) - 0.20f * seg(t, 18, 22) - 0.14f * seg(t, 22, T_SINK); return v * (1 - seg(t, T_SINK, 27.0f)); }
static float purple(float t) { float a = t - T_THUMP; if (a < 0) return 0; return 0.80f * seg(a, 0, 0.42f) * (1 - 0.42f * seg(t, 28.8f, 32.5f)) * (1 - 0.55f * seg(t, 32.5f, 38)) * (1 - 0.6f * seg(t, 38, 45)); }
static float gone(float t) { return t < T_SINK ? -1 : t - T_SINK; }
/* the last ones. Some of the pink, and then some of the purple, and they come down side by side over the Wall. Two of them are left at the end */
static void specks(float t) {
    static const float K[9][6] = { /* from x, y, when, to x, y, until */ { 101, 50, 25.6f, 104, 88, 33.4f }, { 110, 58, 25.9f, 109, 92, 36.2f }, { 131, 46, 25.7f, 116, 79, 35.0f }, { 125, 62, 26.2f, 112, 84, 39.6f }, { 119, 56, 26.0f, 114, 66, 99 },
        { 158, 62, 29.6f, 139, 90, 35.6f }, { 143, 60, 29.8f, 133, 84, 38.4f }, { 152, 52, 29.7f, 130, 80, 40.6f }, { 147, 56, 29.9f, 126, 66, 99 } };
    for (int k = 0; k < 9; k++) {
        const int pu = k >= 5, last = k == 4 || k == 8; const float a = t - K[k][2], end = last ? 41.0f : K[k][5]; if (a < 0 || t > K[k][5]) continue; const float u = fz_c01(a / (end - K[k][2])), e = 1 - (1 - u) * (1 - u) * (last ? 1 : 0.55f + 0.45f * (1 - u)), x = lerp(K[k][0], K[k][3], e) + 1.3f * sinf(t * 0.9f + k) * (1 - u), y = lerp(K[k][1], K[k][4], e) + (last ? 0.42f * (t > 41 ? t - 41 : 0) : 0);
        float v = last ? 1 - 0.25f * seg(t, 41.6f, 45.6f) : 1 - seg(t, K[k][5] - 1.1f, K[k][5]); v *= 0.80f + 0.20f * sinf(t * (4.1f + 0.7f * k) + k * 2); if (!pu) v *= 1 - 0.75f * seg(t, 26.3f, 27.1f) * (1 - seg(t, 28.5f, 29.4f)); if (last) v = lerp(v, 0.82f, seg(t, 40.6f, 41.6f)); if (v < 0.15f) continue;
        const uint8_t c = v > 0.72f ? (pu ? P2(PAINT_LAVENDER, 2) : P2(PAINT_BUBBLEGUM, 2)) : v > 0.4f ? (pu ? P2(PAINT_VAPE_PURPLE, 2) : P2(PAINT_ROSE, 2)) : (pu ? P2(PAINT_VAPE_PURPLE, 0) : P2(PAINT_ROSE, 0)), e2 = pu ? P2(PAINT_VAPE_PURPLE, 1) : P2(PAINT_ROSE, 1); hf_dot(x, y, v > 0.72f ? 2 : v > 0.4f ? 1 : 0, last && v > 0.72f && sinf(t * (1.9f + 0.5f * pu) + k) > -0.35f ? PAL_WHITE : c, e2);
    }
}

/* ------------------------------------------------ from behind them */
static float lx56, ly56;                                               /* the tip of the sparkler, on the screen */
typedef struct { float pitch, yaw, gx, gy; } Look;                     /* where a head points */
static Look look_a(float t, float late) { Look l = { 0, 0.62f, 0.6f, -0.1f }; float up = seg(t, T_GO + 0.10f + late, T_GO + 0.62f + late), to = seg(t, T_THUMP + 0.28f + late, T_THUMP + 0.66f + late); l.pitch = -0.24f * up + 0.10f * to; l.yaw = 0.62f - 0.34f * up + 0.52f * to; return l; }
static void shape(float sx, float sy, float z, Skin k, float t, float late, float walk) {      /* one of them. walk = how far he has come, or less than 0 */
    spot(sx, sy, z); Look l = look_a(t, late); Pose p; ca_pose(&p, 0, 0, l.yaw, l.gx, l.gy); p.head_pitch = l.pitch; p.ears = 1 - 0.14f * (l.pitch < 0 ? -l.pitch : 0); act_idle(&p, t * 30, (int)(sx * 7), 0.9f); if (walk >= 0) act_stride(&p, walk, 10.2f, 0); rig_draw(&k, &p, NULL, t * 30);
}
static void him_a(float f, Mayor *m, void *ctx) {
    float t = f / 30, d = *(float *)ctx; Look l = look_a(t, 0); mayor_default(m, 0, 0, 0.90f, f); m->front = 0.10f; m->fan = 0.34f; m->look_x = 0.8f; m->armL = 0.5f; m->armR = 0.5f; m->head_pitch = l.pitch; m->hat_tilt = 0.10f * l.pitch; m->lean = l.pitch * 0.05f; if (d >= 0) { mayor_act_walk(m, 200 - d, 0); m->x = 0; m->flutter = 0.5f; }
}
static void folk_a(float t, int dy, float d) {                          /* d = how far he still has to go; less than 0: they all stand */
    const int walk = d >= 0; float x = 108, y = 126.2f, z = 0.62f; if (walk) hl_way(d, &x, &y, &z); y += dy; lx56 = -999;
    Skin pip = sk_pip(); static const float AT[4][2] = { { 82, 33 }, { 66, 55 }, { 49, 92 }, { 35, 108.5f } }; Skin sk[4] = { sk_sunny(), sk_nana(), sk_fuzz(), sk_sunny() }; sk[0].s = 0.92f;
    for (int k = 3; k >= 0; k--) {
        float X = AT[k][0], Y = hl_crest(X) + 1.5f + (k & 1), Z = 0.62f; if (walk) hl_way(d + AT[k][1], &X, &Y, &Z); Y += dy; if (Y > 205) continue;
        if (k == 3) { spot(X, Y, Z); Bones b; bones_default(&b, 0, 0, 1, t * 30); bones_lod = 1; b.flip = 1; b.open = 1; Look l = look_a(t, 0.16f); b.skull_tilt = 0.30f * l.pitch; b.look = 0.7f; if (walk) { bones_act_walk(&b, 200 - d, 0); b.x = 0; } bones_draw(&b); continue; }
        shape(X, Y, Z, sk[k], t, 0.06f * k, walk ? 200 - d : -1); if (!k) { Pet q; memset(&q, 0, sizeof q); rig_pet_rest(&q, rig_head_x, rig_top_y + 1.35f, 0.66f, t * 30); q.horn = 1; q.look_x = 0.7f; rig_pet_draw(&q); if (t < 5.2f) lp_rocket(5.2f, -8.2f, 1, -0.8f, 1); }
    }
    { spot(x, y, z); Mayor m; mayor_solve(him_a, &d, t * 30, &m); const int lit = t < T_OUT; if (walk) hand56(&m, 0, 18.5f, -30.5f, 1); else { hand56(&m, 0, 7.5f, -13, 1); hand56(&m, 1, 9.5f, -15, 1); } mayor_draw(&m); if (lit && walk) { float hx = mayor_hand_x[0], hy = mayor_hand_y[0]; sp_sparkler(hx, hy, 0.92f, -0.85f, SPK_BARE, t); lx56 = wd_sx(hx + 5.7f); ly56 = wd_sy(hy - 6.5f); } }
    if (!walk) {                                                       /* four steps behind the last of them, nearer to us. And behind everybody, one who did not walk up with them */
        shape(57, 149, 0.98f, pip, t, 0.20f, -1);
        if (t > T_BLOOM) { spot(15, 178, 1.42f); Skin c = sk_mascotty(); Pose p; pose_rest(&p, 0, 0); p.turn = 0.35f; rig_draw(&c, &p, NULL, 0); }
    }
}
/* what is seen from up there. dy = how far the camera still is below the top; d = how far he still has to go */
static void from_behind(float t, int dy, float d, int folk) {
    pa_reset(); const float pk = pink(t), pu = purple(t); const int kind = t >= T_THUMP ? HL_PURPLE : HL_PINK; Hl g[2]; int n = 0;
    if (pk > 0) g[n++] = (Hl){ HX, HY + 8, 265, 155, 1.6f * pk };
    if (pu > 0) g[n++] = (Hl){ QX - 8, QY + 6, 215, 125, 1.05f * pu };
    gt_sky(t, 90); if (pk > 0) hf_glow(HX, HY, HR_, t - T_BLOOM, pk);
    hp_draw(0, 0, kind, 0, g, n); hp_embers(t, 0, 1); hf_heart(HX, HY, HR_, t - T_BLOOM, t < T_SINK ? 1 - 0.18f * seg(t, 16, 21) - 0.27f * seg(t, 21, T_SINK) : 0.55f, gone(t)); hf_small(QX, QY, 14, t - T_THUMP); if (t > 25) specks(t);
    if (t >= T_GO && t < T_BLOOM) hf_climb(101.5f, 99, HX, HY, (t - T_GO) / (T_BLOOM - T_GO), 0);
    if (t >= T_UP && t < T_THUMP) hf_climb(163, 92, QX, QY, (t - T_UP) / (T_THUMP - T_UP), 1);
    Hl w[3]; int nw = 0; for (int k = 0; k < n; k++) w[nw++] = g[k]; const int lit = d >= 0; float X = -999, Y = 0;
    if (folk) { hl_begin(); folk_a(t, dy, d); X = lx56; Y = ly56; static uint8_t who[TH][TW]; memcpy(who, tk_fb, sizeof who); memcpy(tk_fb, hl_bg, sizeof who);
        if (lit && X > -900) { w[nw++] = (Hl){ X, Y + 8, 66 * lp_flick(t), 52 * lp_flick(t), 1.15f }; wd_cam(120, 80, 1); nf_halo(X, Y, 1, 15 * lp_flick(t), P2(PAINT_HONEY, 1), 0.65f); }
        hl_begin(); hl_hill(dy); wd_cam(120, 80, 1); hs_stand(STX, STY + dy, 0.62f, 0); if (t > T_CLUNK && t < T_GO) { float rx, ry; hs_at(STX, STY + dy, 0.62f, 14, &rx, &ry); lp_rocket(rx, ry, 0.62f, HS_A, 1); } hl_end(HL_THINGS, lit ? HL_GOLD : kind, 0, w, nw);
        memcpy(hl_bg, tk_fb, sizeof who); memcpy(tk_fb, who, sizeof who);
        const int q = pu > 0.02f; if (lit) hl_shape(P2(PAINT_JET, 0), P2(PAINT_NAVY, 1), X, Y, 1.8f, P2(PAINT_HONEY, 2), P2(PAINT_RUST, 1)); else if (q) hl_shape(P2(PAINT_JET, 0), P2(PAINT_NAVY, 2), QX, QY, 2.0f * fminf(1, pu * 1.5f), P2(PAINT_LAVENDER, 1), P2(PAINT_GRAPE, 1)); else hl_shape(P2(PAINT_JET, 0), P2(PAINT_NAVY, 2), HX, HY, 2.0f * fminf(1, pk * 1.4f), P2(PAINT_BUBBLEGUM, 1), P2(PAINT_MAGENTA, 0));
        if (lit && X > -900) { wd_cam(120, 80, 1); sp_sparkler(X - 5.7f * 0.66f, Y + 6.5f * 0.66f, 0.62f, -0.85f, SPK_LIT, t); lp_sparks(X, Y, t + 40, 0, 0.9f); } }
    pa_reset();
}
SHOT(a_hill, { int dy = (int)(-34 * (1 - seg(ta, 0.05f, 2.1f)) - 0.5f); from_behind(ta, dy, V56 * (T_THERE - ta), 1); })
SHOT(e_bloom, { from_behind(ta, 0, -1, 1); })
SHOT(i_answer, { from_behind(ta, 0, -1, 1); })
SHOT(k_sparks, { from_behind(ta, 0, -1, 1); })
SHOT(m_hold, { from_behind(ta, 0, -1, 1); if (ta >= T_IRIS) { int k = (int)((ta - T_IRIS) * 30 + 0.5f); static const float R[6] = { 128, 74, 38, 16, 5, 0 }; if (k >= 5) tk_clear(PAL_BLACK); else tk_post_iris(120, 68, R[k], 1, PAL_BLACK, 0); } })
/* ------------------------------------------------ beside them. World units: the stand is at 0, their feet are at 5 as in SC55, and the Wall is further to the right */
#define GY 5.0f
#define BASE 4.0f
static float top_y(float x) { float r = x > 46 ? x - 46 : 0; return -2.6f + 0.022f * r * r + 0.35f * sinf(x * 0.23f) + 0.25f * sinf(x * 0.61f + 1); }
static float burn(float t) { return t >= T_OUT ? 0 : t < 8.45f ? 1 : fz_c01(0.95f - (t - 8.45f) * 1.05f + 0.34f * sinf(t * 31) * seg(t, 8.45f, 8.7f)) * (1 - seg(t, 8.95f, T_OUT)); }      /* the sparkler, and how it ends */
static void rocket_at(float d, float *x, float *y) { hs_at(0, BASE, 1, d, x, y); }
static void fuse_at(float u, float *x, float *y) { float cx, cy; rocket_at(14, &cx, &cy); const float c = cosf(HS_A), s = sinf(HS_A), a = lerp(-6.6f, -4.0f, u), b = lerp(-0.6f, -0.5f, u) - 0.5f * bump(u, 0, 1); *x = cx + a * c - b * s; *y = cy + a * s + b * c; }
static void beside(float t, float sx, float sy, float k, int load, float shake) {      /* (sx, sy) = the light, k = how big. load 1 = the rocket stands in it */
    pa_reset(); float ox = wd_cx, oy = wd_cy, oz = wd_z; gt_sky(t, 92); hp_draw(1, 0, HL_GOLD, 0, NULL, 0); wd_cam(ox, oy, oz);
    Hl g[3]; int n = 0; if (k > 0.02f) { float r = 62 * k * lp_flick(t); g[n++] = (Hl){ wd_sx(sx), wd_sy(sy + 9), r * wd_z, r * wd_z * 0.82f, 1.25f * fminf(1, k * 1.6f) }; }
    if (t >= T_FUSE && t < T_GO + 0.2f) { float fx, fy; fuse_at(seg(t, T_FUSE, T_GO), &fx, &fy); g[n++] = (Hl){ wd_sx(fx), wd_sy(fy + 5), 31 * wd_z, 26 * wd_z, 0.85f * lp_flick(t + 3) }; }
    if (k > 0.02f) { float q = k * lp_flick(t); nf_halo(sx, sy, 5 * q, 19 * q, PAL_RAMP(RAMP_WOOD, 1), 0.7f); nf_halo(sx, sy, 2 * q, 12 * q, PAL_RAMP(RAMP_WOOD, 3), 0.65f); nf_halo(sx, sy, 1 * q, 6.5f * q, P2(PAINT_HONEY, 1), 0.7f); }
    hl_begin();
    for (int i = 0; i < TW; i++) {
        float x = wd_cx + (i + 0.5f - TW / 2) / wd_z; int e = (int)wd_sy(top_y(x)), p0 = (int)wd_sy(GY - 3.6f + 0.5f * sinf(x * 0.31f)), p1 = (int)wd_sy(GY + 4.6f + 0.6f * sinf(x * 0.23f + 2)); const float ew = (x - 1) / 17, eh = ew <= 0 ? 1 : ew < 1 ? sqrtf(1 - ew * ew) : 0, mid = 0.5f * (p0 + p1); const int way = eh > 0; p0 = (int)(mid + (p0 - mid) * eh); p1 = (int)(mid + (p1 - mid) * eh);
        for (int j = e < 0 ? 0 : e; j < TH; j++) { float u = 1 - (j - e) / (wd_z * 15); tk_fb[j][i] = j < e + 1 ? PAL_RAMP(RAMP_GRASS, 4) : way && j >= p0 && j < p1 ? PAL_RAMP(RAMP_WOOD, j < p0 + 1 ? 3 : 4) : u * 16 > hl_dith(i, j) + 0.5f ? PAL_RAMP(RAMP_GRASS, 3) : PAL_RAMP(RAMP_GRASS, 2); }
    }
    int k0 = (int)floorf((wd_cx - 130 / wd_z) / 4), k1 = (int)floorf((wd_cx + 130 / wd_z) / 4);
    for (int q = k0; q <= k1; q++) for (int r = 0; r < 3; r++) { uint32_t h = tk_hash((uint32_t)(q * 131 + r * 977 + 52000)); if (h % 3 == 0) continue; float x = q * 4 + (h >> 4) % 40 * 0.1f, y = r == 0 ? top_y(x) + 0.6f : r == 1 ? GY + 7 + (h >> 10) % 50 * 0.1f : GY + 13 + (h >> 10) % 60 * 0.1f, a = 1.4f + (h >> 17) % 14 * 0.1f; for (int b = -1; b <= 1; b++) wd_line(x + b * 0.5f, y, x + b * 1.1f, y - a - (b == 0 ? 0.9f : 0), 0.01f, PAL_RAMP(RAMP_GRASS, r ? 4 : 5)); }
    hs_stand(0, BASE, 1, shake); if (load) { float rx, ry; rocket_at(14, &rx, &ry); lp_rocket(rx, ry, 1, HS_A, 1); } hs_rings(0, BASE, 1, shake);
    for (int b = -2; b <= 9; b++) { if (b > 1 && b < 7) continue; float x = -9.5f + b * 2.1f; wd_line(x, BASE + 1.4f, x + 0.3f * (b & 1 ? 1 : -1), BASE - 1.0f - (b & 3) * 0.5f, 0.01f, PAL_RAMP(RAMP_GRASS, 4 + (b & 1))); }      /* nobody has cut the grass round its feet for years */
    hl_end(HL_THINGS, HL_GOLD, 0, g, n);
}
static void gold(Skin *k, int side) { k->rim = P2(PAINT_HONEY, 2); k->rim_side = side; }
/* who walks up, and who stays where. s = where it ends, d = how far behind him */
static float come(float t, float d, float s) { float x = 23 - V56 * (T_THERE - t) - d; return x < s ? x : s; }
static void sunny_c(float t, float x, float yaw, float gx, float gy, int arms) {
    const float w = come(t, 33, -19), back = 6.5f * seg(t, 6.05f, 6.75f), X = x > 900 ? w - back : x; Skin k = sk_sunny(); k.s = 0.92f; gold(&k, 1); Pose p; ca_pose(&p, X, GY, yaw, gx, gy); if (t < 3.9f) act_stride(&p, 200 + w, 10.2f, 0); else if (back > 0 && back < 6.5f) act_stride(&p, 300 - back, 6.5f, 0); act_idle(&p, t * 30, 3, 0.6f); p.blink = bump(t, T_CLUNK, 0.16f);
    p.browL = p.browR = 0.30f; p.mshape = MO_SMILE; p.smile = 0.35f; p.pawL = p.pawR = PW_HOLD;
    if (arms) { rig_contact(&p, 1, X + 5.0f, p.y - 6.6f, 1, -1); rig_contact(&p, 0, X + 7.4f, p.y - 9.4f, 1, -1); }
    if (t >= 4.6f) {                                                    /* lifts it up to him, and lets go */
        const float up = k_ease(t, 4.66f, 4.98f) * (1 - seg(t, 5.16f, 5.46f)); p.sq = 1 + 0.03f * up - 0.03f * bump(t, 4.56f, 0.16f); p.lean = 0.10f * up; p.head_pitch = -0.20f * seg(t, 4.7f, 5.3f); p.ears = 1 + 0.05f * up; if (t < 5.16f) { rig_contact(&p, 1, lerp(X + 5.0f, X + 11.6f, up), p.y + lerp(-6.6f, -14.0f, up), 1, -1); rig_contact(&p, 0, lerp(X + 7.4f, X + 13.0f, up), p.y + lerp(-9.4f, -16.0f, up), 1, -1); } else { p.armL = lerp(0.95f, 0.34f, seg(t, 5.16f, 5.5f)); p.armR = lerp(1.15f, 0.43f, seg(t, 5.16f, 5.5f)); }
    }
    rig_draw(&k, &p, NULL, t * 30); float qx = rig_hand_x[1], qy = rig_hand_y[1], hx = rig_head_x, ty = rig_top_y; if (arms) { lp_rocket(X + 5.2f, p.y - 8.2f, 1, -0.80f, 1); wd_blob_ol(qx, qy + 0.2f, 1.7f, 1.3f, 0, k.fur, INK, WB_OUT | WB_SHADE); }
    Pet q; memset(&q, 0, sizeof q); rig_pet_rest(&q, hx, ty + 1.35f, 0.66f, t * 30); q.horn = 1; q.look_x = 0.7f; q.mood = t > T_CLUNK && t < 6.6f ? 1 : 0; q.sq = 1 - 0.08f * bump(t, T_CLUNK, 0.2f); rig_shadow = 0; rig_pet_draw(&q); pa_reset();
}
static void nana_c(float t) { const float x = come(t, 55, -48); Skin k = sk_nana(); gold(&k, 1); Pose p; ca_pose(&p, x, GY, 0.55f, 0.6f, -0.05f); if (x < -48) act_stride(&p, 300 + x, 10.2f, 0); act_idle(&p, t * 30, 9, 0.7f); p.mshape = MO_SMILE; p.smile = 0.35f; rig_draw(&k, &p, NULL, t * 30); }
static void fuzz_c(float t) { const float x = come(t, 92, -72); Skin k = sk_fuzz(); gold(&k, 1); Pose p; ca_pose(&p, x, GY, 0.50f, 0.6f, 0); if (x < -72) act_stride(&p, 300 + x, 10.2f, 0); p.pawL = p.pawR = PW_HOLD; rig_contact(&p, 1, x + 8.6f, p.y - 11.5f, 1, -1); rig_draw(&k, &p, NULL, t * 30); float hx = rig_hand_x[1], hy = rig_hand_y[1]; gt_candle(hx, hy + 0.2f, 0, 2.35f, (x < -72 ? -0.16f : 0) + hg_lick(t)); wd_blob_ol(hx, hy + 1, 2.0f, 1.45f, 0, k.fur, INK, WB_OUT | WB_SHADE); }
static void bones_c(float t) { const float x = come(t, 108.5f, -94); Bones b; bones_default(&b, x, GY, 1, 0); bones_lod = 1; b.flip = 1; b.open = 1; b.jaw = 0.08f; b.look = 0.8f; if (x < -94) { bones_act_walk(&b, 300 + x, 0); b.x = x; } bones_draw(&b); }
/* Pip knows the rule: four steps. They are counted backwards, without looking away from the rocket */
static void pip_c(float t) {
    const float u = (t - 3.0f) / 0.26f, n = floorf(u), b = u <= 0 ? 0 : u >= 4 ? 4 : n + seg(u - n, 0.1f, 0.9f), x = -92 - 7.65f * b + (t < 3.0f ? V56 * (t - 3.0f) : 0); Skin k = gn_pip_skin(); gold(&k, 1); Pose p; pose_rest(&p, x, GY + 1.6f); p.plant = 1; p.eyes = EY_DOT; act_focus(&p, 0.55f, 0.85f, -0.25f, 1); p.turn = 0.45f; p.browL = p.browR = 0.35f; p.mshape = MO_FLAT; p.ears = 1.04f;
    if (t < 3.0f) act_stride(&p, 300 + V56 * t, 7.65f, 0.35f); else if (b < 4) { const float l = sinf(3.14159f * (u - n)); if ((int)n & 1) p.footL += 3.2f * l; else p.footR += 3.2f * l; p.y -= 0.8f * l; p.sq = 1 - 0.05f * bump(u - n, 0.8f, 0.3f); } else { p.sq = 1 - 0.05f * bump(t, 4.04f, 0.2f); p.mshape = MO_SMILE; p.smile = 0.3f; }
    p.armL = 1.0f; p.elbL = -1.05f; p.pawL = PW_HOLD; p.flops_cup = 1; Skin j = sk_pip(); gold(&j, 1); j.s = 0.55f; sp_save(); rig_draw(&j, &p, NULL, t * 30); float cx = rig_head_x, cy = rig_head_y; sp_only(0, 0, 0, 0); nf_wax(cx + 4.3f, cy - 3.7f, k.s, -0.42f); rig_draw(&j, &p, NULL, t * 30);
}
static float stick_x, stick_y, stick_a;
static void him_c(float f, Mayor *m, void *ctx) {
    (void)ctx; float t = f / 30; mayor_default(m, 23, GY, 0.90f, f); m->fan = 0.34f; m->hair_kick = 0;
    if (t < 4.4f) { const float x = fminf(23, 23 - V56 * (T_THERE - t)); m->x = 23 - V56 * 6; m->front = 0.10f; if (t < T_THERE) { mayor_act_walk(m, V56 * (6 - (T_THERE - t)), 0); } m->x = x; m->expr = MX_HAPPY; m->look_x = 0.85f; m->flutter = 0.6f * (1 - seg(t, 4.0f, 4.3f)); m->armR = 0.95f + 0.52f * sinf(t * 31.4159f) * (t < T_THERE); m->armL = 1.2f; return; }
    m->flip = -1; m->front = 0.10f; m->armL = 0.9f; m->armR = 0.5f; m->expr = MX_HAPPY; m->brow_up = 0.25f; m->look_x = 0.8f; m->look_y = t < 5.2f ? 0.15f : 0.35f * (1 - seg(t, 6.0f, 6.3f)); m->body_dy = 1.0f * bump(t, T_CLUNK - 0.02f, 0.22f); m->lean = 0.07f * fa_beat(t, 4.6f, 4.95f, 6.1f, 6.5f);
    if (t > 6.2f) { const float q = seg(t, 6.3f, 6.5f); m->expr = MX_NEUTRAL; m->look_y = 0.75f * q; m->look_x = lerp(0.8f, 0.35f, q); m->head_pitch = 0.30f * q; m->brow_up = 0.3f; }
}
SHOT(b_line, {
    wd_cam(-35.5f, -31.5f, 1.24f); Mayor m; mayor_solve(him_c, NULL, ta * 30, &m); hand56(&m, 0, m.x + 18.5f, m.y - 30.5f, 1); const float a = -0.85f; float tx = m.x + 18.5f + 8.65f * cosf(a), ty = m.y - 30.9f + 8.65f * sinf(a); beside(ta, tx, ty, 1, 0, 0); wd_cam(-35.5f, -31.5f, 1.24f);
    rig_shadow = P2(PAINT_JET, 0); bones_c(ta); fuzz_c(ta); pip_c(ta); nana_c(ta); sunny_c(ta, 999, 0.70f, 0.8f, -0.1f, 1); wd_blob(m.x, m.y + 0.7f, 8.5f, 1.2f, 0, P2(PAINT_JET, 0), 0); mayor_draw(&m); float hx = mayor_hand_x[0]; float hy = mayor_hand_y[0]; sp_sparkler(hx, hy - 0.4f, 0.92f, a, SPK_LIT, ta); wd_blob_ol(hx, hy + 0.3f, 1.9f, 1.35f, 0, P2(PAINT_CARAMEL, 1), INK, WB_OUT | WB_SHADE); lp_sparks(hx + 8.65f * cosf(a), hy - 0.4f + 8.65f * sinf(a), ta + 40, 0, 1); pa_reset(); })
/* from Sunny's arms into the stand. They are on the two sides of it, and nothing is in front of a face */
static void give_c(float t) {
    const float SX = -19, in = k_ease(t, 5.66f, T_CLUNK), take = seg(t, 4.72f, 5.06f), off = seg(t, 6.08f, 6.46f), dn = seg(t, 6.75f, 6.98f), shake = t > T_CLUNK ? 0.035f * k_spring(t * 30, T_CLUNK * 30, 1, 1.1f, 0.2f) : 0;
    float x, y, a, ax, ay; const float up = k_ease(t, 4.66f, 4.98f), go = seg(t, 5.16f, 5.66f); x = lerp(SX + 5.2f, -3.5f, up); y = GY + lerp(-8.2f, -19.5f, up) - 1.0f * bump(up, 0, 1); a = lerp(-0.80f, -1.0f, up); rocket_at(22, &ax, &ay); x = lerp(x, ax, go); y = lerp(y, ay, go) - 3.0f * bump(go, 0, 1); a = lerp(a, HS_A, go); if (in > 0) { rocket_at(lerp(22, 14, in), &x, &y); }
    float hx = x - 1.0f * cosf(a), hy = y - 1.0f * sinf(a) + 0.6f, rx = lerp(hx, 17.5f, off), ry = lerp(hy, -9.5f, off) - 1.0f * bump(off, 0, 1);      /* his near paw: on the rocket, and then down to where the sparkler comes */
    const float s1 = seg(t, 6.28f, 6.52f), s2 = seg(t, 6.48f, 6.74f); float fx = lerp(lerp(37, 35.5f, s1), 20.5f, s2), fy = lerp(lerp(-25, -12, s1), -8.5f, s2), sa = lerp(-1.05f, -1.30f, s2); if (dn > 0) { rx = lerp(17.5f, 14.5f, dn); ry = lerp(-9.5f, -13.5f, dn); fx = lerp(20.5f, 31, dn); fy = lerp(-8.5f, -9, dn); sa = lerp(-1.30f, -1.95f, dn); } else if (s2 > 0.6f) { const float q = (s2 - 0.6f) / 0.4f; rx = lerp(rx, 19.0f, q); ry = lerp(ry, -8.5f, q); }
    const int near = t >= 6.75f; stick_x = near ? rx : fx; stick_y = near ? ry : fy; stick_a = sa; const float tx = stick_x + 8.65f * cosf(sa), ty = stick_y - 0.4f + 8.65f * sinf(sa); wd_cam(2, -21.5f, 2.35f); beside(t, tx, ty, 1, 0, shake); wd_cam(2, -21.5f, 2.35f);
    rig_shadow = P2(PAINT_JET, 0); nana_c(t); sunny_c(t, 999, lerp(0.66f, 0.58f, go), lerp(0.75f, 0.6f, go), lerp(-0.25f, -0.35f, go), 0); Mayor m; mayor_solve(him_c, NULL, t * 30, &m); hand56(&m, 1, lerp(mayor_hand_x[1], rx, 1), ry, take); hand56(&m, 0, fx, fy, 1); wd_blob(m.x, m.y + 0.7f, 8.5f, 1.2f, 0, P2(PAINT_JET, 0), 0); mayor_draw(&m);
    const int seated = in > 0.02f; if (seated) { lp_rocket(x, y, 1, a, 1); hs_rings(0, BASE, 1, shake); } else lp_rocket(x, y, 1, a, 1);
    if (take > 0.95f) wd_blob_ol(mayor_hand_x[1], mayor_hand_y[1] + 0.3f, 1.9f, 1.35f, 0, P2(PAINT_CARAMEL, 1), INK, WB_OUT | WB_SHADE);
    if (t < 5.16f) { Skin k = sk_sunny(); wd_blob_ol(lerp(SX + 5.0f, SX + 11.6f, up), GY + lerp(-6.4f, -13.8f, up), 1.7f, 1.3f, 0, k.fur, INK, WB_OUT | WB_SHADE); }
    lp_dust(4.2f, -13, t - T_CLUNK, 5, 4, 7); sp_sparkler(stick_x, stick_y - 0.4f, 0.92f, sa, SPK_LIT, t); wd_blob_ol(stick_x, stick_y + 0.3f, 1.9f, 1.35f, 0, P2(PAINT_CARAMEL, 1), INK, WB_OUT | WB_SHADE); lp_sparks(tx, ty, t + 40, 0, 1); pa_reset();
}
SHOT(c_stand, { give_c(ta); })
/* it catches. And then the sparkler goes out in his paw */
static void him_d(float f, Mayor *m, void *ctx) {
    (void)ctx; float t = f / 30; mayor_default(m, 23, GY, 0.90f, f); m->flip = -1; m->front = 0.10f; m->fan = 0.34f; m->hair_kick = 0; m->armL = 0.35f; const float dn = fa_beat(t, 7.12f, 7.5f, 7.85f, 8.25f), see = fa_beat(t, 8.66f, 8.86f, 9.50f, 9.72f), up = seg(t, 9.50f, 9.76f);
    m->expr = MX_NEUTRAL; m->brow_up = 0.30f; m->look_x = 0.85f; m->look_y = lerp(0.45f, 0.70f, dn) + 0.05f * see; m->head_pitch = 0.20f + 0.15f * dn + 0.10f * see; m->lean = 0.08f * dn; m->body_dy = 1.2f * dn; m->blink = bump(t, 8.30f, 0.16f); if (see > 0.3f) { m->expr = MX_WORRY; m->brow_up = 0.1f; } if (up > 0) { m->expr = MX_WORRY; m->brow_up = lerp(0.1f, 0.65f, up); m->look_y = lerp(0.75f, -0.45f, up); m->head_pitch = lerp(0.30f, -0.22f, up); m->blink = bump(t, 9.52f, 0.14f); }
}
SHOT(d_fuse, {
    float fx; float fy; fuse_at(0, &fx, &fy); const float dn = fa_beat(ta, 7.10f, T_FUSE - 0.04f, 7.84f, 8.26f), see = seg(ta, 8.56f, 8.86f), k = burn(ta); float a = lerp(lerp(-1.95f, -2.80f, dn), -1.72f, see); float hx = lerp(lerp(14.5f, fx - 8.65f * cosf(-2.80f), dn), 13.2f, see); float hy = lerp(lerp(-13.5f, fy + 0.4f - 8.65f * sinf(-2.80f), dn), -16.5f, see) + 1.2f * bump(dn, 0, 1);
    const float tx = hx + 8.65f * cosf(a); const float ty = hy - 0.4f + 8.65f * sinf(a); wd_cam(9, -21.5f, 3.0f); beside(ta, tx, ty, k, 1, 0); wd_cam(9, -21.5f, 3.0f);
    hl_begin(); Mayor m; mayor_solve(him_d, NULL, ta * 30, &m); hand56(&m, 1, hx, hy, 1); hand56(&m, 0, 31, -11, 1); mayor_draw(&m); if (k <= 0.02f || ta >= T_OUT) sp_sparkler(hx, hy - 0.4f, 0.92f, a, SPK_OUT, ta); else sp_sparkler(hx, hy - 0.4f, 0.92f, a, SPK_BARE, ta); wd_blob_ol(hx, hy + 0.3f, 1.9f, 1.35f, 0, P2(PAINT_CARAMEL, 1), INK, WB_OUT | WB_SHADE);
    Hl g[2]; int n = 0; g[n++] = (Hl){ wd_sx(tx), wd_sy(ty), 200, 170, 1.5f * k }; if (ta > T_FUSE) { float qx; float qy; fuse_at(seg(ta, T_FUSE, T_GO), &qx, &qy); g[n++] = (Hl){ wd_sx(qx), wd_sy(qy), 120, 100, 0.95f * lp_flick(ta + 3) }; } hl_end(HL_FACES, HL_GOLD, 0.16f, g, n); wd_cam(9, -21.5f, 3.0f);
    if (k > 0.02f) { sp_sparkler(hx, hy - 0.4f, 0.92f, a, SPK_LIT, ta); wd_blob_ol(hx, hy + 0.3f, 1.9f, 1.35f, 0, P2(PAINT_CARAMEL, 1), INK, WB_OUT | WB_SHADE); if (k > 0.35f) lp_sparks(tx, ty, ta + 40, 0, 0.5f + 0.5f * k); }
    if (ta >= T_OUT) for (int q = 0; q < 9; q++) { float age = ta - T_OUT - q * 0.055f; if (age < 0) continue; float v = 1 - age / 1.0f; if (v > 0) { const float ux = tx + 1.2f * sinf(age * 5 + q * 0.5f), uy = ty - 10 * age; nf_halo(ux, uy, 0.3f, 1.3f + 1.5f * age, PAL_GRAY_D, 0.9f * v); nf_halo(ux, uy, 0.1f, 0.7f + 0.9f * age, PAL_GRAY_L, 0.85f * v); } }
    if (ta >= T_FUSE) { float qx; float qy; fuse_at(seg(ta, T_FUSE, T_GO), &qx, &qy); nf_halo(qx, qy, 0.3f, 4.2f * lp_flick(ta + 3), P2(PAINT_HONEY, 1), 0.8f); wd_blob(qx, qy, 0.6f, 0.6f, 0, PAL_WHITE, 0); lp_sparks(qx, qy, ta, T_FUSE, 0.62f); } pa_reset(); })

/* ------------------------------------------------ in front of them. They look up, a little to the right. World units again; each of them gets light when it is their turn */
enum { W_PIP, W_NANA, W_FUZZ, W_BONES, W_SUNNY, W_MASCOT, W_ALL };
static const float WX[W_ALL] = { 0, 23.5f, -23.5f, -46, 46.5f, -64 };
static const float T_LIT[W_ALL] = { 12.06f, 13.36f, 13.52f, 13.84f, 14.02f, 14.66f };            /* pink: from Pip outwards */
static const float T_TURN[W_ALL] = { 29.66f, 29.44f, 29.58f, 29.72f, 29.32f, 0 };               /* purple: from the right */
static float lit_b(int who, float t) { if (t < 20) return seg(t, T_LIT[who], T_LIT[who] + 0.42f) * (1 - 0.06f * seg(t, 15, 18)); if (who == W_MASCOT) return 0.62f * seg(t, 29.80f, 30.22f) * (1 - 0.3f * seg(t, 30.5f, 33)); return 0.06f + 0.66f * seg(t, T_TURN[who], T_TURN[who] + 0.42f) * (1 - 0.3f * seg(t, 30.5f, 33)); }
static void ground_b(float t, int kind, float v) {
    hl_begin(); for (int i = 0; i < TW; i++) { float x = wd_cx + (i + 0.5f - TW / 2) / wd_z; int e = (int)wd_sy(-1.0f + 0.5f * sinf(x * 0.19f) + 0.3f * sinf(x * 0.53f)); for (int j = e < 0 ? 0 : e; j < TH; j++) { float u = 1 - (j - e) / (wd_z * 13); tk_fb[j][i] = j == e ? PAL_RAMP(RAMP_GRASS, 5) : PAL_RAMP(RAMP_GRASS, u * 16 > hl_dith(i, j) + 0.5f ? 4 : 3); } }
    int k0 = (int)floorf((wd_cx - 130 / wd_z) / 3), k1 = (int)floorf((wd_cx + 130 / wd_z) / 3); for (int q = k0; q <= k1; q++) for (int r = 0; r < 3; r++) { uint32_t h = tk_hash((uint32_t)(q * 137 + r * 911 + 61000)); if (h % 3 == 0) continue; float x = q * 3 + (h >> 4) % 30 * 0.1f, y = (r == 0 ? -0.6f : r == 1 ? 3.0f : 8.0f) + (h >> 10) % 40 * 0.1f, a = 1.2f + (h >> 17) % 14 * 0.1f; for (int b = -1; b <= 1; b++) wd_line(x + b * 0.5f, y, x + b * 1.1f, y - a - (b == 0 ? 0.9f : 0), 0.01f, PAL_RAMP(RAMP_GRASS, r == 1 ? 2 : 5)); }
    hl_end(HL_THINGS, kind, v, NULL, 0); (void)t;
}
static void look_b(Pose *p, int who, float t) {                         /* up at the heart; and then a turn to the right, to the other one */
    const float to = t < 20 ? 0 : seg(t, T_TURN[who] + 0.04f, T_TURN[who] + 0.36f), over = t < 20 ? 0 : bump(t, T_TURN[who] + 0.20f, 0.30f); act_focus(p, lerp(0.20f, 0.72f, to) + 0.06f * over, lerp(0.30f, 0.95f, to), lerp(-0.80f, -0.45f, to), 1); p->turn = lerp(0.14f, 0.50f, to); p->head_pitch = lerp(-0.36f, -0.20f, to); p->browL = p->browR = lerp(0.35f, 0.55f, to); p->sq = 1 - 0.03f * over;
}
static void skin_b(Skin *k, int kind, float v) { k->rim = kind == HL_PURPLE ? P2(PAINT_LAVENDER, 2) : P2(PAINT_BUBBLEGUM, 2); k->rim_side = 1; if (v < 0.25f) k->rim = 0; }
static void lens_hearts(float t) {                                      /* the heart, twice, in her glasses */
    for (int q = 0; q < 2; q++) { const float s = rig_lens_r * 0.42f, x = rig_lens_x[q] + rig_lens_r * 0.30f, y = rig_lens_y[q] - rig_lens_r * 0.25f; const uint8_t c = P2(PAINT_ROSE, 1); if (s * wd_z < 1.1f) { tk_px((int)wd_sx(x) - 1, (int)wd_sy(y), c); tk_px((int)wd_sx(x) + 1, (int)wd_sy(y), c); tk_px((int)wd_sx(x), (int)wd_sy(y), c); tk_px((int)wd_sx(x), (int)wd_sy(y) + 1, c); tk_px((int)wd_sx(x) - 1, (int)wd_sy(y) - 1, c); tk_px((int)wd_sx(x) + 1, (int)wd_sy(y) - 1, c); continue; } for (int k = 0; k < 40; k++) { float hx, hy; hf_even(k / 40.0f, &hx, &hy); wd_line(x, y, x + hx * s, y + hy * s, 0.5f * s, c); } } (void)t;
}
static void one_b(int who, float t, int kind) {
    const float x = WX[who], v = lit_b(who, t), a = t - T_LIT[who], in = t < 20 ? seg(a, 0.10f, 0.45f) : 1; pa_reset(); hl_begin();
    if (who == W_BONES) { Bones b; bones_default(&b, x, GY, 1, t * 30); bones_lod = 1; b.flip = 1; b.open = 1; const float to = t < 20 ? 0 : seg(t, T_TURN[who] + 0.04f, T_TURN[who] + 0.36f); b.look = lerp(0.35f, 0.95f, to); b.skull_tilt = lerp(-0.10f, 0.05f, to); b.skull_dy = -0.5f * in; b.jaw = t < 20 ? lerp(0.08f, 0.50f, k_ease(a, 0.14f, 0.50f)) - 0.34f * seg(a, 1.7f, 2.3f) : 0.16f + 0.22f * bump(t, T_TURN[who] + 0.2f, 1.2f); bones_draw(&b); hl_end(HL_FACES, kind, v, NULL, 0); hl_edge(wd_sx(x) + 300, -160, 1, v * 1.3f, kind == HL_PURPLE ? P2(PAINT_LAVENDER, 2) : P2(PAINT_BUBBLEGUM, 2)); return; }
    if (who == W_MASCOT) { Skin k = sk_mascotty(); k.s = 0.92f; skin_b(&k, kind, v); Pose p; pose_rest(&p, x, GY - 3.4f); p.turn = t < 20 ? 0.16f : 0.55f; rig_draw(&k, &p, NULL, 0); hl_end(HL_FACES, kind, v, NULL, 0); return; }
    Pose p; ca_pose(&p, x, who == W_PIP ? GY - 1.6f : GY, 0.2f, 0.3f, -0.8f); act_idle(&p, t * 30, 5 + who * 7, 0.8f); p.blink = 0; look_b(&p, who, t); p.blink = bump(t, T_LIT[who] - 0.12f, 0.16f); if (t < 20) p.browL = p.browR = lerp(0.12f, 0.46f, in);
    if (who == W_NANA) { Skin k = sk_nana(); skin_b(&k, kind, v); p.mshape = MO_SMILE; p.smile = lerp(0.05f, 0.65f, in); p.pawR = PW_HOLD; const float q = t < 20 ? seg(t, 15.0f, 15.5f) : 1; if (q > 0) { p.armR = lerp(0.43f, 0.95f, q); p.elbR = lerp(-0.30f, -1.25f, q); } rig_draw(&k, &p, NULL, t * 30); if (t < 20 && v > 0.55f) lens_hearts(t); }
    if (who == W_FUZZ) { Skin k = sk_fuzz(); skin_b(&k, kind, v); if (t < 20 ? a < 1.9f : t > T_TURN[who] + 0.2f) { p.mshape = MO_O; p.mouth = 0.45f * in; } else { p.mshape = MO_SMILE; p.smile = 0.5f; } p.pawL = p.pawR = PW_HOLD; rig_contact(&p, 1, x + 8.2f, p.y - 10.6f, 1, -1); rig_draw(&k, &p, NULL, t * 30); float hx = rig_hand_x[1], hy = rig_hand_y[1]; hl_end(HL_FACES, kind, v, NULL, 0); nf_halo(hx, hy - 6.5f, 0.5f, 5.5f, P2(PAINT_HONEY, 0), 0.5f); gt_candle(hx, hy + 0.2f, 0, 2.2f, hg_lick(t)); hl_begin(); wd_blob_ol(hx, hy + 1, 2.0f, 1.45f, 0, k.fur, INK, WB_OUT | WB_SHADE); }
    if (who == W_PIP) {
        Skin k = gn_pip_skin(), j = sk_pip(); j.s = 0.55f; skin_b(&k, kind, v); skin_b(&j, kind, v); p.ears = 1.06f + 0.06f * in + 0.05f * k_spring(t * 30, (T_LIT[0] + 0.1f) * 30, 1, 0.9f, 0.16f) * (t > T_LIT[0] + 0.1f && t < 20); p.eyes = EY_DOT; if (t < 20 && a > 0.05f) p.eyes = EY_SPARKLE;
        const float oh = t < 20 ? bump(t, T_OH - 0.03f, 0.62f) : 0; p.mshape = MO_O; p.mouth = 0.30f * in + 0.40f * fmaxf(oh, lip("sc56_scratch", (int)((t - T_OH) * 30 + 0.5f), 15) * (t < 13)); if (t < 20 ? t > 15.2f : t > T_TURN[who] + 1.0f) { p.mshape = MO_SMILE; p.smile = 0.7f; } if (t < T_LIT[0] + 0.08f) { p.mshape = MO_FLAT; }
        p.armL = p.armR = 1.05f; p.elbL = p.elbR = -1.05f; p.pawL = p.pawR = PW_HOLD; p.flops_cup = 1; rig_draw(&j, &p, NULL, t * 30); float cx = rig_head_x, cy = rig_head_y; nf_wax(cx + 4.3f, cy - 3.7f, k.s, -0.42f); rig_draw(&j, &p, NULL, t * 30);
    }
    if (who == W_SUNNY) {
        Skin k = sk_sunny(); k.s = 0.92f; skin_b(&k, kind, v); const float back = t < 20 ? fa_beat(t, 15.7f, 16.1f, 16.9f, 17.3f) : 0;      /* one look at the one who asked for it */
        if (back > 0) { act_focus(&p, lerp(0.20f, -0.55f, back), lerp(0.30f, -0.95f, back), lerp(-0.80f, 0.25f, back), 1); p.turn = lerp(0.14f, -0.24f, back); p.head_pitch = -0.36f * (1 - back); } p.ears = 1.02f + 0.07f * in; p.mshape = MO_SMILE; p.smile = lerp(0.1f, 0.75f, in); p.armL = p.armR = 0.95f; p.elbL = p.elbR = -1.15f; p.pawL = p.pawR = PW_HOLD; rig_draw(&k, &p, NULL, t * 30);
        Pet q; memset(&q, 0, sizeof q); rig_pet_rest(&q, rig_head_x, rig_top_y + 1.35f, 0.66f, t * 30); q.horn = 1; q.look_x = t < 20 ? 0.4f : 0.9f; q.look_y = -0.7f; if (t < 20 ? a > 0.25f : t > T_TURN[who] + 0.3f) { q.mood = 1; q.mouth = 0.55f; q.blush = 0.5f; } rig_shadow = 0; rig_pet_draw(&q);
    }
    hl_end(HL_FACES, kind, v, NULL, 0);
}
static void in_front(float t, float cx, float cy, float z) {
    const int kind = t < 20 ? HL_PINK : HL_PURPLE; pa_reset(); gt_sky(t, TH); wd_cam(cx, cy, z); ground_b(t, kind, t < 20 ? 0.75f * seg(t, 12.06f, 12.5f) : 0.05f + 0.42f * seg(t, 29.3f, 29.8f));
    static const int O[W_ALL] = { W_MASCOT, W_PIP, W_BONES, W_FUZZ, W_NANA, W_SUNNY }; for (int k = 0; k < W_ALL; k++) one_b(O[k], t, kind); pa_reset();
}
#define WIDE_X (-8.0f)
#define WIDE_Y (-26.5f)
#define WIDE_Z 1.78f
SHOT(f_faces, {                                                         /* from the one who asked, back to everybody who came */
    const float u = seg(ta, 12.95f, 14.85f), z0 = 5.1f + 0.10f * (ta - 12), z = z0 * powf(WIDE_Z / z0, u), w = (1 / z - 1 / z0) / (1 / WIDE_Z - 1 / z0); in_front(ta, lerp(0.6f, WIDE_X, w), lerp(-11.6f, WIDE_Y, w), z); fa_caption("...Oh.", ta, T_OH, 1.0f); })
SHOT(j_heads, { in_front(ta, WIDE_X, WIDE_Y, WIDE_Z); })

/* ------------------------------------------------ him, close. He watches it. And for a moment the edges of his picture are the storybook's, and he is nine. His face stays his own */
static float nine(float t) { return seg(t, T_BLEED - 0.10f, T_BLEED + 0.45f) * (1 - seg(t, 20.9f, 21.5f)); }
static void him_g(float f, Mayor *m, void *ctx) {
    (void)ctx; const float t = f / 30, n = nine(t); mayor_default(m, 0, 0, 0.90f, f); m->flip = 1; m->front = 0.10f; m->fan = 0.30f; m->hair_kick = 0; m->armL = 0.5f; m->expr = MX_NEUTRAL; m->look_x = 0.45f; m->look_y = -0.85f; m->head_pitch = -0.40f - 0.08f * n; m->brow_up = 0.40f + 0.40f * n; m->eye_pop = 0.12f * n; m->mouth = 0.04f + 0.10f * n; m->body_dy = -0.6f * n; m->blink = bump(t, 18.40f, 0.18f) + bump(t, 21.46f, 0.24f);
}
static void in_his_eyes(const char *const *pic, uint8_t c, float dx, float dy) {      /* a small picture in each of them, as bright as it really is */
    if (mayor_eye_r <= 0) return;
    const int h = (int)strlen(pic[0]); for (int e = 0; e < 2; e++) for (int j = 0; pic[j]; j++) for (int i = 0; i < h; i++) if (pic[j][i] == '#') tk_px((int)floorf(wd_sx(mayor_eye_x[e] + dx * mayor_eye_r) - h * 0.5f + 0.5f) + i, (int)floorf(wd_sy(mayor_eye_y[e] + dy * mayor_eye_r)) - 2 + j, c);
}
static void kid_star(float x, float y, float r, float a, uint8_t c) { float px[5], py[5]; for (int k = 0; k < 5; k++) { px[k] = x + r * sinf(a + k * 2.513274f); py[k] = y - r * cosf(a + k * 2.513274f); } for (int k = 0; k < 5; k++) wd_line(px[k], py[k], px[(k + 1) % 5] + 0.02f, py[(k + 1) % 5] + 0.02f, 1.5f, c); }      /* in one go, without lifting the crayon */
static void storybook_edges(float t, float c) {                         /* the paper stands still; only the lines boil, 7.5 times a second */
    if (c <= 0) return;
    static uint8_t keep[TH][TW], pic[TH][TW]; memcpy(keep, tk_fb, sizeof keep); const int f = (int)(t * 30 + 0.5f); const uint32_t step = (uint32_t)(f / 4) % 3; wd_cam(120, 80, 1);
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) { const uint32_t h = tk_hash((uint32_t)((i * 3 + j * 4) / 9) * 401u + 77u); if (hl_lay[j][i] == hl_key) tk_fb[j][i] = h % 9 < 2 ? P2(PAINT_NAVY, 2) : h % 9 < 3 ? P2(PAINT_GRAPE, 1) : P2(PAINT_NAVY, 1); }      /* the sky, filled in with slanted strokes */
    static const float S[9][4] = { { 29, 31, 8, 0.1f }, { 61, 15, 5, 0.5f }, { 17, 73, 5.5f, 0.3f }, { 27, 124, 8, -0.2f }, { 184, 15, 5.5f, 0.2f }, { 213, 33, 9, -0.15f }, { 224, 78, 5.5f, 0.4f }, { 209, 124, 7, 0 }, { 168, 146, 5, 0.5f } };
    for (int k = 0; k < 9; k++) { const uint32_t h = tk_hash((uint32_t)k * 97u + step * 31u); kid_star(S[k][0] + (h % 5) * 0.2f, S[k][1] + ((h >> 4) % 5) * 0.2f, S[k][2], S[k][3] + ((h >> 8) % 7 - 3) * 0.02f, k % 4 == 1 ? P2(PAINT_BUBBLEGUM, 2) : P2(PAINT_LEMON, 2)); }
    memcpy(pic, tk_fb, sizeof pic);
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) {
        const float u = fabsf(i - 119.5f) / 120, v = fabsf(j - 79.5f) / 80, d = (1 - powf(u * u * u * u + v * v * v * v, 0.25f)) * 92; const uint32_t a = tk_hash((uint32_t)((i * 3 + j * 4) / 10 + 50) * 131u + 7919u), b = tk_hash((uint32_t)(i / 2) * 13u + (uint32_t)(j / 2) * 1777u), g = tk_hash((uint32_t)i * 31u + (uint32_t)j * 977u), w2 = tk_hash((uint32_t)((i * 3 + j * 4) / 10) * 53u + step * 101u);
        const float w = c * (26 + (a % 100) * 0.13f) - 5 + (b % 100) * 0.045f + (w2 % 5) * 0.5f; if (d >= w) { tk_fb[j][i] = keep[j][i]; continue; } if (d < c * (5 + (a % 100) * 0.055f)) { tk_fb[j][i] = b % 100 < 9 ? P2(PAINT_BONE, 1) : PAL_UI_CREAM; continue; }
        const uint32_t h = tk_hash((uint32_t)(i / 2) * 7919u + (uint32_t)(j / 2) * 104729u + step * 15485863u); int x = i + (int)(h % 3) - 1, y = j + (int)((h >> 3) % 3) - 1; if (h % 7 > 2) { x = i; y = j; } if (x < 0) x = 0; if (y < 0) y = 0; if (x >= TW) x = TW - 1; if (y >= TH) y = TH - 1; const uint8_t q = pic[y][x]; tk_fb[j][i] = g % 100 < (q == P2(PAINT_LEMON, 2) ? 4 : 15) ? PAL_UI_CREAM : q;
    }
}
static const char *const HEART5[] = { ".#.#.", "#####", "#####", ".###.", "..#..", NULL };
static void him_close(float t) {
    pa_reset(); const float z = 4.15f + 0.45f * seg(t, 17.5f, 22.4f), pk = pink(t), c = seg(t, T_BLEED, T_BLEED + 8 / 30.0f) * (1 - seg(t, 20.9f, 21.3f)); gt_sky(t, TH); wd_cam(3.2f, -32.6f, z);
    hl_begin(); Mayor m; mayor_solve(him_g, NULL, t * 30, &m); const float hx = 12.5f, hy = -15.8f - 0.6f * nine(t); hand56(&m, 1, hx, hy, 1); mayor_draw(&m); sp_sparkler(hx, hy - 0.4f, 0.92f, -1.12f, SPK_OUT, t); wd_blob_ol(hx, hy + 0.3f, 1.9f, 1.35f, 0, P2(PAINT_CARAMEL, 1), INK, WB_OUT | WB_SHADE);
    hl_end(HL_FACES, HL_PINK, 1.15f * pk, NULL, 0); hl_edge(420, -240, 2, 1.5f * pk, P2(PAINT_BUBBLEGUM, 2)); in_his_eyes(HEART5, P2(PAINT_MAGENTA, 2), 0.34f, 0.02f); storybook_edges(t, c); pa_reset();
}
SHOT(g_nine, { him_close(ta); })

/* ------------------------------------------------ one heart over the Wall, and both sides of it. On the right somebody's table, close: two bowls, a hand, and no face */
static void dark_bowl(float x, float y, float s, float t) {             /* the storybook's bowls */
    for (int j = 0; j < (int)(8 * s); j++) { float u = j / (8 * s), w = 10.5f * s * sqrtf(1 - u * u * 0.86f); tk_rect((int)(x - w), (int)y + j, (int)(2 * w) + 1, 1, INK); tk_rect((int)(x - w) + 1, (int)y + j, (int)(2 * w) - 1, 1, P2(PAINT_TANGERINE, u > 0.62f ? 0 : 2)); tk_rect((int)(x + w * 0.45f), (int)y + j, (int)(w * 0.5f), 1, P2(PAINT_TANGERINE, u > 0.5f ? 0 : 1)); } tk_rect((int)(x - 4.5f * s), (int)(y + 8 * s), (int)(9 * s), 1, INK);
    wd_blob_ol(x, y, 11.5f * s, 3.1f * s, 0, P2(PAINT_TANGERINE, 1), INK, WB_OUT); wd_blob(x, y + 0.5f, 9.4f * s, 1.9f * s, 0, P2(PAINT_BONE, 1), 0); wd_blob(x - 2.5f * s, y + 0.2f, 2.4f * s, 0.8f, 0, P2(PAINT_BONE, 2), 0); (void)t;
}
static void purple_rocket(float x, float y, float a, float burnt) {     /* (x, y) = its tail. Made at home: brown paper under the purple, string round it, and it isn't straight */
    const float c = cosf(a), s = sinf(a);
#define R(u, v) x + (u) * c - (v) * s, y + (u) * s + (v) * c
    wd_line(R(-16, 1.5f), R(14, 1.8f), 1.5f, PAL_RAMP(RAMP_WOOD, 4)); wd_quad(R(0, -4.5f), R(0, 4.5f), R(23, 4.9f), R(23, -4.2f), P2(PAINT_VAPE_PURPLE, 2), INK); wd_quad(R(1, 1.2f), R(1, 3.9f), R(22.4f, 4.3f), R(22.4f, 1.4f), P2(PAINT_VAPE_PURPLE, 1), 0); wd_quad(R(13, -4.0f), R(13, 1.0f), R(18, 1.2f), R(18, -3.9f), PAL_RAMP(RAMP_WOOD, 5), PAL_RAMP(RAMP_WOOD, 2));
    wd_line(R(5, -4.6f), R(6, 4.8f), 1, PAL_UI_CREAM); wd_line(R(7, -4.6f), R(8, 4.8f), 1, PAL_UI_CREAM); wd_tri(R(22.5f, -6.2f), R(22.5f, 6.4f), R(34, -0.6f), P2(PAINT_GRAPE, 1)); wd_line(R(22.5f, -6.2f), R(34, -0.6f), 0.9f, INK); wd_line(R(34, -0.6f), R(22.5f, 6.4f), 0.9f, INK); wd_line(R(22.5f, 6.4f), R(22.5f, -6.2f), 0.9f, INK);
#undef R
    (void)burnt;
}
static void bottle(float x, float y) { wd_blob_ol(x, y - 6, 5.2f, 7.4f, 0, P2(PAINT_FOREST, 1), INK, WB_OUT); tk_rect((int)x - 5, (int)y - 6, 11, 7, INK); tk_rect((int)x - 4, (int)y - 7, 9, 7, P2(PAINT_FOREST, 1)); tk_rect((int)x - 3, (int)y - 20, 6, 9, INK); tk_rect((int)x - 2, (int)y - 19, 4, 9, P2(PAINT_FOREST, 1)); tk_rect((int)x - 4, (int)y - 21, 8, 3, INK); tk_rect((int)x - 3, (int)y - 20, 6, 1, P2(PAINT_FOREST, 2)); wd_line(x - 2.6f, y - 9, x - 2.4f, y - 2, 0.9f, P2(PAINT_MINT, 1)); }
static void fuse_r(float u, float *x, float *y) { *x = 153.5f + 8.5f * u; *y = 95 + 8.5f * u - 5.5f * bump(u, 0, 1) * 0.7f; }      /* 0 = at the rocket, 1 = where it is lit */
static void sooty(float x, float y, float a, int match) {               /* the hand that holds (x, y). An arm comes with it from the corner, and nobody with the arm */
    const uint8_t li = PAL_RAMP(RAMP_STONE, 4), mid = PAL_RAMP(RAMP_STONE, 3), dk = PAL_RAMP(RAMP_STONE, 2), cl = P2(PAINT_BONE, 2); const float c = cosf(a), s = sinf(a), hx = x - 15 * c, hy = y - 15 * s;      /* the middle of the palm */
#define R(u, v) hx + (u) * c - (v) * s, hy + (u) * s + (v) * c
    wd_tube(R(-58, 2), R(-7, 0.5f), 8.5f, 4.6f, INK, dk, mid, li); if (match) { wd_line(R(5, -1), R(15.5f, -0.5f), 1.6f, PAL_RAMP(RAMP_WOOD, 5)); wd_blob(R(15.5f, -0.5f), 1.7f, 1.7f, 0, P2(PAINT_CHERRY, 1), 0); }
    wd_blob_ol(hx, hy, 8.2f, 6.6f, a, mid, INK, WB_OUT | WB_SHADE); for (int k = 0; k < 3; k++) { const float v = 4.6f - 3.4f * k, u = 7.2f - 0.9f * (k == 0) - 0.3f * (k == 2); wd_blob_ol(R(u, v), 4.1f, 2.0f, a - 0.25f + 0.18f * k, mid, INK, WB_OUT | WB_SHADE); wd_tri(R(u + 2.6f, v - 1.7f), R(u + 2.9f, v + 0.9f), R(u + 6.0f, v - 1.6f), cl); }
    wd_blob_ol(R(4.2f, -5.0f), 4.4f, 2.2f, a + 0.55f, mid, INK, WB_OUT | WB_SHADE); wd_tri(R(6.9f, -4.6f), R(7.4f, -2.2f), R(10.4f, -2.6f), cl); for (int k = 0; k < 9; k++) { const uint32_t h = tk_hash((uint32_t)k * 71u + 9u); wd_blob(R(-26 + (float)(h % 30), -3 + (float)((h >> 6) % 60) * 0.1f), 1.5f, 0.9f, a, dk, 0); }
#undef R
}
static void flame_px(float x, float y, float h, float t) { const float w = sinf(t * 23) * 0.8f + sinf(t * 37 + 1) * 0.5f; wd_blob(x + 0.3f * w, y - h * 0.42f, 2.5f, h * 0.56f, 0.10f * w, P2(PAINT_TANGERINE, 2), 0); wd_blob(x + 0.2f * w, y - h * 0.34f, 1.7f, h * 0.40f, 0.08f * w, P2(PAINT_LEMON, 2), 0); wd_blob(x, y - h * 0.22f, 0.9f, h * 0.2f, 0, PAL_WHITE, 0); }
#define T_SCR 22.6f
#define T_FS2 23.2f
static void south(float t) {                                            /* in screen pixels. Only what is right of the Wall is used */
    pa_reset(); const float pk = pink(t), st = k_ease(t, T_SCR - 0.06f, T_SCR + 0.10f), in = k_ease(t, 22.20f, 22.50f), up = k_ease(t, 22.78f, 23.14f), off = seg(t, 23.44f, 23.92f), lit = seg(t, T_SCR + 0.04f, T_SCR + 0.16f) * (1 - seg(t, 23.50f, 23.58f)), fs = t >= T_FS2; float fx, fy, mx, my, ma = -2.55f; const float bu = seg(t, T_FS2, 25.4f); fuse_r(1, &fx, &fy);
    gt_sky(t, TH); hf_glow(HX, HY, HR_, t - T_BLOOM, pk); hf_heart(HX, HY, HR_, t - T_BLOOM, 1 - 0.18f * seg(t, 16, 21) - 0.27f * seg(t, 21, T_SINK), gone(t)); wd_cam(120, 80, 1);
    for (int i = 118; i < TW; i++) { const int y = (int)(86 + 5 * sinf(i * 0.041f + 1) + 3 * sinf(i * 0.13f) + (i % 17 < 3 ? -2 : 0)); tk_rect(i, y, 1, TH - y, PAL_RAMP(RAMP_STONE, 0)); if (pk > 0.1f) tk_px(i, y, ((i + 1) & 1) ? P2(PAINT_MAGENTA, 0) : P2(PAINT_GRAPE, 0)); }      /* the dark behind it. It has an edge, and that is all */
    mx = lerp(lerp(262, 207, in), 178, st); my = lerp(lerp(150, 119, in), 117.5f, st) + 1.2f * bump(t, T_SCR - 0.2f, 0.2f); mx = lerp(mx, fx, up); my = lerp(my, fy + 1.2f, up) - 7 * bump(up, 0, 1); ma = lerp(-2.62f, -2.38f, up); mx = lerp(mx, 268, off); my = lerp(my, 150, off);
    const float fl = lp_flick(t), fl2 = lp_flick(t + 3); float bx, by; fuse_r(1 - bu, &bx, &by); if (lit > 0.02f) nf_halo(mx, my - 3, 3, 25 * lit * fl, P2(PAINT_RUST, 0), 0.62f); if (fs) nf_halo(bx, by, 2, 18 * fl2, P2(PAINT_RUST, 0), 0.6f);
    hl_begin(); wd_quad(112, 108, 262, 108, 262, 117, 112, 117, PAL_RAMP(RAMP_WOOD, 4), 0); for (int k = 0; k < 9; k++) { const uint32_t h = tk_hash((uint32_t)k * 53u + 3u); tk_rect(122 + (int)(h % 105), 109 + (int)((h >> 8) % 7), 7 + (int)((h >> 12) % 12), 1, PAL_RAMP(RAMP_WOOD, 3)); } tk_rect(112, 117, 128, 6, PAL_RAMP(RAMP_WOOD, 2)); tk_rect(112, 107, 128, 1, INK); tk_rect(112, 123, 128, 1, INK); tk_rect(112, 117, 128, 1, PAL_RAMP(RAMP_WOOD, 5)); wd_quad(206, 124, 214, 124, 213, 162, 207, 162, PAL_RAMP(RAMP_WOOD, 2), INK); tk_rect(183, 116, 2, 8, INK);
    dark_bowl(191, 99, 1, t); dark_bowl(221, 100, 1, t); purple_rocket(149, 89, -1.72f, bu); bottle(147, 113); for (int k = 0; k < 10; k++) { const float u0 = k / 10.0f * (1 - bu), u1 = (k + 1) / 10.0f * (1 - bu); float ax, ay, cx, cy; fuse_r(u0, &ax, &ay); fuse_r(u1, &cx, &cy); wd_line(ax, ay, cx + 0.02f, cy + 0.02f, 1.2f, PAL_UI_CREAM); } wd_line(149.5f, 90.5f, 153.6f, 95, 1.2f, PAL_UI_CREAM); if (in > 0) sooty(mx, my, ma, 1);
    Hl g[2]; int n = 0; if (lit > 0.02f) g[n++] = (Hl){ mx, my - 3, 62 * fl, 50 * fl, 1.3f * lit }; if (fs) g[n++] = (Hl){ bx, by, 50 * fl2, 40 * fl2, 1.05f }; hl_end(HL_THINGS, HL_GOLD, 0.16f, g, n); hl_edge(HX + 20, -260, 1, 1.3f * pk, P2(PAINT_MAGENTA, 0)); hl_edge(HX + 20, -260, 1, 0.75f * pk, P2(PAINT_ROSE, 1));
    for (int b = 0; b < 2; b++) for (int k = 0; k < 2; k++) for (int q = 0; q < 15; q++) { const float a = fmodf(t * 0.62f + k * 0.5f + b * 0.31f, 1), v = q / 15.0f, yy = 95 - 21 * v - 3 * a, xx = (b ? 221 : 191) - 3.5f + k * 7 + 1.9f * sinf(v * 5.5f - t * 3.1f + k * 2 + b); if (v * 9 + a * 4 < hl_dith((int)xx, (int)yy) * 0.72f + 1.5f) tk_px((int)xx, (int)yy, v < 0.45f ? PAL_GRAY : PAL_GRAY_D); }      /* somebody put food in them. They are warm */
    if (t >= T_SCR - 0.02f && t < T_SCR + 0.15f) { const float q = (t - T_SCR) / 0.15f; for (int k = 0; k < 9; k++) { const uint32_t h = tk_hash((uint32_t)k * 41u + (uint32_t)(t * 30 + 0.5f) * 7u); const float X = lerp(207, mx, 1 - k / 9.0f * (1 - 0.3f * q)); if ((h & 15) > 15 * q) tk_px((int)X, 117 - (int)((h >> 4) % 3), (h >> 7) & 1 ? P2(PAINT_LEMON, 2) : P2(PAINT_TANGERINE, 2)); } tk_star((int)mx, (int)my - 1, 4 - (int)(3 * q), P2(PAINT_LEMON, 2)); tk_star((int)mx, (int)my - 1, 2, PAL_WHITE); }      /* scratch */
    if (lit > 0.02f) flame_px(mx + 0.5f, my + 1, (3 + 7 * lit) * (0.92f + 0.10f * fl), t);
    if (t >= T_SCR + 0.10f && t < T_SCR + 0.5f) lp_sparks(178, 117, t, T_SCR + 0.10f, 2.2f);
    if (t > 23.56f && t < 24.4f) nf_halo(lerp(210, 222, off), 124 - 14 * (t - 23.56f), 1, 4, PAL_GRAY_D, 0.5f * (1 - seg(t, 23.6f, 24.3f)));
    if (fs) { wd_blob(bx, by, 1.6f, 1.6f, 0, PAL_WHITE, 0); lp_sparks(bx, by, t, T_FS2, 2.7f); } pa_reset();
}
static void bricks(int x, int w, int y0, int y1, int drop, float v) {   /* the Wall, from its end: one stone, and then two halves */
    for (int j = y0; j < y1; j++) { const int y = j - drop; if (y < 0 || y >= TH) continue; const int r = j / 8, q = j % 8; for (int i = 0; i < w; i++) { const int X = x + i; if (X < 0 || X >= TW) continue; uint8_t c = i == 0 || i == w - 1 ? PAL_RAMP(RAMP_STONE, 0) : q == 7 || ((r & 1) && i == w / 2) ? PAL_RAMP(RAMP_STONE, 1) : q == 0 ? PAL_RAMP(RAMP_STONE, 6) : PAL_RAMP(RAMP_STONE, tk_hash((uint32_t)r * 37u + (uint32_t)((r & 1) && i > w / 2)) % 3 == 0 ? 4 : 5); tk_fb[y][X] = hl_c(HL_THINGS, HL_PINK, v, X, y, c); } }
}
SHOT(h_split, {
    static uint8_t A[TH][TW]; static uint8_t L[TH][TW]; static uint8_t S[TH][TW]; const int f0 = (int)((ta - T_WIPE) * 30 + 0.5f); const int in = f0 < 10 ? f0 / 2 + 1 : 5; const int out = f0 < 71 ? 0 : (f0 - 71) / 2 + 1; const float v = 0.30f + 0.45f * pink(ta);
    from_behind(ta, 0, -1, 1); memcpy(L, tk_fb, sizeof L); south(ta); memcpy(S, tk_fb, sizeof S); if (in < 5) { him_close(ta); memcpy(A, tk_fb, sizeof A); }
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) tk_fb[j][i] = j >= in * 32 ? A[j][i] : i < 120 || i >= 240 - 24 * out ? L[j][i] : S[j][i];
    hl_init(); bricks(115, 10, 0, in * 32 - (f0 < 10 && !(f0 & 1) ? 32 : 0), 0, v); if (f0 < 10 && !(f0 & 1)) bricks(115, 10, (in - 1) * 32, in * 32, 4, v + 0.25f); if (out && out < 5) bricks(240 - 24 * out - 5, 10, 0, TH, 0, v + (((f0 - 71) & 1) ? 0 : 0.25f)); })

/* ------------------------------------------------ the hum. The same tune as at dawn. On the ladder he stopped dead on the Ab; today there is one note more */
#define HUM0 37.0f
#define HUM_FROM (MINGLE_N - 8)                                        /* the end of the tune */
static const float HUM[8][2] = { { 0, 0.36f }, { 0.38f, 0.36f }, { 0.76f, 0.36f }, { 1.14f, 0.96f }, { 2.20f, 0.36f }, { 2.58f, 0.36f }, { 2.96f, 0.56f }, { 3.76f, 0.74f } };
static float humming(float t) { float v = 0; for (int k = 0; k < 8; k++) v = fmaxf(v, seg(t, HUM0 + HUM[k][0] - 0.03f, HUM0 + HUM[k][0] + 0.05f) * (1 - seg(t, HUM0 + HUM[k][0] + HUM[k][1] - 0.10f, HUM0 + HUM[k][0] + HUM[k][1]))); return v; }
static void him_h(float f, Mayor *m, void *ctx) {
    (void)ctx; const float t = f / 30, u = t - HUM0, still = seg(u, 3.42f, 3.56f), sw = sinf(u / 1.14f * 6.2832f) * seg(u, 0, 0.5f) * (1 - seg(u, 3.0f, 3.46f)), b = fabsf(sinf(u / 0.38f * 3.1416f)) * seg(u, 0, 0.2f) * (1 - seg(u, 2.96f, 3.1f)), last = seg(u, 3.70f, 3.95f), breath = bump(u, 3.52f, 0.34f);
    mayor_default(m, 0, 0, 0.90f, f); m->flip = 1; m->front = 0.10f; m->armL = 0.5f + 0.15f * sw; m->lean = 0.06f * sw + 0.03f * last; m->head_tilt = 0.10f * sw + 0.05f * last; m->head_dy = -0.6f * b - 0.5f * breath; m->squash = 1 + 0.02f * (1 - b) * (1 - still) + 0.035f * breath - 0.02f * last * (1 - seg(u, 4.4f, 4.6f)); m->wattle = 0.25f * sw; m->hat_tilt = -0.08f * sw; m->fan = 0.32f + 0.08f * b + 0.06f * last; m->flutter = 0.3f * (1 - still); m->hair_kick = 0.4f * sw; m->mouth = 0.03f + 0.05f * humming(t);
    const int shut = (u > 0.72f && u < 3.50f) || u > 3.72f; m->expr = shut ? MX_HAPPY : MX_NEUTRAL; m->look_x = lerp(0.45f, 0.75f, still); m->look_y = lerp(-0.85f, -0.35f, still); m->head_pitch = lerp(lerp(-0.38f, -0.10f, seg(u, 0.5f, 0.9f)), lerp(-0.14f, -0.24f, last), still); m->brow_up = 0.35f + 0.20f * breath + 0.15f * last;
}
static void note56(float x, float y, float age, uint8_t c, uint8_t st) {            /* the ones that came off his beak at dawn */
    if (age < 0 || age > 50) return;
    const float dx = 3 * sinf(age * 0.15f), dy = -age * 0.45f, s = age > 40 ? 1 - (age - 40) / 10 : 1; wd_blob_ol(x + dx, y + dy, 1.3f * s, s, -0.4f, c, st, WB_OUT); wd_line(x + dx + 1.1f * s, y + dy, x + dx + 1.1f * s + 0.01f, y + dy - 4.2f * s, 0.4f, st); wd_line(x + dx + 1.1f * s, y + dy - 4.2f * s, x + dx + 2.8f * s, y + dy - 2.8f * s, 0.4f, st);
}
SHOT(l_hum, {
    pa_reset(); const float u = ta - HUM0; const float pu = purple(ta); gt_sky(ta, TH); wd_cam(3.5f, -29.5f, 3.45f); hl_begin(); Mayor m; mayor_solve(him_h, NULL, ta * 30, &m); float dip = 0; for (int k = 0; k < 8; k++) dip += bump(u, HUM[k][0] - 0.05f, 0.24f) * (k == 3 || k == 7 ? 1.2f : 0.8f); const float hx = 13.5f + 6 * m.lean; const float hy = -14.6f + dip; const float a = -1.05f + 0.20f * m.head_tilt * 5 + 0.05f * dip;      /* he beats time with it: it isn't good for anything else any more */
    hand56(&m, 1, hx, hy, 1); mayor_draw(&m); sp_sparkler(hx, hy - 0.4f, 0.92f, a, SPK_OUT, ta); wd_blob_ol(hx, hy + 0.3f, 1.9f, 1.35f, 0, P2(PAINT_CARAMEL, 1), INK, WB_OUT | WB_SHADE); hl_end(HL_FACES, HL_PURPLE, 0.16f + 1.0f * pu, NULL, 0); hl_edge(420, -200, 1, 0.55f + 1.5f * pu, P2(PAINT_LAVENDER, 1)); static const char *const DOT[] = { "##", "##", NULL }; in_his_eyes(DOT, P2(PAINT_BUBBLEGUM, 2), 0.10f, 0.35f); in_his_eyes(DOT, P2(PAINT_VAPE_PURPLE, 2), 0.50f, 0.10f);
    static const float N[5] = { 0, 1.14f, 2.20f, 2.96f, 3.76f }; for (int k = 0; k < 5; k++) note56(mayor_head_x + 14.0f + (k & 1), mayor_head_y + 1.5f, (u - N[k] - 0.05f) * 30, k & 1 ? P2(PAINT_LAVENDER, 2) : P2(PAINT_BUBBLEGUM, 2), k & 1 ? P2(PAINT_VAPE_PURPLE, 2) : P2(PAINT_MAGENTA, 1)); pa_reset(); })

/* ------------------------------------------------ the sound. His slow tune goes on from SC55, bar after bar, and then the rocket has the rest of it */
static void ring_out(double t, int m, float len, int wave, float v) { static const float L[4] = { 0.28f, 0.52f, 0.76f, 1 }, V[4] = { 0.34f, 0.28f, 0.22f, 0.16f }; for (int k = 0; k < 4; k++) tk_note(t, len * L[k], m, wave, v * V[k]); }
static float room56(float t, float len) { return t < T_GO - 0.02f ? fminf(len, T_GO - 0.01f - t) : 0; }      /* MUTE: nothing rings on past it */
static void slow56(int bar, float v) {
    static const float A[6] = { 0, 0.266667f, 0.533333f, 0.8f, 1.6f, 2.4f }; static const int M[6] = { 72, 72, 72, 76, 79, 84 }; const float b = -1.0f + bar * 3.2f;      /* bar 0 began in SC55 */
    for (int i = 0; i < 6; i++) { float t = b + A[i], n = room56(t, i < 3 ? 0.42f : 1.05f); if (n <= 0 || t < 0) continue; ring_out(t, M[i], n, TKV_SINE, 0.24f * v); tk_note(t, fminf(n, i < 3 ? 0.10f : 0.20f), M[i], TKV_TRI, 0.055f * v); }
    for (int i = 0; i < 4; i++) { float t = b + i * 0.8f, n = room56(t, 0.7f); if (n <= 0 || t < 0) continue; ring_out(t, i & 1 ? 43 : bar & 1 ? 45 : 48, n, TKV_TRI, 0.17f * v); if (i & 1) { ring_out(t, 60, fminf(n, 0.6f), TKV_SINE, 0.07f * v); ring_out(t, 64, fminf(n, 0.6f), TKV_SINE, 0.07f * v); } }
}
static void burning(double t0, double t1, float near) { for (int k = 0; t0 + k * 0.045 < t1; k++) { uint32_t h = tk_hash(k * 61u + (uint32_t)(t0 * 64)); double t = t0 + k * 0.045 + (h % 30) * 0.001; tk_note(t, 0.012 + (h >> 5) % 10 * 0.001, 88 + (h >> 9) % 16, TKV_NOISE, near * (0.045f + (h >> 14) % 50 * 0.0016f)); if (k % 5 == 0) tk_note(t, 0.24, 98, TKV_NOISE, near * 0.022f); } }
static void hiss(double t0, double t1, float v) { for (int k = 0; t0 + k * 0.03 < t1; k++) { uint32_t h = tk_hash(k * 47u + (uint32_t)(t0 * 90)); double t = t0 + k * 0.03; tk_note(t, 0.045, 93 + h % 7, TKV_NOISE, v * (0.75f + (h >> 5) % 50 * 0.01f)); } }      /* a fuse: fsss */
static void glitter(double t0, double t1, float v, int seed) { for (int k = 0; k < (int)((t1 - t0) * 16); k++) { uint32_t h = tk_hash(k * 83u + seed); float u = (h % 1000) * 0.001f; u *= u; tk_note(t0 + u * (t1 - t0), 0.010 + (h >> 11) % 8 * 0.001, 90 + (h >> 15) % 14, TKV_NOISE, v * (1 - 0.8f * u) * (0.5f + (h >> 20) % 50 * 0.01f)); } }      /* far away, and high up */
static void hum(double t, float len, int m, float v) {                 /* with the beak shut: it comes up to the note, and it shakes a little when it is long */
    tk_slide(t, 0.06, m - 1, m, TKV_TRI, v * 0.8f); for (float a = 0.05f; a < len - 0.02f; a += 0.07f) { const float n = fminf(0.085f, len - a), e = (a < 0.15f ? 0.9f : 1) * (1 - 0.45f * a / len); tk_note(t + a, n, m, TKV_TRI, v * e); tk_note(t + a, n, m + 12, TKV_SINE, v * 0.28f * e * (1 + 0.25f * sinf(a * 34))); }
}
void tk_music(void) {
    const int take = lip_ready("a4_08_mayor_01");                      /* his own voice, if it has been recorded: then the whole hum, and its end is where ours is */
    line_at("a4_08_pip_01", T_OH); babble_line(T_OH, 0.34f, 80, 0.22f); line_at("a4_08_mayor_01", take ? 32.0f : HUM0);
    for (int b = 0; b < 4; b++) slow56(b, 1);
    /* they come up the hill */
    for (int k = 0; k < 11; k++) { float t = 0.1f + k * 0.4f, v = t < 2.5f ? 0.50f : 0.85f; tk_note(t, 0.04, k & 1 ? 57 : 60, TKV_NOISE, 0.26f * v); tk_note(t, 0.07, k & 1 ? 43 : 46, TKV_TRI, 0.26f * v); } for (int k = 0; k < 41; k++) { float t = k * 0.1f, v = t < 2.5f ? 0.45f : 0.8f; tk_note(t, 0.050, k & 1 ? 71 : 66, TKV_NOISE, (k & 1 ? 0.07f : 0.13f) * v); }
    for (int k = 0; k < 15; k++) tk_note(0.07f + k * 0.2667f, 0.04, 40 + (k % 3), TKV_NOISE, 0.06f);
    for (int k = 0; k < 9; k++) { float t = 0.3f + k * 0.392f; tk_note(t, 0.014, 98, TKV_SQ12, 0.05f); tk_note(t + 0.085, 0.012, 93, TKV_SQ12, 0.035f); }
    for (int k = 0; k < 4; k++) tk_note(3.26f + k * 0.26f, 0.03, 52 + k % 2, TKV_NOISE, 0.15f);      /* four small steps back */
    for (int k = 0; k < 8; k++) burning(k, k + 1 - 0.02, k < 3 ? 0.45f : k < 4 ? 0.65f : k < 7 ? 0.8f : 1.0f);
    burning(8.0, 8.46, 1.0f); burning(8.52, 8.66, 0.9f); burning(8.74, 8.82, 0.7f); burning(8.92, 9.0, 0.5f);
    /* the rocket, and the stand that waited for it */
    tk_note(4.74, 0.05, 76, TKV_NOISE, 0.10f); tk_note(5.05, 0.06, 72, TKV_NOISE, 0.14f); for (int k = 0; k < 6; k++) tk_note(5.66 + k * 0.045, 0.035, 80 - k, TKV_NOISE, 0.09f); tk_slide(5.68, 0.24, 61, 57, TKV_SQ12, 0.025f);
    tk_note(T_CLUNK, 0.10, 36, TKV_TRI, 0.50f); tk_note(T_CLUNK, 0.05, 45, TKV_NOISE, 0.34f); tk_note(T_CLUNK, 0.09, 52, TKV_SQ25, 0.11f); ring_out(T_CLUNK, 75, 0.55f, TKV_SINE, 0.16f); ring_out(T_CLUNK, 82, 0.35f, TKV_SINE, 0.09f); tk_note(T_CLUNK + 0.11, 0.05, 40, TKV_TRI, 0.16f);
    tk_note(6.24, 0.04, 54, TKV_NOISE, 0.12f); tk_note(6.58, 0.04, 56, TKV_NOISE, 0.12f); tk_note(6.72, 0.03, 70, TKV_NOISE, 0.10f);
    /* fsss. And the small one goes out */
    tk_note(T_FUSE, 0.10, 90, TKV_NOISE, 0.24f); hiss(T_FUSE, T_GO, 0.085f); tk_note(T_OUT - 0.02, 0.05, 96, TKV_NOISE, 0.16f); tk_note(T_OUT + 0.04, 0.20, 88, TKV_NOISE, 0.05f);
    /* thin and quiet; and then soft. There is no bang */
    for (int k = 0; k < 12; k++) tk_note(T_GO + k * 0.04, 0.06, 78 + k, TKV_NOISE, 0.20f * (1 - k / 14.0f));
    tk_slide(T_GO + 0.02, 0.78, 88, 96, TKV_SINE, 0.055f); hiss(T_GO + 0.4, T_GO + 0.8, 0.022f);
    tk_slide(T_BLOOM, 0.30, 43, 31, TKV_SINE, 0.62f); tk_note(T_BLOOM, 0.14, 31, TKV_TRI, 0.26f); tk_note(T_BLOOM, 0.07, 36, TKV_NOISE, 0.13f); glitter(T_BLOOM + 0.05, 13.4, 0.36f, 5); glitter(13.4, 17.8, 0.13f, 77);
    /* the crayon, for as long as it takes to fill in a sky */
    for (int k = 0; k < 4; k++) tk_note(T_BLEED + k * 0.066, 0.05, k & 1 ? 84 : 80, TKV_NOISE, 0.17f);
    tk_note(20.95, 0.05, 82, TKV_NOISE, 0.10f); tk_note(21.05, 0.05, 79, TKV_NOISE, 0.09f);
    /* five courses; then both sides at once; then five courses back, and the trowel */
    for (int k = 0; k < 5; k++) { tk_note(T_WIPE + k * 2 / 30.0, 0.035, 48 - (k & 1), TKV_TRI, 0.22f); tk_note(T_WIPE + k * 2 / 30.0, 0.025, 54, TKV_NOISE, 0.12f); const double b = T_WIPE + (71 + k * 2) / 30.0; tk_note(b, 0.035, 47 + (k & 1), TKV_TRI, 0.20f); tk_note(b, 0.025, 54, TKV_NOISE, 0.11f); } const double tink = T_WIPE + 79 / 30.0; tk_note(tink, 0.02, 108, TKV_SQ12, 0.07f); ring_out(tink, 100, 0.55f, TKV_SINE, 0.34f); ring_out(tink, 107, 0.3f, TKV_SINE, 0.14f);
    glitter(22.3, 24.3, 0.12f, 31); for (int k = 0; k < 4; k++) tk_note(T_SCR - 0.03 + k * 0.028, 0.032, 82 + k * 4, TKV_NOISE, 0.46f); tk_note(T_SCR + 0.09, 0.16, 84, TKV_NOISE, 0.26f); tk_note(T_SCR + 0.22, 0.22, 76, TKV_NOISE, 0.09f); tk_note(T_FS2, 0.10, 91, TKV_NOISE, 0.30f); hiss(T_FS2, T_WIPE + 77 / 30.0, 0.085f); tk_note(23.5, 0.05, 88, TKV_NOISE, 0.07f);
    glitter(T_SINK + 0.1, 27.0, 0.13f, 11);
    /* and an answer, from further away */
    hiss(T_UP, T_UP + 0.30, 0.045f); tk_slide(T_UP, 0.58, 89, 97, TKV_SINE, 0.050f); tk_slide(T_THUMP, 0.26, 48, 36, TKV_SINE, 0.46f); tk_note(T_THUMP, 0.10, 36, TKV_TRI, 0.17f); tk_note(T_THUMP, 0.05, 40, TKV_NOISE, 0.08f); glitter(T_THUMP + 0.05, 30.0, 0.25f, 19); glitter(30.0, 34.5, 0.09f, 23);
    if (!take) for (int k = 0; k < 8; k++) hum(HUM0 + HUM[k][0], HUM[k][1], MINGLE[HUM_FROM + k][0], k == 7 ? 0.29f : 0.33f);
    /* and then there is nothing at all: no tune, no joke, and not even the iris makes a sound */
}

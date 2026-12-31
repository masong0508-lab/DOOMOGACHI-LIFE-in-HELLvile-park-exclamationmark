/* sc55.c - SC55 (4-07) THE JOKE GRAVEYARD, LAUNCH HILL PATH. They cross it from left to right, at one pace, and nobody says a word.
 * The sparkler goes first, and its light goes ahead of him over the grass: the whole hillside is drawn four times, from dark to lit, and
 * the light chooses, pixel by pixel, which of the four is seen. So the light really finds things. Here it finds a small stone.
 * His wings stop. His feet don't. Eight frames. Then his wings start again, and only Sunny has seen it.
 * The tune is the one from the crate (SC54): bar 5 at 0.4 s, bar 6 at 3.6. A step of his is half a beat, 0.4 s; everybody else
 * has shorter legs. The camera stays low, and there is no sky in it. */
#include "gate_set.h"
#include "launch_props.h"
static void hand54(Mayor *m, int near, float x, float y, float w) { float ax, ay; if (w <= 0) return; mayor_hand_at(m, near, &ax, &ay); x = lerp(ax, x, w); y = lerp(ay, y, w); if (near) mayor_near_hand(m, x, y, NULL, NULL); else mayor_far_hand(m, x, y, NULL, NULL); }
#define SHOTS(X) X(a_cross, 3.6) X(b_stone, 4.8) X(c_hill, 2.6)
#include "scene_tl.h"
#undef SHOT
#define SHOT(name, ...) \
    void scene_##name(int f, int n) { float ta = (float)tk_scene_start(#name) + f / 30.0f; (void)n; __VA_ARGS__ } \
    void scene_##name##_audio(double t0, double dur) { (void)t0; (void)dur; }
#define bump fz_bump
#define BAR5 0.4f
#define V55 19.125f                                                    /* his step is 7.65 long */
#define STOP 4.6f
#define SAD (STOP + 8 / 30.0f)
#define GO (STOP + 13 / 30.0f)
#define PATH 5.0f                                                      /* where their feet are */
/* the small stone stands at 0. He is there at 5.86 s, and the others after him */
static float OFF;                                                      /* the first shot is 75 further back along the path */
static float at55(float t, float behind) { return V55 * (t - 5.86f) - behind + OFF; }
#define D_SUNNY 33.0f
#define D_NANA 55.0f
#define D_PIP 73.0f
#define D_FUZZ 92.0f
#define D_BONES 108.5f
static float hill(float x) { float d = x - 34; return d <= 0 ? 0 : d < 24 ? -0.30f * d * d / 48 : -0.30f * (d - 12); }      /* on the right it goes up */

/* ------------------------------------------------ the hillside. L = 0 dark .. 3 in the light; lx = where the light is, for the shadows */
#define ST(k) PAL_RAMP(RAMP_STONE, k)
#define BO(k) PAL_RAMP(RAMP_BONE, k)
static const uint8_t FACE[4] = { ST(1), ST(2), BO(3), BO(6) }, SIDE[4] = { ST(0), ST(1), BO(1), BO(3) }, RIM[4] = { ST(2), ST(4), BO(5), PAL_WHITE }, CUT[4] = { ST(0), ST(0), BO(0), BO(1) }, FIELD[5] = { PAL_PAINT(PAINT_JET, 0), PAL_RAMP(RAMP_GRASS, 0), PAL_RAMP(RAMP_GRASS, 1), PAL_RAMP(RAMP_GRASS, 2), PAL_RAMP(RAMP_GRASS, 3) }, WAY[4] = { PAL_RAMP(RAMP_WOOD, 0), PAL_RAMP(RAMP_WOOD, 1), PAL_RAMP(RAMP_WOOD, 2), PAL_RAMP(RAMP_WOOD, 4) };
static int dith(int i, int j) { static const uint8_t M[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; return M[(j & 3) * 4 + (i & 3)]; }
/* capitals cut by somebody who was nine. s = the height of a letter; the letters are not all as big as each other */
static float kid(float x, float y, float s, const char *txt, uint8_t c, uint8_t lit, int draw) {
    static const char K[] = "FLUYTHECODRI."; static const int8_t G[13][20] = {
        { 6, 0, 0, 0, 0, 10, 99, 0, 5, 4, 5, 100 }, { 0, 0, 0, 10, 6, 10, 100 }, { 0, 0, 0, 7, 2, 10, 5, 10, 7, 7, 7, 0, 100 }, { 0, 0, 3, 5, 99, 7, 0, 3, 5, 3, 10, 100 }, { 0, 0, 7, 0, 99, 3, 0, 4, 10, 100 }, { 0, 0, 0, 10, 99, 6, 0, 6, 10, 99, 0, 5, 6, 5, 100 }, { 6, 0, 0, 0, 0, 10, 6, 10, 99, 0, 5, 5, 5, 100 },
        { 6, 1, 3, 0, 0, 3, 0, 7, 3, 10, 6, 9, 100 }, { 3, 0, 0, 3, 0, 7, 3, 10, 7, 7, 7, 3, 3, 0, 100 }, { 0, 0, 0, 10, 4, 10, 7, 6, 6, 2, 3, 0, 0, 0, 100 }, { 0, 10, 0, 0, 4, 0, 6, 2, 4, 5, 0, 5, 99, 3, 5, 7, 10, 100 }, { 0, 0, 0, 10, 100 }, { 0, 9, 1, 10, 100 } };
    float x0 = x; int n = 0;
    for (; *txt; txt++, n++) {
        const char *q = strchr(K, *txt); if (!q || !*q) { x += 0.55f * s; continue; }
        const int8_t *g = G[q - K]; float k = 1 + 0.08f * sinf(n * 2.7f + 0.6f), up = 0.06f * s * sinf(n * 1.9f), w = 0; float lx = 0, ly = 0; int have = 0;
        for (int i = 0; g[i] != 100;) { if (g[i] == 99) { have = 0; i++; continue; } float u = g[i] * 0.1f * s * k, v = g[i + 1] * 0.1f * s * k, gx = x + u, gy = y + up + v; if (u > w) w = u; i += 2; if (have && draw) { if (lit) wd_line(lx + 0.4f, ly + 0.4f, gx + 0.4f, gy + 0.41f, 0.01f, lit); wd_line(lx, ly, gx + 0.01f, gy, 0.01f, c); } lx = gx; ly = gy; have = 1; }
        x += w + 0.30f * s;
    } return x - x0;
}
/* one stone. (x, y) = the middle of its foot */
static void slab(float x, float y, float w, float h, int L, float lx, float round) {
    if (L) { float k = (x - lx) * 0.035f; if (k > 1.2f) k = 1.2f; if (k < -1.2f) k = -1.2f; float sx = k * h * 0.8f; wd_quad(x - w * 0.48f, y, x + w * 0.48f, y, x + w * 0.44f + sx, y - h * 0.86f, x - w * 0.44f + sx, y - h * 0.86f, FIELD[L > 1 ? 1 : 0], 0); wd_blob(x + sx, y - h * 0.86f, w * 0.44f, h * round * 0.9f, 0, FIELD[L > 1 ? 1 : 0], 0); }
    const float top = y - h * (1 - round); wd_blob(x + 1.0f, top, w * 0.5f + 0.5f, h * round + 0.5f, 0, INK, 0); wd_rect(x - w * 0.5f - 0.5f, top, w + 2.0f, y - top + 0.4f, INK, 0);
    wd_blob(x + 1.0f, top, w * 0.5f, h * round, 0, SIDE[L], 0); wd_rect(x - w * 0.5f + 1.2f, top, w, y - top, SIDE[L], 0);
    wd_blob(x, top, w * 0.5f, h * round, 0, RIM[L], 0); wd_blob(x + 0.35f, top + 0.6f, w * 0.5f - 0.25f, h * round - 0.2f, 0, FACE[L], 0); wd_rect(x - w * 0.5f, top, w, y - top, FACE[L], 0); wd_rect(x - w * 0.5f, top, 0.5f, y - top, RIM[L], 0);
}
static void moss(float x, float y, float w, int L, int seed) { for (int k = 0; k < (int)(w * 0.7f); k++) { uint32_t h = tk_hash(k * 53u + seed); float u = x - w * 0.5f + (h % 100) * 0.01f * w; wd_line(u, y + 0.6f, u + (int)((h >> 8) % 3) - 1, y - 0.8f - (h >> 11) % 18 * 0.1f, 0.01f, FIELD[L + 1]); } }
static void stones55(int L, float lx) {
    /* the ones nobody reads */
    static const float R[19][4] = { { -228, -31, 11, 12 }, { -207, -42, 9, 10 }, { -186, -33, 11, 13 }, { -166, -47, 8, 9 }, { -120, -46, 9, 10 }, { -112, -30, 10, 12 }, { -96, -40, 9, 10 }, { -77, -28, 11, 13 }, { -60, -12, 17, 19 }, { -58, -42, 9, 9 }, { -36, -23, 13, 15 }, { -17, -37, 9, 11 }, { 5, -31, 11, 12 }, { 27, -21, 12, 14 }, { 24, -44, 8, 9 }, { 47, -30, 10, 12 }, { 68, -40, 9, 10 }, { 88, -25, 10, 12 }, { 112, -38, 9, 9 } };
    for (int k = 0; k < 19; k++) { float y = R[k][1] + hill(R[k][0]); slab(R[k][0], y, R[k][2], R[k][3], L ? L - (L > 1 && R[k][1] < -15) : 0, lx, 0.32f); moss(R[k][0], y, R[k][2], L, k * 31); }
    /* GRANDPA PUFF'S MOUSTACHE: it wears it */
    { const float x = -203, y = -14; slab(x, y, 36, 22, L, lx, 0.34f); for (int q = -1; q <= 1; q += 2) for (int o = 1; o >= 0; o--) { wd_blob(x + q * 4.2f, y - 21.6f, 4.4f + 0.5f * o, 1.9f + 0.5f * o, q * 0.25f, o ? INK : RIM[L], 0); wd_blob(x + q * 9.0f, y - 23.4f, 2.3f + 0.5f * o, 1.1f + 0.5f * o, -q * 0.9f, o ? INK : RIM[L], 0); } int px = (int)floorf(wd_sx(x) + 0.5f), py = (int)floorf(wd_sy(y - 15.4f) + 0.5f); sp_tiny(px - 27, py, "GRANDPA PUFF'S", CUT[L]); sp_tiny(px - 17, py + 8, "MOUSTACHE", CUT[L]); moss(x, y, 36, L, 7); }
    /* THE GREAT CAKE OF '89: two tiers, and a stone cherry */
    { const float x = -103, y = -15; slab(x, y, 38, 16, L, lx, 0.10f); slab(x, y - 15.6f, 24, 8, L, x, 0.16f); wd_blob_ol(x, y - 25.2f, 1.9f, 1.8f, 0, RIM[L], INK, WB_OUT); for (int k = 0; k < 9; k++) wd_blob(x - 17 + k * 4.25f, y - 14.4f, 1.9f, 1.5f + (k & 1) * 0.8f, 0, RIM[L], 0); int px = (int)floorf(wd_sx(x) + 0.5f), py = (int)floorf(wd_sy(y - 10.0f) + 0.5f); sp_tiny(px - 27, py, "THE GREAT CAKE", CUT[L]); sp_tiny(px - 11, py + 7, "OF '89", CUT[L]); moss(x, y, 38, L, 11); }
    /* he was a great man: his stone is taller than the Mayor's hat, so the hat never hides the words */
    { const float x = -153, y = -5; slab(x, y, 60, 66, L, lx, 0.17f); int px = (int)floorf(wd_sx(x) + 0.5f), py = (int)floorf(wd_sy(y - 58.5f) + 0.5f); tk_text(px - 45, py, "Rest in pieces,", CUT[L], 1); tk_text(px - 33, py + 11, "Mr. Huggins", CUT[L], 1); tk_text(px - 21, py + 22, "the 1st", CUT[L], 1); moss(x, y, 60, L, 3); }
    /* the small one */
    {
        const float x = 0, y = -4; slab(x, y, 28, 20.5f, L, lx, 0.20f); static const char *const T[3] = { "FLUFFY", "THE CLOUD.", "DRIFTED." }; for (int k = 0; k < 3; k++) { float w = kid(0, 0, 2.95f, T[k], 0, 0, 0) - 0.9f; kid(x - w * 0.5f, y - 17.0f + k * 5.2f, 2.95f, T[k], CUT[L], L > 1 ? RIM[L] : 0, 1); } moss(x, y, 28, L, 5);
        const float cx = x - 5.5f, cy = y - 20.6f; static const uint8_t I0[4] = { PAL_PAINT(PAINT_MAGENTA, 0), PAL_PAINT(PAINT_ROSE, 1), PAL_PAINT(PAINT_BUBBLEGUM, 1), PAL_PAINT(PAINT_BUBBLEGUM, 2) }, I1[4] = { PAL_PAINT(PAINT_ROSE, 0), PAL_PAINT(PAINT_ROSE, 2), PAL_PAINT(PAINT_BUBBLEGUM, 2), PAL_WHITE }, CP[4] = { PAL_PAINT(PAINT_SKY, 0), PAL_PAINT(PAINT_SKY, 0), PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_SKY, 2) };
        wd_quad(cx - 2.5f, cy - 2.4f, cx + 2.5f, cy - 2.4f, cx + 1.9f, cy + 0.3f, cx - 1.9f, cy + 0.3f, CP[L], INK); for (int k = 0; k < 2; k++) wd_line(cx - 0.8f + k * 1.6f, cy - 2.0f, cx - 0.65f + k * 1.3f, cy, 0.01f, SIDE[L]);
        wd_blob_ol(cx, cy - 3.1f, 3.0f, 1.5f, 0, I0[L], INK, WB_OUT); wd_blob_ol(cx + 0.1f, cy - 4.5f, 2.1f, 1.3f, 0, I0[L], INK, WB_OUT); wd_blob(cx + 0.1f, cy - 4.2f, 1.9f, 1.1f, 0, I0[L], 0); wd_blob(cx - 0.9f, cy - 3.4f, 1.0f, 0.4f, -0.3f, I1[L], 0); wd_blob(cx - 0.4f, cy - 4.9f, 0.7f, 0.35f, -0.3f, I1[L], 0); wd_blob_ol(cx + 0.2f, cy - 6.1f, 0.8f, 0.8f, 0, PAL_PAINT(PAINT_CHERRY, L > 1 ? 1 : 0), INK, WB_OUT);
    }
}
static void yard(int L, float lx) {
    for (int i = 0; i < TW; i++) {
        float x = wd_cx + (i + 0.5f - TW / 2) / wd_z, g = hill(x); int p0 = (int)wd_sy(g + 1.2f + 0.5f * sinf(x * 0.31f)), p1 = (int)wd_sy(g + 9.6f + 0.6f * sinf(x * 0.23f + 2));
        for (int j = 0; j < TH; j++) {
            float up = (wd_sy(g) - j) / wd_z; uint8_t c; if (j < p0) { float u = 1 - up / 62.0f; c = u * 16 > dith(i, j) + 0.5f ? FIELD[L + 1] : FIELD[L]; } else if (j < p1) c = j < p0 + 2 ? FIELD[L] : WAY[L]; else { float u = 0.7f - (j - p1) / (wd_z * 9); c = u * 16 > dith(i, j) + 0.5f ? FIELD[L] : FIELD[L > 1 ? 1 : 0]; }
            tk_fb[j][i] = c;
        }
    }
    int k0 = (int)floorf((wd_cx - 75) / 5), k1 = (int)floorf((wd_cx + 75) / 5);
    for (int k = k0; k <= k1; k++) for (int r = 0; r < 6; r++) { uint32_t h = tk_hash((uint32_t)(k * 131 + r * 977 + 40000)); if (h % 3 == 0) continue; float x = k * 5 + (h >> 4) % 50 * 0.1f, y = hill(x) - 3 - r * 9 - (h >> 10) % 70 * 0.1f, a = 1.3f + (h >> 17) % 12 * 0.1f; for (int q = -1; q <= 1; q++) wd_line(x + q * 0.5f, y, x + q * 1.0f, y - a - (q == 0 ? 0.8f : 0), 0.01f, FIELD[L + 1]); }
    for (int k = k0 * 2; k <= k1 * 2; k++) { uint32_t h = tk_hash((uint32_t)(k * 57 + 90000)); if (h % 4) continue; float x = k * 2.5f, y = hill(x) + 3 + (h >> 6) % 50 * 0.1f; wd_line(x, y, x + 0.8f + (h >> 12) % 10 * 0.1f, y + 0.01f, 0.01f, L ? WAY[L - 1] : FIELD[0]); }
    stones55(L, lx);
}
typedef struct { float x, y, r, k; } Lt;
static void light55(const Lt *l, int n) {
    static uint8_t Y[4][TH][TW]; for (int L = 0; L < 4; L++) { yard(L, l[0].x); memcpy(Y[L], tk_fb, sizeof Y[L]); }
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) { float v = 0; for (int k = 0; k < n; k++) { float dx = (i + 0.5f - wd_sx(l[k].x)) / (l[k].r * wd_z), dy = (j + 0.5f - wd_sy(l[k].y)) * 1.25f / (l[k].r * wd_z), d = l[k].k * (1 - sqrtf(dx * dx + dy * dy)); if (d > v) v = d; } v *= 3.6f; if (v > 3) v = 3; int b = (int)v; if (b < 3 && (v - b) * 16 > dith(i, j) + 0.5f) b++; tk_fb[j][i] = Y[b][j][i]; }
}

/* ------------------------------------------------ the procession */
static int wings(float t) { return t < STOP || t >= GO; }
static void giggs55(float f, Mayor *m, void *ctx) {
    (void)ctx; float t = f / 30, w = t < STOP ? t : t < GO ? STOP : t; mayor_default(m, at55(0, 0), PATH, 0.90f, f); m->front = 0.10f; mayor_act_walk(m, V55 * t, 0); m->y = PATH + hill(m->x); const int on = wings(t), sad = t >= STOP && t < SAD;
    m->expr = sad ? MX_WORRY : MX_HAPPY; m->brow_up = sad ? 0 : 0.15f; m->look_x = sad ? 0.85f : 0.9f; m->look_y = sad ? 0.75f : 0; if (sad) { m->head_dy += 1.0f; m->head_tilt += 0.06f; m->head_pitch = 0.5f; m->hat_tilt = -0.14f; } m->fan = 0.34f; m->flutter = on ? 0.60f : 0; m->armR = 0.95f + 0.52f * sinf(w * 31.4159f); m->armL = 1.2f; m->hair_kick = 0;
}
/* the eight frames: the lids drop at the outside. The model has no such lids, so they are laid over its own */
static void sad_lids(const Mayor *m) {
    const float S = m->s, hx = mayor_head_x, hy = mayor_head_y + 1.7f * m->head_pitch * S;
    for (int q = -1; q <= 1; q += 2) { float cx = hx + S * (1.44f + q * 3.0f), cy = hy - 1.2f * S, in = cx - q * 2.5f * S, out = cx + q * 2.7f * S, y0 = cy - 1.9f * S, y1 = cy + 0.5f * S; wd_quad(in, cy - 3.3f * S, out, cy - 3.3f * S, out, y1, in, y0, PAL_SKIN(SKIN_PEACH, 2), 0); wd_line(in, y0, out, y1, 0.8f * S, PAL_RAMP(RAMP_PEACH, 1)); }
}
static float gx55, gy55, ga55;                                         /* his hand, and where the sparkler points */
static void mayor55(float t) {
    Mayor m; mayor_solve(giggs55, NULL, t * 30, &m); if (!wings(t)) { m.blink = 0; m.flutter = 0; } float hy = m.y - 30.5f + 0.35f * m.body_dy; wd_blob(m.x, m.y + 0.7f, 8.5f, 1.2f, 0, PAL_PAINT(PAINT_JET, 0), 0); hand54(&m, 0, m.x + 18.5f, hy, 1); mayor_draw(&m); if (m.expr == MX_WORRY) sad_lids(&m); gx55 = mayor_hand_x[0]; gy55 = mayor_hand_y[0]; ga55 = -0.85f;
    sp_sparkler(gx55, gy55 - 0.4f, 0.92f, ga55, SPK_LIT, t); wd_blob_ol(gx55, gy55 + 0.3f, 1.9f, 1.35f, 0, PAL_PAINT(PAINT_CARAMEL, 1), INK, WB_OUT | WB_SHADE); lp_sparks(gx55 + 8.65f * cosf(ga55), gy55 - 0.4f + 8.65f * sinf(ga55), t + 40, 0, 1.0f);
}
static void sunny55(float t) {
    const float x = at55(t, D_SUNNY), y = PATH + hill(x), saw = seg(t, STOP + 0.10f, STOP + 0.24f), st = seg(t, 5.05f, 5.30f) * (1 - seg(t, 7.12f, 7.36f)), hat = seg(t, 7.12f, 7.36f), ds = -x; Skin k = sk_sunny(); k.s = 0.92f; k.rim = PAL_PAINT(PAINT_HONEY, 2); k.rim_side = 1; Pose p; ca_pose(&p, x, y, 0.80f, 0.8f, -0.05f); act_stride(&p, V55 * t + 1.3f, 10.2f, 0);
    float gx = lerp(0.9f, 0.35f, st * seg(ds, 14, 2)), gy = lerp(lerp(-0.10f, -0.30f, saw), 0.55f, st); gy = lerp(gy, -0.42f, hat); act_focus(&p, lerp(lerp(0.80f, 0.60f, st), 0.74f, hat), gx, gy, 1); p.head_pitch = 0.20f * st - 0.12f * hat; p.browL = p.browR = 0.16f + 0.34f * fmaxf(saw * (1 - st) * (t < 5.3f), hat) + 0.26f * st; p.ears = 1 - 0.10f * st - 0.06f * hat; p.mshape = MO_FLAT; p.smile = 0; if (t < STOP + 0.1f) { p.mshape = MO_SMILE; p.smile = 0.35f; } p.blink = fmaxf(bump(t, 7.16f, 0.17f), bump(t, 5.08f, 0.15f));
    p.pawL = p.pawR = PW_HOLD; rig_contact(&p, 1, x + 5.0f, p.y - 6.6f, 1, -1); rig_contact(&p, 0, x + 7.4f, p.y - 9.4f, 1, -1); rig_draw(&k, &p, NULL, t * 30); float qx = rig_hand_x[1], qy = rig_hand_y[1], hx = rig_head_x, ty = rig_top_y; lp_rocket(x + 5.2f, p.y - 8.2f, 1.0f, -0.80f, 1); wd_blob_ol(qx, qy + 0.2f, 1.7f, 1.3f, 0, k.fur, INK, WB_OUT | WB_SHADE);
    Pet q; memset(&q, 0, sizeof q); rig_pet_rest(&q, hx, ty + 1.35f, 0.66f, t * 30); q.horn = 1; q.look_x = 0.7f; rig_shadow = 0; rig_pet_draw(&q); pa_reset();
}
static void nana55(float t) {
    const float x = at55(t, D_NANA), y = PATH + hill(x), px = at55(t, D_PIP), py = PATH + 0.8f + hill(px); Skin k = sk_nana(); k.rim = PAL_PAINT(PAINT_HONEY, 2); k.rim_side = 1; Pose p; ca_pose(&p, x, y, 0.62f, 0.7f, 0.05f); act_stride(&p, V55 * t + 4.0f, 10.2f, 0); p.mshape = MO_SMILE; p.smile = 0.3f; rig_contact(&p, 0, x - 11.4f, p.y - 8.6f, 1, 1); rig_draw(&k, &p, NULL, t * 30); float hx = rig_hand_x[0], hy = rig_hand_y[0];
    Skin j = gn_pip_skin(); j.rim = PAL_PAINT(PAINT_HONEY, 2); j.rim_side = 1; Pose c; pose_rest(&c, px, py); c.plant = 1; c.eyes = EY_DOT; c.mshape = MO_OPEN; c.mouth = 0.35f; c.browL = c.browR = 0.35f; c.ears = 1.06f; c.turn = 0.5f; act_focus(&c, 0.55f, 0.8f, -0.45f, 1); act_stride(&c, V55 * t, 7.65f, 0.35f); c.armL = 0.35f; rig_contact(&c, 1, hx - 0.5f, hy + 0.3f, 1, -1);
    sp_save(); rig_draw(&j, &c, NULL, t * 30); float cx = rig_head_x, cy = rig_head_y; sp_only(0, 0, 0, 0); nf_wax(cx - 1.6f, cy - 4.6f, j.s, -0.42f); rig_draw(&j, &c, NULL, t * 30); float s = 0.66f, gx, gy, b = 0.16f * sinf(t * 15.7f) + 0.12f; sp_flops_grip(s, b, 0, &gx, &gy); sp_flops(rig_hand_x[0] - gx, rig_hand_y[0] - gy, s, b, 0.7f, 0.3f * sinf(t * 15.7f), 0, 0); rig_grip(0, 0.5f, 0.7f);
}
static float fx55(float t) { return at55(t, D_FUZZ) + 8.6f; }
static void fuzz55(float t) {
    const float x = at55(t, D_FUZZ), y = PATH + hill(x); Skin k = sk_fuzz(); k.rim = PAL_PAINT(PAINT_HONEY, 2); k.rim_side = 1; Pose p; ca_pose(&p, x, y, 0.55f, 0.6f, 0.1f); act_stride(&p, V55 * t + 2.2f, 10.2f, 0); p.pawL = p.pawR = PW_HOLD; rig_contact(&p, 1, x + 8.6f, p.y - 11.5f, 1, -1); rig_draw(&k, &p, NULL, t * 30); float hx = rig_hand_x[1], hy = rig_hand_y[1]; gt_candle(hx, hy + 0.2f, 0, 2.35f, -0.16f + hg_lick(t)); wd_blob_ol(hx, hy + 1.0f, 2.0f, 1.45f, 0, k.fur, INK, WB_OUT | WB_SHADE);
}
static void bones55(float t) { Bones b; bones_default(&b, at55(0, D_BONES), PATH, 1, 0); bones_lod = 1; b.flip = 1; b.open = 1; b.jaw = 0.08f; b.look = 0.8f; bones_act_walk(&b, V55 * t, 0); b.y = PATH + hill(b.x); bones_draw(&b); }
/* a few blades right in front of the lens: the camera lies in the grass */
static void near55(void) {
    const float ox = wd_cx, oy = wd_cy, oz = wd_z, per = 330 * oz * 0.8f; wd_cam(120, 80, 1);
    for (int k = 0; k < 36; k++) { uint32_t h = tk_hash((uint32_t)(k * 173 + 70000)); if (h % 5 > 1) continue; float x = 120 + (k * 9.2f - 165 - ox * 1.25f) * oz * 0.8f; x -= per * floorf((x + 40) / per); if (x > 270) continue; float a = 4 + (h >> 5) % 4; for (int q = -2; q <= 2; q++) wd_line(x + q * 1.6f, 161, x + q * 2.6f + (int)((h >> 9) % 3) - 1, 161 - a + 1.2f * (q < 0 ? -q : q), 0.01f, FIELD[(q & 1) ? 1 : 2]); }
    wd_cam(ox, oy, oz);
}
static void all55(float t, float r, float low) {
    const float mx = at55(t, 0), my = PATH + hill(mx), tx = mx + 18.5f + 8.65f * cosf(-0.85f), ty = my - 30.9f + 8.65f * sinf(-0.85f); Lt l[2] = { { tx, ty + low, r * lp_flick(t), 1.0f }, { fx55(t), PATH + hill(fx55(t)) - 12, 27, 0.62f } }; light55(l, 2); nf_halo(tx, ty, 2, 13 * lp_flick(t), PAL_PAINT(PAINT_HONEY, 1), 0.65f);
    pa_reset(); rig_shadow = PAL_PAINT(PAINT_JET, 0); bones55(t); fuzz55(t); nana55(t); sunny55(t); mayor55(t); near55(); pa_reset();
}
SHOT(a_cross, { OFF = -75; wd_cam(-163, -26.0f, 1.7f); all55(ta, 84, 0); })
SHOT(b_stone, { OFF = 0; float u = fz_c01((ta - 6.4f) / 1.4f); float run = V55 * 1.4f * (u * u * u - 0.5f * u * u * u * u) + V55 * fmaxf(0, ta - 7.8f); wd_cam(-17 + run, -22.5f, 2.7f); all55(ta, 47 + 15 * seg(ta, 5.3f, 6.2f), 13); })
SHOT(c_hill, { OFF = 0; wd_cam(46, -28, 1.5f); all55(ta, 62, 13); })

/* ------------------------------------------------ sound */
static void ring_out(double t, int m, float len, int wave, float v) { static const float L[4] = { 0.28f, 0.52f, 0.76f, 1 }, V[4] = { 0.34f, 0.28f, 0.22f, 0.16f }; for (int k = 0; k < 4; k++) tk_note(t, len * L[k], m, wave, v * V[k]); }
/* a note may not ring into the quiet, and none starts in it. The bars go on being counted */
static float room55(float t, float len) { return t < STOP - 0.01f ? fminf(len, STOP - t) : t < GO - 0.01f ? 0 : len; }
static void slow55(int bar, float v) {
    static const float A[6] = { 0, 0.266667f, 0.533333f, 0.8f, 1.6f, 2.4f }; static const int M[6] = { 72, 72, 72, 76, 79, 84 }; const float b = BAR5 + bar * 3.2f, end = 11 - 0.02f;
    for (int i = 0; i < 6; i++) { float t = b + A[i], n = room55(t, i < 3 ? 0.42f : 1.05f); if (n <= 0 || t >= end) continue; ring_out(t, M[i], n, TKV_SINE, 0.24f * v); tk_note(t, fminf(n, i < 3 ? 0.10f : 0.20f), M[i], TKV_TRI, 0.055f * v); }
    for (int i = 0; i < 4; i++) { float t = b + i * 0.8f, n = room55(t, 0.7f); if (n <= 0 || t >= end) continue; ring_out(t, i & 1 ? 43 : bar & 1 ? 48 : 45, n, TKV_TRI, 0.17f * v); if (i & 1) { ring_out(t, 60, fminf(n, 0.6f), TKV_SINE, 0.07f * v); ring_out(t, 64, fminf(n, 0.6f), TKV_SINE, 0.07f * v); } }
}
static void burning(double t0, double t1, float near) { for (int k = 0; t0 + k * 0.045 < t1; k++) { uint32_t h = tk_hash(k * 61u + (uint32_t)(t0 * 64)); double t = t0 + k * 0.045 + (h % 30) * 0.001; tk_note(t, 0.012 + (h >> 5) % 10 * 0.001, 88 + (h >> 9) % 16, TKV_NOISE, near * (0.045f + (h >> 14) % 50 * 0.0016f)); if (k % 5 == 0) tk_note(t, 0.24, 98, TKV_NOISE, near * 0.022f); } }
static float near55s(float t) { return t < 3.6f ? 0.6f : t < 5.8f ? 1 : t < 8.4f ? 1 - 0.65f * fz_c01((t - 5.8f) / 1.6f) : 0.5f; }      /* how near he is */
void tk_music(void) {
    for (int b = 0; b < 4; b++) slow55(b, 1);
    for (int k = 0; k < 11; k++) burning(k, k + 1 - 0.02, 0.9f * near55s(k + 0.5f));
    /* his wings: ten beats a second. It is a small sound, and then it isn't there */
    for (int k = 0; k < 110; k++) { float t = k * 0.1f; if (t > STOP - 0.09f && t < GO - 0.01f) continue; float v = near55s(t); tk_note(t, 0.050, k & 1 ? 71 : 66, TKV_NOISE, (k & 1 ? 0.07f : 0.13f) * v); }
    /* his feet, and they never stop */
    for (int k = 0; k < 28; k++) { float t = k * 0.4f, v = near55s(t); tk_note(t, 0.04, k & 1 ? 57 : 60, TKV_NOISE, 0.26f * v); tk_note(t, 0.07, k & 1 ? 43 : 46, TKV_TRI, 0.26f * v); }
    /* everybody else's, soft, and one who clicks */
    for (int k = 0; k < 41; k++) { float t = 0.07f + k * 0.2667f; tk_note(t, 0.04, 40 + (k % 3), TKV_NOISE, t > 5.0f ? 0.075f : 0.05f); }
    for (int k = 0; k < 28; k++) { float t = 0.18f + k * 0.392f, v = t < 2.4f ? 0.05f : t < 3.6f ? 0.10f : t < 8.4f ? 0.05f : t < 9.3f ? 0.07f : 0.11f; tk_note(t, 0.014, 98, TKV_SQ12, v); tk_note(t + 0.085, 0.012, 93, TKV_SQ12, v * 0.7f); }
}

/* lantern_set.h - THE BANDSTAND WITH ONE LIGHT LEFT, and that light is him: the end of SC27, and all of Act Two from SC30 on.
 * It is the stage of stand_set.h. Its lanterns hang there, and they are out. Bonejangles' ribs glow from the inside like a paper lantern,
 * and everything else in the picture has the light that gets there from them, or from a candle, or none.
 * Nothing here has a memory: a frame can be drawn alone. t is in seconds. Include gate_set.h (or freeze_set.h) before fog_set.h. */
#ifndef PILOT_LANTERN_SET_H
#define PILOT_LANTERN_SET_H
#include "giggle_night.h"
#include "bake_set.h"
#include "fog_set.h"
#include "fog_acting.h"
#define LN_X (-40.0f)                    /* he stands here, from SC26 to SC52 */
#define LN_BT 0.4285714f                 /* a beat at 140: the HOOK, and then the RIFF */

/* ------------------------------------------------ the stage. ln_burn: how much each of its lanterns still gives; 0 = out */
static float ln_burn[7], ln_all;
static int ln_open;                      /* 1 = the gust has been here (SC32): the south half stands open, and the crate is in it */
/* pull = something draws them to him, kick = and lets them go */
static inline void ln_lamps(float t, float pull, float kick) {
    for (int i = 0; i < 16; i++) { float u = i / 16.0f, v = (i + 1) / 16.0f; wd_line(-72 + 72 * u, -72 + 20 * u * (1 - u), -72 + 72 * v, -72 + 20 * v * (1 - v), 0.35f, PAL_PAINT(PAINT_CHOCOLATE, 0)); }
    for (int i = 0; i < 7; i++) {
        const float u = (i + 0.5f) / 7, x = -72 + 72 * u + 0.4f * sinf(t * 1.7f + i * 1.3f) + pull * (LN_X + 72 - 72 * u) * 0.05f + 1.2f * kick * (72 * u > 32 ? 1 : -1), y = -72 + 20 * u * (1 - u) + 4.2f; uint8_t c = FS_COL[(i * 2 + 2) % 5]; const int lit = ln_burn[i] > 0.3f;
        if (lit) { wd_blob(x, y, 4.7f, 5.1f, 0, PAL_PAINT(PAINT_HONEY, 1), 0); wd_blob(x, y, 4.0f, 4.3f, 0, PAL_PAINT(PAINT_LEMON, 2), 0); }
        wd_blob_ol(x, y, 2.5f, 3.1f, 0, c, wd_dk(wd_dk(c)), WB_OUT | WB_SHADE); wd_rect(x - 1.0f, y - 3.9f, 2.0f, 0.9f, PAL_PAINT(PAINT_CHOCOLATE, 0), 0); if (lit) wd_blob(x + 0.3f * pull, y + 0.3f, 0.9f, 1.3f, 0, PAL_PAINT(PAINT_LEMON, 2), 0);
    }
}
/* the stage and everything behind it, in its own colours. ln_bones() puts the light on it */
static inline void ln_stage(float t, float cx, float cy, float z, float pull, float kick) {
    wd_cam(cx, cy, z); rig_lod = z >= 2 ? 1 : 0; float all = 0; for (int i = 0; i < 7; i++) all += ln_burn[i] / 7; ln_all = all;
    st_stand(t, ST_NIGHT, ST_NOLAMPS | (ln_open ? ST_OPEN : 0)); ln_lamps(t, pull, kick);
}

/* ------------------------------------------------ the light. ln_wide: how far the glow goes. In a big dark picture it goes further */
static float ln_gx, ln_gy, ln_gk, ln_gr, ln_wide = 1;
static float ln_lamp(float x, float y) { (void)x; (void)y; return ln_all; }
static float ln_glow(float x, float y) { const float dx = x - ln_gx, dy = (y - ln_gy) * 0.92f, d = sqrtf(dx * dx + dy * dy) / ln_gr; return ln_gk * (d >= 1.5f ? 0 : (1 - d / 1.5f) * (1 - d / 1.5f) * 1.45f); }
/* the glow in the air round the ribs: a lantern of bone */
static inline void ln_paper(const Bones *b, float k) {
    float cx, cy; fog_bone_point(b, 0, -30.8f * b->s * b->squash, &cx, &cy); const float X = wd_sx(cx), Y = wd_sy(cy), rx = 15.5f * b->s * wd_z * ln_wide * (1 + 0.30f * b->swell), ry = 15.0f * b->s * wd_z * ln_wide * (1 + 0.30f * b->swell);
    if (k > 0) for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) {
        const float dx = (i + 0.5f - X) / rx, dy = (j + 0.5f - Y) / ry, v = (1 - sqrtf(dx * dx + dy * dy)) * k; if (v <= 0) continue; if (v < 0.34f) { if (v * 46 > hl_dith(i, j) + 0.5f) tk_fb[j][i] = FG_RAMP[1]; continue; }
        const float q = 1.5f + (v - 0.34f) * 9.5f; int n = (int)q; if (n < 6 && (q - n) * 16 > hl_dith(i, j) + 0.5f) n++; tk_fb[j][i] = FG_RAMP[n > 6 ? 6 : n];
    }
}
static inline float ln_flick(float t) { return 0.93f + 0.05f * sinf(t * 5.1f) + 0.03f * sinf(t * 13.7f); }
/* every syllable pushes a little of the fog out between the ribs, to both sides: thin jets, gone before the next one. ln_says = when the syllables are */
static const float *ln_says; static int ln_says_n; static float ln_says_t;
static inline void ln_breath(const Bones *b) {
    int any = 0; fg_clear();
    for (int k = 0; k < ln_says_n; k++) for (int q = -1; q <= 1; q += 2) for (int g = 0; g < 5; g++) {
        const uint32_t h = tk_hash((uint32_t)(k * 61 + g * 7 + (q > 0) * 3)); const float u = (ln_says_t - ln_says[k] - (h % 5) * 0.012f) / (0.40f + (h >> 5) % 7 * 0.02f); if (u <= 0 || u >= 1) continue;
        float x, y; fog_bone_point(b, q * (6.6f - 0.35f * g) * b->s, (-36.2f + 3.1f * g) * b->s * b->squash, &x, &y); const float go = 1 - (1 - u) * (1 - u) * (1 - u), far = (5.0f + (h >> 9) % 6) * go;
        for (int i = 0; i < 7; i++) { const float w = far * (i + 1) / 7; fg_one(x + q * w * b->s, y + (0.20f * sinf(w * 1.1f - 9 * u + h % 6) * go - 0.10f * go * i) * b->s, (0.20f + 0.045f * i + 0.16f * go) * b->s, 2.2f, (1 - u) * (1.15f - 0.12f * i)); }
        any = 1;
    }
    if (!any) return;
    float cx, cy; fog_bone_point(b, 0, -31 * b->s * b->squash, &cx, &cy); fg_ty = wd_sy(cy); fg_th = 12 * wd_z; fg_t0 = 3.9f; fg_more = NULL; fg_cut(fg_bank_tone, 0.35f * wd_z, 2.2f, -0.2f, -0.95f, 0.9f, 1.0f);
}
/* the whole stage, and him on it, in whatever light there is. k = how bright his ribs are */
static inline void ln_bones(Bones *b, float k) {
    fog_bone_point(b, 0, -31 * b->s * b->squash, &ln_gx, &ln_gy); ln_gx = wd_sx(ln_gx); ln_gy = wd_sy(ln_gy); ln_gk = k; ln_gr = (28 + 12 * ln_wide * ln_wide) * wd_z;
    fg_light(HL_THINGS, ln_lamp, ln_glow, 0); ln_paper(b, k); if (ln_says) ln_breath(b); hl_begin(); bones_draw(b); fg_light(HL_FACES, ln_lamp, ln_glow, 1); if (k > 0) fog_rib_light(b, 0.30f + 0.42f * k + 0.25f * fmaxf(b->ring[2], b->ring[5]));
    hl_begin(); st_curb(ST_NIGHT); fg_light(HL_THINGS, ln_lamp, ln_glow, 1);
}

/* ------------------------------------------------ the RIFF, played by nobody: a rib at a time lights up. six = sixteenths since it began */
static const signed char LN_RIFF[16] = { 2, 2, 3, -1, 2, 2, 5, -1, 2, 2, 4, -1, 2, 2, 3, 1 };
static inline void ln_rings(Bones *b, float six, float loud) { if (six < 0) return; for (int k = 0; k < 6; k++) { const int i = (int)floorf(six) - k; if (i < 0) break; const int r = LN_RIFF[i & 15]; if (r < 0) continue; const float v = loud * expf(-(six - i) * 0.55f); if (v > b->ring[r]) b->ring[r] = v; } }

/* ------------------------------------------------ THE CAKE TABLE, at the foot of the bandstand, in front of the boards. Who stands behind it is seen from the waist up */
#define LN_TX 38.0f                      /* its middle */
#define LN_TY 13.0f                      /* the hem of its cloth */
#define LN_TOP (-0.6f)                   /* what stands on it stands here */
enum { TB_CAKE = 1, TB_PIE = 2, TB_CUT = 4, TB_CUP1 = 8, TB_CUP2 = 16, TB_CUP3 = 32, TB_ALL = TB_CAKE | TB_PIE | TB_CUP1 | TB_CUP2 | TB_CUP3 };
static inline void ln_cupcake(float x, float y, float s, int skulls) {
    const uint8_t ic = PAL_PAINT(PAINT_BUBBLEGUM, 2), id = PAL_PAINT(PAINT_ROSE, 0); wd_quad(x - 2.3f * s, y - 2.9f * s, x + 2.3f * s, y - 2.9f * s, x + 1.6f * s, y, x - 1.6f * s, y, PAL_PAINT(PAINT_SKY, 1), SP_INK); for (int k = -1; k <= 1; k++) wd_line(x + k * 1.2f * s, y - 2.6f * s, x + k * 0.85f * s, y - 0.3f * s, 0.01f, PAL_PAINT(PAINT_SKY, 2));
    wd_blob_ol(x, y - 3.5f * s, 2.9f * s, 1.5f * s, 0, ic, id, WB_OUT | WB_SHADE); wd_blob_ol(x + 0.1f * s, y - 4.9f * s, 2.1f * s, 1.3f * s, 0, ic, id, WB_OUT | WB_SHADE); wd_blob_ol(x - 0.1f * s, y - 6.1f * s, 1.2f * s, 1.0f * s, 0, ic, id, WB_OUT | WB_SHADE); if (!skulls) wd_blob_ol(x, y - 7.3f * s, 0.85f * s, 0.85f * s, 0, PAL_PAINT(PAINT_CHERRY, 1), PAL_PAINT(PAINT_CHERRY, 0), WB_OUT);
    static const float P[9][2] = { { -1.6f, -3.6f }, { 0.4f, -3.3f }, { 1.9f, -3.9f }, { -0.7f, -4.7f }, { 1.0f, -5.0f }, { -0.3f, -6.2f }, { 0.5f, -7.0f }, { -1.5f, -5.2f }, { 1.6f, -5.9f } }; for (int k = 0; k < skulls && k < 9; k++) { const float u = x + P[k][0] * s, v = y + P[k][1] * s; wd_blob(u, v, 0.55f * s, 0.50f * s, 0, PAL_WHITE, 0); wd_rect(u - 0.28f * s, v + 0.3f * s, 0.56f * s, 0.4f * s, PAL_WHITE, 0); if (wd_z * s > 4) for (int e = -1; e <= 1; e += 2) wd_blob(u + e * 0.21f * s, v, 0.13f * s, 0.15f * s, 0, SP_INK, 0); }
}
/* the Midsummer cake: two floors, pink icing, and one slice that somebody has had already */
static inline void ln_cake(float x, float y, float s, float wob) {
    const uint8_t sp = PAL_RAMP(RAMP_PEACH, 6), sd = PAL_RAMP(RAMP_PEACH, 4), jam = PAL_PAINT(PAINT_CHERRY, 1), ic = PAL_PAINT(PAINT_BUBBLEGUM, 2), id = PAL_PAINT(PAINT_ROSE, 0), pk = PAL_PAINT(PAINT_BUBBLEGUM, 1);
    wd_quad(x - 1.6f * s, y - 2.6f * s, x + 1.6f * s, y - 2.6f * s, x + 3.0f * s, y, x - 3.0f * s, y, PAL_WHITE, SP_INK); wd_blob_ol(x, y - 2.9f * s, 9.2f * s, 1.3f * s, 0, PAL_WHITE, SP_INK, WB_OUT | WB_SHADE);      /* its stand */
    for (int l = 0; l < 2; l++) {
        const float w = l ? 4.7f : 7.6f, b = l ? -10.1f : -3.2f, h = l ? 5.6f : 7.0f; wd_rect(x - w * s, y + (b - h) * s, 2 * w * s, h * s, pk, SP_INK); wd_rect(x + (w - 1.9f) * s, y + (b - h + 0.3f) * s, 1.7f * s, (h - 0.5f) * s, PAL_PAINT(PAINT_ROSE, 1), 0); wd_rect(x - (w - 0.7f) * s, y + (b - h + 1.9f) * s, 0.7f * s, (h - 3.2f) * s, ic, 0);
        wd_blob_ol(x, y + (b - h) * s, (w + 0.5f) * s, 1.35f * s, 0, ic, id, WB_OUT | WB_SHADE);
        if (!l) {                                                        /* the slice that is gone: two cut faces, and they meet at the back */
            const float x0 = x - 0.9f * s, xm = x + 2.9f * s, x1 = x + 6.3f * s, t0 = y + (b - h + 1.25f) * s, tm = y + (b - h - 0.9f) * s, t1 = y + (b - h + 0.95f) * s, d0 = y + (b - 0.05f) * s, dm = y + (b - 1.5f) * s;
            wd_quad(x0, t0, xm, tm, xm, dm, x0, d0, sp, SP_INK); wd_quad(xm, tm, x1, t1, x1, d0, xm, dm, sd, SP_INK); wd_quad(x0, d0, xm, dm, x1, d0, xm, d0 + 0.01f, PAL_WHITE, 0);
            for (int q = 0; q < 2; q++) { const float v = q ? 0.66f : 0.33f; wd_quad(x0 + 0.3f * s, lerp(t0, d0, v) - 0.45f * s, xm, lerp(tm, dm, v) - 0.45f * s, xm, lerp(tm, dm, v) + 0.45f * s, x0 + 0.3f * s, lerp(t0, d0, v) + 0.45f * s, jam, 0); wd_quad(xm, lerp(tm, dm, v) - 0.45f * s, x1 - 0.2f * s, lerp(t1, d0, v) - 0.45f * s, x1 - 0.2f * s, lerp(t1, d0, v) + 0.45f * s, xm, lerp(tm, dm, v) + 0.45f * s, PAL_PAINT(PAINT_CHERRY, 0), 0); }
            wd_line(x0, t0, xm, tm, 0.7f * s, ic); wd_line(xm, tm, x1, t1, 0.7f * s, pk); wd_line(xm, tm, xm + 0.01f, dm, 0.3f * s, SP_INK);
        }
        for (int k = 0; k < (l ? 4 : 6); k++) { const float u = -w + 1.1f + k * (l ? 2.35f : 2.55f); if (!l && u > -1.9f && u < 7) continue; wd_blob(x + u * s, y + (b - h + 1.3f + ((k * 5) % 3) * 0.5f) * s, 0.95f * s, 1.25f * s, 0, ic, 0); }      /* icing, on its way down */
        for (int k = 0; k < (l ? 3 : 5); k++) { const float u = l ? (k - 1) * 3.2f : (k - 2) * 3.3f; if (!l && k > 2) continue; wd_blob_ol(x + u * s, y + (b - h - 0.9f - 0.4f * (k & 1)) * s, 0.95f * s, 0.9f * s, 0, l ? PAL_PAINT(PAINT_LEMON, 2) : PAL_WHITE, id, WB_OUT); }
    }
    wd_blob_ol(x + 0.2f * wob * s, y - 17.9f * s, 1.55f * s, 1.5f * s, 0, jam, SP_INK, WB_OUT | WB_SHADE); wd_blob(x + (0.2f * wob - 0.45f) * s, y - 18.4f * s, 0.42f * s, 0.36f * s, 0, PAL_WHITE, 0); wd_line(x + 0.2f * wob * s, y - 19.3f * s, x + (1.1f + 0.5f * wob) * s, y - 21.2f * s, 0.35f * s, PAL_PAINT(PAINT_MINT, 0));      /* and a cherry on top */
}
/* the cloth falls in folds; shake = somebody under it is very calm */
static inline void ln_table(float t, int o, float shake) {
    const float x = LN_TX, y = LN_TY; const uint8_t w = PAL_WHITE, f = PAL_PAINT(PAINT_BONE, 2), g = PAL_PAINT(PAINT_BONE, 1), pk = PAL_PAINT(PAINT_ROSE, 2);
    wd_quad(x - 26, y - 11.2f, x + 26, y - 11.2f, x + 28, y, x - 28, y, f, SP_INK);
    for (int k = 0; k < 9; k++) { const float u = x - 25 + 6.25f * k + 0.35f * shake * sinf(t * 41 + k * 2.1f), v = (k - 4) * 0.45f; wd_quad(u - 0.5f, y - 11, u + 0.9f, y - 11, u + 2.2f + v, y - 0.5f, u - 1.4f + v, y - 0.5f, k & 1 ? w : g, 0); }
    for (int k = 0; k < 13; k++) { const float u = x - 26.3f + 4.38f * k, q = 0.4f * shake * sinf(t * 47 + k * 1.7f); wd_blob_ol(u, y - 0.4f + q, 2.45f, 1.7f, 0, k & 1 ? w : pk, PAL_PAINT(PAINT_ROSE, 0), WB_OUT); wd_rect(u - 2.2f, y - 2.6f + q, 4.4f, 1.6f, k & 1 ? w : pk, 0); }
    wd_quad(x - 24.5f, y - 15.6f, x + 24.5f, y - 15.6f, x + 26.6f, y - 11.4f, x - 26.6f, y - 11.4f, w, SP_INK); wd_line(x - 26.2f, y - 11.1f, x + 26.2f, y - 11.1f, 0.9f, pk);
    for (int k = 0; k < 11; k++) { const float u = x - 25 + 4.55f * k; wd_tri(u, y - 10.7f, u + 4.1f, y - 10.7f, u + 2.05f, y - 7.6f, FS_COL[(k * 2) % 5]); }
    if (o & TB_CAKE) ln_cake(x + 1, LN_TOP - 0.6f, 1, 0);
    if (o & TB_PIE) { bk_pie(x - 15.5f, LN_TOP + 0.9f, 1.05f, 0, -1); if (o & TB_CUT) { wd_tri(x - 15.0f, LN_TOP - 4.6f, x - 8.6f, LN_TOP - 5.0f, x - 9.8f, LN_TOP - 1.6f, PAL_PAINT(PAINT_CHERRY, 0)); wd_line(x - 15.0f, LN_TOP - 4.5f, x - 9.6f, LN_TOP - 1.8f, 0.4f, PAL_PAINT(PAINT_CARAMEL, 2)); } }
    for (int k = 0; k < 3; k++) if (o & (TB_CUP1 << k)) ln_cupcake(x + 12.0f + k * 5.2f, LN_TOP + 0.9f - 0.9f * (k & 1), 0.82f, 0);
}

/* ------------------------------------------------ POSSESSED: he does not bob, and he does not play. The mallets hang in the air where they were */
static inline void ln_held(Bones *b, float t, float look, float amt) {
    const float f = floorf(t * 30 + 0.01f); bones_default(b, LN_X, ST_FLOOR, 1, f); b->open = 1; b->hitL = 0.08f; b->hitR = 0.13f; b->look = look; b->eyes_out = 1; b->rib_gap = 0.10f + 0.016f * amt * sinf(f * 1.9f); b->rib_dx = 0.11f * amt * sinf(f * 2.2f); b->skull_dy = 0.10f * amt * sinf(f * 2.9f);
}
/* what lives in the sockets now: coals, as in the fog, with a hot place in them that looks. open 0..1, one for each eye */
static inline void ln_coals(const Bones *b, float ol, float or_, float gx, float gy) {
    const float hy = -41 * b->s * b->squash, p = hy + 5.5f * b->s, c = cosf(b->skull_tilt), s = sinf(b->skull_tilt);
    for (int i = 0; i < 2; i++) {
        const float o = i ? or_ : ol, lx = ((i ? 2.4f : -2.4f) + 0.4f + b->look * 1.3f) * b->s, ax = lx * c - (hy - p) * s + b->skull_dx * b->s, ay = p + lx * s + (hy - p) * c + b->skull_dy * b->s; float x, y; fog_bone_point(b, ax, ay, &x, &y); if (o < 0.04f) continue;
        nf_halo(x, y, 1.3f * b->s, 3.1f * b->s * fminf(1.3f, o), PAL_PAINT(PAINT_BLOOD, 1), 0.46f); wd_blob(x, y, 1.75f * b->s, 1.95f * b->s, 0, PAL_PAINT(PAINT_JET, 0), 0);
        const float r = 1.18f * b->s * o; wd_blob(x + 0.10f * gx * r, y + 0.10f * gy * r, r, r * 1.08f, 0, PAL_PAINT(PAINT_BLOOD, 1), 0); wd_blob(x + 0.18f * gx * r, y + 0.18f * gy * r, r * 0.82f, r * 0.88f, 0, PAL_PAINT(PAINT_CHERRY, 1), 0); wd_blob(x + 0.36f * gx * r, y + 0.32f * gy * r, r * 0.52f, r * 0.55f, 0, PAL_PAINT(PAINT_CHERRY, 2), 0); wd_blob(x + 0.48f * gx * r, y + 0.42f * gy * r, r * 0.26f, r * 0.27f, 0, PAL_PAINT(PAINT_PEACH, 2), 0);
    }
}
/* the fog has not gone: it turns round and round in there. Between ln_bones()'s light and his bones there is no room for a call, so this
 * draws over the gaps between the ribs only. k = how much of it shows */
static inline void ln_smoke(const Bones *b, float t, float k) {
    static uint8_t S[TH][TW]; memcpy(S, tk_fb, sizeof S); float cx, cy; fog_bone_point(b, 0, -30.6f * b->s * b->squash, &cx, &cy); fg_clear();
    for (int n = 0; n < 15; n++) { const float a = n * 0.4189f + 2.1f * t, r = (2.1f + 2.3f * fg_h(n, 4)) * b->s; fg_one(cx + r * cosf(a) * 1.15f, cy + 1.45f * r * sinf(a + 0.4f * sinf(t + n)), (1.15f + 0.8f * fg_h(n, 7)) * b->s, 1.2f, 0.75f * k); }
    fg_ty = wd_sy(cy); fg_th = 9 * wd_z; fg_t0 = 1.6f; fg_more = NULL; fg_cut(fg_bank_tone, 1.5f * wd_z, 1.2f, -0.4f, -0.8f, 1.5f, 0.6f);
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) if (tk_fb[j][i] != S[j][i]) { const float u = (wd_cx + (i + 0.5f - TW * 0.5f) / wd_z - cx) / (5.9f * b->s), v = (wd_cy + (j + 0.5f - TH * 0.5f) / wd_z - cy) / (9.2f * b->s); const uint8_t c = S[j][i]; if (u * u + v * v > 1 || !(c == FG_RAMP[4] || c == FG_RAMP[5] || c == FG_RAMP[6] || c == FG_RAMP[3])) tk_fb[j][i] = c; }
}

/* ------------------------------------------------ THE GAZE: where he looks, it is a little red. Two coals, so two pools of it, side by side. Over the finished picture */
static uint8_t ln_rl[3][256];
static inline void ln_gaze(float x, float y, float r, float k) {
    static int done; if (!done) { done = 1; for (int l = 0; l < 3; l++) for (int i = 0; i < 256; i++) { const float u = (l + 1) / 3.0f; ln_rl[l][i] = i ? hl_near(fminf(255, TK_PAL[i][0] * (1 + 0.32f * u) + 14 * u), TK_PAL[i][1] * (1 - 0.56f * u), TK_PAL[i][2] * (1 - 0.60f * u), 1.25f) : 0; } }
    if (k <= 0) return; const float X[2] = { wd_sx(x - 0.50f * r), wd_sx(x + 0.50f * r) }, Y = wd_sy(y), R = r * wd_z;
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) {
        float v = 0; for (int q = 0; q < 2; q++) { const float dx = (i + 0.5f - X[q]) / R, dy = (j + 0.5f - Y) / (1.28f * R), d = dx * dx + dy * dy; if (d < 1) v += (1 - d) * (1 - d) * 1.35f; }
        v *= k * 3; if (v > 3) v = 3; int b = (int)v; if ((v - b) * 16 > hl_dith(i, j) + 0.5f) b++; if (b) tk_fb[j][i] = ln_rl[(b > 3 ? 3 : b) - 1][tk_fb[j][i]];
    }
}
/* ------------------------------------------------ what stands at the table has his light from the left. ln_tk = how strong it is */
static float ln_tk = 0.9f;
static float ln_left(float x, float y) { const float wx = wd_cx + (x - 120) / wd_z, wy = wd_cy + (y - 80) / wd_z, d = wx - LN_X; return ln_tk * (1.24f - d / 155 - (wy > 2 ? 0.014f * (wy - 2) : 0)); }
static float ln_left_dim(float x, float y) { return 0.40f * ln_left(x, y); }
static inline void ln_foot(float cx, float cy, float z) { for (int i = 0; i < 7; i++) ln_burn[i] = 0; ln_stage(2, cx, cy, z, 0, 0); ln_gk = 0; ln_gr = 1; fg_light(HL_THINGS, ln_lamp, ln_left_dim, 0); hl_begin(); st_curb(ST_NIGHT); fg_light(HL_THINGS, NULL, ln_left_dim, 1); }
/* and what was drawn since hl_begin() gets it here. An edge of light on the side where he stands */
static inline void ln_lit(int set, float edge) { fg_light(set, NULL, ln_left, 1); hl_edge(wd_sx(LN_X), wd_sy(-31), 1, edge * ln_tk, PAL_RAMP(RAMP_VAPE, 6)); }

/* ------------------------------------------------ THE VOICE. It comes out of the ribs, and it is two: the second one is eight frames late.
 * A line is words; word k begins at at[k]. They just appear: no typing, no bounce, nothing wobbles. (The whisper of SC27 could not keep still.) */
#define LN_LATE 0.2666667f
static inline float ln_pulse(float t, const float *at, int n, float len) { float v = 0; for (int k = 0; k < n; k++) { const float u = (t - at[k]) / len; if (u < 0 || u >= 1) continue; const float w = u < 0.12f ? u / 0.12f : 1 - (u - 0.12f) / 0.88f; if (w > v) v = w; } return v; }
static inline void ln_line(const char *s, float t, const float *at, float end) {
    if (t < at[0] || t >= end) return;
    char w[64]; const int x0 = (TW - tk_text_w(s, 1)) / 2; tk_rect(0, TH - 14, TW, 14, PAL_PAINT(PAINT_NAVY, 0));
    for (int lay = 1; lay >= 0; lay--) { int x = x0, k = 0; const char *p = s; while (*p) { int n = 0; while (p[n] && p[n] != ' ') n++; memcpy(w, p, n); w[n] = 0; const float a = t - at[k] - (lay ? LN_LATE : 0); if (a >= 0) tk_text(x + lay, TH - 11 + lay, w, lay ? PAL_PAINT(PAINT_GRAPE, 1) : a < 0.10f ? PAL_WHITE : PAL_PAINT(PAINT_LAVENDER, 2), 1); p += n; x += tk_text_w(w, 1); if (*p == ' ') { p++; x += tk_text_w("a a", 1) - 2 * tk_text_w("a", 1); } k++; } }
}
/* a verdict: big letters over the picture. age = seconds since it was there */
static inline void ln_verdict(const char *s, float age, int y) {
    if (age < 0) return;
    const int x = (TW - tk_text_w(s, 2)) / 2; for (int lay = age >= LN_LATE ? 1 : 0; lay >= 0; lay--) { const int q = 3 * lay; for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) if (i * i + j * j < 7 && !lay) tk_text(x + i, y + j, s, PAL_PAINT(PAINT_JET, 0), 2); tk_text(x + q, y + q, s, lay ? PAL_PAINT(PAINT_GRAPE, 1) : age < 0.10f ? PAL_WHITE : PAL_PAINT(PAINT_LAVENDER, 2), 2); }
}

/* ------------------------------------------------ the sound of it. A scene has one file of notes: these write into it */
static double ln_cut = 1e9;                                               /* nothing rings on over this moment */
static inline void ln_nt(double t, double len, int m, int wave, float v) { if (t + len > ln_cut) len = ln_cut - t; if (len > 0.004 && v > 0.0005f) tk_note(t, len, m, wave, v); }
static inline void ln_sl(double t, double len, int a, int b, int wave, float v) { if (t + len > ln_cut) { b = a + (int)((b - a) * (ln_cut - t) / len); len = ln_cut - t; } if (len > 0.004 && v > 0.0005f) tk_slide(t, len, a, b, wave, v); }
static inline void ln_rib(double t, int m, float len, float v) { static const float L[4] = { 0.22f, 0.46f, 0.72f, 1 }, V[4] = { 0.40f, 0.28f, 0.20f, 0.14f }; for (int k = 0; k < 4; k++) ln_nt(t, len * L[k], m, TKV_SINE, 0.34f * v * V[k]); ln_nt(t, 0.10, m + 12, TKV_TRI, 0.085f * v); ln_nt(t, 0.05, m + 24, TKV_SINE, 0.04f * v); ln_nt(t, 0.010, 106, TKV_NOISE, 0.07f * v); }
static inline void ln_low(double t, double len, int m, float v) { ln_nt(t, len, m, TKV_SAW, 0.040f * v); ln_nt(t, len, m, TKV_TRI, 0.20f * v); ln_nt(t + 0.03, len - 0.03, m + 12, TKV_CHORAL_OO, 0.085f * v); }
static inline void ln_air(double t0, double t1, float a, float b, int hi) { for (int k = 0; t0 + k * 0.05 < t1; k++) { const uint32_t h = tk_hash(k * 53u + (uint32_t)(t0 * 70)); const float u = (float)(k * 0.05 / (t1 - t0)); ln_nt(t0 + k * 0.05, 0.075, hi + h % 6, TKV_NOISE, (a + (b - a) * u) * (0.75f + (h >> 7) % 50 * 0.01f)); } }
static inline void ln_tik(double t, float v) { ln_nt(t, 0.030, 100, TKV_SINE, 0.20f * v); ln_nt(t, 0.012, 112, TKV_NOISE, 0.14f * v); ln_nt(t + 0.012, 0.022, 88, TKV_TRI, 0.10f * v); }
/* the two voices. v: 'i' ee, 'a' ah, 'o' oo; c: how hard it begins, 0..3. Dead flat: every syllable is the same F, and the RIFF is in E */
static inline void ln_say(double t, double len, char v, int c, float vol) {
    const int ch = v == 'i' ? TKV_CHORAL_EE : v == 'o' ? TKV_CHORAL_OO : TKV_CHORAL_AH; static const int ON[4] = { 88, 96, 80, 104 };
    ln_nt(t, 0.026, ON[c & 3], TKV_NOISE, 0.13f * vol); ln_sl(t + 0.02, 0.05, ON[c & 3] - 2, 74, TKV_NOISE, 0.05f * vol);
    ln_nt(t + 0.01, len, 29, TKV_SAW, 0.085f * vol); ln_nt(t + 0.01, len, 41, TKV_TRI, 0.20f * vol); ln_nt(t + 0.01, len, 41, ch, 0.17f * vol); ln_nt(t + 0.02, len - 0.02, 53, ch, 0.13f * vol); ln_nt(t + 0.01, len * 0.9, 60, ch, 0.035f * vol);
    for (int k = 0; k < 3; k++) ln_nt(t + k * 0.05, 0.03, 41 + 12 * (k + 1), TKV_SINE, 0.030f * vol);      /* the ribs buzz with it */
    const double u = t + LN_LATE; ln_nt(u, 0.018, ON[c & 3] + 8, TKV_NOISE, 0.055f * vol); ln_nt(u + 0.01, len * 0.72, 65, TKV_SQ12, 0.050f * vol); ln_nt(u + 0.01, len * 0.72, 77, ch, 0.045f * vol); ln_nt(u + 0.01, len * 0.6, 53, TKV_SQ25, 0.030f * vol);
}
/* the RIFF by itself, from sixteenth a to b. t0 = when it began; loud(t) = how loud, wherever we are */
static inline void ln_riff(double t0, int a, int b, float (*loud)(double t)) {
    static const int N[6] = { 0, 42, 40, 43, 45, 46 };
    for (int i = a; i < b; i++) { const double t = t0 + i * LN_BT / 4; const int r = LN_RIFF[i & 15]; if (r < 0) continue; const float v = loud(t); if (v <= 0) continue; ln_nt(t, 0.095, N[r], TKV_TRI, 0.19f * v); ln_nt(t, 0.085, N[r] - 12, TKV_SAW, 0.050f * v); ln_nt(t, 0.16, N[r] + 24, TKV_SINE, 0.085f * v); ln_nt(t, 0.07, N[r] + 36, TKV_SINE, 0.030f * v); ln_nt(t, 0.008, 100, TKV_NOISE, 0.030f * v); }
}
/* somebody speaks: a syllable. a, b = where its tune begins and ends; v = 'a' 'i' 'o'. Scratch: the real voices are not recorded yet */
static inline void ln_syl(double t, double len, int a, int b, char v, float vol) {
    const int ch = v == 'i' ? TKV_CHORAL_EE : v == 'o' ? TKV_CHORAL_OO : TKV_CHORAL_AH; ln_sl(t, len, a, b, TKV_TRI, 0.20f * vol); ln_sl(t, len, a, b, ch, 0.13f * vol); ln_sl(t, len * 0.8, a + 12, b + 12, TKV_SQ12, 0.035f * vol); ln_nt(t, 0.018, 100, TKV_NOISE, 0.045f * vol);
}
#endif

/* sc27.c - SC27 (1-14) BANDSTAND / THE BOARDS - NIGHT, 30 s. The end of Act One.
 * Bonejangles plays again, alone and bright, as if that would help. Nobody looks south, so the picture does. Fog comes through the boarded-up
 * half of the stage; the lanterns go out from that side, and each takes its own pool of light with it. Eyes. "come and PLAY with us."
 * It goes to the children's tent, and stops at the ropes. Father Fuzz has seen that before. Then it turns to the music, and the music takes it in.
 * One light is left in the whole park: his ribs, like a paper lantern. Everything in the picture still bobs. Only the skull turns.
 * No child is in a picture with the fog, no gag, and no red eyes on him yet (that is SC30). The click of "...Clack." is the first frame of SC28.
 * South is screen right when we look at the stage, and screen left when we look from it. */
#include "fair_acting.h"
#include "giggle_night.h"
#include "gate_set.h"
#include "fog_set.h"
#include "fog_acting.h"
#include <stdlib.h>
#define SHOTS(X) X(a_plays, 3.2) X(b_lamps, 4.0) X(c_eyes, 6.0) X(d_tent, 2.2) X(e_fuzz, 1.7) X(f_then, 0.1333) X(g_paws, 1.3667) X(h_turns, 2.3) X(i_inhale, 3.4) X(j_egg, 1.6) X(k_one, 1.4) X(l_clack, 2.7)
#include "scene_tl.h"

/* the marks, in seconds of the scene */
#define BT 0.4285714f                    /* a beat at 140: the HOOK, and then the RIFF */
static const float T_ONE = 0.2f, T_GLOW = 0.55f;
static const float T_P[7] = { 4.2f, 4.9f, 5.3333f, 5.6f, 5.7667f, 5.8667f, 5.9333f };      /* pff. 21 frames, 13, 8, 5, 3, 2 */
static const float T_SOUTH = 6.45f;      /* and now everybody does */
static const float T_E[4] = { 7.7f, 7.9667f, 8.1333f, 8.2333f }, T_STILL = 8.3667f, T_VOICE = 9.7f, T_US = 12.4667f, T_LOOK = 12.80f;
static const float T_HEARS = 15.66f, T_THEN = 17.1f, T_AGAIN = 17.2333f, T_ROPE = 18.6f, T_AWAY = 19.62f;
static const float T_BEND = 21.629f, T_STR = 22.6f, T_FW = 23.1f;
static const float T_L8 = 24.95f, T_L9 = 25.42f, T_TURN = 28.25f, T_JAW = 29.50f;
#define BX (-40.0f)                      /* he stands here, and in SC30 */
#define RX_S (-7.0f)                     /* Sunny, as in SC26 */
#define RY 21.0f
#define P2(p, n) PAL_PAINT(p, n)

static float G0;                         /* when this shot began: a pose holds still before its own cut, so nothing swings across one */
#define CUT G0 = ta - f / 30.0f; pa_reset();
static float tm(float f) { return fmaxf(f / 30, G0); }
static float bump(float t, float a, float len) { return k_pulse(t, a, len); }
static float beat_at(float t) { return (t - T_ONE) / BT; }

/* ================================================================ BONEJANGLES, and the heads in front of him */
static const char HOOK[] = "22326.3.44321.2.";
static void bones_play_on(float f, Bones *b, void *ctx) {
    (void)ctx; float t = f / 30, s = beat_at(t); bones_default(b, BX, ST_FLOOR, 1, f); b->open = 1; bones_act_ribs(b, s, BT * 30, HOOK); bones_act_bob(b, s, 1.1f);
    b->jaw = 0.10f + 0.24f * k_beat(s); b->look = 0.30f * sinf(SP_PI * s / 4); b->skull_tilt = 0.07f * sinf(SP_PI * s / 2); b->lean = 0.03f * sinf(SP_PI * s / 2);
}
static const float HEADS[7] = { -92, -71, -52, -31, -9, 13, 36 };
static void heads(float t, float y, float s, float dim) {
    for (int i = 0; i < 7; i++) { int id = i + 3; float w = (i * 5) % 3 == 0 ? 1 : 0.25f, sway = sinf(SP_PI * beat_at(t) + (i & 2 ? SP_PI : 0)), look = lerp(-1, 1, seg(BX - HEADS[i], -50, 50)); (void)dim; st_head(t, HEADS[i] + 1.3f * s * w * sway, y + ((id * 5) % 4) * 1.1f * s - 0.5f * w * fabsf(sway), s * (0.94f + 0.04f * (i % 3)), id, 0, look, ST_NIGHT); }
}

/* ================================================================ one: nobody looks at the boarded-up half */
/* something is behind it. It shines through every gap, and something else goes past in front of that */
static void gaps(float t) {
    const float on = seg(t, T_GLOW, T_GLOW + 0.75f); if (on <= 0) return;
    for (int g = 0; g < 8; g++) {
        const float y = wd_sy(-65.9f + g * 8.0f - (g == 7 ? 0.4f : 0)); const int a = (int)wd_sx(4), b = (int)wd_sx(70);
        for (int i = a < 0 ? 0 : a; i < b && i < TW; i++) {
            const float x = wd_cx + (i + 0.5f - TW * 0.5f) / wd_z, n = 0.5f + 0.25f * sinf(x * 0.23f + t * 3.1f + g * 1.7f) + 0.25f * sinf(x * 0.11f - t * 2.3f + g * 2.9f), c = 78 - 34 * (t - T_GLOW) + 5 * sinf(g * 1.9f), m = 1 - 0.9f * expf(-(x - c) * (x - c) / 46.0f), v = on * m * (0.45f + 0.65f * n) * (0.62f + 0.38f * seg(g, 0, 5));
            for (int q = -2; q <= 2; q++) { const int j = (int)floorf(y + q * 0.9f); const float w = v * (q ? (abs(q) == 1 ? 0.52f : 0.22f) : 1.25f); if (j < 0 || j >= TH) continue; const int k = (int)(w * 6.4f + hl_dith(i, j) / 18.0f); if (k > 1) tk_fb[j][i] = FG_RAMP[k > 6 ? 6 : k]; }
        }
    }
}
/* out of every gap, and down the boards like the breath of an ice box. The upper ones only breathe; the lower ones pour */
static void veil(float t) {
    if (t < T_GLOW + 0.3f) return;
    for (int i = (int)wd_sx(4); i < TW && i < (int)wd_sx(70); i++) { if (i < 0) continue; const float x = wd_cx + (i + 0.5f - TW * 0.5f) / wd_z;
        for (int j = 0; j < TH; j++) { const float y = wd_cy + (j + 0.5f - TH * 0.5f) / wd_z; float d = 0; if (y > -8.5f || y < -66) continue;
            for (int g = 0; g < 7; g++) {
                const float s = y + 65.9f - g * 8; if (s < -0.5f) break; const float w = 0.5f + 0.3f * sinf(x * 0.17f + g * 2.3f) + 0.2f * sinf(x * 0.39f - g * 1.3f), len = 27 * (t - T_GLOW - 0.28f - 0.10f * (6 - g) - 0.45f * w); if (len <= 0) continue;
                const float L = g < 3 ? 7 + 9 * w : 16 + 9.0f * (g - 2) + 12 * w, end = fminf(len, L), fade = 1 - s / (end + 0.01f); if (fade <= 0) continue;
                const float st = 0.55f + 0.17f * sinf(x * 1.25f + 2.1f * sinf(x * 0.27f + g)) + 0.24f * sinf((s - 27 * t) * 0.22f + x * 0.55f + g * 2.7f); d += fminf(1, fade * 2.2f) * st * (0.42f + 0.50f * w) * fminf(1, (s + 0.5f) * 0.9f);
            }
            d *= 1 + 0.5f * seg(y, -34, -10); if (d * 15 <= hl_dith(i, j) + 0.5f) continue; const float k = 1.9f + 2.3f * d; tk_fb[j][i] = FG_RAMP[k > 5 ? 5 : (int)k]; } }
}
/* what comes down lies on the floor, rolls over the edge of the platform, and lies down again */
static void spill(float t) {
    fg_clear();
    for (int k = 0; k < 10; k++) for (int n = 0; n < 24; n++) {
        const float s = 21 * (t - 1.18f - 0.45f * fg_h(k, 9)) - n * 2.9f; if (s < 0) break; const float j = fg_h(n, k) - 0.5f; float x = 9 + 6.4f * k + 4.5f * j, y = -10.6f, r = 0.8f + 2.9f * seg(s, 0, 8);
        if (s > 5) { const float q = s - 5; y = fminf(-10.6f + 0.85f * q, 2.6f + 0.05f * q); r += 1.1f * seg(q, 0, 18); x -= 0.30f * fminf(q, 15) + 1.0f * fmaxf(0, q - 15); }
        fg_puff(x + 0.8f * sinf(t * 2.1f + n + k), y + 0.5f * sinf(t * 2.7f + n * 2 + k), r * (0.78f + 0.5f * fg_h(n * 3, k)), 1.35f, 1);
    }
    fg_ty = wd_sy(5); fg_th = 20 * wd_z; fg_t0 = 2.7f; fg_more = NULL; fg_cut(fg_bank_tone, 3.6f * wd_z, 1.35f, -0.35f, -0.85f, 1.35f, 0.9f);
}
static void stage_bright(float t, float cx, float cy, float z) {
    gn_stage(t, cx, cy, z); gaps(t); bones_play(bones_play_on, NULL, t * 30, NULL); st_curb(ST_NIGHT);
}
SHOT(a_plays, {
    CUT float u = k_ease(ta, 0.62f, 2.25f); stage_bright(ta, lerp(-38, 13, u), lerp(-37, -34, u), lerp(2.15f, 1.9f, u)); veil(ta); spill(ta);
    Fog b = { lerp(74, 1, seg(ta, 1.35f, 3.9f)), -1, 3, 9, 4.5f, 3.6f, 2.2f, 0, 0, 1.2f, 0.9f, 0 }; if (ta > 1.5f) { fg_t0 = 3.0f; fg_sheet(&b, ta, 1, 12, 20, 0.8f, NULL); fg_rows(&b, ta, 0, 2, 2, 2, 3.4f, 0.2f, NULL, -0.35f, -0.85f); }
    heads(ta, 21, 1.2f, 0); rig_lod = -1;
})

/* ================================================================ two: the faces, and the lights over them */
static const float LX[8] = { -66, -47, -30, -14, 0, 12.5f, 24, 34.5f }, LR[8] = { 3.4f, 3.1f, 2.85f, 2.6f, 2.35f, 2.15f, 2.0f, 1.85f };      /* as in gn_string */
static float NOW;
static float off_at(int i) { return i < 7 ? T_P[i] : i == 7 ? T_L8 : T_L9; }
static float burns(int i, float t) { float a = (t - off_at(i)) * 30; return a < -4 ? 1 : a < 0 ? 0.80f + 0.14f * ((int)(a + 8) & 1) : a < 1 ? 0.55f : a < 2 ? 0.25f : 0; }
static float gut(float x) { int i = 0; for (int k = 1; k < 9; k++) if (fabsf((k < 8 ? LX[k] : GN_ONE) - x) < fabsf((i < 8 ? LX[i] : GN_ONE) - x)) i = k; return burns(i, NOW) * (0.88f + 0.09f * sinf(NOW * 12 + x)); }
/* the string of giggle_night.h, but every lantern has its own hour. A dead one is paper, and a thread of smoke */
static void string_dies(float t) {
    NOW = t; nf_gut = gut; nf_lean = -1;
    for (int i = 0; i < 28; i++) { float a = -92 + 160 * i / 28.0f, b = -92 + 160 * (i + 1) / 28.0f; wd_line(a, gn_wire(a), b, gn_wire(b), lerp(0.62f, 0.34f, i / 27.0f), P2(PAINT_CARAMEL, 0)); }
    wd_line(68, gn_wire(68), 68.4f, -4, 1.3f, P2(PAINT_GRAPE, 1)); wd_blob(68, gn_wire(68) - 0.6f, 1.2f, 1.2f, 0, P2(PAINT_HONEY, 1), 0);
    for (int i = 0; i < 8; i++) {
        const float s = (t - off_at(i)) * 30, a = 0.05f * sinf(t * 1.7f + i * 1.3f) - 0.16f * k_spring(t * 30, off_at(i) * 30, 1, 0.55f, 0.10f), x = LX[i] - sinf(a) * 2.4f * LR[i], y = gn_wire(LX[i]) + 2.5f * LR[i];
        nf_lamp(x, y, LR[i], FS_COL[(i * 2 + 2) % 5], s < 2, a);
        if (s >= 0 && s < 26) for (int k = 0; k < 4; k++) { float q = s - k * 2.2f; if (q < 0) continue; nf_halo(x - 0.9f - 0.10f * q + 0.9f * sinf(q * 0.35f + k), y - LR[i] - 0.34f * q, (0.7f + 0.05f * q) * LR[i] * 0.34f, (1.5f + 0.11f * q) * LR[i] * 0.34f, k & 1 ? PAL_GRAY : PAL_GRAY_L, 0.95f - q / 28); }
    }
    nf_lost(t, GN_ONE, gn_wire(GN_ONE), 0.56f, 0, 0, 1, burns(8, t) > 0);
}
/* each lantern has its own piece of the fair. Where one ends, the edge is round, like the edge of a pool */
static float lamps(float x, float y) {
    float v = 0, c = y < 40 ? 0.9f : (y - 108) / 76, before = 0;
    for (int i = 0; i < 9; i++) {
        float end = 1; if (i < 8) { float e = (wd_sx(LX[i]) + wd_sx(i < 7 ? LX[i + 1] : GN_ONE)) * 0.5f + 11 * c * c - 5; end = seg(x, e - 7, e + 7); }
        v += burns(i, NOW) * (before < 0 ? 0 : (i ? before : 1) - end * (i < 8)); before = end;
    }
    return v;
}
static float fog_s;                      /* where its front is on the screen */
static float lilac(float x, float y) { return 0.42f * seg(fog_s + 34 - x, 0, 70) * seg(y, 84, 150); }

static const uint8_t BACK[3] = { 1, 2, 3 }, FRONT[5] = { 6, 7, 8, 9, 10 };
static float dark_at(float x) { for (int i = 0; i < 8; i++) if (x < (LX[i] + (i < 7 ? LX[i + 1] : GN_ONE)) * 0.5f) return i < 7 ? T_P[i] : 99; return 99; }
/* a few dance. They go on for a moment after it has become dark over them; then they look up, and then all of them look the same way */
static void face_pose(float f, Pose *p, void *ctx) {
    int i = *(int *)ctx; float t = tm(f), x = GN_X[i], at = fminf(dark_at(x), 5.95f) + 0.34f - 0.06f * (i % 3), up = seg(t, at, at + 0.16f), s = T_SOUTH + 0.05f * ((i * 3) % 5), so = seg(t, s, s + 0.20f), eye = seg(t, s - 0.09f, s + 0.02f), go = 1 - seg(t, at - 0.06f, at + 0.10f); gn_rest(p, i, f); float bl = p->blink;
    float b = beat_at(fminf(t, at)) + (i & 1), sway = sinf(SP_PI * b), much = i % 2 ? 0.35f : 1; act_bob(p, b, 0.75f * go * much); p->lean = 0.09f * sway * go * much; p->armL += 1.2f * go * much * fmaxf(0, sway); p->armR += 1.2f * go * much * fmaxf(0, -sway); if (go > 0.5f && much > 0.5f) p->eyes = EY_HAPPY;
    float yu = x < -20 ? -0.15f : x < 30 ? -0.30f : -0.45f; p->turn = lerp(0.10f * yu * up, -0.42f, so); act_focus(p, lerp(lerp(0, yu, up), -0.80f, so), lerp(lerp(0, yu, up), -1, eye), lerp(lerp(0.05f, -0.95f, up), 0.10f, eye), 1); p->blink = go > 0.5f ? 0 : bl + bump(t, at + 0.02f, 0.10f) + bump(t, s, 0.11f);
    p->head_pitch = -0.62f * up * (1 - so); p->head_dy += -0.5f * up * (1 - so) + 0.5f * bump(t, at, 0.12f); p->browL = p->browR = 0.5f * up; p->sq *= 1 - 0.04f * bump(t, s, 0.18f); if (up > 0.5f) { p->mshape = i % 3 == 1 ? MO_O : MO_FLAT; p->mouth = i % 3 == 1 ? 0.28f : 0; p->smile = 0; }
}
static void them(const uint8_t *L, int n, float t) { for (int k = 0; k < n; k++) gn_faces(face_pose, t, L[k], L[k] + 1); }
/* Sunny hears the first one, and follows them along the wire: too late for each of them */
static void sunny_lamps(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm(f), h = seg(t, 4.30f, 4.48f), e = seg(t, 4.24f, 4.34f), along = seg(t, 5.10f, 6.05f), so = seg(t, T_SOUTH - 0.10f, T_SOUTH + 0.10f), es = seg(t, T_SOUTH - 0.18f, T_SOUTH - 0.08f); pose_rest(p, RX_S, RY - 1); p->plant = 1; p->eyes = EY_DOT; p->pupil = 0.2f; p->mshape = MO_FLAT; p->armL = 0.3f; p->armR = 0.35f;
    float yaw = lerp(lerp(lerp(0.10f, -0.55f, h), 0.42f, along), -0.72f, so), gx = lerp(lerp(lerp(0.1f, -0.9f, e), 0.80f, along), -1, es), gy = lerp(lerp(lerp(0.0f, -0.80f, e), -0.95f, along), 0.18f, es); p->turn = lerp(lerp(lerp(0.05f, -0.24f, h), 0.16f, along), -0.36f, so);
    act_focus(p, yaw, gx, gy, 1); p->head_pitch = -0.55f * h * (1 - so); p->head_dy = -0.4f * h * (1 - so); p->ears = 1.03f + 0.16f * h + 0.07f * bump(t, T_P[1], 0.2f) + 0.10f * so; p->browL = p->browR = 0.30f + 0.25f * h; act_idle(p, f, 81, 0.10f); p->blink = bump(t, 4.32f, 0.11f) + bump(t, T_SOUTH - 0.14f, 0.11f); p->sq = 1 - 0.03f * bump(t, 4.24f, 0.16f); p->lean = 0.05f * so;
}
static void mascotty(void) { Skin k = sk_mascotty(); Pose p; pose_rest(&p, -64, 27); rig_draw(&k, &p, NULL, 0); }
/* the fair, from the stage; everybody in it has the light of the place where they stand */
static void sky_of(float t) { gn_wall = -97; gn_wall_dx = 0; gn_fair(t); }
static void lit_people(void) { fg_light(HL_FACES, lamps, lilac, 1); }
static float own_lamp(float x, float y) { (void)y; int i = 0; for (int k = 1; k < 9; k++) if (fabsf(wd_sx(k < 8 ? LX[k] : GN_ONE) - x) < fabsf(wd_sx(i < 8 ? LX[i] : GN_ONE) - x)) i = k; return burns(i, NOW); }
/* the string: a lantern that burns is bright, whatever its neighbour does */
static void hang_string(float t) { NOW = t; hl_begin(); string_dies(t); nf_lean = 0; nf_gut = 0; fg_light(HL_THINGS, own_lamp, NULL, 1); }
static void floor_shadow(float x, float y, float w) { wd_blob(x, y, w, w * 0.17f, 0, PAL_RAMP(RAMP_PEACH, 2), 0); }
static void wide_fog(const Fog *b, float t, int front) { if (!front) { fg_t0 = 2.9f; fg_sheet(b, t, -6.5f, 36, 26, 0.85f, NULL); fg_rows(b, t, 0, 4, 8, 2, 3.3f, 0.10f, NULL, 0.55f, -0.75f); } else fg_rows(b, t, 4, 8, 8, 2, 3.5f, 0.1f, NULL, 0.55f, -0.75f); }
SHOT(b_lamps, {
    CUT wd_cam(0, -21, 1.6f); rig_lod = 1; NOW = ta; sky_of(ta); Fog b = { lerp(-84, -24, seg(ta, 2.7f, 8.0f)), 1, 1, 31, 7.5f, 4.3f, 1.7f, 0, 0, 1.25f, 0.9f, 4.5f }; fog_s = wd_sx(b.s);
    for (int k = 0; k < 3; k++) { int i = BACK[k]; floor_shadow(GN_X[i], gn_y(i) + 0.6f, 7); } nf_pool(RX_S + 4, RY + 1, 20, 4.2f); fg_light(HL_THINGS, lamps, lilac, 0); hang_string(ta); wide_fog(&b, ta, 0);
    hl_begin(); them(BACK, 3, ta); rig_shadow = 0; sp_basket(RX_S - 13.5f, RY + 1, 0.80f, 0, 0, 0.3f, 1); Skin u = sk_sunny(); u.s = 0.88f; rig_play(&u, sunny_lamps, NULL, ta * 30, NULL); mascotty(); them(FRONT, 5, ta); lit_people();
    wide_fog(&b, ta, 1); rig_lod = -1;
})

/* ================================================================ three: what they see */
static float fog_clock(float t) { return t < T_STILL ? t : t < T_VOICE ? T_STILL : T_STILL + (t - T_VOICE); }       /* it holds its breath, all of it */
static const float SY[6][3] = { { 9.72f, 0.24f, 0.7f }, { 9.98f, 0.20f, 0.5f }, { 10.24f, 1.05f, 1.35f }, { 11.42f, 0.24f, 0.6f }, { 11.72f, 0.50f, 1.0f }, { 12.4667f, 0.36f, 0.0f } };      /* come and PLAY with us */
static float says(float t) { float v = 0; for (int k = 0; k < 6; k++) v += SY[k][2] * bump(t, SY[k][0], SY[k][1]); return v; }
/* a pair: coals with a hot place in them, which is where they look */
static void pair_of_eyes(float x, float y, float s, float a, float open, float gx, float gy) {
    if (open < 0.04f) return;
    for (int q = 0; q < 2; q++) for (int e = -1; e <= 1; e += 2) nf_halo(x + e * 1.95f * s * cosf(a), y + e * 1.95f * s * sinf(a), (q ? 1.1f : 0.9f) * s, (q ? 2.0f : 3.0f) * s * fminf(1, open), q ? P2(PAINT_CHERRY, 0) : P2(PAINT_MAGENTA, 0), q ? 0.9f : 0.62f);
    for (int e = -1; e <= 1; e += 2) {
        const float u = x + e * 1.95f * s * cosf(a), v = y + e * 1.95f * s * sinf(a), h = 1.5f * s * open, w = 1.22f * s * (1 + 0.10f * (open - 1)), q = a + e * 0.20f;
        wd_blob(u, v, w, h, q, P2(PAINT_BLOOD, 1), 0); wd_blob(u, v, w * 0.84f, h * 0.84f, q, P2(PAINT_CHERRY, 1), 0); wd_blob(u + gx * 0.60f * s, v + gy * 0.52f * s * open, w * 0.56f, h * 0.54f, q, P2(PAINT_CHERRY, 2), 0);
        wd_blob(u + gx * 0.80f * s, v + gy * 0.66f * s * open, w * 0.30f, h * 0.30f, q, P2(PAINT_PEACH, 2), 0);
    }
}
static float pops(float t, float at) { static const float K[6] = { 0.30f, 0.85f, 1.35f, 1.16f, 0.94f, 1.0f }; int a = (int)floorf((t - at) * 30 + 0.01f); return a < 0 ? 0 : a < 6 ? K[a] : 1; }
/* where a pair looks: about, as anybody does who has just come in; then at us; and last, all together, to the side */
static void looks(float t, int k, float *gx, float *gy) {
    static const float A[4] = { -0.9f, 0.9f, -0.6f, 0.8f }, V[4] = { 0.2f, -0.5f, 0.5f, 0.1f }; float e = t - T_E[k], d = seg(t, T_LOOK + 0.03f * k, T_LOOK + 0.03f * k + 0.09f); *gx = t >= T_STILL - 0.01f ? d : e < 0.20f ? 0 : A[k]; *gy = t >= T_STILL - 0.01f ? 0.15f * d : e < 0.20f ? 0 : V[k];
}
static float lilac_night(float x, float y) { (void)x; return 0.66f * seg(y, 0, 84); }
static float no_lamp(float x, float y) { (void)x; (void)y; return 0; }
static void whisper(const char *s, float t, float cue, float end, float echo);
SHOT(c_eyes, {
    CUT const float c = fog_clock(ta), q = says(ta), push = seg(ta, 7.2f, 13.4f); wd_cam(-118 + 5 * push, -25.5f, lerp(1.9f, 2.05f, push)); gn_wall = -97; gn_wall_dx = 0; gn_fair(ta); fg_light(HL_THINGS, no_lamp, lilac_night, 0); hang_string(ta);
    static const float E[4][4] = { { -131, -28.5f, 2.3f, -0.07f }, { -95, -33.5f, 1.55f, 0.06f }, { -149, -10.5f, 2.9f, 0.10f }, { -101, -8.5f, 4.3f, -0.06f } }; static const int ROW[4] = { 2, 1, 5, 4 };
    Fog b = { -52 + 3 * sinf(c * 0.4f) + 16 * seg(ta, 12.9f, 13.9f), 1, -3, 25, 30 + 1.9f * q, 12.5f, 1.25f, 190, 0, 1.75f, 0.45f, 0 };
    for (int r = 0; r < 6; r++) {
        fg_rows(&b, c, r, r + 1, 6, 1, 2.55f, 0.50f, NULL, 0.25f, -0.9f);
        for (int k = 0; k < 4; k++) if (ROW[k] == r) { float gx; float gy; looks(ta, k, &gx, &gy); float o = pops(ta, T_E[k]) * (1 + 0.10f * bump(ta, SY[2][0], SY[2][1])); if (k == 1) o *= 1 + 0.22f * bump(ta, T_US, 0.36f); pair_of_eyes(E[k][0] + 0.9f * sinf(c * 1.1f + k * 2), E[k][1] + 0.7f * sinf(c * 1.5f + k) - (0.9f + 0.25f * k) * q - (k == 1 ? 2.6f * bump(ta, T_US, 0.40f) : 0), E[k][2], E[k][3] + 0.05f * sinf(c * 0.8f + k * 1.7f), o, gx, gy); }
    }
    whisper("come and PLAY with us", ta, T_VOICE, 12.30f, 0.2667f); whisper("...us", ta, T_US, 13.05f, -1); rig_lod = -1;
})
/* letters that do not stand still; a second voice says the same, a little later, and deeper in the fog */
static void whisper(const char *s, float t, float cue, float end, float echo) {
    if (t < cue || t >= end) return;
    const int n = (int)strlen(s); int w = 0; for (int i = 0; i < n; i++) w += s[i] >= 'A' && s[i] <= 'Z' ? 9 : 6; tk_rect(0, TH - 14, TW, 14, P2(PAINT_NAVY, 0));
    for (int lay = echo >= 0 ? 1 : 0; lay >= 0; lay--) {
        const float u = t - (lay ? echo : 0); int x = (TW - w) / 2 + 2 * lay;
        for (int i = 0; i < n; i++) { const int up = s[i] >= 'A' && s[i] <= 'Z', a = up ? 9 : 6; const float on = (u - cue) * 30 - i * 1.1f; char z[2] = { s[i], 0 }; if (on > 0 || lay == 0) { int y = TH - 11 + (int)lroundf((up ? 1.9f : 1.15f) * sinf(u * 6.5f - i * 0.8f)); tk_text(x + (up ? 1 : 0), y + lay, z, lay ? PAL_RAMP(RAMP_VAPE, 3) : up ? PAL_WHITE : P2(PAINT_LAVENDER, 2), 1); } x += a; }
    }
}

/* ================================================================ four: the children's tent. Somebody has closed it, and the lamp inside is on */
#define TX 17.0f
static float flick(float t) { return 1 + 0.030f * sinf(t * 7.3f) + 0.020f * sinf(t * 17.1f + 1); }
/* canvas with a lamp behind it: near the lamp it is the colour of the lamp */
static void through_canvas(float x, float y, float r) {
    const float cx = wd_sx(x), cy = wd_sy(y), R = r * wd_z;
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) {
        const uint8_t c = tk_fb[j][i]; const int q = c == P2(PAINT_LAVENDER, 2) ? 2 : c == P2(PAINT_LAVENDER, 1) ? 1 : c == P2(PAINT_LAVENDER, 0) ? 0 : -1; if (q < 0) continue;
        const float dx = (i + 0.5f - cx) / R, dy = (j + 0.5f - cy) / (R * 0.86f), v = (1 - sqrtf(dx * dx + dy * dy)) * 4; if (v <= 0) continue; int n = (int)v; if (n < 3 && (v - n) * 16 > hl_dith(i, j) + 0.5f) n++;
        static const uint8_t M[3][4] = { { P2(PAINT_LAVENDER, 0), PAL_RAMP(RAMP_PEACH, 4), P2(PAINT_TANGERINE, 1), P2(PAINT_HONEY, 1) }, { P2(PAINT_LAVENDER, 1), PAL_RAMP(RAMP_PEACH, 6), P2(PAINT_HONEY, 2), P2(PAINT_LEMON, 2) }, { P2(PAINT_LAVENDER, 2), PAL_RAMP(RAMP_PEACH, 7), PAL_UI_CREAM, PAL_UI_CREAM } };
        tk_fb[j][i] = M[q][n > 3 ? 3 : n];
    }
}
/* what the lamp draws on the canvas from inside: the string of SC20, one friend many times over */
static void papers(float t) {
    const uint8_t c = P2(PAINT_LAVENDER, 0); float px = 0, py = 0;
    for (int i = 0; i <= 14; i++) { float u = i / 14.0f, x = TX - 25 + 50 * u, y = -28.5f + 11 * u * (1 - u); if (i) wd_line(px, py, x, y, 0.35f, c); px = x; py = y; }
    for (int k = 0; k < 7; k++) { float u = (k + 0.5f) / 7, x = TX - 25 + 50 * u, y = -28.5f + 11 * u * (1 - u), a = 0.08f * sinf(t * 1.5f + k * 1.9f), cs = cosf(a), sn = sinf(a), h = 4.6f + 0.5f * (k & 1); wd_quad(x - 2.5f * cs, y - 2.5f * sn, x + 2.5f * cs, y + 2.5f * sn, x + 2.5f * cs - h * sn, y + 2.5f * sn + h * cs, x - 2.5f * cs - h * sn, y - 2.5f * sn + h * cs, c, 0); }
}
static void tent(float t, int open) {
    const uint8_t a = P2(PAINT_LAVENDER, 2), b = P2(PAINT_LAVENDER, 1), d = P2(PAINT_LAVENDER, 0), ink = FS_INK, gr = P2(PAINT_GRAPE, 1);
    for (int k = 0; k < 10; k++) { float u = -30 + 6.0f * k, v = -27 + 5.4f * k; wd_quad(TX + v, -33, TX + v + 5.4f, -33, TX + u + 6, 0, TX + u, 0, k & 1 ? b : a, 0); }
    wd_line(TX - 27.2f, -33, TX - 30.3f, 0.2f, 0.9f, ink); wd_line(TX + 27.2f, -33, TX + 30.3f, 0.2f, 0.9f, ink); wd_line(TX - 30.3f, 0.1f, TX + 30.3f, 0.3f, 0.8f, ink);
    if (!open) {                                                         /* two flaps, one over the other, and a bow */
        papers(t);
        wd_line(TX - 7.6f, 0, TX - 5.2f, -27, 0.9f, d); wd_line(TX + 7.6f, 0, TX + 5.2f, -27, 0.9f, d); for (int k = 0; k < 8; k++) { float u = k / 8.0f, v = (k + 1) / 8.0f; wd_line(TX - 5.2f * (1 - u) + 1.9f * sinf(u * 3.0f) + 1.6f * u, -27 + 27 * u, TX - 5.2f * (1 - v) + 1.9f * sinf(v * 3.0f) + 1.6f * v, -27 + 27 * v, 0.9f, gr); }
        for (int q = -1; q <= 1; q += 2) { wd_blob_ol(TX + q * 2.3f, -12.6f, 2.2f, 1.4f, q * 0.35f, P2(PAINT_ROSE, 2), P2(PAINT_ROSE, 0), WB_OUT); wd_line(TX + q * 0.5f, -12, TX + q * 1.9f, -8.4f, 0.9f, P2(PAINT_ROSE, 1)); } wd_blob_ol(TX, -12.6f, 1.0f, 1.0f, 0, P2(PAINT_ROSE, 1), P2(PAINT_ROSE, 0), WB_OUT);
    }
    for (int k = 0; k < 8; k++) { float u = TX - 34 + 8.5f * k; wd_tri(u, -33, u + 8.5f, -33, TX, -62, k & 1 ? d : b); }
    wd_line(TX - 34, -33, TX, -62, 0.9f, ink); wd_line(TX + 34, -33, TX, -62, 0.9f, ink); wd_line(TX, -62, TX + 0.1f, -69, 0.9f, ink); { float w = sinf(t * 3.1f); wd_tri(TX + 0.3f, -69, TX + 0.3f, -64.6f, TX + 7 + w, -66.9f + 0.5f * w, P2(PAINT_ROSE, 2)); }
    for (int k = 0; k < 10; k++) wd_blob_ol(TX - 30.6f + 6.8f * k, -32.6f, 3.4f, 2.7f, 0, k & 1 ? P2(PAINT_BUBBLEGUM, 2) : PAL_WHITE, P2(PAINT_GRAPE, 0), WB_OUT);
}
static void tent_sign(void) { const int w = tk_text_w("CRAFT TENT", 1), x = (int)wd_sx(TX) - w / 2, y = (int)wd_sy(-45.5f); tk_rect(x - 5, y - 3, w + 9, 13, FS_INK); tk_rect(x - 4, y - 2, w + 7, 11, PAL_UI_CREAM); tk_frame(x - 4, y - 2, w + 7, 11, P2(PAINT_ROSE, 1)); tk_text(x, y, "CRAFT TENT", P2(PAINT_GRAPE, 0), 1); }
/* somebody we know keeps watch in there tonight, and has said so in crayon */
static void pip_card(float t) {
    const int x = (int)wd_sx(TX + 16.9f), y = (int)wd_sy(-15.5f) + (sinf(t * 1.3f) > 0.5f ? 1 : 0); wd_line(TX + 16.9f, -24, TX + 10.1f, -19.5f, 0.35f, P2(PAINT_GRAPE, 1)); wd_line(TX + 16.9f, -24, TX + 23.7f, -19.5f, 0.35f, P2(PAINT_GRAPE, 1)); wd_blob(TX + 16.9f, -24, 0.7f, 0.7f, 0, P2(PAINT_ROSE, 1), 0);
    tk_rect(x - 17, y - 8, 35, 24, P2(PAINT_CARAMEL, 0)); tk_rect(x - 16, y - 7, 33, 22, PAL_WHITE); static const char *const W[2] = { "PIP", "IS IN" }; for (int l = 0; l < 2; l++) { const int n = (int)strlen(W[l]); for (int k = 0; k < n; k++) { char c[2] = { W[l][k], 0 }; if (c[0] != ' ') tk_text(x - n * 3 + k * 6 + 1, y - 5 + l * 10 + ((k * 5 + l) % 3 == 1), c, l ? P2(PAINT_COBALT, 1) : P2(PAINT_CHERRY, 1), 1); } }
}
static void ropes(float t, float hum) {
    for (int q = -1; q <= 1; q += 2) for (int k = 0; k < 2; k++) {
        const float x0 = TX + q * 33, y0 = -33, x1 = TX + q * (k ? 43 : 53), y1 = k ? 11 : 3, v = q < 0 ? hum * sinf(t * 71 + k) : 0; float px = x0, py = y0; for (int i = 1; i <= 8; i++) { float u = i / 8.0f, x = lerp(x0, x1, u) + v * sinf(u * SP_PI), y = lerp(y0, y1, u) + 1.6f * sinf(u * SP_PI); wd_line(px, py, x, y, 0.6f, P2(PAINT_CARAMEL, 2)); px = x; py = y; }
        wd_line(x1 - q * 0.9f, y1 - 2.2f, x1 + q * 0.5f, y1 + 1.6f, 2.0f, FS_INK); wd_line(x1 - q * 0.8f, y1 - 2.0f, x1 + q * 0.4f, y1 + 1.4f, 1.1f, P2(PAINT_CARAMEL, 1));
    }
}
static float tl_x, tl_y, tl_k;
static float tent_lamp(float x, float y) { const float dx = (x - tl_x) / (58 * wd_z), dy = (y - tl_y) / (47 * wd_z); return tl_k * (1.22f - 1.15f * sqrtf(dx * dx + dy * dy)); }
static float night_air(float x, float y) { (void)x; return 0.30f + 0.10f * seg(y, 150, 60); }
static float on_the_fog(int i, int j) { const float v = tent_lamp(i + 0.5f, j + 0.5f); return v > 0 ? 2.6f * v : 0; }
static void tent_place(float t, float cx, float cy, float z, int open) {
    wd_cam(cx, cy, z); tl_x = wd_sx(TX + 1.5f); tl_y = wd_sy(-15); tl_k = flick(t); st_sky(t, ST_NIGHT);
    for (int k = -3; k <= 3; k++) wd_blob(k * 47 + 8, 0, 34, 20 + (k & 1) * 5, 0, P2(PAINT_NAVY, 1), 0);
    for (int k = -5; k <= 5; k++) { float x = k * 21 + (k * k) % 5, y = -10 - (k * k * 3) % 7; wd_line(x, y, x, y + 10, 0.7f, P2(PAINT_GRAPE, 0)); wd_blob(x, y - 2, 3.6f, 4, 0, DK_A[(k + 20) % 5], 0); }
    dk_tent(-62, 0.5f, 1.25f, 3); dk_booth(-35, 1, 0.95f, 2); dk_booth(68, 1, 1.05f, 4);
    hl_begin(); wd_rect(-420, 0, 840, 200, PAL_RAMP(RAMP_GRASS, 4), 0); for (int k = 0; k < 60; k++) { uint32_t h = tk_hash(k * 131u + 7); float x = -90 + (h % 1700) * 0.1f, y = 2 + ((h >> 11) % 280) * 0.1f, r = 0.9f + 0.05f * y; for (int q = -1; q <= 1; q++) wd_line(x + q * 0.7f * r, y, x + q * 1.3f * r, y - (1.5f - 0.4f * abs(q)) * r, 0.35f, PAL_RAMP(RAMP_GRASS, h & 0x800000 ? 6 : 3)); }
    wd_quad(TX - 1, 0.5f, TX + 3, 0.5f, TX + 16, 30, TX - 7, 30, PAL_RAMP(RAMP_GRASS, 6), 0); tent(t, open); if (!open) { through_canvas(TX + 1.5f, -15, 27); pip_card(t); } tent_sign(); ropes(t, t >= T_ROPE ? 0.8f * k_spring(t * 30, (T_ROPE + 0.10f) * 30, 1, 1.2f, 0.07f) : 0); fg_light(HL_THINGS, tent_lamp, night_air, 1);
}
static float front_d(float t) { return t < T_ROPE ? lerp(-92, -50, k_ease(t, 12.8f, 15.9f)) : lerp(-45, -37.5f, k_out(t, T_ROPE, T_ROPE + 0.34f)) + 1.6f * sinf(SP_PI * seg(t, T_ROPE + 0.22f, T_ROPE + 0.62f)) - 74 * k_ease(t, T_AWAY + 0.06f, T_AWAY + 1.9f); }
static void tent_shot(float t) {
    const float s = front_d(t), lift = bump(t, T_ROPE + 0.20f, 0.95f); tent_place(t, -11, -25, 1.75f, 0);
    Fog b = { s, 1, 0, 23, 15 + 5 * lift, 8.2f, 1.2f, 0, 0, 1.3f, 0.8f, 0.9f }; fg_t0 = 2.3f; fg_sheet(&b, t, -3, 24, 13, 0.8f, on_the_fog); fg_rows(&b, t, 0, 5, 5, 1, 2.6f, 0.34f, on_the_fog, 0.60f, -0.75f);
    if (t > T_ROPE) { const float lk = lerp(1, -1, seg(t, T_AWAY - 0.16f, T_AWAY - 0.04f)), x = s - 17, y = -7.0f - 5 * lift; pair_of_eyes(x, y, 2.0f, 0.05f * lk, 1 - 0.95f * bump(t, T_AWAY - 0.16f, 0.13f), lk, -0.1f); }      /* one of them has a look. Then it hears something better */
    rig_lod = -1;
}
SHOT(d_tent, { CUT tent_shot(ta); })

/* ================================================================ five: FREE HUGS. He has heard that before */
static float booth_lamp(float x, float y) { const float dx = (x - wd_sx(4)) / 128, dy = (y - wd_sy(-18)) / 104; return 1.55f - 1.5f * sqrtf(dx * dx + dy * dy); }
static void guest_pose(float f, Pose *p, void *ctx) {                    /* next in the queue: eyes shut, arms out */
    (void)ctx; float t = fminf(tm(f), T_THEN), open = seg(t, 16.52f, 16.62f); pose_rest(p, -19, 9); p->plant = 1; p->turn = 0.42f; act_focus(p, 0.60f, 0.85f * open, -0.30f * open, 1); p->armL = 1.25f; p->armR = 1.42f; p->elbL = 0.25f; p->elbR = 0.20f; p->pawL = p->pawR = PW_SPREAD; p->eyes = open > 0.5f ? EY_DOT : EY_HAPPY; p->blush = 0.35f; p->mshape = MO_SMILE; p->smile = 0.6f - 0.35f * open; p->lean = 0.05f; p->sq = 1 + 0.015f * sinf(t * 2.6f); p->browL = p->browR = 0.25f * open;
}
static void fuzz_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm(f); int shake = t >= T_AGAIN - 0.001f; if (shake) t = T_THEN; float in = k_ease(t, 15.12f, T_HEARS), h = seg(t, T_HEARS + 0.02f, T_HEARS + 0.17f), e = seg(t, T_HEARS - 0.03f, T_HEARS + 0.05f), w = seg(t, 16.2f, 16.75f);
    pose_rest(p, 15 - 1.2f * in, 9); p->plant = 1; p->turn = lerp(-0.48f, -0.30f, h); p->lean = -0.10f * in + 0.05f * h; act_focus(p, lerp(-0.62f, 0.74f, h), lerp(-0.8f, 1, e), lerp(0.12f, -0.02f, e), 1); p->eyes = EY_DOT; p->pupil = -0.55f * h; p->browL = p->browR = lerp(0.15f, 0.62f, h); p->scowl = -0.75f * w; p->mshape = h > 0.5f ? MO_FLAT : MO_SMILE; p->smile = 0.5f * (1 - h) - 0.25f * w; p->sq = 1 - 0.035f * bump(t, T_HEARS, 0.22f); p->head_dy = -0.5f * h; p->blink = bump(t, T_HEARS + 0.01f, 0.10f); p->pawL = p->pawR = PW_SPREAD;
    float q = shake ? (((int)floorf(f + 0.01f)) & 1 ? 0.62f : -0.62f) : 0; rig_contact(p, 0, p->x - 15.2f * lerp(0.72f, 1, in) + q, 9 - 16.2f + 0.35f * q, 1, 1); rig_contact(p, 1, p->x - 11.6f * lerp(0.60f, 1, in) - q, 9 - 11.4f - 0.35f * q, 1, -1); p->step = shake ? 1 : 0;
}
static void booth_shot(float t) {
    wd_cam(1.5f, -19.5f, lerp(2.5f, 2.62f, seg(fminf(t, T_THEN), 15.4f, 17.3f))); rig_lod = 1; dk_sky(t); for (int k = -3; k <= 3; k++) wd_blob(k * 30 + 8, -4, 22, 16 + (k & 1) * 4, 0, P2(PAINT_NAVY, 0), 0); dk_tent(-52, -5, 1.3f, 1); dk_tent(56, -5, 1.4f, 3); dk_boards(-5);
    hl_begin(); wd_rect(-27, -37, 64, 30, PAL_RAMP(RAMP_WOOD, 4), 0); for (int k = 0; k < 8; k++) wd_line(-27 + k * 9.1f, -37, -27 + k * 9.1f + 0.1f, -7, 0.4f, PAL_RAMP(RAMP_WOOD, 3)); nf_halo(5, -25, 10, 27, PAL_RAMP(RAMP_WOOD, 5), 1); nf_halo(5, -25, 5, 17, PAL_RAMP(RAMP_WOOD, 6), 1);
    for (int k = 0; k < 7; k++) { float x = -22 + k * 9.0f, y = -31.5f + 1.3f * (k & 1); int sx = (int)wd_sx(x), sy = (int)wd_sy(y); tk_heart(sx - 3, sy, 1, k & 1 ? P2(PAINT_ROSE, 2) : P2(PAINT_BUBBLEGUM, 2)); }
    fs_stall(5, 66, -37, P2(PAINT_ROSE, 1), "FREE HUGS", 1); nf_lamp(5, -28.5f, 2.9f, P2(PAINT_HONEY, 2), 1, 0.03f * sinf(t * 1.6f)); wd_rect(-420, -1.5f, 840, 100, PAL_RAMP(RAMP_PEACH, 3), 0); for (int k = 1; k < 7; k++) wd_rect(-420, -1.5f + k * 2.0f + k * k * 0.9f, 840, 0.34f, PAL_RAMP(RAMP_PEACH, 2), 0); nf_pool(-2, 10, 36, 7.0f); for (int q = 0; q < 2; q++) floor_shadow(q ? 14 : -19, 9.6f, 9); fg_light(HL_THINGS, booth_lamp, NULL, 1);
    hl_begin(); { Skin g = sk_citizen(14); rig_play(&g, guest_pose, NULL, t * 30, NULL); Skin k = sk_fuzz(); k.s = 1.06f; rig_play(&k, fuzz_pose, NULL, t * 30, NULL); } fg_light(HL_FACES, booth_lamp, NULL, 1); rig_lod = -1;
}
SHOT(e_fuzz, { CUT booth_shot(ta); })
/* four frames. The same tent, eleven years ago tonight: the flap is open, and somebody made of cloud looks out, and somebody with a crown is on the canvas behind her */
static uint8_t sepia_of(uint8_t c) {
    static uint8_t T[256]; static int done; if (!done) { done = 1; static const uint8_t K[8] = { P2(PAINT_CHOCOLATE, 0), P2(PAINT_CHOCOLATE, 0), P2(PAINT_CHOCOLATE, 1), P2(PAINT_CARAMEL, 0), P2(PAINT_CARAMEL, 1), P2(PAINT_CARAMEL, 2), P2(PAINT_BONE, 1), P2(PAINT_BONE, 2) }; for (int i = 0; i < 256; i++) { float y = 0.30f * TK_PAL[i][0] + 0.59f * TK_PAL[i][1] + 0.11f * TK_PAL[i][2]; int k = (int)(y / 255 * 8.2f); T[i] = K[k > 7 ? 7 : k]; } } return T[c];
}
static void crowned(float x, float y, float s, uint8_t c) {                  /* the cloud of the drawings in SC20, and its three points */
    static const float L[11][3] = { { 0, 0, 10.5f }, { -11, 0.5f, 6.0f }, { 11, 0.5f, 6.0f }, { -6.8f, -5.6f, 5.8f }, { 6.8f, -5.6f, 5.8f }, { 0, -7.2f, 6.2f }, { -6.6f, 6.0f, 5.6f }, { 6.6f, 6.0f, 5.6f }, { 0, 7.2f, 6.0f }, { -5, 0, 8 }, { 5, 0, 8 } }; for (int k = 0; k < 11; k++) wd_blob(x + L[k][0] * s, y + L[k][1] * s, L[k][2] * s, L[k][2] * 0.96f * s, 0, c, 0);
    for (int q = -1; q <= 1; q++) { const float u = x + q * 4.9f * s, v = y - (q ? 23.0f : 25.0f) * s; wd_tri(u - 2.7f * s, y - 15.5f * s, u + 2.7f * s, y - 15.5f * s, u + q * 1.6f * s, v, c); wd_blob(u + q * 1.6f * s, v, 1.35f * s, 1.35f * s, 0, c, 0); } wd_rect(x - 7.6f * s, y - 16.5f * s, 15.2f * s, 5.2f * s, c, 0);
}
/* she stands in the light of the door, so she is a shape: a cloud to the shoulders, and a hem that does not touch the ground */
static void cloud_lady(float x, float y, uint8_t c, uint8_t face) {
    static const float H[13][3] = { { 0, -25.5f, 5.0f }, { -5.0f, -24.0f, 4.0f }, { 5.0f, -24.0f, 4.0f }, { -8.2f, -20.4f, 3.7f }, { 8.2f, -20.4f, 3.7f }, { -9.6f, -15.8f, 3.3f }, { 9.6f, -15.8f, 3.3f }, { -8.8f, -11.8f, 2.5f }, { 8.8f, -11.8f, 2.5f }, { 0, -18.5f, 7.4f }, { 0, -12, 6.8f }, { -3.4f, -7, 5.0f }, { 3.4f, -7, 5.0f } };
    wd_quad(x - 6.4f, y - 12, x + 6.4f, y - 12, x + 9.2f, y - 2.8f, x - 9.2f, y - 2.8f, c, 0); for (int k = -3; k <= 3; k++) wd_blob(x + k * 2.7f, y - 2.9f + 0.7f * (k & 1), 1.8f, 2.0f, 0, c, 0);
    for (int k = 0; k < 13; k++) wd_blob(x + H[k][0], y + H[k][1], H[k][2], H[k][2] * 0.94f, 0, c, 0);
    wd_blob(x, y - 18.6f, 4.5f, 4.9f, 0, face, 0);
}
static void memory_shot(void) {
    const float t = T_THEN, lx = TX - 11; wd_cam(TX, -25, 2.55f); st_sky(t, ST_NIGHT); wd_rect(-420, 0, 840, 200, PAL_RAMP(RAMP_GRASS, 2), 0); tent(t, 1);
    { sp_save(); crowned(TX + 15.0f, -13.2f, 0.72f, P2(PAINT_TEAL, 1)); for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) if (tk_fb[j][i] == P2(PAINT_TEAL, 1) && sp_keep[j][i] != P2(PAINT_LAVENDER, 0) && sp_keep[j][i] != P2(PAINT_LAVENDER, 1) && sp_keep[j][i] != P2(PAINT_LAVENDER, 2)) tk_fb[j][i] = sp_keep[j][i]; }      /* a shadow on the canvas, and nowhere else */
    wd_quad(lx - 13, 0.3f, lx + 13, 0.3f, lx + 12, -25, lx - 12, -25, PAL_WHITE, 0); wd_blob(lx, -25, 12, 6.5f, 0, PAL_WHITE, 0); wd_quad(lx - 13, 0.3f, lx + 13, 0.3f, lx + 21, 24, lx - 21, 24, P2(PAINT_HONEY, 1), 0);
    cloud_lady(lx, 0, P2(PAINT_GRAPE, 1), P2(PAINT_NAVY, 0));
    ropes(t, 0); for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) { const float u = (i - 120) / 150.0f, v = (j - 78) / 104.0f; uint8_t c = tk_fb[j][i]; if (u * u + v * v > 0.72f + 0.02f * hl_dith(i, j)) c = wd_dk(wd_dk(c)); tk_fb[j][i] = sepia_of(c); }
    for (int q = -1; q <= 1; q += 2) { wd_blob(lx + q * 2.0f, -18.6f, 1.5f, 2.0f, 0, P2(PAINT_HONEY, 1), 0); wd_blob(lx + q * 2.0f, -18.6f, 1.0f, 1.5f, 0, PAL_WHITE, 0); }
}
SHOT(f_then, { CUT memory_shot(); })
SHOT(g_paws, { CUT booth_shot(ta); })
SHOT(h_turns, { CUT tent_shot(ta); })

/* ================================================================ six: the music takes it in */
/* the lanterns of the stage. They hang on after they have gone out */
static float st_burn[7];
static void stage_lamps(float t) {
    for (int i = 0; i < 16; i++) { float u = i / 16.0f, v = (i + 1) / 16.0f; wd_line(-72 + 72 * u, -72 + 20 * u * (1 - u), -72 + 72 * v, -72 + 20 * v * (1 - v), 0.35f, P2(PAINT_CHOCOLATE, 0)); }
    for (int i = 0; i < 7; i++) {
        const float pull = t < T_STR ? 0 : t < T_FW ? k_ease(t, T_STR, T_FW) : 0, u = (i + 0.5f) / 7, x = -72 + 72 * u + 0.4f * sinf(t * 1.7f + i * 1.3f) + pull * (BX + 72 - 72 * u) * 0.05f + 1.2f * k_spring(t * 30, T_FW * 30, 1, 0.5f, 0.07f) * (72 * u > 32 ? 1 : -1), y = -72 + 20 * u * (1 - u) + 4.2f; uint8_t c = FS_COL[(i * 2 + 2) % 5]; const int lit = st_burn[i] > 0.3f;
        if (lit) { wd_blob(x, y, 4.7f, 5.1f, 0, P2(PAINT_HONEY, 1), 0); wd_blob(x, y, 4.0f, 4.3f, 0, P2(PAINT_LEMON, 2), 0); }
        wd_blob_ol(x, y, 2.5f, 3.1f, 0, c, wd_dk(wd_dk(c)), WB_OUT | WB_SHADE); wd_rect(x - 1.0f, y - 3.9f, 2.0f, 0.9f, P2(PAINT_CHOCOLATE, 0), 0); if (lit) wd_blob(x + 0.3f * pull, y + 0.3f, 0.9f, 1.3f, 0, P2(PAINT_LEMON, 2), 0);
    }
}
static float st_all, gl_x, gl_y, gl_k, gl_r, gl_wide = 1;      /* gl_wide: how far the glow goes. In the big dark picture it goes further */
static float stage_light(float x, float y) { (void)x; (void)y; return st_all; }
static float ribs_light(float x, float y) { const float dx = x - gl_x, dy = (y - gl_y) * 0.92f, d = sqrtf(dx * dx + dy * dy) / gl_r; return gl_k * (d >= 1.5f ? 0 : (1 - d / 1.5f) * (1 - d / 1.5f) * 1.45f); }
/* the glow in the air round the ribs: a lantern of bone */
static void paper_light(const Bones *b, float k) {
    float cx, cy; fog_bone_point(b, 0, -30.8f * b->s * b->squash, &cx, &cy); const float X = wd_sx(cx), Y = wd_sy(cy), rx = 15.5f * b->s * wd_z * gl_wide, ry = 15.0f * b->s * wd_z * gl_wide;
    if (k > 0) for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) {
        const float dx = (i + 0.5f - X) / rx, dy = (j + 0.5f - Y) / ry, v = (1 - sqrtf(dx * dx + dy * dy)) * k; if (v <= 0) continue; if (v < 0.34f) { if (v * 46 > hl_dith(i, j) + 0.5f) tk_fb[j][i] = FG_RAMP[1]; continue; }
        const float q = 1.5f + (v - 0.34f) * 9.5f; int n = (int)q; if (n < 6 && (q - n) * 16 > hl_dith(i, j) + 0.5f) n++; tk_fb[j][i] = FG_RAMP[n > 6 ? 6 : n];
    }
}
static float glow_at(float t) { return t < T_FW ? 0 : k_back(t, T_FW - 0.0334f, T_FW + 0.08f, 1.5f) * (0.93f + 0.05f * sinf(t * 5.1f) + 0.03f * sinf(t * 13.7f)); }
/* the RIFF, played by nobody: a rib at a time lights up. The hands have stopped */
static const signed char RIFF[16] = { 2, 2, 3, -1, 2, 2, 5, -1, 2, 2, 4, -1, 2, 2, 3, 1 };
static float six_at(float t) { return (t - (T_ONE + 52 * BT)) / (BT / 4); }      /* sixteenths since the RIFF began, at 22.486 */
static void rings(Bones *b, float t, float loud) { const float s = six_at(t); if (s < 0) return; for (int k = 0; k < 6; k++) { const int i = (int)floorf(s) - k; if (i < 0) break; const int r = RIFF[i & 15]; if (r < 0) continue; const float v = loud * expf(-(s - i) * 0.55f); if (v > b->ring[r]) b->ring[r] = v; } }
/* how he stands from now on, and still stands when SC30 begins. He bobs with everything else */
static void bones_lantern(float f, Bones *b, float look) {
    const float t = f / 30; bones_default(b, BX, ST_FLOOR, 1, f); b->open = 1; b->hitL = 0.08f; b->hitR = 0.13f; b->look = look; b->eye_c = P2(PAINT_LAVENDER, 1); b->rib_gap = 0.10f + 0.03f * sinf(t * 2.2f); rings(b, t, 0.8f); bones_act_bob(b, beat_at(t), 0.55f);
}
static void bones_i(float f, Bones *b, void *ctx) {
    (void)ctx; const float t = f / 30; if (t < T_BEND) { bones_play_on(f, b, NULL); b->look = lerp(b->look, 0.25f, seg(t, 21.2f, 21.5f)); return; }
    const float s = beat_at(t), turn = seg(t, T_BEND + 0.05f, T_BEND + 0.22f), st = k_ease(t, T_STR, T_STR + 0.3333f), in = t >= T_FW, sh = (t - T_FW) * 30; if (!in) { bones_default(b, BX, ST_FLOOR, 1, f); b->open = 1; const float fr = 1 - seg(t, T_BEND, T_BEND + 0.43f); bones_act_bob(b, s, fr); b->hitL = lerp(-0.25f, 0.2f, fr); b->hitR = lerp(-0.30f, 0.5f, fr); b->ribL = b->ribR = 0; b->ring[5] = 0.9f * expf(-(t - T_BEND) * 2.0f); b->look = lerp(0.25f, 0.95f, turn); b->skull_tilt = 0.10f * turn - 0.22f * st; b->skull_dy = -1.0f * turn - 2.6f * st; b->jaw = 0.25f + 0.75f * st; b->squash = 1 + 0.15f * st + 0.006f * sinf(f * 2.9f) * st; b->rib_gap = 0.34f * st; b->rib_dx = 0.35f * st * sinf(f * 2.3f); return; }
    bones_lantern(f, b, 0.85f); const float j = k_spring(t * 30, T_FW * 30, 1, 0.62f, 0.13f), back = k_ease(t, T_FW + 0.10f, T_FW + 0.55f); b->squash *= 1 - 0.17f * j; b->rib_gap += 0.24f * j; b->skull_dy += 2.6f * j; b->jaw = 0.75f * (1 - seg(t, T_FW + 0.05f, T_FW + 0.35f)); b->skull_tilt = lerp(-0.20f, 0.06f, back); b->hitL = lerp(-0.45f, 0.08f, back); b->hitR = lerp(-0.45f, 0.13f, back); b->look = lerp(0.95f, 0.85f, back); if (sh < 9) b->rib_dx = 0.5f * sinf(f * 2.4f) * (1 - sh / 9);
}
/* it goes round him, faster and faster, and in between the ribs. side -1 = what is behind him, +1 = in front of him */
static void whirl(float t, const Bones *b, int side) {
    float ex, ey; fog_bone_point(b, 0, -30.5f * b->s * b->squash, &ex, &ey); const float on = k_ease(t, 21.55f, 22.65f), w = fmaxf(0, t - 21.5f), spin = 2.4f * w + 2.5f * w * w; if (on <= 0) return; fg_clear();
    for (int k = 0; k < 4; k++) for (int n = 0; n < 76; n++) {
        const float h = (n + 0.5f) / 76, lead = 1.14f * on - 0.05f * k; if (h > lead) break; const float th = k * 1.5708f + 5.6f * h - spin + 0.25f * sinf(n * 1.7f), R = lerp(27, 5.2f, powf(h, 0.62f)) * (1 + 0.06f * sinf(n * 0.45f + k * 2)), dep = sinf(th); if ((dep > 0) != (side > 0)) continue;
        fg_puff(lerp(BX + 1, ex, h) + R * cosf(th), lerp(ST_FLOOR - 0.5f, ey, h) + 0.24f * R * dep, lerp(3.2f, 1.15f, h) * (0.92f + 0.20f * sinf(n * 0.62f - 9 * t + k * 2.1f)) * fminf(1, (lead - h) * 9 + 0.25f), 1.6f, 0.62f);
    }
    fg_ty = wd_sy(-2); fg_th = 34 * wd_z; fg_t0 = side > 0 ? 3.3f : 2.2f; fg_more = NULL; fg_cut(fg_bank_tone, 2.5f * wd_z, 1.35f, -0.40f, -0.8f, 1.2f, 1.0f);
}
/* ... and along the floor, all the way to his shoes and past them */
static void on_the_stage_floor(float t, int front) {
    Fog g = { lerp(8, -69, k_ease(t, 20.5f, 22.5f)), -1, -11.6f, -4, 4.6f, 4.4f, 1.8f, 0, 0, 1.15f, 0.9f, 2.5f }; if (!front) { fg_t0 = 2.6f; if (fg_pull <= 0) fg_sheet(&g, t, -13, -3, 15, 0.8f, NULL); fg_rows(&g, t, 0, 2, 4, 2, 2.9f, 0.15f, NULL, -0.5f, -0.75f); } else fg_rows(&g, t, 2, 4, 4, 2, 3.2f, 0.15f, NULL, -0.5f, -0.75f);
}
static void stage_now(float t, float cx, float cy, float z) {
    wd_cam(cx, cy, z); rig_lod = z >= 2 ? 1 : 0; float all = 0; for (int i = 0; i < 7; i++) { st_burn[i] = t < T_FW - 0.001f ? 1 : 0; all += st_burn[i] / 7; } st_all = all;
    st_stand(t, ST_NIGHT, ST_NOLAMPS); stage_lamps(t);
}
/* the whole stage, and him on it, in whatever light there is */
static void with_bones(Bones *b, float t, float k) {
    fog_bone_point(b, 0, -31 * b->s * b->squash, &gl_x, &gl_y); gl_x = wd_sx(gl_x); gl_y = wd_sy(gl_y); gl_k = k; gl_r = (28 + 12 * gl_wide * gl_wide) * wd_z; (void)t;
    fg_light(HL_THINGS, stage_light, ribs_light, 0); paper_light(b, k); hl_begin(); bones_draw(b); fg_light(HL_FACES, stage_light, ribs_light, 1); if (k > 0) fog_rib_light(b, 0.30f + 0.42f * k + 0.25f * fmaxf(b->ring[2], b->ring[5]));
    hl_begin(); st_curb(ST_NIGHT); fg_light(HL_THINGS, stage_light, ribs_light, 1);
}
static int fwoomp(float t) { static const int A[6] = { 3, -3, 2, -2, 1, -1 }; const int k = (int)floorf((t - T_FW) * 30 + 0.01f); return k >= 0 && k < 6 ? A[k] : 0; }
SHOT(i_inhale, {
    CUT Bones b; stage_now(ta, -23, -35.5f, 2.3f); if (ta < T_FW) { gaps(ta); veil(ta); } bones_i(ta * 30, &b, NULL); const float q = k_ease(ta, T_FW - 0.10f, T_FW + 0.10f), flash = ta < T_FW - 0.001f ? 0 : 1.0f - seg(ta, T_FW, T_FW + 0.22f);
    fg_px = b.x; fg_py = b.y - 31 * b.s * b.squash; fg_pull = q; const int fog = q < 0.999f; if (fog) { on_the_stage_floor(ta, 0); whirl(ta, &b, -1); }
    with_bones(&b, ta, glow_at(ta) * (1 + 0.75f * flash)); if (fog) { fg_py = b.y - 31 * b.s * b.squash; whirl(ta, &b, 1); on_the_stage_floor(ta, 1); } fg_pull = 0;
    { const float a = (ta - T_FW) * 30; if (a >= 0 && a < 7) { const float r = 14 + 15 * a; for (int k = 0; k < 120; k++) { const float w = k * 0.05236f; const float x = gl_x + cosf(w) * r * 1.25f; const float y = gl_y + sinf(w) * r; if (a < 4 || (k & 1)) { tk_px((int)x, (int)y, a < 3 ? PAL_WHITE : FG_RAMP[5]); tk_px((int)x + 1, (int)y, FG_RAMP[4]); } } } }
    if (fwoomp(ta)) tk_post_shake(0, fwoomp(ta)); rig_lod = -1;
})

/* ================================================================ seven: Sunny. The egg, tea towel and all; and the last two lamps */
static float from_the_stage(float x, float y) { const float dx = (x - 92) / 190, dy = (y - 84) / 120; return 0.92f * (0.93f + 0.05f * sinf(NOW * 5.1f) + 0.03f * sinf(NOW * 13.7f)) * (1 - 0.72f * sqrtf(dx * dx + dy * dy)); }
static float at_the_back(float x, float y) { const float v = from_the_stage(x, y); return v * 0.52f; }
static void still_pose(float f, Pose *p, void *ctx) {                    /* they look at the one thing that still gives light */
    int i = *(int *)ctx; float t = tm(f); gn_rest(p, i, f); const float bl = p->blink, x = GN_X[i]; p->turn = x < 0 ? 0.10f : -0.10f; act_focus(p, x < 0 ? 0.16f : -0.16f, x < 0 ? 0.25f : -0.25f, -0.12f, 1); p->browL = p->browR = 0.55f; p->mshape = i % 3 ? MO_FLAT : MO_O; p->mouth = i % 3 ? 0 : 0.25f; p->smile = 0; p->pupil = -0.2f; p->blink = bl; p->sq *= 1 - 0.03f * bump(t, T_L8, 0.2f) - 0.03f * bump(t, T_L9, 0.2f); p->armL = 0.25f; p->armR = 0.25f; (void)i;
}
static float held(float t) { return k_ease(t, 24.74f, 25.16f); }
static float bk_x(float t) { return lerp(RX_S - 13.5f, RX_S + 0.3f, held(t)); }
static float bk_y(float t) { return lerp(RY + 1, RY - 5.6f, held(t)) - 1.6f * sinf(SP_PI * held(t)) - 0.5f * bump(t, T_L9 + 0.03f, 0.2f); }
static void sunny_egg(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm(f), dn = seg(t, 24.42f, 24.52f), hd = seg(t, 24.45f, 24.62f), bend = k_ease(t, 24.50f, 24.72f) * (1 - k_ease(t, 24.76f, 25.10f)), got = held(t), up = seg(t, 25.18f, 25.30f), x = bk_x(t), y = bk_y(t); pose_rest(p, RX_S, RY - 1); p->plant = 1; p->kneel = 0.55f * bend; p->lean = -0.26f * bend - 0.02f * got; p->turn = -0.34f * hd * (1 - got);
    act_focus(p, lerp(0.02f, -0.45f, hd) * (1 - got), lerp(0, -0.75f, dn) * (1 - got), lerp(-0.10f, lerp(0.85f, -0.12f, up), dn), 1); p->head_dy = 0.8f * hd * (1 - up) - 0.3f * up; p->head_pitch = 0.35f * hd * (1 - up); p->head_tilt = 0.06f * up; p->eyes = EY_DOT; p->pupil = 0.15f - 0.3f * up; p->mshape = MO_FLAT; p->browL = p->browR = 0.35f + 0.25f * up; p->scowl = -0.55f * up;
    p->ears = 1.02f - 0.30f * up - 0.10f * bump(t, T_L8 + 0.02f, 0.2f); p->sq = 1 - 0.04f * bump(t, T_L9, 0.24f) - 0.03f * up; p->blink = bump(t, 24.40f, 0.11f) + bump(t, 25.16f, 0.12f) + bump(t, T_L9 + 0.05f, 0.11f); p->pawL = p->pawR = PW_HOLD; const float w = seg(t, 24.52f, 24.70f); rig_contact(p, 0, x - 6.9f, y - 5.0f, w, 1); rig_contact(p, 1, x + 6.9f, y - 4.6f, w, -1);
}
SHOT(j_egg, {
    CUT NOW = ta; wd_cam(6.5f, -15.5f, 2.1f); rig_lod = 1; sky_of(ta); for (int k = 0; k < 3; k++) { int i = BACK[k]; floor_shadow(GN_X[i], gn_y(i) + 0.6f, 7); } floor_shadow(RX_S, RY + 0.2f, 8); fg_light(HL_THINGS, lamps, at_the_back, 0); hang_string(ta);
    hl_begin(); for (int k = 0; k < 3; k++) gn_faces(still_pose, ta, BACK[k], BACK[k] + 1); rig_shadow = 0; fg_light(HL_FACES, lamps, at_the_back, 1);
    hl_begin(); const int up = held(ta) > 0.30f; Skin u = sk_sunny(); u.s = 0.88f; if (!up) sp_basket(bk_x(ta), bk_y(ta), 0.80f, ta, 0, 0.3f, 1); rig_play(&u, sunny_egg, NULL, ta * 30, NULL); if (up) { sp_basket(bk_x(ta), bk_y(ta), 0.80f, ta, 0.06f * k_spring(ta * 30, 25.16f * 30, 1, 0.6f, 0.12f), lerp(0.3f, 1, seg(ta, 25.10f, 25.34f)), 0); rig_grip(0, 1.45f, 1.5f); rig_grip(1, 1.65f, 1.5f); } fg_light(HL_FACES, lamps, from_the_stage, 1);
    hl_begin(); for (int k = 0; k < 5; k++) gn_faces(still_pose, ta, FRONT[k], FRONT[k] + 1); rig_shadow = 0; fg_light(HL_FACES, lamps, from_the_stage, 1); rig_lod = -1;
})

/* ================================================================ eight: one light in the whole park */
static void heads_dark(float t, float y, float s) { hl_begin(); heads(t, y, s, 1); hl_shape(P2(PAINT_JET, 0), P2(PAINT_NAVY, 1), gl_x, gl_y, 1.35f, PAL_RAMP(RAMP_VAPE, 5), PAL_RAMP(RAMP_VAPE, 3)); }
static void one_light(float t, float cx, float cy, float z, float look, float jaw) {
    Bones b; stage_now(t, cx, cy, z); bones_lantern(t * 30, &b, look); b.jaw = jaw; with_bones(&b, t, glow_at(t));
}
SHOT(k_one, { CUT gl_wide = 1.75f; one_light(ta, -24, -29, 1.3f, 0.85f, 0); gl_wide = 1; heads_dark(ta, 34, 1.5f); rig_lod = -1; })
/* everything bobs. Only the skull turns: 26 frames, and it is not in time with anything */
SHOT(l_clack, {
    CUT const float u = k_hold((ta - T_TURN) * 30, 2) / 26, o = u < 0 ? 0 : u > 1 ? 1 : u, lk = lerp(0.85f, 0, o * o * (3 - 2 * o)), jaw = 0.85f * k_ease(ta, T_JAW - 0.10f, T_JAW + 0.06f) * (1 - seg(ta, 29.90f, 29.97f));
    one_light(ta, BX + 1, -40.5f, 3.6f, lk, jaw); rig_lod = -1; fa_caption("...Clack.", ta, T_JAW, 1);
})

/* ================================================================ the sound */
static double T_CUT = 1e9;                                               /* nothing rings on over this moment */
static void nt(double t, double len, int m, int wave, float v) { if (t + len > T_CUT) len = T_CUT - t; if (len > 0.004 && v > 0.0005f) tk_note(t, len, m, wave, v); }
static void sl(double t, double len, int a, int b, int wave, float v) { if (t + len > T_CUT) { b = a + (int)((b - a) * (T_CUT - t) / len); len = T_CUT - t; } if (len > 0.004 && v > 0.0005f) tk_slide(t, len, a, b, wave, v); }
static void rib(double t, int m, float len, float v) { static const float L[4] = { 0.22f, 0.46f, 0.72f, 1 }, V[4] = { 0.40f, 0.28f, 0.20f, 0.14f }; for (int k = 0; k < 4; k++) nt(t, len * L[k], m, TKV_SINE, 0.34f * v * V[k]); nt(t, 0.10, m + 12, TKV_TRI, 0.085f * v); nt(t, 0.05, m + 24, TKV_SINE, 0.04f * v); nt(t, 0.010, 106, TKV_NOISE, 0.07f * v); }
static int rib_note(char c) { return c == '1' ? 74 : c == '2' ? 76 : c == '3' ? 79 : c == '4' ? 81 : c == '6' ? 84 : 0; }
/* how loud his playing is, wherever we are */
static float from_here(double t) { return t < 3.2 ? 1 : t < 7.2 ? 0.60f : t < T_STILL ? 0.34f : t < 13.2 ? 0 : t < 15.4 ? 0.15f : t < 17.1 ? 0.20f : t < 18.6 ? 0 : t < T_AWAY ? 0.16f : t < 20.9 ? 0.16f + 0.22f * (float)((t - T_AWAY) / 1.28) : 1; }
static float wall_level(double t) { return t < T_STILL ? 1 : t < 13.2 ? 0.45f : t < 17.1 ? 0.80f : t < 18.6 ? 0.60f : t < 20.9 ? 0.80f : 1; }
static void low(double t, double len, int m, float v) { nt(t, len, m, TKV_SAW, 0.040f * v); nt(t, len, m, TKV_TRI, 0.20f * v); nt(t + 0.03, len - 0.03, m + 12, TKV_CHORAL_OO, 0.085f * v); }
static void air(double t0, double t1, float a, float b, int hi) { for (int k = 0; t0 + k * 0.05 < t1; k++) { const uint32_t h = tk_hash(k * 53u + (uint32_t)(t0 * 70)); const float u = (float)(k * 0.05 / (t1 - t0)); nt(t0 + k * 0.05, 0.075, hi + h % 6, TKV_NOISE, (a + (b - a) * u) * (0.75f + (h >> 7) % 50 * 0.01f)); } }
static void pff(double t, float v) { sl(t, 0.16, 102, 82, TKV_NOISE, 0.17f * v); sl(t, 0.07, 60, 45, TKV_SINE, 0.16f * v); nt(t + 0.15, 0.10, 84, TKV_NOISE, 0.05f * v); }
static void tik(double t, float v) { nt(t, 0.030, 100, TKV_SINE, 0.20f * v); nt(t, 0.012, 112, TKV_NOISE, 0.14f * v); nt(t + 0.012, 0.022, 88, TKV_TRI, 0.10f * v); }
/* come and PLAY with us: one breath of it. up = how high this throat is, v = how near */
static void throat(double t, int up, float v) {
    const double a = t + SY[0][0], b = t + SY[1][0], c = t + SY[2][0], d = t + SY[3][0], e = t + SY[4][0];
    nt(a, 0.030, 104 + up, TKV_NOISE, 0.13f * v); sl(a + 0.03, 0.15, 86 + up, 80 + up, TKV_NOISE, 0.11f * v); sl(a + 0.03, 0.20, 45 + up / 2, 44 + up / 2, TKV_CHORAL_AH, 0.10f * v);
    sl(b, 0.15, 90 + up, 82 + up, TKV_NOISE, 0.08f * v); sl(b, 0.18, 44 + up / 2, 44 + up / 2, TKV_CHORAL_AH, 0.08f * v);
    nt(c, 0.022, 76 + up, TKV_NOISE, 0.26f * v); nt(c, 0.03, 100 + up, TKV_NOISE, 0.10f * v); sl(c + 0.04, 0.30, 79 + up, 92 + up, TKV_NOISE, 0.13f * v); sl(c + 0.30, 0.42, 92 + up, 101 + up, TKV_NOISE, 0.12f * v); sl(c + 0.70, 0.30, 101 + up, 104 + up, TKV_NOISE, 0.06f * v); sl(c + 0.03, 0.52, 47 + up / 2, 52 + up / 2, TKV_CHORAL_AH, 0.16f * v); sl(c + 0.50, 0.46, 52 + up / 2, 50 + up / 2, TKV_CHORAL_EE, 0.13f * v);
    sl(d, 0.12, 80 + up, 94 + up, TKV_NOISE, 0.09f * v); nt(d + 0.11, 0.10, 108, TKV_NOISE, 0.05f * v); sl(d, 0.18, 46 + up / 2, 45 + up / 2, TKV_CHORAL_EE, 0.08f * v);
    sl(e, 0.16, 86 + up, 82 + up, TKV_NOISE, 0.11f * v); sl(e, 0.20, 45 + up / 2, 43 + up / 2, TKV_CHORAL_AH, 0.11f * v); nt(e + 0.15, 0.20, 117, TKV_NOISE, 0.075f * v); nt(e + 0.30, 0.20, 118, TKV_NOISE, 0.045f * v); nt(e + 0.46, 0.20, 119, TKV_NOISE, 0.022f * v);
}
void tk_music(void) {
    /* he plays, and he plays, alone */
    for (int i = 0; ; i++) { const double t = T_ONE + i * BT / 2; if (t >= T_BEND - 0.05) break; const int m = rib_note(HOOK[i & 15]); const float v = from_here(t); T_CUT = t < 3.2 ? 1e9 : t < T_STILL ? T_STILL : t < 17.1 ? 17.1 : 1e9; if (m && v > 0) rib(t, m, v < 0.5f ? 0.34f : 0.62f, v); }
    /* the WALL, one note to his bar: E, F, E, B flat. Nobody has heard it before tonight */
    static const int WALL[4] = { 40, 41, 40, 46 }; for (int n = 1; n < 13; n++) { const double t = T_ONE + n * 4 * BT; if (t > T_STILL && t < T_VOICE) continue; T_CUT = t < T_STILL ? T_STILL : t < 17.1 ? 17.1 : 1e9; low(t, 4 * BT - 0.02, WALL[(n - 1) & 3], (n == 1 ? 0.6f : 1) * wall_level(t)); } T_CUT = 1e9;
    /* the fog: as if somebody had opened an ice box */
    T_CUT = T_STILL; for (int g = 0; g < 7; g++) sl(T_GLOW + 0.05 * g, 0.30, 92 + g, 78 + g, TKV_NOISE, 0.035f); air(T_GLOW + 0.2, 3.2, 0.012f, 0.050f, 108); air(3.2, T_STILL, 0.018f, 0.040f, 106);
    for (int k = 0; k < 7; k++) pff(T_P[k], 1.35f + 0.08f * k);
    for (int k = 0; k < 4; k++) tik(T_E[k], k ? 1.45f : 1.8f);
    /* forty frames of nothing at all. Then it speaks, with everybody it has */
    T_CUT = 1e9; throat(0, 0, 2.0f); throat(0.035, -5, 1.7f); throat(0.020, 7, 1.0f); throat(0.055, 3, 0.9f);
    throat(0.2667, 12, 0.70f); for (int k = 0; k < 5; k++) nt(0.2667 + SY[k][0], 0.035, 97 + (k * 5) % 7, TKV_SQ12, 0.040f);      /* Clinker, late, and always with something in its teeth */
    for (int q = 0; q < 2; q++) { sl(T_US + 0.02 * q, 0.15, 98 + q * 3, 95 + q * 3, TKV_NOISE, 0.20f); sl(T_US + 0.02 * q, 0.17, 74, 72, TKV_CHORAL_AH, 0.22f); } nt(T_US + 0.14, 0.14, 121, TKV_NOISE, 0.13f); nt(T_US + 0.26, 0.13, 121, TKV_NOISE, 0.06f);
    air(T_VOICE, 13.2, 0.012f, 0.020f, 104);
    /* the tent, and FREE HUGS */
    T_CUT = 17.1; air(13.2, 15.4, 0.018f, 0.034f, 106); for (int k = 0; k < 4; k++) nt(13.55 + k * 0.47, 0.030, 92 + k % 3, TKV_NOISE, 0.030f);      /* paper, moving on a string */
    nt(15.44, 0.05, 78, TKV_NOISE, 0.05f); nt(T_HEARS - 0.02, 0.04, 70, TKV_NOISE, 0.06f); air(15.6, 17.1, 0.010f, 0.024f, 102); sl(16.35, 0.74, 52, 64, TKV_CHORAL_OO, 0.050f);
    T_CUT = T_AGAIN; { static const int CH[5] = { 40, 52, 59, 64, 67 }; for (int k = 0; k < 5; k++) nt(T_THEN, 0.14, CH[k], k ? TKV_CHORAL_AH : TKV_TRI, k ? 0.17f : 0.24f); nt(T_THEN, 0.14, 88, TKV_NOISE, 0.09f); }
    T_CUT = 1e9; for (int k = 0; k < 41; k++) { const uint32_t h = tk_hash(k * 71u + 5); nt(T_AGAIN + k / 30.0, 0.014, 98 + h % 9, TKV_NOISE, 0.040f + (h >> 9) % 30 * 0.001f); }      /* his sleeves */
    /* at the ropes */
    T_CUT = 20.9; air(18.6, T_AWAY, 0.045f, 0.030f, 106); sl(T_ROPE + 0.10, 0.20, 57, 60, TKV_SQ12, 0.030f); sl(T_ROPE + 0.34, 0.26, 60, 58, TKV_SQ12, 0.022f); nt(T_ROPE + 0.10, 0.06, 66, TKV_TRI, 0.12f); tik(T_AWAY - 0.15, 0.45f); air(T_AWAY, 20.9, 0.030f, 0.052f, 104); sl(T_AWAY + 0.1, 1.1, 80, 92, TKV_NOISE, 0.045f);
    /* and in */
    T_CUT = T_FW - 0.10; air(20.9, T_STR, 0.030f, 0.062f, 104); sl(21.6, 1.0, 74, 88, TKV_NOISE, 0.060f);
    rib(T_BEND, 84, 0.16f, 1); { static const float V[4] = { 0.20f, 0.13f, 0.08f, 0.05f }; for (int k = 0; k < 4; k++) { sl(T_BEND + 0.03, 0.4033, 84, 82, TKV_SINE, V[k] * 0.72f); nt(T_BEND + 0.4333, 0.14 + 0.13 * k, 82, TKV_SINE, V[3 - k] * 1.05f); } sl(T_BEND + 0.03, 0.4033, 96, 94, TKV_TRI, 0.045f); nt(T_BEND + 0.4333, 0.34, 94, TKV_TRI, 0.030f); }
    { static const int EEG[3] = { 64, 64, 67 }; for (int k = 0; k < 3; k++) { const double t = T_ONE + 52 * BT + k * BT / 4; rib(t, EEG[k], 0.30f, 0.9f); nt(t, 0.09, EEG[k] - 24, TKV_SAW, 0.12f); nt(t, 0.10, EEG[k] - 24, TKV_TRI, 0.26f); } }
    sl(T_STR, 0.40, 72, 104, TKV_NOISE, 0.17f); sl(T_STR, 0.40, 45, 69, TKV_SINE, 0.13f); sl(T_STR, 0.40, 57, 70, TKV_CHORAL_AH, 0.09f);      /* he breathes in. He has never done that before */
    T_CUT = 1e9; tk_kick(T_FW, 1.0f); sl(T_FW, 0.42, 50, 27, TKV_SINE, 0.80f); sl(T_FW, 0.30, 46, 28, TKV_SAW, 0.28f); sl(T_FW, 0.13, 104, 70, TKV_NOISE, 0.62f); sl(T_FW + 0.10, 0.42, 82, 52, TKV_NOISE, 0.22f); for (int k = 0; k < 7; k++) nt(T_FW + 0.02 + k * 0.012, 0.05, 90 + k * 2, TKV_NOISE, 0.05f);
    /* the lantern hums, and the ribs play by themselves, far down */
    T_CUT = 29.965; for (int k = 0; k < 26; k++) { const double t = 23.5 + k * 0.25; const float v = (k < 4 ? 0.25f * (k + 1) : 1) * (t < 24.3 ? 1 : t < 25.9 ? 0.62f : t < 27.3 ? 0.80f : 1.05f); nt(t, 0.265, 40, TKV_TRI, 0.090f * v); nt(t, 0.265, 52, TKV_CHORAL_OO, 0.060f * v); nt(t, 0.265, 59, TKV_CHORAL_OO, 0.034f * v); nt(t, 0.265, 64 + (k % 7 == 3), TKV_SINE, 0.012f * v); }
    { static const int N[6] = { 0, 42, 40, 43, 45, 46 }; for (int i = 6; ; i++) { const double t = T_ONE + 52 * BT + i * BT / 4; if (t >= 29.9) break; if (t < 23.45 || RIFF[i & 15] < 0) continue; const float v = t < 24.3 ? 0.9f : t < 25.9 ? 0.5f : t < 27.3 ? 0.7f : 1; nt(t, 0.095, N[RIFF[i & 15]], TKV_TRI, 0.17f * v); nt(t, 0.07, N[RIFF[i & 15]] + 24, TKV_SINE, 0.060f * v); nt(t, 0.008, 100, TKV_NOISE, 0.022f * v); } }
    /* wicker, a tea towel, and the last two */
    for (int k = 0; k < 9; k++) { const uint32_t h = tk_hash(k * 37u + 11); nt(24.56 + k * 0.062, 0.026, 84 + h % 12, TKV_NOISE, 0.060f); } nt(25.14, 0.05, 70, TKV_NOISE, 0.10f); for (int k = 0; k < 4; k++) nt(25.18 + k * 0.045, 0.04, 78 + k * 2, TKV_NOISE, 0.045f);
    pff(T_L8, 1.5f); pff(T_L9, 1.7f);
    /* only the skull turns: dry, a notch at a time */
    for (int k = 0; k < 9; k++) { const double t = T_TURN + 0.03 + k * 0.094; nt(t, 0.016, 74 + (k * 5) % 6, TKV_NOISE, 0.16f); nt(t, 0.022, 62 + (k * 3) % 5, TKV_TRI, 0.15f); } sl(T_JAW - 0.08, 0.13, 55, 62, TKV_SQ12, 0.030f); nt(T_JAW - 0.06, 0.02, 80, TKV_NOISE, 0.10f);
}

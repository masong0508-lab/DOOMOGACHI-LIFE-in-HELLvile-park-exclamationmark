/* sc31.c - SC31 (2-02) EXT. BANDSTAND - CONTINUOUS, 33 s. The skull turns over the crowd one pixel at a time. Where it looks, it is a little red,
 * and where it is red nobody breathes: every one of them had a small cloud at the mouth, and one after the other there is none.
 * In Sunny's arms a tea towel twitches. Once. Then it comes to the cake table, and Nana's arm does what it has done all its life: it cuts a slice and
 * holds it out. The rest of Nana has not moved. The ribs stop in the middle of a bar. "Six. Needs salt." "Four. Too pink." "Two."
 * Then one note comes back, and another, and every one of them makes every eye a little wider.
 * South is screen right when we look at the stage, and screen left when we look from it. No child is in a picture here. */
#include "fair_acting.h"
#include "gate_set.h"
#include "held_set.h"
#define F(n) ((n) / 30.0)
#define SHOTS(X) X(a_turn, F(77)) X(b_breath, F(129)) X(c_towel, F(51)) X(d_reach, F(103)) X(e_offer, F(87)) X(f_six, F(39)) X(g_salt, F(42)) X(h_shk, F(57)) X(i_four, F(42)) X(j_speech, F(103)) X(k_beat, F(84)) X(l_note, F(56)) X(m_eyes, F(60)) X(n_table, F(24)) X(o_swell, F(36))
#include "scene_tl.h"
#define BEAT(n) ((n) * LN_BT)
#define T_TWITCH BEAT(18)
#define T_CUT 10.70f                     /* Nana's arm */
#define T_PIE 12.43f
#define T_OFF (14 + 3 / 21.0f)           /* beat 33: the ribs stop. There are four more sixteenths in that bar, and nobody hears them */
#define T_SIX 15.10f
#define T_SALT 16.20f
#define T_SHK 18.00f
#define T_FOUR 19.50f
#define T_PINK 20.05f
#define T_TWO 22.10f
#define T_SIX2 25.20f
#define T_BACK 27.1333f                  /* the first note back */
#define T_SWELL 32.50f
#define CUT pa_reset(); rig_shadow = 0;

/* the notes that come back: each one a little sooner than the one before, until it is the RIFF again. rest = the places where the RIFF has none */
static const signed char BACK[13] = { 2, 2, 3, 2, 2, 5, 2, 2, 4, 2, 2, 3, 1 };
static float note_at(int n) { float t = T_BACK, g = 0.90f; for (int i = 0; i < n; i++) { t += g; g *= 0.835f; if (g < 0.1071f) g = 0.1071f; } return t; }
static int notes_by(float t) { int n = 0; while (n < 40 && note_at(n) <= t) n++; return n; }
static float six_at(float t) { return t / (LN_BT / 4); }
static float riff_at(float t) { float v = 0; if (t < T_OFF) { const float s = six_at(t); for (int k = 0; k < 4; k++) { const int i = (int)floorf(s) - k; if (i < 0) break; if (LN_RIFF[i & 15] >= 0) { const float w = expf(-(s - i) * 0.75f) * (i % 4 == 0 ? 1 : 0.62f); if (w > v) v = w; } } } else if (t >= T_BACK) { const int n = notes_by(t); if (n) v = expf(-(t - note_at(n - 1)) * 4.0f) * 1.1f; } return v; }
/* the verdicts are said by the ribs too */
static const float SAID[7] = { T_SIX, T_SALT, T_SALT + 0.20f, T_FOUR, T_PINK, T_PINK + 0.20f, T_TWO };
static float says(float t) { return ln_pulse(t, SAID, 7, 0.34f); }
static float glow(float t) { return ln_flick(t) * (0.80f + 0.16f * riff_at(t) + 0.55f * says(t)) * (1 + 0.55f * seg(t, T_SWELL, T_SWELL + 10 / 30.0f)); }

/* ================================================================ him */
static void rings_now(Bones *b, float t) {
    if (t < T_OFF) { ln_rings(b, six_at(t), 0.8f); return; }
    const int n = notes_by(t); for (int k = 0; k < 4 && n - 1 - k >= 0; k++) { const int r = BACK[(n - 1 - k) % 13]; const float v = expf(-(t - note_at(n - 1 - k)) * 3.4f); if (v > b->ring[r]) b->ring[r] = v; }
}
static void him(float t, float cx, float cy, float z, float look, float tilt, float gx, float gy) {
    Bones b; const float sw = k_ease(t, T_SWELL, T_SWELL + 10 / 30.0f); for (int i = 0; i < 7; i++) ln_burn[i] = 0; ln_stage(HD_STOP, cx, cy, z, 0, 0); ln_held(&b, t, look, t < T_OFF || t > T_BACK ? 1 : 0.35f); b.skull_tilt = tilt; rings_now(&b, t);
    b.rib_gap += 0.16f * says(t) + 0.16f * sw; b.swell = sw; b.squash = 1 + 0.045f * sw; b.skull_dy -= 1.1f * sw; if (sw >= 1) b.rib_dx += ((int)floorf(t * 30 + 0.01f) & 1) ? 0.35f : -0.35f; ln_says = SAID; ln_says_n = 7; ln_says_t = t; ln_bones(&b, glow(t)); ln_says = NULL; ln_smoke(&b, t, 1 + 0.5f * sw); ln_coals(&b, 1, 1, gx, gy);
}
/* one pixel at a time: to the far end of the crowd first, and then all the way across it */
static float look_at(float t) { const float f = t * 30; if (f < 34) return -k_hold(f - 10, 3) / 24 > 0 ? 0 : fmaxf(-1, -k_hold(fmaxf(0, f - 10), 3) / 24); if (f < 46) return -1; return lerp(-1, 1, seg(k_hold(f - 46, 4), 0, 314)); }
SHOT(a_turn, { CUT const float lk = look_at(ta), a = f < 4 ? 0.085f : f < 7 ? 0.045f : f < 10 ? 0.015f : 0; him(ta, LN_X + 1.0f, -46, 5.2f, lk, a, lk, 0.45f); rig_lod = -1; })

/* ================================================================ the town */
static float gaze_x(float t) { return lerp(99, -78, seg(k_hold((t - BEAT(6)) * 30, 2) / 30, 0, BEAT(14))); }      /* from the far end to the cake */
static float stops(int i) { return BEAT(6) + (99 - GN_X[i] - 7) / 177 * BEAT(14); }
static float clouds_per(int i) { return 1.45f + 0.09f * ((i * 5) % 4); }
static float first_cloud(int i) { return -0.35f * ((i * 7) % 5); }
static void breathing(float t) { for (int i = 0; i < GN_N; i++) { const float s = stops(i), u = t < s ? t : s, c = sinf((u - first_cloud(i)) / clouds_per(i) * 6.2832f); hd_chest[i] = t < s ? c : lerp(c, 0.9f, k_ease(t, s, s + 0.12f)); hd_wide[i] = 0.28f * k_ease(t, s, s + 0.10f); if (t > T_BACK) hd_wide[i] = fminf(1, 0.28f + 0.085f * notes_by(t)); } }
static float NOW;
#define SX HD_SX
#define SY HD_SY
static float twitch(float t) { const float a = (t - T_TWITCH) * 30; return a < 0 ? 0 : a < 1 ? 0.6f : a < 3 ? 1 : a < 4 ? -0.5f : a < 6 ? -0.2f : a < 7 ? 0.15f : 0; }
static void sunny_pose(float f, Pose *p, void *ctx) {
    (void)ctx; const float t = f / 30, held = k_ease(t, 5.2f, 5.35f), br = sinf(t * 2.2f) * (1 - held) + 0.5f * held, by = SY - 6.4f, w = t > T_BACK ? seg(notes_by(t), 0, 10) : 0, after = k_ease(t, T_TWITCH - 0.5f, T_TWITCH - 0.2f); pose_rest(p, SX, SY - 1); p->plant = 1; p->lean = -0.02f; act_focus(p, 0.05f - 0.34f * after, 0.16f - 0.75f * after, -0.16f, 1); p->head_dy = -0.3f + 0.25f * br; p->head_tilt = 0.05f - 0.04f * after; p->eyes = EY_DOT; p->pupil = -0.10f - 0.35f * held - 0.3f * w; p->mshape = MO_FLAT; p->browL = p->browR = 0.35f + 0.30f * held + 0.2f * w; p->scowl = -0.40f;
    p->ears = 0.78f + 0.03f * br + 0.08f * held; p->sq = 0.975f + 0.014f * br; p->blink = k_pulse(t, 8.15f, 0.12f); p->pawL = p->pawR = PW_HOLD; rig_contact(p, 0, SX + 0.3f - 6.9f, by - 5.0f, 1, 1); rig_contact(p, 1, SX + 0.3f + 6.9f, by - 4.6f, 1, -1);
}
static void sunny(void) { Skin u = sk_sunny(); u.s = 0.88f; rig_shadow = 0; rig_play(&u, sunny_pose, NULL, NOW * 30, NULL); sp_basket(SX + 0.3f, SY - 6.4f, 0.80f, HD_STOP, 0.9f * twitch(NOW), 1, 0); rig_grip(0, 1.45f, 1.5f); rig_grip(1, 1.65f, 1.5f); }
static void the_town(float t, float cx, float cy, float z) { NOW = t; hd_slice = 1; breathing(t); hd_k = 0.52f + 0.40f * riff_at(t); hd_town(cx, cy, z, sunny); for (int i = 0; i < GN_N; i++) hd_mist(i, t, first_cloud(i), clouds_per(i), stops(i) - 0.1f); ln_gaze(gaze_x(t), 11, 15, t < BEAT(20) ? 1 : 0); }
SHOT(b_breath, { CUT the_town(ta, lerp(52, -27, k_ease(ta, BEAT(6) - 0.4f, BEAT(16) + 0.5f)), -10, 2.1f); rig_lod = -1; })
SHOT(c_towel, { CUT the_town(ta, -6, 6.5f, 4.4f); rig_lod = -1; })

/* ================================================================ the table */
#define NX 21.0f
#define MX 58.5f
#define FY 7.0f
/* Nana's arm cuts a slice and holds it out. It has done that for seventy years, and it asks nobody */
static float cut_at(float t) { return seg(t, T_CUT, T_CUT + 0.20f); }
static float lift(float t) { return k_back(t, T_CUT + 0.30f, T_CUT + 0.62f, 1.3f); }
static float droop(float t) { return k_ease(t, T_SALT + 0.40f, T_SALT + 0.47f); }
static float nearer(float t) { return k_ease(t, T_SIX2 - 0.35f, T_SIX2 + 0.05f); }
static void slice_at(float t, float *x, float *y) { const float c = cut_at(t), l = lift(t), n = nearer(t), tr = 0.14f * sinf(t * 23) * (l > 0.9f); *x = lerp(lerp(17.5f, 19.5f, c), lerp(8.6f, 15.5f, n), l); *y = lerp(lerp(-5.0f, -2.0f, c), lerp(-14.6f + 0.55f * droop(t), -7.0f, n), l) + tr; }
static const float PIE[3] = { T_PIE + 0.05f, T_PIE + 0.52f, T_PIE + 0.82f }, BEATS[4] = { T_SIX2 + 0.03f, T_SIX2 + 0.50f, T_SIX2 + 0.72f, T_SIX2 + 0.92f };      /* ...Pie, sweet pea? ...Six. Beat your speech */
static void nana_pose(float f, Pose *p, void *ctx) {
    (void)ctx; const float t = f / 30, salt = k_ease(t, T_SALT + 0.05f, T_SALT + 0.30f), side = k_ease(t, 24.45f, 24.62f), own = k_ease(t, 24.92f, 25.08f), back = k_ease(t, 26.45f, 26.70f), w = t > T_BACK ? seg(notes_by(t), 0, 12) : 0; float x, y;
    pose_rest(p, NX, FY); p->plant = 1; p->lean = -0.03f - 0.04f * lift(t); p->turn = -0.42f + 1.05f * (side - own) + 0.15f * own * (1 - back); act_focus(p, lerp(lerp(-0.34f, 0.85f, side - own), -0.20f, own * (1 - back)), lerp(lerp(-0.92f, 1.0f, side - own), -0.45f, own * (1 - back)), lerp(lerp(-0.30f, 0.30f, side - own), 0.75f, own * (1 - back)), 1); p->head_tilt = 0.06f * (side - own) - 0.08f * own * (1 - back);
    p->eyes = EY_DOT; p->pupil = -0.35f - 0.25f * w; p->browL = 0.62f - 0.80f * salt + 0.55f * own + 0.3f * w; p->browR = 0.62f - 0.50f * salt + 0.20f * own + 0.5f * w; p->scowl = -0.60f + 1.25f * salt * (1 - own) + 0.25f * own; p->mshape = MO_FLAT; if (w > 0.45f) { p->eyes = EY_WIDE; p->pupil = -0.3f; p->browL = p->browR = 0.9f; }
    const float say = ln_pulse(t, PIE, 3, 0.30f), say2 = ln_pulse(t, BEATS, 4, 0.24f); if (say > 0.02f) { p->mshape = MO_SAY; p->mouth = 0.75f * say; p->say = say > 0.5f ? SAY_WIDE : SAY_SMALL; } else if (t > T_PIE + 1.15f && t < T_SALT + 0.1f) { p->mshape = MO_SMILE; p->smile = 0.35f; p->mouth = 0.1f; } else if (salt > 0.3f && t < 24.5f) { p->mshape = MO_O; p->mouth = 0.35f; } if (say2 > 0.02f) { p->mshape = MO_SAY; p->mouth = 0.60f * say2; p->say = say2 > 0.5f ? SAY_WIDE : SAY_SMALL; } else if (t > T_SIX2 + 1.2f && w < 0.45f) { p->mshape = MO_CAT; p->smile = 0.6f; }
    p->sq = 1 + 0.006f * sinf(t * 2.0f) * (t < T_OFF ? 0 : 1); p->blink = k_pulse(t, 13.75f, 0.13f) + k_pulse(t, T_SALT + 0.02f, 0.10f) + k_pulse(t, 24.90f, 0.12f); slice_at(t, &x, &y); p->pawL = PW_HOLD; rig_contact(p, 0, x + 4.6f, y + 1.5f, 1, 1); p->pawR = PW_MITT; rig_contact(p, 1, NX + 5.4f, -3.6f, 1, -1);
}
static void wedge(float x, float y, float s, float a, float sag) {       /* a slice of cherry pie on a server. sag = its point has given up */
    const float c = cosf(a) * s, d = sinf(a) * s;
#define AT(u, v) x + (u) * c - (v) * d, y + (u) * d + (v) * c
    wd_line(AT(2.0f, 1.3f), AT(6.2f, 1.7f), 1.0f * s, FS_INK); wd_line(AT(2.0f, 1.3f), AT(6.0f, 1.7f), 0.55f * s, PAL_PAINT(PAINT_CHOCOLATE, 2)); wd_quad(AT(-4.4f, 0.9f), AT(2.3f, 0.6f), AT(2.3f, 1.7f), AT(-4.0f, 1.8f), PAL_GRAY_L, FS_INK);
    wd_tri(AT(-5.9f, -0.2f + sag), AT(2.5f, -3.6f), AT(2.5f, 1.1f), FS_INK); wd_tri(AT(-5.0f, -0.1f + sag), AT(2.2f, -2.9f), AT(2.2f, 0.9f), PAL_PAINT(PAINT_CHERRY, 1)); wd_tri(AT(-5.6f, -0.5f + sag), AT(1.9f, -4.1f), AT(2.3f, -2.2f), PAL_PAINT(PAINT_CARAMEL, 2)); wd_line(AT(-5.5f, -0.3f + sag), AT(2.1f, -2.6f), 0.5f * s, PAL_PAINT(PAINT_CARAMEL, 1));
    wd_blob_ol(AT(2.4f, -2.7f), 1.35f * s, 1.55f * s, a, PAL_PAINT(PAINT_CARAMEL, 2), FS_INK, WB_OUT | WB_SHADE); wd_blob(AT(-1.0f, 0.15f + 0.3f * sag), 0.62f * s, 0.55f * s, 0, PAL_PAINT(PAINT_CHERRY, 2), 0); wd_blob(AT(0.9f, -0.2f), 0.55f * s, 0.5f * s, 0, PAL_PAINT(PAINT_CHERRY, 2), 0);
#undef AT
}
static void nana(float t) {
    Skin u = sk_nana(); u.s = 1.0f; rig_shadow = 0; rig_play(&u, nana_pose, NULL, t * 30, NULL); float x, y; slice_at(t, &x, &y);
    if (t < T_CUT + 0.28f) { const float c = cut_at(t); wd_line(x + 4.6f, y + 1.5f, x + 0.5f, y + 2.6f + c, 1.0f, FS_INK); wd_line(x + 4.6f, y + 1.5f, x + 0.5f, y + 2.6f + c, 0.5f, PAL_GRAY_L); } else wedge(x, y, 1.0f, -0.10f + 0.09f * droop(t), 0.9f * droop(t)); rig_grip(0, 2.9f, 1.1f);
}

/* the Mayor. First the clipboard, then the cupcake, then the speech */
#define T_SNATCH 17.667f
#define T_DROP 21.10f
#define T_PAGES 21.35f
#define T_LOW 22.60f
static float cup_up(float t) { return k_ease(t, T_SNATCH, T_SNATCH + 0.16f); }
static float cup_out(float t) { return k_back(t, T_SHK + 0.72f, T_SHK + 0.95f, 1.4f); }
static float pages_up(float t) { return k_back(t, T_PAGES, T_PAGES + 0.17f, 1.5f); }
static float pages_low(float t) { const float u = seg(t, T_LOW, 24.25f); return u * u * (3 - 2 * u); }
static void cup_at(float t, float *x, float *y) { const float sh = t >= T_SHK - 0.05f && t < T_SHK + 0.60f ? 0.5f * sinf((t - T_SHK) * 31.4f) : 0, u = cup_up(t), o = cup_out(t); *x = lerp(lerp(LN_TX + 12.0f, MX - 10.0f, u), MX - 10.4f, o) + sh * 0.3f; *y = lerp(lerp(LN_TOP + 0.9f, -8.4f, u), -13.0f, o) + sh * 0.2f; }
static void pages_at(float t, float *x, float *y) { const float u = pages_up(t), l = pages_low(t); *x = lerp(MX + 1.0f, MX - 4.4f, u); *y = lerp(-6.0f, lerp(-19.0f, -2.0f, l), u); }
static void mayor_fn(float f, Mayor *m, void *ctx) {
    (void)ctx; const float t = f / 30, cu = cup_up(t) * (t < T_DROP), co = cup_out(t) * (t < T_DROP), pu = pages_up(t), lo = pages_low(t), two = k_ease(t, T_TWO + 0.10f, T_TWO + 0.40f), pink = k_ease(t, T_PINK, T_PINK + 0.25f) * (t < T_PAGES), w = t > T_BACK ? seg(notes_by(t), 0, 12) : 0; float x, y;
    mayor_default(m, MX, FY, 0.93f, 60); m->articulated = 1; m->flip = -1; m->front = 0.30f; m->flutter = 0; m->fan = 0.16f + 0.55f * co * (1 - pink) + 0.75f * pu * (1 - two) ; m->still = 1; m->lean = 0.05f * co + 0.04f * pu - 0.03f * lo; m->look_x = 0.75f; m->look_y = -0.30f; m->brow_up = 0.55f;
    m->expr = MX_BLANK; if (t > T_SNATCH - 0.05f) m->expr = MX_SHOCK; if (t > T_SHK) m->expr = MX_FIXED; if (co > 0.3f) m->expr = MX_HAPPY; if (pink > 0.3f) { m->expr = MX_GUILTY; m->look_x = 0.25f; m->look_y = 0.75f; } if (t > T_DROP) { m->expr = MX_FIXED; m->look_x = 0.75f; m->look_y = -0.3f; } if (pu > 0.4f) m->expr = MX_HAPPY; if (two > 0.3f) { m->expr = MX_FIXED; m->brow_up = 0.8f; } if (lo > 0.12f) { m->expr = MX_GUILTY; m->look_x = lerp(0.7f, 0.1f, lo); m->look_y = lerp(-0.2f, 0.8f, lo); m->head_dy = 0.9f * lo; m->head_tilt = -0.06f * lo; } if (w > 0.15f) { m->expr = MX_SHOCK; m->eye_pop = w; m->look_x = 0.8f; m->look_y = -0.35f; m->brow_up = 1; m->head_dy = 0.9f * (1 - w); }
    m->hat_stretch = 0.10f * k_pulse(t, T_SNATCH, 0.20f) + 0.18f * k_pulse(t, T_PAGES, 0.25f); m->squash = 1 + 0.05f * k_pulse(t, T_SNATCH, 0.18f) + 0.06f * k_pulse(t, T_PAGES, 0.22f) - 0.05f * lo; m->wattle = 0.35f * sinf(t * 26) * (t > T_SHK - 0.03f && t < T_SHK + 0.62f); m->sweat = k_ease(t, 14.4f, 14.7f) * (1 - 0.6f * co) * (t < T_TWO + 4);
    if (t < T_SNATCH) { mayor_near_hand(m, MX - 3.9f, -8.6f, NULL, NULL); mayor_far_hand(m, MX + 2.2f, -7.4f, NULL, NULL); }
    else if (t < T_DROP) { cup_at(t, &x, &y); mayor_near_hand(m, x + 2.1f, y - 1.2f, NULL, NULL); const float sh = t >= T_SHK - 0.10f && t < T_SHK + 0.62f ? 1 : 0, b = co; mayor_far_hand(m, lerp(sh > 0 ? x + 3.0f : MX + 3, x - 1.4f, b), lerp(sh > 0 ? y - 12.2f + 1.5f * fabsf(sinf((t - T_SHK) * 15.7f)) : -7, y + 0.2f, b), NULL, NULL); (void)cu; }
    else { pages_at(t, &x, &y); mayor_near_hand(m, x - 1.0f + 0.5f * (1 - pu), y + 9.0f, NULL, NULL); mayor_far_hand(m, x + 6.3f, y + 9.6f, NULL, NULL); }
}
static void clip(float x, float y, float s, float a) {                   /* his clipboard, clutched */
    const float c = cosf(a) * s, d = sinf(a) * s;
#define AT(u, v) x + (u) * c - (v) * d, y + (u) * d + (v) * c
    wd_quad(AT(-4.4f, -5.6f), AT(4.4f, -5.6f), AT(4.4f, 5.6f), AT(-4.4f, 5.6f), PAL_PAINT(PAINT_CARAMEL, 1), FS_INK); wd_quad(AT(-3.6f, -4.3f), AT(3.6f, -4.3f), AT(3.6f, 4.9f), AT(-3.6f, 4.9f), PAL_UI_CREAM, 0); wd_quad(AT(-1.6f, -6.3f), AT(1.6f, -6.3f), AT(1.6f, -4.7f), AT(-1.6f, -4.7f), PAL_PAINT(PAINT_SILVER, 1), FS_INK); for (int k = 0; k < 5; k++) wd_line(AT(-2.0f, -2.8f + 1.6f * k), AT(3.0f - (k % 3) * 0.8f, -2.8f + 1.6f * k), 0.35f * s, PAL_PAINT(PAINT_NAVY, 1));
#undef AT
}
static void speech(float x, float y, float t) {                          /* all three pages of it, title first */
    for (int k = 2; k > 0; k--) { const float a = (k == 1 ? 0.09f : -0.07f), c = cosf(a), d = sinf(a), X = x + (k == 1 ? 0.8f : -0.9f), Y = y - 0.5f * k;
#define AT(u, v) X + (u) * c - (v) * d, Y + (u) * d + (v) * c
        wd_quad(AT(-7.2f, -9.2f), AT(7.2f, -9.2f), AT(7.2f, 9.2f), AT(-7.2f, 9.2f), k == 1 ? PAL_PAINT(PAINT_BONE, 2) : PAL_PAINT(PAINT_BONE, 1), FS_INK);
#undef AT
    }
    wd_quad(x - 7.2f, y - 9.2f, x + 7.2f, y - 9.2f, x + 7.2f, y + 9.2f, x - 7.2f, y + 9.2f, PAL_UI_CREAM, FS_INK); const int X = (int)floorf(wd_sx(x) + 0.5f), Y = (int)floorf(wd_sy(y) + 0.5f); const uint8_t navy = PAL_PAINT(PAINT_NAVY, 1); (void)t;
    if (wd_z > 3) { const int q = (int)wd_z; tk_text(X - tk_text_w("WELCOME", 1) / 2, Y - 8 * q - 1, "WELCOME", navy, 1); tk_text(X - tk_text_w("SPEECH", 1) / 2, Y - 8 * q + 10, "SPEECH", navy, 1); for (int i = 0; i < 6; i++) for (int k = -6 * q; k < (i == 5 ? 0 : 6 * q - (i * 5) % 7); k++) { const uint32_t h = tk_hash((uint32_t)(i * 97 + (k + 200) / 4)); if ((k + 200) % 4 == 3 && h % 3 == 0) continue; tk_px(X + k, Y - 8 * q + 26 + i * (10 * q / 6) + (int)((h >> 4) % 3) - 1, navy); } }
    else { wd_rect(x - 4.4f, y - 7.2f, 8.8f, 1.8f, navy, 0); wd_rect(x - 3.6f, y - 4.6f, 7.2f, 1.5f, navy, 0); for (int i = 0; i < 5; i++) wd_line(x - 5.4f, y - 1.4f + 2.0f * i, x + 5.4f - (i * 3) % 4, y - 1.4f + 2.0f * i, 0.3f, PAL_PAINT(PAINT_SKY, 0)); }
}
static void shaker(float x, float y, float s, float a) {                 /* SPRINKLES. They are all small skulls */
    const float c = cosf(a) * s, d = sinf(a) * s;
#define AT(u, v) x + (u) * c - (v) * d, y + (u) * d + (v) * c
    wd_quad(AT(-1.9f, -3.4f), AT(1.9f, -3.4f), AT(1.9f, 1.8f), AT(-1.9f, 1.8f), PAL_PAINT(PAINT_SKY, 2), FS_INK); wd_quad(AT(-2.1f, 1.6f), AT(2.1f, 1.6f), AT(1.7f, 3.2f), AT(-1.7f, 3.2f), PAL_PAINT(PAINT_CHERRY, 1), FS_INK); wd_blob(AT(0, -1.0f), 1.15f * s, 1.05f * s, a, PAL_WHITE, 0); wd_quad(AT(-0.6f, -0.2f), AT(0.6f, -0.2f), AT(0.6f, 0.7f), AT(-0.6f, 0.7f), PAL_WHITE, 0); for (int e = -1; e <= 1; e += 2) wd_blob(AT(e * 0.45f, -1.0f), 0.28f * s, 0.32f * s, 0, FS_INK, 0);
#undef AT
}
static void mayor(float t) {
    Mayor m; mayor_play(mayor_fn, NULL, t * 30, &m); float x, y;
    if (t < T_SNATCH) { clip((mayor_hand_x[0] + mayor_hand_x[1]) * 0.5f - 0.3f, mayor_hand_y[1] - 0.6f, 0.86f, -0.05f); }
    else if (t < T_DROP) {
        cup_at(t, &x, &y); const float sh = t >= T_SHK - 0.10f && t < T_SHK + 0.62f ? 1 : 0; const int n = t < T_SHK ? 0 : (int)fminf(9, 3 + 3 * floorf((t - T_SHK) / 0.2f)); ln_cupcake(x, y + 2.0f, 1.06f, n);
        if (sh > 0) { shaker(mayor_hand_x[0] - 1.0f, mayor_hand_y[0] + 0.6f, 0.95f, 0.16f * sinf((t - T_SHK) * 31.4f)); for (int k = 0; k < 9; k++) { const float a = (t - T_SHK - (k / 3) * 0.2f - (k % 3) * 0.03f) / 0.16f; if (a <= 0 || a >= 1) continue; const float px = x + ((k * 7) % 5 - 2) * 0.8f, py = lerp(mayor_hand_y[0] + 4, y - 3.5f, a * a); wd_blob(px, py, 0.6f, 0.55f, 0, PAL_WHITE, 0); wd_rect(px - 0.3f, py + 0.3f, 0.6f, 0.45f, PAL_WHITE, 0); } }
    } else if (pages_up(t) > 0.05f) { pages_at(t, &x, &y); speech(x, y, t); }
}
static void cup_falls(float t) { float x, y; if (t < T_DROP || t > 24.3f) return; cup_at(T_DROP, &x, &y); const float a = t - T_DROP, g = y + 2.0f + 60 * a * a, fl = LN_TOP + 1.0f, land = sqrtf((fl - y - 2.0f) / 60); if (a < land) ln_cupcake(x - 3 * a, g, 1.06f, 9); else { x -= 3 * land; wd_blob_ol(x, fl - 1.0f, 3.9f, 1.5f, 0, PAL_PAINT(PAINT_BUBBLEGUM, 2), PAL_PAINT(PAINT_ROSE, 0), WB_OUT | WB_SHADE); wd_quad(x - 1.9f, fl - 4.6f, x + 1.9f, fl - 4.8f, x + 2.3f, fl - 1.4f, x - 2.2f, fl - 1.3f, PAL_PAINT(PAINT_SKY, 1), SP_INK); for (int k = 0; k < 4; k++) wd_blob(x - 2.9f + 1.9f * k, fl - 0.8f - 0.3f * (k & 1), 0.5f, 0.45f, 0, PAL_WHITE, 0); } }
static void table_pic(float t, float cx, float cy, float z, float gaze) {
    ln_tk = 0.82f + 0.14f * riff_at(t) + 0.30f * says(t); ln_foot(cx, cy, z); hl_begin(); nana(t); mayor(t); ln_lit(HL_FACES, 0.75f);
    hl_begin(); ln_table(HD_STOP, (TB_ALL & ~(t >= T_SNATCH ? TB_CUP1 : 0)) | (t >= T_CUT + 0.28f ? TB_CUT : 0), 0); cup_falls(t); ln_lit(HL_THINGS, 0.75f); if (gaze > -90) ln_gaze(gaze, 1, 15, 0.8f);
}
SHOT(d_reach, { CUT const float u = k_ease(ta, BEAT(20), BEAT(24.5f)), gz = lerp(-20, NX + 1, seg(k_hold(f, 2), 0, 54)); ln_says = NULL; table_pic(ta, lerp(1, 38, u), lerp(-20, -14, u), lerp(1.9f, 2.35f, u), gz); rig_lod = -1; })
SHOT(e_offer, { CUT table_pic(ta, 22, -11.5f, 4.4f, -99); rig_lod = -1; fa_caption("...Pie, sweet pea?", ta, T_PIE, 1.55f); })
SHOT(f_six, { CUT him(ta, LN_X + 4.5f, -44.5f, 5.6f, 1, 0.05f, 1, 0.35f); rig_lod = -1; ln_verdict("Six.", ta - T_SIX, 124); })
SHOT(g_salt, { CUT table_pic(ta, 20.5f, -12.5f, 4.9f, -99); rig_lod = -1; ln_verdict("Needs salt.", ta - T_SALT, 124); })
SHOT(h_shk, { CUT table_pic(ta, 53.5f, -14.5f, 4.3f, -99); rig_lod = -1; })
SHOT(i_four, { CUT him(ta, LN_X + 5.0f, -45.0f, 6.2f, 1, 0.09f, 1, 0.45f); rig_lod = -1; if (ta < T_PINK) ln_verdict("Four.", ta - T_FOUR, 124); else ln_verdict("Too pink.", ta - T_PINK, 124); })
SHOT(j_speech, { CUT table_pic(ta, 53.5f, -14.0f, 4.0f, -99); rig_lod = -1; if (ta < T_TWO + 1.35f) ln_verdict("Two.", ta - T_TWO, 128); })
SHOT(k_beat, { CUT table_pic(ta, 39, -14, 2.9f, -99); rig_lod = -1; fa_caption("...Six. Beat your speech.", ta, T_SIX2, 1.55f); })
SHOT(l_note, { CUT him(ta, LN_X + 2, lerp(-38, -38.5f, seg(ta, T_BACK, 29)), lerp(3.6f, 3.9f, seg(ta, T_BACK, 29)), 0.6f, 0.05f, 0.7f, 0.3f); rig_lod = -1; })
SHOT(m_eyes, { CUT const int n = notes_by(ta); breathing(ta); (void)n; the_town(ta, -44, -2, 3.0f); rig_lod = -1; })
SHOT(n_table, { CUT table_pic(ta, 39, -14, 2.9f, -99); rig_lod = -1; })
SHOT(o_swell, { CUT him(ta, LN_X + 0.4f, lerp(-38.5f, -39.0f, seg(ta, 31.8f, 32.83f)), lerp(4.0f, 4.7f, seg(ta, 31.8f, 32.83f)), 0, 0, 0, 0); rig_lod = -1; })

/* ================================================================ the sound */
static float riff_loud(double t) { return t < BEAT(6) ? 1.0f : t < BEAT(20) ? 0.55f : 0.68f; }
void tk_music(void) {
    /* the RIFF goes on, and it stops in the middle of its ninth bar: nothing rings on over that moment */
    ln_cut = T_OFF; ln_riff(0, 0, 132, riff_loud);
    for (double t = 0; t < T_OFF; t += 0.25) { ln_nt(t, 0.265, 40, TKV_TRI, 0.080f); ln_nt(t, 0.265, 28, TKV_SAW, 0.030f); ln_nt(t, 0.265, 52, TKV_CHORAL_OO, 0.055f); ln_nt(t, 0.265, 59, TKV_CHORAL_OO, 0.030f); }
    ln_air(0, T_OFF, 0.016f, 0.020f, 104);
    /* the skull turns: one pixel, one click. It has not been oiled for two hundred years */
    ln_sl(4 / 30.0, 0.09, 50, 46, TKV_SAW, 0.09f); ln_tik(10 / 30.0, 0.8f); for (int k = 0; k < 8; k++) ln_tik((13 + 3 * k) / 30.0, 0.62f); for (int k = 1; k < 79; k++) { const double t = (46 + 4 * k) / 30.0; const float v = t < BEAT(6) ? 0.62f : t < BEAT(20) ? 0.20f : 0.34f; ln_nt(t, 0.020, 97 + (k * 5) % 3, TKV_SINE, 0.17f * v); ln_nt(t, 0.010, 110, TKV_NOISE, 0.13f * v); ln_nt(t + 0.010, 0.018, 85, TKV_TRI, 0.09f * v); }
    /* eleven people breathe. Then ten. Then nine */
    for (int i = 0; i < GN_N; i++) { const float s = stops(i); for (int k = 0; k < 24; k++) { const double t = first_cloud(i) + k * clouds_per(i); if (t >= s - 0.1f) break; if (t < BEAT(6) - 0.4f) continue; ln_sl(t, 0.34, 100 - i % 4, 94 - i % 4, TKV_NOISE, 0.016f); } ln_sl(s, 0.09, 92 + i % 5, 103 + i % 5, TKV_NOISE, 0.045f); }
    /* a tea towel, once */
    for (int k = 0; k < 3; k++) ln_nt(T_TWITCH + k * 0.035, 0.030, 94 + k * 3, TKV_NOISE, 0.085f); ln_sl(T_TWITCH + 0.03, 0.07, 69, 62, TKV_SINE, 0.16f); ln_nt(T_TWITCH + 0.03, 0.02, 88, TKV_TRI, 0.09f);
    /* a crust, a slice */
    for (int k = 0; k < 5; k++) ln_nt(T_CUT + k * 0.042, 0.030, 82 + (k * 5) % 9, TKV_NOISE, 0.13f); ln_sl(T_CUT + 0.30, 0.13, 52, 66, TKV_SINE, 0.12f); ln_sl(T_CUT + 0.30, 0.10, 76, 88, TKV_NOISE, 0.05f);
    /* ...Pie, sweet pea? */
    ln_syl(PIE[0], 0.30, 67, 71, 'a', 0.95f); ln_syl(PIE[1], 0.18, 66, 66, 'i', 0.80f); ln_syl(PIE[2], 0.34, 66, 74, 'i', 0.90f);
    /* ...and then it is so quiet that a verdict is enough */
    ln_cut = 1e9; ln_say(T_SIX, 0.34, 'i', 2, 1.05f); ln_say(T_SALT, 0.19, 'i', 1, 1.0f); ln_say(T_SALT + 0.20, 0.40, 'a', 3, 1.05f); ln_sl(T_SALT + 0.40, 0.11, 77, 70, TKV_SINE, 0.075f);
    ln_sl(T_SNATCH, 0.13, 74, 92, TKV_NOISE, 0.10f); ln_nt(T_SNATCH + 0.12, 0.03, 84, TKV_SINE, 0.10f); for (int k = 0; k < 3; k++) { const double t = T_SHK + 0.2 * k; ln_nt(t, 0.050, 108, TKV_NOISE, 0.40f); ln_nt(t + 0.055, 0.035, 103, TKV_NOISE, 0.26f); ln_nt(t + 0.10, 0.045, 111, TKV_NOISE, 0.20f); for (int q = 0; q < 3; q++) ln_nt(t + 0.15 + 0.022 * q, 0.012, 101 + q * 2, TKV_SINE, 0.05f); }
    ln_sl(T_SHK + 0.72, 0.16, 88, 96, TKV_NOISE, 0.055f); ln_say(T_FOUR, 0.36, 'o', 3, 1.05f); ln_say(T_PINK, 0.19, 'o', 1, 1.0f); ln_say(T_PINK + 0.20, 0.36, 'i', 3, 1.05f);
    ln_sl(T_DROP + 0.38, 0.11, 62, 43, TKV_SINE, 0.22f); ln_nt(T_DROP + 0.38, 0.07, 80, TKV_NOISE, 0.16f); ln_sl(T_PAGES - 0.03, 0.09, 84, 106, TKV_NOISE, 0.17f); ln_nt(T_PAGES + 0.07, 0.03, 100, TKV_NOISE, 0.20f); for (int k = 0; k < 4; k++) ln_nt(T_PAGES + 0.13 + 0.04 * k, 0.022, 98 + k * 3 % 7, TKV_NOISE, 0.070f);
    ln_say(T_TWO, 0.42, 'o', 3, 1.10f); { const double a = T_LOW, b = 24.25; for (int k = 0; k < 5; k++) ln_sl(a + (b - a) * k / 5, (b - a) / 5 + 0.01, 69 - 3 * k, 66 - 3 * k, TKV_SINE, 0.075f - 0.008f * k); } for (int k = 0; k < 6; k++) ln_nt(T_LOW + 0.1 + k * 0.27, 0.030, 96 - k, TKV_NOISE, 0.030f);
    /* ...Six. Beat your speech */
    ln_syl(BEATS[0], 0.30, 64, 61, 'i', 0.80f); ln_syl(BEATS[1], 0.17, 66, 67, 'i', 0.80f); ln_syl(BEATS[2], 0.14, 64, 64, 'o', 0.70f); ln_syl(BEATS[3], 0.34, 67, 60, 'i', 0.85f);
    /* one note. And another. It is the RIFF, wound up like a music box, and every note comes a little sooner */
    static const int N[6] = { 0, 42, 40, 43, 45, 46 }; ln_cut = T_SWELL + 0.40;
    for (int n = 0; n < 40; n++) { const double t = note_at(n); if (t >= T_SWELL) break; const float u = fminf(1, n / 13.0f), v = 0.62f + 0.50f * u, len = lerp(0.60f, 0.16f, fminf(1, n / 9.0f)); const int m = N[BACK[n % 13]]; static const float L[3] = { 0.35f, 0.7f, 1 }, V[3] = { 0.5f, 0.3f, 0.2f }; for (int k = 0; k < 3; k++) { ln_nt(t, len * L[k], m + 24, TKV_SINE, 0.20f * v * V[k]); ln_nt(t, len * L[k], m, TKV_TRI, 0.24f * v * V[k]); } ln_nt(t, 0.06, m + 36, TKV_SINE, 0.06f * v); ln_nt(t, 0.085, m - 12, TKV_SAW, 0.055f * u); ln_nt(t, 0.010, 104, TKV_NOISE, 0.05f * v); }
    for (double t = note_at(3); t < T_SWELL + 0.3; t += 0.25) { const float v = seg(t, note_at(3), T_SWELL); ln_nt(t, 0.265, 40, TKV_TRI, 0.085f * v); ln_nt(t, 0.265, 52, TKV_CHORAL_OO, 0.060f * v); ln_nt(t, 0.265, 59, TKV_CHORAL_OO, 0.034f * v); }
    /* he breathes in */
    ln_sl(T_SWELL, 0.333, 72, 104, TKV_NOISE, 0.17f); ln_sl(T_SWELL, 0.333, 45, 69, TKV_SINE, 0.13f); ln_sl(T_SWELL, 0.333, 57, 70, TKV_CHORAL_AH, 0.09f); ln_nt(T_SWELL + 0.333, 0.066, 69, TKV_SINE, 0.05f);
}

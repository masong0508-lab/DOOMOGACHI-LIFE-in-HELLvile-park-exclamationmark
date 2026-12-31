/* sc14.c - SC14 (1-01) ACT CARD / EXT. CANDY HILLS ROAD - SUNSET (18:00), 13 s.
 * The festival clipboard; the pink bus, already halfway, at a constant speed; the
 * brakes, the scratch, Sunny thrown off the step; BOING, the suitcase, two bounces.
 * The bus leaves at the speed it arrived, and its dust is pink. No dialogue. */
#include "tk.h"
#include "wd.h"
#include "sets.h"
#include "arrival.h"
#include "story_props.h"
#include "show.h"
#include <math.h>

#define SHOTS(X) X(a_card, 3.0) X(b_hills, 2.5) X(c_drop, 7.5)
#include "scene_tl.h"
#define INK PAL_PAINT(PAINT_JET, 1)
static float lerp(float a, float b, float u) { return a + (b - a) * u; }
static float spring(float f, float f0, float amp) { return wd_spring(f, f0, amp, 0.55f, 0.11f); }
/* scene seconds */
#define T_BRAKE 5.5f
#define T_LEAVE 8.8f
/* frames of the last shot: out of the door, down in the road, the suitcase, the door */
enum { F_THROW = 13, F_LAND = 34, F_CASE = 42, F_DOOR = 90 };

void scene_a_card(int f, int n) {
    int lines = f / 8 + 1;
    sp_festival_card(lines, lines <= 5 ? f % 8 : 9, 0, wd_clamp01((f - 51) / 7.0f));
    (void)n;
}
void scene_a_card_audio(double t0, double dur) {
    tk_note(t0, 0.3, 84, TKV_SINE, 0.3f); tk_note(t0 + 0.12, 0.3, 79, TKV_SINE, 0.25f);       /* HEE_HEE */
    for (int i = 0; i < 5; i++) tk_note(t0 + i * 8 / 30.0, 0.04, 70 + i, TKV_NOISE, 0.08f);
    tk_slide(t0 + 51 / 30.0, 0.07, 74, 70, TKV_NOISE, 0.10f); tk_slide(t0 + 54 / 30.0, 0.10, 72, 80, TKV_NOISE, 0.13f);   /* the tick: down, up */
    (void)dur;
}

/* candy hills, steep on purpose; the stop is a flat step cut into one of them */
static float hill_y(float x) {
    float y = -16 * sinf(x * 0.025f) - 9 * sinf(x * 0.061f + 1), flat = wd_seg(x, -62, -20) * (1 - wd_seg(x, 58, 104));
    return lerp(y, -5, flat);
}
static float slope(float x) { return atan2f(hill_y(x + 15) - hill_y(x - 15), 30); }
static void lolly(float x, float y, float s, int k) {
    static const uint8_t C[4] = { PAL_PAINT(PAINT_ROSE, 2), PAL_PAINT(PAINT_MINT, 2), PAL_PAINT(PAINT_LEMON, 2), PAL_PAINT(PAINT_LAVENDER, 2) };
    wd_line(x, y - 9 * s, x, y + 0.5f, 1.0f * s, PAL_WHITE); wd_line(x + 0.4f * s, y - 9 * s, x + 0.4f * s, y + 0.5f, 0.01f, PAL_PAINT(PAINT_BUBBLEGUM, 0));
    wd_blob_ol(x, y - 11 * s, 3.8f * s, 3.8f * s, 0, C[k & 3], wd_dk(wd_dk(C[k & 3])), WB_OUT | WB_SHADE);
    if (wd_z * s > 1.5f) wd_blob_ol(x, y - 11 * s, 1.7f * s, 1.7f * s, 0, PAL_WHITE, C[k & 3], 0);
}
/* three rows of candy hills: the far two slide slower than the road */
static void hills(void) {
    static const uint8_t cols[] = { PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_RAMP(RAMP_PEACH, 6), PAL_PAINT(PAINT_LEMON, 2) };
    tk_vgrad(0, 0, TW, TH, cols, 3);
    float cx = wd_cx;
    wd_blob(47 + cx * 0.92f, -44, 23, 23, 0, PAL_PAINT(PAINT_HONEY, 2), 0); wd_blob(47 + cx * 0.92f, -44, 21, 21, 0, PAL_PAINT(PAINT_LEMON, 2), 0);   /* the low sun */
    for (int k = 0; k < 4; k++) {                                                                                                           /* long pink clouds */
        float x = -150 + k * 74 + cx * 0.86f, y = -58 + (k * 17) % 26;
        wd_blob(x, y, 19, 2.8f, 0, PAL_PAINT(PAINT_BUBBLEGUM, 2), 0); wd_blob(x + 9, y - 2.4f, 10, 2.8f, 0, PAL_PAINT(PAINT_BUBBLEGUM, 2), 0);
    }
    for (int k = 0; k < 9; k++) { float x = -300 + k * 66 + cx * 0.6f; wd_blob(x, 3, 47, 26 + (k * 7) % 9, 0, PAL_PAINT(PAINT_MINT, 2), 0); }
    for (int k = 0; k < 9; k++) { float x = -280 + k * 62 + cx * 0.35f; wd_blob_ol(x, 10, 43, 25 + (k * 5) % 8, 0, PAL_PAINT(PAINT_MINT, 1), PAL_PAINT(PAINT_MINT, 1), WB_SHADE); lolly(x + 12, -13 - (k * 5) % 8, 0.55f, k); }
    for (int x = -260; x < 260; x++) {                                                                                                      /* the near hill, and the road along it */
        float y = hill_y((float)x);
        wd_rect((float)x, y - 1.5f, 1.2f, 90, PAL_RAMP(RAMP_GRASS, 5), 0);
        wd_rect((float)x, y + 0.6f, 1.2f, 16.5f, PAL_PAINT(PAINT_CARAMEL, 2), 0); wd_rect((float)x, y + 0.6f, 1.2f, 1, PAL_PAINT(PAINT_CARAMEL, 1), 0);
        wd_rect((float)x, y + 17, 1.2f, 1, PAL_PAINT(PAINT_CARAMEL, 1), 0); wd_rect((float)x, y + 18, 1.2f, 70, PAL_RAMP(RAMP_GRASS, 4), 0);
        if (tk_hash((uint32_t)(x + 900)) % 7 == 0) wd_rect((float)x, y + 5 + tk_hash((uint32_t)(x + 90)) % 9, 1.6f, 0.7f, PAL_PAINT(PAINT_CARAMEL, 1), 0);
    }
    for (int k = 0; k < 11; k++) { float x = -230 + k * 47; if (fabsf(x) < 40) continue; lolly(x, hill_y(x) - 1, 1, k); }
}
/* what stands in front of the road */
static void verge(void) {
    for (int k = 0; k < 22; k++) {
        float x = -240 + k * 23 + tk_hash(k * 5u) % 9, y = hill_y(x) + 24 + tk_hash(k * 3u) % 12;
        wd_line(x, y, x - 1.4f, y - 3, 0.5f, PAL_RAMP(RAMP_GRASS, 5)); wd_line(x + 1, y, x + 2.2f, y - 2.6f, 0.5f, PAL_RAMP(RAMP_GRASS, 5));
        if (k % 3 == 0) { wd_blob(x + 6, y - 1, 1.4f, 1.4f, 0, PAL_WHITE, 0); wd_blob(x + 6, y - 1, 0.6f, 0.6f, 0, PAL_PAINT(PAINT_LEMON, 1), 0); }
    }
}
/* no easing: not up the hills, not down them. It leaves at exactly the speed it arrived */
#define BUS_V 40.0f
static float bus_x(float ta) { return ta < T_BRAKE ? (ta - T_BRAKE) * BUS_V : ta < T_LEAVE ? 0 : (ta - T_LEAVE) * BUS_V; }
static void sunny_window(float x, float y, float t) {                        /* the back window: ears that notice everything */
    float a = 0.18f * sinf(t * 7.0f), b = 0.14f * sinf(t * 5.3f + 1);
    uint8_t fur = PAL_PAINT(PAINT_BONE, 2);
    wd_line(x - 1.4f, y - 2, x - 2.0f + a * 4, y - 7, 1.7f, INK); wd_line(x + 1.4f, y - 2, x + 2.0f + b * 4, y - 7, 1.7f, INK);
    wd_line(x - 1.4f, y - 2, x - 2.0f + a * 4, y - 6.8f, 1.0f, fur); wd_line(x + 1.4f, y - 2, x + 2.0f + b * 4, y - 6.8f, 1.0f, fur);
    wd_blob_ol(x, y, 3.3f, 3.0f, 0, fur, INK, WB_OUT | WB_SHADE);
    wd_rect(x - 0.2f, y - 0.8f, 0.7f, 1.2f, INK, 0); wd_rect(x + 1.7f, y - 0.8f, 0.7f, 1.2f, INK, 0);
}
/* door 0 shut .. 1 folded open; nose = the body pitched forward by the brakes */
static void bus(float x, float ta, float door, float nose, int passenger) {
    float y = hill_y(x) + 3.5f, a = slope(x), c = cosf(a), s = sinf(a), n = nose;
#define BX(lx, ly) x + (lx) * c - ((ly) + (lx) * n) * s, y + (lx) * s + ((ly) + (lx) * n) * c
    const uint8_t pink = PAL_PAINT(PAINT_BUBBLEGUM, 1), roof = PAL_PAINT(PAINT_BUBBLEGUM, 2), glass = PAL_PAINT(PAINT_SKY, 2);
    wd_blob(x, y + 0.6f, 31, 2.2f, a, PAL_PAINT(PAINT_CARAMEL, 1), 0);
    wd_quad(BX(-29, -30), BX(28, -30), BX(29, -5), BX(-29, -5), pink, INK);
    wd_quad(BX(-27, -33.5f), BX(25, -33.5f), BX(28, -29.5f), BX(-29, -29.5f), roof, INK);
    wd_quad(BX(-28, -14), BX(28.6f, -14), BX(28.7f, -11), BX(-28, -11), PAL_WHITE, 0);
    wd_quad(BX(-28, -8), BX(28.8f, -8), BX(28.9f, -5.6f), BX(-28, -5.6f), PAL_PAINT(PAINT_ROSE, 0), 0);
    for (int i = 0; i < 4; i++) {
        float l = -26 + i * 10.4f;
        wd_quad(BX(l, -27.5f), BX(l + 8.6f, -27.5f), BX(l + 8.6f, -16.5f), BX(l, -16.5f), glass, INK);
        wd_line(BX(l + 2.2f, -17.6f), BX(l + 5.6f, -26.4f), 0.8f, PAL_WHITE);
        if (i == 0 && passenger) {                                           /* Sunny, behind the glass of the last window */
            float px = x + (l + 4.3f) * c - (-19.4f) * s, py = y + (l + 4.3f) * s + (-19.4f) * c;
            sp_save(); sunny_window(px, py, ta);
            sp_only((int)wd_sx(px - 4.0f), (int)wd_sy(py - 7.6f), (int)(8.2f * wd_z), (int)(10.0f * wd_z));
        }
    }
    float w = lerp(9.4f, 3.2f, door);                                        /* the folding door, at the front */
    wd_quad(BX(16.6f, -28), BX(26.4f, -28), BX(26.6f, -5.4f), BX(16.6f, -5.4f), door > 0.05f ? PAL_PAINT(PAINT_NAVY, 0) : glass, INK);
    wd_quad(BX(16.9f, -27.6f), BX(16.9f + w, -27.6f), BX(16.9f + w, -5.8f), BX(16.9f, -5.8f), PAL_PAINT(PAINT_SKY, 1), INK);
    if (door < 0.5f) wd_line(BX(21.7f, -27), BX(21.7f, -6), 0.01f, INK);
    if (door > 0.05f) wd_quad(BX(16.2f, -5), BX(27.2f, -5), BX(27.2f, -3.2f), BX(16.2f, -3.2f), PAL_GRAY_L, INK);      /* the step */
    wd_quad(BX(28.6f, -13), BX(30.4f, -13), BX(30.4f, -10), BX(28.6f, -10), PAL_PAINT(PAINT_LEMON, 2), INK);
    for (int k = -1; k <= 1; k += 2) {
        float wx = k * 17.0f - 3, px = x + wx * c + 3.5f * s, py = y + wx * s - 3.5f * c, r = (x + wx) / 5.6f;
        wd_blob_ol(px, py, 5.8f, 5.8f, 0, PAL_PAINT(PAINT_JET, 2), INK, WB_OUT); wd_blob_ol(px, py, 2.6f, 2.6f, 0, PAL_GRAY_L, INK, WB_OUT);
        for (int q = 0; q < 2; q++) wd_line(px, py, px + 2.2f * cosf(r + q * SP_PI), py + 2.2f * sinf(r + q * SP_PI), 0.01f, PAL_GRAY_D);
    }
#undef BX
}
void scene_b_hills(int f, int n) {
    float ta = 3.0f + f / 30.0f;
    wd_cam(lerp(-66, -30, f / (float)n), -16, 1.6f);
    hills(); bus(bus_x(ta), ta, 0, 0, 1); verge();
}
void scene_b_hills_audio(double t0, double dur) {
    static const int M[8] = { 72, 76, 79, 76, 77, 81, 79, 0 };   /* HaHaland Day, tinny, from the bus radio */
    for (int i = 0; i * 0.214 < dur; i++) { double t = t0 + i * 0.214; if (M[i % 8]) tk_note(t, 0.15, M[i % 8], TKV_SQ12, 0.12f); if (i % 2 == 0) tk_note(t, 0.2, 48 + (i / 8 % 2) * 5, TKV_TRI, 0.08f); }
    tk_slide(t0, dur, 40, 42, TKV_NOISE, 0.03f);   /* the engine */
}

typedef struct { float door_x, door_y, land_y; } DropCtx;
static void drop_pose(float f, Pose *p, void *ctx) {
    const DropCtx *c = ctx;
    float u = wd_clamp01((f - F_THROW) / (F_LAND - F_THROW)), sit = k_ease(f, F_LAND - 9, F_LAND + 2);
    pose_rest(p, lerp(c->door_x, 26, u), lerp(c->door_y, c->land_y, u * u));
    float tip = k_ease(f, 1, 8) * (1 - k_ease(f, F_THROW, F_THROW + 5));     /* the brakes push the passenger onto the step */
    p->lift = 10 * 4 * u * (1 - u) + 4.5f * (1 - u);
    p->turn = lerp(0.72f, 0.42f, k_ease(f, F_LAND - 6, F_LAND + 6));
    p->lean = 0.30f * tip + 0.34f * k_pulse(f, F_THROW, F_LAND - F_THROW);
    arrival_sit(p, sit);
    if (f >= F_THROW && f < F_LAND) p->sq *= 1 + 0.16f * fabsf(1 - 2 * u);
    p->sq += spring(f, F_LAND, -0.26f);
    float air = k_ease(f, F_THROW - 3, F_THROW + 4) * (1 - k_ease(f, F_LAND - 2, F_LAND + 5));
    p->armL += 1.95f * air; p->armR += 1.75f * air; p->elbL = p->elbR = 0.35f * air; p->pawL = p->pawR = air > 0.3f ? PW_SPREAD : PW_MITT;
    p->ears = 0.42f + 0.58f * k_ease(f, F_LAND + 12, F_LAND + 34);
    /* the suitcase, as if it had got there first; then the bus, all the way out */
    float look = k_ease(f, F_CASE + 3, F_CASE + 9) * (1 - k_ease(f, F_DOOR - 6, F_DOOR + 2));
    float back = k_ease(f, F_DOOR - 5, F_DOOR + 3) * (1 - k_ease(f, F_DOOR + 12, F_DOOR + 40)), follow = k_ease(f, F_DOOR + 14, F_DOOR + 48);
    float alone = k_ease(f, 184, 200), hear = k_ease(f, 217, 223);
    act_focus(p, lerp(0.20f + 0.45f * look - 0.75f * back + 0.55f * follow - 0.52f * alone, -0.24f, hear),
              lerp(0.10f + 0.85f * look - 0.95f * back + 0.80f * follow - 0.85f * alone, -0.32f, hear), lerp(0.62f * look - 0.15f * back, -0.53f, hear), 1);
    p->head_tilt = 0.09f * look - 0.06f * hear;
    p->eyes = f >= F_THROW - 5 && f < F_LAND ? EY_WIDE : f >= F_LAND && f < F_LAND + 5 ? EY_SQUINT : EY_DOT;
    p->mshape = air > 0.4f ? MO_O : MO_FLAT; p->mouth = air > 0.4f ? 0.55f : 0;
    p->browL = 0.30f * look; p->blink = fmaxf(fmaxf(k_pulse(f, F_CASE + 26, 4), k_pulse(f, 178, 4)), k_pulse(f, 206, 4));
}
/* the suitcase from its first contact: up 11, up 4, a rock, still */
static float case_up(float a, float *rock) {
    *rock = 0;
    if (a < 0) return a * a * 0.55f;                                         /* it is still falling */
    if (a < 15) { float u = a / 15; *rock = 0.16f * sinf(u * SP_PI); return 11 * 4 * u * (1 - u); }
    if (a < 24) { float u = (a - 15) / 9; *rock = -0.09f * sinf(u * SP_PI); return 4 * 4 * u * (1 - u); }
    *rock = 0.05f * sinf((a - 24) * 0.9f) * expf(-(a - 24) * 0.22f);
    return 0;
}
static void dust(float ta) {                                                 /* it hangs where the wheels were */
    for (int k = 0; k < 84; k++) {
        float te = T_LEAVE + 0.08f + k * 0.040f, age = (ta - te) * 30; if (age < 0) break;
        uint32_t h = tk_hash(k * 11u + 3); float life = 42 + h % 62; if (age > life) continue;
        float x = bus_x(te) - 26, grow = 1 - expf(-age * 0.16f), fade = age > life - 30 ? (life - age) / 30 : 1;
        float r = (1.0f + ((h >> 6) % 8) * 0.42f) * grow * fade; if (r < 0.35f) continue;
        wd_blob(x - age * 0.06f + ((h >> 3) % 11) - 5, hill_y(x) + 3 - ((h >> 9) % 8) - age * (0.05f + 0.012f * (h % 6)), r * 1.25f, r, 0, (h >> 5) % 3 ? PAL_PAINT(PAINT_BUBBLEGUM, 2) : PAL_RAMP(RAMP_PASTEL_PINK, 6), 0);
    }
}
void scene_c_drop(int f, int n) {
    float ta = 5.5f + f / 30.0f, sy = hill_y(26) + 12;
    /* Widen once the bus has gone. At the cut Sunny and the grounded handle
     * land on the same screen coordinates in the sign reverse. */
    float wide = k_ease(f, 172, 216), shake = f >= F_LAND && f < F_LAND + 5 ? ((f - F_LAND) & 1 ? 0.6f : -0.6f) : 0;
    wd_cam(lerp(15, 12, wide), lerp(hill_y(0) - 8, sy - 36, wide) + shake, lerp(2.4f, 1.6f, wide));
    hills(); rig_lod = 1;
    float nose = 0.075f * k_ease(f, 0, 3) * expf(-f * 0.10f) * cosf(f * 0.42f);
    float door = k_ease(f, 5, 9) * (1 - k_ease(f, F_DOOR, F_DOOR + 6));
    DropCtx c = { 21.5f, hill_y(21) - 1, sy };
    Skin u = sk_sunny(); u.s *= lerp(0.60f, 1, k_ease(f, F_THROW, F_LAND));
    rig_shadow = f >= F_THROW ? PAL_PAINT(PAINT_CARAMEL, 1) : 0;
    bus(bus_x(ta), ta, door, nose, f < 4);
    dust(ta);
    if (f >= 6) rig_play(&u, drop_pose, &c, (float)f, NULL);
    if (f >= F_LAND && f < F_LAND + 13) for (int k = -1; k <= 1; k += 2) {    /* down in the road, sitting */
        float a = f - F_LAND; wd_blob(26 + k * (8 + a * 0.7f), sy - a * 0.18f, 2.6f - a * 0.18f, 2.0f - a * 0.14f, 0, PAL_PAINT(PAINT_BONE, 2), 0);
    }
    if (f >= F_CASE - 9) {
        float rock, up = case_up((float)(f - F_CASE), &rock), x = 37 + rock * 6, y = sy - 8.8f * 0.9f;
        wd_blob(x, sy + 0.4f, 5.4f - fminf(up, 20) * 0.12f, 1.2f, 0, PAL_PAINT(PAINT_CARAMEL, 1), 0);
        arrival_case_at(x, y - up, 0.9f, rock);
        if (f >= F_CASE && f < F_CASE + 13) tk_text_outline((int)wd_sx(37) - 6, (int)wd_sy(y - 13) - (f - F_CASE < 3 ? (f - F_CASE) * 2 : 6), "BOING", PAL_WHITE, PAL_PAINT(PAINT_ROSE, 0), 1);
    }
    verge(); rig_lod = -1;
    (void)n;
}
void scene_c_drop_audio(double t0, double dur) {
#define AT(fr) (t0 + (fr) / 30.0)
    tk_slide(t0, 0.5, 76, 52, TKV_SQ12, 0.12f);                      /* the radio slides down and dies */
    tk_sfx(t0, SFX_SCRATCH, 0.4f);
    tk_note(AT(7), 0.05, 66, TKV_NOISE, 0.10f);                      /* the door flaps open */
    tk_slide(AT(F_THROW), 0.35, 70, 84, TKV_SINE, 0.07f);
    tk_note(AT(F_LAND), 0.08, 45, TKV_NOISE, 0.3f);                  /* Sunny lands sitting */
    tk_sfx(AT(F_CASE), SFX_BOING, 0.5f);                             /* the small sting that breaks the silence */
    tk_slide(AT(F_CASE + 15), 0.16, 64, 72, TKV_TRI, 0.16f); tk_slide(AT(F_CASE + 24), 0.09, 62, 66, TKV_TRI, 0.09f);
    tk_note(AT(F_DOOR), 0.06, 62, TKV_NOISE, 0.12f); tk_note(AT(F_DOOR + 5), 0.08, 55, TKV_NOISE, 0.14f);   /* the door folds shut */
    tk_slide(t0 + T_LEAVE - T_BRAKE, 2.8, 40, 38, TKV_NOISE, 0.03f);
    arrival_tick(t0 + dur - 5.0/30, 0.09f);   /* sign catch, just offscreen */
#undef AT
}

void tk_music(void) {}

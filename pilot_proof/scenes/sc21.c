/* sc21.c - SC21 (1-08) THE BANDSTAND, NORTH HALF - DUSK, 49 s.
 * A spotlight finds the one face it can't leave alone. The Mayor flaps up onto the
 * curb and welcomes everybody, except that his speech is a clip, and air. Sunny holds
 * page one up, high, in both paws. He likes Sunny; Sunny can stay; once Sunny has been
 * welcomed. It's the rule. Then the other half of the stage: Sunny looks at it, so the
 * camera does, one pixel at a time, and he steps into the lens. No music. The fountain
 * laughs, late. "Hee. Hee." Clack clack!
 * The bandstand is stand_set.h. SC25 and SC26 stand on the same boards. */
#include "fair_acting.h"
#include "stand_set.h"
#include "story_props.h"
#define SHOTS(X) X(a_spot, 3.0) X(b_rail, 2.1) X(c_giggs, 4.3) X(d_card, 1.2) X(e_speech, 6.0) X(f_held, 1.2) X(g_stay, 3.2) X(h_rule, 3.3) \
    X(i_pone, 1.1) X(j_ptwo, 2.1) X(k_eight, 3.3) X(l_creep, 4.0) X(m_sides, 6.8) X(n_other, 5.6) X(o_clack, 0.7) X(p_again, 1.1)
#include "scene_tl.h"

/* the marks, in seconds of the scene */
static const float T_OVER = 0.95f, T_LIT = 1.5f;                                          /* the light: past, and back */
static const float APEX = 3.70f, T_LAND = 3.97f, T1 = 4.05f, T_NAME = 5.15f, T_GIGGS = 6.15f, T_ENEMY = 7.10f, T_CHEER = 7.95f, T_SEE = 8.45f, T_GOB = 8.62f, T_PAT = 9.0f;
static const float T_FLIP = 9.70f, T2 = 10.7f, T_FOUR = 11.85f, T3 = 14.2f, T_SHAKE = 14.75f, T_PAGE = 15.9f, T_UP = 16.65f;
static const float T4 = 17.9f, T_LIKE = 18.65f, T_STAY = 19.75f, T_MIND = 20.75f, T_RULE = 21.3f, T_COUNT = 22.6f, T_BACK = 24.85f, T_CASE = 25.75f;
static const float T_TAKE = 27.62f, T_CLIP = 27.95f, T5 = 28.15f, T_LATE = 29.65f, T_CHEER2 = 29.95f;
static const float T_DRIFT = 31.4f, T_LENS = 34.8f, T6 = 35.2f, T_THIS = 36.95f, T_FREEZE = 38.4f, T7 = 38.87f, T_NEVER = 41.0f;
static const float T8 = 41.65f, T_GIG = 45.3f, T9 = 46.2f, T_BONE = 47.27f, T_DOWN = 47.9f;
#define BEAT 0.428f
#define MXR (-21.0f)                    /* where he stands on the curb   */
#define SX 9.0f                         /* where Sunny stands in the crowd */
#define SY 13.0f

/* ================================================================ BONEJANGLES, at his end of the stage */
static void bones_pose(float f, Bones *b, void *ctx) {
    (void)ctx; float t = f / 30; bones_default(b, -84, ST_FLOOR, 0.95f, f);
    if (t < T_FREEZE || t >= T_DOWN) {
        float s = t >= T_DOWN ? t - T_DOWN : t; bones_act_ribs(b, s / BEAT, BEAT * 30, "1.35.2x."); bones_act_bob(b, s / BEAT, 1); b->jaw = 0.15f + 0.2f * k_beat(s / BEAT); return;
    }
    /* the fanfare: two crisp hits, and a run down all six ribs */
    b->open = 1; float a = f - T_BONE * 30, wind = seg(t, T_BONE - 0.24f, T_BONE - 0.06f);
    b->hitL = b->hitR = 0.12f - 0.3f * wind; b->ribL = 1; b->ribR = 1; b->skull_tilt = -0.10f * wind; b->lean = -0.06f * wind;
    for (int k = 0; k < 2; k++) { float d = a - k * 6.0f; if (d >= 0) { b->hitL = b->hitR = fmaxf(0.12f, expf(-d * 0.55f)); b->jaw = fmaxf(0, 0.9f - d * 0.28f); b->clack = d < 5 ? 1 - d / 5 : 0; b->skull_dy = 1.2f * expf(-d * 0.5f); b->ribL = 2; b->ribR = 5; for (int r = 0; r < 6; r++) { float e = d - r * 0.7f; if (e >= 0) b->ring[r] = fmaxf(b->ring[r], expf(-e * 0.22f)); } } }
}
/* ================================================================ the crowd, from behind */
static float cheer(float t) { return fmaxf(fa_beat(t, T_CHEER, T_CHEER + 0.45f, T_SEE + 0.15f, T_SEE + 0.75f), fmaxf(fa_beat(t, T_CHEER2, T_CHEER2 + 0.45f, 30.9f, 31.9f), seg(t, T_DOWN - 0.2f, T_DOWN + 0.2f))); }
static void crowd_back(float t, float y, float s, float x0, float x1, int n, int seed, float skip) { st_heads(t, y, s, x0, x1, n, seed, cheer(t), 0, ST_DUSK, skip); }

/* ================================================================ THE MAYOR, on the curb */
static float talk1(float t) { return lip("a1_08_mayor_01", (int)((t - T1) * 30), 118) + lip("a1_08_mayor_02", (int)((t - T2) * 30), 94) + lip("a1_08_mayor_03", (int)((t - T3) * 30), 63); }
static float talk2(float t) { return lip("a1_08_mayor_04", (int)((t - T4) * 30), 88) + lip("a1_08_mayor_11", (int)((t - T_RULE) * 30), 172) + lip("a1_08_mayor_05", (int)((t - T5) * 30), 74); }
static float gobble(float t) { float d = t - T_GOB; return d < 0 || d > 0.5f ? 0 : sinf(d * 62) * expf(-d * 5.5f); }
static void open_wings(Mayor *m) { m->armL *= 1 - 2 * seg(m->front, 0.35f, 0.75f); }        /* facing us, the far wing opens to the other side */
static void rail(float f, Mayor *m, void *ctx) {
    (void)ctx; float t = f / 30; mayor_default(m, MXR, ST_CURB, 1, f); m->blink = 0;
    float up = seg(t, 3.0f, APEX), dn = wd_clamp01((t - APEX) / (T_LAND - APEX)), rise = wd_clamp01((t - 3.0f) / (APEX - 3.0f)), fly = 1 - wd_clamp01((t - T_LAND) * 15);
    /* up from the grass, flapping, over the mark, and down on it */
    m->x = lerp(-62, -36, up) + (t > APEX ? (MXR + 36) * dn : 0); m->y = t < APEX ? lerp(40, -36, 1 - (1 - rise) * (1 - rise)) : lerp(-36, ST_CURB, dn * dn);
    m->squash = 1 + 0.09f * fly * (1 - dn) + 0.06f * dn * fly + wd_spring(f, T_LAND * 30, -0.30f, 0.62f, 0.17f);
    m->legL = -1.6f * fly; m->legR = -2.4f * fly; m->footL = 0.8f * fly; m->footR = 0.4f * fly;
    /* the welcome. Every phrase has its own gesture */
    float wel = fa_beat(t, T_LAND, T_LAND + 0.2f, T_NAME - 0.1f, T_NAME + 0.2f), b1 = k_pulse(t, T1, 0.35f) + k_pulse(t, T1 + 0.45f, 0.40f), name = fa_beat(t, T_NAME - 0.05f, T_NAME + 0.2f, T_GIGGS - 0.25f, T_GIGGS), aside = fa_beat(t, T_GIGGS - 0.1f, T_GIGGS + 0.2f, T_ENEMY - 0.25f, T_ENEMY - 0.02f);
    float grand = fa_beat(t, T_ENEMY, T_ENEMY + 0.35f, T_SEE - 0.1f, T_SEE + 0.1f), dip = k_pulse(t, T_ENEMY - 0.12f, 0.24f), see = seg(t, T_SEE, T_SEE + 0.10f), gob = gobble(t), gin = fa_beat(t, T_GOB - 0.03f, T_GOB + 0.03f, T_GOB + 0.28f, T_GOB + 0.38f), pat = seg(t, T_PAT - 0.05f, T_PAT + 0.1f) * (1 - seg(t, 9.6f, 9.9f));
    m->front = 1 - 0.45f * aside - 0.9f * see * (1 - seg(t, 9.6f, 9.9f)); m->fan = 0.45f + 0.35f * wel + 0.55f * grand + 0.6f * gin + 0.4f * fly; m->flutter = 0.12f + 0.9f * fly + 0.9f * gin;
    m->armL = 0.55f + 1.25f * wel + 0.25f * b1 * wel + 1.95f * grand - 0.3f * dip; m->armR = 0.55f + 1.25f * wel + 0.25f * b1 * wel + 1.95f * grand - 0.3f * dip;
    m->reach = m->reachL = 3.0f * wel + 4.0f * grand;
    if (fly > 0) { float w = sinf(f * 1.31f); m->armL = lerp(m->armL, 1.55f + 1.15f * w, fly); m->armR = lerp(m->armR, 1.55f + 1.15f * w, fly); }
    open_wings(m);
    m->squash *= 1 + 0.035f * b1 * wel + 0.06f * grand - 0.08f * dip + 0.05f * gin; m->lean = 0.13f * aside; m->head_dx = 1.6f * aside + 1.8f * see * (1 - pat); m->head_tilt = 0.10f * name + 0.12f * aside + 0.13f * gob; m->head_dy = 0.8f * name + 1.0f * gob;
    m->hat_tilt = 0.26f * name; m->wattle = 1.5f * gob; m->hair_kick = 1.4f * gob;
    m->expr = gin > 0.2f ? MX_SHOCK : aside > 0.5f ? MX_SMUG : t < T_SEE + 0.03f ? MX_GRIN : MX_NEUTRAL;
    m->look_x = 0.05f + 0.7f * see * (1 - pat) - 0.55f * aside; m->look_y = 0.25f * aside + 0.75f * see * (1 - pat) + 0.75f * pat; m->eye_pop = 0.5f * see * (1 - seg(t, T_GOB + 0.2f, T_GOB + 0.4f)); m->brow_up = 0.8f * wel + 0.8f * grand + 0.9f * pat;
    m->mouth = fmaxf(talk1(t), fmaxf(0.9f * gin * fabsf(gob) * 2.0f, 0.5f * grand * (t > T_CHEER))); if (m->mouth > 1) m->mouth = 1;
    if (t < 16.6f) return;
    /* love at first sight; then the rule; then the crowd again */
    float hop = k_pulse(t, T4, 0.30f), like = fa_beat(t, T_LIKE - 0.1f, T_LIKE + 0.25f, T_MIND, T_MIND + 0.15f), mind = seg(t, T_MIND, T_MIND + 0.12f), rule = fa_beat(t, T_RULE - 0.05f, T_RULE + 0.25f, T_TAKE - 0.35f, T_TAKE - 0.1f), take = fa_beat(t, T_TAKE - 0.3f, T_TAKE - 0.05f, T_CLIP - 0.15f, T_CLIP + 0.05f), spin = k_back(f, T5 * 30 - 1, T5 * 30 + 8, 1.4f), late = fa_beat(t, T_LATE - 0.05f, T_LATE + 0.2f, 30.6f, 30.9f), all = fa_beat(t, T5, T5 + 0.3f, T_LATE - 0.2f, T_LATE + 0.05f);
    int turned = t >= T5 - 0.03f; float up2 = fa_beat(t, T_CHEER2 + 0.5f, T_CHEER2 + 0.7f, 40, 41);
    m->front = turned ? fminf(1, spin) : 0.10f; m->x = MXR; m->y = ST_CURB; m->squash = 1 - 0.09f * k_pulse(t, T4 - 0.13f, 0.14f) + 0.05f * hop + wd_spring(f, (T4 + 0.30f) * 30, -0.11f, 0.7f, 0.2f) + 0.05f * all - 0.10f * k_pulse(t, T5 - 0.14f, 0.16f); if (hop > 0) m->y -= 6.5f * hop;
    m->lean = turned ? 0.10f * late : 0.13f + 0.20f * like - 0.20f * mind * (1 - take) + 0.12f * take; m->fan = 0.35f + 0.6f * hop + 0.4f * all + 0.3f * like; m->flutter = 0.12f + 0.5f * hop;
    float show = fa_beat(t, T_TAKE - 0.05f, T_TAKE + 0.15f, T5 - 0.05f, T5 + 0.1f); m->reachL = 5.0f * show + 3.0f * all; m->reach = 3.0f * all;
    m->armL = 0.55f + 1.05f * show + 1.75f * all + 1.2f * up2; m->armR = 0.9f + 1.1f * hop + 1.5f * all + 1.0f * up2; open_wings(m);
    m->head_dx = 1.6f * like * (1 - mind); m->head_dy = 0.8f * like; m->head_tilt = 0.09f * like - 0.06f * mind * (1 - take) + 0.05f * sinf(t * 7) * rule * (1 - take);
    m->expr = turned ? (late > 0.4f ? MX_NEUTRAL : MX_GRIN) : mind > 0.4f ? MX_FIXED : MX_HAPPY; m->eye_pop = 0; m->brow_up = 0.6f * hop + 0.8f * all;
    m->look_x = turned ? 0 : 0.8f - 0.9f * fa_beat(t, T_COUNT - 0.2f, T_COUNT, T_COUNT + 0.5f, T_COUNT + 0.65f) - 1.3f * fa_beat(t, 25.6f, 25.8f, 27.0f, 27.2f); m->look_y = turned ? 0.1f : 0.65f - 1.2f * fa_beat(t, 25.6f, 25.8f, 27.0f, 27.2f) - 0.7f * fa_beat(t, T_COUNT - 0.2f, T_COUNT, T_COUNT + 0.5f, T_COUNT + 0.65f);
    m->mouth = talk2(t); m->wattle = 0; m->hair_kick = 0; m->hat_tilt = 0;
}
/* his clipboard: in the far wing, held by its edge, so it never lies over his face. up = the schedule is over the top */
static float board_out(const Mayor *m) { return fmaxf(seg(m->front, 0.15f, 0.65f), seg(m->armL, 0.75f, 1.35f)); }      /* 0 = tucked under the wing, behind him */
static void his_board(const Mayor *m, float t) {
    float hx = mayor_hand_x[0], hy = mayor_hand_y[0], dx = hx - m->x, dy = hy - (m->y - 24), L = sqrtf(dx * dx + dy * dy) + 0.01f; dx /= L; dy /= L;
    float out = board_out(m), x = lerp(m->x - 1.5f * m->flip, hx + dx * 5.2f, out), y = lerp(m->y - 18, hy + dy * 5.2f, out);
    sp_clipboard(x, y, 0.92f, 0.5f * dx * (dy < 0 ? -dy + 0.3f : 0.3f) * out, t > T_FLIP && t < T_BONE, t >= T_CLIP - 0.02f, 1);
    if (out > 0.8f) wd_blob_ol(hx + dx * 1.6f, hy + dy * 1.6f, 2.3f, 1.7f, atan2f(dy, dx), PAL_PAINT(PAINT_CARAMEL, 1), FS_INK, WB_OUT | WB_SHADE);
}
/* everything he does with the near wing goes to a place: his hat, his beak, his waistcoat, Sunny's head */
static void mayor_rail(float t) {
    Mayor m; mayor_solve(rail, NULL, t * 30, &m);
    float ax, ay, w = 0, tx = 0, ty = 0; mayor_hand_at(&m, 1, &ax, &ay);
    float name = fa_beat(t, T_NAME - 0.05f, T_NAME + 0.15f, T_GIGGS - 0.2f, T_GIGGS), aside = fa_beat(t, T_GIGGS - 0.05f, T_GIGGS + 0.2f, T_ENEMY - 0.25f, T_ENEMY - 0.05f), pat = seg(t, T_PAT - 0.1f, T_PAT + 0.06f);
    if (name > 0) { w = name; tx = m.x + 9.5f; ty = m.y - 40.5f; } else if (aside > 0) { w = aside; tx = m.x + 12.5f; ty = m.y - 32.5f; }
    else if (t < 9.6f && pat > 0) { w = pat; tx = m.x + 6.0f + 1.8f * k_pulse(t, T_PAT + 0.08f, 0.14f) + 1.8f * k_pulse(t, T_PAT + 0.26f, 0.14f); ty = m.y - 16.5f; }
    else if (t > 16.6f) {
        float point = fa_beat(t, T4 + 0.02f, T4 + 0.16f, T_LIKE - 0.12f, T_LIKE + 0.05f), heart = fa_beat(t, T_LIKE, T_LIKE + 0.2f, T_STAY - 0.1f, T_STAY + 0.08f), stroke = fa_beat(t, T_STAY, T_STAY + 0.16f, T_RULE - 0.05f, T_RULE + 0.2f), wag = fa_beat(t, T_RULE + 0.2f, T_RULE + 0.4f, 24.2f, 24.6f), take = fa_beat(t, T_TAKE - 0.3f, T_TAKE, T_CLIP + 0.02f, T_CLIP + 0.16f), late = fa_beat(t, T_LATE - 0.05f, T_LATE + 0.15f, 30.55f, 30.85f);
        w = fmaxf(fmaxf(point, heart), fmaxf(fmaxf(stroke, wag), fmaxf(take, late)));
        if (take > 0) { tx = lerp(m.x + 9, SX - 10.5f, take); ty = lerp(m.y - 20, SY - 21.0f, take); if (t > T_TAKE) { float u = seg(t, T_TAKE, T_CLIP); tx = lerp(SX - 10.5f, m.x + 17, u); ty = lerp(SY - 21, m.y - 27, u) - 5 * sinf(3.14f * u); w = 1 - seg(t, T_CLIP + 0.04f, T_CLIP + 0.16f); } }
        else if (late > 0) { tx = m.x + 14 + 2.2f * sinf(t * 21) * (t < 30.45f); ty = m.y - 32; }
        else if (stroke > 0 && t > T_STAY - 0.01f && t < T_RULE + 0.2f) { float p = k_pulse(t, T_STAY + 0.18f, 0.26f) + k_pulse(t, T_STAY + 0.50f, 0.26f); tx = SX - 1.5f; ty = SY - 31.5f - 2.6f * p; }
        else if (wag > 0) { tx = m.x + 15 + 1.6f * sinf(t * 13) * seg(t, T_COUNT, T_COUNT + 0.1f); ty = m.y - 27 - 2.5f * seg(t, T_COUNT, T_COUNT + 0.2f); }
        else if (heart > 0) { tx = m.x + 3; ty = m.y - 22; } else { tx = m.x + 17; ty = m.y - 20; }
    }
    if (w > 0) mayor_near_hand(&m, lerp(ax, tx, w), lerp(ay, ty, w), NULL, NULL);
    int behind = board_out(&m) < 0.5f; if (behind) { float hx, hy; mayor_hand_at(&m, 0, &hx, &hy); mayor_hand_x[0] = hx; mayor_hand_y[0] = hy; his_board(&m, t); }
    mayor_draw(&m); if (!behind) his_board(&m, t);
    if (t > T_TAKE && t < T_CLIP - 0.02f) { sp_page_one(mayor_hand_x[1] + 1.5f, mayor_hand_y[1] + 7.5f, 0.8f, 0.30f * sinf((t - T_TAKE) * 9), 0.2f, t, 0); wd_blob_ol(mayor_hand_x[1] + 1.2f, mayor_hand_y[1], 2.4f, 1.6f, 0.4f, PAL_PAINT(PAINT_CARAMEL, 1), FS_INK, WB_OUT | WB_SHADE); }
}
static void feathers(float t) {                                                          /* what comes off a turkey at take-off */
    for (int k = 0; k < 7; k++) { float a = t - (3.12f + k * 0.10f); if (a < 0 || a > 1.6f) continue; uint32_t h = tk_hash(k * 77u + 5); float x = -52 + k * 4.0f + (float)(h % 9) - 4 + 4 * sinf(a * 5 + k), y = 6 - k * 5.5f + a * a * 9 - 5 * a; wd_blob_ol(x, y, 2.4f, 0.9f, sinf(a * 5 + k) * 0.9f, k & 1 ? PAL_PAINT(PAINT_CARAMEL, 1) : PAL_PAINT(PAINT_RUST, 2), FS_INK, WB_OUT); }
}
/* ================================================================ SUNNY */
static void case_on(float x, float y, float s, float a) {                                   /* the suitcase on the ground: its bottom edge at (x, y) */
    float c = cosf(a) * s, d = sinf(a) * s;
#define CS(u, v) x + (u) * c - (v) * d, y + (u) * d + (v) * c
    wd_quad(CS(-4.8f, -7), CS(4.8f, -7), CS(4.8f, 0), CS(-4.8f, 0), PAL_PAINT(PAINT_CARAMEL, 1), FS_INK); wd_line(CS(-4.7f, -4.8f), CS(4.7f, -4.8f), 0.35f * s, PAL_PAINT(PAINT_CARAMEL, 0));
    wd_blob(CS(2.1f, -2.5f), 1.25f * s, 1.2f * s, 0, PAL_PAINT(PAINT_ROSE, 2), 0); wd_line(CS(-2, -8), CS(2, -8), 0.7f * s, PAL_PAINT(PAINT_CHOCOLATE, 1)); wd_line(CS(-2, -8), CS(-2, -7), 0.7f * s, PAL_PAINT(PAINT_CHOCOLATE, 1)); wd_line(CS(2, -8), CS(2, -7), 0.7f * s, PAL_PAINT(PAINT_CHOCOLATE, 1));
    { float tx = x + 3.4f * c + 6.6f * d, ty = y + 3.4f * d - 6.6f * c; sp_ticket(tx, ty, 0.68f * s, a + 0.12f, 1); }
#undef CS
}
static void carry_case(float s) { fa_case(s); sp_ticket(rig_hand_x[1] + 2.4f, rig_hand_y[1] + 1.6f, 0.68f, 0.12f, 1); rig_grip(1, 0, 0.8f * s); }
/* facing the stage from the front row. Before the light, and in it: only the eyes move */
static void lit_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = f / 30, caught = seg(t, T_LIT - 0.02f, T_LIT + 0.10f), away = fa_beat(t, 2.15f, 2.22f, 2.45f, 2.52f), other = fa_beat(t, 2.55f, 2.62f, 3.4f, 3.5f);
    pose_rest(p, 4, 14); p->plant = 1; if (caught <= 0) act_idle(p, f, 81, 0.2f);
    p->turn = 0.05f; act_focus(p, 0, 0.1f * (1 - caught) - 0.85f * away + 0.85f * other, -0.45f + 0.35f * caught, 1); p->eyes = EY_DOT; p->pupil = -0.35f * caught; p->ears = 1 + 0.22f * k_pulse(t, T_LIT, 0.35f) + 0.10f * caught; p->sq *= 1 + 0.05f * k_pulse(t, T_LIT, 0.25f);
    p->mshape = MO_FLAT; p->browL = p->browR = 0.15f + 0.35f * caught; p->sweat = seg(t, 2.6f, 2.9f);
    p->armR = 0.43f; p->elbR = -0.14f; p->pawR = PW_HOLD; p->armL = 0.8f; p->pawL = PW_HOLD; rig_contact(p, 0, p->x - 7.4f, p->y - 12.5f, 1, 1);
}
/* page one, up: both paws, over the head, as high as they go, so that he can read it */
static float held_up(float t) { return k_back(t * 30, T_UP * 30 + 1, T_UP * 30 + 9, 1.3f); }
static void held_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = f / 30, dip = k_pulse(t, T_UP - 0.12f, 0.2f), up = held_up(t);
    pose_rest(p, 4, 14); p->plant = 1; p->sq = 1 - 0.09f * dip + 0.05f * up; p->turn = 0; act_focus(p, 0, -0.1f, lerp(0.1f, -0.70f, up), 1); p->eyes = EY_DOT; p->pupil = 0.15f; p->ears = 1 - 0.45f * up; p->mshape = MO_FLAT; p->smile = 0.2f; p->browL = p->browR = 0.45f * up; p->head_dy = 0.6f * up; p->blink = k_pulse(f, 17.35f * 30, 4);
    p->armL = p->armR = 0.9f; p->pawL = p->pawR = PW_FIST; p->shrugL = p->shrugR = 1.0f * up;
    rig_contact(p, 0, p->x - lerp(4.4f, 11.8f, up), p->y - lerp(11, 18.0f, up), 1, 1); rig_contact(p, 1, p->x + lerp(4.4f, 11.8f, up), p->y - lerp(11, 18.0f, up), 1, -1);
}
static void held_high(float t) {
    Skin u = sk_sunny(); rig_shadow = PAL_RAMP(RAMP_PEACH, 4); rig_play(&u, held_pose, NULL, t * 30, NULL);
    float up = held_up(t), sway = 0.35f * sinf(t * 5) * up, x = 4 + sway, y = 14 - lerp(8.5f, 30.5f, up); uint8_t fur = PAL_PAINT(PAINT_BONE, 2), cloth = PAL_PAINT(PAINT_SKY, 1); float hx[2] = { rig_hand_x[0], rig_hand_x[1] }, hy[2] = { rig_hand_y[0], rig_hand_y[1] };
    sp_page_one(x, y, lerp(0.86f, 1.2f, up), 0.03f * sinf(t * 5), 0.12f + 0.05f * sinf(t * 3), t, 14 - y);
    for (int q = 0; q < 2; q++) {                                                       /* the arms stretch all the way */
        float px = x + (q ? 4.9f : -4.9f), py = y + 0.4f;
        if (up > 0.25f) { wd_line(hx[q], hy[q], px, py, 3.7f, FS_INK); wd_blob_ol(hx[q], hy[q], 1.9f, 1.9f, 0, cloth, FS_INK, WB_OUT); wd_line(hx[q], hy[q], px, py, 2.9f, cloth); wd_blob(hx[q], hy[q], 1.8f, 1.8f, 0, cloth, 0); }
        wd_blob_ol(px, py, 2.1f, 2.0f, 0, fur, FS_INK, WB_OUT | WB_SHADE);
    }
}
static void two_paws(float t, float s, float flop) {                                       /* the sheet between both paws, by its bottom corners */
    float x = (rig_hand_x[0] + rig_hand_x[1]) * 0.5f, y = (rig_hand_y[0] + rig_hand_y[1]) * 0.5f, a = atan2f(rig_hand_y[1] - rig_hand_y[0], rig_hand_x[1] - rig_hand_x[0]);
    sp_page_one(x, y, s, a, flop, t, SY - y); rig_grip(0, a, 0.7f); rig_grip(1, a, 0.7f);
}
/* below the curb, looking up at him */
static void low_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = f / 30; pose_rest(p, SX, SY); p->plant = 1; act_idle(p, f, 81, 0.12f);
    float seen = k_pulse(t, T_SEE + 0.05f, 0.5f), gob = k_pulse(t, T_GOB, 0.45f), two = seg(t, 16.6f, 16.7f), pat = k_pulse(t, T_STAY + 0.24f, 0.24f) + k_pulse(t, T_STAY + 0.56f, 0.24f), hand = fa_beat(t, T_STAY + 0.05f, T_STAY + 0.15f, T_RULE, T_RULE + 0.2f), given = seg(t, T_TAKE, T_TAKE + 0.35f), glad = fa_beat(t, T_LIKE + 0.4f, T_LIKE + 0.7f, T_MIND + 0.2f, T_MIND + 0.5f);
    p->turn = -0.42f; act_focus(p, -0.5f, -0.72f, -0.72f, 1); p->eyes = EY_DOT; p->ears = 1 + 0.18f * seen + 0.12f * gob - 0.30f * hand; p->head_dy = -0.7f * seen + 1.4f * pat + 0.8f * hand; p->sq *= 1 - 0.04f * pat; p->browL = p->browR = 0.15f + 0.3f * seen + 0.2f * glad;
    p->mshape = glad > 0.4f ? MO_SMILE : MO_FLAT; p->blush = 0.6f * glad; p->blink = fmaxf(fmaxf(pat > 0.35f, k_pulse(f, 28.9f * 30, 4)), k_pulse(f, (T_MIND + 0.15f) * 30, 4)); p->head_tilt = -0.05f * hand + 0.07f * seg(t, 27.4f, 27.5f) * (1 - given);
    if (two <= 0) { p->armR = 0.43f; p->elbR = -0.14f; p->pawR = PW_HOLD; p->armL = 0.9f; p->pawL = PW_HOLD; rig_contact(p, 0, p->x - 9.0f, p->y - 11.5f, 1, 1); return; }
    p->armL = p->armR = 0.9f; p->pawL = p->pawR = given > 0.3f ? PW_PALM : PW_HOLD; p->lean = -0.06f * (1 - given);
    float hx = p->x - lerp(11.4f, 6.5f, given), hy = p->y - lerp(20.5f, 9.5f, given) + 0.8f * pat; rig_contact(p, 0, hx - 1.0f, hy, 1 - 0.6f * given, 1); rig_contact(p, 1, hx + 5.4f, hy + 0.8f, 1 - 0.7f * given, -1);
}
static void sunny_low(float t) {
    Skin u = sk_sunny(); rig_shadow = PAL_RAMP(RAMP_PEACH, 4); if (t > 16.6f) case_on(SX + 13, SY + 1, 0.95f, 0);
    rig_play(&u, low_pose, NULL, t * 30, NULL);
    if (t < 16.6f) { carry_case(u.s); sp_page_one(rig_hand_x[0], rig_hand_y[0], 0.84f, -0.08f + 0.04f * sinf(t * 2.3f), 0.42f + 0.08f * sinf(t * 2.9f), t, SY - rig_hand_y[0]); rig_grip(0, 0, 0.7f); }
    else if (t < T_TAKE) two_paws(t, 0.86f, 0.30f + 0.06f * sinf(t * 2.7f));
}
static void pool(float x, float y, float rx) { wd_blob(x, y, rx, rx * 0.26f, 0, PAL_RAMP(RAMP_PEACH, 7), 0); wd_blob(x, y, rx * 0.72f, rx * 0.17f, 0, PAL_PAINT(PAINT_LEMON, 2), 0); }

/* ================================================================ the shots */
/* the reverse angle: everybody's face. The light goes past, and comes back */
static const uint8_t FOLK[] = { 18, 3, 21, 30, 2, 22, 32, 12, 20, 7, 29, 15, 33 };
static const float FX[12] = { -64, -42, -19, 25, 46, 66, -72, -52, -31, 33, 52, 71 };      /* a row, and a row in front of it. Nobody stands behind Sunny */
static void face_pose(float f, Pose *p, void *ctx) {
    int i = *(int *)ctx; float t = f / 30, x = FX[i], y = i < 6 ? 1 : 15, far = fabsf(x - 4), dir = x < 4 ? 1.0f : -1.0f;
    float w = seg(t, T_LIT + 0.18f + far * 0.011f, T_LIT + 0.45f + far * 0.011f), up = fa_beat(t, T_UP + 0.25f + far * 0.006f, T_UP + 0.5f + far * 0.006f, 40, 41);
    pose_rest(p, x, y); p->plant = 1; act_idle(p, f, 11 + i * 7, 0.35f); p->turn = 0.25f * dir * fmaxf(w, up); act_focus(p, 0.10f * sinf(i * 2.1f) * (1 - w) + 0.75f * dir * w, 0.2f * sinf(i * 1.7f) * (1 - w) + 0.8f * dir * w, -0.35f * (1 - w) + (i < 6 ? 0.35f : 0.05f) * w - 0.45f * up, 1);
    p->eyes = w > 0.4f && i % 3 == 0 ? EY_WIDE : EY_DOT; p->browL = p->browR = 0.35f * w; p->mshape = w > 0.4f ? (i % 3 == 1 ? MO_O : MO_FLAT) : MO_SMILE; p->mouth = w > 0.4f && i % 3 == 1 ? 0.3f : 0; p->head_tilt = 0.06f * dir * w; p->armL = 0.3f + 0.1f * (i % 3); p->armR = 0.4f - 0.1f * (i % 2);
}
static void faces(float t, int a, int b) { for (int i = a; i < b; i++) { Skin k = sk_citizen(FOLK[i % 13]); k.s *= i < 6 ? 0.98f : 1.0f; rig_shadow = PAL_RAMP(RAMP_PEACH, 4); rig_play(&k, face_pose, &i, t * 30, NULL); } }
static void reverse_angle(float t, float cx, float cy, float z, int lod) {
    wd_cam(cx, cy, z); fs_fair(t, -10, FS_NOFOLK); rig_lod = lod; faces(t, 0, 6); faces(t, 6, 12);
}
static void spot_shot(float t) {
    reverse_angle(t, 0, -14, 1.75f, 1);
    float over = seg(t, 0, T_OVER), back = k_back(t, T_OVER + 0.08f, T_LIT, 1.6f), x = lerp(-92, 58, over) + (t > T_OVER + 0.08f ? (4 - 58) * back : 0), on = seg(t, T_LIT, T_LIT + 0.15f);
    Skin u = sk_sunny(); rig_shadow = PAL_RAMP(RAMP_PEACH, 4); if (on > 0) pool(4, 15.5f, 15); rig_play(&u, lit_pose, NULL, t * 30, NULL); carry_case(u.s);
    sp_page_one(rig_hand_x[0], rig_hand_y[0], 0.86f, -0.08f, 0.42f, t, 14 - rig_hand_y[0]); rig_grip(0, 0, 0.7f); rig_lod = -1;
    st_spot(wd_sx(x), wd_sy(-8), lerp(34, 38, on) - 3 * k_pulse(t, T_LIT, 0.2f), 60);
}
SHOT(a_spot, { spot_shot(ta); })
static void stage(float t, float cx, float cy, float z) { wd_cam(cx, cy, z); rig_lod = z >= 2 ? 1 : 0; st_stand(t, ST_DUSK, 0); st_curb(ST_DUSK); }
static void wide(float t, float cx, float cy, float z) {
    stage(t, cx, cy, z); bones_play(bones_pose, NULL, t * 30, NULL); mayor_rail(t); if (t < 5.2f) feathers(t); crowd_back(t, 20, 1.2f, -104, 46, 8, 3, 999); rig_lod = -1;
}
SHOT(b_rail, { wide(ta, -32, -36, 1.75f); fa_caption("Welcome, welcome!", ta, T1, 5.1f - T1); })
/* he and Sunny in one picture: he is up there, Sunny is down here */
static void two_shot(float t, float cx, float cy, float z) {
    stage(t, cx, cy, z); pool(SX, SY + 1, 15); mayor_rail(t); sunny_low(t); crowd_back(t, 24, 1.15f, -78, 52, 6, 9, SX - 5); rig_lod = -1;
}
SHOT(c_giggs, {
    two_shot(ta, -8, -30.5f, 2.2f);
    fa_caption("I'm Mayor Gigglesworth.", ta, 5.0f, T_GIGGS - 5.0f); fa_caption("Friends call me Giggs.", ta, T_GIGGS, T_ENEMY - T_GIGGS); fa_caption("Enemies don't exist!", ta, T_ENEMY, T_CHEER + 0.15f - T_ENEMY); fa_caption("(gobble)", ta, T_GOB - 0.02f, 0.5f);
})
/* his clipboard, from where he stands. The schedule flips up. Behind it: the clip, and air */
static void wing_tip(float x, float y, float a) {                                           /* two feather fingers and a cuff, close to the lens */
    float ox = wd_cx, oy = wd_cy, oz = wd_z; wd_cam(TW / 2.0f, TH / 2.0f, 1); float c = cosf(a), d = sinf(a);
    wd_line(x - c * 26, y - d * 26, x - c * 90, y - d * 90, 36, FS_INK); wd_line(x - c * 26, y - d * 26, x - c * 90, y - d * 90, 33, PAL_PAINT(PAINT_TEAL, 1)); wd_blob_ol(x - c * 25, y - d * 25, 7, 18, a, PAL_WHITE, FS_INK, WB_OUT | WB_SHADE);
    for (int k = -1; k <= 1; k++) wd_blob_ol(x + c * 9 - d * k * 8, y + d * 9 + c * k * 8, 15, 6.2f, a + k * 0.20f, k ? PAL_PAINT(PAINT_RUST, 2) : PAL_PAINT(PAINT_CARAMEL, 1), FS_INK, WB_OUT | WB_SHADE);
    wd_blob_ol(x - c * 8, y - d * 8, 14, 13, a, PAL_PAINT(PAINT_CARAMEL, 1), FS_INK, WB_OUT | WB_SHADE); wd_cam(ox, oy, oz);
}
static void card_shot(float t) {
    static const uint8_t g[] = { PAL_PAINT(PAINT_LAVENDER, 1), PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_RAMP(RAMP_PEACH, 6) };
    tk_vgrad(0, 0, TW, TH, g, 3); wd_cam(0, 0, 1);
    for (int r = 0; r < 4; r++) for (int k = 0; k < 9; k++) { float x = -128 + k * 32 + (r & 1) * 16, y = -30 + r * 30, s = 1 + r * 0.12f; uint8_t c = FS_PALE[(k * 2 + r) % 5]; wd_blob(x, y + 18 * s, 12 * s, 12 * s, 0, wd_dk(c), 0); wd_blob(x, y, 11 * s, 10 * s, 0, c, 0); for (int q = -1; q <= 1; q += 2) wd_blob(x + q * 7 * s, y - 8 * s, 4 * s, 4 * s, 0, c, 0); }
    float up = seg(t, T_FLIP, T_FLIP + 0.27f), jolt = wd_spring(t * 30, (T_FLIP + 0.27f) * 30, 2.5f, 0.9f, 0.25f); int hop = (int)lroundf(jolt);
    sp_board(hop, 0); tk_rect(33, 22 + hop, 168, 138, PAL_PAINT(PAINT_CARAMEL, 0)); tk_rect(36, 25 + hop, 162, 135, PAL_RAMP(RAMP_WOOD, 5)); for (int k = 0; k < 7; k++) { uint32_t h = tk_hash(k * 31u + 3); tk_rect(40 + (int)(h % 110), 34 + hop + k * 18, 24 + (h >> 8) % 30, 1, PAL_PAINT(PAINT_CARAMEL, 0)); }      /* a clean place, the size of three pages */
    float c = cosf(up * SP_PI);
    if (c > 0.03f) { sp_save(); sp_card(5, 99, 1, 0, 0); sp_turn(29, 16, 178, 144, c, 1); }
    sp_board_clip(hop);
    if (c < -0.03f) { int h = (int)(-c * 40); tk_rect(29, 10 + hop - h, 176, h, PAL_UI_CREAM); tk_frame(29, 10 + hop - h, 176, h + 1, PAL_PAINT(PAINT_CHOCOLATE, 1)); sp_board_clip(hop); }
    float a = t - T_FLIP - 0.22f;                                                         /* air */
    if (a > 0) for (int k = 0; k < 9; k++) { uint32_t h = tk_hash(k * 53u + 9); float r = 10 + (h % 26) + 34 * a, an = h % 628 * 0.01f, q = 5.5f * (1 - a / 0.9f); if (q > 0.6f) wd_blob(-2 + r * cosf(an) * 1.6f, 10 + r * sinf(an) * 0.8f - 14 * a, q, q * 0.8f, 0, PAL_PAINT(PAINT_BONE, 2), 0); }
    wing_tip(18, 112 + hop, 0.10f); { float u = up; if (u < 0.5f) wing_tip(lerp(188, 176, u), lerp(150, 30, u * 2), SP_PI + 0.5f - 0.6f * u); else wing_tip(lerp(176, 214, seg(t, T_FLIP + 0.3f, T_FLIP + 0.6f)), lerp(30, 120, seg(t, T_FLIP + 0.3f, T_FLIP + 0.6f)), SP_PI + 0.2f); }
}
SHOT(d_card, { card_shot(ta); })
/* the smile stays. The eyes don't */
static float board_turn(float t) { return SP_PI * (seg(t, T_SHAKE, T_SHAKE + 0.2f) - seg(t, 15.55f, 15.75f)); }
static void speech(float f, Mayor *m, void *ctx) {
    (void)ctx; float t = f / 30; mayor_default(m, MXR, ST_CURB, 1, f); m->blink = 0; m->flutter = 0.12f; m->articulated = 0;
    float now = fa_beat(t, T2, T2 + 0.3f, T_FOUR - 0.3f, T_FOUR), four = fa_beat(t, T_FOUR - 0.1f, T_FOUR + 0.2f, 13.2f, 13.5f), peek1 = fa_beat(t, 12.55f, 12.63f, 12.85f, 12.93f), down = fa_beat(t, 13.35f, 13.45f, T3 - 0.1f, T3 + 0.02f), shake = fa_beat(t, T_SHAKE, T_SHAKE + 0.15f, 15.5f, 15.65f), look2 = fa_beat(t, 15.62f, 15.72f, T_PAGE - 0.08f, T_PAGE), page = seg(t, T_PAGE, T_PAGE + 0.08f), panic = seg(t, 12.6f, 12.7f);
    m->front = 0.62f - 0.10f * fmaxf(down, fmaxf(peek1, look2)) + 0.30f * page; m->fan = 0.45f + 0.25f * now + 0.45f * page; m->look_x = -0.05f + 0.75f * fmaxf(fmaxf(peek1, down), fmaxf(shake * 0.8f, look2)); m->look_y = 0.05f + 0.8f * fmaxf(fmaxf(peek1, down), fmaxf(shake * 0.8f, look2)) - 0.15f * now;
    m->head_tilt = 0.09f * now - 0.08f * four + 0.12f * down + 0.05f * shake * sinf(t * 31) + 0.14f * look2; m->head_dy = 1.3f * down + 1.5f * look2 + 0.5f * peek1 - 1.4f * page; m->head_dx = 1.2f * down + 1.6f * look2; m->lean = 0.04f * now + 0.05f * down - 0.05f * page;
    m->squash = 1 + 0.03f * now - 0.02f * down + 0.07f * k_pulse(t, T_PAGE, 0.3f) + 0.02f * shake * sinf(t * 31); m->brow_up = 0.7f * now + 0.3f * four * (1 - panic) + 0.9f * page + 0.5f * panic; m->eye_pop = 0.55f * k_pulse(t, T_PAGE - 0.02f, 0.45f) + 0.25f * page;
    m->expr = panic > 0.5f ? MX_FIXED : now > 0.3f ? MX_GRIN : MX_HAPPY; m->mouth = talk1(t); m->hat_stretch = 3.0f * k_pulse(t, T_PAGE, 0.25f); m->sweat = seg(t, 13.5f, 13.8f); m->still = fa_beat(t, 13.85f, 13.9f, T3 - 0.02f, T3);
}
SHOT(e_speech, {
    stage(ta, MXR + 5, -43.5f, 3.5f); Mayor m; mayor_solve(speech, NULL, ta * 30, &m);
    float in = seg(ta, 10.55f, 10.8f); float sh = fa_beat(ta, T_SHAKE + 0.2f, T_SHAKE + 0.25f, 15.45f, 15.55f) * sinf((ta - T_SHAKE) * 44); float show = fa_beat(ta, T_PAGE - 0.05f, T_PAGE + 0.1f, 40, 41);
    float bx = MXR + 13.5f + 1.4f * sh + 1.5f * show; float by = ST_CURB - lerp(18, 20.5f, in) + 2.0f * sh - 5.0f * fa_beat(ta, T_SHAKE, T_SHAKE + 0.2f, 15.5f, 15.75f) - 1.5f * show;
    float a = 0.10f + board_turn(ta) + 0.05f * sh; float fl = fa_beat(ta, T2 + 0.1f, T2 + 0.35f, T_SHAKE - 0.3f, T_SHAKE - 0.05f); float cr = (ta - T2) * 7.5f;
    float nx = lerp(bx + 5.5f, MXR + 24 + 3.4f * cosf(cr) * fl, fl); float ny = lerp(by + 2, ST_CURB - 33 + 3.0f * sinf(cr) * fl - 2 * fa_beat(ta, T_FOUR, T_FOUR + 0.3f, 13.2f, 13.5f), fl);
    mayor_far_hand(&m, bx - 5.0f, by + 1.5f, NULL, NULL); mayor_near_hand(&m, nx, ny, NULL, NULL); mayor_draw(&m);
    sp_clipboard(bx, by, 1.05f, a, 1, 0, 1);
    { float ox = mayor_hand_x[0]; float oy = mayor_hand_y[0]; wd_blob_ol(ox + 0.8f, oy, 2.5f, 1.7f, 0.1f, PAL_PAINT(PAINT_CARAMEL, 1), FS_INK, WB_OUT | WB_SHADE); if (fl < 0.4f) wd_blob_ol(mayor_hand_x[1] - 0.8f, mayor_hand_y[1], 2.5f, 1.7f, -0.1f, PAL_PAINT(PAINT_CARAMEL, 1), FS_INK, WB_OUT | WB_SHADE); }
    if (ta > T_SHAKE + 0.25f && ta < 16.1f) for (int k = 0; k < 4; k++) { float q = ta - T_SHAKE - 0.3f - k * 0.17f; if (q > 0 && q < 0.7f) wd_blob(bx - 3 + k * 2.1f, by + 8 + 16 * q * q, 0.7f - 0.6f * q, 0.6f - 0.5f * q, 0, PAL_PAINT(PAINT_BONE, 1), 0); }
    rig_lod = -1; fa_caption("Now, my speech!", ta, T2, T_FOUR - T2); fa_caption("I've given it four hundred times...", ta, T_FOUR, 13.95f - T_FOUR); fa_caption("...and I can't find a single PAGE.", ta, T3, 2.3f);
})
/* page one, high, in both paws. It drips */
SHOT(f_held, {
    wd_cam(4, -15, 2.6f); fs_fair(ta, -10, FS_NOFOLK); rig_lod = 1; faces(ta, 0, 6); faces(ta, 6, 12); pool(4, 15.5f, 15);
    case_on(17, 15, 0.95f, 0); held_high(ta); rig_lod = -1;
})
SHOT(g_stay, { two_shot(ta, -7, -29, 2.2f); fa_caption("Page one! Oh, I like you.", ta, T4, T_STAY - T4); fa_caption("You can stay.", ta, T_STAY, 1.05f); })
SHOT(h_rule, {
    stage(ta, -13, -41, 3.5f); mayor_rail(ta); sunny_low(ta); rig_lod = -1;
    fa_caption("...Once I've welcomed you.", ta, T_RULE, T_COUNT - T_RULE); fa_caption("Can't count you before the speech.", ta, T_COUNT, 1.65f);
})
/* it says p.1. Behind that: nothing, folded twice */
static void page_shot(float t) {
    tk_clear(PAL_RAMP(RAMP_PEACH, 6)); wd_cam(0, 34, 2.6f); st_ground(ST_DUSK); pool(0, 34, 44); float turn = seg(t, T_BACK, T_BACK + 0.24f), c = cosf(turn * SP_PI), w = fabsf(c), wob = 1.5f * sinf(t * 3); int back = c < 0, y0 = 5 + (int)wob;
    sp_save(); sp_speech_page(33, y0, 174, 170, 1, !back); sp_turn(33, y0, 174, TH - y0, w < 0.02f ? 0.02f : w, 0); float hw = 87 * w;
    if (!back) for (int k = 0; k < 3; k++) { float u = fmodf(t * 0.7f + k * 0.31f, 1); int x = (int)(120 + (-60 + k * 52) * w); if (u > 0.35f) tk_rect(x, 60 + (int)((u - 0.35f) * 150), 2, 3, PAL_PAINT(PAINT_SKY, 1)); }
    sp_mitt(120 - hw - 8, 128, -0.15f, 0, 196, 0.95f, 0, 0); sp_big_thumb(120 - hw + 10, 126, -0.1f, 0.95f, 13); sp_mitt(120 + hw + 8, 128, -2.99f, 240, 196, 0.95f, 0, 0); sp_big_thumb(120 + hw - 10, 126, 0.1f, 0.95f, 13);
}
SHOT(i_pone, { page_shot(ta); fa_caption("It's the rule.", ta, 24.4f, 0.95f); })
/* so there must be a p.2. Not on the back. Not under the suitcase */
static void seek_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = f / 30, down = fa_beat(t, T_CASE - 0.25f, T_CASE, 26.65f, 26.9f), peep = fa_beat(t, T_CASE + 0.05f, T_CASE + 0.3f, 26.55f, 26.7f), up = seg(t, 26.7f, 27.0f);
    pose_rest(p, SX, SY); p->plant = 1; p->turn = lerp(0.15f, 0.55f, down) * (1 - up) - 0.42f * up; p->kneel = 0.75f * down; p->lean = 0.16f * down; act_focus(p, lerp(0.0f, 0.62f, down) * (1 - up) - 0.5f * up, lerp(-0.45f, 0.7f, down) * (1 - up) - 0.75f * up, lerp(0.75f, 0.95f, down) * (1 - up) - 0.75f * up, 1);
    p->head_tilt = 0.12f * down + 0.12f * peep; p->eyes = EY_DOT; p->ears = 1 - 0.15f * down + 0.1f * up; p->mshape = MO_FLAT; p->browL = p->browR = 0.2f + 0.2f * up; p->browR += 0.3f * peep; p->blink = k_pulse(f, 26.72f * 30, 4);
    p->armL = 0.8f; p->pawL = PW_HOLD; rig_contact(p, 0, p->x - 7.5f - 1.0f * up, p->y - 11.5f - 2.0f * up + 3.0f * down, 1, 1); p->armR = 0.6f; p->pawR = PW_HOLD; rig_contact(p, 1, SX + 13 - 3.6f, SY - 6.0f - 3.0f * peep, down, -1);
}
SHOT(j_ptwo, {
    stage(ta, 9, -8, 2.7f); pool(SX, SY + 1, 15); mayor_rail(ta); float lift = fa_beat(ta, T_CASE + 0.03f, T_CASE + 0.28f, 26.5f, 26.68f); Skin u = sk_sunny(); rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    if (lift > 0.02f) wd_blob(SX + 13, SY + 1.0f, 5.6f, 1.2f, 0, PAL_RAMP(RAMP_PEACH, 3), 0);
    case_on(SX + 13 - 1.2f * lift, SY + 1 - 2.2f * lift, 0.95f, 0.42f * lift); rig_play(&u, seek_pose, NULL, ta * 30, NULL);
    sp_page_one(rig_hand_x[0], rig_hand_y[0], 0.84f, -0.12f, 0.45f + 0.08f * sinf(ta * 2.9f), ta, SY - rig_hand_y[0]); rig_grip(0, 0, 0.7f); rig_grip(1, 0, 0.8f); rig_lod = -1;
    fa_caption("I wrote it.", ta, 25.5f, 0.85f); fa_caption("I think.", ta, 26.5f, 0.75f);
})
SHOT(k_eight, { two_shot(ta, -7, -30, 2.2f); fa_caption("Speech at eight o'clock, everybody!", ta, T5, T_LATE - T5); fa_caption("Don't be late!", ta, T_LATE, 0.95f); })
/* one whole pixel, and another, and another */
#define CREEP_Z 2.4f
static void drift_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = f / 30, eye = seg(t, T_DRIFT, T_DRIFT + 0.25f), head = seg(t, T_DRIFT + 0.35f, T_DRIFT + 0.95f), body = seg(t, T_DRIFT + 1.0f, T_DRIFT + 1.7f), him = seg(t, T_LENS + 0.05f, T_LENS + 0.25f);
    pose_rest(p, SX - 4, SY); p->plant = 1; act_idle(p, f, 81, 0.12f * (1 - eye)); p->turn = lerp(-0.42f, 0.45f, body); act_focus(p, lerp(-0.5f, 0.62f, head), lerp(-0.72f, 0.85f, eye), lerp(-0.72f, -0.35f, eye), 1);
    p->eyes = EY_DOT; p->ears = 1 + 0.10f * head; p->head_tilt = 0.05f * head; p->mshape = MO_FLAT; p->browL = p->browR = 0.15f + 0.12f * eye; p->head_dy = -0.5f * him; p->blink = fmaxf(k_pulse(f, (T_DRIFT + 0.32f) * 30, 4), k_pulse(f, 33.6f * 30, 4));
    p->armR = 0.43f; p->elbR = -0.14f; p->pawR = PW_HOLD; p->armL = 0.3f;
}
static void creep(float t, int crowd) {
    int step = (int)floorf((t * 30 - 30.8f * 30 + 0.01f) / 25); if (step < 0) step = 0; if (step > 4) step = 4;
    stage(t, 31 + step / CREEP_Z, -26, CREEP_Z); Skin u = sk_sunny(); pool(SX - 4, SY + 1, 15); rig_shadow = PAL_RAMP(RAMP_PEACH, 4); rig_play(&u, drift_pose, NULL, t * 30, NULL); carry_case(u.s);
    if (crowd) crowd_back(t, 25, 1.15f, -44, 2, 2, 4, 999);
}
SHOT(l_creep, { creep(ta, 1); rig_lod = -1; })
/* and he is in front of it */
#define LX 37.0f
static float frozen(float t) { return t >= T_FREEZE && t < T7 - 0.02f; }
static void lens(float f, Mayor *m, void *ctx) {
    (void)ctx; float t = f / 30, in = k_back(f, T_LENS * 30, T_LENS * 30 + 9, 1.1f); if (t >= T_FREEZE && t < T7 - 0.02f) t = T_FREEZE;      /* everything stops: the words, the wings, him */
    mayor_default(m, lerp(-66, LX, in), 57, 2.5f, f); m->blink = 0; m->flutter = 0.10f;
    float two = fa_beat(t, T6 + 0.55f, T6 + 0.8f, T_THIS - 0.2f, T_THIS), this = fa_beat(t, T_THIS, T_THIS + 0.22f, T7 + 0.05f, T7 + 0.3f), nod = k_pulse(t, 40.05f, 0.3f) + k_pulse(t, 40.5f, 0.3f), wea = fa_beat(t, T7, T7 + 0.15f, 39.75f, 40.0f), never = seg(t, T_NEVER, T_NEVER + 0.1f);
    m->front = fminf(1, 0.2f + 0.8f * in); m->lean = 0.16f * (1 - in); m->squash = 1 + 0.04f * k_pulse(t, T_LENS, 0.3f) + wd_spring(f, T_LENS * 30 + 9, -0.05f, 0.8f, 0.2f) + 0.02f * wea - 0.015f * nod; m->fan = 0.5f; m->still = frozen(f / 30);
    m->armL = 0.9f + 0.7f * two + 0.9f * this; m->armR = 0.9f + 0.7f * two; m->head_tilt = -0.07f * this + 0.05f * wea; m->head_dy = 0.7f * nod; m->look_x = -0.75f * fa_beat(t, T_THIS, T_THIS + 0.12f, T_THIS + 0.6f, T_THIS + 0.75f); m->look_y = 0.05f; m->brow_up = 0.7f * two + 0.6f * wea + 0.4f * nod;
    m->expr = never > 0.5f ? MX_NEUTRAL : t >= T_FREEZE && t < T7 ? MX_FIXED : t >= T_FREEZE - 0.02f && t < T7 + 0.05f ? MX_FIXED : MX_GRIN;
    m->mouth = lip("a1_08_mayor_06", (int)((t - T6) * 30), 95) + lip("a1_08_mayor_07", (int)((t - T7) * 30), 80); if (frozen(f / 30)) m->mouth = 0.62f; if (never > 0.5f) m->look_y = 0;
}
static void in_the_lens(float t) {
    Mayor m; mayor_solve(lens, NULL, t * 30, &m); float s = fminf(t, t >= T_FREEZE && t < T7 - 0.02f ? T_FREEZE : t), this = fa_beat(s, T_THIS, T_THIS + 0.22f, T7 + 0.05f, T7 + 0.3f), other = fa_beat(s, T_THIS + 0.95f, T_FREEZE + 0.35f, T7 + 0.02f, T7 + 0.2f), two = fa_beat(s, T6 + 0.55f, T6 + 0.8f, T_THIS - 0.2f, T_THIS), away = fa_beat(s, T7 + 0.05f, T7 + 0.2f, 39.7f, 39.95f), ax, ay;
    mayor_hand_at(&m, 0, &ax, &ay); float w = fmaxf(this, two); if (w > 0) mayor_far_hand(&m, lerp(ax, this > two ? m.x - 41 : m.x - 25, w), lerp(ay, this > two ? -20.0f : -11.0f, w), NULL, NULL);
    mayor_hand_at(&m, 1, &ax, &ay); w = fmaxf(fmaxf(two, other), away); if (w > 0) mayor_near_hand(&m, lerp(ax, m.x + 25 + 13 * fmaxf(other, away), w), lerp(ay, -11.0f - 9 * other - 6.0f * away + 3.0f * sinf((s - T7) * 24) * away, w), NULL, NULL);
    mayor_draw(&m);
}
SHOT(m_sides, {
    creep(ta, 0); in_the_lens(ta); rig_lod = -1;
    fa_caption("Now, Hellvile Park has two sides.", ta, T6, T_THIS - T6); fa_caption("This side, and...", ta, T_THIS, T7 - T_THIS); fa_caption("...the weather side!", ta, T7, 1.05f); fa_caption("Lovely weather over there.", ta, T7 + 1.05f, 1.05f); fa_caption("Never go.", ta, T_NEVER, 0.6f);
})
/* closer. No wink */
static void deadpan(float f, Mayor *m, void *ctx) {
    (void)ctx; float t = f / 30, hear = fa_beat(t, T_GIG + 0.05f, T_GIG + 0.15f, T9 - 0.2f, T9 - 0.1f), hee = seg(t, T9 - 0.1f, T9), h1 = k_pulse(t, T9 + 0.02f, 0.26f), h2 = k_pulse(t, T9 + 0.42f, 0.30f);
    mayor_default(m, LX, 57, 2.5f, f); m->blink = 0; m->front = 1; m->flutter = 0; m->still = 1 - hee; m->fan = 0.4f; m->armL = m->armR = 0.4f; m->expr = hee > 0.5f ? MX_FIXED : MX_NEUTRAL; m->look_x = 0.95f * hear; m->look_y = 0.02f; m->brow_up = 0.7f * hee; m->head_dy = -0.5f * h1 + 0.35f * h2; m->head_tilt = 0.05f * h1 - 0.06f * h2;
    m->mouth = 0.8f * lip("a1_08_mayor_08", (int)((t - T8) * 30), 78) + (t > T9 ? fmaxf(0.75f * h1, 0.6f * h2) : 0); if (t > 44.55f && t < T9 - 0.1f) m->mouth = 0;
}
SHOT(n_other, {
    stage(ta, 36, -25, 3.3f); mayor_play(deadpan, NULL, ta * 30, NULL); rig_lod = -1;
    fa_caption("We don't talk about the other side.", ta, T8, 2.75f); fa_caption("[the fountain giggles, late]", ta, T_GIG, 0.8f); fa_caption("Hee. Hee.", ta, T9, 0.95f);
})
/* as if nothing had happened */
static void again(float f, Mayor *m, void *ctx) {
    (void)ctx; float t = f / 30, up = k_back(f, T_DOWN * 30 - 3, T_DOWN * 30 + 5, 1.6f), wait = 1 - seg(t, T_DOWN - 0.15f, T_DOWN); mayor_default(m, MXR, ST_CURB, 1, f); m->blink = 0; m->front = 1; m->expr = wait > 0.5f ? MX_FIXED : MX_GRIN; m->fan = 0.35f + 0.8f * up; m->flutter = 0.1f + 0.3f * up; m->armL = m->armR = 0.45f + 2.1f * up; open_wings(m); m->reach = m->reachL = 4 * up; m->mouth = 0.6f * up; m->brow_up = up; m->look_x = -0.8f * fa_beat(t, T_BONE, T_BONE + 0.08f, T_DOWN - 0.12f, T_DOWN);
    if (t > T_DOWN) mayor_act_bob(m, (t - T_DOWN) / BEAT, 1);
}
static void burst(float x, float y, float a) {                                           /* what a hit looks like */
    if (a < 0 || a >= 6) return;
    for (int q = 0; q < 12; q++) { float r = q * 0.5236f + 0.2f, l = (q & 1 ? 26 : 36) + a * 2.2f, i = 14 + a * 3.0f, w = 0.10f * (1 - a / 7); wd_tri(x + cosf(r - w) * i, y + sinf(r - w) * i, x + cosf(r + w) * i, y + sinf(r + w) * i, x + cosf(r) * l, y + sinf(r) * l, q & 1 ? PAL_WHITE : PAL_PAINT(PAINT_LEMON, 1)); }
}
SHOT(o_clack, {
    stage(ta, -78, -36, 2.9f); burst(-84, -37, (ta - T_BONE) * 30); burst(-84, -37, (ta - T_BONE) * 30 - 6);
    bones_play(bones_pose, NULL, ta * 30, NULL); crowd_back(ta, 14, 1.2f, -118, -34, 5, 3, 999); rig_lod = -1; fa_caption("Clack clack!", ta, T_BONE - 0.05f, 0.8f);
})
SHOT(p_again, {
    stage(ta, -32, -36, 1.75f); bones_play(bones_pose, NULL, ta * 30, NULL); Mayor m; mayor_play(again, NULL, ta * 30, &m); his_board(&m, 49); crowd_back(ta, 20, 1.2f, -104, 46, 8, 3, 999); rig_lod = -1;
    tk_confetti(70, 16, (int)((ta - T_DOWN) * 30), 7); tk_confetti(170, 12, (int)((ta - T_DOWN) * 30), 21);
})
/* ================================================================ the sound */
/* HaHaland Day, live: a tune, a bass and a kit */
static void band(double t0, double t1, float vol, double d0, double d1, float duck) {
    static const int mel[16] = { 72, 76, 79, 76, 77, 81, 79, 0, 72, 76, 79, 84, 83, 79, 77, 76 }, bass[4] = { 48, 53, 55, 48 };
    for (int i = 0; ; i++) {
        double t = t0 + i * BEAT / 2; if (t >= t1) break; float v = t >= d0 && t < d1 ? vol * duck : vol;
        if (mel[i % 16]) tk_note(t, BEAT * 0.38, mel[i % 16], TKV_SQ25, v * 0.5f);
        if (i % 2 == 0) tk_note(t, BEAT * 0.8, bass[(i / 8) % 4], TKV_TRI, v * 0.7f);
        if (i % 4 == 0) tk_kick(t, v * 0.4f);
        if (i % 4 == 2) tk_snare(t, v * 0.3f);
        tk_hat(t, v * 0.15f);
    }
}
static void hooray(double t, float len, float vol) { for (int v = 0; v < 12; v++) { double a = t + v * 0.04; int n = 58 + (v * 5) % 19; tk_slide(a, 0.22, n, n + 7, TKV_TRI, vol); tk_slide(a + 0.22, len, n + 7, n + 2, TKV_TRI, vol * 0.7f); } tk_slide(t, len + 0.2, 84, 78, TKV_NOISE, vol * 0.8f); }
void tk_music(void) {
    band(0, T_FREEZE, 0.24f, 3.9, 34.8, 0.55f);
    tk_slide(T_FREEZE, 0.6, 72, 48, TKV_SQ25, 0.14f); tk_slide(T_FREEZE, 0.6, 48, 30, TKV_TRI, 0.18f);                                    /* the band slides down and dies */
    band(T_DOWN, 49.0, 0.30f, 0, 0, 1);
    /* the light */
    tk_slide(0.05, T_OVER, 50, 62, TKV_SINE, 0.05f); tk_slide(T_OVER + 0.08, 0.4, 62, 56, TKV_SINE, 0.05f); tk_note(T_LIT, 0.05, 40, TKV_NOISE, 0.20f); tk_note(T_LIT, 0.12, 88, TKV_SINE, 0.10f);
    for (int k = 0; k < 8; k++) tk_note(T_LIT + 0.25 + k * 0.09, 0.05, 70 + (k * 3) % 8, TKV_NOISE, 0.035f);
    for (int k = 0; k < 3; k++) tk_note(T_LIT + 0.55 + k * 0.42, 0.04, 92 - k * 2, TKV_SINE, 0.06f);                                       /* it drips */
    /* up, and down on it */
    for (int k = 0; k < 6; k++) tk_slide(3.02 + k * 0.155, 0.10, 58, 48, TKV_NOISE, 0.13f);
    tk_note(T_LAND, 0.10, 36, TKV_NOISE, 0.24f); tk_note(T_LAND, 0.14, 43, TKV_TRI, 0.22f);
    babble_line(T1, 3.9f, 64, 0.22f); hooray(T_CHEER, 0.55f, 0.035f);
    for (int k = 0; k < 11; k++) tk_slide(T_GOB + k * 0.030, 0.028, k & 1 ? 64 : 71, k & 1 ? 60 : 66, TKV_SQ25, 0.24f * (1 - k * 0.05f));
    for (int k = 0; k < 2; k++) tk_note(T_PAT + 0.12 + k * 0.18, 0.05, 46, TKV_NOISE, 0.12f);
    /* the clip, and air */
    tk_slide(T_FLIP, 0.2, 60, 82, TKV_NOISE, 0.16f); tk_note(T_FLIP + 0.27, 0.05, 72, TKV_NOISE, 0.16f); tk_slide(T_FLIP + 0.32, 0.45, 96, 84, TKV_NOISE, 0.05f);
    babble_line(T2, 1.0f, 66, 0.22f); babble_line(T_FOUR, 2.0f, 64, 0.22f); babble_line(T3, 1.6f, 66, 0.2f); babble_line(T_PAGE, 0.5f, 74, 0.26f);
    for (int k = 0; k < 6; k++) tk_note(T_SHAKE + 0.2 + k * 0.071, 0.03, 60 + (k & 1) * 5, TKV_NOISE, 0.12f);
    tk_slide(T_UP, 0.16, 62, 74, TKV_NOISE, 0.10f); for (int k = 0; k < 2; k++) tk_note(T_UP + 0.45 + k * 0.4, 0.04, 92 - k * 2, TKV_SINE, 0.09f);
    babble_line(T4, 0.6f, 72, 0.24f); babble_line(T_LIKE, 0.9f, 68, 0.22f); babble_line(T_STAY, 0.8f, 66, 0.22f); for (int k = 0; k < 2; k++) tk_note(T_STAY + 0.28 + k * 0.32, 0.05, 52, TKV_NOISE, 0.10f);
    babble_line(T_RULE, 1.1f, 64, 0.2f); babble_line(T_COUNT, 1.5f, 66, 0.22f); babble_line(24.4, 0.7f, 64, 0.2f); babble_line(25.5, 0.6f, 63, 0.18f); babble_line(26.5, 0.5f, 61, 0.15f);
    tk_slide(T_BACK, 0.12, 72, 64, TKV_NOISE, 0.10f); tk_note(T_CASE + 0.05, 0.04, 52, TKV_NOISE, 0.08f); tk_note(26.62, 0.06, 42, TKV_NOISE, 0.12f);
    tk_slide(T_TAKE, 0.14, 66, 78, TKV_NOISE, 0.10f); tk_note(T_CLIP, 0.03, 84, TKV_SQ12, 0.20f); tk_note(T_CLIP + 0.03, 0.03, 70, TKV_NOISE, 0.16f); tk_slide(T5 - 0.05, 0.2, 60, 72, TKV_NOISE, 0.08f);
    babble_line(T5, 1.4f, 68, 0.24f); babble_line(T_LATE, 0.75f, 70, 0.24f); hooray(T_CHEER2, 0.8f, 0.035f);
    /* he steps into the lens */
    tk_slide(T_LENS, 0.2, 48, 60, TKV_NOISE, 0.12f); tk_note(T_LENS + 0.3, 0.08, 40, TKV_TRI, 0.18f);
    babble_line(T6, 1.7f, 66, 0.24f); babble_line(T_THIS, 0.65f, 66, 0.24f); babble_line(37.9, 0.5f, 68, 0.24f); babble_line(T7, 0.9f, 70, 0.24f); babble_line(39.95, 0.95f, 68, 0.22f); babble_line(T_NEVER, 0.45f, 60, 0.2f);
    line_at("a1_08_mayor_08", T8);
    for (int k = 0; k < 5; k++) tk_slide(T_GIG + k * 0.13, 0.10, 88 - k * 2, 84 - k * 2, TKV_SINE, 0.035f);                               /* far off, at the gate */
    line_at("a1_08_mayor_09", T9);
    line_at("a1_08_bone_01", T_BONE - 0.02);
    for (int k = 0; k < 2; k++) { tk_note(T_BONE + k * 0.2, 0.12, 84 + k * 7, TKV_SQ50, 0.26f); for (int r = 0; r < 6; r++) tk_note(T_BONE + k * 0.2 + r * 0.023, 0.09, 96 - r * 3 + k * 2, TKV_SQ12, 0.09f); }
    tk_sfx(T_DOWN, SFX_FANFARE, 0.22f); hooray(T_DOWN + 0.05, 0.9f, 0.04f);
}

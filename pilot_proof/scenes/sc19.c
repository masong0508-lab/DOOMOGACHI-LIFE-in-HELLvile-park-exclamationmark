/* sc19.c - SC19 (1-06) THE MIDSUMMER GIGGLE, HATTIE'S TENT - DUSK, 16 s.
 * Quiet. A wet page comes up over the front of the crate with two ears behind it,
 * and Hattie takes it without looking, like a prop from a stagehand. The joke. Under
 * the laugh she looks for her next one: there is nothing on it, on either side. A
 * second laugh answers from beyond the Wall, late. "...Yikes." A soft shh, next
 * door. She gives the page back by its one dry corner and tips her mic down. */
#include "fair_acting.h"
#include "fair_set.h"
#include "story_props.h"
#define SHOTS(X) X(a_tent, 1.9) X(b_joke, 5.4) X(c_laugh, 0.7) X(d_page, 1.6) X(e_wall, 4.4) X(f_back, 2.0)
#include "scene_tl.h"
static const float T_UP = 0.45f, T_TAKE = 1.35f, T1 = 2.0f, T_WHO = 3.03f, T2 = 3.87f, T_LAUGH = 7.2f, T_DOWN = 8.0f, T_FLIP = 8.45f, T_FLIP2 = 8.95f, T_WALL = 9.6f, T3 = 11.4f, T_HUSH = 13.0f, T_GIVE = 13.95f, T_MIC = 14.95f;
#define CRATE 13.0f                     /* the front edge of the crate stage */

/* ---------------------------------------------------------------- HATTIE */
static void hattie_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = f / 30;
    float take = fa_beat(t, 0.95f, T_TAKE, T_TAKE + 0.06f, T_TAKE + 0.45f), have = seg(t, T_TAKE, T_TAKE + 0.45f) * (1 - seg(t, T_GIVE - 0.2f, T_GIVE + 0.25f));
    float glance = fa_beat(t, T1 - 0.22f, T1 - 0.06f, T1 + 0.25f, T1 + 0.45f), ask = fa_beat(t, T1 + 0.3f, T1 + 0.65f, T_WHO + 0.45f, T2 - 0.1f);
    float punch = fa_beat(t, T2 - 0.12f, T2 + 0.25f, T2 + 1.2f, T2 + 1.7f), thanks = fa_beat(t, T2 + 2.1f, T2 + 2.5f, T_LAUGH + 0.1f, T_LAUGH + 0.5f);
    float look = fa_beat(t, T_DOWN - 0.25f, T_DOWN, T_WALL - 0.05f, T_WALL + 0.12f), eye = seg(t, T_WALL, T_WALL + 0.13f), head = seg(t, T_WALL + 0.10f, T_WALL + 0.5f), body = seg(t, T_WALL + 0.3f, T_WALL + 0.95f);
    float dry = seg(t, T3 - 0.2f, T3 + 0.2f), hush = seg(t, T_HUSH, T_HUSH + 0.18f), give = fa_beat(t, T_GIVE - 0.15f, T_GIVE + 0.3f, T_GIVE + 0.62f, T_GIVE + 1.0f), tip = seg(t, T_MIC, T_MIC + 0.4f), over = seg(t, T_GIVE - 0.2f, T_GIVE + 0.15f);
    float toward = head * (1 - over);
    pose_rest(p, 0, 0); p->plant = 1; act_idle(p, f, 9, 0.18f);
    p->turn = -0.10f + 0.50f * body * (1 - over) + 0.12f * hush * (1 - over) - 0.20f * give; p->lean = -0.05f * ask + 0.06f * punch + 0.05f * body * (1 - over) - 0.09f * take - 0.13f * give;
    act_focus(p, -0.06f - 0.16f * ask + 0.10f * punch + 0.86f * toward - 0.35f * give - 0.42f * look, -0.05f - 0.2f * ask + (0.95f * eye) * (1 - over) - 0.35f * glance - 0.80f * look - 0.55f * give, 0.05f + 0.10f * ask - 0.20f * eye * (1 - over) + 0.65f * glance + 0.72f * look * (1 - 0.3f * k_pulse(t, T_FLIP2 + 0.25f, 0.3f)) + 0.7f * give + 0.45f * tip, 1);
    p->head_tilt = 0.08f * ask - 0.08f * punch + 0.08f * head * (1 - over) - 0.13f * look; p->head_dy = 0.8f * thanks + 1.2f * look - 0.6f * eye * (1 - head) + 0.5f * dry * (1 - over) + 1.1f * tip;
    p->eyes = EY_DOT; p->browL = 0.25f * ask + 0.40f * eye * (1 - tip) + 0.20f * look; p->browR = 0.15f * ask + 0.20f * eye * (1 - tip) + 0.42f * look * seg(t, T_FLIP2 + 0.2f, T_FLIP2 + 0.35f);
    p->lid = 0.20f * dry * (1 - over) + 0.55f * thanks * (1 - look) + 0.45f * tip; p->blink = fmaxf(k_pulse(f, T_WALL * 30 + 4, 4), fmaxf(k_pulse(f, 1.75f * 30, 4), fmaxf(k_pulse(f, 10.9f * 30, 5), k_pulse(f, 12.6f * 30, 4))));
    p->mouth = lip("a1_06_hattie_01", (int)((t - T1) * 30), 24) + lip("a1_06_hattie_02", (int)((t - T2) * 30), 100) + 0.7f * lip("a1_06_hattie_03", (int)((t - T3) * 30), 18);
    p->mshape = p->mouth > 0.05f ? MO_OPEN : eye > 0.5f ? MO_FLAT : MO_SMILE; p->smile = 0.42f + 0.22f * punch - 0.45f * eye - 0.12f * look; p->sq *= 1 - 0.03f * thanks;
    /* the mic: a fixed grip near the mouth, lowered while she waits for the answer */
    float lower = 0.55f * ask * seg(t, T1 + 0.75f, T_WHO) + 0.55f * fa_beat(t, T_LAUGH - 0.05f, T_LAUGH + 0.4f, T3 - 0.35f, T3 - 0.02f) + 0.7f * seg(t, T3 + 1.0f, T3 + 1.5f) + 0.4f * tip;
    p->armR = 1.05f; p->elbR = -0.9f; p->pawR = PW_HOLD; rig_contact(p, 1, p->x + 4.6f + 1.0f * body * (1 - over) + 1.5f * tip, p->y - 15.2f + 6.4f * fminf(lower, 1.15f), 1, -1);
    /* the other paw: down for the prop without a look, then it is a cue card, and in the end a wet thing held by one corner */
    p->armL = 0.4f + 0.8f * punch * (1 - have); p->elbL = 0.3f; p->pawL = have > 0.1f || take > 0.3f || give > 0.1f ? PW_HOLD : PW_PALM;
    float cx = -8.6f - 1.4f * ask - 3.0f * punch * 0.6f - 0.8f * thanks, cy = -10.8f - 1.2f * ask - 2.6f * punch + 0.6f * look;
    float x = lerp(-6.0f, cx, have), y = lerp(-5.0f, cy, have), w = fmaxf(have, seg(t, 0.95f, T_TAKE) * (1 - seg(t, T_GIVE + 0.7f, T_GIVE + 1.1f)));
    x = lerp(x, -11.6f, fmaxf(take, give)); y = lerp(y, -4.6f, fmaxf(take, give)); rig_contact(p, 0, x, y, w, 1);
}
static void mic(float t) {
    float x = rig_hand_x[1], y = rig_hand_y[1], a = -1.75f + 0.35f * seg(t, T_WALL + 0.2f, T_WALL + 0.8f) * (1 - seg(t, T3 - 0.35f, T3 - 0.02f)) + 1.0f * seg(t, T3 + 1.0f, T3 + 1.5f) * (1 - seg(t, T_GIVE, T_GIVE + 0.3f)) + 3.0f * seg(t, T_MIC, T_MIC + 0.4f) - 0.15f * wd_spring(t * 30, (T_MIC + 0.4f) * 30, 1, 0.5f, 0.15f), dx = cosf(a), dy = sinf(a);
    wd_line(x - 2.4f * dx, y - 2.4f * dy, x + 4.6f * dx, y + 4.6f * dy, 1.5f, FS_INK); wd_line(x - 2.2f * dx, y - 2.2f * dy, x + 4.6f * dx, y + 4.6f * dy, 1.0f, PAL_GRAY_D);
    wd_blob_ol(x + 5.4f * dx, y + 5.4f * dy, 1.8f, 1.8f, a, PAL_GRAY, FS_INK, WB_OUT | WB_SHADE); wd_line(x + 4.4f * dx - 1.2f * dy, y + 4.4f * dy + 1.2f * dx, x + 4.4f * dx + 1.2f * dy, y + 4.4f * dy - 1.2f * dx, 0.6f, PAL_GRAY_L); rig_grip(1, a, 0.9f);
}
/* where the page is while Sunny has it: between two paws, over the edge of the crate */
static float sunny_got(float t) { return seg(t, T_GIVE + 0.62f, T_GIVE + 0.95f); }
static float sunny_paw(float t) {
    float rise = seg(t, T_UP, T_UP + 0.40f), hold = 1 - seg(t, T_TAKE + 0.05f, T_TAKE + 0.32f), again = seg(t, T_GIVE + 0.05f, T_GIVE + 0.35f);
    return lerp(29 + lerp(7, 0, rise) + 0.25f * sinf(t * 2), 3.5f, fmaxf(rise * hold, again)) + 5.0f * sunny_got(t);
}
/* the page in her paw: over (blank), and back (every line run). It never jumps: it goes from paw to paw */
static void her_page(float t) {
    if (t < T_TAKE || t >= T_GIVE + 0.55f) return;
    float a = seg(t, T_FLIP, T_FLIP + 0.22f), b = seg(t, T_FLIP2, T_FLIP2 + 0.22f), turn = a - b, w = fabsf(cosf(turn * 3.1416f)), x = rig_hand_x[0], y = rig_hand_y[0] + 0.6f, give = seg(t, T_GIVE - 0.2f, T_GIVE + 0.1f);
    float s = 1.08f, lean = lerp(-0.10f - 0.12f * fa_beat(t, T2 - 0.1f, T2 + 0.2f, T2 + 1.2f, T2 + 1.7f), -0.42f, give), flop = (0.34f + 0.08f * sinf(t * 2.7f)) * (1 - 0.8f * fa_beat(t, T_FLIP - 0.15f, T_FLIP, T_FLIP2 + 0.2f, T_FLIP2 + 0.5f)) + 0.45f * give;
    float hers = seg(t, T_TAKE, T_TAKE + 0.2f) * (1 - seg(t, T_GIVE + 0.35f, T_GIVE + 0.55f));
    x = lerp(-13.0f, x, hers); y = lerp(sunny_paw(t), y, hers); s = lerp(0.95f, s, hers); lean = lerp(-0.05f, lean, hers); flop = lerp(0.35f + 0.1f * sinf(t * 2.7f), flop, hers);
    sp_page(x, y, s, lean, flop, t, 0.5f - y > 4 ? 0.5f - y : 0, turn > 0.5f, fmaxf(w, 0.08f));
    if (hers > 0.5f) rig_grip(0, 0, 0.8f);
}
static void hattie(float t) { Skin h = sk_hattie(); h.s = 1.1f; rig_shadow = PAL_RAMP(RAMP_WOOD, 4); rig_play(&h, hattie_pose, NULL, t * 30, NULL); her_page(t); mic(t); }

/* ---------------------------------------------------------------- SUNNY, from the back: two ears, and two paws on a page */
static void sunny_back(float t, int before) {
    float rise = seg(t, T_UP, T_UP + 0.40f), hold = 1 - seg(t, T_TAKE + 0.05f, T_TAKE + 0.32f), again = seg(t, T_GIVE + 0.05f, T_GIVE + 0.35f), got = sunny_got(t);
    float look = seg(t, T_WALL + 0.25f, T_WALL + 0.6f) * (1 - seg(t, T_GIVE - 0.2f, T_GIVE)), up = fmaxf(rise * hold, again), x = -15.5f, y = 27 + lerp(7, 0, rise) + 0.25f * sinf(t * 2), hx = x + 1.2f * look, paw = sunny_paw(t);
    uint8_t fur = PAL_PAINT(PAINT_BONE, 2), cloth = PAL_PAINT(PAINT_SKY, 1), od = PAL_PAINT(PAINT_BONE, 0);
    int page = t < T_TAKE ? rise > 0.02f : t >= T_GIVE + 0.55f;
    if (page) sp_page_one(x + 2.5f, paw, 0.95f, -0.05f - 0.3f * got, 0.35f + 0.1f * sinf(t * 2.7f), t, CRATE - paw - 0.5f);
    for (int q = -1; q <= 1; q += 2) if (up > 0.02f) { float px = x + 2.5f + q * 3.2f; wd_line(x + q * 5.4f, y + 9, px, paw, 3.6f, FS_INK); wd_line(x + q * 5.4f, y + 9, px, paw, 2.9f, cloth); wd_blob_ol(px, paw, 2.2f, 2.1f, 0, fur, FS_INK, WB_OUT | WB_SHADE); }
    wd_blob_ol(x, y + 14, 8, 9, 0, cloth, FS_INK, WB_OUT | WB_SHADE);
    for (int q = -1; q <= 1; q += 2) { float a = q * 0.16f + 0.10f * look + 0.03f * sinf(t * 1.7f + q); wd_blob_ol(hx + q * 4.0f + sinf(a) * 7, y - 6 - cosf(a) * 6.5f, 2.3f, 7.4f, a, fur, FS_INK, WB_OUT | WB_SHADE); }
    wd_blob_ol(hx, y, 9.0f, 8.6f, 0, fur, FS_INK, WB_OUT | WB_SHADE); wd_blob(hx - 1.5f, y + 5.5f, 5.5f, 2.2f, 0, od, 0); wd_blob(hx - 1.5f, y + 4.6f, 5.8f, 2.4f, 0, fur, 0);
    (void)before;
}
/* ---------------------------------------------------------------- the tent */
static void tent_in(float t, float glow) {
    static const uint8_t c[] = { PAL_PAINT(PAINT_GRAPE, 0), PAL_PAINT(PAINT_GRAPE, 0), PAL_PAINT(PAINT_ROSE, 0) };
    tk_vgrad(0, 0, TW, TH, c, 3);
    for (int k = -7; k <= 7; k++) { float x = k * 15.0f; wd_quad(x * 0.55f - 4, -84, x * 0.55f + 4.2f, -84, x + 8, 3, x - 7.4f, 3, k & 1 ? PAL_PAINT(PAINT_ROSE, 0) : PAL_PAINT(PAINT_GRAPE, 1), 0); wd_line(x * 0.55f + 4, -84, x + 7.6f, 3, 0.4f, PAL_PAINT(PAINT_GRAPE, 0)); }
    /* the seam at the right, tied: lavender canvas shows through it. The other side of the knot is Miss Lulla's */
    wd_tri(50, -58, 55, 3, 38, 3, PAL_PAINT(PAINT_LAVENDER, 1)); wd_line(50, -58, 38, 3, 0.8f, PAL_PAINT(PAINT_ROSE, 1)); wd_line(50, -58, 55, 3, 0.8f, PAL_PAINT(PAINT_ROSE, 1));
    wd_line(44.6f, -28, 52.4f, -27, 0.9f, PAL_PAINT(PAINT_HONEY, 2)); wd_blob_ol(48.4f, -27.5f, 1.5f, 1.2f, 0.2f, PAL_PAINT(PAINT_HONEY, 2), PAL_PAINT(PAINT_HONEY, 0), WB_OUT); wd_line(48.8f, -27, 50.4f, -22.5f, 0.7f, PAL_PAINT(PAINT_HONEY, 2));
    if (glow > 0) sp_beam(3, -92, 3, lerp(-3, -36, glow), lerp(3, 34, glow), 2);
    wd_rect(-200, 2, 400, 120, PAL_RAMP(RAMP_WOOD, 2), 0);
    /* the crate */
    wd_quad(-46, 2, 46, 2, 58, CRATE, -58, CRATE, PAL_RAMP(RAMP_WOOD, 5), FS_INK); for (int k = -5; k <= 5; k++) wd_line(k * 8.5f, 2, k * 10.6f, CRATE, 0.35f, PAL_RAMP(RAMP_WOOD, 3));
    wd_blob(-1, 6.5f, lerp(16, 31, glow), lerp(3, 5, glow), 0, PAL_RAMP(RAMP_WOOD, 6), 0); wd_blob(-1, 6.5f, lerp(12, 25, glow), lerp(2.2f, 3.8f, glow), 0, PAL_RAMP(RAMP_WOOD, 7), 0);
    wd_rect(-58, CRATE, 116, 10, PAL_RAMP(RAMP_WOOD, 3), FS_INK); for (int k = 0; k < 3; k++) wd_line(-58, CRATE + 2.6f + k * 2.6f, 58, CRATE + 2.6f + k * 2.6f, 0.3f, PAL_RAMP(RAMP_WOOD, 1)); for (int k = -2; k <= 2; k++) wd_rect(k * 27 - 2, CRATE, 4, 10, PAL_RAMP(RAMP_WOOD, 4), FS_INK);
    /* the sign, and bulbs that go round it */
    int px = (int)(wd_z / 1.5f + 0.35f); if (px < 1) px = 1;
    wd_rect(-42, -62, 84, 19, PAL_PAINT(PAINT_CHOCOLATE, 0), FS_INK); wd_rect(-39.5f, -59.5f, 79, 14, PAL_UI_CREAM, PAL_PAINT(PAINT_HONEY, 0));
    for (int k = 0; k < 26; k++) { float u = k / 26.0f * 198, x = u < 80 ? -40 + u : u < 99 ? 40 : u < 179 ? 40 - (u - 99) : -40, y = u < 80 ? -61 : u < 99 ? -61 + (u - 80) * 0.9f : u < 179 ? -44 : -44 - (u - 179) * 0.9f; wd_blob(x, y, 0.9f, 0.9f, 0, ((int)(t * 4) + k) % 3 ? PAL_PAINT(PAINT_LEMON, 2) : PAL_PAINT(PAINT_HONEY, 1), 0); }
    tk_text((int)wd_sx(0) - 54 * px, (int)wd_sy(-58) + px / 2, "HATTIE HAHA, LIVE!", PAL_PAINT(PAINT_MAGENTA, 0), px); tk_text((int)wd_sx(0) - 24 * px, (int)wd_sy(-52), "(mostly)", PAL_PAINT(PAINT_NAVY, 0), px);
}
/* a dozen adults on folding chairs, from behind. They laugh one after the other, and they look round one after the other */
static void audience(float t) {
    static const uint8_t fur[] = { PAL_PAINT(PAINT_CARAMEL, 1), PAL_PAINT(PAINT_BONE, 1), PAL_PAINT(PAINT_HONEY, 1), PAL_PAINT(PAINT_LAVENDER, 1), PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_ROSE, 1) };
    static const uint8_t cloth[] = { PAL_PAINT(PAINT_TEAL, 0), PAL_PAINT(PAINT_GRAPE, 1), PAL_PAINT(PAINT_ROSE, 0), PAL_PAINT(PAINT_HONEY, 0), PAL_PAINT(PAINT_MINT, 0) };
    for (int r = 0; r < 2; r++) for (int i = 0; i < 6 + r; i++) {
        int id = r * 6 + i; float x = r ? -72 + i * 24.0f : -68 + i * 23.5f + (i > 1 ? 14 : 0), y = 34 + r * 9.0f, l = fa_beat(t, T_LAUGH + id * 0.028f, T_LAUGH + 0.18f + id * 0.028f, T_LAUGH + 1.1f, T_LAUGH + 1.9f + id * 0.02f);
        if (!r && x > -28 && x < -2) continue;                                /* a gap in the front row: Sunny is standing in it */
        float b = 1.3f * l * fabsf(sinf((t - T_LAUGH) * 11 + id * 0.9f)), look = seg(t, T_WALL + 0.10f + id * 0.05f, T_WALL + 0.45f + id * 0.05f), hx = x + 1.8f * look + 0.8f * l * sinf((t - T_LAUGH) * 9 + id), hy = y - 14 - b;
        wd_line(x - 5, y + 2, x - 5, y + 14, 0.9f, PAL_GRAY_D); wd_line(x + 5, y + 2, x + 5, y + 14, 0.9f, PAL_GRAY_D);
        wd_blob_ol(x, y - 4 - b * 0.6f, 6.6f, 8, 0, cloth[id % 5], FS_INK, WB_OUT | WB_SHADE);
        for (int q = -1; q <= 1; q += 2) wd_blob_ol(hx + q * 4.2f, hy - 5.4f, 2.2f, id % 3 == 0 ? 5.6f : 2.4f, q * 0.14f + 0.12f * look, fur[id % 6], FS_INK, WB_OUT | WB_SHADE);
        wd_blob_ol(hx, hy, 7.0f, 6.6f, 0.07f * look, fur[id % 6], FS_INK, WB_OUT | WB_SHADE); wd_rect(x - 7, y - 1, 14, 4, PAL_RAMP(RAMP_WOOD, 3), FS_INK);
    }
}
static void stage19(float t, float cx, float cy, float z, int crowd) {
    wd_cam(cx, cy, z); rig_lod = z > 2 ? 2 : 1; float dim = seg(t, T_HUSH + 0.3f, T_HUSH + 1.2f);
    tent_in(t, 1 - 0.75f * dim); hattie(t); sunny_back(t, 0); if (crowd) audience(t); rig_lod = -1;
}
SHOT(a_tent, { stage19(ta, 0, -10, 1.5f, 1); })
SHOT(b_joke, { stage19(ta, -3, -17 - 1.0f * seg(ta, T2, T_LAUGH), 3.0f, 0); fa_caption("Knock knock.", ta, T1, 0.85f); fa_caption("Who's there?", ta, T_WHO, 0.8f); fa_caption("Exactly! Nobody ever says! Thank you, I'm here all night.", ta, T2, 3.4f); })
SHOT(c_laugh, { stage19(ta, 0, -10, 1.5f, 1); })
SHOT(d_page, { stage19(ta, -4, -17, 3.0f, 0); })
/* hold on her: the laugh that answers is late, far away, and just one voice */
SHOT(e_wall, { stage19(ta, lerp(-4, 3, seg(ta, T_WALL, T_WALL + 1.0f)), -17.5f, 3.0f, 0); fa_caption("[a laugh from beyond the Wall, late]", ta, T_WALL, 1.1f); fa_caption("...Yikes.", ta, T3, 0.95f); fa_caption("[a soft shh, next door]", ta, T_HUSH, 0.7f); })
SHOT(f_back, { stage19(ta, -6, -11, 2.5f, 0); })
void tk_music(void) {
    hahaland_bed(0, 16, 0.06f, T_WALL + 0.15, 16);                                                     /* the music ducks to nothing */
    tk_note(T_UP + 0.25, 0.04, 60, TKV_NOISE, 0.05f); tk_slide(T_TAKE, 0.12, 66, 74, TKV_NOISE, 0.07f);      /* the page comes up; she has it */
    babble_line(T1, 0.8f, 66, 0.22f); for (int v = 0; v < 6; v++) babble_line(T_WHO + v * 0.03, 0.75f, 60 + v * 3, 0.06f); babble_line(T2, 3.3f, 66, 0.22f);
    for (int v = 0; v < 9; v++) for (int k = 0; k < 7; k++) tk_slide(T_LAUGH + v * 0.035 + k * 0.17 + (v % 3) * 0.02, 0.1, 66 + v * 2 - k, 62 + v * 2 - k, TKV_TRI, 0.04f * (1 - k * 0.11f));
    tk_slide(T_FLIP, 0.10, 72, 64, TKV_NOISE, 0.06f); tk_slide(T_FLIP2, 0.10, 64, 72, TKV_NOISE, 0.06f);          /* over; and back */
    for (int k = 0; k < 4; k++) tk_slide(T_WALL + k * 0.18, 0.12, 56 - k, 52 - k, TKV_TRI, 0.035f);               /* one voice, far, filtered */
    babble_line(T3, 0.6f, 63, 0.16f); tk_slide(T_HUSH, 0.7, 112, 99, TKV_NOISE, 0.075f);
    tk_note(T_GIVE + 0.1, 0.05, 88, TKV_SINE, 0.05f); tk_note(T_GIVE + 0.45, 0.05, 86, TKV_SINE, 0.05f); tk_note(T_MIC + 0.4, 0.06, 50, TKV_NOISE, 0.07f);
}

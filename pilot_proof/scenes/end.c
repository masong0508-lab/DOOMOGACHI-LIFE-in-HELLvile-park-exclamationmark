/* end.c - THE END OF THE EPISODE, in three parts.
 * SC57, SC58 the tag "Morning" (35 s): the key from the muffin, a pink door made of jelly, one empty room. Then Nana, with a dish that came back.
 * SC59 the end credits (30 s). SC60 the button at the sealed gate (10 s): "...needs salt."
 * The room is in home_set.h. HOME is played at 84, so a beat is 0.714 s and the first 15 seconds are seven bars: the lock, the door,
 * the suitcase and the key on its nail fall on beats or between two of them. */
#include "acting_caption.h"
#include "story_props.h"
#include "freeze_set.h"
#include "gate_set.h"
#include "bake_set.h"
#include "home_set.h"
#include "dippinn_mark.h"
#define SHOTS(X) \
    X(a_key, 1.3) X(b_door, 1.7) X(c_room, 1.3) X(d_face, 0.7) X(e_take, 0.6) X(f_in, 1.9) X(g_nail, 2.0) X(h_window, 0.8) X(i_sill, 4.7) \
    X(j_knock, 0.8) X(k_ears, 0.6) X(l_open, 2.1) X(m_morning, 2.4) X(n_sill, 1.3) X(o_shake, 1.6) X(p_just, 1.0) X(q_dish, 0.7) X(r_above, 1.0) \
    X(s_somebody, 2.0) X(t_thumb, 1.1) X(u_look, 0.8) X(v_nubs, 1.9) X(w_ah, 0.7) X(x_teeth, 2.0) X(credits, 30.0) X(button, 10.0)
#include "scene_tl.h"
#undef SHOT
#define SHOT(name, ...) \
    void scene_##name(int f, int n) { float ta = (float)tk_scene_start(#name) + f / 30.0f; (void)n; pa_reset(); rig_lod = -1; rig_shadow = 0; __VA_ARGS__ pa_reset(); } \
    void scene_##name##_audio(double t0, double dur) { (void)t0; (void)dur; }
#define bump fz_bump
#define P2(p, k) PAL_PAINT(p, k)
#define BEAT (60 / 84.0f)
#define T_CLICK (1.5f * BEAT)
#define T_OPEN (2.0f * BEAT)
#define T_POP 5.36f
#define T_SHUT (9 * BEAT)                                              /* the answer begins here: the door, the suitcase, the key, one on every beat */
#define T_THUD (10 * BEAT)
#define T_HANG (11 * BEAT)
#define T_HORN (12 * BEAT)                                             /* the button. It lasts one swing */
#define T_SILL (14 * BEAT)
#define T_TOK 11.0f
#define T_PLOP (16 * BEAT)
#define T_TURN (13.5f - 13 / 30.0f)
#define JW 23.5f                                                       /* jelly: 267 thousandths of a second there and back */
#define KEYS 0.66f
#define NUB 0.50f                                                      /* its two horns, this morning */
#define T_KN(k) (15.5f + 0.5f * (k))
#define T_O2 17.0f
#define N4 18.52f                                                      /* Morning, sweet pea. */
#define T_TAKE 20.22f
#define T_TUP 21.45f
#define T_SHAKE 22.74f
#define N5 23.86f                                                      /* Just muffin. */
#define T_TING 25.27f
#define N1 26.56f                                                      /* Somebody returned my dish. */
#define T_RUB 28.93f
#define T_TIK1 31.00f
#define T_TIK2 31.34f
#define N2 32.42f                                                      /* Ah. */
#define N3 33.02f                                                      /* ...He's teething. */

/* ================================================================ the door, all through the first morning */
static HmDoor door1(float t) {
    HmDoor d = { 0 };
    if (t < T_OPEN) { const float a = t - T_CLICK; if (a > 0) { d.sx = 0.55f * expf(-7 * a); d.px = JW * a; } return d; }
    if (t < T_POP + 0.13f) {
        const float a = t - T_OPEN, q = a - 0.30f; d.a = 1.98f * k_ease(t, T_OPEN, T_OPEN + 0.34f) + (q > -0.08f ? 0.36f * expf(-3.2f * fmaxf(q, 0)) * sinf(JW * 0.55f * fmaxf(q, 0)) : 0); d.sw = 0.44f * seg(a, 0.02f, 0.22f) * expf(-1.55f * fmaxf(q, 0)); d.ph = JW * a + 0.4f; return d;
    }
    if (t < T_SHUT) { const float u = (t - T_POP - 0.13f) / (T_SHUT - T_POP - 0.13f); d.a = 1.98f * (1 - powf(u, 1.9f)); d.sw = 0.30f * seg(u, 0, 0.4f); d.ph = JW * (t - T_POP) * 0.8f; return d; }
    { const float a = t - T_SHUT; d.a = -0.10f * expf(-5 * a) * sinf(JW * a); d.sw = 0.17f * expf(-1.25f * a); d.ph = JW * a + 2; d.sx = 2.1f * expf(-0.62f * a); d.px = JW * a; return d; }
}
static float morning(float t) { return t < T_OPEN ? 0.10f : t < T_SHUT - 0.3f ? lerp(0.10f, 0.45f, seg(t, T_OPEN, T_OPEN + 0.34f)) : lerp(0.45f, 0.58f, seg(t, 9.7f, 9.71f)); }

/* ================================================================ SUNNY. f = how big things are where they stand */
static void pet_on(float hx, float ty, float s, float t, float lx, float ly, float sq) { Pet q; rig_pet_rest(&q, hx, ty + 1.35f * s / 0.92f, 0.66f * s / 0.92f, t * 30); q.horn = NUB; q.look_x = lx; q.look_y = ly; q.sq = sq; rig_shadow = 0; rig_pet_draw(&q); }
static void luggage(float s, float a, int bundle) {                    /* in the paw on the left: the suitcase, and the towel tied to its handle */
    const float hx = rig_hand_x[0], hy = rig_hand_y[0]; sp_case_on(hx - 0.2f * s + 8 * s * sinf(a), hy + 7.9f * s, 0.92f * s, a); if (bundle) hm_bundle(hx - 2.6f * s, hy + 1.0f * s, 0.62f * s, a * 1.6f + 0.12f); wd_blob_ol(hx, hy, 1.75f * s, 1.55f * s, 0, P2(PAINT_BONE, 2), INK, WB_OUT | WB_SHADE);
}
/* in the doorway: the first look. They stand on the step */
static void look_pose(float f, Pose *p, void *ctx) {
    (void)ctx; const float t = f / 30; ca_pose(p, 0, 0, 0.05f, 0, 0); act_idle(p, f, 12, 0.5f); p->blink = bump(t, 4.02f, 0.16f); p->mshape = MO_FLAT; p->armL = 0.34f; p->armR = 0.40f; p->pawL = PW_HOLD;
    const float pull = k_ease(t, T_OPEN + 0.02f, T_OPEN + 0.20f) * (1 - k_ease(t, T_OPEN + 0.20f, T_OPEN + 0.46f)), oh = bump(t, T_OPEN + 0.10f, 0.9f), cr = seg(t, 4.30f, 4.38f) * (1 - seg(t, 4.52f, 4.60f)), wi = seg(t, 4.52f, 4.62f), happy = seg(t, 4.74f, 4.86f);
    p->armR = lerp(p->armR, 1.45f, pull); p->elbR = -0.25f * pull; p->lean += 0.06f * pull; p->ears = 1 + 0.10f * oh + 0.10f * happy; p->browL = p->browR = 0.14f + 0.30f * oh + 0.22f * wi;
    float gx = 0, gy = 0.05f, yaw = 0.05f; if (t > 2.1f && t < 3) { gx = 0.5f * sinf((t - 2.1f) * 3.5f); gy = -0.15f; yaw = 0.16f * sinf((t - 2.1f) * 3.5f); } if (t > 3 && t < 4.3f) { const float u = seg(t, 3.25f, 3.5f) - 2 * seg(t, 3.75f, 4.0f); yaw = 0.34f * u; gx = 0.7f * u; }
    gx = lerp(lerp(gx, 0.85f, cr), -0.28f, wi); gy = lerp(lerp(gy, 0.45f, cr), -0.30f, wi); yaw = lerp(lerp(yaw, 0.26f, cr), -0.08f, wi); act_focus(p, yaw, gx, gy, 1); if (happy > 0) { p->mshape = MO_SMILE; p->smile = 0.9f * happy; p->blush = 0.9f * happy; p->sq = 1 + 0.03f * bump(t, 4.74f, 0.3f); if (happy > 0.5f) p->eyes = EY_HAPPY; }
}
static void sunny_step(float t) {                                      /* at (0, 0) */
    Skin k = sk_sunny(); k.s = 0.92f; Pose p; rig_play(&k, look_pose, NULL, t * 30, &p); const float hx = rig_head_x, ty = rig_top_y; luggage(0.92f, 0.05f * sinf(t * 5) * expf(-1.2f * fmaxf(0, t - 1.6f)), 1); pet_on(hx, ty, 0.92f, t, t > 4.4f || (t > 2.3f && t < 4.0f) ? -0.4f : 0.3f, 0, 1);
}

/* ================================================================ the pictures */
static void door_room(const HmDoor *d, float v, float day, int who, float t) {
    hm_cx = 0; wd_rect(-200, -200, 400, 200, HM_WALL, 0); hm_floor(); hm_skirting(-200, 200); hm_corners(-50, 62); hm_nail();
    HmSun s = { HM_DOOR, v, 0.40f, 0.16f, d, who ? 1 : -1, 0, 0, 0 }; if (who) hm_silhouette(sunny_step, t); hm_sunlight(&s); hm_dawn(t, day);
}
static void leaf_and_frame(const HmDoor *d, float v) { const uint8_t *T = hm_tab(HM_THINGS, v); if (d->a > 0.5f) { hm_frame(T); hm_leaf(d, hm_tab(HM_THINGS, d->a > 1.4f ? 0.9f : 0.7f)); } else { hm_leaf(d, hm_tab(HM_THINGS, 1)); hm_frame(T); } }
/* the key from the side: c = 1 teeth down, -1 teeth up: half a turn goes through 0. It points to the right */
static void flat_key(float x, float y, float s, float c, uint8_t k) {
    for (int i = 0; i < 14; i++) { const float a = i * SP_PI / 7, b = a + SP_PI / 7; wd_line(x + 1.75f * s * cosf(a), y + 1.75f * s * sinf(a) * (0.12f + 0.88f * fabsf(c)), x + 1.75f * s * cosf(b), y + 1.75f * s * sinf(b) * (0.12f + 0.88f * fabsf(c)) + 0.01f, 1.15f * s, k); }
    wd_rect(x + 1.8f * s, y - 0.55f * s, 5.9f * s, 1.1f * s, k, 0); for (int q = 0; q < 2; q++) { const float h = (1.9f + 0.4f * q) * s * c, X = x + (4.4f + 2.0f * q) * s; if (fabsf(h) > 0.4f * s) wd_rect(X, h > 0 ? y : y + h, 1.1f * s, fabsf(h), k, 0); }
}
/* outside: a shape with two ears, and a key. All of it through pink jelly */
static float key_x(float t) { return lerp(1.2f, 5.7f, k_ease(t, 0.36f, 0.72f)); }
static float key_c(float t) { return cosf(SP_PI * k_ease(t, 0.84f, T_CLICK)); }
#define KEY_Y (HM_LOCKV - HM_H + 0.4f)
static void shape_out(float t) {
    Skin k = sk_sunny(); k.s = 0.92f; Pose p; ca_pose(&p, -7.6f, 0, 0.55f, 0.8f, 0.3f); act_focus(&p, 0.55f, 0.9f, 0.35f, 1); act_idle(&p, t * 30, 3, 0.5f); p.pawR = PW_HOLD; p.lean = 0.05f; rig_contact(&p, 1, key_x(t) - 1.2f, KEY_Y + 0.6f, 1, -1); rig_draw(&k, &p, NULL, t * 30); pet_on(rig_head_x, rig_top_y, 0.92f, t, 0.6f, 0, 1);
}
SHOT(a_key, {
    const HmDoor d = door1(ta); wd_cam(1.5f, -24.0f, 4.9f); door_room(&d, 0.10f, 0, 0, ta); hm_leaf(&d, hm_tab(HM_THINGS, 1));
    hm_people(); shape_out(ta); flat_key(key_x(ta), KEY_Y, 0.72f, key_c(ta), 1); hm_behind(); hm_people(); flat_key(key_x(ta), KEY_Y, 0.72f, key_c(ta), 1); hm_behind(); hm_frame(hm_tab(HM_THINGS, 0.10f));
    const float in = seg(ta, 0.58f, 0.70f), lx = HM_XH + HM_KNOBU, ly = HM_LOCKV - HM_H - 0.55f; if (in < 1) { nf_halo(lx, ly, 0.3f, 3.2f * (1 - in), P2(PAINT_LEMON, 2), 0.8f * (1 - in)); wd_blob(lx, ly, 0.62f * (1 - in), 0.62f * (1 - in), 0, PAL_WHITE, 0); }
    if (ta >= T_CLICK && ta < T_CLICK + 0.2f) for (int k = 0; k < 3; k++) { const float a = -0.9f - k * 0.55f, r = 3.4f + 9 * (ta - T_CLICK); wd_line(lx + r * cosf(a), ly + r * sinf(a), lx + (r + 1.3f) * cosf(a), ly + (r + 1.3f) * sinf(a), 0.01f, PAL_WHITE); }
    if (ta < 13 / 30.0f) hm_fade(1 - ta * 30 / 13);
})
SHOT(b_door, {
    const HmDoor d = door1(ta); const float v = morning(ta); wd_cam(-5, -20, 2.25f); door_room(&d, v, 0, ta > T_OPEN, ta); if (d.a <= 0.5f) { hm_people(); sunny_step(ta); hm_people_lit(0.25f); } else { hm_frame(hm_tab(HM_THINGS, v)); hm_people(); sunny_step(ta); hm_people_lit(lerp(0.15f, 0.85f, seg(ta, 1.6f, 2.5f))); hm_rim(150, -200, P2(PAINT_LEMON, 2)); }
    leaf_and_frame(&d, v); if (d.a > 1.45f) { float x, y; const float s = hm_leaf_pt(&d, HM_KNOBU, HM_LOCKV + 0.4f, 0.4f, &x, &y); sp_key(x + 7.2f * KEYS * s * 0.93f, y, KEYS * s, SP_PI, 0, P2(PAINT_BUBBLEGUM, 1), INK); }
})
static void window_room(float v, float day, const HmDoor *d, int who, float t, float vt) {
    hm_cx = -4; wd_rect(-200, -200, 400, 200, HM_WALL, 0); hm_floor(); hm_skirting(-200, 200); hm_corners(-58, 50); hm_crate(-37, 8); if (who) hm_silhouette(sunny_step, t);
    HmSun s = { HM_WINDOW, v, 0.40f, 0.10f, d, who ? 1 : -1, 0, 0, 0 }; hm_sunlight(&s); hm_window(vt, day, hm_tab(HM_THINGS, v + 0.35f)); hm_sill(hm_tab(HM_THINGS, v + 0.35f));
}
SHOT(c_room, { wd_cam(-4, -17, 1.75f + 0.05f * seg(ta, 3, 4.3f)); window_room(0.34f, 0, 0, 1, ta, ta); })
SHOT(d_face, { const HmDoor d = door1(ta); wd_cam(0, -25.5f, 4.3f); door_room(&d, 0.45f, 0, 0, ta); hm_frame(hm_tab(HM_THINGS, 0.45f)); hm_people(); sunny_step(ta); hm_people_lit(0.95f); hm_rim(150, -200, P2(PAINT_LEMON, 2)); leaf_and_frame(&d, 0.45f); })
/* ------------------------------------------------ the key comes out. The door would have liked to keep it */
static float pull1(float t) { return t < T_POP ? 2.6f * k_ease(t, T_POP - 0.20f, T_POP) : 0; }
static HmDoor door_pull(float t) { HmDoor d = door1(t); d.a -= 0.050f * pull1(t); if (t > T_POP) { const float a = t - T_POP; d.a += 0.11f * expf(-9 * a) * sinf(JW * 1.5f * a); d.sw += 0.16f * expf(-7 * a); d.ph += 30 * a; } return d; }
SHOT(e_take, {
    const HmDoor d = door_pull(ta); float lx, ly; HmDoor d0 = door1(5.2f); hm_cx = 0; const float s0 = hm_leaf_pt(&d0, HM_KNOBU, HM_LOCKV + 0.4f, 0.4f, &lx, &ly); wd_cam(lx + 7.5f, ly - 0.6f, 5.9f); door_room(&d, 0.5f, 0, 0, ta); hm_frame(hm_tab(HM_THINGS, 0.5f)); hm_leaf(&d, hm_tab(HM_THINGS, 0.95f));
    float x, y; const float s = hm_leaf_pt(&d, HM_KNOBU, HM_LOCKV + 0.4f, 0.4f, &x, &y), K = KEYS * s0, out = k_ease(ta, T_POP, T_POP + 0.20f), kx = ta < T_POP ? x + 7.2f * KEYS * s * 0.93f : lerp(x + 7.2f * KEYS * s * 0.93f, lx + 24, out), ky = ta < T_POP ? y : lerp(y, ly + 6, out), ka = SP_PI + 0.35f * out;
    sp_key(kx, ky, K, ka, 0, P2(PAINT_BUBBLEGUM, 1), INK); wd_blob_ol(x + 0.1f * s, y, 0.62f * s, 1.15f * s, 0, INK, 0, 0);
    const float in = k_ease(ta, 4.94f, 5.12f), sh = ta > 5.16f && ta < T_POP ? 0.5f * sinf(ta * 88) : 0, px = lerp(252, wd_sx(kx + 1.4f * K) + 13, in) + sh, py = lerp(150, wd_sy(ky) + 1, in); sp_mitt(px, py, SP_PI + 0.06f, px + 92, py + 54, 0.92f, 0.10f * (1 - in), -1); sp_key(kx, ky, K, ka, 0, P2(PAINT_BUBBLEGUM, 1), INK);
    wd_cam(120, 80, 1); wd_blob_ol(px - 10.5f, py + 5.5f, 7.6f, 5.2f, 0.10f, P2(PAINT_BONE, 2), INK, WB_OUT | WB_SHADE);
    if (ta >= T_POP && ta < T_POP + 0.24f) { const float a = (ta - T_POP) / 0.24f; wd_cam(lx + 7.5f, ly - 0.6f, 5.9f); const float X = wd_sx(x), Y = wd_sy(y); wd_cam(120, 80, 1); for (int k = 0; k < 7; k++) { const float g = -1.2f + k * 0.42f, r = 9 + 15 * a; wd_blob(X + r * cosf(g), Y + r * sinf(g) + 10 * a * a, 1.7f * (1 - a), 1.7f * (1 - a), 0, k & 1 ? P2(PAINT_BUBBLEGUM, 2) : PAL_WHITE, 0); } }
})
/* ------------------------------------------------ in. F = how much bigger things are one step into the room */
#define F1 (95 / 85.0f)
#define IN_X 32.5f
static void in_pose(float f, Pose *p, void *ctx) {
    (void)ctx; const float t = f / 30; ca_pose(p, 9, 20 * (F1 - 1), 0.26f, 0.5f, 0.05f); act_idle(p, f, 12, 0.5f); act_walk_to(p, f, 5.36f * 30, 6.50f * 30, 9, IN_X, 6); p->blink = bump(t, 6.50f, 0.15f) + bump(t, 7.22f, 0.14f);
    const float dn = k_ease(t, 6.66f, T_THUD) * (1 - k_ease(t, T_THUD + 0.05f, T_THUD + 0.24f)), up = k_ease(t, T_THUD + 0.10f, T_THUD + 0.28f), oh = bump(t, T_SHUT, 0.34f);
    p->kneel += 0.55f * dn; p->lean -= 0.15f * dn; p->ears += 0.10f * oh + 0.06f * up; p->browL = p->browR = 0.14f + 0.22f * oh + 0.10f * up; p->mshape = MO_SMILE; p->smile = 0.55f;
    act_focus(p, lerp(lerp(0.26f, -0.16f, dn), -0.20f, up), lerp(lerp(0.5f, -0.55f, dn), -0.75f, up), lerp(lerp(0.05f, 0.75f, dn), -0.42f, up), 1); p->pawL = PW_HOLD; p->pawR = PW_HOLD;
    p->armR = lerp(0.62f, 1.05f, up); p->elbR = lerp(-0.95f, -1.55f, up);
}
SHOT(f_in, {
    const HmDoor d = door1(ta); wd_cam(6.5f, -19.5f, 2.25f); door_room(&d, 0.56f, 0, 0, ta); const uint8_t *T = hm_tab(HM_THINGS, 0.56f); if (d.a > 0.5f) { hm_frame(T); hm_leaf(&d, hm_tab(HM_THINGS, d.a > 1.4f ? 0.95f : 0.72f)); } else { hm_leaf(&d, hm_tab(HM_THINGS, 1)); hm_frame(T); }
    Skin k = sk_sunny(); k.s = 0.92f * F1; Pose p; in_pose(ta * 30, &p, NULL); hm_ground(p.x + 0.5f, 20 * (F1 - 1) + 0.4f, 11, 1.7f, 3); const float cx0 = IN_X - 10.4f, ud = k_ease(ta, 6.66f, T_THUD), by0 = 20 * (F1 - 1); if (ud > 0.1f) hm_ground(cx0, by0 + 0.3f, 6.4f, 0.9f, 3);
    hm_people(); rig_play(&k, in_pose, NULL, ta * 30, &p); const float hx = rig_head_x, ty = rig_top_y, hit = ta > T_THUD ? 0.10f * expf(-14 * (ta - T_THUD)) * cosf(60 * (ta - T_THUD)) : 0;
    { const float kx = rig_hand_x[1], ky = rig_hand_y[1]; sp_key(kx + 0.5f, ky - 2.6f, KEYS * F1, 1.35f, 0, P2(PAINT_BUBBLEGUM, 1), INK); wd_blob_ol(kx, ky, 1.9f * F1, 1.6f * F1, 0, P2(PAINT_BONE, 2), INK, WB_OUT | WB_SHADE); }
    { const float s = 0.92f * F1, cx = lerp(rig_hand_x[0], cx0, ud), cy = lerp(rig_hand_y[0] + 7.9f * s, by0 - 0.3f * hit, ud); sp_case_on(cx, cy, s, 0.03f * sinf(ta * 9) * (1 - ud)); if (ta < T_THUD + 0.06f) { hm_bundle(rig_hand_x[0] - 2.6f * s, rig_hand_y[0] + 1.0f * s, 0.62f * s, 0.12f); wd_blob_ol(rig_hand_x[0], rig_hand_y[0], 1.75f * s, 1.55f * s, 0, P2(PAINT_BONE, 2), INK, WB_OUT | WB_SHADE); } else { const float s1 = 0.62f * s; hm_bundle(rig_hand_x[0] + 0.2f, rig_hand_y[0] + 1.0f, s1, 0.1f); wd_blob_ol(rig_hand_x[0], rig_hand_y[0], 1.75f * s, 1.55f * s, 0, P2(PAINT_BONE, 2), INK, WB_OUT | WB_SHADE); } }
    pet_on(hx, ty, 0.92f * F1, ta, lerp(0.6f, -0.5f, seg(ta, 6.4f, 6.55f)), 0, 1 + 0.10f * bump(ta, T_SHUT, 0.2f) - 0.08f * bump(ta, T_THUD, 0.16f)); hm_people_lit(0.92f);
    if (ta > T_THUD && ta < T_THUD + 0.3f) { const float a = (ta - T_THUD) / 0.3f; for (int q = -1; q <= 1; q += 2) for (int n = 0; n < 2; n++) nf_halo(cx0 + q * (6.5f + 3.5f * a + n), by0 - 0.8f - n * 0.7f - a, 0.3f, 1.5f * (1 - a) + 0.2f, PAL_RAMP(RAMP_PEACH, 7), 0.8f * (1 - a)); }
})
/* ------------------------------------------------ one nail. What hangs there is the first thing of Sunny's in this house */
#define KEYN 0.96f
static float swing1(float t) { const float a = t - T_HANG; return a < 0 ? 0 : 0.34f * expf(-0.42f * a) * sinf(2 * SP_PI * a / BEAT + 0.5f) - 0.163f * expf(-9 * a); }
static void key_horns(float x, float y, float s, float a, float g) { const float d = cosf(a) * s, e = sinf(a) * s; if (g < 0.05f) return;
#define KY(u, v) x + (u) * d - (v) * e, y + (u) * e + (v) * d
    for (int q = -1; q <= 1; q += 2) { wd_tri(KY(-1.4f, q * 0.5f), KY(-0.9f, q * 2.2f), KY(-1.5f - 1.9f * g, q * 2.6f), INK); wd_tri(KY(-1.5f - 0.8f * g, q * 1.3f), KY(-1.3f - 1.0f * g, q * 2.7f), KY(-1.5f - 3.1f * g, q * 1.9f), INK); }
#undef KY
}
SHOT(g_nail, {
    const HmDoor d = door1(ta); wd_cam(21.2f, -23.6f, 6.4f); door_room(&d, 0.62f, 0, 0, ta); hm_leaf(&d, hm_tab(HM_THINGS, 1)); hm_frame(hm_tab(HM_THINGS, 0.62f));
    const float to = k_ease(ta, 7.42f, 7.74f), on = k_ease(ta, 7.74f, T_HANG), th = swing1(ta), g = seg(ta, T_HORN, T_HORN + 0.10f) * (1 - seg(ta, T_HORN + BEAT - 0.10f, T_HORN + BEAT)); float a = SP_PI / 2 + th, kx = HM_NAILX - 1.25f * KEYN * sinf(th), ky = HM_NAILY + 1.25f * KEYN * cosf(th);
    if (ta < T_HANG) { const float ax = lerp(13, 0.9f, to), ay = lerp(11, -1.1f, to); kx = HM_NAILX + lerp(ax, 0, on); ky = HM_NAILY + lerp(ay, 1.25f * KEYN, on); a = lerp(1.20f, SP_PI / 2, on); }
    { const float ds = ta < T_HANG ? lerp(7, 4.3f, to) : 4.3f; hm_people(); sp_key(kx + ds, ky + 0.25f * ds, KEYN * (1 + 0.10f * g), a, 0, INK, INK); key_horns(kx + ds, ky + 0.25f * ds, KEYN * 1.10f, a, g); hm_shadow(4); }
    sp_key(kx, ky, KEYN, a, 0, P2(PAINT_BUBBLEGUM, 1), INK); { const float c = cosf(a), s = sinf(a); wd_line(kx + 2.2f * KEYN * c + 0.25f * s, ky + 2.2f * KEYN * s - 0.25f * c, kx + 6.5f * KEYN * c + 0.25f * s, ky + 6.5f * KEYN * s - 0.25f * c, 0.01f, P2(PAINT_BUBBLEGUM, 2)); }
    wd_blob_ol(HM_NAILX, HM_NAILY, 0.72f, 0.72f, 0, P2(PAINT_SILVER, 1), INK, WB_OUT); wd_blob(HM_NAILX - 0.2f, HM_NAILY - 0.22f, 0.22f, 0.22f, 0, PAL_WHITE, 0);
    const float go = k_ease(ta, T_HANG + 0.03f, T_HANG + 0.30f); if (go < 1) { const float hx = lerp(wd_sx(kx + 5.6f * KEYN * cosf(a)) + 4, 262, go); const float hy = lerp(wd_sy(ky + 5.6f * KEYN * sinf(a)) + 6, 150, go); sp_mitt(hx, hy, -2.15f + 0.1f * go, hx + 74, hy + 96, 0.86f, 0.5f * seg(go, 0, 0.3f), -1); if (ta < T_HANG + 0.03f) { const float c = cosf(a), s = sinf(a); wd_line(kx + 1.8f * KEYN * c, ky + 1.8f * KEYN * s, kx + 4.4f * KEYN * c, ky + 4.4f * KEYN * s, 1.5f * KEYN, INK); wd_line(kx + 1.8f * KEYN * c, ky + 1.8f * KEYN * s, kx + 4.4f * KEYN * c, ky + 4.4f * KEYN * s, 1.0f * KEYN, P2(PAINT_BUBBLEGUM, 1)); } }
    if (ta >= T_HANG && ta < T_HANG + 0.2f) tk_star((int)wd_sx(HM_NAILX - 1.6f), (int)wd_sy(HM_NAILY - 1.8f), 2 + (int)(14 * (ta - T_HANG)), PAL_WHITE);
})
/* ------------------------------------------------ the window. hm_cx is -4 on this side of the room */
#define SHA (-6.6f)                                                    /* the two halves of the shell. Both in one pane */
#define SHB 2.2f
static void sill_room(const HmDoor *d, float v, float day, float t) {
    hm_cx = -4; wd_rect(-200, -200, 400, 200, HM_WALL, 0); hm_floor(); hm_skirting(-200, 200); hm_corners(-58, 50); hm_crate(-37, 8); HmSun s = { HM_WINDOW, v, 0.40f, 0.10f, d, -1, 0, 0, 0 }; hm_sunlight(&s); hm_window(t, day, hm_tab(HM_THINGS, v + 0.35f)); hm_sill(hm_tab(HM_THINGS, v + 0.35f));
}
#define FW (95 / 87.0f)
static float wxp(float X) { return -4 + (X + 4) * FW; }
static void win_pose(float f, Pose *p, void *ctx) {
    (void)ctx; const float t = f / 30; ca_pose(p, wxp(-25), 20 * (FW - 1), 0.28f, 0.6f, 0); act_idle(p, f, 12, 0.5f); act_walk_to(p, f, 9.20f * 30, 9.78f * 30, wxp(-25), wxp(-17), 3); p->blink = bump(t, 9.56f, 0.13f); p->mshape = MO_SMILE; p->smile = 0.6f; p->browL = p->browR = 0.2f; p->pawL = p->pawR = PW_HOLD;
    const float up = k_ease(t, 9.62f, T_SILL); p->lean += 0.13f * up; act_focus(p, 0.28f, lerp(0.6f, 0.85f, up), lerp(0, 0.30f, up), 1); p->armL = 0.5f; p->elbL = -0.5f; rig_contact(p, 1, lerp(p->x + 7.5f, wxp(-3.9f), up), lerp(-9, -19.0f, up) - 2.0f * bump(t, 9.66f, 0.3f), 1, 1);
}
SHOT(h_window, {
    const HmDoor d = door1(ta); wd_cam(-6.5f, -23.5f, 2.9f); sill_room(&d, 0.62f, 0, ta); Skin k = sk_sunny(); k.s = 0.92f * FW; Pose p; win_pose(ta * 30, &p, NULL); hm_ground(p.x + 0.5f, 20 * (FW - 1) + 0.4f, 10.5f, 1.5f, 3);
    hm_people(); rig_play(&k, win_pose, NULL, ta * 30, &p); const float hx = rig_head_x, ty = rig_top_y, bx = rig_hand_x[1], by = rig_hand_y[1]; hm_bundle(bx + 1.0f, by - 1.2f, 0.86f, 0.05f); wd_blob_ol(bx, by, 1.9f, 1.6f, 0, P2(PAINT_BONE, 2), INK, WB_OUT | WB_SHADE); pet_on(hx, ty, 0.92f * FW, ta, 0.9f, -0.1f, 1); hm_people_lit(0.95f);
})
/* ------------------------------------------------ two halves, side by side */
#define SHM (0.5f * (SHA + SHB))
#define T_JUMP 11.06f
static void pet_sill(float t, Pet *q) {
    memset(q, 0, sizeof *q); q->x = SHA; q->y = HM_SILL - 2.7f; q->s = 0.70f; q->t = t * 30; q->sq = 1; q->horn = NUB; q->mood = 1;
    const float a = (t - T_JUMP) / (T_PLOP - T_JUMP); if (a < 1) { q->x = lerp(-15.5f, SHA, a); q->y = lerp(-39.5f, HM_SILL - 2.7f, a * sqrtf(a)) - 2.0f * 4 * a * (1 - a); q->sq = 1.10f; q->look_x = 0.6f; q->look_y = 0.7f; q->mood = 0; return; }
    const float b = t - T_PLOP, cu = k_ease(t, 12.50f, 12.95f), tu = k_ease(t, T_TURN, T_TURN + 13 / 30.0f); q->sq = 1 - 0.34f * expf(-9 * b) * cosf(30 * b); q->look_x = 0.9f * seg(t, 11.86f, 11.98f) * (1 - seg(t, 12.34f, 12.46f)); q->look_y = 0.25f * seg(t, 11.86f, 11.98f) * (1 - cu);
    if (t > 11.84f) q->mood = 0;
    q->blink = bump(t, 12.36f, 0.15f) + bump(t, T_TURN + 0.02f, 0.14f); q->y += 1.15f * cu; q->sq -= 0.04f * cu; q->lean = 0.10f * bump(t, 12.50f, 0.5f) - 0.07f * bump(t, T_TURN, 0.5f); q->yaw = tu; q->breath = 0.5f + 0.5f * sinf((t - 13) * 2.1f); if (tu > 0) { q->look_x = 0.8f * tu; q->sq += 0.05f * bump(t, T_TURN + 0.1f, 0.4f); }
    if (t > 15) { q->y = HM_SILL - 0.85f; q->lean = -0.10f * bump(t, 21.56f, 0.62f) - 0.06f * bump(t, T_TIK1, 0.20f) + 0.06f * bump(t, T_TIK2, 0.20f); q->sq = 0.95f + 0.04f * bump(t, T_TIK1, 0.16f) + 0.04f * bump(t, T_TIK2, 0.16f); q->horn = NUB + 0.20f * k_back(t, T_TIK1, T_TIK1 + 0.10f, 1.8f) + 0.25f * k_back(t, T_TIK2, T_TIK2 + 0.10f, 1.8f); }
}
static void cloth_falls(float t, float x) {                             /* the bundle opens: what it was hiding comes out of it from the top down */
    static uint8_t keep[TH][TW]; const float u = k_ease(t, 10.38f, 10.56f); if (u >= 1) return; memcpy(keep, tk_fb, sizeof keep); hm_bundle(x, HM_SILL - 5.4f, 1.15f, 0); const int y = (int)wd_sy(lerp(HM_SILL - 9, HM_SILL + 1, u)); for (int j = 0; j < y && j < TH; j++) if (u > 0.02f) memcpy(tk_fb[j], keep[j], TW);
}
static void his_paw(float x, float y, int side, float s, float open) { sp_mitt(wd_sx(x) + side * 5, wd_sy(y) + 4, side < 0 ? -0.80f : -2.34f, wd_sx(x) + side * 46, wd_sy(y) + 100, s, open, -side); }
SHOT(i_sill, {
    const HmDoor d = door1(ta); wd_cam(-2.4f, -22.3f, 5.6f); sill_room(&d, 0.62f, 0, ta); const float open = k_ease(ta, 10.36f, 10.60f), mv = k_ease(ta, 10.74f, T_TOK), hop = 1.9f * bump(mv, 0, 1), rk = ta > T_TOK ? 0.09f * expf(-7 * (ta - T_TOK)) * sinf(34 * (ta - T_TOK)) : 0;
    const float pb = ta - T_PLOP, ra = pb > 0 ? 0.20f * expf(-3.4f * pb) * sinf(2 * SP_PI * pb / 0.40f) : rk; hm_towel(SHM, open); Pet q; pet_sill(ta, &q); rig_shadow = 0;
    hm_shell(lerp(SHM, SHB, mv), HM_SILL - hop - 1.7f * (1 - mv), 1, -rk + 0.10f * bump(mv, 0, 1), 0); const int seated = ta >= T_PLOP; hm_shell(lerp(SHM, SHA, mv), HM_SILL - hop, 1, ra - 0.10f * bump(mv, 0, 1), 0); if (ta >= T_JUMP) rig_pet_draw(&q); if (seated) hm_shell(SHA, HM_SILL, 1, ra, 1);
    cloth_falls(ta, SHM);
    const float back = k_ease(ta, 10.60f, 10.73f), go = k_ease(ta, T_TOK + 0.05f, T_TOK + 0.34f); if (go < 1) for (int k = -1; k <= 1; k += 2) { const float ex = lerp(SHM, k < 0 ? SHA : SHB, mv) + k * 4.6f; const float x = ta < 10.60f ? SHM + k * lerp(1.8f, 9.6f, open) : lerp(SHM + k * 9.6f, ex, back) + k * 6 * go; const float y = ta < 10.60f ? HM_SILL - lerp(5.0f, 0.2f, open) - 1.5f * bump(open, 0, 1) : lerp(HM_SILL - 0.2f, HM_SILL - 2.0f - hop, back) + 17 * go; his_paw(x, y, k, 0.82f, 0.10f + 0.35f * go); }
})
/* ================================================================ SC58. The same room, and the sun is up. Somebody knocks; on a jelly door it does not knock at all */
#define DAY_V 0.74f
static float nana_says(float t) {
    static const struct { const char *id; float cue, len; } L[5] = { { "t2_nana_04", N4, 1.20f }, { "t2_nana_05", N5, 0.80f }, { "t2_nana_01", N1, 1.60f }, { "t2_nana_02", N2, 0.32f }, { "t2_nana_03", N3, 1.25f } }; float m = 0;
    for (int k = 0; k < 5; k++) m = fmaxf(m, lip(L[k].id, (int)floorf((t - L[k].cue) * 30 + 0.5f), (int)(L[k].len * 30)));
    return m;
}
static void words2(float t) { fa_caption("Morning, sweet pea.", t, N4, 1.36f); fa_caption("Just muffin.", t, N5, 0.94f); fa_caption("Somebody returned my dish.", t, N1, 1.94f); fa_caption("Ah.", t, N2, 0.56f); fa_caption("...He's teething.", t, N3, 1.60f); }
static HmDoor door2(float t) {
    HmDoor d = { 0 }; if (t >= T_O2) return door1(t - T_O2 + T_OPEN); d.bx = 14.5f; d.by = 23; static const float A[3] = { 1.0f, 1.15f, 1.5f };
    for (int k = 0; k < 3; k++) { const float a = t - T_KN(k); if (a > 0) { d.bk += A[k] * sinf(JW * a) * expf(-4.2f * a); d.sx += 0.7f * A[k] * expf(-5 * a) * (1 - expf(-30 * a)); d.px = JW * a; } } return d;
}
static float key2(float t) { float th = 0; for (int k = 0; k < 3; k++) { const float a = t - T_KN(k) - 0.04f; if (a > 0) th += 0.28f * (1 + 0.3f * k) * expf(-3.0f * a) * sinf(2 * SP_PI * a / 0.40f); } if (t > T_O2) { const float a = t - T_O2 - 0.1f; if (a > 0) th += 0.35f * expf(-1.2f * a) * sinf(2 * SP_PI * a / 0.55f); } return th; }
static void key_on_nail(float t, int jump) {                            /* on its nail, small */
    const float th = key2(t); float up = 0; if (jump) for (int k = 0; k < 3; k++) up += (0.9f + 0.5f * k) * bump(t, T_KN(k) + 0.04f, 0.16f); const float kx = HM_NAILX - 1.25f * KEYN * sinf(th), ky = HM_NAILY + 1.25f * KEYN * cosf(th) - up; hm_people(); sp_key(kx + 1.6f, ky + 0.6f, KEYN, SP_PI / 2 + th, 0, INK, INK); hm_shadow(3); sp_key(kx, ky, KEYN, SP_PI / 2 + th, 0, P2(PAINT_BUBBLEGUM, 1), INK); wd_blob(HM_NAILX, HM_NAILY, 0.6f, 0.6f, 0, P2(PAINT_SILVER, 1), 0);
}
static void bwomp(float t) { static const float W[3][2] = { { -33, -37 }, { -35, -18 }, { -34, -31 } }; for (int k = 0; k < 3; k++) { const float a = t - T_KN(k); if (a < 0 || a > 0.42f) continue; const float u = k_back(a, 0, 0.12f, 1.5f); wd_cam(6.5f, -19.5f, 2.25f); tk_text_outline((int)wd_sx(W[k][0]) + (k == 1 ? 156 : 0) - 15, (int)(wd_sy(W[k][1]) - 5 * u), "bwomp.", P2(PAINT_MAGENTA, 0), PAL_WHITE, 1); } }
#define DOORCAM wd_cam(6.5f, -19.5f, 2.25f)
SHOT(j_knock, { const HmDoor d = door2(ta); DOORCAM; door_room(&d, DAY_V, 1, 0, ta); key_on_nail(ta, 1); hm_leaf(&d, hm_tab(HM_THINGS, 1)); hm_frame(hm_tab(HM_THINGS, DAY_V)); { const float cx0 = IN_X - 10.4f, by0 = 20 * (F1 - 1); hm_ground(cx0, by0 + 0.3f, 6.4f, 0.9f, 3); sp_case_on(cx0, by0, 0.92f * F1, 0); } bwomp(ta); })
/* ------------------------------------------------ Sunny, with two long ears for it */
static void ears_pose(float f, Pose *p, void *ctx) {
    (void)ctx; const float t = f / 30, oh = k_ease(t, T_KN(1) + 0.03f, T_KN(1) + 0.13f); ca_pose(p, wxp(17.5f), 20 * (FW - 1), lerp(-0.26f, 0.06f, oh), lerp(-0.8f, 0.05f, oh), lerp(0, 0.1f, oh)); act_idle(p, f, 12, 0.5f); p->blink = 0; p->mshape = oh > 0.3f ? MO_O : MO_SMILE; p->mouth = 0.35f * oh; p->smile = 0.6f; p->browL = p->browR = 0.18f + 0.42f * oh; if (oh > 0.5f) p->eyes = EY_WIDE; p->ears = 0.96f + 0.20f * oh; p->armL = p->armR = 0.36f + 0.30f * oh; p->sq = 1 + 0.07f * bump(t, T_KN(1) + 0.03f, 0.26f);
}
static void sit(float t, float day) { Pet q; (void)day; pet_sill(t, &q); hm_towel(SHM, 1); rig_shadow = 0; hm_shell(SHB, HM_SILL, 1, 0, 0); hm_shell(SHA, HM_SILL, 1, 0, 0);
    static uint8_t keep[TH][TW]; memcpy(keep, tk_fb, sizeof keep); rig_pet_draw(&q); const int y = (int)wd_sy(HM_SILL - 2.0f); for (int j = y < 0 ? 0 : y; j < TH; j++) memcpy(tk_fb[j], keep[j], TW); hm_shell(SHA, HM_SILL, 1, 0, 1); }
static void sill_day(float t) { const HmDoor d = door2(t); sill_room(&d, DAY_V, 1, t); }
#define MUFX (-14.0f)
#define MUFS 1.30f
SHOT(k_ears, { wd_cam(1.5f, -22.5f, 3.05f); sill_day(ta); sit(ta, 1); hm_ground(wxp(17.5f), 20 * (FW - 1) + 0.4f, 10.5f, 1.5f, 3); hm_people(); Skin k = sk_sunny(); k.s = 0.92f * FW; Pose p; rig_play(&k, ears_pose, NULL, ta * 30, &p); hm_people_lit(0.97f); { const float a = ta - T_KN(1); if (a >= 0 && a < 0.40f) tk_text_outline(150, (int)(18 - 5 * k_back(a, 0, 0.12f, 1.5f)), "bwomp.", P2(PAINT_MAGENTA, 0), PAL_WHITE, 1); } })
/* ------------------------------------------------ NANA, on the step and then by the window. Everything she holds is on her paws */
#define NDX 1.5f
#define NWX (-26.0f)
#define T_ROOM 20.9f
static float dish_out(float t) { return k_ease(t, 24.84f, T_TING); }
static void nana_pose(float f, Pose *p, void *ctx) {
    (void)ctx; const float t = f / 30, m = nana_says(t), bob = bump(t, T_O2 + 0.42f, 0.30f); const int in = t >= T_ROOM; const float x = in ? wxp(NWX) : NDX, y = in ? 20 * (FW - 1) : 0, s = in ? FW : 1; ca_pose(p, x, y, 0.26f, 0.75f, 0.10f); act_idle(p, f, 31, 0.5f); p->mshape = MO_SMILE; p->smile = 0.8f; p->pawL = p->pawR = PW_HOLD; p->blink = bump(t, 17.95f, 0.15f) + bump(t, 19.85f, 0.15f) + bump(t, 24.45f, 0.16f) + bump(t, 27.02f, 0.15f) + bump(t, 29.80f, 0.15f) + bump(t, 34.42f, 0.17f);
    p->sq = 1 + 0.03f * bob; p->browL = p->browR = 0.18f + 0.12f * bob; if (m > 0.02f) ca_talk(p, m);
    if (!in) { const float g = k_ease(t, 19.90f, T_TAKE) * (1 - k_ease(t, 20.50f, 20.78f)); p->lean += 0.05f * g; act_focus(p, 0.27f, 0.85f, lerp(0.10f, 0.35f, g), 1); p->armL = 0.30f; p->elbL = -0.62f; rig_contact(p, 1, x + 9.4f + 2.6f * g, y - 12.6f - 0.9f * bob - 0.6f * g, 1, -1); return; }
    { const float o = dish_out(t); p->armL = lerp(0.30f, 0.30f, o); p->elbL = -0.62f; p->armR = 0.36f; p->elbR = -0.50f; if (o > 0.02f) { const float dx = lerp(-8.6f, 9.0f, o) * s, dy = lerp(-10.2f, -14.2f, o) * s - 1.5f * bump(o, 0, 1); rig_contact(p, 1, x + dx + 5.4f * s, y + dy + 0.4f, o, -1); rig_contact(p, 0, x + dx - 5.4f * s, y + dy + 0.4f, o, 1); } }
    const float am = seg(t, 23.84f, 24.0f) * (1 - seg(t, 24.7f, 24.9f)); p->browR += 0.22f * am; p->head_tilt += 0.05f * am;
    if (t > 26.5f) { const float dn = seg(t, 26.5f, 26.7f) * (1 - seg(t, 27.25f, 27.45f)), away = seg(t, 28.12f, 28.28f) * (1 - seg(t, 29.5f, 29.6f)); act_focus(p, lerp(0.26f, 0.30f, away), lerp(lerp(0.75f, 0.55f, dn), 0.95f, away), lerp(lerp(0.10f, 0.75f, dn), -0.25f, away), 1); }
    if (t > 29.6f) { const float see = seg(t, 29.98f, 30.10f), kn = seg(t, 32.3f, 32.5f); act_focus(p, 0.28f, lerp(0.55f, 0.95f, see), lerp(0.75f, 0.28f, see), 1); p->browL = p->browR = 0.18f + 0.26f * see - 0.16f * kn; if (m <= 0.02f) { p->mshape = see > 0.5f && t < 32.4f ? MO_O : MO_SMILE; p->mouth = 0.20f; p->smile = 0.8f + 0.2f * kn; } if (t > 34.34f) { p->eyes = EY_HAPPY; p->blink = 0; } }
}
static void sleeve_over(int h, float s) {                                /* her arm once more, over what is under it (SC22) */
    const float hx = rig_hand_x[h], hy = rig_hand_y[h], c = cosf(rig_hand_a[h]), d = sinf(rig_hand_a[h]), sx = hx - c * 6.2f * s, sy = hy - d * 6.2f * s; wd_line(sx, sy, hx - c * 1.6f * s, hy - d * 1.6f * s, 4.3f * s, INK); wd_line(sx, sy, hx - c * 1.6f * s, hy - d * 1.6f * s, 3.4f * s, P2(PAINT_LAVENDER, 1)); wd_blob(sx, sy, 1.9f * s, 1.9f * s, 0, P2(PAINT_LAVENDER, 1), 0); wd_blob_ol(hx - c * 2.0f * s, hy - d * 2.0f * s, 0.9f * s, 2.0f * s, atan2f(d, c), P2(PAINT_LAVENDER, 2), INK, WB_OUT); wd_blob_ol(hx, hy, 2.2f * s, 2.0f * s, 0, P2(PAINT_BONE, 2), INK, WB_OUT | WB_SHADE);
}
static void nana_all(float t, int muffins) {
    Skin k = sk_nana(); const int in = t >= T_ROOM; const float s = in ? FW : 1, x = in ? wxp(NWX) : NDX, y = in ? 20 * (FW - 1) : 0, o = in ? dish_out(t) : 0; k.s *= s; Pose p; rig_play(&k, nana_pose, NULL, t * 30, &p); if (o <= 0.02f) { hm_dish_arm(x - 9.6f * s, y - 9.4f * s, 0.86f * s, 1.20f); sleeve_over(0, s); } const float hx = rig_hand_x[1], hy = rig_hand_y[1], gx = rig_hand_x[0], gy = rig_hand_y[0];
    if (!in) { hm_napkin(hx + 0.6f, hy - 1.3f, 1, muffins); wd_blob_ol(hx, hy + 0.8f, 2.1f, 1.7f, 0, P2(PAINT_BONE, 2), INK, WB_OUT | WB_SHADE); }
    if (o > 0.02f) { const float dx = 0.5f * (hx + gx), dy = 0.5f * (hy + gy) + 1.2f * s; hm_dish(dx, dy, 0.80f * s, atan2f(hy - gy, hx - gx) - 0.5f * bump(o, 0, 1), lerp(0.25f, 1, seg(o, 0.72f, 1))); for (int q = 0; q < 2; q++) wd_blob_ol(q ? hx : gx, (q ? hy : gy) - 0.6f, 2.1f * s, 1.8f * s, q ? -0.3f : 0.3f, P2(PAINT_BONE, 2), INK, WB_OUT | WB_SHADE); if (t > T_TING && t < T_TING + 0.24f) { const float a = (t - T_TING) / 0.24f; tk_star((int)wd_sx(dx - 5.0f * s), (int)wd_sy(dy - 3.4f * s), (int)(2 + 5 * bump(a, 0, 1)), PAL_WHITE); } }
}
/* ------------------------------------------------ Sunny opens. The lock is as high as a small paw can reach */
static void open_pose(float f, Pose *p, void *ctx) {
    (void)ctx; const float t = f / 30, y = 20 * (F1 - 1); ca_pose(p, 26.4f, y, -0.26f, -0.6f, 0.05f); act_idle(p, f, 12, 0.5f); if (t < 17.02f) act_walk_to(p, f, 16.28f * 30, 16.86f * 30, 42, 26.4f, 4); else act_walk_to(p, f, 17.03f * 30, 17.42f * 30, 26.4f, 30.5f, 2);
    const float re = k_ease(t, 16.70f, 16.90f) * (1 - k_ease(t, 17.12f, 17.28f)), see = seg(t, 17.30f, 17.45f); p->browL = p->browR = 0.16f + 0.24f * see; p->ears = 1.08f + 0.06f * see; p->mshape = see > 0.3f ? MO_SMILE : MO_FLAT; p->smile = 0.9f * see; p->blink = bump(t, 17.72f, 0.14f); p->pawL = PW_HOLD; act_focus(p, -0.26f, lerp(-0.6f, -0.85f, see), lerp(-0.1f, 0, see), 1); if (re > 0.01f) { HmDoor d = door2(t); float x, yy; hm_cx = 0; hm_leaf_pt(&d, HM_W, HM_LOCKV + 0.5f, 0, &x, &yy); rig_contact(p, 0, t < T_O2 ? 14.5f : fmaxf(x, 13.0f), -19.6f, re, 1); }
    p->blush = 0.6f * see;
}
static void nana_step(float t) { nana_all(t, t < T_TAKE ? 2 : 1); }
static void day_door(const HmDoor *d, float t, int who) {
    hm_cx = 0; wd_rect(-200, -200, 400, 200, HM_WALL, 0); hm_floor(); hm_skirting(-200, 200); hm_corners(-50, 62); hm_nail(); HmSun s = { HM_DOOR, DAY_V, 0.62f, 0.16f, d, who ? 1 : -1, 0, 0, 0 }; if (who) hm_silhouette(nana_step, t); hm_sunlight(&s); hm_dawn(t, 1);
}
static void case_by_door(void) { const float cx0 = IN_X - 10.4f, by0 = 20 * (F1 - 1); hm_ground(cx0, by0 + 0.3f, 6.4f, 0.9f, 3); sp_case_on(cx0, by0, 0.92f * F1, 0); }
SHOT(l_open, {
    const HmDoor d = door2(ta); DOORCAM; day_door(&d, ta, ta > T_O2); key_on_nail(ta, 1); const uint8_t *T = hm_tab(HM_THINGS, DAY_V); hm_frame(T); if (ta > T_O2) { hm_people(); nana_step(ta); hm_people_lit(0.90f); hm_rim(150, -200, PAL_WHITE); } hm_leaf(&d, hm_tab(HM_THINGS, d.a > 1.4f ? 0.95f : 0.9f)); if (d.a < 0.5f) hm_frame(T); case_by_door();
    Skin k = sk_sunny(); k.s = 0.92f * F1; Pose p; open_pose(ta * 30, &p, NULL); hm_ground(p.x + 0.5f, 20 * (F1 - 1) + 0.4f, 11, 1.7f, 3); hm_people(); rig_play(&k, open_pose, NULL, ta * 30, &p); hm_people_lit(0.97f); bwomp(ta);
})
/* ------------------------------------------------ one each */
static void two_pose(float f, Pose *p, void *ctx) {
    (void)ctx; const float t = f / 30, y = 20 * (F1 - 1); ca_pose(p, 30.5f, y, -0.26f, -0.85f, 0); act_idle(p, f, 12, 0.5f); p->mshape = MO_SMILE; p->smile = 0.9f; p->blush = 0.6f; p->browL = p->browR = 0.30f; p->ears = 1.08f; p->pawL = p->pawR = PW_HOLD; p->blink = bump(t, 19.22f, 0.15f);
    const float re = k_ease(t, 19.94f, T_TAKE), bk = k_ease(t, 20.34f, 20.66f), hug = k_ease(t, 20.42f, 20.70f); act_focus(p, -0.26f, lerp(-0.85f, -0.55f, re), lerp(0, 0.45f, re), 1); p->lean -= 0.07f * re * (1 - bk); if (re > 0) rig_contact(p, 0, lerp(lerp(21.8f, 15.9f, re), 28.2f, bk), lerp(lerp(-8, -14.2f, re), -11.6f, bk), re, 1); if (hug > 0) rig_contact(p, 1, 32.0f, -11.4f, hug, -1); if (bk > 0.5f) p->eyes = EY_HAPPY;
}
SHOT(m_morning, {
    const HmDoor d = door2(ta); wd_cam(14.5f, -20.5f, 3.15f); day_door(&d, ta, 1); key_on_nail(ta, 0); hm_frame(hm_tab(HM_THINGS, DAY_V)); hm_people(); nana_step(ta); hm_people_lit(0.94f); hm_rim(150, -200, PAL_WHITE); hm_leaf(&d, hm_tab(HM_THINGS, 0.95f)); case_by_door();
    Skin k = sk_sunny(); k.s = 0.92f * F1; Pose p; two_pose(ta * 30, &p, NULL); hm_ground(p.x + 0.5f, 20 * (F1 - 1) + 0.4f, 11, 1.7f, 3); hm_people(); rig_play(&k, two_pose, NULL, ta * 30, &p); if (ta >= T_TAKE) { const float hx = rig_hand_x[0], hy = rig_hand_y[0], j = k_ease(ta, 20.42f, 20.70f), mx = lerp(hx - 0.6f, 0.5f * (hx + rig_hand_x[1]), j), my = lerp(hy - 0.6f, hy + 1.2f, j); bk_muffin(mx, my, 1.22f, 1, 0, 0); for (int q = 0; q < 2; q++) if (!q || j > 0.5f) wd_blob_ol(rig_hand_x[q], rig_hand_y[q] + 0.9f, 1.9f, 1.6f, 0, P2(PAINT_BONE, 2), INK, WB_OUT | WB_SHADE); } hm_people_lit(0.97f); words2(ta);
})
SHOT(n_sill, {
    wd_cam(-4.4f, -22.3f, 5.6f); sill_day(ta); sit(ta, 1); const float in = k_ease(ta, 20.94f, T_TUP), go = k_ease(ta, T_TUP + 0.16f, T_TUP + 0.50f), x = lerp(-31, MUFX, in), y = lerp(-15, HM_SILL + 0.3f, in) - 5 * bump(in, 0, 1), sq = ta > T_TUP ? 1 - 0.10f * expf(-12 * (ta - T_TUP)) * cosf(50 * (ta - T_TUP)) : 1; bk_muffin(x, y, MUFS * sq, 2, 0, 0);
    if (go < 1) { const float hx = wd_sx(x) - 9 - 70 * go, hy = wd_sy(y) - 10 + 50 * go; sp_mitt_c(hx, hy, -0.10f, hx - 62, hy + 70, 0.92f, 0.1f + 0.4f * go, 1, P2(PAINT_BONE, 2), P2(PAINT_LAVENDER, 1)); if (go <= 0) { bk_muffin(x, y, MUFS * sq, 2, 0, 0); wd_cam(120, 80, 1); wd_blob_ol(hx + 6, hy + 9, 8.2f, 5.4f, -0.25f, P2(PAINT_BONE, 2), INK, WB_OUT | WB_SHADE); } }
})
/* ------------------------------------------------ by the window: Nana, the sill, Sunny */
#define SWX 14.6f
static float shake2(float t) { float x = 0; for (int k = 0; k < 3; k++) { const float a = (t - T_SHAKE - k * 0.22f) / 0.17f; if (a > 0 && a < 1) x += 1.0f * sinf(2 * SP_PI * a); } return x; }
static void listen_pose(float f, Pose *p, void *ctx) {
    (void)ctx; const float t = f / 30, x = wxp(SWX), y = 20 * (FW - 1); ca_pose(p, x, y, -0.20f, -0.6f, 0); act_idle(p, f, 12, 0.45f); p->mshape = MO_FLAT; p->browL = p->browR = 0.22f; p->ears = 1.06f; p->pawL = p->pawR = PW_HOLD; p->blink = bump(t, 23.42f, 0.14f) + bump(t, 25.9f, 0.14f) + bump(t, 33.75f, 0.15f);
    const float up = k_ease(t, 22.26f, 22.60f), li = seg(t, 22.50f, 22.66f) * (1 - seg(t, 23.58f, 23.72f)), dn = k_ease(t, 24.2f, 24.7f); p->lean += 0.04f * up; act_focus(p, lerp(-0.20f, -0.02f, li), lerp(-0.6f, 0.85f, li), lerp(0, -0.35f, li), 1); p->head_tilt += 0.10f * li; p->ear_one[1] = 0.42f * li; if (li > 0.5f && t > 23.2f) p->browR += 0.22f;
    rig_contact(p, 1, lerp(lerp(x + 2.6f, x + 12.4f, up), x + 2.6f, dn) + shake2(t), lerp(lerp(y - 12, y - 24.6f, up), y - 12, dn), 1, -1); rig_contact(p, 0, x - 2.4f, y - 11.6f, 1, 1); if (up > 0 && up * (1 - dn) > 0) { p->armL = lerp(p->armL, 0.34f, up * (1 - dn)); p->elbL = lerp(p->elbL, -0.22f, up * (1 - dn)); }
    if (t > 24.8f) { const float pt = seg(t, 33.9f, 34.1f); p->mshape = MO_SMILE; p->smile = lerp(0.5f, 0.95f, pt); act_focus(p, -0.24f, lerp(-0.75f, -0.9f, pt), lerp(0.12f, 0.30f, pt), 1); p->browL = p->browR = 0.24f + 0.16f * pt; }
}
static void sunny_win(float t) {
    Skin k = sk_sunny(); k.s = 0.92f * FW; Pose p; rig_play(&k, listen_pose, NULL, t * 30, &p); const float hx = rig_hand_x[1], hy = rig_hand_y[1], up = k_ease(t, 22.26f, 22.60f) * (1 - k_ease(t, 24.2f, 24.7f)); bk_muffin(lerp(0.5f * (hx + rig_hand_x[0]), hx - 0.3f, up), hy + lerp(1.3f, -0.8f, up), 1.25f, 1, 0, 0); for (int q = 0; q < 2; q++) if (q || up < 0.5f) wd_blob_ol(rig_hand_x[q], rig_hand_y[q] + lerp(0.9f, 0.3f, up), 1.95f, 1.6f, 0, P2(PAINT_BONE, 2), INK, WB_OUT | WB_SHADE);
}
static void both(float t, float cx, float cy, float z) {
    wd_cam(cx, cy, z); sill_day(t); sit(t, 1); bk_muffin(MUFX, HM_SILL + 0.3f, MUFS, 2, 0, 0); hm_ground(wxp(NWX), 20 * (FW - 1) + 0.4f, 11, 1.6f, 3); hm_ground(wxp(SWX), 20 * (FW - 1) + 0.4f, 10.5f, 1.5f, 3); hm_people(); nana_all(t, 0); sunny_win(t); hm_people_lit(0.97f); words2(t);
}
SHOT(o_shake, { both(ta, -3.6f, -20.5f, 3.35f); })
SHOT(p_just, { both(ta, -21.5f, -23.0f, 5.0f); })
SHOT(q_dish, { both(ta, -3.6f, -20.5f, 3.35f); })
/* ------------------------------------------------ the dish from above: as clean as a dish can be, and one cookie */
static void above(float t) {
    wd_cam(120, 80, 1); const uint8_t *T = hm_tab(HM_THINGS, 0.62f); tk_rect(0, 0, TW, TH, T[PAL_RAMP(RAMP_WOOD, 6)]); for (int k = 0; k < 9; k++) { const int y = -8 + k * 21; const uint32_t h = tk_hash((uint32_t)(k * 31 + 7)); if (k % 2) tk_rect(0, y, TW, 20, T[P2(PAINT_CARAMEL, 2)]); tk_rect(0, y, TW, 1, T[PAL_RAMP(RAMP_WOOD, 5)]); tk_rect((int)(h % 200) + 20, y, 1, 21, T[PAL_RAMP(RAMP_WOOD, 5)]); }
    const float br = 0.8f * sinf(t * 2.0f), X = 120, Y = 74 + br, R = 61; hm_people(); wd_blob(X + 7, Y + 11, R + 3, R + 1, 0, INK, 0); hm_shadow(4);
    for (int q = -1; q <= 1; q += 2) sp_mitt_c(X + q * 62, Y + 30, q < 0 ? 0.25f : SP_PI - 0.25f, X + q * 92, 220, 1.15f, 0.10f, 0, P2(PAINT_BONE, 2), P2(PAINT_LAVENDER, 1));
    wd_blob_ol(X, Y, R, R, 0, P2(PAINT_SKY, 2), INK, WB_OUT); for (int k = 0; k < 28; k++) { const float a = k * 2 * SP_PI / 28; wd_blob(X + (R - 4.5f) * cosf(a), Y + (R - 4.5f) * sinf(a), 2.6f, 2.6f, 0, P2(PAINT_SKY, 1), 0); wd_blob(X + (R - 5.1f) * cosf(a) - 0.5f, Y + (R - 5.1f) * sinf(a) - 0.6f, 1.7f, 1.7f, 0, P2(PAINT_SKY, 2), 0); }
    wd_blob(X, Y, R - 9, R - 9, 0, P2(PAINT_SKY, 0), 0); wd_blob(X + 1.2f, Y + 1.8f, R - 10.5f, R - 11, 0, P2(PAINT_SKY, 1), 0); wd_blob(X + 0.6f, Y + 1.5f, R - 17, R - 17, 0, P2(PAINT_SKY, 2), 0);
    for (int k = 0; k < 2; k++) { const float r = R - 13.5f, a0 = -2.55f + k * 0.42f, n = k ? 3 : 7; for (int q = 0; q < n; q++) { const float a = a0 + q * 0.045f; wd_line(X + r * cosf(a), Y + r * sinf(a), X + r * cosf(a + 0.045f), Y + r * sinf(a + 0.045f) + 0.01f, 3.2f, PAL_WHITE); } } wd_line(X - 20, Y - 27, X - 31, Y - 13, 2.4f, PAL_WHITE); wd_line(X - 13, Y - 29, X - 15, Y - 26, 2.4f, PAL_WHITE);
    hm_people(); wd_blob(X + 3, Y + 4, 17, 16, 0, INK, 0); hm_shadow(3); hm_cookie(X, Y, 16.5f, 15.5f, 1); { static const float C[5][2] = { { 23, 9 }, { -19, 16 }, { 13, 22 }, { -25, -3 }, { 27, -8 } }; for (int k = 0; k < 5; k++) wd_blob(X + C[k][0], Y + C[k][1], k & 1 ? 1.0f : 1.5f, 1.0f, 0, P2(PAINT_JET, 1), 0); }
    const float rub = t > 28.4f ? seg(t, T_RUB - 0.1f, T_RUB + 0.1f) - seg(t, T_RUB + 0.30f, T_RUB + 0.62f) : 0; sp_big_thumb(X - 52, Y + 20, 0.35f, 1.05f, 13); { const float a = 0.34f - 0.30f * rub; sp_big_thumb(X + 54 * cosf(a), Y + 54 * sinf(a) + 2, SP_PI - 0.35f + 0.25f * rub, 1.05f, 13 + 1.5f * fabsf(rub)); }
    if (t > 25.56f && t < 25.90f) { const float a = (t - 25.56f) / 0.34f; tk_star((int)(X + 33), (int)(Y - 40), (int)(1 + 7 * bump(a, 0, 1)), PAL_WHITE); }
}
SHOT(r_above, { above(ta); words2(ta); })
SHOT(s_somebody, { both(ta, -20.5f, -22.0f, 4.6f); })
SHOT(t_thumb, { above(ta); })
SHOT(u_look, { both(ta, -20.5f, -22.0f, 4.6f); })
SHOT(v_nubs, { wd_cam(-3.6f, -24.3f, 9.4f); sill_day(ta); sit(ta, 1); bk_muffin(MUFX, HM_SILL + 0.3f, MUFS, 2, 0, 0); })
SHOT(w_ah, { both(ta, -21.5f, -23.0f, 5.0f); })
SHOT(x_teeth, { both(ta, -3.6f, -20.5f, 3.35f); })
/* ================================================================ SC59. The end credits: the title card, and then the night the way Pip would draw it */
#define CR 35.0f
#define T_PAGE(k) (CR + 6 + 4 * (k))
#define MELT (13 / 30.0f)
/* ------------------------------------------------ the banner of the main title. The pink paint has come off it in the night: all but one curl, on the M */
static void flake(float x, float y, float r, float a, int k) { const float c = cosf(a), d = sinf(a), w = r * (0.55f + 0.45f * sinf(a * 2 + k)); wd_quad(x - w * c - r * 0.5f * -d, y - w * d - r * 0.5f * c, x + w * c - r * 0.5f * -d, y + w * d - r * 0.5f * c, x + w * c + r * 0.5f * -d, y + w * d + r * 0.5f * c, x - w * c + r * 0.5f * -d, y - w * d + r * 0.5f * c, k & 1 ? P2(PAINT_BUBBLEGUM, 2) : P2(PAINT_BUBBLEGUM, 1), 0); }
static void bead_row(float x0, float x1, float y, float r) { int k = 0; for (float x = x0; x < x1; x += 2 * r - 1, k++) wd_blob_ol(x, y, r, r * 0.78f, 0, k & 1 ? P2(PAINT_BUBBLEGUM, 2) : PAL_UI_CREAM, P2(PAINT_CHOCOLATE, 1), WB_OUT | WB_SHADE); }
static void stripes_top(int y1, int n) { for (int k = 0; k < n; k++) { const float a = 240.0f * k / n, b = 240.0f * (k + 1) / n; wd_quad(a, y1, b, y1, 120 + (b - 120) * 0.42f, -26, 120 + (a - 120) * 0.42f, -26, k & 1 ? PAL_UI_CREAM : PAL_RAMP(RAMP_PASTEL_PINK, 6), 0); } }
static void barber(float x, float y0, float y1) { wd_rect(x - 5, y0, 10, y1 - y0, PAL_WHITE, INK); for (float y = y0 - 6; y < y1; y += 13) { wd_quad(x - 4, fmaxf(y0, fminf(y1, y + 6)), x + 4, fmaxf(y0, fminf(y1, y)), x + 4, fmaxf(y0, fminf(y1, y + 6)), x - 4, fmaxf(y0, fminf(y1, y + 12)), P2(PAINT_ROSE, 2), 0); } }
static void word59(const char *w, float x, float y, float p, float step) { for (char c[2] = { 0, 0 }; *w; w++, x += step) { c[0] = *w; for (int j = -1; j <= 2; j++) for (int i = -1; i <= 1; i++) if (i || j) wd_text(x + i, y + j, c, p, P2(PAINT_NAVY, 1), 0); wd_text(x, y, c, p, P2(PAINT_COBALT, 1), 0); } }
static void curl_at(float u, float sw, float *a, float *l) { *a = SP_PI / 2 + 0.62f * (1 - seg(u, 0, 0.42f)) + sw * u * 2 + (u > 0.56f ? (u - 0.56f) * 15.0f : 0); *l = u > 0.56f ? 3.7f * (1.25f - u) : 2.5f; }
static void title_card(float t) {
    const float a = t - CR; pa_reset(); wd_cam(120, 80, 1); const uint8_t A[3] = { PAL_RAMP(RAMP_SKY, 7), PAL_PAINT(PAINT_LAVENDER, 2), PAL_RAMP(RAMP_PEACH, 7) }; tk_vgrad(0, 0, TW, TH, A, 3); for (int k = 0; k < 5; k++) wd_blob(-10 + k * 66, 128, 44, 26 + k * 7 % 11, 0, k & 1 ? PAL_RAMP(RAMP_GRASS, 6) : PAL_RAMP(RAMP_GRASS, 5), 0);
    stripes_top(17, 12); bead_row(4, 244, 18, 9); barber(13, 27, 160); barber(227, 27, 160); wd_line(28, 26, 34, 34, 1, P2(PAINT_CHOCOLATE, 1)); wd_line(212, 26, 206, 34, 1, P2(PAINT_CHOCOLATE, 1));
    const float X = 27, Y = 33, W = 186, H = 72; wd_rect(X, Y, W, H, PAL_UI_CREAM, P2(PAINT_BONE, 0)); for (int k = 0; k < 17; k++) wd_blob_ol(X + 5 + k * 11, Y + H, 5.6f, 4, 0, k & 1 ? P2(PAINT_BUBBLEGUM, 2) : PAL_UI_CREAM, P2(PAINT_BONE, 0), WB_OUT); wd_rect(X + 2, Y + H - 5, W - 4, 4, PAL_UI_CREAM, 0);
    for (int k = 0; k < 90; k++) { const uint32_t h = tk_hash((uint32_t)k * 97u + 11u); const float u = (h % 1000) * 0.001f, v = ((h >> 10) % 1000) * 0.001f, e = fminf(fminf(u, 1 - u) * W, fminf(v, 1 - v) * H); if (e > 7 + (h >> 20) % 7) continue; const float x = X + 4 + u * (W - 8), y = Y + 4 + v * (H - 8); wd_blob(x, y, 2.0f + (h >> 24) % 3, 1.2f + (h >> 27) % 2, (h % 30) * 0.1f, P2(PAINT_BUBBLEGUM, 2), 0); }      /* what is left of the pink */
    word59("MINGLE", X + 15, Y + 9, 4.0f, 27.4f); word59("NIGHT", X + 41, Y + 44, 3.0f, 21.5f); for (int k = 0; k < 2; k++) tk_star((int)X + (k ? 166 : 22), (int)Y + 55, 2, P2(PAINT_BUBBLEGUM, 1));
    {   /* the curl: it hangs by one end from the top of the M, rolled up below, and the morning air moves it */
        const float sw = 0.16f * sinf(a * 1.9f) + 0.05f * sinf(a * 4.3f); for (int q = 0; q < 3; q++) { float px = X + 12.5f + (q ? 0 : 1.6f), py = Y + 7 + (q ? 0 : 1.8f); for (int k = 0; k < 18; k++) { const float u = (k + 1) / 18.0f; float g, l; curl_at(u, sw, &g, &l); const float nx = px + l * cosf(g), ny = py + l * sinf(g); wd_line(px, py, nx, ny + 0.01f, (q == 2 ? 5.6f : 7.4f) - 1.4f * u, q == 0 ? P2(PAINT_BONE, 1) : q == 1 ? P2(PAINT_MAGENTA, 0) : u > 0.66f ? P2(PAINT_BUBBLEGUM, 1) : P2(PAINT_BUBBLEGUM, 2)); px = nx; py = ny; } }
    }
    for (int k = 0; k < 9; k++) { const uint32_t h = tk_hash((uint32_t)k * 53u + 5u); const float b = a * (0.55f + (h % 40) * 0.01f) - 0.28f * k + 0.35f; if (b < 0 || b > 3.2f) continue; flake(X + 30 + (h >> 7) % 130 + 9 * sinf(b * 3.1f + k), Y + 62 + 34 * b, 2.6f + (h >> 15) % 2, b * 2.6f + k, k); }      /* the last of it comes down */
    tk_window(24, 115, 192, 42, TKW_CREAM); tk_text(120 - tk_text_w("BOREagotchi TIME!", 1) / 2, 119, "BOREagotchi TIME!", P2(PAINT_MAGENTA, 0), 1); tk_text(120 - tk_text_w("in HELLVILE PARK...", 1) / 2, 128, "in HELLVILE PARK...", P2(PAINT_TEAL, 0), 1); tk_text(120 - tk_text_w("Created by [creator credit TBD]", 1) / 2, 138, "Created by [creator credit TBD]", P2(PAINT_NAVY, 1), 1); tk_text(120 - tk_text_w("Written by [writing credit TBD]", 1) / 2, 147, "Written by [writing credit TBD]", P2(PAINT_NAVY, 1), 1);
}
/* ------------------------------------------------ wax crayon. First the sky and the grass are filled in: those stand still. What is drawn on top of them has been gone over more than once:
 * its lines wander, 7.5 times a second. Everything between x0 and x1 is the drawing, and the rest is paper */
static uint8_t wx_back[TH][TW];
static void wax_back(void) { memcpy(wx_back, tk_fb, sizeof wx_back); }
static float wx_noise(int k, float x, float y) { const int i = (int)floorf(x), j = (int)floorf(y); float u = x - i, v = y - j, h[4]; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v); for (int q = 0; q < 4; q++) h[q] = (tk_hash((uint32_t)(i + (q & 1)) * 7919u + (uint32_t)(j + (q >> 1)) * 104729u + (uint32_t)k * 15485863u) % 1000) * 0.002f - 1; return (h[0] * (1 - u) + h[1] * u) * (1 - v) + (h[2] * (1 - u) + h[3] * u) * v; }
static void wax(float t, int x0, int x1) {
    static uint8_t pic[TH][TW]; static signed char d[3][TH][TW][2]; static int ready; memcpy(pic, tk_fb, sizeof pic); if (!ready) { ready = 1; for (int s = 0; s < 3; s++) for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) for (int q = 0; q < 2; q++) d[s][j][i][q] = (signed char)floorf(1.3f * wx_noise(s * 2 + q + 3, i / 12.0f, j / 12.0f) + 0.5f); }
    const int step = (int)(t * 30 + 0.5f) / 4 % 3;
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) {
        const uint32_t g = tk_hash((uint32_t)i * 31u + (uint32_t)j * 977u), b = tk_hash((uint32_t)(i / 2) * 13u + (uint32_t)(j / 2) * 1777u), a = tk_hash((uint32_t)((i * 3 + j * 4) / 9 + 50) * 131u + 7919u); const uint8_t paper = b % 100 < 7 ? P2(PAINT_BONE, 2) : PAL_UI_CREAM; const int e = i - x0 < x1 - 1 - i ? i - x0 : x1 - 1 - i, q = e < j ? (e < TH - 1 - j ? e : TH - 1 - j) : (j < TH - 1 - j ? j : TH - 1 - j); if (q < 3 + (int)(a % 5) + (int)(b % 2)) { tk_fb[j][i] = paper; continue; }
        int x = i + d[step][j][i][0], y = j + d[step][j][i][1]; if (x < 0) x = 0; if (y < 0) y = 0; if (x >= TW) x = TW - 1; if (y >= TH) y = TH - 1; int on = pic[y][x] != wx_back[y][x]; uint8_t c = on ? pic[y][x] : wx_back[j][i];
        if (c != INK && b % 7 < 2) { const int X = x + (int)((b >> 4) % 3) - 1, Y = y + (int)((b >> 7) % 3) - 1; if (X >= 0 && Y >= 0 && X < TW && Y < TH && pic[Y][X] != INK) { on = pic[Y][X] != wx_back[Y][X]; c = on ? pic[Y][X] : wx_back[j][i]; } }      /* the edge of a colour is rough. A line is not */
        tk_fb[j][i] = c != PAL_UI_CREAM && g % 100 < (c == INK ? 4u : on ? (a % 3 == 0 ? 13u : 5u) : a % 3 == 0 ? 24u : 11u) ? PAL_UI_CREAM : c;
    }
}
/* letters and boxes by hand: none of them is quite straight */
static const char *letter59(char c) { switch (c) { case 'G': return "71502002062868868454"; case 'I': return "4048"; case 'L': return "000878"; case 'E': return "70000878 0454"; case 'M': return "0810457088"; case 'N': return "08007870"; case 'H': return "0008 7078 0474"; case 'T': return "0080 4048"; case 'B': return "0008 0040624404 4475764808"; case 'A': return "084078 1565"; case 'K': return "0008 700478"; } return ""; }
static void scrawl(const char *s, float x, float y, float w, float h, float step, float th, uint8_t c) { for (int n = 0; s[n]; n++, x += step) { const uint32_t r = tk_hash((uint32_t)n * 31u + (uint32_t)s[n] * 7u); const float a = ((int)(r % 100) - 50) * 0.0024f, dy = ((int)((r >> 8) % 100) - 50) * 0.022f, C = cosf(a), S = sinf(a); float px = 0, py = 0; int on = 0; for (const char *g = letter59(s[n]); *g;) { if (*g == ' ') { on = 0; g++; continue; } const float u = ((g[0] - '0') / 8.0f - 0.5f) * w, v = ((g[1] - '0') / 8.0f - 0.5f) * h, qx = x + w / 2 + u * C - v * S, qy = y + h / 2 + dy + u * S + v * C; if (on) wd_line(px, py, qx, qy + 0.01f, th, c); px = qx; py = qy; on = 1; g += 2; } } }
static void box59(float x, float y, float w, float h, uint8_t c, float th) { wd_quad(x, y + 0.6f, x + w, y - 0.5f, x + w + 0.7f, y + h, x - 0.5f, y + h + 0.6f, c, 0); if (th <= 0) return; wd_line(x - 1, y + 0.7f, x + w + 1.2f, y - 0.6f, th, INK); wd_line(x + w, y - 1.3f, x + w + 0.7f, y + h + 1, th, INK); wd_line(x + w + 1.5f, y + h, x - 1.2f, y + h + 0.7f, th, INK); wd_line(x - 0.5f, y + h + 1.4f, x, y - 0.8f, th, INK); }
static void sky59(void) { for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) { const uint32_t h = tk_hash((uint32_t)((i * 3 + j * 4) / 9) * 401u + 77u); tk_fb[j][i] = h % 9 < 2 ? P2(PAINT_NAVY, 2) : h % 9 < 3 ? P2(PAINT_GRAPE, 1) : P2(PAINT_NAVY, 1); } }      /* filled in with slanted strokes */
static void grass59(int y) { for (int i = 0; i < TW; i++) { const int y0 = y + (int)(2.5f * sinf(i * 0.07f)); for (int j = y0; j < TH; j++) { const uint32_t h = tk_hash((uint32_t)((i * 4 - j * 3 + 900) / 9) * 301u + 7u); tk_fb[j][i] = h % 5 < 2 ? PAL_RAMP(RAMP_GRASS, 5) : PAL_RAMP(RAMP_GRASS, 4); } } }
static void star5(float x, float y, float r, float a, uint8_t c) { float px[5], py[5]; for (int k = 0; k < 5; k++) { px[k] = x + r * sinf(a + k * 2.513274f); py[k] = y - r * cosf(a + k * 2.513274f); } for (int k = 0; k < 5; k++) wd_line(px[k], py[k], px[(k + 1) % 5] + 0.02f, py[(k + 1) % 5] + 0.02f, 1.5f, c); }      /* in one go, without lifting the crayon */
static void heart59(float x, float y, float r, uint8_t c, uint8_t ol) { for (int q = ol ? 0 : 1; q < 2; q++) { const float s = q ? r : r + 1.2f; const uint8_t k = q ? c : ol; wd_blob(x - s * 0.48f, y - s * 0.30f, s * 0.56f, s * 0.54f, 0, k, 0); wd_blob(x + s * 0.48f, y - s * 0.30f, s * 0.56f, s * 0.54f, 0, k, 0); wd_tri(x - s * 0.99f, y - s * 0.10f, x + s * 0.99f, y - s * 0.10f, x, y + s * 1.0f, k); } }
/* a Puff Demon as a child would want it to be */
static void puff59(float x, float y, float s, int k) { const uint8_t c = P2(PAINT_GRAPE, 2), d = P2(PAINT_LAVENDER, 1); for (int q = -1; q <= 1; q += 2) wd_tri(x + q * 1.6f * s, y - 3.2f * s, x + q * 3.6f * s, y - 2.2f * s, x + q * 3.9f * s, y - 6.0f * s, P2(PAINT_BONE, 2)); for (int i = 0; i < 7; i++) { const float a = i * 0.898f + k; wd_blob(x + 3.0f * s * cosf(a), y + 2.7f * s * sinf(a), 2.1f * s, 2.0f * s, 0, c, 0); } wd_blob(x, y, 3.9f * s, 3.6f * s, 0, d, 0); for (int q = -1; q <= 1; q += 2) { wd_line(x + (q * 1.5f - 0.8f) * s, y - 0.3f * s, x + q * 1.5f * s, y - 1.3f * s, 1.2f, INK); wd_line(x + q * 1.5f * s, y - 1.3f * s, x + (q * 1.5f + 0.8f) * s, y - 0.3f * s, 1.2f, INK); wd_blob(x + q * 2.8f * s, y + 0.6f * s, 0.8f * s, 0.6f * s, 0, P2(PAINT_ROSE, 2), 0); } for (int i = -2; i < 2; i++) wd_line(x + i * 0.7f * s, y + (1.5f - 0.18f * i * i) * s, x + (i + 1) * 0.7f * s, y + (1.5f - 0.18f * (i + 1) * (i + 1)) * s + 0.01f, 1.2f, INK); }
static void cup59(float x, float y, float s) {                         /* the cupcake balloon, and it looks at you */
    wd_quad(x - 7 * s, y, x + 7 * s, y - 0.4f, x + 4.8f * s, y + 9.4f * s, x - 5 * s, y + 9.8f * s, P2(PAINT_CARAMEL, 2), 0); wd_line(x - 7 * s, y, x - 5 * s, y + 9.8f * s, 1.6f, INK); wd_line(x + 7 * s, y, x + 4.8f * s, y + 9.4f * s, 1.6f, INK); wd_line(x - 5 * s, y + 9.8f * s, x + 4.8f * s, y + 9.4f * s, 1.6f, INK);
    wd_blob_ol(x, y - 1.6f * s, 8.6f * s, 4.4f * s, 0, P2(PAINT_BUBBLEGUM, 1), INK, WB_OUT); wd_blob_ol(x + 0.4f * s, y - 6.4f * s, 5.4f * s, 3.6f * s, 0, P2(PAINT_BUBBLEGUM, 2), INK, WB_OUT); wd_blob_ol(x + 0.2f * s, y - 10.6f * s, 2.3f * s, 2.2f * s, 0, P2(PAINT_CHERRY, 1), INK, WB_OUT);
    for (int q = -1; q <= 1; q += 2) wd_blob(x + q * 2.4f * s, y + 4.4f * s, 0.8f * s, 1.0f * s, 0, INK, 0);
    wd_line(x - 1.6f * s, y + 6.4f * s, x, y + 7.2f * s, 1.2f, INK); wd_line(x, y + 7.2f * s, x + 1.6f * s, y + 6.3f * s, 1.2f, INK);
}
static void pic_banner(void) {
    wd_cam(120, 80, 1); tk_rect(0, 0, TW, TH, PAL_RAMP(RAMP_PEACH, 7)); for (int j = 20; j < TH; j++) for (int i = 0; i < 140; i++) if (tk_hash((uint32_t)((i * 3 + j * 4) / 9) * 401u) % 5 < 2) tk_fb[j][i] = PAL_RAMP(RAMP_PASTEL_PINK, 7); grass59(126); wax_back();
    for (int k = 0; k < 9; k++) { const float a = 2 + k * 14.8f, b = a + 14.8f; wd_quad(a, 27, b, 27, 69 + (b - 69) * 0.55f, 3, 69 + (a - 69) * 0.55f, 3, k & 1 ? PAL_WHITE : P2(PAINT_ROSE, 2), 0); } bead_row(9, 134, 28, 7.5f);
    for (int q = 0; q < 2; q++) { const float x = q ? 123 : 10; box59(x, 36, 7, 95, PAL_WHITE, 1.5f); for (int k = 0; k < 9; k++) wd_line(x + 1.2f, 46 + k * 10, x + 6, 40 + k * 10, 3.0f, P2(PAINT_ROSE, 2)); } box59(3, 129, 133, 7, P2(PAINT_CARAMEL, 1), 1.6f);
    box59(21, 43, 97, 61, PAL_WHITE, 1.7f); box59(24, 46, 91, 55, PAL_RAMP(RAMP_PASTEL_PINK, 6), 0); scrawl("MINGLE", 26.5f, 54.0f, 11.5f, 22, 14.9f, 4.6f, PAL_RAMP(RAMP_SKY, 5)); scrawl("GIGGLE", 25.0f, 49, 10.5f, 20, 14.9f, 2.9f, P2(PAINT_MAGENTA, 0)); scrawl("NIGHT", 36, 79, 10, 16, 14, 2.9f, P2(PAINT_MAGENTA, 0)); for (int k = 0; k < 5; k++) wd_line(30 + k * 19, 103, 30.3f + k * 19, 107 + k * 5 % 7, 2.3f, P2(PAINT_BUBBLEGUM, 1));
    { float px = 64, py = 104; for (int k = 0; k < 8; k++) { const float u = (k + 1) / 8.0f, nx = 64 - 4 * u + 3 * sinf(u * 4.5f), ny = 104 - 31 * u; wd_line(px, py, nx, ny, 1.3f, INK); px = nx; py = ny; } } cup59(60.5f, 61, 1.15f);
}
static void pic_bubbles(float t) {
    wd_cam(120, 80, 1); sky59(); grass59(126); wax_back(); static const float S[5][3] = { { 16, 26, 4 }, { 120, 58, 4.5f }, { 70, 12, 3.5f }, { 22, 84, 3.5f }, { 118, 104, 3.5f } }; for (int k = 0; k < 5; k++) star5(S[k][0], S[k][1], S[k][2], 0.3f * k, P2(PAINT_LEMON, 2));
    static const float B[5][3] = { { 99, 88, 11 }, { 78, 62, 14.5f }, { 106, 36, 16.5f }, { 52, 30, 12.5f }, { 29, 52, 9.5f } };
    for (int k = 0; k < 5; k++) { const float x = B[k][0], y = B[k][1], r = B[k][2]; wd_blob(x, y, r, r, 0, P2(PAINT_SKY, 1), 0); puff59(x, y + r * 0.10f, r * 0.135f, k); for (int q = 0; q < 26; q++) { const float a = q * 0.2417f; wd_line(x + r * cosf(a), y + r * sinf(a), x + r * cosf(a + 0.2417f), y + r * sinf(a + 0.2417f) + 0.01f, 1.7f, q % 9 < 3 ? P2(PAINT_ROSE, 2) : P2(PAINT_SKY, 2)); } for (int q = 0; q < 4; q++) { const float a = -2.7f + q * 0.16f; wd_line(x + r * 0.74f * cosf(a), y + r * 0.74f * sinf(a), x + r * 0.74f * cosf(a + 0.16f), y + r * 0.74f * sinf(a + 0.16f) + 0.01f, 1.8f, PAL_WHITE); } }
    pa_reset(); rig_lod = -1; rig_shadow = 0; wd_cam(120 - 0, 80, 1); { const float ox = wd_cx, oy = wd_cy; const float z = 1.95f, fx = 42, fy = 148; wd_cam((120 - fx) / z, (80 - fy) / z, z); Skin k = sk_sunny(); k.s = 0.92f; Pose p; ca_pose(&p, 0, 0, 0.16f, 0.5f, -0.6f); p.eyes = EY_HAPPY; p.mshape = MO_OPEN; p.mouth = 0.7f; p.blush = 1; p.pawR = PW_HOLD; p.armL = 0.9f; p.elbL = 0.3f; rig_contact(&p, 1, 11.5f, -18.5f, 1, -1); rig_draw(&k, &p, NULL, 8); const float hx = rig_hand_x[1], hy = rig_hand_y[1], tx = rig_head_x, ty = rig_top_y; wd_tube(hx - 1, hy + 2.4f, hx + 4.2f, hy - 6.5f, 0.8f, 0.7f, INK, P2(PAINT_LEMON, 0), P2(PAINT_LEMON, 1), P2(PAINT_LEMON, 2)); for (int q = 0; q < 12; q++) { const float a = q * 0.5236f; wd_line(hx + 6 + 3.6f * cosf(a), hy - 9.6f + 3.6f * sinf(a), hx + 6 + 3.6f * cosf(a + 0.5236f), hy - 9.6f + 3.6f * sinf(a + 0.5236f) + 0.01f, 1.0f, P2(PAINT_SKY, 2)); } wd_blob_ol(hx, hy, 1.9f, 1.6f, 0, P2(PAINT_BONE, 2), INK, WB_OUT); pet_on(tx, ty, 0.92f, 0, 0.5f, -0.5f, 1); wd_cam(ox, oy, 1); }
    (void)t;
}
static void pic_puff(void) {
    wd_cam(120, 80, 1); sky59(); grass59(134); wax_back(); static const float S[4][3] = { { 15, 20, 4 }, { 121, 18, 4.5f }, { 16, 88, 3.5f }, { 122, 90, 4 } }; for (int k = 0; k < 4; k++) star5(S[k][0], S[k][1], S[k][2], 0.35f * k, P2(PAINT_LEMON, 2));
    /* the tent */
    for (int k = 0; k < 6; k++) { const float a = 32 + k * 12.5f, b = a + 12.5f; wd_quad(a, 108, b + 0.3f, 108, b + 0.5f, 148, a + 0.2f, 148, k & 1 ? P2(PAINT_TEAL, 2) : P2(PAINT_LAVENDER, 2), 0); } for (int k = 0; k < 6; k++) { const float a = 24 + k * 15.2f, b = a + 15.2f; wd_tri(69.5f, 84, a, 112, b + 0.3f, 112, k & 1 ? P2(PAINT_TEAL, 1) : P2(PAINT_LAVENDER, 1)); } wd_line(69.5f, 83, 23, 112, 1.6f, INK); wd_line(69.5f, 83, 116, 112.4f, 1.6f, INK); wd_line(32, 112, 32.6f, 148, 1.6f, INK); wd_line(107, 112, 107.6f, 148, 1.6f, INK);
    wd_quad(63, 122, 76, 122, 82, 148, 57, 148, P2(PAINT_NAVY, 0), 0); wd_line(63, 122, 57, 148, 1.6f, INK); wd_line(76, 122, 82, 148, 1.6f, INK); box59(27, 106, 85, 17, PAL_UI_CREAM, 1.7f); scrawl("BAKE TEN", 31.5f, 109.5f, 7.6f, 10.5f, 9.9f, 2.1f, P2(PAINT_MAGENTA, 0));
    /* it bursts, and what is inside it is stuffing and hearts. It does not mind at all */
    for (int k = 0; k < 16; k++) { const float a = k * 0.3927f + 0.15f, r1 = 43 + (k * 7) % 8; wd_line(69 + 24 * cosf(a), 47 + 24 * sinf(a), 69 + r1 * cosf(a), 47 + r1 * 0.86f * sinf(a) + 0.01f, 1.8f, k & 1 ? P2(PAINT_LEMON, 2) : P2(PAINT_BUBBLEGUM, 2)); }
    for (int k = 0; k < 12; k++) { const float a = k * 0.5236f + 0.2f, r = 21 + (k * 5) % 5; wd_blob_ol(69 + r * cosf(a), 47 + r * 0.86f * sinf(a), 6.4f, 5.4f, 0, PAL_WHITE, P2(PAINT_LAVENDER, 1), WB_OUT); } puff59(69, 47, 3.7f, 1);
    static const uint8_t H[4] = { P2(PAINT_BUBBLEGUM, 1), P2(PAINT_BUBBLEGUM, 2), P2(PAINT_ROSE, 2), P2(PAINT_MAGENTA, 2) }; for (int k = 0; k < 12; k++) { const uint32_t h = tk_hash((uint32_t)k * 41u + 3u); const float a = k * 0.5236f + 0.45f, r = 36 + (float)(h % 9), y = 46 + r * 0.84f * sinf(a); if (y > 79) continue; heart59(69 + r * 1.22f * cosf(a), y, 4.4f + (float)((h >> 8) % 3), H[k % 4], INK); }
    static const float F[6][2] = { { 20, 62 }, { 118, 60 }, { 31, 92 }, { 108, 94 }, { 14, 118 }, { 124, 122 } }; for (int k = 0; k < 6; k++) wd_blob_ol(F[k][0], F[k][1], 3.2f, 2.5f, 0, PAL_WHITE, P2(PAINT_LAVENDER, 1), WB_OUT);
}
static void curl59(float x, float y) { float px = x, py = y; for (int k = 0; k < 34; k++) { const float u = (k + 1) / 34.0f, a = u * 12.0f, nx = x + (1.5f + 6.5f * u) * sinf(a), ny = y - 46 * u + 6.5f * u * (1 - cosf(a)); wd_line(px, py, nx, ny + 0.01f, 3.1f - 1.0f * u, k % 5 > 3 ? PAL_GRAY : PAL_GRAY_L); px = nx; py = ny; } }
static void pic_candles(void) {
    wd_cam(120, 80, 1); sky59(); wax_back(); wd_blob(104, 62, 34, 34, 0, P2(PAINT_GRAPE, 1), 0); wd_blob(104, 62, 25, 25, 0, P2(PAINT_RUST, 1), 0); wd_blob(104, 62, 16, 17, 0, P2(PAINT_HONEY, 1), 0); for (int k = 0; k < 12; k++) { const float a = k * 0.5236f + 0.2f; wd_line(104 + 27 * cosf(a), 62 + 27 * sinf(a), 104 + (35 + k % 3 * 3) * cosf(a), 62 + (35 + k % 3 * 3) * sinf(a) + 0.01f, 1.7f, P2(PAINT_LEMON, 2)); }
    for (int k = 0; k < 7; k++) box59(7 + k * 20, 130, 8, 36, P2(PAINT_CARAMEL, 1), 1.6f);
    box59(-8, 118, 158, 13, P2(PAINT_CARAMEL, 2), 1.7f); wd_line(-4, 127.4f, 150, 126.8f, 2.4f, P2(PAINT_CARAMEL, 1)); for (int k = 0; k < 3; k++) { const float x = 28 + k * 38; box59(x - 7, 80, 14, 38, k == 2 ? PAL_UI_CREAM : P2(PAINT_BONE, 2), 1.7f); wd_blob(x - 4, 90 + k * 2, 2.4f, 7, 0, PAL_WHITE, 0); wd_blob_ol(x, 80, 7.5f, 2.6f, 0, PAL_UI_CREAM, INK, WB_OUT); wd_line(x, 79, x + 0.5f, 73, 2.0f, INK); wd_blob_ol(x, 118, 11, 2.6f, 0, P2(PAINT_LEMON, 1), INK, WB_OUT); }
    curl59(28.5f, 71); curl59(66.5f, 71); wd_blob_ol(104.5f, 62, 6.5f, 11, 0, P2(PAINT_TANGERINE, 2), INK, WB_OUT); wd_tri(98.5f, 58, 110.5f, 58, 106, 43, P2(PAINT_TANGERINE, 2)); wd_blob(104.5f, 65, 4, 7, 0, P2(PAINT_LEMON, 2), 0); wd_blob(104.5f, 68, 2, 3.4f, 0, PAL_WHITE, 0);
}
static void wall59(int y0, int y1) { wd_rect(-4, y0, 250, y1 - y0, PAL_GRAY, INK); for (int i = -2; i < 250; i += 14) wd_rect(i, y0 - 5, 8, 6, PAL_GRAY, INK); for (int i = -2; i < 250; i += 14) wd_rect(i + 1.5f, y0 - 1, 5, 3, PAL_GRAY, 0); for (int r = 0; r * 8 < y1 - y0; r++) for (int i = -6 + (r & 1) * 9; i < 250; i += 18) { wd_line(i, y0 + r * 8 + 7.5f, i + 14, y0 + r * 8 + 7.6f, 1.2f, PAL_GRAY_D); wd_line(i + 15, y0 + r * 8 + 1, i + 15.01f, y0 + r * 8 + 7, 1.2f, PAL_GRAY_D); } }
static void look59(Skin k, float fx, float fy, float z, int ears, int pet) { wd_cam((120 - fx) / z, (80 - fy) / z, z); Pose p; ca_pose(&p, 0, 0, 0, 0, -0.9f); p.eyes = EY_SPARKLE; p.mshape = MO_OPEN; p.mouth = 0.55f; p.blush = 0.9f; p.browL = p.browR = 0.4f; p.head_pitch = -0.20f; if (ears) p.ears = 1.08f; rig_draw(&k, &p, NULL, 8); if (pet) pet_on(rig_head_x, rig_top_y, 0.92f, 0, 0, -0.8f, 1); wd_cam(120, 80, 1); }
static void pic_heart(void) {
    wd_cam(120, 80, 1); sky59(); grass59(122); wax_back(); static const float S[4][3] = { { 16, 22, 4 }, { 121, 28, 4 }, { 18, 66, 3.5f }, { 118, 70, 4 } }; for (int k = 0; k < 4; k++) star5(S[k][0], S[k][1], S[k][2], 0.3f * k, P2(PAINT_LEMON, 2));
    wd_line(68, 96, 68.3f, 76, 1.8f, P2(PAINT_ROSE, 2)); heart59(68, 42, 28, P2(PAINT_BUBBLEGUM, 2), P2(PAINT_MAGENTA, 1)); heart59(68, 41, 19.5f, P2(PAINT_BUBBLEGUM, 1), 0); wd_blob(57, 31, 4, 3, -0.5f, PAL_WHITE, 0); for (int k = 0; k < 12; k++) { const float a = k * 0.5236f + 0.26f; wd_line(68 + 38 * cosf(a), 42 + 34 * sinf(a), 68 + 46 * cosf(a), 42 + 40 * sinf(a) + 0.01f, 1.8f, k & 1 ? P2(PAINT_LEMON, 2) : P2(PAINT_ROSE, 2)); }
    wall59(86, 126); pa_reset(); rig_lod = -1; rig_shadow = 0; Skin f = sk_fuzz(), n = sk_nana(), s = sk_sunny(), j = sk_pip(), b = sk_bloom(); s.s = 0.92f; j.s = 0.60f; look59(f, 20, 163, 1.38f, 0, 0); look59(b, 118, 163, 1.38f, 0, 0); look59(n, 45, 167, 1.38f, 0, 0); look59(s, 94, 167, 1.38f, 1, 1); look59(j, 70, 157, 1.50f, 1, 0);
}
static void pic_answer(void) {                                         /* the panel is on the left of this one */
    wd_cam(120, 80, 1); sky59(); for (int j = 0; j < TH; j++) for (int i = 150; i < TW; i++) if (tk_fb[j][i] == P2(PAINT_NAVY, 1)) tk_fb[j][i] = P2(PAINT_NAVY, 0); grass59(122); for (int j = 116; j < TH; j++) for (int i = 150; i < TW; i++) if (tk_fb[j][i] == PAL_RAMP(RAMP_GRASS, 4) || tk_fb[j][i] == PAL_RAMP(RAMP_GRASS, 5)) tk_fb[j][i] = tk_hash((uint32_t)((i * 4 - j * 3 + 900) / 9) * 301u) % 5 < 2 ? PAL_RAMP(RAMP_STONE, 2) : PAL_RAMP(RAMP_STONE, 1); wax_back();
    static const float S[4][3] = { { 118, 18, 3.5f }, { 230, 104, 4 }, { 162, 106, 3.5f }, { 118, 104, 3.5f } }; for (int k = 0; k < 4; k++) star5(S[k][0], S[k][1], S[k][2], 0.3f * k, P2(PAINT_LEMON, 2)); wd_line(196, 124, 195, 80, 1.8f, P2(PAINT_LAVENDER, 1)); for (int r = 0; r < 3; r++) for (int k = 0; k < 14; k++) { const float a = k * 0.4488f + r * 0.2244f, r0 = 6 + r * 13, r1 = 16 + r * 13; static const uint8_t V[3] = { PAL_WHITE, P2(PAINT_LAVENDER, 1), P2(PAINT_VAPE_PURPLE, 2) }; wd_line(194 + r0 * cosf(a), 58 + r0 * sinf(a), 194 + r1 * cosf(a), 58 + r1 * sinf(a) + 0.01f, 2.7f - 0.2f * r, V[r]); if (r == 2) wd_blob(194 + (r1 + 3) * cosf(a), 58 + (r1 + 3) * sinf(a), 2.0f, 2.0f, 0, P2(PAINT_MAGENTA, 2), 0); }
    for (int r = 0; r < 17; r++) { const int y = r * 10 - 4; wd_rect(131, y, 20, 10, PAL_GRAY, PAL_GRAY_D); wd_rect(r & 1 ? 136 : 144, y, 1, 10, PAL_GRAY_D, 0); } wd_line(130, -2, 130.5f, 162, 1.5f, INK); wd_line(151, -2, 151.5f, 162, 1.5f, INK);
    heart59(118, 66, 8, P2(PAINT_BUBBLEGUM, 1), P2(PAINT_MAGENTA, 1));
}
/* ------------------------------------------------ who made it. 0 = a heading, 1 = a name, 2 = what comes after it */
typedef struct { int k; const char *s; } Cr;
static const Cr CR1[] = { { 0, "VOICE CAST" }, { 2, "in order of" }, { 2, "appearance" }, { 3, "" }, { 1, "MAYOR GIGGS" }, { 2, "[performer TBD]" }, { 1, "STEAMY" }, { 2, "[performer TBD]" }, { 1, "KEVIN" }, { 2, "[performer TBD]" }, { 1, "HATTIE HAHA" }, { 2, "[performer TBD]" }, { 1, "MISS LULLA" }, { 2, "[performer TBD]" }, { 1, "BONEJANGLES" }, { 2, "[performer TBD]" }, { -1, 0 } };
static const Cr CR2[] = { { 1, "NANA PUDDIN" }, { 2, "[performer TBD]" }, { 3, "" }, { 1, "PIP" }, { 2, "[performer TBD]" }, { 3, "" }, { 1, "CLINKER" }, { 2, "[performer TBD]" }, { 3, "" }, { 1, "FATHER FUZZ" }, { 2, "[performer TBD]" }, { 3, "" }, { 1, "DR. BLOOM" }, { 2, "[performer TBD]" }, { 3, "" }, { 1, "GURGLE" }, { 2, "[performer TBD]" }, { -1, 0 } };
static const Cr CR3[] = { { 1, "SUNNY" }, { 2, ". . . . . ." }, { 3, "" }, { 1, "THE PET" }, { 2, ". . . beep." }, { 3, "" }, { 1, "MASCOTTY" }, { 2, "(nobody knows" }, { 2, "who)" }, { 3, "" }, { 1, "The Giggle" }, { 1, "crowd, the fog" }, { 1, "and the children" }, { 1, "of HaHaland" }, { 2, "[walla" }, { 2, "performers TBD]" }, { -1, 0 } };
static const Cr CR4[] = { { 0, "MUSIC" }, { 3, "" }, { 1, "Main title" }, { 1, "\"Doomtastic" }, { 1, "Times\"" }, { 2, "music, lyrics" }, { 2, "and vocal [TBD]" }, { 3, "" }, { 1, "\"HaHaland Day\"" }, { 1, "and \"Mingle\"" }, { 2, "score [TBD]" }, { 3, "" }, { 1, "Music box" }, { 2, "[TBD]" }, { 3, "" }, { 1, "\"beep.\"" }, { 2, "the original" }, { 2, "GBA piezo" }, { -1, 0 } };
static const Cr CR5[] = { { 0, "Animated in the" }, { 0, "BOREagotchi" }, { 0, "TIME!" }, { 0, "game engine" }, { 2, "(PS1)" }, { 3, "" }, { 3, "" }, { 1, "Voices" }, { 2, "Kokoro TTS" }, { -1, 0 } };
static const Cr CR6[] = { { 1, "No citizens of" }, { 1, "either side" }, { 1, "were harmed in" }, { 1, "the making of" }, { 1, "this episode." }, { 2, "(The demons" }, { 2, "were.)" }, { 3, "" }, { 0, "HaHaland:" }, { 0, "Population 500" }, { 0, "lovely citizens" }, { 3, "" }, { 2, "(c) 2026" }, { 2, "Dippinn" }, { 2, "Productions." }, { 2, "All rights" }, { 2, "reserved." }, { -1, 0 } };
static void panel59(int left, const Cr *c) {
    int h = 0; for (const Cr *q = c; q->k >= 0; q++) h += q->k == 3 ? 4 : 9; const int w = 104, x = left ? 4 : 132, y = (TH - h - 12) / 2; tk_window(x, y, w, h + 12, TKW_CREAM); int Y = y + 7; for (const Cr *q = c; q->k >= 0; q++) { if (q->k == 3) { Y += 4; continue; } tk_text(x + w / 2 - tk_text_w(q->s, 1) / 2, Y, q->s, q->k == 0 ? P2(PAINT_MAGENTA, 0) : q->k == 1 ? P2(PAINT_NAVY, 1) : P2(PAINT_TEAL, 0), 1); Y += 9; }
}
static void page59(int k, float t) {                                   /* 0 = the title card */
    static const Cr *const C[6] = { CR1, CR2, CR3, CR4, CR5, CR6 }; if (k <= 0) { title_card(t); return; }
    if (k == 1) pic_banner();
    if (k == 2) pic_bubbles(t);
    if (k == 3) pic_puff();
    if (k == 4) pic_candles();
    if (k == 5) pic_heart();
    if (k == 6) pic_answer();
    wd_cam(120, 80, 1); if (k == 6) wax(t, 102, TW); else wax(t, 0, 138); panel59(k == 6, C[k - 1]);
}
SHOT(credits, {
    int k = 0; while (k < 6 && ta >= T_PAGE(k) - 0.001f) k++; const float u = k ? (ta - T_PAGE(k - 1)) / MELT : 1; page59(k, ta); if (u < 0.999f) { static uint8_t now[TH][TW]; memcpy(now, tk_fb, sizeof now); page59(k - 1, ta); for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) if (u * 16 > hl_dith(i >> 1, j >> 1) + 0.5f) tk_fb[j][i] = now[j][i]; }
})
/* ================================================================ SC60. The button: the sealed gate, from our side. Nobody is seen. f = frames since it began */
#define BT 65.0f
#define T_B(f) (BT + (f) / 30.0f)
static void gate_ground(float y, float s) { const uint8_t G[3] = { PAL_RAMP(RAMP_GRASS, 1), PAL_RAMP(RAMP_GRASS, 0), P2(PAINT_JET, 1) }; tk_vgrad(0, (int)y, TW, TH - (int)y, G, 3); wd_quad(120 - 13 * s, y, 120 + 13 * s, y, 120 + 34 * s, 162, 120 - 40 * s, 162, PAL_RAMP(RAMP_WOOD, 1), 0); for (int i = 0; i < 40; i++) { const uint32_t h = tk_hash(i * 53u + 77); const int x = (int)(h % TW), q = (int)y + 2 + (int)((h >> 9) % 22); if (fabsf(x - 118.0f) > 15 * s + (q - y) * 1.1f) tk_line(x, q, x + (i & 1 ? 1 : -1), q - 3, PAL_RAMP(RAMP_GRASS, 2)); } }
static void paper60(float t) {                                         /* what a party leaves behind: one of them still wants to go somewhere */
    static const float P[5][2] = { { 30, 150 }, { 74, 156 }, { 176, 152 }, { 205, 146 }, { 226, 156 } }; static const uint8_t C[3] = { P2(PAINT_BUBBLEGUM, 1), PAL_UI_CREAM, P2(PAINT_LEMON, 1) }; for (int k = 0; k < 5; k++) wd_quad(P[k][0], P[k][1], P[k][0] + 5, P[k][1] - 1, P[k][0] + 6, P[k][1] + 1.5f, P[k][0] + 1, P[k][1] + 2, hm_dim(4)[C[k % 3]], 0);
    const float a = (t - BT) * 30, u = 1 - expf(-a / 16); const float x = 22 + 66 * u, y = 149 - 9 * fabsf(sinf(u * 9.4f)) * (1 - u), r = u * 9.57f; const float c = cosf(r), d = sinf(r), w = 7.0f, h = 4.6f; wd_quad(x - w * c + h * d * 0.6f, y - w * d * 0.7f - h * c, x + w * c + h * d * 0.6f, y + w * d * 0.7f - h * c, x + w * c - h * d * 0.6f, y + w * d * 0.7f + h * c * 0.5f, x - w * c - h * d * 0.6f, y - w * d * 0.7f + h * c * 0.5f, hm_dim(3)[PAL_UI_CREAM], INK); wd_line(x - 4.4f * c + 1, y - 3 * d - 2.0f, x + 4.0f * c + 1, y + 3 * d - 1.99f, 1.5f, hm_dim(3)[P2(PAINT_MAGENTA, 0)]); wd_line(x - 4.2f * c, y - 3 * d + 0.5f, x + 2.4f * c, y + 2 * d + 0.51f, 1.0f, hm_dim(3)[P2(PAINT_SILVER, 0)]);
}
static void gate_wide(float t) {
    const float f = (t - BT) * 30; pa_reset(); wd_cam(120, 80, 1); gt_sky(t, 62);
    { const float u = f / 72, x = lerp(-22, 122, fminf(u, 1) * (2 - fminf(u, 1)) * 0.35f + 0.65f * fminf(u, 1)), q = f > 50 ? (f - 50) / 40 : 0, y = 7 + 2.2f * sinf(t * 2.1f) + 62 * q * q; if (f < 92) { hm_people(); nf_lost(t, x, y, 1.06f, -0.10f + 0.09f * sinf(t * 2.3f), 1, 1, 0); const uint8_t *T = hm_dim(3); for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) tk_fb[j][i] = tk_fb[j][i] == hl_key ? hl_bg[j][i] : T[tk_fb[j][i]]; } }
    wd_cam(120, 80, 1); gt_wall(-10, 250, 140, 92, 1.2f); gt_gate(120, 140, 1.2f, 1); gate_ground(140, 1.2f); paper60(t);
}
static float boing60(float t) { const float a = t - T_B(161); return a < 0 ? 0 : a < 0.10f ? k_ease(a, 0, 0.10f) : expf(-7.5f * (a - 0.10f)) * cosf(2 * SP_PI * (a - 0.10f) / 0.367f); }
static void gate_close(float t) {
    pa_reset(); static const uint8_t N[3] = { PAL_PAINT(PAINT_JET, 0), PAL_PAINT(PAINT_NAVY, 0), PAL_PAINT(PAINT_NAVY, 0) }; tk_vgrad(0, 0, TW, TH, N, 3); wd_cam(0, -35.5f, 2.42f); float amp = 0; for (int g = 0; g < 3; g++) { const float a = t - T_B(118 + 15 * g); if (a >= 0) amp += (0.55f + 0.65f * g) * expf(-7.5f * a); } { const float a = t - T_B(161); if (a >= 0) amp += 1.6f * expf(-6 * a); }
    for (int k = 0; k < 7; k++) { const float w = (t - BT) * 94.2f + k * 2.1f; gt_rattle[k][0] = amp * sinf(w); gt_rattle[k][1] = 0.55f * amp * cosf(w * 1.13f + k); } gt_wall(-60, 60, 0, 128, 1); gt_gate(0, 0, 1, 1); memset(gt_rattle, 0, sizeof gt_rattle); { const float y = wd_sy(0); gate_ground(y, 2.42f); }
    for (int g = 0; g < 4; g++) { const float at = g < 3 ? 118 + 15 * g : 161, a = t - T_B(at); if (a < 0 || a > 0.9f) continue; for (int k = 0; k < 3 + 3 * g; k++) { const uint32_t h = tk_hash((uint32_t)(g * 31 + k * 7 + 5) * 61u); const float x = -20 + (h % 400) * 0.1f, y = -66 + fabsf(x) * 0.28f + (h >> 9) % 30 * 0.1f + 70 * a * a * (0.6f + (h >> 15) % 8 * 0.1f); if (a < 0.5f + (h >> 20) % 4 * 0.1f) wd_blob(x, y, 0.42f, 0.42f, 0, PAL_RAMP(RAMP_STONE, 4), 0); } }      /* dust out of the arch */
    const float b = 0.34f * boing60(t); if (fabsf(b) > 0.004f) { static uint8_t keep[TH][TW]; memcpy(keep, tk_fb, sizeof keep); for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) { const float u = (i - 119.5f) / 66, v = (j - 74.0f) / 84, r = u * u + v * v; if (r >= 1) continue; const float k = 1 - b * (1 - r) * (1 - r); int x = (int)floorf(119.5f + u * 66 * k + 0.5f), y = (int)floorf(74.0f + v * 84 * k + 0.5f); x = x < 0 ? 0 : x > TW - 1 ? TW - 1 : x; y = y < 0 ? 0 : y > TH - 1 ? TH - 1 : y; tk_fb[j][i] = keep[y][x]; } }
    wd_cam(120, 80, 1); if (t >= T_B(103) && t < T_B(106)) tk_post_shake(1, (int)((t - T_B(103)) * 30) & 1 ? -1 : 1);
    if (t >= T_B(161) && t < T_B(161) + 0.45f) tk_text_outline(178, (int)(26 - 5 * k_back(t, T_B(161), T_B(161) + 0.12f, 1.5f)), "BOING", PAL_WHITE, P2(PAINT_GRAPE, 1), 1);
    fa_caption("[wet crunch]", t, T_B(103), 0.24f); fa_caption("[GURGLE: gurgle.]", t, T_B(111), 1.60f); fa_caption("[low purr]", t, T_B(225), 1.0f);
    if (t >= T_B(180) && t < T_B(222)) { tk_window(60, 110, 120, 28, TKW_MINT); tk_window(66, 101, 48, 13, TKW_DARK); tk_text(72, 104, "GURGLE", PAL_WHITE, 1); tk_text(78, 121, "...needs salt.", P2(PAINT_NAVY, 1), 1); }
}
static void dippinn(float t) {
    static const uint8_t R[6] = { 0, P2(PAINT_CHARCOAL, 0), PAL_RAMP(RAMP_STONE, 2), P2(PAINT_CHARCOAL, 2), PAL_RAMP(RAMP_STONE, 5), P2(PAINT_WHITE, 0) }; tk_clear(1); wd_cam(120, 80, 1); dippinn_mark(10, 64, R); if (t >= T_B(289) - 0.001f) tk_text(120 - tk_text_w("[GURGLE: gurgle.]", 1) / 2, 148, "[GURGLE: gurgle.]", PAL_GRAY, 1);
}
SHOT(button, { const float f = (ta - BT) * 30; if (f < 95.9f) gate_wide(ta); else if (f < 254.9f) gate_close(ta); else dippinn(ta); })
/* ================================================================ the sound */
static void ring_out(double t, int m, float len, int wave, float v) { static const float L[4] = { 0.28f, 0.52f, 0.76f, 1 }, V[4] = { 0.34f, 0.28f, 0.22f, 0.16f }; for (int k = 0; k < 4; k++) tk_note(t, len * L[k], m, wave, v * V[k]); }
static void comb(double t, int m, float len, float v) { ring_out(t, m + 12, len, TKV_SINE, 1.5f * v); tk_note(t, 0.10, m + 24, TKV_TRI, 0.30f * v); tk_note(t, 0.012, 104, TKV_NOISE, 0.18f * v); }      /* a music box: the tooth, and then the tone */
static void crinkle(double t, int n, float vol) { for (int k = 0; k < n; k++) { const uint32_t h = tk_hash(k * 91u + (uint32_t)(t * 100)); tk_note(t + k * 0.026 + (h % 10) * 0.001, 0.018 + (h >> 5) % 12 * 0.001, 78 + (h >> 9) % 14, TKV_NOISE, vol * (0.6f + (h >> 14) % 40 * 0.01f)); } }
static void foot(double t, int k, float v) { tk_note(t, 0.04, k & 1 ? 57 : 60, TKV_NOISE, 0.24f * v); tk_note(t, 0.07, k & 1 ? 43 : 46, TKV_TRI, 0.24f * v); }
static void bwobble(double t, int a, int b, int n, float v) { for (int k = 0; k < n; k++) { const float e = v * powf(0.68f, (float)k); const int x = k & 1 ? b : a, y = k & 1 ? a : b; tk_slide(t + k * 0.1335, 0.155, x, y, TKV_TRI, e); tk_slide(t + k * 0.1335, 0.155, x - 12, y - 12, TKV_SINE, 0.8f * e); } }      /* a door made of jelly: a quarter of a second there and back */
static void tink(double t, float v) { tk_note(t, 0.012, 108, TKV_SQ12, 0.18f * v); ring_out(t, 100, 0.55f, TKV_SINE, v); ring_out(t, 107, 0.30f, TKV_SINE, 0.4f * v); }
static void bird(double t, int m, float v) { tk_slide(t, 0.05, m, m + 4, TKV_SINE, v); tk_slide(t + 0.07, 0.045, m + 3, m + 6, TKV_SINE, 0.8f * v); tk_slide(t + 0.13, 0.07, m + 5, m + 1, TKV_SINE, 0.7f * v); }
/* HOME: the hook's first bar, the other way round. It does not end: somebody is at the door */
static void home_tune(void) {
    static const float N[14][3] = { { 0, 67, 1 }, { 1, 72, 1 }, { 2, 76, 1 }, { 3, 79, 2 }, { 5, 76, 1 }, { 6, 76, 3 }, { 9, 74, 1 }, { 10, 76, 1 }, { 11, 79, 1 }, { 12, 84, 3 }, { 15, 67, 1 }, { 16, 72, 1 }, { 17, 76, 1 }, { 18, 79, 3 } }; static const signed char B[7][3] = { { 48, 60, 64 }, { 48, 60, 64 }, { 45, 60, 64 }, { 43, 59, 62 }, { 48, 60, 64 }, { 48, 60, 64 }, { 43, 59, 62 } };
    for (int k = 0; k < 14; k++) { const double t = N[k][0] * BEAT; const int m = (int)N[k][1]; const float len = N[k][2] * BEAT;
        if (k != 9) { comb(t, m, len + 0.15f, 0.17f); continue; }
        tk_note(t, 0.10, m + 24, TKV_TRI, 0.05f); tk_note(t, 0.012, 104, TKV_NOISE, 0.03f); tk_slide(t, 0.31, m + 12, m + 11, TKV_SINE, 0.22f); tk_note(t + 0.29, 0.17, m + 11, TKV_SINE, 0.18f); tk_slide(t + 0.44, 0.29, m + 11, m + 12, TKV_SINE, 0.16f); tk_note(t + BEAT, 0.60, m + 12, TKV_SINE, 0.07f); tk_note(t + BEAT, 1.20, m + 12, TKV_SINE, 0.07f); }      /* for as long as the shadow has horns, that tooth is bent */
    for (int b = 0; b < 7; b++) { tk_note(b * 3 * BEAT, 1.5, B[b][0], TKV_TRI, 0.12f); tk_note((b * 3 + 1) * BEAT, 0.34, B[b][1], TKV_SINE, 0.055f); tk_note((b * 3 + 2) * BEAT, 0.34, B[b][2], TKV_SINE, 0.05f); }
}
static void waltz58(void) {                                            /* the NANA motif, and she talks over it */
    static const int mel[12] = { 67, 72, 76, 74, 72, 69, 67, 69, 72, 71, 67, 0 }; static const float S[5][2] = { { N4, 1.2f }, { N5, 0.8f }, { N1, 1.6f }, { N2, 0.32f }, { N3, 1.25f } };
    for (int i = 0; i < 36; i++) { const double t = T_O2 + i * 0.5, d = CR - t; float v = 0.85f; for (int k = 0; k < 5; k++) if (t > S[k][0] - 0.35 && t < S[k][0] + S[k][1]) v = 0.45f; const int m = mel[i % 12]; if (m) { tk_note(t, d < 0.45 ? d : 0.45, m + 12, TKV_SINE, 0.20f * v); tk_note(t, 0.1, m + 24, TKV_TRI, 0.055f * v); } if (i % 3 == 0) tk_note(t, d < 1.2 ? d : 1.2, 48 + (i / 3 % 2) * 5, TKV_TRI, 0.14f * v); else tk_note(t, 0.2, 60 + (i / 3 % 2) * 5 + (i % 3 == 2 ? 4 : 0), TKV_SINE, 0.05f * v); }
}
/* the credits: one bar of "it's fine", and then the hook of the song on the music box, two bars for every picture. Its last note never comes */
static void credit_tune(void) {
    static const signed char H[14][8] = { { 76, 76, 79, 76, 84, 0, 79, 0 }, { 81, 81, 79, 76, 74, 0, 76, 0 }, { 77, 77, 81, 77, 84, 0, 81, 83 }, { 84, 0, 79, 76, 74, 0, 79, 0 }, { 76, 76, 79, 76, 84, 0, 79, 0 }, { 81, 81, 79, 76, 74, 0, 72, 0 }, { 77, 81, 84, 81, 79, 77, 76, 74 }, { 76, 0, 79, 0, 84, 0, 0, 0 },
        { 69, 0, 0, 72, 76, 0, 0, 0 }, { 74, 0, 0, 71, 67, 0, 0, 0 }, { 76, 76, 79, 76, 84, 0, 79, 0 }, { 81, 81, 79, 76, 74, 0, 76, 0 }, { 77, 77, 81, 77, 84, 0, 81, 83 }, { 81, 81, 79, 76, 74, 0, 0, 0 } };
    static const signed char LOW[2][8] = { { 72, 72, 76, 72, 79, 0, 76, 0 }, { 77, 77, 76, 72, 71, 0, 72, 0 } }, CH[6][4] = { { 48, 64, 67, 72 }, { 41, 60, 65, 69 }, { 43, 62, 65, 71 }, { 45, 60, 64, 69 }, { 40, 59, 64, 67 }, { 50, 57, 62, 65 } }, B[14][2] = { { 0, 0 }, { 1, 2 }, { 1, 1 }, { 0, 2 }, { 0, 0 }, { 1, 0 }, { 1, 2 }, { 0, 0 }, { 3, 3 }, { 4, 2 }, { 0, 0 }, { 1, 2 }, { 1, 2 }, { 5, 2 } };
    static const float V[14] = { 0.9f, 0.9f, 0.95f, 0.95f, 1, 1, 1, 1, 0.62f, 0.55f, 1, 1, 1, 0.85f };
    for (int k = 0; k < 3; k++) { tk_note(CR, 0.24, 72 + (k == 1 ? 4 : k == 2 ? 7 : 0), TKV_TRI, 0.20f); tk_note(CR, 0.20, 84 + (k == 1 ? 4 : k == 2 ? 7 : 0), TKV_SQ25, 0.05f); } tk_note(CR + 0.25, 0.42, 84, TKV_TRI, 0.20f); tk_note(CR + 0.25, 0.42, 79, TKV_TRI, 0.14f); tk_note(CR + 0.25, 0.30, 96, TKV_SQ25, 0.05f); ring_out(CR, 42, 1.75f, TKV_TRI, 0.44f); ring_out(CR, 30, 1.6f, TKV_SINE, 0.26f);      /* all is well. And underneath there is one wrong note, and it is the last to go */
    for (int b = 0; b < 14; b++) { const double z = CR + 2 + b * 2; const float v = V[b];
        for (int i = 0; i < 8; i++) if (H[b][i]) { int n = 1; while (i + n < 8 && !H[b][i + n]) n++; const float len = b == 13 && i == 4 ? 1.0f : n * 0.25f + 0.22f; comb(z + i * 0.25, H[b][i], len, 0.155f * v * (i % 4 ? 0.88f : 1)); if (b == 10 || b == 11) comb(z + i * 0.25, LOW[b - 10][i], n * 0.25f + 0.1f, 0.075f); }
        for (int h = 0; h < 2; h++) { const signed char *c = CH[B[b][h]]; if (b == 13 && h) { tk_note(z + 1, 0.95, 43, TKV_TRI, 0.09f); continue; } tk_note(z + h, 0.92, c[0], TKV_TRI, 0.13f * v); if (b == 8 || b == 9) continue; for (int k = 1; k < 4; k++) tk_note(z + h + k * 0.25, 0.30, c[k] + (b == 4 || b == 5 ? 12 : 0), TKV_SINE, 0.060f * v); }
    }
    for (int k = 0; k < 6; k++) for (int q = 0; q < 4; q++) tk_note(T_PAGE(k) + q * 0.095, 0.07, q & 1 ? 84 : 80, TKV_NOISE, 0.055f);      /* the crayon goes over the page */
}
/* the gate */
static void rattle(double t, int n, float v) { for (int k = 0; k < n; k++) { const uint32_t h = tk_hash(k * 67u + (uint32_t)(t * 30)); tk_note(t + k * 0.024 + (h % 8) * 0.001, 0.012, 90 + (h >> 5) % 9, TKV_SQ12, v * (0.6f + (h >> 9) % 40 * 0.01f)); tk_note(t + k * 0.024, 0.010, 96, TKV_NOISE, 1.2f * v); } }
static void bubbles(double t, double len, int m, float v) { for (int k = 0; k * 0.071 < len; k++) { const uint32_t h = tk_hash(k * 37u + (uint32_t)(t * 60)); const float u = k * 0.071f / (float)len, e = v * sinf(SP_PI * (0.12f + 0.80f * u)); const int a = m + (int)(h % 5); tk_slide(t + k * 0.071, 0.075, a, a + 7, TKV_SINE, e); tk_slide(t + k * 0.071, 0.060, a + 12, a + 20, TKV_TRI, 0.30f * e); } tk_slide(t, len, m - 7, m - 3, TKV_SINE, 0.55f * v); }
static void gate_sound(void) {
    for (int c = 0; c < 4; c++) for (int q = 0; q < 2; q++) for (int k = 0; k < 3; k++) tk_note(BT + 0.02 + c * 0.86 + q * 0.21 + k * 0.034, 0.018, 103 - (c & 1), TKV_SQ12, c & 1 ? 0.10f : 0.15f);      /* crickets, until something eats */
    crinkle(BT + 0.02, 9, 0.17f); crinkle(BT + 0.42, 6, 0.12f); crinkle(BT + 0.86, 5, 0.09f); crinkle(BT + 1.45, 3, 0.06f);
    { const double t = T_B(103); for (int k = 0; k < 6; k++) { const uint32_t h = tk_hash(k * 29u + 3u); tk_note(t + k * 0.027, 0.030, 58 + h % 22, TKV_NOISE, 0.55f - 0.06f * k); } tk_slide(t, 0.15, 57, 40, TKV_SINE, 0.50f); tk_slide(t + 0.05, 0.13, 50, 62, TKV_SINE, 0.26f); tk_note(t, 0.05, 40, TKV_TRI, 0.35f); tk_note(t + 0.07, 0.03, 101, TKV_SINE, 0.07f); tk_note(t + 0.11, 0.03, 106, TKV_SINE, 0.05f); }      /* wet paper, a little glass */
    line_at("pc1_gurgle_01", T_B(110)); for (int g = 0; g < 3; g++) { bubbles(T_B(112 + 15 * g), 0.46, 30 + g, 0.34f + 0.07f * g); rattle(T_B(118 + 15 * g), 4 + 4 * g, 0.07f + 0.045f * g); }
    { const double t = T_B(161); tk_slide(t, 0.11, 38, 55, TKV_TRI, 0.42f); tk_slide(t, 0.11, 50, 67, TKV_SQ25, 0.12f); for (int k = 0; k < 5; k++) { const float e = powf(0.62f, (float)k); tk_slide(t + 0.10 + k * 0.1835, 0.20, k & 1 ? 48 : 55, k & 1 ? 54 : 47, TKV_TRI, 0.34f * e); tk_slide(t + 0.10 + k * 0.1835, 0.20, k & 1 ? 60 : 67, k & 1 ? 66 : 59, TKV_SQ25, 0.08f * e); } tk_note(t, 0.06, 45, TKV_NOISE, 0.30f); rattle(t + 0.03, 12, 0.13f); }      /* BOING */
    line_at("pc1_gurgle_02", T_B(180)); tk_slide(T_B(180), 0.15, 47, 33, TKV_SINE, 0.45f); tk_slide(T_B(180) + 0.13, 0.08, 36, 48, TKV_SINE, 0.28f); babble_line(T_B(189), 0.72f, 45, 0.27f);
    line_at("pc1_grum_01", T_B(225)); { const double a = T_B(225), z = T_B(255); for (int k = 0; a + k * 0.046 < z - 0.05; k++) { const float u = (float)(k * 0.046 / (z - a)), e = fminf(1, u * 5); tk_note(a + k * 0.046, 0.034, 33 + (k % 6 > 2), TKV_SAW, 0.34f * e); tk_note(a + k * 0.046, 0.034, 45 + (k % 6 > 2), TKV_TRI, 0.42f * e); tk_note(a + k * 0.046, 0.014, 50, TKV_NOISE, 0.10f * e); } }      /* and cut off in the middle */
    line_at("pc1_gurgle_03", T_B(289)); for (int k = 0; k < 4; k++) tk_slide(T_B(289) + k * 0.075, 0.07, 52 + k % 2 * 2, 60 + k % 2 * 2, TKV_SINE, 0.20f);
}
void tk_music(void) {
    /* SC57. Nobody says anything */
    home_tune(); for (int k = 0; k < 3; k++) tk_note(0.60 + k * 0.05, 0.014, 88 - k, TKV_NOISE, 0.17f); tk_note(0.66, 0.02, 96, TKV_SQ12, 0.05f); tk_note(T_CLICK, 0.025, 72, TKV_NOISE, 0.32f); tk_note(T_CLICK, 0.014, 86, TKV_SQ12, 0.12f); tk_note(T_CLICK, 0.05, 52, TKV_TRI, 0.20f); tk_note(T_CLICK + 0.045, 0.012, 91, TKV_SQ12, 0.07f);
    bwobble(T_OPEN, 50, 57, 7, 0.22f); bird(2.35, 97, 0.060f); bird(3.35, 95, 0.050f); bird(3.72, 99, 0.040f); bird(4.72, 97, 0.045f); tk_sfx(T_POP, SFX_POP, 0.42f); tink(T_POP + 0.02, 0.10f); for (int k = 0; k < 6; k++) foot(5.55 + k * 0.19, k, 0.85f);
    bwobble(T_SHUT, 45, 51, 8, 0.24f); tk_slide(T_SHUT, 0.12, 45, 35, TKV_SINE, 0.34f); tk_note(T_SHUT, 0.05, 45, TKV_NOISE, 0.12f); tk_slide(T_THUD, 0.10, 43, 34, TKV_SINE, 0.42f); tk_note(T_THUD, 0.05, 44, TKV_NOISE, 0.20f); tk_note(T_THUD + 0.05, 0.02, 84, TKV_SQ12, 0.04f);
    tink(T_HANG, 0.30f); for (int k = 0; k < 7; k++) tk_note(T_HANG + 0.27 + k * 0.267, 0.012, k & 1 ? 103 : 105, TKV_SINE, 0.09f * powf(0.84f, (float)k)); for (int k = 0; k < 3; k++) foot(9.39 + k * 0.193, k, 0.8f);
    tk_note(T_SILL, 0.06, 53, TKV_NOISE, 0.13f); tk_note(T_SILL, 0.07, 46, TKV_TRI, 0.14f); crinkle(10.36, 9, 0.07f); for (int k = 0; k < 2; k++) { tk_note(T_TOK + k * 0.075, 0.030, 76 + k * 3, TKV_TRI, 0.30f); tk_note(T_TOK + k * 0.075, 0.016, 66, TKV_NOISE, 0.16f); }
    tk_slide(T_JUMP + 0.06, 0.12, 76, 88, TKV_SINE, 0.13f); tk_slide(T_PLOP, 0.09, 64, 50, TKV_SINE, 0.42f); tk_slide(T_PLOP + 0.05, 0.06, 74, 92, TKV_SINE, 0.20f); for (int k = 0; k < 5; k++) tk_note(T_PLOP + 0.16 + k * 0.1335, 0.022, k & 1 ? 74 : 71, TKV_TRI, 0.17f * powf(0.72f, (float)k)); tk_slide(T_TURN, 0.10, 84, 88, TKV_SINE, 0.07f); tk_note(T_TURN + 0.30, 0.03, 70, TKV_TRI, 0.08f); bird(14.25, 96, 0.035f);
    /* SC58. Three knocks on jelly, and every time the key jumps */
    for (int k = 0; k < 3; k++) { const double t = T_KN(k); tk_slide(t, 0.18, 53, 37, TKV_SINE, 0.58f); tk_slide(t, 0.14, 65, 50, TKV_TRI, 0.20f); tk_note(t, 0.03, 48, TKV_NOISE, 0.13f); bwobble(t + 0.17, 42, 47, 2, 0.12f); tink(t + 0.03, 0.15f); } tk_slide(15.86, 0.08, 74, 82, TKV_SINE, 0.09f); for (int k = 0; k < 4; k++) foot(16.425 + k * 0.145, k, 0.85f);
    bwobble(T_O2, 50, 57, 5, 0.18f); waltz58(); foot(17.23, 0, 0.5f); foot(17.42, 1, 0.5f); bird(18.02, 97, 0.045f); crinkle(T_TAKE, 4, 0.10f); tk_note(T_TAKE + 0.02, 0.05, 57, TKV_TRI, 0.10f); for (int k = 0; k < 3; k++) foot(21.00 + k * 0.15, k, 0.45f); tk_note(T_TUP, 0.05, 57, TKV_TRI, 0.28f); tk_note(T_TUP, 0.03, 52, TKV_NOISE, 0.14f); bwobble(22.0, 45, 51, 5, 0.13f); tk_slide(22.0, 0.10, 44, 36, TKV_SINE, 0.20f);
    for (int k = 0; k < 6; k++) tk_note(T_SHAKE + k * 0.11, 0.05, k & 1 ? 66 : 70, TKV_NOISE, 0.12f);      /* nothing in it */
    for (int k = 0; k < 2; k++) { const double t = T_TING + k * 0.29; ring_out(t, 103 + k * 5, 0.8f, TKV_SINE, k ? 0.12f : 0.22f); tk_note(t, 0.02, 110, TKV_SINE, 0.07f); } for (int k = 0; k < 3; k++) tk_note(T_RUB + k * 0.20, 0.15, 74 + k % 2 * 3, TKV_NOISE, 0.055f); bird(30.25, 98, 0.040f);
    for (int k = 0; k < 2; k++) { const double t = k ? T_TIK2 : T_TIK1; tk_note(t, 0.014, 98 + k * 2, TKV_SQ12, 0.12f); tk_note(t, 0.040, 93 + k * 2, TKV_TRI, 0.16f); }
    line_at("t2_nana_04", N4); babble_line(N4, 1.20f, 63, 0.26f); line_at("t2_nana_05", N5); babble_line(N5, 0.80f, 62, 0.26f); line_at("t2_nana_01", N1); babble_line(N1, 1.60f, 64, 0.25f); line_at("t2_nana_02", N2); babble_line(N2, 0.30f, 61, 0.26f); line_at("t2_nana_03", N3); babble_line(N3, 1.20f, 63, 0.26f);
    credit_tune(); gate_sound();
}

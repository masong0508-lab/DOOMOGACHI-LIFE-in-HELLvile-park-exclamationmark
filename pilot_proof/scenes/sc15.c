/* sc15.c - SC15 (1-02) EXT. TOWN SIGN - SUNSET. The sign drops in; 500 rolls
 * to 501; TINK, the "1" falls off; a 1000 painted over underneath; pencil:
 * "and Sunny."; the ticket flutters onto Sunny's head; the "1" rolls away
 * downhill toward the lanterns, and Sunny follows. No dialogue. */
#include "tk.h"
#include "wd.h"
#include "sets.h"
#include "arrival.h"
#include "show.h"
#include <math.h>

#define SHOTS(X) X(a_sign, 6.5) X(b_pencil, 4.0) X(c_ticket, 6.5)
#include "scene_tl.h"
#define INK PAL_PAINT(PAINT_JET, 1)
static float seg(float f, float a, float b) { return wd_seg(f, a, b); }
static float lerp(float a, float b, float u) { return a + (b - a) * u; }
static float spring(float f, float f0, float amp) { return wd_spring(f, f0, amp, 0.55f, 0.11f); }
#define T_DROP 0.3f
#define T_ROLL 3.0f
#define T_TINK 3.3f
#define T_RELEASE (T_TINK + 0.1f)
#define T_PENCIL 7.0f
#define T_TICKET 10.8f
#define T_AWAY 12.6f

static void sky(void) { static const uint8_t c[] = { PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_RAMP(RAMP_PEACH, 6), PAL_PAINT(PAINT_LEMON, 2) }; tk_vgrad(0, 0, TW, TH, c, 3); }
static void ground(void) {
    /* The hills from the bus stop continue behind the new angle. The lantern
     * wire leads along the road and comes into view during the tracking shot. */
    for (int i = -3; i <= 4; i++)
        wd_blob(i*68, 7, 45, 21, 0, PAL_PAINT(PAINT_MINT, 1), 0);
    wd_rect(-300, 0, 600, 140, PAL_RAMP(RAMP_GRASS, 4), 0);
    wd_quad(-150, 17, 220, 27, 220, 56, -150, 39, PAL_PAINT(PAINT_CARAMEL, 2), 0);
    for (int i = 0; i < 10; i++) {
        float x = 52 + i*15, y = -14 + 0.6f*i;
        wd_line(x, y, x + 15, y + 0.6f, 0.45f, PAL_PAINT(PAINT_CHOCOLATE, 1));
        wd_line(x + 7, y, x + 7, y + 2.5f, 0.5f, PAL_PAINT(PAINT_CHOCOLATE, 1));
        wd_blob(x + 7, y + 4.5f, 1.9f, 2.4f, 0, i & 1 ? PAL_PAINT(PAINT_LEMON, 2) : PAL_PAINT(PAINT_ROSE, 2), WB_OUT);
    }
}

static void sign(float ta, int counted, float pencil) {
    float drop = seg(ta, T_DROP, T_DROP + 0.25f);
    float y = lerp(-140, -50, drop) + spring(ta*30, (T_DROP + 0.25f)*30, 2.1f);
    wd_rect(-41, y + 23, 3, 36, PAL_PAINT(PAINT_CARAMEL, 0), INK);
    wd_rect(35, y + 23, 3, 36, PAL_PAINT(PAINT_CARAMEL, 0), INK);
    wd_rect(-48, y - 3, 92, 40, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 0));
    wd_rect(-46, y - 1, 88, 36, PAL_RAMP(RAMP_PASTEL_PINK, 6), 0);
    int left = (int)wd_sx(-42), top = (int)wd_sy(y + 1);
    int body = wd_z >= 2.6f ? 2 : 1;
    int title = wd_z >= 2.6f ? 3 : 2;
    tk_text(left, top, "HaHaland!", PAL_PAINT(PAINT_MAGENTA, 0), title);
    int row = (int)wd_sy(y + 13), number = left + tk_text_w("Population: ", body) + body;
    tk_text(left, row, "Population:", PAL_PAINT(PAINT_NAVY, 1), body);
    int digits_y = row - 3*(2-body);
    tk_text(number+16, row+4*body, "1000", PAL_RAMP(RAMP_PASTEL_PINK, 5), body);
    tk_text(number, digits_y, counted ? "50" : "500", PAL_PAINT(PAINT_NAVY, 1), 2);
    if (counted) tk_text(number+24, digits_y, "1", PAL_PAINT(PAINT_MAGENTA, 0), 2);
    tk_text(left, (int)wd_sy(y + 21), "lovely citizens", PAL_PAINT(PAINT_NAVY, 1), body);
    if (pencil > 0) {
        char note[] = "and Sunny.";
        note[(int)(pencil * (sizeof note - 1))] = 0;
        tk_text((int)wd_sx(-9), (int)wd_sy(y + 28), note, PAL_GRAY_D, body);
    }
}

enum { SIGN_FRAMES = 510, PICKUP = 415 };
static const float feet_y = 30, case_x = 21;

static void sign_pose(float f, Pose *p, void *ctx) {
    (void)ctx;
    pose_rest(p, 10, feet_y);
    p->turn = 0.42f;
    arrival_sit(p, 1 - k_ease(f, 26, 58));
    float up = k_ease(f, 10, 22), fall = k_ease(f, 99, 114);
    float pencil = k_ease(f, 198, 219);
    float search = k_ease(f, 316, 326) - k_ease(f, 330, 341);
    float follow = k_ease(f, 376, 391), bend = k_ease(f, 391, PICKUP);
    float rise = k_ease(f, PICKUP, 429);
    p->kneel += 0.8f * bend * (1-rise);
    p->lean += 0.22f * bend * (1-rise);
    p->head_tilt = -0.06f + 0.12f*fall - 0.14f*search;
    p->eyes = EY_DOT;
    p->mshape = MO_FLAT;
    p->blink = fmaxf(k_pulse(f, 72, 2), k_pulse(f, 340, 2));
    p->sq += spring(f, (T_TICKET+0.5f)*30, -0.09f);
    float yaw = -0.24f - 0.28f*up + 0.98f*fall - 0.80f*pencil - 0.56f*search + 1.01f*follow;
    float gy = -0.53f - 0.35f*up + 1.65f*fall - 1.42f*pencil + 1.2f*follow;
    act_focus(p, yaw, yaw*1.35f, gy - 0.54f*rise, 1);
    if (f >= 423) {
        p->turn = 0.62f;
        arrival_walk(p, f-SIGN_FRAMES, 0);
    }
    p->armR = 0.43f; p->elbR = -0.14f;
    rig_contact(p, 1, case_x, feet_y - 8.8f*0.9f, bend*(1-rise), 1);
    p->pawR = f >= PICKUP ? PW_HOLD : PW_MITT;
}

static void sign_sunny(float f) {
    Skin u = sk_sunny();
    rig_shadow = PAL_PAINT(PAINT_CARAMEL, 1);
    rig_play(&u, sign_pose, NULL, f, NULL);
    if (f < PICKUP) arrival_case(case_x, feet_y-8.8f*u.s, u.s);
    else arrival_carry(u.s);
}

void scene_a_sign(int f, int n) {
    float ta = f / 30.0f;
    sky(); wd_cam(-4, -6, 1.6f); ground();
    sign(ta, ta >= T_ROLL && ta < T_RELEASE, 0);
    sign_sunny((float)f);
    if (ta >= T_RELEASE) {
        /* Three drawings after the TINK, the loose digit clears its slot. */
        float u = seg(ta, T_RELEASE, T_TINK + 0.4f);
        arrival_one(lerp(20.5f, 27, u), lerp(-34, 26, u) - 6*sinf(u*3.14159f),
                    u*6.2831853f, 1);
    }
    (void)n;
}
void scene_a_sign_audio(double t0, double dur) {
    arrival_tick(t0 + 2.0/30, 0.065f);   /* second click of the sign catch */
    tk_sfx(t0 + T_DROP + 0.25, SFX_THUD, 0.4f);
    tk_note(t0 + T_ROLL, 0.3, 88, TKV_SINE, 0.25f); tk_note(t0 + T_ROLL + 0.1, 0.3, 93, TKV_SINE, 0.2f);   /* a cheerful chime */
    tk_note(t0 + T_TINK, 0.05, 100, TKV_SINE, 0.3f);                                                      /* TINK */
}
void scene_b_pencil(int f, int n) {
    float ta = 6.5f + f / 30.0f;
    sky(); wd_cam(-2, -31, 2.65f); ground();
    sign(ta, 0, seg(ta, T_PENCIL, T_PENCIL + 1.2f));
    (void)n;
}
void scene_b_pencil_audio(double t0, double dur) {
    tk_slide(t0 + 0.5, 1.2, 70, 74, TKV_NOISE, 0.08f);                 /* a pencil scratch */
    static const int H[8] = { 72, 74, 76, 79, 76, 74, 72, 0 };          /* two bars of the HOME motif, music box */
    for (int i = 0; i < 8; i++) if (H[i]) tk_note(t0 + 1.8 + i * 0.28, 0.4, H[i] + 12, TKV_SINE, 0.2f);
}
void scene_c_ticket(int f, int n) {
    float ta = 10.5f + f / 30.0f;
    float frame = (float)(315 + f);
    Pose pose;
    sign_pose(frame, &pose, NULL);
    /* Track the walk, leaving room for the rolling number. Keep both the
     * ticket on the head and the handle/feet in frame in the closer shot. */
    sky(); wd_cam(18 + 0.93f*(pose.x-10), 0, 1.92f); ground();
    sign(ta, 0, 1);
    sign_sunny(frame);
    float land = seg(ta, T_TICKET - 0.3f, T_TICKET + 0.5f);
    float tx = lerp(-10, rig_head_x, land) + 6*sinf(ta*6)*(1-land);
    float ty = lerp(-65, rig_top_y + 1.3f, land);
    /* The bend lets the ticket slide under the case handle. Its pink corner
     * is still visible when we pick up the walk on the far side of the cut. */
    float slip = k_ease(frame, 397, PICKUP);
    tx = lerp(tx, frame >= PICKUP ? rig_hand_x[1]+2 : case_x+2, slip);
    ty = lerp(ty, frame >= PICKUP ? rig_hand_y[1]+2 : feet_y-5.9f, slip);
    float width = lerp(4.8f, 2.2f, slip);
    wd_rect(tx-width, ty-1.4f, width*2, 2.8f, PAL_PAINT(PAINT_BUBBLEGUM, 2), PAL_PAINT(PAINT_ROSE, 0));
    if (ta >= T_TICKET+0.6f && ta < T_TICKET+2.0f) {
        int w = tk_text_w("MIDSUMMER GIGGLE", 1) + 12, x = TW-6-w;
        tk_rect(x, 9, w, 27, PAL_PAINT(PAINT_BUBBLEGUM, 2));
        tk_frame(x, 9, w, 27, PAL_PAINT(PAINT_ROSE, 0));
        tk_text(x+6, 13, "MIDSUMMER GIGGLE", PAL_PAINT(PAINT_MAGENTA, 0), 1);
        tk_text(x+6, 24, "ADMIT ONE (NEW)", PAL_PAINT(PAINT_NAVY, 1), 1);
    }
    arrival_rolling_one(frame - T_AWAY*30, 0, feet_y);
    (void)n;
}
void scene_c_ticket_audio(double t0, double dur) {
    tk_slide(t0 + 0.3, 0.8, 84, 78, TKV_SINE, 0.08f);
    tk_note(t0 + 0.8, 0.06, 70, TKV_NOISE, 0.12f);      /* the ticket lands */
    for (int k = 0; 63 + 9*k < 195; k++) {
        double at = t0 + (63 + 9*k)/30.0;
        if (k < 8) tk_note(at, 0.03, 82-k, TKV_SINE, 0.08f);
        arrival_tick(at, k & 1 ? 0.055f : 0.085f);
    }
    arrival_tick(t0 + (PICKUP - 315)/30.0, 0.11f);   /* latch at the grip */
}
void tk_music(void) {}

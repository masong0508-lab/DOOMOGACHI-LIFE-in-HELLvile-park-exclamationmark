/* title_4_chorus.h - main title "Huggle Up!": the chorus (bars 33-48). Included by title.c after title_kit.h and the sections before it.
 * Every shot is "static void s_NAME(float t, float len)": t = frames since the shot's first frame, len = its length. */
/* ============================================================== CHORUS (bars 33-48) */
/* Section 4 acting pass (2026-12-02). Only the LEAD sings in the chorus: whoever sings a line on screen opens
 * and closes with its syllables (t4_sing, from title_lip.h) and breathes in just before it; everybody else keeps
 * the mouth shut. Sunny never sings; the pet only says "beep.". Poses land ON the beat: G0 + t is the song frame,
 * 10 frames a beat, 40 a bar. Helpers of this section start with t4_. */
#include "title_lip.h"
/* a value keyed on frames, k = { frame, value, frame, value, ... } (n keys, frames rising): straight lines between
 * the keys (the keys are a frame or two apart where it matters), held before the first and after the last */
static float t4_key(const float *k, int n, float t) {
    if (t <= k[0]) return k[1];
    for (int i = 1; i < n; i++)
        if (t < k[2 * i]) { float u = (t - k[2 * i - 2]) / (k[2 * i] - k[2 * i - 2]); return k[2 * i - 1] + (k[2 * i + 1] - k[2 * i - 1]) * u; }
    return k[2 * n - 1];
}
#define T4_KEY(k, t) t4_key(k, (int)(sizeof(k) / sizeof((k)[0]) / 2), t)
static int t4_f(float t) { return (int)floorf(G0 + t + 0.01f); }          /* the song frame of shot frame t */
/* the LEAD's line on a rig character: its syllables while it sings, a breath in the three frames before a line,
 * the mouth shut in a rest. amt scales the openness (a big close-up sings smaller) */
static void t4_sing(Pose *p, float t, float amt) {
    int f = t4_f(t);
    if (lip_singing(LIPV_LEAD, f, 0)) { act_lip(p, lip_shape(LIPV_LEAD, f), amt * lip_open(LIPO_LEAD, f)); return; }
    if (lip_singing(LIPV_LEAD, f + 2, 1)) { p->sq *= 1.03f; p->head_dy -= 0.3f; act_say(p, SAY_SMALL, 0.2f * amt); return; }
    p->mshape = MO_SMILE; p->mouth = 0;
}
/* the same for the Mayor's beak (his rig has one opening, no shapes) */
static float t4_beak(float t, float amt) { int f = t4_f(t); return lip_singing(LIPV_LEAD, f, 0) ? amt * lip_open(LIPO_LEAD, f) : lip_singing(LIPV_LEAD, f + 2, 1) ? 0.12f : 0; }

/* ---- the pet riding on a rig character's head, with its own follow-through ----
 * The head's place is worked out from the pose (rig.c's own sums, without the springs) for the drawing that is on
 * screen at every frame of the replay, and pinned to where the rider's head really was drawn. The pet's bounce
 * runs `lag` frames behind the head, never more than 0.8 units off it: pressed into the fur when the head comes up
 * under it, a hair off it when the head drops away. Call t4_ride right after the rider's rig_play */
static void t4_head_top(const Skin *k, const Pose *q, float *hx, float *ty) {
    float s = k->s, sq = q->sq < 0.5f ? 0.5f : q->sq, cl = cosf(q->lean), sl = sinf(q->lean), hips = q->hips * (1 - 0.5f * fabsf(q->turn));
    float heady = -10.5f * sq + 3.4f * q->kneel - 12.0f * sq + q->head_dy, hdx = q->head_dx + q->turn * 0.8f - hips * 0.45f;
    float hsz = (k->kind == SK_BUNNY ? 1.04f : 1.0f) * (1 + k->headsz);
    *hx = q->x + hips * s + (hdx * cl - heady * sl) * s;
    *ty = q->y - q->lift + (hdx * sl + heady * cl) * s - 9 * s * hsz;
}
typedef struct { const Skin *k; PoseFn fn; void *ctx; PetFn pet; void *pctx; float ox, oy, lag, s; } T4Ride;
static void t4_ride_at(const T4Ride *r, float t, float *x, float *y) {
    Pose q; r->fn(rig_time(r->k, r->fn, r->ctx, t), &q, r->ctx); t4_head_top(r->k, &q, x, y); *x += r->ox; *y += r->oy;
}
static void t4_ride_fn(float t, Pet *p, void *ctx) {
    const T4Ride *r = ctx; float x, y, xl, yl;
    t4_ride_at(r, t, &x, &y); t4_ride_at(r, t - r->lag, &xl, &yl);
    yl = yl < y - 0.8f ? y - 0.8f : yl > y + 0.8f ? y + 0.8f : yl;
    rig_pet_rest(p, x, yl + 1.5f * r->s, r->s, G0 + t);
    p->sq = 1 - 0.1f * (yl - y); p->mouth = 0;
    if (r->pet) r->pet(t, p, r->pctx);                         /* the pet's own acting: mood, looks, horns */
}
static void t4_ride(const Skin *k, PoseFn fn, void *ctx, float t, float s, float lag, PetFn pet, void *pctx, Pet *out) {
    T4Ride r = { k, fn, ctx, pet, pctx, 0, 0, lag, s };
    float hx = rig_head_x, ty = rig_top_y, x, y; uint8_t sh = rig_shadow;
    t4_ride_at(&r, t, &x, &y); r.ox = hx - x; r.oy = ty - y;
    rig_shadow = 0; rig_pet_play(t4_ride_fn, &r, t, out); rig_shadow = sh;   /* no ground shadow on a head */
}

/* C1 1280-1319: "BOREagotchi TIME! (hey!)" - the hatch, on the downbeat. Up out of the egg on the crash, down IN
 * its half-shell on "got", a look at the world, the stretch on "TIME", and one flat "beep." on the "hey!" */
static void t4_shell_half(float x, float y, float w, float h) {          /* the egg's bottom half: drawn over the pet */
    uint8_t c = PAL_PAINT(PAINT_BONE, 2), cd = PAL_PAINT(PAINT_BONE, 1);
    float px = x + w, py = y;
    for (int i = 1; i <= 14; i++) { float a = i * PI / 14, qx = x + w * cosf(a), qy = y + h * sinf(a); wd_tri(x, y, px, py, qx, qy, c); px = qx; py = qy; }
    wd_tri(x + w * 0.55f, y + 0.2f, x + w, y, x + w * 0.62f, y + h * 0.78f, cd);                          /* the shaded side */
    static const float TIP[8] = { 2.2f, 3.0f, 1.8f, 2.8f, 2.1f, 3.1f, 2.0f, 0 };
    float sp = 2 * w / 7;
    for (int i = 0; i < 7; i++) wd_tri(x - w + i * sp, y + 0.3f, x - w + (i + 1) * sp, y + 0.3f, x - w + (i + 0.5f) * sp, y - TIP[i], i >= 5 ? cd : c);
    wd_blob_ol(x - 6.2f, y + 2.6f, 1.6f, 1.2f, 0, PAL_RAMP(RAMP_PASTEL_PINK, 5), PAL_RAMP(RAMP_PASTEL_PINK, 5), 0);   /* the egg's spots */
    wd_blob_ol(x + 5.4f, y + 3.4f, 1.3f, 1.0f, 0, PAL_PAINT(PAINT_MINT, 2), PAL_PAINT(PAINT_MINT, 2), 0);
    wd_blob_ol(x - 1.0f, y + 4.6f, 0.9f, 0.7f, 0, PAL_PAINT(PAINT_MINT, 2), PAL_PAINT(PAINT_MINT, 2), 0);
    px = x + w; py = y;
    for (int i = 1; i <= 14; i++) { float a = i * PI / 14, qx = x + w * cosf(a), qy = y + h * sinf(a); wd_line(px, py, qx, qy, 0.4f, INK); px = qx; py = qy; }
    px = x - w; py = y;
    for (int i = 0; i < 7; i++) { float tx = x - w + (i + 0.5f) * sp, bx = x - w + (i + 1) * sp; wd_line(px, py, tx, y - TIP[i], 0.35f, INK); wd_line(tx, y - TIP[i], bx, y + 0.3f, 0.35f, INK); px = bx; py = y + 0.3f; }
}
static void t4_hatch_pet(float t, Pet *p, void *ctx) {
    (void)ctx;
    static const float SQ[] = { -1, 1.0f, 0, 1.3f, 1, 1.2f, 2, 1.08f, 3, 0.97f, 4, 0.96f, 5, 1.0f, 7, 1.08f, 9, 1.15f, 10, 0.75f, 11, 0.75f,
        12, 0.95f, 13, 1.08f, 14, 1.02f, 15, 1.0f, 17, 1.0f, 18, 0.9f, 19, 0.9f, 20, 1.15f, 21, 1.06f, 22, 0.97f, 23, 0.99f, 24, 1.0f,
        25, 1.0f, 27, 1.04f, 28, 0.9f, 29, 0.9f, 30, 1.12f, 31, 1.05f, 32, 1.0f, 33, 0.88f, 34, 0.88f, 35, 1.03f, 36, 1.0f };
    static const float LX[] = { 10, 0, 12, -1, 14, -1, 16, 1, 18, 1, 19, 0 };
    static const float MO[] = { 20, 0.35f, 22, 0.35f, 23, 0.28f, 24, 0.2f, 25, 0.1f, 26, 0 };
    float h = 0;                                               /* up out of the egg on the crash, hang, down IN the shell on "got" */
    if (t >= 0 && t < 3) { float v = 1 - t / 3; h = 4 + 8 * (1 - v * v); }
    else if (t >= 3 && t < 5) h = 12 - 0.2f * (t - 3);
    else if (t >= 5 && t < 10) { float v = (t - 5) / 5; h = 11.6f * (1 - v * v); }
    if (t >= 29.5f && t < 33) h = 2.5f * sinf(PI * (t - 29.5f) / 3.5f);          /* the beep's little hop */
    rig_pet_rest(p, 0, 2.5f - h, 2.4f, G0 + t);
    p->sq = T4_KEY(SQ, t); p->look_x = T4_KEY(LX, t); p->lean = 0.06f * p->look_x;
    int k = (int)floorf(t + 0.01f);
    p->mood = k >= 20 && k < 27 ? 1 : k >= 30 && k < 33 ? 2 : 0;
    p->mouth = k >= 20 && k < 27 ? T4_KEY(MO, t) : k >= 30 && k < 33 ? 0.3f : 0;
    p->blink = (k == 10 || k == 17 || k == 18 || (k >= 36 && k <= 38)) ? 1 : -1;   /* the bump of the landing; one look-blink; a slow deadpan blink */
}
static void s_hatch(float t, float len) {
    int lemon = t >= 20;
    burst(120, 84, lemon ? PAL_PAINT(PAINT_LEMON, 2) : PAL_RAMP(RAMP_PASTEL_PINK, 6), lemon ? PAL_UI_PINK : PAL_RAMP(RAMP_PASTEL_PINK, 7), t * 0.02f, 12);
    wd_cam(0, -16, 3.0f);                                      /* one static medium shot: the accents are the pet's */
    wd_blob_ol(0, 6, 15, 4, 0, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 1), WB_OUT | WB_SHADE);                       /* the towel */
    for (int i = 0; i < 7; i++) {                                                                               /* the shell flies apart */
        float a = -PI * 0.95f + i * PI * 0.15f, sp = 2.2f + (i % 3) * 0.8f, x = cosf(a) * sp * t, y = -12 + sinf(a) * sp * t + 0.12f * t * t;
        float r = t * 0.3f + i; if (y > 60) continue;
        wd_tri(x + cosf(r) * 5, y + sinf(r) * 5, x + cosf(r + 2.1f) * 5, y + sinf(r + 2.1f) * 5, x + cosf(r + 4.2f) * 5, y + sinf(r + 4.2f) * 5, PAL_PAINT(PAINT_BONE, 2));
        if (i == 2 || i == 5) { uint8_t sc = i == 2 ? PAL_RAMP(RAMP_PASTEL_PINK, 5) : PAL_PAINT(PAINT_MINT, 2); wd_blob_ol(x + cosf(r + 1) * 1.2f, y + sinf(r + 1) * 1.2f, 1.4f, 1.1f, r, sc, sc, 0); }
    }
    if (t >= 20) { tk_sparkles(120, 70, (int)(t - 20), 7, 46); tk_hearts(120, 50, (int)(t - 20), 3); }   /* behind it: the face stays clear */
    rig_shadow = 0;
    Pet pet; rig_pet_play(t4_hatch_pet, NULL, t, &pet);
    t4_shell_half(0, -1.5f, 13.0f, 6.0f);                      /* the rim over its feet: a chick in its shell */
    if (t < 2) tk_post_flash(PAL_WHITE, t < 1 ? 8 : 4);         /* the crash: two frames, half then a quarter */
    if (t >= 30) { bubble_side = 1; bubble("beep.", 5, (int)wd_sx(pet.x + 9.5f), (int)wd_sy(pet.y - 5)); bubble_side = 0; }
    (void)len;
}
/* the plaza by day, close: the care inserts with Sunny get a floor, a shadow and a place (the chase that follows is there too) */
static void t4_plaza_close(float t, float cx, float cy, float z) {
    sky_day(); clouds((G0 + t) * 0.6f, 0.3f);
    wd_cam(cx * 0.4f, -55, z * 0.5f); hills(-200, 9, PAL_RAMP(RAMP_GRASS, 6), 56);   /* low far hills: nothing behind the heads */
    wd_cam(cx, cy, z); ground(PAL_RAMP(RAMP_PEACH, 6), -2);
    for (int j = 0; j < 4; j++) wd_line(-600, 1.0f + j * 6.0f, 600, 1.0f + j * 6.0f, 0.4f, PAL_RAMP(RAMP_PEACH, 5));
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
}
/* C2 1320-1359: "Feed it, hug it, watch it run!" - three cuts in a bar, each one quirk of the pet */
static void c2_feed_pet(float t, Pet *p, void *ctx) {     /* eyes on the muffin; the maw snaps open; jaws SHUT on the POP (1326); the gulp */
    (void)ctx;
    static const float SQ[] = { 0, 1.0f, 1, 1.0f, 2, 1.1f, 3, 1.12f, 5, 1.1f, 6, 0.92f, 7, 0.85f, 8, 0.9f, 9, 1.05f, 10, 1.0f };
    rig_pet_rest(p, 0, 0, 2.6f, G0 + t);
    p->sq = T4_KEY(SQ, t); p->look_x = t < 6 ? -1.0f + 0.9f * c01((t - 1) / 5.0f) : 0; p->look_y = t < 6 ? -0.3f : 0;
    if (t < 2) { p->mood = 0; p->mouth = 0; }
    else if (t < 7) { p->mood = 4; p->mouth = t < 6 ? c01(k_snap(t, 1, 2, 0.15f)) : 0; }
    else { p->mood = t < 8 ? 4 : 1; p->mouth = 0; p->blush = t >= 8 ? 1 : 0; }
    p->blink = -1;
}
static void c2_hug(float t, Pose *p, void *ctx) {         /* a cheek hug: the near forearm folded up beside the face */
    (void)ctx; float tt = t < 0 ? 0 : t, in = k_back(tt, -2, 2, 1.6f), sqz = k_pulse(tt, 2, 6);
    pose_rest(p, -6, 8); p->turn = 0.5f;
    p->armR = lerp(0.6f, 1.7f, in); p->elbR = lerp(0.2f, 1.2f, in); p->armL = 0.6f; p->elbL = -1.2f;
    p->head_tilt = 0.25f * in + 0.04f * sqz; p->eyes = EY_CLOSED; p->blush = 1; p->mshape = MO_SMILE; p->smile = 0.6f;
    p->sq = 1 - 0.04f * sqz; p->ears = 1 - 0.2f * sqz + 0.1f * k_pulse(tt, 8, 3);   /* the squeeze on "it" (1335), springing back */
    act_hold(p, t, 3, 2);
}
typedef struct { float hx, hy; } T4Hug;
static void c2_hug_pet(float t, Pet *p, void *ctx) {      /* it answers the hug two frames late, leans into the cheek; then spots the way out */
    const T4Hug *h = ctx;
    static const float SQ[] = { 0, 1.0f, 2, 1.0f, 3, 0.9f, 6, 0.9f, 7, 0.97f, 8, 1.04f, 9, 1.0f };
    rig_pet_rest(p, h->hx, h->hy, 1.3f, G0 + t);
    p->sq = T4_KEY(SQ, t); p->lean = -0.15f * k_ease(t, 2, 3) * (1 - k_ease(t, 6, 8)); p->mouth = 0;
    p->mood = t >= 2 && t < 8 ? 1 : 0; p->blush = t >= 2 ? 1 : 0; p->blink = -1;
    p->look_x = t < 2 ? -1 : t >= 8 ? 1 : 0;                   /* 1338: its eyes open and slide right: it is about to bolt */
}
static void c2_chase(float t, Pose *p, void *ctx) {       /* a gasp, a crouch in place, the launch on 1344, out of frame right */
    (void)ctx; float tt = t < 0 ? 0 : t, x0 = -30, d = tt - 4;
    float crouch = k_ease(tt, 1, 3) * (1 - k_ease(tt, 4, 5));
    float x = d <= 0 ? x0 : x0 + 4.0f * d + 0.07f * d * d;    /* across the frame: the last of it leaves on the cut (1359 still has half of Sunny) */
    pose_rest(p, x, 8); p->turn = 1;
    p->sq = 1 - 0.15f * crouch; p->lean = -0.25f * crouch; p->ears = 1 - 0.4f * crouch;
    if (d >= 0) { p->smear = d < 3 ? 1 : 0; p->step = 1; act_stride(p, p->x - x0, 20 * 0.9f, 1); p->ears = 1 - 0.35f * c01(d / 3); }   /* the push-off frame is already a stride: no foot pops on 1345 */
    if (tt < 4) { p->eyes = EY_SHOCK; p->mshape = MO_O; p->mouth = 0.25f; }
    else { p->eyes = EY_WIDE; p->mshape = MO_FLAT; p->smile = -0.2f; }   /* determined to catch it */
}
static void c2_run_pet(float t, Pet *p, void *ctx) {
    (void)ctx; float tt = t < 0 ? 0 : t, px = 10 + tt * tt * 0.55f;
    rig_pet_rest(p, px, 10, 1.5f, G0 + t);
    p->walk = (px - 10) / 5; p->mood = 1; p->mouth = 0; p->look_x = 1; p->lean = 0.12f * c01(tt / 4); p->sq = 1.06f; p->blink = -1;
}
static void s_feed(float t, float len) {
    int k = (int)((G0 - 1320) / 10 + 0.5f); if (k > 2) k = 2;
    rig_shadow = 0;
    if (k == 0) {                                          /* a muffin, tumbling in an arc, into a mouth that opens far too wide */
        burst(120, 90, PAL_PAINT(PAINT_MINT, 2), PAL_UI_MINT, t * 0.03f, 9); wd_cam(0, -14, 3.6f);
        float u = c01(t / 6.0f), mx = lerp(-26, 0, u), my = lerp(-6, -9, u) - 16 * 4 * u * (1 - u) * 0.5f, r = t * 0.5f;
        rig_pet_play(c2_feed_pet, NULL, t, NULL);
        if (t < 6) {
            if (t >= 4) for (int i = 0; i < 2; i++) wd_line(mx - 4.5f - i * 1.5f, my - 1.8f + i * 2.6f, mx - 10 - i * 1.5f, my - 0.5f + i * 2.8f, 0.5f, PAL_WHITE);   /* a smear behind it */
            wd_blob_ol(mx - sinf(r) * 1.5f, my + cosf(r) * 1.5f, 2.6f, 2.0f, r, PAL_PAINT(PAINT_CARAMEL, 2), INK, WB_OUT);
            wd_blob_ol(mx + sinf(r) * 1.0f, my - cosf(r) * 1.0f, 3.4f, 2.6f, r, PAL_PAINT(PAINT_CHOCOLATE, 2), INK, WB_OUT | WB_SHADE);
        }
        word("CHOMP", 170, 40, t - 6, PAL_PAINT(PAINT_MAGENTA, 0));
    } else if (k == 1) {                                   /* a hug: cheek to cheek, and it leans in */
        t4_plaza_close(t, 0, -14, 3.2f);
        Skin s = sk_sunny(); rig_play(&s, c2_hug, NULL, t, NULL); rig_shadow = 0;
        T4Hug h = { rig_head_x + 5.0f, rig_head_y + 5.6f }; float hx = rig_hand_x[1] + 0.6f, hy = rig_hand_y[1] + 1.8f;   /* the paw on its side, clear of its eyes */
        rig_pet_play(c2_hug_pet, &h, t, NULL);
        wd_blob_ol(hx, hy, 1.9f, 1.9f, 0, s.fur, INK, WB_OUT);   /* the near paw holds it */
        heart_w(15, -24 - t * 0.8f, 2.5f + 0.2f * t, PAL_UI_RED);
    } else {                                               /* and it is gone: a gasp, and Sunny goes after it, ears last */
        sky_day(); wd_cam(0, -18, 2.4f); ground(PAL_RAMP(RAMP_PEACH, 6), -6);
        for (int j = 0; j < 3; j++) wd_line(-600, 1.0f + j * 7.0f, 600, 1.0f + j * 7.0f, 0.4f, PAL_RAMP(RAMP_PEACH, 5));
        if (t >= 4) speedlines(PAL_WHITE, t, 1, 10, 5, 8, 100);
        for (int i = 0; i < 6; i++) {                      /* dust: one puff every two frames where its feet were; each stays put */
            float born = floorf(t / 2) * 2 - i * 2, age = t - born; if (born < 2 || age >= 8) continue;
            float bx = 10 + born * born * 0.55f - 3, r = 1.5f + 1.5f * age / 8;
            wd_blob_ol(bx, 9.5f - age * 0.25f, r, r * 0.75f, 0, PAL_WHITE, PAL_GRAY_L, WB_OUT);
        }
        if (t >= 4 && t < 12) { float a = t - 4; wd_blob_ol(-33 - a * 0.6f, 8.5f - a * 0.35f, 2.2f + a * 0.4f, 1.6f + a * 0.25f, 0, PAL_WHITE, PAL_GRAY_L, WB_OUT); }   /* the launch kicks up dust */
        rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
        rig_pet_play(c2_run_pet, NULL, t, NULL);
        Skin s = sk_sunny(); rig_play(&s, c2_chase, NULL, t, NULL);
    }
    (void)len;
}
/* C3 1360-1399: "BOREagotchi TIME! (hey!)" - the hero run, on a treadmill: the world scrolls, every foot stays on it.
 * The cast catches up one a beat (each dash settles ON its beat), Sunny glances back at each arrival, the pet runs
 * ahead; everyone jumps on "hey!" at their own moment and size, and the pet hops back onto Sunny's head */
#define T4_RUN_SP 2.6f                                         /* the ground's speed, world units a frame */
typedef struct { int who; float slot, y, join, s, run; } T4Runner;     /* who: 0 Hattie, 1 Fuzz, 2 Nana, 3 Pip, 4 Sunny */
static void c3_run(float t, Pose *p, void *ctx) {
    const T4Runner *c = ctx; float tt = t < 0 ? 0 : t, sc = t * T4_RUN_SP;
    float in = c->who == 4 ? 1 : c->who == 2 ? k_ease(tt, c->join - 7, c->join) : k_out(tt, c->join - 6, c->join);
    pose_rest(p, c->slot - 70 * (1 - in), c->y); p->turn = 1;
    if (in > 0 && in < 1) { p->smear = 1; p->step = 1; }      /* the dash in from off the left edge */
    float dist = sc + (p->x - c->slot), ph = dist / (20 * c->s);
    switch (c->who) {                                          /* a style each: no conveyor belt */
    case 0: p->drag = 1.5f; break;                             /* Hattie: floppy plush arms */
    case 1: { float g = 2 * ph - floorf(2 * ph); p->sq *= 1 - 0.06f * (0.5f + 0.5f * cosf(g * 2 * PI)) * (g < 0.5f);   /* Fuzz: a dip on each landing */
              float brake = k_pulse(tt, c->join - 2, 5); p->lean -= 0.2f * brake; p->sq *= 1 - 0.06f * brake; break; }   /* the brake ON "TIME" (1380) */
    case 2: p->hips = 1.5f * sinf(ph * 2 * PI); p->lean -= 0.05f; break;   /* Nana: a waddle, upright */
    case 3: p->lean += 0.1f; p->ears = 1 + 0.25f * sinf(ph * 4 * PI); break;   /* Pip: leaning in, ears flapping */
    default: p->ears = 0.7f; break;                            /* Sunny: ears streaming */
    }
    act_stride(p, dist, 20 * c->s, c->run);
    /* "hey!": staggered, sized by who they are; everyone down by 1396 */
    static const float J[5][3] = { { 27, 9, 11 }, { 26, 9, 7 }, { 27, 7, 5 }, { 24, 9, 12 }, { 25, 10, 13 } };
    const float *j = J[c->who];
    if (c->who == 2) act_hop(p, tt, j[0], j[1], j[2]); else act_jump(p, tt, j[0], j[1], j[2]);
    if (c->who == 1) act_land_heavy(p, tt, 35, 1);
    float apex = j[0] + j[1] * 0.5f, cheer = k_ease(tt, j[0] - 2, apex) * (1 - k_ease(tt, j[0] + j[1], j[0] + j[1] + 5));
    if (c->who == 4) {                                         /* Sunny: shut and smiling the whole shot; a silent fist pump; glances back */
        p->eyes = EY_DOT; p->mshape = MO_SMILE; p->smile = 0.7f; p->look_x = 0.8f;
        float g1 = k_pulse(tt, 10, 7) + k_pulse(tt, 20, 7);
        p->turn = 1 - 0.6f * g1; if (g1 > 0.3f) p->look_x = -1;
        if (tt >= 27 && tt < 34) { float u = k_snap(tt, 27, 2, 0.15f) * (1 - k_ease(tt, 32, 34)); p->armL = lerp(p->armL, 2.6f, u); p->elbL = lerp(p->elbL, 0.2f, u); p->pawL = PW_FIST; p->eyes = EY_HAPPY; }   /* the near arm (the far one is hidden behind the head in profile) */
        p->ears -= 0.4f * k_pulse(tt, 32.5f, 4);              /* the pet lands on them on 1393 */
    } else {
        p->eyes = EY_HAPPY; act_cheer(p, cheer);
        t4_sing(p, t, 1);                                      /* the gang sings along with the hook */
        if (tt >= 30 && tt < 34) act_say(p, SAY_WIDE, 1);      /* and shouts "hey!" */
    }
}
static void run_world(float t, float sp, uint8_t gnd) {
    float sc = t * sp;                                   /* the shot is short: the world is long enough, nothing wraps */
    sky_day(); clouds((G0 + t) * 3, 0.3f);
    wd_cam(sc * 0.25f, -30, 1.5f); hills(-200, 10, PAL_RAMP(RAMP_GRASS, 6), 60);
    wd_cam(-40 + sc * 0.6f, -30, 1.9f); town_row(-160, 9, 1.0f);
    wd_cam(-90 + sc, -26, 2.0f); ground(gnd, 0);
    for (int i = -3; i < 9; i++) { wd_rect(i * 60 - 1, -52, 2.4f, 52, PAL_PAINT(PAINT_TEAL, 0), 0); wd_blob_ol(i * 60, -54, 3, 3, 0, PAL_PAINT(PAINT_LEMON, 2), INK, WB_OUT); wd_rect(i * 60 + 20, 3, 22, 1.6f, PAL_RAMP(RAMP_PEACH, 5), 0); }
    wd_cam(0, -26, 2.0f);
}
static const T4Runner T4_RUN[5] = { { 0, -50, 8, 25, 0.9f, 1 }, { 1, -32, 4, 20, 1.0f, 0.8f }, { 2, -14, 0, 15, 1.0f, 0.6f }, { 3, 4, 10, 10, 0.7f, 1 }, { 4, 22, 6, 0, 0.9f, 1 } };
static void c3_pet_mood(float t, Pet *p, void *ctx) { (void)ctx; (void)t; p->mood = 1; p->mouth = 0; p->look_x = 1; p->blink = -1; }
static void c3_pet(float t, Pet *p, void *ctx) {            /* ahead of Sunny on the ground; looks back, squats, hops back onto the head (1393) */
    const T4Ride *r = ctx; float tt = t < 0 ? 0 : t;
    if (tt < 28) {
        rig_pet_rest(p, 46, 8, 1.0f, G0 + t); p->walk = (tt < 26 ? tt : 26) * T4_RUN_SP / 5; p->mood = 1; p->mouth = 0; p->blink = -1;
        p->look_x = tt >= 26 ? -1 : 1; p->sq = tt >= 26 ? 0.8f : 1; p->lean = tt >= 26 ? 0 : 0.08f;
        return;
    }
    if (tt < 33) {
        float hx, hy, u = (tt - 28) / 5; t4_ride_at(r, 33, &hx, &hy); hy += 1.5f;
        rig_pet_rest(p, lerp(46, hx, u), lerp(8, hy, u) - 14 * 4 * u * (1 - u), 1.0f, G0 + t);
        p->sq = 1.12f; p->mood = 1; p->mouth = 0; p->look_x = -1; p->blink = -1; p->lean = -0.2f;
        return;
    }
    t4_ride_fn(t, p, ctx);
    p->sq *= tt < 35 ? 0.75f : 1;
}
static void s_run(float t, float len) {
    run_world(t, T4_RUN_SP, PAL_RAMP(RAMP_PEACH, 6));
    speedlines(PAL_WHITE, t, 1, 8, 9, 6, 60);
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    Skin sk[5] = { sk_hattie(), sk_fuzz(), sk_nana(), sk_pip(), sk_sunny() }; sk[3].s = 0.7f;
    if (t >= 18 && t < 28) { float a = t - 18; wd_blob_ol(-36 - a * T4_RUN_SP - a * 0.4f, 3.5f - a * 0.3f, 2 + a * 0.35f, 1.5f + a * 0.2f, 0, PAL_WHITE, PAL_GRAY_L, WB_OUT); }   /* Fuzz's brake */
    static const int ORDER[5] = { 2, 1, 4, 0, 3 };            /* back to front */
    for (int k = 0; k < 5; k++) {
        int i = ORDER[k];
        rig_play(&sk[i], c3_run, (void *)&T4_RUN[i], t, NULL);
        if (i == 4) {                                          /* the pet: ahead of Sunny, then on the head */
            T4Ride r = { &sk[4], c3_run, (void *)&T4_RUN[4], c3_pet_mood, NULL, 0, 0, 2, 1.0f };
            float x, y; t4_ride_at(&r, t, &x, &y); r.ox = rig_head_x - x; r.oy = rig_top_y - y;
            uint8_t sh = rig_shadow; if (t >= 28) rig_shadow = 0;
            rig_pet_play(c3_pet, &r, t, NULL); rig_shadow = sh;
        }
    }
    float hy = lerp(-12, 20, k_back(t, 28, 30, 2.4f));       /* "HEY!" drops in: down ON 1390, one bounce */
    if (t >= 28) tk_text_outline(170, (int)hy, "HEY!", PAL_PAINT(PAINT_LEMON, 2), PAL_PAINT(PAINT_MAGENTA, 0), 2);
    (void)len;
}
/* C4 1400-1439: "Half the park and all the fun!" - crane up: a Wall, and the same run on the other side of it.
 * Both sides run AT the Wall, toward each other. HaHaland is always screen left, Hellvile screen right. */
typedef struct { int who, shade; float x0, y, dir, sp, s, run; } T4Half;   /* who: 0 Hattie, 1 Fuzz, 2 Nana, 3 Pip, 4 Sunny; shade: 1, 2 the front one */
static void c4_run(float t, Pose *p, void *ctx) {
    const T4Half *c = ctx;
    pose_rest(p, c->x0 + c->dir * t * c->sp, c->y); p->turn = c->dir;     /* each at its own speed: the group stretches out */
    float ph = (p->x - c->x0) * c->dir / (10 * c->s);
    if (c->who == 0) p->drag = 1.5f;
    if (c->who == 2) { p->hips = 1.5f * sinf(ph * 2 * PI); p->lean -= 0.05f; }
    if (c->who == 3) { p->lean += 0.1f; p->ears = 1 + 0.25f * sinf(ph * 4 * PI); }
    if (c->who == 4) p->ears = 0.7f;
    act_stride(p, p->x - c->x0, 10 * c->s, c->run);                       /* short quick steps; the distance signed along screen x, so the shades' feet stay planted too */
    if (c->shade) { p->mshape = MO_SMILE;                      /* the shades: silent here (their track rests); the front one looks UP at the Wall */
        if (c->shade == 2) { float up = k_back(t, 30, 33, 1.15f); p->look_y = -up; p->head_tilt = 0.55f * up; p->head_dy = -1.2f * up; p->lean -= 0.12f * up;   /* the whole head goes back: it reads in silhouette */
            p->ears = 1 + 0.3f * k_pulse(t, 30, 5); p->look_x = -0.3f * up; } }   /* an ear prick; held to the cut */
    else if (c->who == 4) { p->eyes = EY_HAPPY; p->mshape = MO_SMILE; p->smile = 0.7f; }   /* Sunny never sings */
    else { p->eyes = EY_HAPPY; t4_sing(p, t, 1); }
}
static void c4_pet(float t, Pet *p, void *ctx) { (void)ctx; (void)t; p->mood = 1; p->mouth = 0; p->look_x = 1; p->blink = -1; }
static void park_two_halves(float t, float cx, float cy, float z) {
    sky_day(); wd_cam(cx, cy, z);
    wd_rect(0, -1000, 3000, 1400, PAL_PAINT(PAINT_JET, 2), 0);
    wd_rect(0, -1000, 3000, 940, PAL_PAINT(PAINT_BLOOD, 0), 0); wd_dither(0, -420, 3000, 360, PAL_PAINT(PAINT_CHERRY, 0), 7);
    for (int i = 0; i < 7; i++) { wd_rect(30 + i * 54, -40 - (i * 13) % 26, 30, 46 + (i * 13) % 26, PAL_PAINT(PAINT_JET, 1), 0); wd_rect(48 + i * 54, -30 - (i * 13) % 26, 4, 5, PAL_PAINT(PAINT_HELLFIRE, 2), 0); wd_tri(30 + i * 54, -40 - (i * 13) % 26, 60 + i * 54, -40 - (i * 13) % 26, 45 + i * 54, -58 - (i * 13) % 26, PAL_PAINT(PAINT_JET, 1)); }
    hills(-770, 9, PAL_RAMP(RAMP_GRASS, 6), 56); town_row(-362, 7, 1.0f);
    wd_rect(-3000, 0, 3000, 400, PAL_RAMP(RAMP_PEACH, 6), 0); wd_rect(0, 0, 3000, 400, PAL_PAINT(PAINT_BLOOD, 0), 0); wd_dither(0, 0, 3000, 400, PAL_PAINT(PAINT_CHERRY, 0), 5);
    lanterns(-190, -20, -64, 8, 6, NULL, G0 + t);
    wd_rect(-11, -150, 22, 156, PAL_RAMP(RAMP_STONE, 4), PAL_RAMP(RAMP_STONE, 1));                             /* the Wall */
    for (int r = 0; r < 16; r++) { wd_line(-11, -150 + r * 9.6f, 11, -150 + r * 9.6f, 0.5f, PAL_RAMP(RAMP_STONE, 1)); wd_line((r & 1) ? -3.5f : 3.5f, -150 + r * 9.6f, (r & 1) ? -3.5f : 3.5f, -140.4f + r * 9.6f, 0.5f, PAL_RAMP(RAMP_STONE, 1)); }
    for (int c = 0; c < 3; c++) wd_tri(-11 + c * 7.3f, -150, -3.7f + c * 7.3f, -150, -7.3f + c * 7.3f, -158, PAL_RAMP(RAMP_STONE, 2));
}
static void s_two_halves(float t, float len) {
    float u = k_ease(t, 0, len - 6);                           /* the crane: starts on "Half", settles on "fun", the spikes inside the frame */
    park_two_halves(t, lerp(-84, 0, u), lerp(-24, -68, u), lerp(1.9f, 0.82f, u));
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    static const float SP[5] = { 1.3f, 1.25f, 1.15f, 1.45f, 1.3f }, RUN[5] = { 1, 0.8f, 0.6f, 1, 1 };
    Skin sk[5] = { sk_hattie(), sk_fuzz(), sk_nana(), sk_pip(), sk_sunny() }; sk[3].s = 0.7f;
    static const int ORDER[5] = { 0, 2, 4, 1, 3 };            /* back to front */
    for (int k = 0; k < 5; k++) {
        int i = ORDER[k]; T4Half c = { i, 0, -150 + i * 18.0f, 6 + (i & 1) * 4, 1, SP[i], sk[i].s, RUN[i] };
        rig_play(&sk[i], c4_run, &c, t, NULL);
        if (i == 4) t4_ride(&sk[4], c4_run, &c, t, 1.0f, 2, c4_pet, NULL, NULL);   /* the pet stays on Sunny's head */
    }
    rig_shadow = 0;
    for (int k = 0; k < 5; k++) {                              /* the same run on the other side, mirrored, number for number */
        int i = ORDER[k]; Skin s = sk_shade(60 + i); T4Half c = { i, i == 4 ? 2 : 1, 150 - i * 18.0f, 6 + (i & 1) * 4, -1, SP[i], s.s, RUN[i] };
        rig_play(&s, c4_run, &c, t, NULL);
    }
}
/* C5-C7 1440-1474: "Smile, smile, smile!" - three faces, a static close-up each. Each sings its one "Smile!" on its beat,
 * then the grin locks a little too hard: the town's forced cheer. The accents are the faces', not the camera's */
static void c5_mayor(float t, Mayor *m, void *ctx) {
    (void)ctx; float tt = t < 0 ? 0 : t;
    mayor_default(m, 0, 0, 1.5f, G0 + t); m->fan = 1; m->flutter = 0; m->brow_up = 1;
    if (tt < 7) { m->expr = MX_HAPPY; m->mouth = t4_beak(t, 0.8f); m->head_dy = -0.6f * k_pulse(tt, 0, 7); m->lean = -0.04f * k_pulse(tt, 0, 7);
                  m->head_tilt = 0.05f * k_pulse(tt, 1, 6); m->armR = 0.4f + 0.5f * k_ease(tt, 0, 4); }
    else { m->expr = MX_NEUTRAL; m->mouth = 0.06f; m->eye_pop = 0.5f; m->armR = 0.9f; mayor_act_freeze(m, 1); m->blink = 0; }   /* 1447: frozen - the beak shuts on the next "mm", the eyes pop wide open and stay. The wattle and hat swing on */
}
static void c5_face(float t, Pose *p, void *ctx) {
    float tt = t < 0 ? 0 : t; int hattie = *(const int *)ctx;
    pose_rest(p, 0, 6); p->blush = 1; p->look_x = 0;
    if (!hattie) {                                             /* Nana: sings slow and round; the grin arrives slow and round, then holds */
        p->eyes = EY_HAPPY; p->head_tilt = 0.1f;              /* her happy arcs while she sings; at the grin the eyes come open, strained */
        if (tt < 6) { t4_sing(p, t, 0.8f); p->head_dy = -0.4f * k_pulse(tt, 0, 6); }
        else { float g = k_ease(tt, 6, 10); p->eyes = EY_DOT; p->pupil = -0.3f; p->mshape = MO_GRIN; p->mouth = 0.9f; p->smile = g; p->lidlo = 0.45f * g; p->head_tilt = 0.1f + 0.04f * g; p->sq = 1 + 0.03f * g; }
        p->blink = tt >= 8 && tt < 9 ? 1 : 0; if ((tt >= 7 && tt < 8) || (tt >= 9 && tt < 10)) p->lid = 0.55f;   /* one full blink (half, shut, half) - both lids, not a wink */
        act_hold(p, t, 7, 11);
    } else {                                                   /* Hattie: the held "smile", two twitches of her real eye, then the grin cracks */
        p->eyes = EY_WIDE; p->head_tilt = -0.1f; p->sweat = 1;
        if (tt < 12) { t4_sing(p, t, 0.85f); p->head_dy = -0.4f * k_pulse(tt, 0, 12); }
        else { p->mshape = MO_GRIN; p->mouth = 0.9f; p->step = 1; p->smile = ((int)tt & 1) ? 0.85f : 1.0f; p->head_dx = ((int)tt & 1) ? 0.15f : -0.15f; }
        p->blink = (tt >= 6 && tt < 7) || (tt >= 9 && tt < 10) ? 1 : 0;
        if (tt >= 11) p->lid = 0.3f;
    }
}
static void s_smile(float t, float len) {
    int k = G0 < 1445 ? 0 : G0 < 1455 ? 1 : 2;
    static const uint8_t BG[3][2] = { { PAL_PAINT(PAINT_MINT, 2), PAL_WHITE }, { PAL_PAINT(PAINT_LEMON, 2), PAL_UI_CREAM }, { PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_WHITE } };
    burst(120, 80, BG[k][0], BG[k][1], k * 0.4f + t * 0.02f, 11);
    rig_shadow = 0;
    if (k == 0) { wd_cam(2, -62, 2.7f); mayor_play(c5_mayor, NULL, t, NULL); }
    else { Skin s = k == 1 ? sk_nana() : sk_hattie(); int h = k == 2; wd_cam(0, k == 1 ? -18 : -16, 4.2f); rig_play(&s, c5_face, &h, t, NULL); }
    tk_star(k == 1 ? 60 : 184, 40, (int)(3 + 4 * k_pulse(t, 2, 8)), PAL_WHITE);
    (void)len;
}
/* C8 1475-1519: "There's NO-thing to SEE here!" - first person. The filter drops on "NO-"; the sticker lands on "SEE" */
static char cor_cell(int x, int y) { return (y == 3 && x >= 1 && x <= 12) ? '.' : '#'; }
static uint8_t cor_wall(char c, int mx, int my, float u, float v) {
    (void)c; (void)my;
    if (v > 0.86f) return PAL_PAINT(PAINT_BUBBLEGUM, 1);
    if (v < 0.12f) return PAL_PAINT(PAINT_ROSE, 0);
    return ((int)(u * 6) + mx) & 1 ? PAL_RAMP(RAMP_PASTEL_PINK, 6) : PAL_UI_CREAM;
}
static uint8_t cor_floor(float wx, float wy) { return ((int)(wx * 2) + (int)(wy * 2)) & 1 ? PAL_PAINT(PAINT_MINT, 2) : PAL_UI_MINT; }
static uint8_t cor_ceil(float wx, float wy) { (void)wy; return ((int)(wx * 2)) & 1 ? PAL_PAINT(PAINT_LAVENDER, 2) : PAL_PAINT(PAINT_SKY, 2); }
static const FpMap COR = { cor_cell, cor_wall, cor_floor, cor_ceil, PAL_RAMP(RAMP_PASTEL_PINK, 7), 0.05f };
static void s_corridor(float t, float len) {
    const float no = 5, see = 25, here = 35;
    /* the camera is "us": it creeps in on the rush, is knocked back and stops dead on "NO-" (1480), stays frozen
     * on the truth, and from the sticker on (1500) creeps and bobs on as if nothing had happened */
    float cx, bob;
    if (t < no) { cx = 2.0f + t * 0.035f; bob = sinf(t * 0.5f) * 1.5f; }
    else if (t < see) { cx = 2.175f - (t < no + 1 ? 0.06f : t < no + 2 ? 0.03f : 0); bob = 0; }
    else { float d = t - see; cx = 2.175f + d * 0.035f; bob = sinf(d * 0.5f) * 1.5f; }
    fp_camera(cx, 3.5f, 0, bob);
    fp_render(&COR);
    for (int y = FP_VH; y < TH; y++) for (int x = 0; x < TW; x++) tk_fb[y][x] = tk_fb[FP_VH - 1 - (y - FP_VH) / 2][x];          /* fill under the view */
    if (t < no) { float d = 1.5f - t * 0.2f; if (fp_sprite(cx + d, 3.5f, 0.45f, 0.02f)) puff_demon(0, 0, 2.2f, G0 + t, -1); }
    int truth = t >= no && t < see;                            /* the truth stays on under the incoming sticker until 1499 */
    if (truth) tk_post_hellify(16);
    if (t >= no) { tk_gibs(120, 76, (int)(t - no), 7); fp_lens_blood((int)((int)(t - no) / 2 * 2), 3); }
    if (truth && t >= 15) {                                    /* "thing": something at the far end opens its eyes, and blinks */
        float sx, sy, sc;
        if (fp_project(11.5f, 3.5f, 0.5f, &sx, &sy, &sc) && !(t >= 20 && t < 22)) {
            int h = t < 16 || t == 22 ? 1 : 2, ex = (int)sx, ey = (int)sy;
            tk_rect(ex - 4, ey - 1, 4, h + 2, PAL_PAINT(PAINT_JET, 1)); tk_rect(ex + 1, ey - 1, 4, h + 2, PAL_PAINT(PAINT_JET, 1));
            tk_rect(ex - 3, ey + (2 - h), 2, h, PAL_UI_RED); tk_rect(ex + 2, ey + (2 - h), 2, h, PAL_UI_RED);
        }
    }
    if (t >= no && t < no + 12) word("SPLAT", 60, 40, t - no, PAL_WHITE);
    if (t >= see - 2) {                                        /* the sticker is SLAPPED on from the upper right: contact ON "SEE" */
        static const float K[][4] = { { 290, -10, 0.75f, -0.6f }, { 200, 40, 0.80f, -0.2f }, { 120, 74, 0.94f, 0.26f }, { 120, 74, 1.05f, 0.26f }, { 120, 74, 0.99f, 0.26f } };
        int k = (int)(t - (see - 2)); if (k > 4) k = 4;
        float sx = K[k][0], sy = K[k][1], sc = k == 4 && t >= see + 3 ? 1.0f : K[k][2], rot = K[k][3] + (t >= see ? k_spring(t, see, 0.12f, 0.9f, 0.2f) : 0);
        if (k == 1) for (int g = 2; g >= 1; g--) {             /* a smear: two thin ghosts of it on the way in from the corner */
            static uint8_t keep[TH][TW];
            float w = g / 3.0f;
            memcpy(keep, tk_fb, sizeof keep);
            sticker(sx + (290 - sx) * w, sy + (-10 - sy) * w, 0.8f - 0.05f * w, rot - 0.4f * w, 0);
            for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) if (g == 2 ? ((x & 1) || (y & 1)) : ((x + y) & 1)) tk_fb[y][x] = keep[y][x];
        }
        sticker(sx, sy, sc, rot, t >= here);
        if (k == 1) for (int i = -1; i <= 1; i++)              /* and three streaks over its back half */
            for (int w = 0; w < 2; w++) tk_line((int)(sx + i * 16 + 4), (int)(sy + i * 26 - 4 + w), (int)(sx + i * 16 + 70), (int)(sy + i * 26 - 41 + w), PAL_WHITE);
        if (k == 2 || k == 3) for (int i = 0; i < 10; i++) {   /* the slap: impact ticks round the rim, two frames */
            float a = i * 2 * PI / 10 + 0.3f, r0 = (k == 2 ? 50 : 56), r1 = r0 + (k == 2 ? 9 : 5);
            tk_line((int)(sx + cosf(a) * r0 * 1.5f), (int)(sy + sinf(a) * r0), (int)(sx + cosf(a) * r1 * 1.5f), (int)(sy + sinf(a) * r1), PAL_WHITE);
        }
        if (t >= here) { float dr = (t - here) * 0.9f; tk_rect(92, 112, 2, (int)dr, PAL_UI_RED); tk_rect(91, 112 + (int)dr, 4, 2, PAL_UI_RED); }
        if (t >= see && t < see + 3) tk_post_shake(0, (int)(3 - (t - see)));
    }
    (void)len;
}
/* C9 1520-1559: "Lovely, lovely" - the Mayor struts and sings in the sun under his umbrella, eyes shut; behind the Wall
 * a storm rages. The bolts fire on the shot's own clock; on each one he tilts the umbrella toward the Wall without
 * looking. It never rains on our side: one drop gets over, onto his canopy, and he does not notice */
static void t4_storm(float t, float ts, float x0, float yb, int flash) {   /* t: the shot's frames (the bolts), ts: the song's (the drift); yb: the cloud bank */
    for (int i = 0; i < 7; i++) {
        uint8_t c = flash ? PAL_PAINT(PAINT_LAVENDER, 1 + (i & 1)) : PAL_PAINT(PAINT_GRAPE, i & 1);
        wd_blob_ol(x0 + 10 + i * 24 + 3 * sinf(ts * 0.04f + i), yb + (i % 3) * 4 - 4, 22, 11, 0, c, PAL_PAINT(PAINT_GRAPE, 0), 0);
    }
    for (uint32_t i = 0; i < 30; i++) { float x = x0 + 6 + hashf(i) * 170, y = yb + 13 + fmodf(hashf(i + 30) * 40 + ts * 3.5f, 17); wd_line(x, y, x - 1, y + 3.5f, 0.4f, PAL_PAINT(PAINT_LAVENDER, 1)); }
    for (int k = 0; k < 2; k++) {
        float a = t - (k ? 31 : 11);
        if (a >= 0 && a < 2) { float lx = x0 + 50 + k * 64; uint8_t c = PAL_PAINT(PAINT_LEMON, 2);
            wd_line(lx, yb + 13, lx - 5, yb + 20, 2.0f, c); wd_line(lx - 5, yb + 20, lx + 2, yb + 22, 2.0f, c); wd_line(lx + 2, yb + 22, lx - 4, yb + 30, 2.0f, c); }
    }
}
static void c9_mayor(float t, Mayor *m, void *ctx) {
    (void)ctx;
    mayor_default(m, 20, 0, 1.35f, G0 + t); m->flip = 1;
    mayor_act_walk(m, 46.0f * (t + 4.3f) / 40.0f, 0);      /* a step a beat: his feet plant ON 1520, 1530, 1540, 1550 */
    m->expr = MX_HAPPY; m->blink = 1; m->fan = 0.5f; m->flutter = 0;   /* eyes shut: the chief non-looker will not look */
    m->aim[1] = 1; m->aim_x[1] = m->x + 9.5f; m->aim_y[1] = -48;      /* the near hand up beside his head, on the umbrella's handle */
    m->mouth = t4_beak(t, 0.75f);                            /* he sings "Lovely, lovely" */
}
static float t4_lovely_tilt(float t) {                         /* the umbrella goes over toward the Wall on each bolt, in 3 frames, and drifts back */
    return 0.5f * (k_snap(t, 11, 3, 0.1f) * (1 - k_ease(t, 15, 23)) + k_snap(t, 31, 3, 0.1f) * (1 - k_ease(t, 35, 43)));
}
static void s_lovely(float t, float len) {
    float u = t / len;
    int flash = (t >= 11 && t < 13) || (t >= 31 && t < 33);
    sky_day(); clouds(G0 + t, 0.3f);
    wd_cam(64 + 16 * u, -82, 0.88f);                           /* it follows him; the cloud bank and his feet both in frame (feet 8 px up from the edge) */
    t4_storm(t, G0 + t, 116, -165, flash);
    hills(-160, 6, PAL_RAMP(RAMP_GRASS, 6), 56); ground(PAL_RAMP(RAMP_PEACH, 6), 0); for (int j = 1; j < 7; j++) wd_line(-600, j * 8.0f, 600, j * 8.0f, 0.4f, PAL_RAMP(RAMP_PEACH, 5));
    set_wall(t);
    lanterns(-40, 110, -100, 7, 6, NULL, G0 + t);             /* high: clear of his hat and the umbrella */
    wd_blob_ol(-20, -128, 13, 13, 0, PAL_PAINT(PAINT_LEMON, 2), PAL_WHITE, WB_OUT);
    Mayor m; mayor_solve(c9_mayor, NULL, t, &m);
    wd_blob(m.x, 0.4f, 7, 1.4f, 0, PAL_RAMP(RAMP_PEACH, 4), 0);        /* his shadow, under his feet */
    mayor_draw(&m);
    float rot = -0.2f + 0.06f * sinf(t * 0.16f) + t4_lovely_tilt(t) + 0.05f * k_pulse(t, 24.5f, 4), hx = mayor_hand_x[1], hy = mayor_hand_y[1] + 0.8f * k_pulse(t, 24.5f, 4);   /* the canopy gives under the drop */   /* over his hat; tipped to the Wall */
    umbrella(hx, hy, 1, rot);
    float tx = hx + sinf(rot) * 24, ty = hy - cosf(rot) * 24;
    if (t >= 19 && t < 25) {                                   /* 1545: one drop gets over the Wall, onto his canopy */
        float v = (t - 19) / 6, dx = lerp(118, tx + 14, v), dy = lerp(-140, ty - 3, v) - 18 * 4 * v * (1 - v);
        wd_line(dx, dy, dx + 1.2f * (1 - v), dy - 4.5f, 0.5f, PAL_PAINT(PAINT_LAVENDER, 1));   /* a fat storm drop with a trail: it reads at 1x */
        wd_blob_ol(dx, dy, 1.5f, 2.0f, 0, PAL_PAINT(PAINT_LAVENDER, 1), PAL_PAINT(PAINT_GRAPE, 0), WB_OUT); wd_blob(dx - 0.4f, dy - 0.5f, 0.45f, 0.6f, 0, PAL_WHITE, 0);
    }
    if (t >= 25 && t < 29) for (int i = -2; i <= 2; i++) { float a = t - 25, r = 1.1f - 0.2f * a;   /* the splash on his canopy: a crown of drops, four frames */
        wd_blob_ol(tx + 12 + i * (1.8f + 1.8f * a), ty - 2 - (3 - (i < 0 ? -i : i)) * (1.4f + 1.0f * a) + 1.0f * a * a, r, r, 0, PAL_PAINT(PAINT_LAVENDER, 1), PAL_PAINT(PAINT_GRAPE, 0), WB_OUT); }
    for (int i = 0; i < 2; i++) { float age = fmodf(t + i * 17, 34); if (age < 22) tk_text((int)wd_sx(mayor_head_x + 12 + age * 0.4f), (int)wd_sy(mayor_head_y - 8) - (int)(age * 0.6f), "#", PAL_PAINT(PAINT_MAGENTA, 1), 1); }
}
/* C10 1560-1599: "weather all year!" - along the top of the Wall. Something small and crowned peeks over from the other
 * side, a step at a time; looks toward HaHaland; sees US; "!" with the tom fill, and it ducks - its crown a beat late */
static void s_peek(float t, float len) {
    sky_day(); clouds(G0 + t, 0.5f);
    wd_cam(250 + 12 * k_ease(t, 0, 10), -124, 2.5f);          /* the camera notices it: it stops as the crown appears */
    t4_storm(-100, G0 + t + 40, 150, -160, 0);
    float rise;                                                /* 0 hidden .. 1 crown tips over the spikes .. 2 eyes over */
    if (t < 8) rise = 0;
    else if (t < 14) rise = k_out(t, 8, 10);
    else rise = 1 + k_ease(t, 14, 20);
    float duck = k_ease(t, 30, 32), cy = lerp(-120, -131.5f, c01(rise)) - 9.5f * c01(rise - 1);
    cy = lerp(cy, -120, duck);
    float cx = 286 - 1.5f * k_ease(t, 20, 29) * (1 - duck);   /* a moving hold: it drifts toward HaHaland as it looks */
    float sy = t >= 14 && t < 20 ? 1.1f : t >= 20 && t < 22 ? 0.95f : t >= 30 && t < 33 ? 0.8f : 1;   /* stretched on the rise; a squash */
    float tremble = t >= 10 && t < 14 ? (((int)t & 1) ? 0.3f : -0.3f) : 0;
    float crown_y = t < 32 ? cy : lerp(-131.5f - 9.5f, -120, k_ease(t, 34, 36));   /* the crown hangs in the air, then drops after it */
    if (t >= 8) {
        if (cy < -122) {
            for (int i = 0; i < 5; i++) wd_blob_ol(cx + (i - 2) * 4.2f, cy + (i & 1) * 1.6f * sy, 4.6f, 3.8f * sy, 0, PAL_PAINT(PAINT_VAPE_PURPLE, 2), PAL_PAINT(PAINT_GRAPE, 0), WB_OUT);
            wd_blob_ol(cx, cy, 8, 4.6f * sy, 0, PAL_PAINT(PAINT_VAPE_PURPLE, 2), PAL_PAINT(PAINT_VAPE_PURPLE, 2), 0);
            float lk = t < 20 ? 0 : t < 26 ? -1.0f : 0, pr = t >= 30 ? 0.35f : 0.7f;   /* looks left (HaHaland), then at us; pupils shrink on "!" */
            for (int q = -1; q <= 1; q += 2) { wd_blob_ol(cx + q * 2.6f, cy, 1.5f, 1.8f * sy, 0, PAL_WHITE, PAL_WHITE, 0); wd_blob_ol(cx + q * 2.6f + lk * 0.6f, cy + 0.2f, pr, pr * 1.3f, 0, INK, INK, 0); }
        }
        float ky = crown_y + tremble * (t < 32);
        if (ky < -124) {
            for (int i = -1; i <= 1; i++) wd_tri(cx + i * 2.6f - 1.3f, ky - 4, cx + i * 2.6f + 1.3f, ky - 4, cx + i * 2.6f, ky - 7.5f, PAL_UI_GOLD);
            wd_rect(cx - 4, ky - 4.6f, 8, 1.4f, PAL_UI_GOLD, 0);
        }
    }
    set_wall(t);
    lanterns(150, 250, -150, 6, 5, NULL, G0 + t);              /* our lanterns, clear of it */
    if (t >= 29 && t < 40) { float a = t - 30, sc = k_back(t, 29, 31, 2.2f), d = t - 35;   /* "!" with the tom fill; then it is yanked down after the crown */
        float y = wd_sy(-141) - 6 * sc - (a < 0 ? 0 : a < 5 ? a : 5) * 0.4f + (d > 0 ? 4 * d * d : 0);
        if (d <= 0 || y < wd_sy(-137) - 10) tk_text_outline((int)wd_sx(cx + 10), (int)y, "!", PAL_WHITE, PAL_PAINT(PAINT_JET, 1), 2); }   /* gone behind the spikes by 1598: a beat of empty Wall */
    (void)len;
}
/* C11 1600-1639: "BOREagotchi TIME! (hey!)" - the toy itself: it SLAMS in on the downbeat, squashes on the beats and hops
 * with its pet on "hey!". The LCD keeps its own rules: one ink, its pictures change on a tick (5 frames: two a beat) */
static void s_toy(float t, float len) {
    burst(120, 80, PAL_PAINT(PAINT_SKY, 2), PAL_WHITE, t * 0.015f, 12);
    static const float SY[] = { 0, 0.88f, 1, 1.04f, 2, 1.04f, 3, 0.99f, 4, 1.0f, 9, 1.0f, 10, 0.97f, 11, 1.0f, 19, 1.0f, 20, 0.97f, 21, 1.0f,
                                29, 1.0f, 30, 1.02f, 32, 1.03f, 33, 1.0f, 34, 0.92f, 35, 0.92f, 36, 1.0f };
    static const float OY[] = { 0, 0, 1, -4, 2, -4, 3, -1, 4, 0, 29, 0, 30, -3, 31, -6, 32, -6, 33, -2, 34, 0 };
    int k = (int)floorf(t + 0.01f);
    float sy = T4_KEY(SY, t), sx = 1 + 0.5f * (1 - sy), oy = T4_KEY(OY, t), bt = gbeat(t);
#define TX(x) (120 + ((x) - 120) * sx)
#define TY(y) (156 + ((y) - 156) * sy + oy)
    if (k == 0) for (int i = -1; i <= 1; i++) tk_rect(120 + i * 30, 0, 2, 8 + (i & 1) * 2, PAL_WHITE);      /* it came down from above */
    tk_ellipse((int)TX(120), (int)TY(84), (int)(62 * sx), (int)(72 * sy), PAL_PAINT(PAINT_ROSE, 0)); tk_ellipse((int)TX(120), (int)TY(82), (int)(60 * sx), (int)(70 * sy), PAL_PAINT(PAINT_BUBBLEGUM, 1));
    tk_ellipse((int)TX(104), (int)TY(48), (int)(22 * sx), (int)(14 * sy), PAL_PAINT(PAINT_BUBBLEGUM, 2));
    tk_rect((int)TX(76), (int)TY(42), (int)(88 * sx), (int)(66 * sy), PAL_PAINT(PAINT_ROSE, 0)); tk_rect((int)TX(79), (int)TY(45), (int)(82 * sx), (int)(60 * sy), PAL_UI_MINT);
    static const char *IC = "@ * # ~ +";  tk_text((int)TX(86), (int)TY(48), IC, PAL_PAINT(PAINT_TEAL, 0), 1);
    int tick = (int)(t / 5); float tt = tick * 5.0f;           /* the LCD's clock */
    int px = 120 + ((tick % 4) == 1 ? 10 : (tick % 4) == 3 ? -10 : 0);
    float hop = tt >= 20 && tt < 25 ? 9 : tt >= 30 && tt < 35 ? 6 : 0;   /* its hops land ON 1620 and 1630 */
    if (t >= 20) for (int i = 0; i < 2; i++) {                 /* hearts in the LCD's own ink, under the icons either side of the pet, a pixel up a tick */
        int hx = i ? 151 : 89, hy = 66 - (int)((tt - 20) / 5) - i * 3; if (hy < 58) hy += 8;
        tk_heart((int)TX(hx), (int)TY(hy), 2, PAL_PAINT(PAINT_TEAL, 0));
    }
    wd_cam(0, 0, 1); rig_shadow = 0;
    rig_pet(TX((float)px) - 120, TY(99 - hop) - 80, 2.8f, tt, 0, ((tick & 1) ? 0.92f : 1.05f) * sy / sx, t >= 20 ? 1 : 0, 0);
    for (int i = 0; i < 3; i++) { int down = ((int)bt % 3) == i && fmodf(t, 10) < 4; tk_circle((int)TX(96 + i * 24), (int)TY(126) + (down ? 1 : 0), 6, PAL_PAINT(PAINT_ROSE, 0)); tk_circle((int)TX(96 + i * 24), (int)TY(124) + (down ? 2 : 0), 5, i == 1 ? PAL_PAINT(PAINT_LEMON, 2) : PAL_WHITE); }
#undef TX
#undef TY
    tk_text_outline(8, 8, "feed", PAL_WHITE, PAL_PAINT(PAINT_MAGENTA, 0), 1); tk_text_outline(200, 8, "hug", PAL_WHITE, PAL_PAINT(PAINT_MAGENTA, 0), 1); tk_text_outline(8, 144, "clean", PAL_WHITE, PAL_PAINT(PAINT_MAGENTA, 0), 1); tk_text_outline(194, 144, "love", PAL_WHITE, PAL_PAINT(PAINT_MAGENTA, 0), 1);
    (void)len;
}
/* C12 1640-1679: "Clean it, love it, hold it tight!" - a messy chore, heart eyes, a squeeze that goes a little too far */
static void c12_sweep(float t, Pose *p, void *ctx) {      /* contact, pull back, FLICK on "it" (1645), relief */
    (void)ctx; float tt = t < 0 ? 0 : t;
    pose_rest(p, -14, 8); p->turn = 0.7f;
    float back = k_ease(tt, 0.5f, 3), flick = k_snap(tt, 3, 2, 0.15f);
    p->armR = 1.0f - 0.4f * back + 0.9f * flick; p->elbR = -0.5f + 0.3f * flick; p->armL = 0.9f; p->elbL = -1.5f;   /* the far arm stays in */
    p->lean = 0.14f - 0.06f * back + 0.1f * k_pulse(tt, 3, 5); p->smear = tt >= 3 && tt < 6 ? 1 : 0;
    float relief = k_ease(tt, 5.5f, 7);
    p->eyes = relief > 0.5f ? EY_CLOSED : EY_SQUINT; p->mshape = relief > 0.5f ? MO_SMILE : MO_WOBBLE; p->sweat = 1 - relief;
    p->sq = 1 - 0.04f * relief; p->ears = 1 - 0.2f * relief;
    act_hold(p, t, 7, 6);
}
static void c12_clean_pet(float t, Pet *p, void *ctx) {   /* proud of its pile; watches it go 2 frames after the flick; looks back at Sunny */
    (void)ctx;
    rig_pet_rest(p, 31, 8, 1.2f, G0 + t); p->mood = 0; p->mouth = 0.2f; p->blush = t >= 9 ? 1 : 0;   /* open eyes (the closed arcs under the cap's rim read as "X X"): its looks show */
    p->look_x = t < 7 ? -1 : t < 9 ? 1 : -1; p->look_y = t >= 7 && t < 9 ? -0.6f : 0;
    p->lean = t >= 7 && t < 9 ? 0.08f : 0; p->sq = 1 + 0.04f * k_pulse(t, 8.5f, 3); p->blink = -1;
}
static void c12_squeeze(float t, Pose *p, void *ctx) {    /* a squeeze at the chest, kneeling; it peaks ON "tight" (1670) */
    (void)ctx; float tt = t < 0 ? 0 : t, in = k_back(tt, -3, 2, 1.4f), ex = k_pulse(tt, 6, 8);
    pose_rest(p, -6, 8); p->turn = 0.5f; p->kneel = 0.5f;
    p->armL = lerp(0.6f, 1.2f, in); p->elbL = lerp(-0.6f, -1.6f, in); p->armR = lerp(0.6f, 1.3f, in); p->elbR = lerp(-0.6f, -1.6f, in);
    p->head_tilt = 0.25f * in + 0.05f * ex; p->eyes = EY_CLOSED; p->mshape = MO_SMILE; p->smile = 0.5f + 0.4f * ex; p->blush = 1;
    p->sq = 1 - 0.06f * ex; p->ears = 1 - 0.3f * ex; p->lean = 0.05f * ex;
    act_hold(p, t, 2, 5);
}
typedef struct { float x, y; } T4At;
static void c12_squeeze_pet(float t, Pet *p, void *ctx) {
    const T4At *a = ctx;
    static const float SQ[] = { 0, 0.95f, 5, 0.95f, 8, 0.82f, 10, 0.72f, 12, 0.76f, 13, 0.9f, 15, 1.08f, 16, 1.02f, 17, 1.0f };
    rig_pet_rest(p, a->x, a->y, 1.5f, G0 + t);
    p->sq = T4_KEY(SQ, t); p->look_x = -0.5f; p->blush = 1; p->blink = -1;
    p->mood = t >= 9 && t < 14 ? 0 : 1; p->mouth = 0;         /* ON "tight" its eyes pop open - the squeak is its body, not its voice */
}
static void s_clean(float t, float len) {
    int k = G0 < 1645 ? 0 : G0 < 1655 ? 1 : 2;
    static const uint8_t BG[3][2] = { { PAL_PAINT(PAINT_SKY, 2), PAL_WHITE }, { PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_WHITE }, { PAL_PAINT(PAINT_LEMON, 2), PAL_UI_CREAM } };
    if (k == 1) burst(120, 90, BG[k][0], BG[k][1], -t * 0.03f, 9);   /* the heart eyes stay a graphic insert; the chores are on the plaza */
    rig_shadow = 0;
    if (k == 0) {                                          /* what a pet leaves behind: two strokes, and the pile FLIES */
        t4_plaza_close(t, 0, -10, 3.0f); Skin s = sk_sunny(); rig_play(&s, c12_sweep, NULL, t, NULL);
        float hx = rig_hand_x[1], hy = rig_hand_y[1], bx = hx + 9, by = 8 - 4 * k_pulse(t, 4, 4);
        wd_line(hx, hy, bx, by - 3, 1.0f, PAL_RAMP(RAMP_WOOD, 5)); wd_quad(bx - 3, by - 3, bx + 3, by - 3, bx + 5, by + 2, bx - 5, by + 2, PAL_PAINT(PAINT_LEMON, 1), INK);
        float f = t - 5, px = 8, py = 0, r = 0;
        if (f >= 0) { px = 8 + 13 * f; py = -18 * f + 2.6f * f * f; r = f * 1.3f; }   /* off frame right in a spinning arc */
        if (px < 60) for (int i = 0; i < 3; i++) { float ox = -sinf(r) * i * 2.6f, oy = cosf(r) * i * 2.6f;
            wd_blob_ol(px + ox, 8 + py - oy, 4 - i * 1.1f, 1.9f, r, PAL_PAINT(PAINT_CHOCOLATE, 2), INK, WB_OUT); }
        if (t >= 5) tk_sparkles((int)wd_sx(8), (int)wd_sy(4), (int)t - 5, 6, 12);   /* where it was: spotless */
        rig_pet_play(c12_clean_pet, NULL, t, NULL); rig_shadow = 0;
    } else if (k == 1) {                                   /* heart eyes */
        wd_cam(0, -11, 4.6f); float u = k_back(t, 0, 5, 2.2f);
        rig_pet(0, 0, 2.2f * (0.8f + 0.2f * u), G0 + t, 0, 1 - 0.06f * k_pulse(t, 0, 5), 1, 0);
        for (int q = -1; q <= 1; q += 2) heart_w(q * 3.8f, -10, 2.2f * u, PAL_UI_RED);
        tk_hearts(120, 50, (int)t + 6, 5);
    } else {                                               /* the squeeze: its eyes pop on "tight" */
        t4_plaza_close(t, 0, -14, 3.3f);
        Skin s = sk_sunny(); rig_play(&s, c12_squeeze, NULL, t, NULL); rig_shadow = 0;
        T4At a = { rig_body_x + 3.6f, rig_body_y + 5.0f }; float hx = rig_hand_x[1] + 0.5f, hy = rig_hand_y[1] + 2.0f;   /* the paw low on its side: both eyes clear for the pop */
        rig_pet_play(c12_squeeze_pet, &a, t, NULL);
        wd_blob_ol(hx, hy, 1.9f, 1.9f, 0, s.fur, INK, WB_OUT);  /* the near paw over it */
        if (t >= 10) { heart_w(4, -27 - (t - 10) * 0.7f, 3.2f, PAL_UI_RED); word("squeak", 184, 72, t - 10, PAL_PAINT(PAINT_MAGENTA, 0)); }
    }
    (void)len;
}
/* C13 1680-1719: "BOREagotchi TIME! (hey!)" - the Bubble Wand. One big swing sends three bubbles off; Sunny conducts the
 * pops with two flicks: ON 1700 and ON 1710. Each puff demon sees its bubble coming; the third one gets away (to s_bite) */
static void c13_wand(float t, Pose *p, void *ctx) {
    (void)ctx; float tt = t < 0 ? 0 : t;
    pose_rest(p, -27, 6); p->turn = 0.9f;                      /* 2 units further in: the far paw clears the frame's edge */
    float a = k_antic(tt, 2, 8, 0.6f);                         /* the big swing, with its lunge */
    float arm = 0.7f + 1.4f * a + 0.06f * sinf((tt - 8) * 0.8f) * (tt > 8 && tt < 16);
    arm = lerp(arm, 1.2f, k_ease(tt, 15, 18));                 /* down, ready ... */
    arm += 0.6f * k_snap(tt, 18, 2, 0.2f);                     /* ... the quick flick: bubble 1 pops ON 1700 */
    arm = lerp(arm, 1.35f, k_ease(tt, 22, 27));
    arm += 0.35f * k_snap(tt, 28, 2, 0.15f);                   /* a smaller flick: bubble 2 pops ON 1710 */
    p->armR = arm; p->elbR = 0.2f; p->pawR = PW_HOLD; p->gripR = 0.9f;
    float lunge = a * (1 - k_ease(tt, 10, 16));
    p->lean = -0.12f + 0.28f * lunge + 0.08f * k_pulse(tt, 18, 4) + 0.05f * k_pulse(tt, 28, 4);
    float shift = 2.2f * lunge;                                /* the lunge: the body goes forward over a planted stance, the feet stay put */
    p->x += shift; p->kneel += 0.35f * lunge; p->plant = 1; p->plantLx = -1.6f - shift; p->plantRx = 1.8f - shift;
    p->sq = 1 - 0.06f * k_pulse(tt, 1, 4) - 0.04f * k_pulse(tt, 17, 3) - 0.03f * k_pulse(tt, 27, 3);
    p->smear = (tt >= 4 && tt < 9) || (tt >= 18 && tt < 21) ? 1 : 0;
    p->armL = 0.9f; p->elbL = -0.8f;
    p->mshape = MO_SMILE; p->smile = 0.7f;                     /* Sunny conducts; never sings */
    p->eyes = (tt >= 20 && tt < 24) || (tt >= 30 && tt < 34) ? EY_HAPPY : EY_DOT; p->look_x = 0.8f; p->look_y = -0.3f;
    act_hold(p, t, 34, 5);
}
static void c13_pet(float t, Pet *p, void *ctx) {             /* on Sunny's head: eyes on the bubbles; flinches at each pop, 2 frames late */
    (void)ctx; p->mood = 1; p->mouth = 0; p->look_x = 1; p->look_y = -0.4f; p->blink = -1;
    p->sq *= 1 - 0.15f * (k_pulse(t, 21, 3) + k_pulse(t, 31, 3));
}
static void s_bubbles(float t, float len) {
    wd_cam(8, -32, 2.0f); fair_backdrop(G0 + t, -100, 100);  /* the fair as a far layer, its lanterns in frame (it drew with a stale camera before) */
    wd_cam(8, -26, 2.3f);                                      /* static: Sunny's feet in, the three demons in */
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    Skin s = sk_sunny();
    float SX, SY;                                              /* where the bubbles leave the wand: its tip at the top of the swing (1692) */
    { static uint8_t keep[TH][TW]; memcpy(keep, tk_fb, sizeof keep); rig_play(&s, c13_wand, NULL, 12, NULL);
      float a = rig_hand_a[1]; SX = rig_hand_x[1] + cosf(a) * 9; SY = rig_hand_y[1] + sinf(a) * 9; memcpy(tk_fb, keep, sizeof keep); }
    rig_play(&s, c13_wand, NULL, t, NULL);
    float hx = rig_hand_x[1], hy = rig_hand_y[1], wa = rig_hand_a[1], wx = hx + cosf(wa) * 7, wy = hy + sinf(wa) * 7;
    wd_line(hx - cosf(wa) * 1.5f, hy - sinf(wa) * 1.5f, wx, wy, 0.9f, PAL_PAINT(PAINT_BUBBLEGUM, 1)); wd_blob_ol(wx + cosf(wa) * 2, wy + sinf(wa) * 2, 2.6f, 2.6f, 0, PAL_PAINT(PAINT_SKY, 2), PAL_PAINT(PAINT_BUBBLEGUM, 0), WB_OUT);
    rig_grip(1, wa, 0);
    t4_ride(&s, c13_wand, NULL, t, 1.0f, 2, c13_pet, NULL, NULL);
    for (int i = 0; i < 3; i++) {
        float born = 8 + i * 4, trip = i < 2 ? 8 : 18, pop = i < 2 ? 20 + i * 10 : 38, hx_ = 8 + i * 18, hy_ = -22 - (i & 1) * 12;
        float u = c01((t - born) / trip), caught = i < 2 && u >= 1;
        float clock = G0 + fminf(t, born + trip - 3) + i * 9;  /* it sees the bubble coming: its bob freezes 3 frames before */
        float dx = i == 2 ? 30 * k_ease(t, 34, 37) : 0;        /* the third sees its bubble (1712) and slips out of frame right */
        if (t < pop) {
            float bx = lerp(SX, hx_, u), by = lerp(SY, hy_, u) - 3 * sinf(t * 0.4f + i) * u;
            if (!caught) puff_demon(hx_ + dx, hy_, 1.3f, i == 2 && t >= 32 ? G0 + 32 + i * 9 : clock, -1);
            if (t >= born) {
                float r = lerp(2, 9, u) * (1 + 0.06f * sinf(t * 0.9f + i));
                if (caught) puff_demon(bx, by, 1.2f, clock, -1);
                int sx = (int)wd_sx(bx), sy = (int)wd_sy(by), rr = (int)(r * wd_z); tk_ring(sx, sy, rr, PAL_PAINT(PAINT_SKY, 2)); tk_ring(sx, sy, rr - 1, PAL_WHITE); tk_px(sx - rr / 2, sy - rr / 2, PAL_WHITE); tk_px(sx - rr / 2 + 1, sy - rr / 2 + 1, PAL_WHITE);
            }
        } else if (i < 2) { hug_puff(hx_, hy_ - 3 * sinf(pop * 0.4f + i), t - pop, 70 + i); word("POP", wd_sx(hx_), wd_sy(hy_ - 16), t - pop, PAL_PAINT(PAINT_MAGENTA, 0)); }
        else if (t < pop + 2) tk_star((int)wd_sx(hx_), (int)wd_sy(hy_), 4 - (int)(t - pop) * 2, PAL_WHITE);   /* the empty one: a small spark, no sound */
    }
    float hyy = lerp(-12, 18, k_back(t, 28, 30, 2.4f));        /* "HEY!" drops in: down ON 1710 */
    if (t >= 28) tk_text_outline(14, (int)hyy, "HEY!", PAL_PAINT(PAINT_LEMON, 2), PAL_PAINT(PAINT_MAGENTA, 0), 2);
    (void)len;
}
/* C14 1720-1759: "It won't bite you! ...Well, it might!" - innocent; eyes open on "Well"; it leans back, lunges, and the
 * jaws SHUT on the demon ON "might" (1750); the cheeks bulge, two chews, the gulp - and the horn nubs pop (1756) */
static void c14_pet(float t, Pet *p, void *ctx) {
    (void)ctx; float tt = t < 0 ? 0 : t;
    float back = k_ease(tt, 21, 26), lunge = k_out(tt, 27, 30);
    float x = -14 - 5 * back * (1 - lunge) + 24 * lunge;      /* it stays where it bit */
    rig_pet_rest(p, x, 4 - 4 * k_pulse(tt, 26.5f, 5), 2.6f, G0 + t);
    static const float SQ[] = { 0, 1, 9, 1, 10, 0.95f, 11, 1.02f, 12, 1, 21, 1, 26, 0.86f, 27, 0.9f, 28, 1.15f, 29, 1.2f, 30, 1.12f, 31, 1.12f,
                                34, 1.12f, 35, 0.85f, 36, 0.92f, 37, 1.03f, 38, 1 };
    p->sq = T4_KEY(SQ, tt);
    if (tt < 20) { p->mood = 1; p->mouth = 0; p->lean = 0.06f * sinf(tt * 2 * PI / 20); }   /* innocent: a sway every two beats */
    else if (tt < 27) { p->mood = 0; p->mouth = 0; p->look_x = 1; p->lean = -0.1f * back; }   /* "Well": eyes open, on the demon */
    else if (tt < 30) { p->mood = 4; p->mouth = c01(k_snap(tt, 27, 2, 0.1f)); p->lean = 0.12f; p->look_x = 1; }
    else if (tt < 35) { p->mood = 4; int k = (int)tt; p->mouth = (k == 32 || k == 34) ? 0.2f : 0; p->lean = (k & 1) ? 0.1f : -0.1f; }   /* something struggles inside */
    else if (tt < 37) { p->mood = 0; p->mouth = 0; }
    else { p->mood = 1; p->mouth = 0; p->look_x = 0; }         /* innocent smile, with horns, to camera */
    p->horn = tt >= 35.5f ? k_back(tt, 35, 41, 3.0f) : 0; p->blink = -1;          /* the horn nubs pop ON 1756, with the POP */
}
static void s_bite(float t, float len) {
    burst(120, 86, PAL_RAMP(RAMP_PASTEL_PINK, 7), PAL_UI_CREAM, t * 0.01f, 10);
    wd_cam(4, -14, 3.0f); rig_shadow = 0;
    if (t < 30) {                                              /* the one that got away pops in ON 1720 (the POP) */
        static const float SC[] = { 0, 0.75f, 1, 1.12f, 2, 0.97f, 3, 1.0f };
        float sc = 1.5f * T4_KEY(SC, t), dx = 16 + 4 * k_ease(t, 26, 29) + (t >= 26 ? (((int)t & 1) ? 0.5f : -0.5f) : 0), dy = -10;
        float clock = G0 + (t < 24 ? t : 24);                  /* 1744: it stops bobbing - it has seen the eyes */
        if (sc > 0.05f) puff_demon(dx, dy, sc, clock, -1);
        if (t < 3) tk_star((int)wd_sx(dx), (int)wd_sy(dy), 9 - (int)t * 3, PAL_WHITE);   /* POP: here it is */
        if (t >= 8 && t < 24) { wd_blob_ol(dx - 3, dy + 4.5f + 1.5f * sinf(t * 1.3f), 1.2f, 2.2f, 0, PAL_PAINT(PAINT_ROSE, 1), INK, WB_OUT); word("nyeh", wd_sx(dx + 6), wd_sy(dy - 14), t - 8, PAL_WHITE); }
    } else tk_confetti((int)wd_sx(14), (int)wd_sy(-10), (int)(t - 30), 9);
    Pet pet; rig_pet_play(c14_pet, NULL, t, &pet);
    word("CHOMP", 190, 34, t - 30, PAL_PAINT(PAINT_MAGENTA, 0));   /* up and right, clear of the tipped cap */
    if (t >= 30 && t < 32) tk_post_shake(2, 0);
    if (t >= 37) tk_star((int)wd_sx(pet.x + 4), (int)wd_sy(-14), (int)(2 + 3 * k_pulse(t, 37, 8)), PAL_WHITE);
    (void)len;
}
/* C15 1760-1799: "When the lanterns all go" - evening comes down in one sweep; the cast under the lantern string,
 * each looking up at a different lantern, at its own moment. C16 1800-1839: "out" - four lanterns go out, one a beat,
 * from the Wall side, and each one sets off one person. One clock runs through both shots (T = song frame - 1760),
 * so nobody resets at the cut on "out". Mascotty stands at the back the whole time and does not move at all */
typedef struct { int who; float x0, y, seed, delay, lx; } T4Night;
static const T4Night T4_NIGHT[4] = { { 0, -50, 4, 3, 3, 0.1f }, { 1, -28, 6, 7, 0, 0.5f }, { 2, 4, 8, 11, 5, -0.3f }, { 3, 34, 10, 5, 8, 0.7f } };
static void t4_night(float t, Pose *p, void *ctx) {
    const T4Night *c = ctx; float T = G0 + t - 1760, Tt = T < 0 ? 0 : T;
    static const float TURN[4] = { 0.6f, 0.2f, -0.4f, 0.5f };   /* Pip to the Wall (curious), Fuzz, Nana to Pip (the grandmother's eye), Sunny */
    pose_rest(p, c->x0, c->y); p->turn = TURN[c->who];
    float up = k_antic(Tt, 8 + c->delay, 18 + c->delay, 0.2f) * (1 - k_ease(Tt, 40, 44));   /* the look-up, at its own moment; "out" ends it */
    p->head_tilt = (p->turn > 0 ? -1 : 1) * 0.18f * up; p->look_y = -0.9f * up; p->look_x = c->lx * up;
    p->eyes = EY_DOT; p->mshape = MO_SMILE; p->smile = 0.3f;
    switch (c->who) {
    case 0: {                                                  /* Pip: a small "o" at the lantern; on "out" scurries behind Fuzz and hides */
        if (Tt < 41) { p->mshape = MO_O; p->mouth = 0.25f * c01(up * 1.5f); }
        else { p->mshape = MO_FLAT; p->eyes = EY_WIDE; p->ears = 1 - 0.15f * k_ease(Tt, 43, 47); p->sq = 1 + 0.05f * k_pulse(Tt, 40, 3);   /* the ears stay up, behind his head: drooped they stick out sideways */
               float tuck = k_ease(Tt, 44, 48); p->armL = lerp(p->armL, 0.15f, tuck); p->armR = lerp(p->armR, 0.15f, tuck);   /* Mr. Flops held in close */
               p->elbL = lerp(p->elbL, -1.6f, tuck); p->elbR = lerp(p->elbR, -1.6f, tuck); p->sq *= 1 - 0.12f * tuck; p->head_dy += 1.6f * tuck; p->head_tilt = 0; }   /* curled up small, head down: nothing sticks out */
        act_walk_to(p, Tt, 41, 46, c->x0, -27.7f, 3);         /* right behind Fuzz's middle: the cassock hides all of Pip, ears and Mr. Flops too */
        p->kneel = 1.0f * k_ease(Tt, 44, 48); p->turn = lerp(p->turn, 0, k_ease(Tt, 45, 48));   /* and turns its back to us, small, into his robe */
        break; }
    case 1: {                                                  /* Fuzz: the protector. Gathers Pip behind him, then turns to the fog */
        float g = k_snap(Tt, 41, 2, 0.1f) * (1 - k_ease(Tt, 43, 46));
        p->armL = 0.35f + 1.05f * g + 0.15f * k_ease(Tt, 43, 46); p->elbL = -0.5f * g;
        float toPip = k_ease(Tt, 41, 44), toFog = k_ease(Tt, 77, 81);
        p->turn = lerp(lerp(0.2f, -0.3f, toPip), 0.35f, toFog);   /* the rig turns his head 3 frames ahead: to the fog on 1834 */
        if (Tt >= 41) { p->mshape = MO_FLAT; p->smile = 0; p->look_x = -0.6f * (1 - k_ease(Tt, 72, 74)) + 1.0f * k_ease(Tt, 72, 74); }
        p->scowl = 0.15f * k_ease(Tt, 41, 44) + 0.2f * k_ease(Tt, 75, 77);   /* brows set on 1836 */
        break; }
    case 2: {                                                  /* Nana: feels it first (a paw to her chest), flinches, then goes to Fuzz */
        float chest = k_ease(Tt, 30, 36), mouthp = k_ease(Tt, 52, 55);
        p->armR = 0.35f + 0.85f * chest + 0.35f * mouthp; p->elbR = -1.8f * chest - 0.5f * mouthp;
        p->sq = 1 - 0.08f * (Tt >= 52 && Tt < 54);
        if (Tt >= 52) { p->eyes = EY_WIDE; p->mshape = MO_FLAT; p->smile = 0; p->look_x = 0.8f; p->look_y = 0; }
        act_walk_to(p, Tt, 53, 61, c->x0, -10, 2);
        break; }
    default: {                                                 /* Sunny: ears flat on the third lantern, two steps back from the fog */
        float flat = k_snap(Tt, 62, 2, 0.1f);
        p->ears = 1 - 0.5f * flat;
        if (Tt >= 62) { p->eyes = EY_WIDE; p->mshape = MO_FLAT; p->smile = 0; p->look_x = 0.9f; p->look_y = 0; }
        act_walk_to(p, Tt, 63, 71, c->x0, 18, 2);
        break; }
    }
    act_idle(p, G0 + t, c->seed, c->who == 0 ? 0.5f * (1 - k_ease(Tt, 44, 47)) : 0.5f);   /* hidden Pip holds its breath: no ear flick shows past him */
}
static void t4_night_pet(float t, Pet *p, void *ctx) {        /* on Sunny's head: looks up last; glares at the fog from 1820 */
    (void)ctx; float T = G0 + t - 1760;
    p->horn = 0.5f;                                            /* the bite left its mark */
    if (T < 60) { p->mood = 0; p->look_y = -0.8f * k_ease(T, 22, 25); p->look_x = 0.3f * k_ease(T, 22, 25); }
    else { p->mood = 3; p->look_x = 1; p->sq *= 1 - 0.1f * k_pulse(T, 60, 4); p->blink = -1; }
}
/* a palette colour as it looks under tk_post_darken(level): the one pixel's trip through the whole-frame map */
static uint8_t t4_dark(uint8_t c, int level) {
    static uint8_t keep[TH][TW]; memcpy(keep, tk_fb, sizeof keep);
    tk_fb[0][0] = c; tk_post_darken(level); c = tk_fb[0][0]; memcpy(tk_fb, keep, sizeof keep); return c;
}
/* draw something in its own light: it is darkened to `level` while the rest of the frame keeps the darken it had */
static uint8_t t4_keep[TH][TW], t4_mark[TH][TW];
static void t4_own_light_begin(void) { memcpy(t4_keep, tk_fb, sizeof t4_keep); }
static void t4_own_light_end(int level) {
    memcpy(t4_mark, tk_fb, sizeof t4_mark); tk_post_darken(level);
    for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) if (t4_mark[y][x] == t4_keep[y][x]) tk_fb[y][x] = t4_keep[y][x];
}
static int t4_night_level;                                     /* the set's darken level, for the cast's shadows */
static void night_plaza(float t, float dusk, const float *lit, float cx, float z) {
    if (dusk < 0.5f) sky_dusk(); else sky_night(G0 + t);
    wd_cam(cx, -34, z);
    hills(-200, 9, dusk < 0.5f ? PAL_RAMP(RAMP_GRASS, 5) : PAL_RAMP(RAMP_GRASS, 2), 56); town_row(-180, 5, 1.0f);
    ground(PAL_RAMP(RAMP_PEACH, 5), 0); for (int j = 1; j < 7; j++) wd_line(-600, j * 8.0f, 600, j * 8.0f, 0.4f, PAL_RAMP(RAMP_PEACH, 4));
    set_wall(t);
    t4_night_level = (int)lerp(15, 9, dusk);
    tk_post_darken(t4_night_level);
    wd_blob(64, 1.3f, 5.5f, 1.1f, 0, t4_dark(PAL_RAMP(RAMP_PEACH, 3), t4_night_level), 0);   /* her shadow, in the set's light */
    t4_own_light_begin(); mascotty(64, 1, 0.62f); t4_own_light_end(t4_night_level > 12 ? t4_night_level : 12);   /* Mascotty at the back of the plaza, feet on its far edge, smaller for the
                                                                  distance: perfectly still; the evening dims her only so far (level 12), then
                                                                  her light from nowhere holds while the rest goes dark */
    lanterns(-70, 106, -70, 4, 7, lit, G0 + t);               /* one steady clock: a step in the light never jolts their sway */
}
static void night_cast(float t) {
    uint8_t sh = t4_dark(PAL_RAMP(RAMP_PEACH, 3), t4_night_level);   /* the shadow in the same light as the ground: always darker than it */
    Skin f = sk_fuzz(), n = sk_nana(), s = sk_sunny(), p = sk_pip(); p.s = 0.7f;
    rig_shadow = G0 + t - 1760 >= 47 ? 0 : sh;                 /* hidden behind Fuzz, Pip's shadow is inside his */
    rig_play(&p, t4_night, (void *)&T4_NIGHT[0], t, NULL); rig_shadow = sh; rig_play(&f, t4_night, (void *)&T4_NIGHT[1], t, NULL);   /* Pip first: Fuzz hides Pip */
    rig_play(&n, t4_night, (void *)&T4_NIGHT[2], t, NULL);
    rig_play(&s, t4_night, (void *)&T4_NIGHT[3], t, NULL); t4_ride(&s, t4_night, (void *)&T4_NIGHT[3], t, 1.0f, 2, t4_night_pet, NULL, NULL);
    rig_shadow = 0;
}
static void s_dusk(float t, float len) {
    float u = k_ease(t, 0, len), dusk = floorf(t / 10 + 0.01f) * 0.1663f;   /* the light goes down a step ON each beat (1770, 1780, 1790), like a lighting cue */
    night_plaza(t, dusk, NULL, lerp(4, 10, u), 1.5f);
    night_cast(t);
}
static void s_out(float t, float len) {
    float lit[4]; int n_out = 0;
    for (int i = 0; i < 4; i++) { lit[3 - i] = t < i * 10 ? 1 : 0; n_out += t >= i * 10; }
    night_plaza(t, 0.5f + 0.12f * n_out, lit, 10, 1.5f);   /* everyone draws together; Mascotty does not. The fog rolls over her */
    for (int i = 0; i < 4; i++) { float a = t - i * 10; if (a >= 0 && a < 14) { wd_blob_ol(lant_x[3 - i] + a * 0.2f, lant_y[3 - i] - 5 - a * 0.7f, 1.6f + a * 0.12f, 1.3f + a * 0.1f, 0, PAL_GRAY_L, PAL_GRAY, WB_OUT); word("pff", wd_sx(lant_x[3 - i]), wd_sy(lant_y[3 - i] - 12), a, PAL_WHITE); } }
    int eyes = t < 10 ? 0 : n_out >= 4 ? 8 : n_out >= 3 ? 4 : 2;   /* the first eyes open with the second lantern (1810), Pip long hidden */
    fog(0.14f * n_out + 0.02f * fmodf(t, 10) * 0.3f, G0 + t, 0, eyes);
    night_cast(t);
    (void)len;
}
/* C17 1840-1879: "here's what we" - Father Fuzz faces the dark and rolls up his plush sleeves, one a beat. He sings
 * his own line; one swallow of doubt, then the chin comes up and the paws go to the hips ON "we" */
static void c17_fuzz(float t, Pose *p, void *ctx) {
    (void)ctx; float tt = t < 0 ? 0 : t;
    pose_rest(p, 0, 10); p->turn = 0.15f;                     /* almost front: both forearms show */
    float a1 = k_ease(tt, 1, 5), p1 = k_snap(tt, 6, 4, 0.1f);  /* roll 1: the left forearm across, the right paw pushes up it, ON 1850 */
    float sw = k_ease(tt, 11, 15), p2 = k_snap(tt, 16, 4, 0.1f);   /* change hands; roll 2 ON 1860 */
    float hip = k_back(tt, 25, 30, 2.0f);                      /* paws to hips ON 1870 */
    /* the pushing paw starts at the other wrist and slides up that forearm to the elbow: a clear 5-unit stroke */
    float aL = lerp(0.35f, 1.1f, a1), eL = lerp(0, -1.7f, a1), aR = lerp(0.35f, 0.6f, a1) + 0.45f * p1, eR = lerp(0, -2.5f, a1) + 0.9f * p1;
    aL = lerp(aL, 0.6f, sw) + 0.45f * p2; eL = lerp(eL, -2.5f, sw) + 0.9f * p2;
    aR = lerp(aR, 1.1f, sw); eR = lerp(eR, -1.7f, sw);
    p->armL = lerp(aL, 1.2f, hip); p->elbL = lerp(eL, -1.7f, hip); p->armR = lerp(aR, 1.2f, hip); p->elbR = lerp(eR, -1.7f, hip);
    p->shrugL = 0.8f * k_pulse(tt, 6, 7); p->shrugR = 0.8f * k_pulse(tt, 16, 7);
    p->head_tilt = -0.06f * k_pulse(tt, 3, 10) + 0.06f * k_pulse(tt, 13, 10);
    float work = k_ease(tt, 2, 4) * (1 - k_ease(tt, 21, 24)), doubt = k_pulse(tt, 23, 5), chin = k_ease(tt, 27, 30);
    p->look_x = 0.8f * (1 - k_ease(tt, 2, 4)) + 0.8f * chin; p->look_y = 0.6f * work + 0.8f * doubt - 0.1f * chin;
    p->eyes = EY_DOT; p->brow = 0.15f * chin; p->scowl = 0.15f - 0.45f * doubt;   /* resolved, not angry (a light set of the brows); one touch of doubt (the priest whose hug once failed) */
    p->head_dy = 0.4f * doubt - 0.6f * chin; p->sq = (1 - 0.03f * doubt) * (1 + 0.04f * chin);
    t4_sing(p, t, 0.75f);                                      /* "here's what we": his line, with the breath in at 1846-1848; sung warm, not bared */
    if (p->mshape == MO_SMILE && p->mouth == 0) p->mshape = MO_FLAT;
    p->smile = 0.4f * chin;
    act_hold(p, t, 30, 9);
}
static void s_sleeves(float t, float len) {
    sky_night(G0 + t); wd_cam(4, -14, 2.8f);                   /* static, full figure: the chest and the paws clear */
    ground(PAL_RAMP(RAMP_PEACH, 3), 0); for (int j = 1; j < 4; j++) wd_line(-600, j * 8.0f, 600, j * 8.0f, 0.4f, PAL_RAMP(RAMP_PEACH, 2));
    tk_post_darken(10);
    fog(0.42f, G0 + t, 0, 6);
    rig_shadow = PAL_PAINT(PAINT_GRAPE, 0); Skin f = sk_fuzz(); rig_play(&f, c17_fuzz, NULL, t, NULL); rig_shadow = 0;
    word("shff", wd_sx(-13), wd_sy(-10), t - 10, PAL_WHITE); word("shff", wd_sx(15), wd_sy(-10), t - 20, PAL_WHITE);   /* at the sleeve being rolled */
    (void)len;
}
/* C18 1880-1919: "DO" - wide: the wind-up, the arms OPEN on 1890 and the light comes from him; the fog burns off;
 * then the push that speeds up with the drum fill ends at his size and place in 1920, cut on action into the hug */
static void c18_fuzz(float t, Pose *p, void *ctx) {
    (void)ctx; float tt = t < 0 ? 0 : t;
    pose_rest(p, -7, 10);
    float in = k_ease(tt, 0, 4), oR = k_snap(tt, 5, 4, 0.12f), oL = k_snap(tt, 6, 4, 0.12f);   /* open ON 1890 (the paws drag a frame): the far arm a frame late and lower */
    float aIn = lerp(1.2f, 0.55f, in), eIn = lerp(-1.7f, -1.9f, in);                          /* from the hips: the paws come in and down */
    p->armR = lerp(aIn, 1.6f, oR); p->elbR = lerp(eIn, 0.45f, oR);
    p->armL = lerp(aIn, 1.5f, oL); p->elbL = lerp(eIn, 0.45f, oL);
    p->pawR = tt >= 11 ? PW_SPREAD : PW_MITT; p->pawL = tt >= 12 ? PW_SPREAD : PW_MITT;       /* the fingers open after the arms */
    float dip = k_ease(tt, 1, 4) * (1 - k_ease(tt, 5, 9));
    p->sq = 1 - 0.2f * dip + 0.12f * k_pulse(tt, 7, 6) + 0.05f * k_pulse(tt, 17, 8);
    p->head_dy = 1.0f * dip; p->smear = tt >= 5 && tt < 12 ? 1 : 0;
    p->lift = 1.4f * k_pulse(tt, 17, 8);                       /* up on his toes on 1900, the satchel swings */
    p->eyes = tt < 3 ? EY_DOT : tt < 9 ? EY_CLOSED : EY_HAPPY; p->look_x = 0.6f * (1 - in);
    p->scowl = 0.35f * (1 - k_ease(tt, 2, 6)); p->brow = 0.5f * k_ease(tt, 7, 10);
    t4_sing(p, t, 1);                                          /* "DO": the "oo" is a round mouth */
    p->lean = 0.12f * k_ease(tt, 32, 38); p->turn = 0.3f * k_ease(tt, 34, 39);   /* the head leads right (the rig turns it 3 frames early) */
    act_hold(p, t, 10, 4);
}
/* a burst of rays inside a circle of radius r (screen px): the light comes out of him */
static void t4_burst(float cx, float cy, uint8_t c0, uint8_t c1, float rot, int n, float r) {
    for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) {
        float dx = x + 0.5f - cx, dy = y + 0.5f - cy; if (dx * dx + dy * dy > r * r) continue;
        tk_fb[y][x] = ((int)((atan2f(dy, dx) + rot + 20 * PI) / (PI / n)) & 1) ? c0 : c1;
    }
}
static void s_arms(float t, float len) {
    float pz = t < 14 ? 0 : (t - 14) / 25.0f; pz *= pz;       /* held wide to 1893, then the push: it speeds up with the fill */
    float z = 2.0f + 0.85f * pz, cy = -26 + 4 * pz, bx = -7, by = 10 - 12.5f - 1.4f * k_pulse(t, 17, 8);
    int lit = t >= 10;
    sky_night(G0 + t); wd_cam(0, cy, z);
    if (lit) t4_burst(wd_sx(bx), wd_sy(by), PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_LEMON, 2), (G0 + t) * 0.02f, 12, 999);
    ground(lit ? PAL_RAMP(RAMP_PEACH, 4) : PAL_RAMP(RAMP_PEACH, 3), 0);
    for (int j = 1; j < 4; j++) wd_line(-600, j * 8.0f, 600, j * 8.0f, 0.4f, PAL_RAMP(RAMP_PEACH, lit ? 3 : 2));
    if (!lit) { tk_post_darken(10); if (t >= 8) t4_burst(wd_sx(bx), wd_sy(by), PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_LEMON, 2), (G0 + t) * 0.02f, 12, t < 9 ? 22 : 50); }
    float burn = k_ease(t, 10, 18);                            /* the fog burns off to the right; its eyes go out one by one */
    if (burn < 1) fog(0.42f * (1 - burn), G0 + t, 0, (int)(6.99f * (1 - burn)));
    rig_shadow = lit ? PAL_RAMP(RAMP_PEACH, 2) : PAL_PAINT(PAINT_GRAPE, 0); rig_lod = 1;   /* one detail level for the whole push */
    Skin f = sk_fuzz(); rig_play(&f, c18_fuzz, NULL, t, NULL);
    rig_lod = -1; rig_shadow = 0;
    if (t >= 26) speedlines(PAL_WHITE, t * 2, 1, 6, 4, 0, 160);
    (void)len;
}

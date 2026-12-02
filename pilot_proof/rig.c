/* rig.c - the acting rig (see rig.h). */
#include "rig.h"
#include "wd.h"
#include "tk.h"
#include <math.h>

#define INK PAL_PAINT(PAINT_JET, 1)
#define PI 3.14159265f

float rig_hand_x[2], rig_hand_y[2], rig_head_x, rig_head_y, rig_top_y, rig_mouth_x, rig_mouth_y, rig_body_x, rig_body_y;
uint8_t rig_shadow = 0;

static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float c01(float v) { return clampf(v, 0, 1); }
static float mixf(float a, float b, float u) { return a + (b - a) * u; }

/* ------------------------------------------------------------ timing helpers */
float k_ease(float t, float a, float b) { float u = c01((t - a) / (b - a)); return u * u * (3 - 2 * u); }
float k_out(float t, float a, float b) { float v = 1 - c01((t - a) / (b - a)); return 1 - v * v * v; }
float k_back(float t, float a, float b, float over) {
    float v = c01((t - a) / (b - a)) - 1;
    return 1 + (over + 1) * v * v * v + over * v * v;
}
float k_antic(float t, float a, float b, float back) {
    float u = (t - a) / (b - a);
    if (u <= 0) return 0;
    if (u >= 1) return 1;
    if (u < 0.3f) { float w = 1 - u / 0.3f; return -back * (1 - w * w); }
    float v = (u - 0.3f) / 0.7f - 1;
    return -back + (1 + back) * (1 + 2.6f * v * v * v + 1.6f * v * v);
}
float k_pulse(float t, float a, float len) { float u = (t - a) / len; return (u <= 0 || u >= 1) ? 0 : sinf(u * PI); }
float k_beat(float beat) { float ph = beat - floorf(beat); return sinf(PI * ph); }
float k_spring(float t, float a, float amp, float freq, float damp) {
    float d = t - a;
    return d < 0 ? 0 : amp * expf(-damp * d) * sinf(freq * d);
}
float k_blink(float t, float seed) {
    float per = 83 + fmodf(seed * 13.7f, 41);
    float u = fmodf(t + seed * 37.3f + 1000 * per, per);
    return u < 3 ? 1.0f : 0.0f;
}

/* ------------------------------------------------------------ body actions */
void pose_rest(Pose *p, float x, float y) {
    *p = (Pose){ .x = x, .y = y, .sq = 1, .ears = 1, .armL = 0.35f, .armR = 0.35f };
}
void act_jump(Pose *p, float t, float t0, float air, float h) {
    if (t < t0 - 7 || t > t0 + air + 16) return;
    if (t < t0) {                                   /* the squat before it */
        float w = sinf((t - (t0 - 7)) / 7 * PI * 0.5f);
        p->sq *= 1 - 0.24f * w; p->armL -= 0.25f * w; p->armR -= 0.25f * w; p->ears -= 0.2f * w;
        return;
    }
    float u = (t - t0) / air;
    if (u < 1) {                                    /* up, hang, down */
        float par = 4 * u * (1 - u), v = fabsf(1 - 2 * u);
        p->lift += h * par;
        p->sq *= 1 + 0.2f * v;
        p->footL += 1.4f * par; p->footR += 0.9f * par;
        return;
    }
    float d = t - (t0 + air);                       /* the landing: squash, then settle */
    p->sq *= 1 - 0.26f * expf(-d * 0.5f) * cosf(d * 0.85f);
}
void act_run(Pose *p, float phase, float amt) {
    float a = phase * 2 * PI, dir = p->turn >= 0 ? 1.0f : -1.0f;
    p->legL += sinf(a) * 4.2f * amt;        p->legR += sinf(a + PI) * 4.2f * amt;
    p->footL += fmaxf(0, cosf(a)) * 2.6f * amt;  p->footR += fmaxf(0, cosf(a + PI)) * 2.6f * amt;
    p->lift += fabsf(sinf(a)) * 1.5f * amt;
    p->sq *= 1 - 0.06f * amt * fabsf(cosf(a));
    p->lean += 0.2f * amt * dir;
    p->armL = mixf(p->armL, 0.9f + 0.9f * sinf(a + PI), amt);  p->armR = mixf(p->armR, 0.9f + 0.9f * sinf(a), amt);
    p->elbL = mixf(p->elbL, -1.0f, amt);    p->elbR = mixf(p->elbR, -1.0f, amt);
}
void act_walk(Pose *p, float phase, float amt) {
    float a = phase * 2 * PI;
    p->legL += sinf(a) * 2.4f * amt;        p->legR += sinf(a + PI) * 2.4f * amt;
    p->footL += fmaxf(0, cosf(a)) * 1.3f * amt;  p->footR += fmaxf(0, cosf(a + PI)) * 1.3f * amt;
    p->sq *= 1 - 0.035f * amt * fabsf(cosf(a));
    p->lean += 0.05f * amt * sinf(a);
    p->armL += 0.35f * amt * sinf(a + PI);  p->armR += 0.35f * amt * sinf(a);
}
void act_bob(Pose *p, float beat, float amt) {
    float ph = beat - floorf(beat);
    p->sq *= 1 + amt * (0.07f * sinf(PI * ph) - 0.11f * expf(-ph * 7));
    p->armL += 0.18f * amt * sinf(PI * ph); p->armR += 0.18f * amt * sinf(PI * ph);
}
void act_cheer(Pose *p, float u) {
    p->armL = mixf(p->armL, 2.75f, u); p->armR = mixf(p->armR, 2.75f, u);
    p->elbL = mixf(p->elbL, 0.3f, u);  p->elbR = mixf(p->elbR, 0.3f, u);
}
void act_hug(Pose *p, float u, int side) {
    p->armL = mixf(p->armL, side > 0 ? 1.75f : 1.15f, u); p->armR = mixf(p->armR, side > 0 ? 1.15f : 1.75f, u);
    p->elbL = mixf(p->elbL, side > 0 ? 0.5f : -1.1f, u);  p->elbR = mixf(p->elbR, side > 0 ? -1.1f : 0.5f, u);
    p->lean += 0.14f * u * side;
    p->turn = mixf(p->turn, 0.8f * side, u);
}

/* ------------------------------------------------------------ drawing */
static int g_sil;
static uint8_t g_silc;
static uint8_t C(uint8_t c) { return g_sil ? g_silc : c; }
static void bl(float x, float y, float rx, float ry, float rot, uint8_t c, int flags) {
    if (g_sil) wd_blob_ol(x, y, rx, ry, rot, g_silc, g_silc, 0);
    else wd_blob_ol(x, y, rx, ry, rot, c, INK, flags | WB_OUT);
}
static void bn(float x, float y, float rx, float ry, float rot, uint8_t c) {   /* no outline */
    wd_blob_ol(x, y, rx, ry, rot, C(c), C(c), 0);
}
static void limb(float ax, float ay, float bx, float by, float r, uint8_t c) {
    if (g_sil) { float dx = bx - ax, dy = by - ay; wd_blob_ol((ax + bx) / 2, (ay + by) / 2, sqrtf(dx * dx + dy * dy) / 2 + r * 0.6f, r, atan2f(dy, dx), g_silc, g_silc, 0); }
    else wd_plush(ax, ay, bx, by, r, INK, c);
}

void rig_draw(const Skin *k, const Pose *p, const Dyn *dd, float t) {
    static const Dyn Z;
    const Dyn *d = dd ? dd : &Z;
    float s = k->s, x = p->x, gy = p->y, fy0 = gy - p->lift;
    g_sil = (k->extras & RX_SILHOUETTE) != 0; g_silc = k->fur;
    uint8_t fur = k->fur, furd = k->furd, of = k->outfit, ac = k->accent;
    int kind = k->kind, mascot = kind == SK_MASCOT;
    float sq = clampf(p->sq + d->belly, 0.5f, 1.7f), wdt = 1.0f / sqrtf(sq);
    float cl = cosf(p->lean), sl = sinf(p->lean);
    float turn = clampf(p->turn, -1, 1), tdir = turn >= 0 ? 1.0f : -1.0f, at = fabsf(turn);
#define LX(lx, ly) (x + ((lx) * cl - (ly) * sl) * s)
#define LY(lx, ly) (fy0 + ((lx) * sl + (ly) * cl) * s)
    if (rig_shadow && !g_sil) {
        float sh = clampf(p->lift / (s * 30), 0, 0.6f);
        wd_blob_ol(x, gy + 0.3f * s, (8.5f - 5 * sh) * s, (1.7f - sh) * s, 0, rig_shadow, rig_shadow, 0);
    }
    float bodyy = -10.5f * sq + 3.4f * p->kneel, heady = bodyy - 12.0f * sq + p->head_dy;
    float hsz = kind == SK_MASCOT ? 1.18f : kind == SK_BUNNY ? 1.04f : kind == SK_IMP ? 0.92f : 1.0f;
    /* tail, behind everything */
    if (at > 0.25f || kind == SK_IMP || kind == SK_CAT) {
        float tx = -tdir * (6.2f * wdt), ty = -6.5f * sq;
        if (kind == SK_BUNNY || kind == SK_SHEEP) bl(LX(tx + d->tail * 3, ty), LY(tx, ty), 2.5f * s, 2.4f * s, 0, PAL_WHITE, 0);
        else if (kind == SK_BEAR || kind == SK_PLUSH) bl(LX(tx, ty), LY(tx, ty), 2.0f * s, 1.9f * s, 0, furd, 0);
        else if (kind == SK_CAT || kind == SK_IMP) {
            float ex = tx - tdir * 6 + d->tail * 8, ey = ty - 5;
            limb(LX(tx, ty), LY(tx, ty), LX(ex, ey), LY(ex, ey), 1.0f * s, fur);
            if (kind == SK_IMP) wd_tri(LX(ex - 1.5f, ey), LY(ex - 1.5f, ey), LX(ex + 1.5f, ey), LY(ex + 1.5f, ey), LX(ex, ey - 3), LY(ex, ey - 3), C(fur));
        }
    }
    /* arms: geometry first (the far arm is drawn behind the body) */
    float shx[2], shy[2], elx[2], ely[2], hax[2], hay[2];
    for (int i = 0; i < 2; i++) {
        float side = i ? 1.0f : -1.0f;
        float ang = i ? p->armR : p->armL, elb = i ? p->elbR : p->elbL;
        float lx = side * 6.3f * wdt - turn * 1.2f, ly = bodyy - 4.6f * sq;
        float a = PI * 0.5f - ang, a2 = a - elb;
        float ex = lx + cosf(a) * side * 3.7f, ey = ly + sinf(a) * 3.7f;
        float hx = ex + cosf(a2) * side * 3.9f, hy = ey + sinf(a2) * 3.9f;
        shx[i] = LX(lx, ly); shy[i] = LY(lx, ly); elx[i] = LX(ex, ey); ely[i] = LY(ex, ey);
        hax[i] = LX(hx, hy); hay[i] = LY(hx, hy);
        rig_hand_x[i] = hax[i]; rig_hand_y[i] = hay[i];
    }
    int far_arm = at > 0.3f ? (turn > 0 ? 1 : 0) : -1;
#define ARM(i) do { limb(shx[i], shy[i], elx[i], ely[i], 2.5f * s, of); limb(elx[i], ely[i], hax[i], hay[i], 2.3f * s, of); \
        bl(hax[i], hay[i], 2.5f * s, 2.4f * s, 0, mascot ? PAL_WHITE : fur, WB_SHADE); } while (0)
    if (far_arm >= 0) ARM(far_arm);
    /* legs and feet */
    for (int i = 0; i < 2; i++) {
        float side = i ? 1.0f : -1.0f;
        float leg = i ? p->legR : p->legL, foot = i ? p->footR : p->footL;
        float fx = side * 3.2f * wdt * (1 - 0.35f * at) + leg * tdir * (0.35f + 0.65f * at), fyy = -0.6f - foot;
        float hx = side * 2.6f * wdt, hy = bodyy + 5.5f * sq;
        bl(LX((fx + hx) / 2, (fyy + hy) / 2 - 0.5f), LY((fx + hx) / 2, (fyy + hy) / 2 - 0.5f), 3.0f * s, 3.0f * s, 0, of, WB_SHADE);
        bl(LX(fx + turn * 0.9f, fyy), LY(fx + turn * 0.9f, fyy), 3.1f * s, 1.7f * s, 0, kind == SK_BUNNY || mascot ? fur : furd, 0);
    }
    /* body */
    float bx = LX(0, bodyy), by = LY(0, bodyy);
    rig_body_x = bx; rig_body_y = by;
    if (kind == SK_SHEEP && !g_sil)
        for (int q = 0; q < 10; q++) { float a = q * 0.628f; wd_blob_ol(bx + cosf(a) * 8 * s * wdt, by + sinf(a) * 8.6f * s * sq, 3.8f * s, 3.8f * s, 0, q & 1 ? PAL_PAINT(PAINT_BONE, 2) : PAL_WHITE, PAL_PAINT(PAINT_BONE, 0), WB_OUT); }
    bl(bx, by, 7.4f * s * wdt, 7.0f * s * sq, p->lean, of, WB_SHADE);
    if (!g_sil) {
#define BP(lx, ly) LX(lx, bodyy + (ly) * sq), LY(lx, bodyy + (ly) * sq)
        if (k->extras & RX_JACKET) bn(BP(turn * 1.5f, 1), 3.0f * s, 5.0f * s * sq, p->lean, fur);
        if (k->extras & RX_APRON) { wd_quad(BP(-5.2f * wdt, -2), BP(5.2f * wdt, -2), BP(6 * wdt, 7), BP(-6 * wdt, 7), PAL_WHITE, PAL_PAINT(PAINT_ROSE, 1)); bn(BP(0, 3), 2.2f * s, 1.5f * s, 0, PAL_PAINT(PAINT_ROSE, 2)); }
        if (k->extras & RX_COLLAR) { wd_rect(LX(-2 + turn, bodyy - 7.6f * sq) , LY(0, bodyy - 7.6f * sq), 4 * s, 2 * s, PAL_WHITE, INK); for (int q = 0; q < 3; q++) bn(BP(turn, -3 + q * 3), 0.6f * s, 0.6f * s, 0, ac); }
        if (k->extras & RX_STETHO) { wd_line(BP(-3, -6.5f), BP(-1, 1), 0.5f * s, PAL_GRAY); wd_line(BP(3, -6.5f), BP(1, 1), 0.5f * s, PAL_GRAY); bl(BP(0, 2), 1.3f * s, 1.3f * s, 0, PAL_GRAY_L, 0); }
        if (k->extras & RX_SASH) wd_line(BP(-5.5f * wdt, -5.5f), BP(5.5f * wdt, 5.5f), 2 * s, ac);
        if (k->extras & RX_SATCHEL) { wd_line(BP(-6 * wdt, -6.5f), BP(5 * wdt, 4), 0.8f * s, PAL_PAINT(PAINT_CHOCOLATE, 1)); bl(BP(5.5f * wdt, 5), 2.8f * s, 2.3f * s, 0, PAL_PAINT(PAINT_CARAMEL, 1), 0); }
        if (k->extras & RX_BOW) { for (int q = -1; q <= 1; q += 2) wd_tri(BP(turn, -6.6f), BP(turn + q * 3.2f, -8.4f), BP(turn + q * 3.2f, -4.8f), ac); bn(BP(turn, -6.6f), 0.9f * s, 0.9f * s, 0, wd_dk(ac)); }
        if (k->extras & RX_SCARF) { wd_line(BP(-5, -6.4f), BP(5, -6.4f), 2.2f * s, ac); limb(BP(3.5f, -6), BP(4.5f + d->tail * 4, -1), 1.2f * s, ac); }
        if (k->extras & RX_PATCH) { wd_rect(LX(1.5f, bodyy + 0.5f), LY(1.5f, bodyy + 0.5f), 3.4f * s, 3.2f * s, ac, wd_dk(ac)); }
        if (mascot) { bn(BP(0, 0.5f), 3.6f * s, 3.6f * s, 0, PAL_WHITE); wd_text(LX(-2.5f, bodyy - 2.6f), LY(-2.5f, bodyy - 2.6f), "M", 0.95f * s, ac, 0); }
    }
    /* head */
    float hdx = p->head_dx + d->head * 5 + turn * 0.8f;
    float hx = LX(hdx, heady), hy = LY(hdx, heady);
    float ha = p->lean * 0.45f + p->head_tilt + d->head * 0.4f, ch = cosf(ha), sh_ = sinf(ha);
    float hs = s * hsz;
    rig_head_x = hx; rig_head_y = hy; rig_top_y = hy - 9 * hs;
#define HX(fx, fyy) (hx + ((fx) * ch - (fyy) * sh_) * hs)
#define HY(fx, fyy) (hy + ((fx) * sh_ + (fyy) * ch) * hs)
    float ed = d->ear, el = d->lift;
    if (kind == SK_BUNNY || (kind == SK_MASCOT)) {
        for (int q = -1; q <= 1; q += 2) {
            float droop = (1 - clampf(p->ears, -0.3f, 1.2f)) * 1.15f;
            float a0 = -PI / 2 + q * (0.17f + droop * 0.55f + clampf(el, -0.5f, 0.9f) * 0.35f) + ha + ed * 0.55f + 0.04f * sinf(t * 0.11f + q);
            float a1 = a0 + q * droop * 0.9f + ed * 0.75f + q * clampf(el, -0.5f, 0.9f) * 0.3f;
            float bx0 = HX(q * 3.3f, -5.8f), by0 = HY(q * 3.3f, -5.8f);
            float L = mascot ? 5.0f : 6.6f;
            float mx = bx0 + cosf(a0) * L * hs, my = by0 + sinf(a0) * L * hs;
            float ex = mx + cosf(a1) * L * hs, ey = my + sinf(a1) * L * hs;
            limb(bx0, by0, mx, my, 2.7f * hs, fur); limb(mx, my, ex, ey, 2.5f * hs, fur);
            if (!g_sil && !mascot) { wd_line(bx0 + (mx - bx0) * 0.3f, by0 + (my - by0) * 0.3f, mx, my, 1.3f * hs, PAL_PAINT(PAINT_ROSE, 2)); wd_line(mx, my, mx + (ex - mx) * 0.7f, my + (ey - my) * 0.7f, 1.2f * hs, PAL_PAINT(PAINT_ROSE, 2)); }
        }
    } else if (kind == SK_BEAR || kind == SK_PLUSH) {
        for (int q = -1; q <= 1; q += 2) {
            float ex = q * 7.4f + ed * 2.5f, ey = -7.4f - fabsf(el) * 1.0f;
            if (kind == SK_PLUSH && q > 0) { limb(HX(5.5f, -6.5f), HY(5.5f, -6.5f), HX(9.5f + ed * 6, -1.5f + el * 3), HY(9.5f + ed * 6, -1.5f + el * 3), 2.2f * hs, furd); continue; }
            bl(HX(ex, ey), HY(ex, ey), 3.4f * hs, 3.4f * hs, 0, fur, 0);
            if (!g_sil) bn(HX(ex, ey), HY(ex, ey), 1.5f * hs, 1.5f * hs, 0, furd);
        }
    } else if (kind == SK_CAT) {
        for (int q = -1; q <= 1; q += 2) {
            float ex = q * 6.2f + ed * 2;
            wd_tri(HX(ex - 3.2f, -5.5f), HY(ex - 3.2f, -5.5f), HX(ex + 3.2f, -5.5f), HY(ex + 3.2f, -5.5f), HX(ex + q * 1.4f, -12.5f), HY(ex + q * 1.4f, -12.5f), C(INK));
            wd_tri(HX(ex - 2.2f, -5.5f), HY(ex - 2.2f, -5.5f), HX(ex + 2.2f, -5.5f), HY(ex + 2.2f, -5.5f), HX(ex + q * 1.2f, -11.0f), HY(ex + q * 1.2f, -11.0f), C(fur));
        }
    } else if (kind == SK_IMP) {
        for (int q = -1; q <= 1; q += 2)
            wd_tri(HX(q * 3.0f, -7.0f), HY(q * 3.0f, -7.0f), HX(q * 6.8f, -6.0f), HY(q * 6.8f, -6.0f), HX(q * 7.4f, -13.0f), HY(q * 7.4f, -13.0f), C(fur));
    } else if (kind == SK_SHEEP) {
        for (int q = -1; q <= 1; q += 2) {
            bl(HX(q * 8.4f, 1 + fabsf(ed) * 2), HY(q * 8.4f, 1 + fabsf(ed) * 2), 3.4f * hs, 1.8f * hs, q * 0.5f + ed, PAL_SKIN(SKIN_PEACH, 2), 0);
            if (k->extras & RX_HORNS) { bl(HX(q * 6, -5), HY(q * 6, -5), 2.2f * hs, 2.2f * hs, 0, PAL_PAINT(PAINT_CARAMEL, 2), 0); bn(HX(q * 6, -5), HY(q * 6, -5), 0.9f * hs, 0.9f * hs, 0, PAL_PAINT(PAINT_CARAMEL, 1)); }
        }
    } else if (kind == SK_FROG) {
        for (int q = -1; q <= 1; q += 2) bl(HX(q * 4.6f, -7.2f), HY(q * 4.6f, -7.2f), 3.6f * hs, 3.4f * hs, 0, fur, 0);
    }
    uint8_t facec = kind == SK_SHEEP ? PAL_SKIN(SKIN_PEACH, 2) : fur;
    bl(hx, hy, (kind == SK_SHEEP ? 7.8f : 10.0f) * hs * (0.5f + 0.5f * wdt), (kind == SK_SHEEP ? 7.2f : 9.0f) * hs * (0.6f + 0.4f * sq), ha, facec, WB_SHADE);
    if (g_sil) {   /* a silhouette keeps only its eyes */
        if (k->accent) for (int q = -1; q <= 1; q += 2) wd_blob_ol(HX(q * 3.6f + turn * 1.8f, -0.5f), HY(q * 3.6f + turn * 1.8f, -0.5f), 1.2f * hs, p->blink > 0.5f ? 0.3f * hs : 1.3f * hs, 0, k->accent, k->accent, 0);
        if (far_arm != 0) ARM(0);
        if (far_arm != 1) ARM(1);
        g_sil = 0; return;
    }
    if (kind == SK_SHEEP) for (int q = 0; q < 7; q++) wd_blob_ol(HX(-6 + q * 2, -6 - (q % 2) * 1.2f), HY(-6 + q * 2, -6 - (q % 2) * 1.2f), 2.4f * hs, 2.2f * hs, 0, q & 1 ? PAL_PAINT(PAINT_BONE, 2) : PAL_WHITE, PAL_PAINT(PAINT_BONE, 0), WB_OUT);
    if (k->extras & RX_BUN) { bl(HX(0, -8.2f), HY(0, -8.2f), 3.2f * hs, 2.6f * hs, 0, ac, 0); bl(HX(0, -4.2f), HY(0, -4.2f), 7.8f * hs, 3.0f * hs, ha, ac, 0); }
    if (k->extras & RX_CAP) { bl(HX(0, -7.0f), HY(0, -7.0f), 7.0f * hs, 3.4f * hs, ha, ac, WB_SHADE); wd_line(HX(2, -5.2f), HY(2, -5.2f), HX(10.5f * tdir, -4.6f), HY(10.5f * tdir, -4.6f), 1.5f * hs, wd_dk(ac)); }
    if (kind == SK_PLUSH) for (int q = 0; q < 5; q++) wd_line(HX(0.2f, -8.5f + q * 3.4f), HY(0.2f, -8.5f + q * 3.4f), HX(0.2f, -7.0f + q * 3.4f), HY(0.2f, -7.0f + q * 3.4f), 0.4f * hs, furd);
    if ((k->extras & RX_PATCH) && kind == SK_PLUSH) wd_rect(HX(-8.5f, -6.5f), HY(-8.5f, -6.5f), 4.4f * hs, 4.0f * hs, ac, wd_dk(ac));
    /* face */
    float fxo = turn * 1.9f;
    float eyy = kind == SK_FROG ? -7.4f : -0.6f, esp = kind == SK_FROG ? 4.6f : kind == SK_SHEEP ? 3.0f : 3.8f;
    float ebig = kind == SK_BUNNY ? 1.35f : kind == SK_FROG ? 1.15f : kind == SK_SHEEP ? 0.75f : 1.0f;
    int eyes = mascot ? EY_DOT : p->eyes;
    if (kind != SK_GHOUL && kind != SK_FROG && kind != SK_SHEEP && !mascot)
        bn(HX(fxo, 2.5f), HY(fxo, 2.5f), 3.1f * hs, 2.3f * hs, ha, (kind == SK_BUNNY || fur == PAL_WHITE) ? PAL_WHITE : PAL_PAINT(PAINT_BONE, 2));
    if (k->extras & RX_GLASSES) for (int q = -1; q <= 1; q += 2) wd_blob_ol(HX(q * esp + fxo * 0.8f, eyy), HY(q * esp + fxo * 0.8f, eyy), 2.4f * hs, 2.2f * hs, 0, PAL_PAINT(PAINT_SKY, 2), PAL_PAINT(PAINT_CARAMEL, 0), WB_OUT);
    for (int q = -1; q <= 1; q += 2) {
        float near = (q * tdir > 0) ? 1.0f : 1.0f - 0.22f * at;
        float ex = q * esp + fxo * (kind == SK_FROG ? 0.3f : 0.8f) + (mascot ? 0 : p->look_x * 0.5f), ey = eyy + (mascot ? 0 : p->look_y * 0.4f);
        float X = HX(ex, ey), Y = HY(ex, ey), r = hs * ebig;
        if (!mascot && (p->blink > 0.5f || eyes == EY_SQUINT)) {
            if (eyes == EY_SQUINT) { wd_line(HX(ex - q * 1.4f, ey - 1), HY(ex - q * 1.4f, ey - 1), HX(ex + q * 0.9f, ey), HY(ex + q * 0.9f, ey), 0.6f * hs, INK); wd_line(HX(ex + q * 0.9f, ey), HY(ex + q * 0.9f, ey), HX(ex - q * 1.4f, ey + 1), HY(ex - q * 1.4f, ey + 1), 0.6f * hs, INK); }
            else wd_line(HX(ex - 1.5f * ebig, ey), HY(ex - 1.5f * ebig, ey), HX(ex + 1.5f * ebig, ey), HY(ex + 1.5f * ebig, ey), 0.6f * hs, INK);
            continue;
        }
        switch (eyes) {
        case EY_HAPPY: wd_line(HX(ex - 1.5f * ebig, ey + 0.7f), HY(ex - 1.5f * ebig, ey + 0.7f), HX(ex, ey - 0.9f), HY(ex, ey - 0.9f), 0.65f * hs, INK);
                       wd_line(HX(ex, ey - 0.9f), HY(ex, ey - 0.9f), HX(ex + 1.5f * ebig, ey + 0.7f), HY(ex + 1.5f * ebig, ey + 0.7f), 0.65f * hs, INK); break;
        case EY_CLOSED: wd_line(HX(ex - 1.5f * ebig, ey - 0.4f), HY(ex - 1.5f * ebig, ey - 0.4f), HX(ex, ey + 0.7f), HY(ex, ey + 0.7f), 0.6f * hs, INK);
                        wd_line(HX(ex, ey + 0.7f), HY(ex, ey + 0.7f), HX(ex + 1.5f * ebig, ey - 0.4f), HY(ex + 1.5f * ebig, ey - 0.4f), 0.6f * hs, INK); break;
        case EY_WIDE: wd_blob_ol(X, Y, 2.3f * r * near, 2.7f * r, 0, PAL_WHITE, INK, WB_OUT); bn(HX(ex + p->look_x * 0.6f, ey + p->look_y * 0.6f), HY(ex + p->look_x * 0.6f, ey + p->look_y * 0.6f), 0.9f * r, 1.0f * r, 0, INK); break;
        case EY_HEART: bn(HX(ex - 0.8f, ey - 0.5f), HY(ex - 0.8f, ey - 0.5f), 1.1f * r, 1.1f * r, 0, PAL_UI_RED); bn(HX(ex + 0.8f, ey - 0.5f), HY(ex + 0.8f, ey - 0.5f), 1.1f * r, 1.1f * r, 0, PAL_UI_RED);
                       wd_tri(HX(ex - 1.8f, ey), HY(ex - 1.8f, ey), HX(ex + 1.8f, ey), HY(ex + 1.8f, ey), HX(ex, ey + 2.2f), HY(ex, ey + 2.2f), PAL_UI_RED); break;
        case EY_DIZZY: wd_blob_ol(X, Y, 1.9f * r, 1.9f * r, 0, PAL_WHITE, INK, WB_OUT); bn(HX(ex + 0.8f * cosf(t * 0.6f), ey + 0.8f * sinf(t * 0.6f)), HY(ex + 0.8f * cosf(t * 0.6f), ey + 0.8f * sinf(t * 0.6f)), 0.6f * r, 0.6f * r, 0, INK); break;
        default:
            bn(X, Y, 1.5f * r * near * (mascot ? 1.2f : 1), 1.85f * r * (mascot ? 1.5f : 1), 0, INK);
            if (!mascot) bn(HX(ex - 0.45f, ey - 0.65f), HY(ex - 0.45f, ey - 0.65f), 0.55f * r, 0.55f * r, 0, PAL_WHITE);
            if (eyes == EY_STAR) bn(HX(ex + 0.6f, ey + 0.6f), HY(ex + 0.6f, ey + 0.6f), 0.4f * r, 0.4f * r, 0, PAL_WHITE);
            if (eyes == EY_ANGRY) wd_line(HX(ex - q * 2.2f, ey - 3.2f), HY(ex - q * 2.2f, ey - 3.2f), HX(ex + q * 1.2f, ey - 1.9f), HY(ex + q * 1.2f, ey - 1.9f), 0.7f * hs, INK);
        }
        if (p->brow > 0.05f && !mascot) wd_line(HX(ex - 1.6f, ey - 3.3f - p->brow), HY(ex - 1.6f, ey - 3.3f - p->brow), HX(ex + 1.6f, ey - 3.5f - p->brow * 1.2f), HY(ex + 1.6f, ey - 3.5f - p->brow * 1.2f), 0.5f * hs, INK);
        if (p->brow < -0.05f && !mascot) wd_line(HX(ex - q * 2.0f, ey - 3.4f), HY(ex - q * 2.0f, ey - 3.4f), HX(ex + q * 1.2f, ey - 2.2f + p->brow * 0.6f), HY(ex + q * 1.2f, ey - 2.2f + p->brow * 0.6f), 0.6f * hs, INK);
    }
    if (k->extras & RX_EYE3) { wd_blob_ol(HX(fxo * 0.6f, -4.6f), HY(fxo * 0.6f, -4.6f), 1.5f * hs, p->blink > 0.5f ? 1.7f * hs : (fmodf(t, 70) < 3 ? 0.3f * hs : 1.7f * hs), 0, INK, INK, 0); }
    if (kind != SK_GHOUL && kind != SK_FROG && !mascot) bn(HX(fxo, 1.4f), HY(fxo, 1.4f), 1.1f * hs, 0.8f * hs, 0, kind == SK_BUNNY || kind == SK_SHEEP ? PAL_PAINT(PAINT_ROSE, 1) : INK);
    float my = kind == SK_FROG ? 2.4f : kind == SK_GHOUL ? 3.0f : 3.7f, mo = c01(p->mouth);
    float MX = HX(fxo, my), MY = HY(fxo, my);
    rig_mouth_x = MX; rig_mouth_y = MY;
    int ms = mascot ? MO_GRIN : p->mshape;
    uint8_t mc = PAL_PAINT(PAINT_CHERRY, 0);
    float mw = kind == SK_FROG ? 1.9f : 1.0f;
    switch (ms) {
    case MO_OPEN: bn(MX, MY + mo * 0.6f * hs, (1.4f + 0.4f * mo) * hs * mw, (0.35f + mo * 1.7f) * hs, 0, mc); if (mo > 0.5f) bn(MX, MY + (0.6f + mo * 1.1f) * hs, 0.9f * hs * mw, 0.6f * hs, 0, PAL_PAINT(PAINT_ROSE, 1)); break;
    case MO_O: bn(MX, MY + 0.3f * hs, (0.8f + 0.3f * mo) * hs, (1.0f + 0.6f * mo) * hs, 0, mc); break;
    case MO_GRIN: wd_blob_ol(MX, MY + 0.2f * hs, (2.7f + 0.3f * mo) * hs * (mascot ? 1.6f : mw), (0.9f + 0.7f * mo) * hs, 0, PAL_WHITE, INK, WB_OUT);
                  wd_line(HX(fxo - 2.2f * mw, my + 0.2f), HY(fxo - 2.2f * mw, my + 0.2f), HX(fxo + 2.2f * mw, my + 0.2f), HY(fxo + 2.2f * mw, my + 0.2f), 0.3f * hs, PAL_GRAY); break;
    case MO_FLAT: wd_line(HX(fxo - 1.3f * mw, my), HY(fxo - 1.3f * mw, my), HX(fxo + 1.3f * mw, my), HY(fxo + 1.3f * mw, my), 0.45f * hs, INK); break;
    case MO_FROWN: wd_line(HX(fxo - 1.4f, my + 0.7f), HY(fxo - 1.4f, my + 0.7f), HX(fxo, my), HY(fxo, my), 0.45f * hs, INK); wd_line(HX(fxo, my), HY(fxo, my), HX(fxo + 1.4f, my + 0.7f), HY(fxo + 1.4f, my + 0.7f), 0.45f * hs, INK); break;
    case MO_CAT: for (int q = -1; q <= 1; q += 2) { wd_line(HX(fxo, my - 0.3f), HY(fxo, my - 0.3f), HX(fxo + q * 0.9f, my + 0.5f), HY(fxo + q * 0.9f, my + 0.5f), 0.4f * hs, INK); wd_line(HX(fxo + q * 0.9f, my + 0.5f), HY(fxo + q * 0.9f, my + 0.5f), HX(fxo + q * 1.8f, my - 0.2f), HY(fxo + q * 1.8f, my - 0.2f), 0.4f * hs, INK); } break;
    case MO_WOBBLE: for (int q = 0; q < 4; q++) wd_line(HX(fxo - 2 + q, my + (q & 1 ? 0.5f : -0.3f)), HY(fxo - 2 + q, my + (q & 1 ? 0.5f : -0.3f)), HX(fxo - 1 + q, my + (q & 1 ? -0.3f : 0.5f)), HY(fxo - 1 + q, my + (q & 1 ? -0.3f : 0.5f)), 0.4f * hs, INK); break;
    default:
        if (mo > 0.12f) bn(MX, MY, 1.3f * hs * mw, (0.25f + mo * 1.2f) * hs, 0, mc);
        else { wd_line(HX(fxo - 1.2f * mw, my - 0.2f), HY(fxo - 1.2f * mw, my - 0.2f), HX(fxo, my + 0.5f), HY(fxo, my + 0.5f), 0.4f * hs, INK); wd_line(HX(fxo, my + 0.5f), HY(fxo, my + 0.5f), HX(fxo + 1.2f * mw, my - 0.2f), HY(fxo + 1.2f * mw, my - 0.2f), 0.4f * hs, INK); }
    }
    if (kind != SK_FROG) for (int q = -1; q <= 1; q += 2) bn(HX(q * 5.2f + fxo * 0.5f, 2.1f), HY(q * 5.2f + fxo * 0.5f, 2.1f), (1.3f + 0.5f * p->blush) * hs, (0.8f + 0.3f * p->blush) * hs, 0, PAL_PAINT(PAINT_ROSE, p->blush > 0.5f ? 1 : 2));
    if (p->sweat > 0.05f) { float dy = fmodf(t * 0.25f, 5.0f); bl(HX(8.2f, -5 + dy), HY(8.2f, -5 + dy), 1.0f * hs, 1.5f * hs, 0, PAL_PAINT(PAINT_SKY, 2), 0); }
    /* near arms last, so a raised paw is in front of the head */
    if (far_arm != 0) ARM(0);
    if (far_arm != 1) ARM(1);
    if (k->extras & RX_FLOPS) {   /* Mr. Flops, held in the left paw: a toy bunny with one floppy ear */
        float fx = hax[0], fyy = hay[0] - 1.5f * s;
        bl(fx, fyy, 3.0f * s, 3.4f * s, 0, PAL_PAINT(PAINT_ROSE, 2), 0); bl(fx, fyy - 4 * s, 2.6f * s, 2.4f * s, 0, PAL_PAINT(PAINT_ROSE, 2), 0);
        limb(fx - 1 * s, fyy - 6 * s, fx - 1.5f * s + d->ear * 6 * s, fyy - 10.5f * s, 0.9f * s, PAL_PAINT(PAINT_ROSE, 2));
        limb(fx + 1 * s, fyy - 6 * s, fx + 4 * s + d->ear * 4 * s, fyy - 5 * s + d->lift * 3 * s, 0.9f * s, PAL_PAINT(PAINT_ROSE, 2));
        bn(fx - 0.8f * s, fyy - 4 * s, 0.4f * s, 0.4f * s, 0, INK); bn(fx + 0.8f * s, fyy - 4 * s, 0.4f * s, 0.4f * s, 0, INK);
    }
#undef LX
#undef LY
#undef HX
#undef HY
#undef BP
#undef ARM
}

void rig_play(const Skin *k, PoseFn fn, void *ctx, float t, Pose *out) {
    enum { N = 26 };
    Dyn d = { 0 };
    Pose p, q;
    float pvx = 0, pvy = 0, pl;
    fn(t - N, &q, ctx); pl = q.lean;
    for (int i = N - 1; i >= 0; i--) {
        fn(t - i, &p, ctx);
        float vx = (p.x - q.x) / k->s, vy = ((p.y - p.lift) - (q.y - q.lift)) / k->s;   /* design units a frame */
        float tx = clampf(-vx * 0.16f - (p.lean - pl) * 2.2f, -1.1f, 1.1f);
        d.earv += (tx - d.ear) * 0.20f; d.earv *= 0.80f; d.ear += d.earv;
        float ty = clampf(vy * 0.16f, -0.8f, 1.0f);            /* falling: ears float up; rising: pressed down */
        d.liftv += (ty - d.lift) * 0.24f; d.liftv *= 0.76f; d.lift += d.liftv;
        float ay = clampf(vy - pvy, -4, 4), ax = clampf(vx - pvx, -4, 4);
        d.bellyv += (ay * 0.022f - d.belly) * 0.30f; d.bellyv *= 0.72f; d.belly += d.bellyv;
        d.headv += (-ax * 0.05f - d.head) * 0.28f; d.headv *= 0.74f; d.head += d.headv;
        d.tailv += (tx * 1.2f - d.tail) * 0.14f; d.tailv *= 0.86f; d.tail += d.tailv;
        pvx = vx; pvy = vy; pl = p.lean; q = p;
    }
    d.belly = clampf(d.belly, -0.2f, 0.2f); d.head = clampf(d.head, -0.5f, 0.5f);
    rig_draw(k, &p, &d, t);
    if (out) *out = p;
}

/* ------------------------------------------------------------ the cast */
Skin sk_sunny(void) { return (Skin){ SK_BUNNY, 0.9f, PAL_PAINT(PAINT_BONE, 2), PAL_PAINT(PAINT_BONE, 1), PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_ROSE, 2), RX_JACKET }; }
Skin sk_pip(void) { return (Skin){ SK_BUNNY, 0.55f, PAL_WHITE, PAL_PAINT(PAINT_BONE, 1), PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_LEMON, 1), RX_SASH | RX_FLOPS }; }
Skin sk_fuzz(void) { return (Skin){ SK_BEAR, 1.0f, PAL_PAINT(PAINT_CARAMEL, 1), PAL_PAINT(PAINT_CARAMEL, 0), PAL_PAINT(PAINT_CHARCOAL, 1), PAL_PAINT(PAINT_CHARCOAL, 2), RX_COLLAR | RX_SATCHEL }; }
Skin sk_bloom(void) { return (Skin){ SK_GHOUL, 0.95f, PAL_PAINT(PAINT_MINT, 2), PAL_PAINT(PAINT_MINT, 1), PAL_PAINT(PAINT_BUBBLEGUM, 2), PAL_PAINT(PAINT_GRAPE, 1), RX_STETHO | RX_BUN }; }
Skin sk_nana(void) { return (Skin){ SK_SHEEP, 1.0f, PAL_PAINT(PAINT_BONE, 2), PAL_PAINT(PAINT_CHARCOAL, 1), PAL_PAINT(PAINT_LAVENDER, 1), PAL_PAINT(PAINT_ROSE, 1), RX_APRON | RX_GLASSES | RX_HORNS }; }
Skin sk_steamy(void) { return (Skin){ SK_FROG, 0.9f, PAL_PAINT(PAINT_LIME, 2), PAL_PAINT(PAINT_LIME, 1), PAL_PAINT(PAINT_CYAN, 1), PAL_PAINT(PAINT_LEMON, 2), RX_SCARF }; }
Skin sk_hattie(void) { return (Skin){ SK_PLUSH, 0.9f, PAL_PAINT(PAINT_ROSE, 2), PAL_PAINT(PAINT_ROSE, 1), PAL_PAINT(PAINT_GRAPE, 2), PAL_PAINT(PAINT_LEMON, 2), RX_BOW | RX_PATCH }; }
Skin sk_kevin(void) { return (Skin){ SK_CAT, 0.95f, PAL_PAINT(PAINT_HONEY, 2), PAL_PAINT(PAINT_HONEY, 1), PAL_PAINT(PAINT_TEAL, 1), PAL_PAINT(PAINT_CHERRY, 1), RX_EYE3 | RX_SCARF }; }
Skin sk_mascotty(void) { return (Skin){ SK_MASCOT, 1.0f, PAL_WHITE, PAL_GRAY_L, PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_BUBBLEGUM, 1), 0 }; }
Skin sk_citizen(uint32_t i) {
    static const int kinds[6] = { SK_BEAR, SK_BUNNY, SK_CAT, SK_BEAR, SK_FROG, SK_BUNNY };
    static const uint8_t furs[8] = { PAINT_HONEY, PAINT_ROSE, PAINT_BONE, PAINT_MINT, PAINT_PEACH, PAINT_LAVENDER, PAINT_CARAMEL, PAINT_SKY };
    static const uint8_t outs[8] = { PAINT_TANGERINE, PAINT_GRAPE, PAINT_MINT, PAINT_BUBBLEGUM, PAINT_TEAL, PAINT_LEMON, PAINT_SKY, PAINT_ROSE };
    static const int ex[6] = { 0, RX_BOW, RX_SCARF, RX_CAP, 0, RX_JACKET };
    uint32_t h = tk_hash(i * 2654435761u + 77);
    int f = furs[h % 8], o = outs[(h >> 4) % 8];
    return (Skin){ kinds[(h >> 8) % 6], 0.78f + ((h >> 12) % 5) * 0.05f, PAL_PAINT(f, 2), PAL_PAINT(f, 1), PAL_PAINT(o, 1 + ((h >> 16) & 1)), PAL_PAINT(outs[(h >> 20) % 8], 2), ex[(h >> 24) % 6] };
}
Skin sk_shade(uint32_t i) {   /* the other side: silhouettes with small horns and lit eyes */
    uint32_t h = tk_hash(i * 40503u + 9);
    return (Skin){ (h & 3) ? SK_IMP : SK_BEAR, 0.8f + ((h >> 4) % 5) * 0.06f, PAL_PAINT(PAINT_JET, 1), PAL_PAINT(PAINT_JET, 1), PAL_PAINT(PAINT_JET, 1), (h >> 9) & 1 ? PAL_PAINT(PAINT_HELLFIRE, 2) : PAL_UI_RED, RX_SILHOUETTE };
}

/* the pet: a round hatchling still wearing the top of its shell.
 * mood 0 calm, 1 happy, 2 beep, 3 glare, 4 chomp (the mouth opens far too wide), 5 asleep */
void rig_pet(float x, float y, float s, float t, float look_x, float sq, int mood, float horn) {
    float w = 1.0f / sqrtf(sq), cy = y - 4.2f * s * sq;
    if (rig_shadow) wd_blob_ol(x, y + 0.2f * s, 4.6f * s, 1.0f * s, 0, rig_shadow, rig_shadow, 0);
    for (int q = -1; q <= 1; q += 2) wd_blob_ol(x + q * 2.2f * s, y - 0.4f * s, 1.5f * s, 0.9f * s, 0, PAL_PAINT(PAINT_MINT, 1), INK, WB_OUT);
    wd_blob_ol(x, cy, 4.6f * s * w, 4.2f * s * sq, 0, PAL_PAINT(PAINT_MINT, 2), INK, WB_OUT | WB_SHADE);
    float ty = cy - 2.2f * s * sq;
    if (horn > 0.05f) for (int q = -1; q <= 1; q += 2) wd_tri(x + q * 1.4f * s, ty - 2.2f * s, x + q * 3.2f * s, ty - 2.0f * s, x + q * 2.9f * s, ty - (2.2f + 2.6f * horn) * s, PAL_PAINT(PAINT_CHERRY, 1));
    wd_quad(x - 4 * s * w, ty, x + 4 * s * w, ty, x + 2.5f * s * w, ty - 3.4f * s * sq, x - 2.5f * s * w, ty - 3.4f * s * sq, PAL_PAINT(PAINT_BONE, 2), INK);
    for (int q = 0; q < 3; q++) wd_tri(x + (q - 1.5f) * 2.6f * s * w, ty, x + (q - 0.5f) * 2.6f * s * w, ty, x + (q - 1) * 2.6f * s * w, ty + 1.3f * s, PAL_PAINT(PAINT_BONE, 2));
    float ey = cy - 0.2f * s;
    for (int q = -1; q <= 1; q += 2) {
        float ex = x + q * 1.7f * s * w + look_x * 0.7f * s;
        if (mood == 1) { wd_line(ex - 0.9f * s, ey + 0.4f * s, ex, ey - 0.5f * s, 0.45f * s, INK); wd_line(ex, ey - 0.5f * s, ex + 0.9f * s, ey + 0.4f * s, 0.45f * s, INK); }
        else if (mood == 5) wd_line(ex - 0.9f * s, ey, ex + 0.9f * s, ey, 0.45f * s, INK);
        else { wd_blob_ol(ex, ey, 0.8f * s, (fmodf(t + 31, 110) < 3 ? 0.2f : 1.0f) * s, 0, INK, INK, 0); wd_blob_ol(ex - 0.25f * s, ey - 0.35f * s, 0.3f * s, 0.3f * s, 0, PAL_WHITE, PAL_WHITE, 0);
               if (mood == 3) wd_line(ex - q * 1.3f * s, ey - 1.8f * s, ex + q * 0.8f * s, ey - 1.0f * s, 0.5f * s, INK); }
    }
    if (mood == 2) wd_blob_ol(x + look_x * 0.5f * s, cy + 1.7f * s, 0.8f * s, 0.7f * s, 0, PAL_PAINT(PAINT_CHERRY, 0), PAL_PAINT(PAINT_CHERRY, 0), 0);
    else if (mood == 4) { wd_blob_ol(x, cy + 1.2f * s, 3.6f * s * w, 2.6f * s, 0, PAL_PAINT(PAINT_CHERRY, 0), INK, WB_OUT); for (int q = -2; q <= 2; q++) wd_tri(x + (q - 0.4f) * 1.3f * s, cy - 0.9f * s, x + (q + 0.4f) * 1.3f * s, cy - 0.9f * s, x + q * 1.3f * s, cy + 0.3f * s, PAL_WHITE); }
    else if (mood == 1) wd_blob_ol(x + look_x * 0.5f * s, cy + 1.6f * s, 0.9f * s, 0.5f * s, 0, PAL_PAINT(PAINT_CHERRY, 0), PAL_PAINT(PAINT_CHERRY, 0), 0);
    for (int q = -1; q <= 1; q += 2) wd_blob_ol(x + q * 3.0f * s * w, cy + 1.2f * s, 0.8f * s, 0.5f * s, 0, PAL_PAINT(PAINT_ROSE, 2), PAL_PAINT(PAINT_ROSE, 2), 0);
}

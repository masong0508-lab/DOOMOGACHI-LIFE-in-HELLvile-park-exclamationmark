/* rig.c - the acting rig (see rig.h). */
#include "rig.h"
#include "wd.h"
#include "tk.h"
#include <math.h>
#include <string.h>

#define INK PAL_PAINT(PAINT_JET, 1)
#define PI 3.14159265f

float rig_hand_x[2], rig_hand_y[2], rig_head_x, rig_head_y, rig_top_y, rig_mouth_x, rig_mouth_y, rig_body_x, rig_body_y;
float rig_foot_x[2], rig_foot_y[2];
float rig_lens_x[2], rig_lens_y[2], rig_lens_r;
uint8_t rig_shadow = 0;
int rig_hug_layer = RIG_ALL;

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
/* ---- [mechanics] drawn timing: snaps, pops, moving holds (see rig.h) ---- */
float k_hold(float t, float n) { return n < 1.5f ? t : floorf((t + 0.01f) / n) * n; }
/* what is left of an overshoot on the frames after it: two of the four are seen when the shot is on twos */
static float settle(float d, float over) {
    static const float S[6] = { 1.0f, 0.4f, -0.25f, -0.1f, 0.0f, 0.0f };
    if (d >= 4) return 1;
    int i = (int)d; float f = d - i;
    return 1 + over * (S[i] + (S[i + 1] - S[i]) * f);
}
float k_snap(float t, float a, float n, float over) {
    float u = t - a;
    if (u <= 0) return 0;
    if (n < 1) n = 1;
    if (u < n) return powf(u / n, 1.6f) * (1 + over);      /* leaves slowly, hits the overshoot at full speed */
    return settle(u - n, over);
}
float k_pop(float t, float a, float hold, float over) {
    float u = t - a;
    if (u <= 0) return 0;
    if (u <= hold) { float w = u / hold; return -0.1f * w * w * (3 - 2 * w); }
    if (u < hold + 1) return -0.1f + (1.1f + over) * (u - hold);
    return settle(u - hold - 1, over);
}
float k_drift(float t, float a, float len) { float d = t - a; return d <= 0 ? 0 : 1 - expf(-1.1f * d / len); }
float k_blinks(float t, float seed) {
    /* time is cut into 22-frame slots. Five slots in sixteen hold a blink, at its own moment in the
     * slot, so the gaps are uneven; one blink in four is a double */
    float f = floorf(t + 0.01f);
    int slot = (int)floorf(f / 22.0f);
    uint32_t sd = (uint32_t)(int)(seed * 977.0f + 13.0f) * 40503u;
    for (int k = slot - 1; k <= slot; k++) {
        uint32_t h = tk_hash((uint32_t)k * 2654435761u ^ sd);
        if ((h & 15) >= 5) continue;
        float d = f - (k * 22.0f + (float)((h >> 4) % 19));
        if (d >= 0 && d < 3) return 1;
        if (((h >> 10) & 3) == 0 && d >= 6 && d < 9) return 1;
    }
    return 0;
}

/* ------------------------------------------------------------ body actions */
void pose_rest(Pose *p, float x, float y) {
    *p = (Pose){ .x = x, .y = y, .sq = 1, .ears = 1, .armL = 0.35f, .armR = 0.35f };
}
void act_focus(Pose *p, float yaw, float gx, float gy, float weight) {
    p->head_yaw=clampf(yaw,-1,1); p->face_weight=c01(weight);
    p->look_x=clampf(gx,-1,1); p->look_y=clampf(gy,-1,1);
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
/* [fix] the old walkers drive the legs from a phase, so their feet skate; held on twos the skate comes in jumps
 * twice as big. While they walk they ask for ones (unless the pose already chose a step). act_stride and
 * act_walk_to plant the feet and do not need this */
void act_run(Pose *p, float phase, float amt) {
    if (amt > 0.01f && p->step == 0) p->step = 1;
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
    if (amt > 0.01f && p->step == 0) p->step = 1;                 /* [fix] see act_run */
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
void rig_contact(Pose *p, int hand, float x, float y, float weight, int bend) {
    int i = hand != 0;
    p->contact_x[i] = x; p->contact_y[i] = y;
    p->contact_w[i] = c01(weight); p->contact_bend[i] = bend < 0 ? -1 : 1;
}
/* Two-bone inverse kinematics in the unscaled body frame. Both links keep
 * their lengths; impossible goals stop at reach rather than stretch. */
static void contact_arm(float sx, float sy, float tx, float ty, int bend,
                        float *ex, float *ey, float *hx, float *hy) {
    const float A = 3.7f, B = 3.9f;
    float dx = tx-sx, dy = ty-sy, len = sqrtf(dx*dx+dy*dy);
    float ux = len > 1e-5f ? dx/len : 0, uy = len > 1e-5f ? dy/len : 1;
    float r = clampf(len, 0.24f, A+B-0.015f);
    float along = (A*A-B*B+r*r)/(2*r);
    float off = sqrtf(fmaxf(0, A*A-along*along)) * (bend < 0 ? -1 : 1);
    *ex = sx+ux*along-uy*off; *ey = sy+uy*along+ux*off;
    *hx = sx+ux*r; *hy = sy+uy*r;
}
/* Fade the joint angles, not the choice of elbow branch. At weight zero
 * the old pose is exact; at one the palm reaches its clamped target. A
 * move across the body's centre passes through a straight elbow instead
 * of instantly flipping the bend sign as contact is enabled. */
static void contact_blend(float sx,float sy,float tx,float ty,float w,int bend,
                          float *ex,float *ey,float *hx,float *hy) {
    if(w<=0) return;
    float a=atan2f(*ey-sy,*ex-sx),b=atan2f(*hy-*ey,*hx-*ex);
    float E,F,H,J;contact_arm(sx,sy,tx,ty,bend,&E,&F,&H,&J);
    if(w>=1){*ex=E;*ey=F;*hx=H;*hy=J;return;}
    float A=atan2f(F-sy,E-sx),B=atan2f(J-F,H-E);
    float u=atan2f(sinf(b-a),cosf(b-a)),v=atan2f(sinf(B-A),cosf(B-A));
    a+=w*atan2f(sinf(A-a),cosf(A-a));b=a+mixf(u,v,w);
    *ex=sx+3.7f*cosf(a);*ey=sy+3.7f*sinf(a);
    *hx=*ex+3.9f*cosf(b);*hy=*ey+3.9f*sinf(b);
}
void act_hug(Pose *p, float u, int side) {
    p->armL = mixf(p->armL, side > 0 ? 1.75f : 1.15f, u); p->armR = mixf(p->armR, side > 0 ? 1.15f : 1.75f, u);
    p->elbL = mixf(p->elbL, side > 0 ? 0.5f : -1.1f, u);  p->elbR = mixf(p->elbR, side > 0 ? -1.1f : 0.5f, u);
    p->lean += 0.14f * u * side;
    p->turn = mixf(p->turn, 0.8f * side, u);
}

/* ------------------------------------------------------------ [mechanics] more body actions */
static float hash01(uint32_t x) { return (float)(tk_hash(x) % 10007u) / 10007.0f; }
static uint32_t seed_u(float seed) { return (uint32_t)(int)(seed * 131.0f + 7.0f) * 2246822519u; }
void act_hop(Pose *p, float t, float t0, float air, float h) {
    if (t < t0 - 3 || t > t0 + air + 10) return;
    if (t < t0) { float w = (t - (t0 - 3)) / 3; p->sq *= 1 - 0.12f * w; p->ears -= 0.1f * w; return; }
    float u = (t - t0) / air;
    if (u < 1) {
        float par = 4 * u * (1 - u);
        p->lift += h * par; p->sq *= 1 + 0.12f * (1 - u) * (1 - u) - 0.03f * par;
        p->footL += 0.9f * par; p->footR += 0.9f * par;
        return;
    }
    float d = t - (t0 + air);
    p->sq *= 1 - 0.14f * expf(-d * 0.7f) * cosf(d * 1.1f);
}
void act_land_heavy(Pose *p, float t, float t0, float amt) {
    float d = t - t0;
    if (d < 0 || d > 30) return;
    float w = d - 2, sv = d < 2 ? 1.0f : expf(-w * 0.22f) * cosf(w * 0.33f);     /* two frames flat, then a slow rise past rest */
    float fl = k_pulse(d, -1, 9);                                               /* the arms are thrown out, then drop */
    p->sq *= 1 - 0.34f * amt * sv;
    p->kneel += 0.45f * amt * fmaxf(sv, 0);
    p->head_dy += 1.8f * amt * fmaxf(sv, 0);
    p->ears -= 0.6f * amt * fmaxf(sv, 0);
    p->armL += 0.8f * amt * fl; p->armR += 0.8f * amt * fl;
    p->elbL -= 0.5f * amt * fl; p->elbR -= 0.5f * amt * fl;
}
void act_hold(Pose *p, float t, float a, float seed) {
    if (t <= a) return;
    uint32_t sd = seed_u(seed);
    float c = 0.03f * k_drift(t, a, 24);                    /* the pose goes on: 3 % further, ever slower */
    float br = sinf((t - a) * 2 * PI / (88.0f + (float)(sd % 37)));     /* breath, starting from the key */
    p->lean *= 1 + c; p->head_tilt *= 1 + c;
    p->armL = 0.35f + (p->armL - 0.35f) * (1 + c); p->armR = 0.35f + (p->armR - 0.35f) * (1 + c);
    p->sq = (1 + (p->sq - 1) * (1 + 2 * c)) * (1 + 0.012f * br);
    p->shrugL += 0.2f * br; p->shrugR += 0.2f * br;
    p->head_dy -= 0.15f * br;
}
void act_idle(Pose *p, float t, float seed, float amt) {
    uint32_t sd = seed_u(seed);
    /* breath: the chest rises, the shoulders with it */
    float br = sinf((t + (float)(sd % 97)) * 2 * PI / (92.0f + (float)((sd >> 8) % 41)));
    p->sq *= 1 + 0.014f * amt * br;
    p->shrugL += 0.3f * amt * br; p->shrugR += 0.3f * amt * br;
    p->armL += 0.025f * amt * br; p->armR += 0.025f * amt * br;
    /* weight: now and then it goes to the other foot. Hips over that foot, shoulders tipped the other
     * way, the head a little against it; nine frames to shift, a small dip on the way. The feet stay */
    {
        float len = 78.0f + (float)((sd >> 4) % 53), u = (t + (float)((sd >> 12) % 61)) / len;
        float k = floorf(u), into = (u - k) * len;
        uint32_t ha = tk_hash((uint32_t)(int)(k - 1) * 2654435761u ^ sd), hb = tk_hash((uint32_t)(int)k * 2654435761u ^ sd);
        float wa = (float)(int)(ha % 3) - 1, wb = (float)(int)(hb % 3) - 1;      /* -1 left foot, 0 both, +1 right foot */
        float e = k_ease(into, 0, 9), w = wa + (wb - wa) * e, dip = wa != wb ? sinf(e * PI) : 0;
        p->hips += 1.2f * amt * w; p->twist -= 0.4f * amt * w; p->head_tilt -= 0.035f * amt * w; p->head_dx -= 0.25f * amt * w;
        p->sq *= 1 - 0.025f * amt * dip;
    }
    /* eyes: they jump to a new place and stay there; a dart in three comes with a blink */
    for (int back = 0; back < 8; back++) {
        int slot = (int)floorf(t / 24.0f) - back;
        uint32_t h = tk_hash((uint32_t)slot * 2654435761u ^ (sd + 99u));
        if (back < 7 && (h & 3) >= 2) continue;                 /* no dart in this slot: the eyes are still where the last one put them */
        float at = slot * 24.0f + (float)((h >> 2) % 20), d = t - at;
        if (d < 0) continue;
        if (back < 7) {
            p->look_x = clampf(p->look_x + amt * (hash01(h + 1) * 1.6f - 0.8f), -1, 1);
            p->look_y = clampf(p->look_y + amt * (hash01(h + 2) * 0.7f - 0.35f), -1, 1);
            if (d < 2 && ((h >> 9) % 3) == 0) p->blink = 1;
        }
        break;
    }
    if (k_blinks(t, seed) > 0.5f) p->blink = 1;
    /* long ears flick now and then */
    {
        int slot = (int)floorf(t / 58.0f);
        uint32_t h = tk_hash((uint32_t)slot * 2654435761u ^ (sd + 7u));
        if ((h & 3) == 0) p->ears -= 0.35f * amt * k_pulse(t, slot * 58.0f + (float)((h >> 2) % 50), 6);
    }
    /* [fix] the feet are pinned to their places under the body, so the breath and the squash can not move them
     * (a free foot is placed with the squash width). A pose that plants its own feet or steps a leg is left alone */
    if (p->plant <= 0 && p->legL == 0 && p->legR == 0) { p->plant = 1; p->plantLx = p->plantRx = 0; }
}
/* one foot of a walk cycle: psi = where it is in its own cycle (0 = it lands), beta = the part of
 * the cycle it stands. Gives its place (in strides, + = ahead along x) and its height 0..1 */
static void stride_foot(float psi, float beta, float *rel, float *up) {
    if (psi < beta) { *rel = beta * 0.5f - psi; *up = 0; return; }        /* standing: the body passes over it */
    float u = (psi - beta) / (1 - beta), e = u * u * (3 - 2 * u);
    *rel = beta * 0.5f * (2 * e - 1); *up = powf(fmaxf(sinf(u * PI), 0), 0.8f);       /* swinging: it is carried forward */
}
void act_stride(Pose *p, float dist, float stride, float run) {
    if (stride < 1e-3f) return;
    run = c01(run);
    float phi = dist / stride, beta = mixf(0.62f, 0.36f, run), H = mixf(1.9f, 3.0f, run);
    float pl = phi - floorf(phi), pr = phi + 0.5f - floorf(phi + 0.5f), rl, rr, ul, ur;
    stride_foot(pl, beta, &rl, &ul); stride_foot(pr, beta, &rr, &ur);
    p->plant = 1; p->plantLx = rl * stride; p->plantRx = rr * stride;
    p->footL += H * ul; p->footR += H * ur;
    /* the body: lowest as a foot lands, highest as it passes over the standing foot; a run leaves the ground */
    float g = 2 * phi - floorf(2 * phi), down = 0.5f + 0.5f * cosf(g * 2 * PI);
    p->kneel += mixf(0.16f, 0.22f, run) * down; p->sq *= 1 - mixf(0.025f, 0.05f, run) * down;
    if (2 * beta < 1 && g > 2 * beta) {
        float fl = sinf((g - 2 * beta) / (1 - 2 * beta) * PI);
        p->lift += 1.6f * run * fl; p->footL += 0.5f * fl; p->footR += 0.5f * fl;
    }
    /* arms swing against the legs */
    float sw = clampf((rl - rr) / beta, -1, 1), dir = p->turn >= 0 ? 1.0f : -1.0f;
    p->armL = mixf(p->armL + 0.4f * sw, 0.9f + 0.8f * sw, run); p->armR = mixf(p->armR + 0.4f * sw, 0.9f + 0.8f * sw, run);
    p->elbL = mixf(p->elbL, -1.0f, run); p->elbR = mixf(p->elbR, -1.0f, run);
    p->lean += 0.2f * run * dir;
}
float act_walk_to(Pose *p, float t, float t0, float t1, float x0, float x1, int steps) {
    p->plant = 1; p->plantLx = p->plantRx = 0;                /* before and after the walk the feet are pinned too */
    if (t <= t0 || t1 <= t0) { p->x = x0; return 0; }
    if (t >= t1) { p->x = x1; return 1; }
    int n = steps < 2 ? 2 : steps;
    float D = x1 - x0, u = (t - t0) / (t1 - t0), un = u * n;
    /* the body: it gets going over the first step, stops over the last, and goes evenly in between */
    float g = un < 1 ? un * un * 0.5f : un > n - 1 ? (n - 1) - (n - un) * (n - un) * 0.5f : un - 0.5f;
    float bx = x0 + D * g / (n - 1);
    /* steps: step k is in the air for the middle 80 % of its turn and lands on F(k) = x0 + D (k+1)/(n-1);
     * the last step only brings the back foot up beside the other one */
    float foot[2] = { x0, x0 }, up[2] = { 0, 0 }, down = 0;
    for (int k = 0; k < n; k++) {
        float a = (un - k - 0.1f) / 0.8f;                        /* 0..1 while step k is in the air */
        if (a <= 0) break;
        float to = k >= n - 1 ? x1 : x0 + D * (float)(k + 1) / (float)(n - 1), *f = &foot[k & 1];
        if (a >= 1) { *f = to; down = fmaxf(down, 1 - (a - 1) * 0.8f / 0.35f); continue; }   /* it has landed: a dip, soon gone */
        float e = a * a * (3 - 2 * a);
        *f += (to - *f) * e; up[k & 1] = powf(fmaxf(sinf(a * PI), 0), 0.8f);
    }
    p->x = bx; p->plantLx = foot[0] - bx; p->plantRx = foot[1] - bx;
    p->footL += 1.9f * up[0]; p->footR += 1.9f * up[1];
    down = c01(down); p->kneel += 0.18f * down; p->sq *= 1 - 0.03f * down;
    p->lean += (D >= 0 ? 0.04f : -0.04f) * c01(fminf(un, n - un));     /* it leans a little into the walk */
    float span = fabsf(D) / (float)(n - 1) * 1.2f, sw = span > 1e-3f ? clampf((foot[0] - foot[1]) / span, -1, 1) : 0;
    p->armL += 0.4f * sw; p->armR += 0.4f * sw;
    return u;
}

/* ------------------------------------------------------------ drawing */
/* ------------------------------------------------------------ [appeal] close-up drawing
 * What a close-up adds is chosen by the pixels there are. g_dz = pixels per design unit.
 *   lod 0 (below 2 px):   the far drawing, as it always was
 *   lod 1 (from 2 px):    iris and two highlights, lids, shaped brows, a mouth with an inside, a thumb,
 *                         shadows under the chin and the arms, fur tufts, seams, whiskers
 *   lod 2 (from 3.4 px):  teeth, finger and toe lines, pads, knit, stitches
 * Nothing here keeps anything from one frame to the next. */
int rig_lod = -1;
int rig_eye3 = 0;
float rig_eye3_x = 0, rig_eye3_y = 0;
/* [fix] Mascotty's detail is locked by her skin, not chosen by the zoom: her gag is that she never moves, so
 * nothing may pop on her in a push-in. rig_lod >= 0 still overrides it */
#ifndef MASCOT_LOD
#define MASCOT_LOD 1
#endif
int rig_lod_at(float zoom, float s) { float dz = zoom * s; return dz >= 3.4f ? 2 : dz >= 2.0f ? 1 : 0; }
float rig_lod_z = 0;
float rig_hand_a[2];
static int g_lod;
static float g_dz, g_rims, g_hand_s[2], g_grip_w[2];
static uint8_t g_rim, g_hand_c[2];
static const uint8_t BAY4[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
typedef struct { float x, y, rx, ry, cs, sn; } Ell;                 /* an ellipse on the screen, pixels */
static Ell ell_w(float wx, float wy, float rx, float ry, float rot) {
    return (Ell){ wd_sx(wx), wd_sy(wy), fmaxf(rx * wd_z, 0.35f), fmaxf(ry * wd_z, 0.35f), cosf(rot), sinf(rot) };
}
static float ell_d(const Ell *e, float X, float Y, float grow) {
    float dx = X - e->x, dy = Y - e->y, lx = dx * e->cs + dy * e->sn, ly = -dx * e->sn + dy * e->cs;
    float a = lx / fmaxf(e->rx + grow, 0.3f), b = ly / fmaxf(e->ry + grow, 0.3f);
    return a * a + b * b;
}
#define ELL_LOOP(e, pad) \
    float R_ = fmaxf((e).rx, (e).ry) + (pad); \
    int x0_ = (int)floorf((e).x - R_), x1_ = (int)ceilf((e).x + R_), y0_ = (int)floorf((e).y - R_), y1_ = (int)ceilf((e).y + R_); \
    x0_ = x0_ < 0 ? 0 : x0_; y0_ = y0_ < 0 ? 0 : y0_; x1_ = x1_ > TW - 1 ? TW - 1 : x1_; y1_ = y1_ > TH - 1 ? TH - 1 : y1_; \
    for (int y = y0_; y <= y1_; y++) for (int x = x0_; x <= x1_; x++)
/* one tone darker, for the colours that have a darker one in their family */
static uint8_t dk1(uint8_t c) {
    if (c == INK) return c;
    if (c >= PAL_PAINT_BASE || c == PAL_WHITE || c == PAL_GRAY_L || c == PAL_GRAY || c == PAL_UI_CREAM || c == PAL_UI_PINK || c == PAL_UI_MINT) return wd_dk(c);
    return c;
}
/* a shadow that lies on what is already drawn: every pixel inside `sh` that is also inside `clip` goes one
 * tone darker. soft = the edge is dithered (cloth, fur); hard = a clean edge (plastic) */
static void shade_in(Ell sh, const Ell *clip, int soft) {
    ELL_LOOP(sh, 1) {
        float X = x + 0.5f, Y = y + 0.5f, d = ell_d(&sh, X, Y, 0);
        if (d > 1 || (clip && ell_d(clip, X, Y, -0.6f) > 1)) continue;
        if (soft && d > 0.5f && (float)BAY4[y & 3][x & 3] < (d - 0.5f) * 32.0f) continue;
        tk_fb[y][x] = dk1(tk_fb[y][x]);
    }
}
/* a pattern on cloth: pixels of colour `from` inside the ellipse become `to` where the pattern says so.
 * kind 0 = knit (ribs of small v), 1 = flour or dust (a dither), 2 = a mesh */
static void pattern_in(Ell e, uint8_t from, uint8_t to, int kind, float cell) {
    ELL_LOOP(e, 0) {
        float X = x + 0.5f, Y = y + 0.5f;
        if (ell_d(&e, X, Y, -1.0f) > 1 || (from && tk_fb[y][x] != from)) continue;
        float dx = X - e.x, dy = Y - e.y, lx = dx * e.cs + dy * e.sn, ly = -dx * e.sn + dy * e.cs;
        int on;
        if (kind == 0) { float u = lx / cell, v = ly / cell; int row = (int)floorf(v * 2); u -= floorf(u); on = fabsf(u - 0.5f) < 0.5f / cell + 0.02f || (g_lod >= 2 && (row & 1) && fabsf(u - 0.5f) < 1.6f / cell && ((int)floorf(ly) & 1)); }
        else if (kind == 1) on = BAY4[y & 3][x & 3] < 7 && tk_fb[y][x] != INK;
        else { float u = lx / cell, v = ly / cell; u -= floorf(u); v -= floorf(v); on = u < 1.0f / cell || v < 1.0f / cell; }
        if (on) tk_fb[y][x] = kind == 0 ? dk1(tk_fb[y][x]) : to;
    }
}
/* rim light: a band along the edge of a form on the side the light comes from */
static void rim_w(float wx, float wy, float rx, float ry, float rot) {
    Ell e = ell_w(wx, wy, rx, ry, rot);
    float m = fminf(e.rx, e.ry), band = fmaxf(1.2f, 0.17f * m), big = fmaxf(e.rx, e.ry);
    if (m < 1.6f) return;
    ELL_LOOP(e, 0) {
        float X = x + 0.5f, Y = y + 0.5f;
        if (ell_d(&e, X, Y, 0) > 1 || ell_d(&e, X, Y, -band) <= 1) continue;
        if ((X - e.x) * g_rims < 0.1f * big || (Y - e.y) > 0.62f * big) continue;
        tk_fb[y][x] = g_rim;
    }
}
/* a curve through three points, as round strokes. Far away it is the two straight strokes it always was */
static void arc3(float x0, float y0, float x1, float y1, float x2, float y2, float w, uint8_t c) {
    float cx = 2 * x1 - 0.5f * (x0 + x2), cy = 2 * y1 - 0.5f * (y0 + y2), px = x0, py = y0;
    int n = g_lod >= 1 ? 6 : 2;
    for (int i = 1; i <= n; i++) {
        float u = (float)i / (float)n, a = (1 - u) * (1 - u), b = 2 * u * (1 - u), cc = u * u;
        float X = a * x0 + b * cx + cc * x2, Y = a * y0 + b * cy + cc * y2;
        wd_line(px, py, X, Y, w, c); px = X; py = Y;
    }
}
/* an eye, pixel by pixel. The lids are arcs from corner to corner of the eye: lid 0 = the upper edge,
 * 0.5 = a straight line, 1 = the lower edge (shut). What a lid covers is drawn in the lid colour, with a
 * lash line on its edge. The highlights belong to the socket: they stay when the pupil moves */
typedef struct { float lid, lidlo, slant, lx, ly, ir, well; uint8_t ball, iris, lidc; int bead, hl, q; } EyeP;
static void eye_px(float wx, float wy, float rx, float ry, float rot, const EyeP *e) {
    Ell E = ell_w(wx, wy, rx, ry, rot);
    float lw = fmaxf(1.0f, 0.15f * E.ry) / E.ry;
    int lids = e->lid > 0.01f || e->slant != 0;
    ELL_LOOP(E, 2) {
        float dx = x + 0.5f - E.x, dy = y + 0.5f - E.y, px_ = dx * E.cs + dy * E.sn, py_ = -dx * E.sn + dy * E.cs;
        float nx = px_ / E.rx, ny = py_ / E.ry;
        if (nx * nx + ny * ny > 1) {
            if (!e->bead) { float a = px_ / (E.rx + 1), b = py_ / (E.ry + 1); if (a * a + b * b <= 1) tk_fb[y][x] = INK; }
            continue;
        }
        float arc = sqrtf(1 - nx * nx);
        float yl = (2 * e->lid - 1) * arc - e->slant * nx * (float)e->q * 0.55f, yb = (1 - 2 * e->lidlo) * arc;
        if (lids && ny < yl) { if (ny >= yl - lw) tk_fb[y][x] = INK; else if (e->lidc) tk_fb[y][x] = e->lidc; continue; }
        if (e->lidlo > 0.01f && ny > yb) { if (e->lidc && ny <= yb + lw * 0.8f) tk_fb[y][x] = e->lidc; continue; }
        uint8_t col = e->ball;
        if (!e->bead) {
            float ir = e->ir * E.rx, ix = px_ - e->lx * fmaxf(E.rx - ir, 0) * 0.9f, iy = py_ - e->ly * fmaxf(E.ry - ir, 0) * 0.9f;
            float di = (ix * ix + iy * iy) / (ir * ir);
            if (di <= 1) col = di < 0.26f ? INK : ((di > 0.78f && g_lod >= 2) || iy < -0.3f * ir) ? wd_dk(e->iris) : e->iris;
        } else if (g_lod >= 2 && e->iris && ny > 0.25f && fabsf(nx) < 0.8f) {
            /* [fix] a bead eye stays solid black (a band of colour in it read as a heavy lid or a welling tear);
             * only in a big close-up does a 1-px crescent of colour lie on its bottom rim */
            float ix = px_ / fmaxf(E.rx - 1.0f, 0.5f), iy = py_ / fmaxf(E.ry - 1.0f, 0.5f);
            if (ix * ix + iy * iy > 1) col = e->iris;
        }
        if (e->hl) {
            float r1 = fmaxf((e->hl >= 3 ? 0.42f : 0.33f) * E.rx, 0.8f), ax = px_ + 0.30f * E.rx, ay = py_ + 0.36f * E.ry;
            if (ax * ax + ay * ay <= r1 * r1) col = PAL_WHITE;
            if (e->hl >= 2 && E.rx >= 3.2f) { float r2 = fmaxf(0.17f * E.rx, 0.75f), bx_ = px_ - 0.36f * E.rx, by_ = py_ - 0.42f * E.ry; if (bx_ * bx_ + by_ * by_ <= r2 * r2) col = PAL_WHITE; }
            if (e->hl >= 3 && E.rx >= 3.2f) { float cx_ = fabsf(px_ - 0.32f * E.rx), cy_ = fabsf(py_ + 0.28f * E.ry), r3 = 0.34f * E.rx; if ((cx_ < 0.6f && cy_ < r3) || (cy_ < 0.6f && cx_ < r3)) col = PAL_WHITE; }
        }
        if (e->well > 0.02f) { float wy_ = yb - (0.2f + 0.6f * e->well) * arc; if (ny > wy_) col = ny < wy_ + lw ? PAL_WHITE : PAL_PAINT(PAINT_SKY, 2); }
        tk_fb[y][x] = col;
    }
}
/* a mouth, pixel by pixel, in the head's own frame (design units; the middle of the closed mouth is 0, 0).
 * The lips are two parabolas between the corners; a round mouth is an ellipse */
typedef struct {
    float w;               /* half the width                                           */
    float top, bot;        /* the lips at the middle (bot - top = how open)            */
    float corner;          /* the corners: + = pulled up                               */
    int round;             /* an ellipse (oh, oo)                                      */
    int teeth;             /* 0 none, 1 the upper row, 2 clenched: all teeth           */
    float tongue;          /* 0..1                                                     */
    float wob, ph;         /* a closed mouth that trembles                             */
    int bite;              /* f, v: the upper teeth sit on the lower lip               */
} MouthP;
static void mouth_edges(const MouthP *m, float u, float g, float *yt, float *yb) {
    if (m->round) { float cy = 0.5f * (m->top + m->bot), h = 0.5f * (m->bot - m->top) + g, a = sqrtf(fmaxf(0, 1 - u * u)); *yt = cy - h * a; *yb = cy + h * a; return; }
    float u2 = u * u, cy = -m->corner;
    *yt = m->top + (cy - m->top) * u2 - g; *yb = m->bot + (cy - m->bot) * u2 + g;
}
static void mouth_px(float wx, float wy, float rot, float hs, const MouthP *m) {
    float z = hs * wd_z, e = 1.0f / z, cs = cosf(rot), sn = sinf(rot), cx = wd_sx(wx), cy = wd_sy(wy);
    float open = m->bot - m->top, th = fmaxf(0.42f, e);
    float ext = (m->w + fabsf(m->corner) + fabsf(m->top) + fabsf(m->bot) + 1.5f) * z + 2;
    int x0 = (int)floorf(cx - ext), x1 = (int)ceilf(cx + ext), y0 = (int)floorf(cy - ext), y1 = (int)ceilf(cy + ext);
    int is_open = open * z >= 1.5f;
    x0 = x0 < 0 ? 0 : x0; y0 = y0 < 0 ? 0 : y0; x1 = x1 > TW - 1 ? TW - 1 : x1; y1 = y1 > TH - 1 ? TH - 1 : y1;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float dx = x + 0.5f - cx, dy = y + 0.5f - cy, lx = (dx * cs + dy * sn) * e, ly = (-dx * sn + dy * cs) * e;
        float u = lx / m->w, yt, yb;
        if (!is_open) {
            /* [fix] a mouth too thin to open is one line through the middle of its lips (not along the upper
             * lip, which read as a frown); the corners are where `corner` puts them, as on an open mouth */
            if (u < -1 || u > 1) continue;
            float mid = 0.5f * (m->top + m->bot);
            float yy = mid + (-m->corner - mid) * u * u + m->wob * sinf(u * 5.5f + m->ph) * (1 - 0.6f * u * u);
            if (fabsf(ly - yy) <= th * 0.5f) tk_fb[y][x] = INK;
            continue;
        }
        if (u >= -1 && u <= 1) mouth_edges(m, u, 0, &yt, &yb); else { yt = 1; yb = 0; }
        if (ly < yt || ly > yb) {                                        /* outside: is it the line round the mouth? */
            float ug = lx / (m->w + e);
            if (g_lod >= 1 && ug >= -1 && ug <= 1) { mouth_edges(m, ug, e, &yt, &yb); if (ly >= yt && ly <= yb) tk_fb[y][x] = INK; }
            continue;
        }
        uint8_t col = PAL_PAINT(PAINT_CHERRY, 0);
        if (m->teeth == 2) {
            col = PAL_WHITE;
            if (fabsf(ly - 0.5f * (yt + yb)) < 0.5f * e + 0.03f) col = PAL_GRAY;
            else if (g_lod >= 2 && fabsf(fmodf(fabsf(lx) + 0.6f, 1.2f) - 0.6f) < 0.55f * e) col = PAL_GRAY_L;
        } else if (m->bite) col = ly < yt + 0.62f * (yb - yt) ? PAL_WHITE : PAL_PAINT(PAINT_ROSE, 1);
        else {
            if (m->tongue > 0.05f) { float tx = lx / (m->w * 0.62f), ty = (ly - (m->bot + 0.1f)) / (open * 0.55f * m->tongue); if (tx * tx + ty * ty <= 1) col = PAL_PAINT(PAINT_ROSE, 1); }
            if (m->teeth == 1) { float tt = fminf(0.95f, 0.34f * open); if (ly < yt + tt && yb - yt > tt * 1.4f) col = (g_lod >= 2 && fabsf(lx) < 0.5f * e) ? PAL_GRAY_L : PAL_WHITE; }
        }
        tk_fb[y][x] = col;
    }
}
static int g_sil;
static uint8_t g_silc;
static uint8_t C(uint8_t c) { return g_sil ? g_silc : c; }
static void bl(float x, float y, float rx, float ry, float rot, uint8_t c, int flags) {
    if (g_sil) wd_blob_ol(x, y, rx, ry, rot, g_silc, g_silc, 0);
    else { wd_blob_ol(x, y, rx, ry, rot, c, INK, flags | WB_OUT); if (g_rim && (flags & WB_SHADE)) rim_w(x, y, rx, ry, rot); }   /* [appeal] + rim light */
}
static void bn(float x, float y, float rx, float ry, float rot, uint8_t c) {   /* no outline */
    wd_blob_ol(x, y, rx, ry, rot, C(c), C(c), 0);
}
static void limb(float ax, float ay, float bx, float by, float r, uint8_t c) {
    if (g_sil) { float dx = bx - ax, dy = by - ay; wd_blob_ol((ax + bx) / 2, (ay + by) / 2, sqrtf(dx * dx + dy * dy) / 2 + r * 0.6f, r, atan2f(dy, dx), g_silc, g_silc, 0); }
    else { wd_plush(ax, ay, bx, by, r, INK, c); if (g_rim) { float dx = bx - ax, dy = by - ay; rim_w((ax + bx) / 2, (ay + by) / 2, sqrtf(dx * dx + dy * dy) / 2 + r * 0.6f, r, atan2f(dy, dx)); } }   /* [appeal] + rim light */
}

/* [mechanics] smear shapes: flat copies with one shared outline, drawn behind the real part */
/* Shared outline, then shared fill: no double black ring or disconnected
 * tube at the elbow. The forearm keeps a subtle taper. */
static void joined_arm(float sx, float sy, float ex, float ey, float hx, float hy, float s, uint8_t c) {
    if (g_sil) { wd_line(sx,sy,ex,ey,5.0f*s,g_silc); wd_line(ex,ey,hx,hy,4.6f*s,g_silc); return; }
    wd_line(sx,sy,ex,ey,5.0f*s,INK); wd_line(ex,ey,hx,hy,4.6f*s,INK);
    float inset = fmaxf(0.33f*s, 0.75f/wd_z);
    wd_line(sx,sy,ex,ey,fmaxf(1.0f*s,5.0f*s-2*inset),c);
    wd_line(ex,ey,hx,hy,fmaxf(1.0f*s,4.6f*s-2*inset),c);
    if (g_lod >= 1) {
        /* The joint is a fold, not a second detached capsule. */
        float dx=hx-ex,dy=hy-ey, d=sqrtf(dx*dx+dy*dy);
        if(d>0.01f) wd_line(ex+dx*0.20f,ey+dy*0.20f+0.65f*s,
                            ex+dx*0.73f,ey+dy*0.73f+0.65f*s,0.65f*s,wd_dk(c));
    }
}
static void limb_flat(float ax, float ay, float bx, float by, float r, uint8_t c) {
    float dx = bx - ax, dy = by - ay;
    wd_blob_ol((ax + bx) / 2, (ay + by) / 2, sqrtf(dx * dx + dy * dy) / 2 + r * 0.6f, r, atan2f(dy, dx), C(c), C(c), 0);
}
static void smear_arm(float sx, float sy, const float *ex, const float *ey, const float *hx, const float *hy, int n, float s, uint8_t sleeve, uint8_t paw) {
    for (int g = 0; g < n; g++) bl(hx[g], hy[g], 2.5f * s, 2.4f * s, 0, paw, 0);
    for (int g = 0; g < n; g++) { limb_flat(sx, sy, ex[g], ey[g], 2.4f * s, sleeve); limb_flat(ex[g], ey[g], hx[g], hy[g], 2.2f * s, sleeve); }
    for (int g = 0; g < n; g++) bn(hx[g], hy[g], 2.5f * s, 2.4f * s, 0, paw);
}
/* [mechanics] the two angles of a long ear (the same rule as in rig_draw), for its smear */
static void ear_angles(int q, float droop, float el, float ed, float ha, float sway, float *a0, float *a1) {
    *a0 = -PI / 2 + q * (0.17f + droop * 0.55f + clampf(el, -0.5f, 0.9f) * 0.35f) + ha + ed * 0.55f + sway;
    *a1 = *a0 + q * droop * 0.9f + ed * 0.75f + q * clampf(el, -0.5f, 0.9f) * 0.3f;
}

/* [appeal] a paw at the end of an arm. (hx, hy) its centre, fa = the way the forearm points (screen radians),
 * side = -1 the screen-left arm, +1 the right one. The thumb is on the side that faces up or in: it is
 * hidden while the arm hangs (the palm faces the leg) and comes out as the arm rises */
static void paw(float hx, float hy, float fa, float side, float s, uint8_t c, int mode, int flour) {
    float fx = cosf(fa), fy = sinf(fa), nx = side * fy, ny = -side * fx;
    float tq = mode == PW_MITT ? c01((0.85f - fy) / 0.6f) : 1;
    uint8_t ln = wd_dk(wd_dk(c));
#define PP(a, b) hx + (fx * (a) + nx * (b)) * s, hy + (fy * (a) + ny * (b)) * s
#define FING(a0, b0, a1, b1, r) bl(hx + (fx * ((a0) + (a1)) + nx * ((b0) + (b1))) * 0.5f * s, hy + (fy * ((a0) + (a1)) + ny * ((b0) + (b1))) * 0.5f * s, \
        (0.5f * sqrtf(((a1) - (a0)) * ((a1) - (a0)) + ((b1) - (b0)) * ((b1) - (b0))) + 0.6f * (r)) * s, (r) * s, fa + atan2f(((b1) - (b0)) * (-side), (a1) - (a0)) * 1.0f, c, 0)   /* an outlined finger */
    if (g_sil) { bl(hx, hy, 2.5f * s, 2.4f * s, 0, c, 0); if (mode == PW_POINT) limb(PP(1.0f, 0), PP(4.6f, 0), 1.0f * s, c); return; }
    if (mode == PW_POINT) {
        FING(1.2f, -0.4f, 5.0f, -0.3f, 1.05f);                                          /* the finger */
        if (g_lod >= 1) bl(PP(-0.2f, 2.0f), 1.3f * s, 1.05f * s, fa, c, 0);               /* the thumb  */
        bl(hx, hy, 2.4f * s, 2.3f * s, 0, c, WB_SHADE);
        if (g_lod >= 1) for (int q = 0; q < 2; q++) wd_line(PP(1.9f, 0.3f + q * 0.9f), PP(0.8f, 0.6f + q * 0.9f), 0.3f * s, ln);     /* the curled fingers */
    } else if (mode == PW_SPREAD || mode == PW_PALM) {
        /* A single readable paw silhouette. Short rounded digits share a
         * common base; the thumb is opposite the finger pad. PALM is the
         * relaxed contact shape, SPREAD the open gesture. */
        float fan = mode == PW_SPREAD ? 0.40f : 0.19f;
        for (int q=-1;q<=1;q++) {
            float a=fa+q*fan, ca=cosf(a), sa=sinf(a);
            bl(hx+ca*2.35f*s,hy+sa*2.35f*s,1.65f*s,1.05f*s,a,c,0);
        }
        FING(-0.3f,1.0f,0.7f,2.6f,0.94f);
        bl(hx,hy,2.35f*s,2.05f*s,fa,c,WB_SHADE);
        if (g_lod>=2) for (int q=-1;q<=1;q+=2)
            wd_line(PP(2.7f,q*0.63f),PP(1.75f,q*0.53f),0.32f*s,ln);
    } else if (mode == PW_THUMB) {
        /* Readable thumbs-up, an upright thumb with its root inside the
         * closed palm. The wrist, skin scale and forearm stay unchanged. */
        float tx=hx-side*1.15f*s;
        bl(tx,hy-2.2f*s,0.92f*s,2.5f*s,0,c,WB_SHADE);
        bl(hx,hy,2.45f*s,2.25f*s,fa,c,WB_SHADE);
        if(g_lod>=1){
            for(int q=-1;q<=1;q+=2)wd_line(PP(2.15f,q*0.7f),PP(1.15f,q*0.7f),0.3f*s,ln);
            wd_line(tx,hy-1.8f*s,tx+side*0.65f*s,hy-0.65f*s,0.28f*s,ln);
        }
    } else if (mode == PW_FIST) {
        bl(hx, hy, 2.45f * s, 2.25f * s, fa, c, WB_SHADE);
        if (g_lod >= 1) { bl(PP(0.5f, 1.0f), 1.35f * s, 0.9f * s, fa + 1.1f * side, c, 0); for (int q = -1; q <= 1; q += 2) wd_line(PP(2.2f, q * 0.75f - 0.4f), PP(1.2f, q * 0.75f - 0.4f), 0.3f * s, ln); }
    } else {
        if (g_lod >= 1 && tq > 0.15f) bl(PP(-0.4f, 2.05f * tq), 1.3f * s, 1.05f * s, fa, c, 0);
        bl(hx, hy, 2.5f * s, 2.4f * s, 0, c, WB_SHADE);
        if (g_lod >= 2 && mode == PW_MITT) for (int q = -1; q <= 1; q += 2) wd_line(PP(2.35f, q * 0.8f - 0.2f), PP(1.2f, q * 0.8f - 0.2f), 0.3f * s, ln);
    }
    if (flour && g_lod >= 1) pattern_in(ell_w(PP(0.8f, 0), 2.0f * s, 2.0f * s, 0), 0, PAL_WHITE, 1, 1);
#undef PP
#undef FING
}
void rig_grip(int hand, float prop_a, float width) {
    int i = hand ? 1 : 0; float s = g_hand_s[i];
    if (s <= 0) return;
    if (width <= 0) width = g_grip_w[i];                     /* [fix] 0 = the width the pose gave (p->gripL / p->gripR) */
    float ax = cosf(prop_a), ay = sinf(prop_a), hw = 0.5f * width + 0.9f * s;
    /* One joined grip, not three separate floating sausages. Draw the
     * short seams on the shared finger pad over the prop. */
    wd_blob_ol(rig_hand_x[i],rig_hand_y[i],hw,1.9f*s,prop_a+PI*0.5f,g_hand_c[i],INK,WB_OUT|WB_SHADE);
    if (g_lod>=1) for(int q=-1;q<=1;q+=2) {
        float ox=rig_hand_x[i]+ax*q*0.65f*s, oy=rig_hand_y[i]+ay*q*0.65f*s;
        wd_line(ox-ay*hw*0.62f,oy+ax*hw*0.62f,ox+ay*hw*0.62f,oy-ax*hw*0.62f,0.28f*s,wd_dk(g_hand_c[i]));
    }
}
/* [fix] Mr. Flops, Pip's toy bunny with one floppy ear: body at (fx, fyy), the ears long and on top. In a big
 * close-up (lod 2) a muzzle and a patch; never at a distance, where they made him read as a gingerbread man */
static void flops_draw(float fx, float fyy, float s, const Dyn *d, int lod) {
    uint8_t tc = PAL_PAINT(PAINT_ROSE, 2);
    bl(fx, fyy, 3.0f * s, 3.4f * s, 0, tc, 0); bl(fx, fyy - 4 * s, 2.6f * s, 2.4f * s, 0, tc, 0);
    if (lod >= 2) wd_rect(fx - 1.6f * s, fyy - 0.6f * s, 1.6f * s, 1.5f * s, PAL_PAINT(PAINT_SKY, 2), PAL_PAINT(PAINT_SKY, 0));
    limb(fx - 1 * s, fyy - 6 * s, fx - 1.5f * s + d->ear * 6 * s, fyy - 10.5f * s, 0.9f * s, tc);                      /* the long ear */
    limb(fx + 1 * s, fyy - 6 * s, fx + 4 * s + d->ear * 4 * s, fyy - 5 * s + d->lift * 3 * s, 0.9f * s, tc);          /* the floppy one */
    bn(fx - 0.8f * s, fyy - 4 * s, 0.4f * s, 0.4f * s, 0, INK); bn(fx + 0.8f * s, fyy - 4 * s, 0.4f * s, 0.4f * s, 0, INK);
    if (lod >= 2) { bn(fx, fyy - 3.2f * s, 0.9f * s, 0.6f * s, 0, PAL_WHITE); wd_line(fx - 0.5f * s, fyy - 3.0f * s, fx + 0.5f * s, fyy - 3.0f * s, 0.01f, INK); }
}
void rig_flops_transfer(float blend) {
    static const Dyn rest;
    float u=c01(blend),s=g_hand_s[0];if(s<=0)return;
    float x=mixf(rig_hand_x[0],rig_hand_x[1],u),y=mixf(rig_hand_y[0],rig_hand_y[1],u);
    flops_draw(x,y-1.5f*s,s,&rest,g_lod);
    /* During the handoff both palms are brought together by the scene.
     * Outside it, redraw only the actual holding paw. */
    if(u<.99f)rig_grip(0,0,1.25f*s);
    if(u>.01f)rig_grip(1,0,1.25f*s);
}
/* [fix] a point on the robe's hem, which runs from corner a to corner b: lx = where the point sits on the hem at rest */
static float hem_at(float a, float b, float lx, float hw) { return a + (b - a) * (lx + hw) / (2 * hw); }
/* [appeal] a small outlined spike of fur or cloth: base a-b, tip q */
static void spike(float ax, float ay, float bx, float by, float qx, float qy, uint8_t c) {
    wd_tri(ax, ay, bx, by, qx, qy, c);
    wd_line(ax, ay, qx, qy, 0.01f, INK); wd_line(bx, by, qx, qy, 0.01f, INK);
}
void rig_draw(const Skin *k, const Pose *p, const Dyn *dd, float t) {
    static const Dyn Z;
    int kind = k->kind, mascot = kind == SK_MASCOT, XF = k->extras;
    const Dyn *d = dd && !mascot ? dd : &Z;                 /* [appeal] the mascot suit has no springs: she is perfectly still */
    float s = k->s, x = p->x, gy = p->y, fy0 = gy - p->lift;
    g_sil = (XF & RX_SILHOUETTE) != 0; g_silc = k->fur;
    /* [appeal] how close are we; is there a rim light */
    g_dz = wd_z * s; g_lod = g_sil ? 0 : rig_lod >= 0 ? rig_lod : mascot ? MASCOT_LOD : rig_lod_at(rig_lod_z > 0 ? rig_lod_z : wd_z, s);
    g_rim = g_sil ? 0 : k->rim; g_rims = k->rim_side < 0 ? -1.0f : 1.0f;
    int lod = g_lod, furry = kind == SK_BUNNY || kind == SK_BEAR || kind == SK_CAT, body_done = 0;
    uint8_t fur = k->fur, furd = k->furd, of = k->outfit, ac = k->accent;
    float bw = 1 + clampf(k->fat, -0.3f, 0.5f);
    float sq = clampf(p->sq + d->belly, 0.5f, 1.7f), wdt = 1.0f / sqrtf(sq);
    float cl = cosf(p->lean), sl = sinf(p->lean);
    float turn = clampf(p->turn, -1, 1), tdir = turn >= 0 ? 1.0f : -1.0f, at = fabsf(turn);
#define LX(lx, ly) (x + ((lx) * cl - (ly) * sl) * s)
#define LY(lx, ly) (fy0 + ((lx) * sl + (ly) * cl) * s)
    if (rig_hug_layer != RIG_HUG_FORE && rig_shadow && !g_sil) {
        float sh = clampf(p->lift / (s * 30), 0, 0.6f);
        wd_blob_ol(x, gy + 0.3f * s, (8.5f - 5 * sh) * s, (1.7f - sh) * s, 0, rig_shadow, rig_shadow, 0);
    }
    /* [mechanics] start: the head may be ahead of the body in a turn (rig_play fills d->hturn);
     * weight on one foot pushes the hips over it: the whole body moves, the feet are put back below */
    float facew = mascot ? 0 : c01(p->face_weight);
    float hturn = mixf(clampf(turn + d->hturn, -1, 1),clampf(p->head_yaw,-1,1),facew);
    float htdir = hturn >= 0 ? 1.0f : -1.0f, hat_ = fabsf(hturn);
    float project = facew*hat_, face_s = 1-0.25f*project;
    float hips = p->hips * (1 - 0.5f * at);
    x += hips * s;
    /* [mechanics] end */
    float bodyy = -10.5f * sq + 3.4f * p->kneel, heady = bodyy - 12.0f * sq + p->head_dy;
    float hsz = (kind == SK_MASCOT ? 1.18f : kind == SK_BUNNY ? 1.04f : kind == SK_IMP ? 0.92f : 1.0f) * (1 + clampf(k->headsz, -0.2f, 0.3f));
    /* tail, behind everything */
    if (rig_hug_layer != RIG_HUG_FORE && (at > 0.25f || kind == SK_IMP || kind == SK_CAT)) {
        float tx = -tdir * (6.2f * wdt), ty = -6.5f * sq;
        if (kind == SK_BUNNY || kind == SK_SHEEP) bl(LX(tx + d->tail * 3, ty), LY(tx, ty), 2.5f * s, 2.4f * s, 0, PAL_WHITE, 0);
        else if (kind == SK_BEAR || kind == SK_PLUSH) bl(LX(tx, ty), LY(tx, ty), 2.0f * s, 1.9f * s, 0, furd, 0);
        else if (kind == SK_CAT || kind == SK_IMP) {
            float ex = tx - tdir * 6 + d->tail * 8, ey = ty - 5;
            limb(LX(tx, ty), LY(tx, ty), LX(ex, ey), LY(ex, ey), 1.0f * s, fur);
            if (kind == SK_IMP) wd_tri(LX(ex - 1.5f, ey), LY(ex - 1.5f, ey), LX(ex + 1.5f, ey), LY(ex + 1.5f, ey), LX(ex, ey - 3), LY(ex, ey - 3), C(fur));
            else if (lod >= 1 && (XF & RX_SPOTS)) for (int q = 1; q <= 2; q++) {       /* [appeal] rings on a tabby's tail */
                float u = q * 0.33f, rx_ = tx + (ex - tx) * u, ry_ = ty + (ey - ty) * u;
                bn(LX(rx_, ry_), LY(rx_, ry_), 0.5f * s, 1.0f * s, atan2f(ey - ty, ex - tx), furd);
            }
        }
    }
    /* arms: geometry first (the far arm is drawn behind the body) */
    float shx[2], shy[2], elx[2], ely[2], hax[2], hay[2], aang[2];
    float smex[2][3], smey[2][3], smhx[2][3], smhy[2][3]; int smn[2] = { 0, 0 };     /* [mechanics] smear copies of an arm */
    for (int i = 0; i < 2; i++) {
        float side = i ? 1.0f : -1.0f;
        float ang = (i ? p->armR : p->armL) + d->arm[i], elb = (i ? p->elbR : p->elbL) + d->elb[i];   /* [mechanics] + drag */
        float lx = side * 6.3f * wdt * bw - turn * 1.2f, ly = bodyy - 4.6f * sq;
        /* [mechanics] start: shoulders. A raised arm lifts its shoulder and pulls it in; a shrug; the
         * shoulder line tips against the hips and stays a little behind them */
        { float up = c01((ang - 1.25f) / 1.5f); up = up * up * (3 - 2 * up);
          up *= p->drag < 0 ? 0 : p->drag > 0 ? fminf(p->drag, 1) : 1;      /* [fix] part of the overlap: p->drag < 0 gives back the old arm */
          ly -= 1.25f * up + (i ? p->shrugR : p->shrugL) + side * p->twist; lx -= side * 0.5f * up + hips * 0.35f; }
        /* [mechanics] end */
        float a = PI * 0.5f - ang, a2 = a - elb;
        float ex = lx + cosf(a) * side * 3.7f, ey = ly + sinf(a) * 3.7f;
        float hx = ex + cosf(a2) * side * 3.9f, hy = ey + sinf(a2) * 3.9f;
        if (p->contact_w[i] > 0 && !mascot) {
            float gx=(p->contact_x[i]-x)/s, gy_=(p->contact_y[i]-fy0)/s;
            float tx=gx*cl+gy_*sl, ty=-gx*sl+gy_*cl;
            float w=c01(p->contact_w[i]);
            contact_blend(lx,ly,tx,ty,w,p->contact_bend[i],&ex,&ey,&hx,&hy);
        }
        shx[i] = LX(lx, ly); shy[i] = LY(lx, ly); elx[i] = LX(ex, ey); ely[i] = LY(ex, ey);
        hax[i] = LX(hx, hy); hay[i] = LY(hx, hy);
        rig_hand_x[i] = hax[i]; rig_hand_y[i] = hay[i];
        aang[i] = ang; rig_hand_a[i] = atan2f(hay[i] - ely[i], hax[i] - elx[i]);                 /* [appeal] */
        g_hand_s[i] = s; g_hand_c[i] = C(mascot ? PAL_WHITE : fur);
        { float gw = i ? p->gripR : p->gripL; g_grip_w[i] = (gw > 0 ? gw : 2.0f) * s; }      /* [fix] the prop's width the pose gave, for rig_grip(.., 0) */
        /* [mechanics] start: smear. If the paw is far from where it was on the drawing before, keep
         * up to three copies of the arm on the way between the two */
        if (d->sm > 0 && p->contact_w[i] <= 0) {
            float pa = PI * 0.5f - (ang + d->sm_arm[i]), pa2 = pa - (elb + d->sm_elb[i]);
            float px = lx + cosf(pa) * side * 3.7f + cosf(pa2) * side * 3.9f, py = ly + sinf(pa) * 3.7f + sinf(pa2) * 3.9f;
            float gone = sqrtf((px - hx) * (px - hx) + (py - hy) * (py - hy)) * d->sm;
            int n = gone > 10.0f ? 3 : gone > 6.5f ? 2 : gone > 3.6f ? 1 : 0;
            for (int g = 0; g < n; g++) {
                float w = (float)(g + 1) / (float)(n + 1);                 /* 0 = the drawing before .. 1 = this one */
                float ga = PI * 0.5f - (ang + d->sm_arm[i] * (1 - w)), ga2 = ga - (elb + d->sm_elb[i] * (1 - w));
                float gx = lx + cosf(ga) * side * 3.7f, gy_ = ly + sinf(ga) * 3.7f;
                smex[i][g] = LX(gx, gy_); smey[i][g] = LY(gx, gy_);
                gx += cosf(ga2) * side * 3.9f; gy_ += sinf(ga2) * 3.9f;
                smhx[i][g] = LX(gx, gy_); smhy[i][g] = LY(gx, gy_);
            }
            smn[i] = n;
        }
        /* [mechanics] end */
    }
    int far_arm = at > 0.3f ? (turn > 0 ? 1 : 0) : -1;
    if (p->hug_front == 1 || p->hug_front == 2) far_arm = 2-p->hug_front;
    if (p->flops_cup && (XF & RX_FLOPS)) far_arm = 0;
    Ell bodyE = { 0, 0, 1, 1, 1, 0 };
    int floury = kind == SK_SHEEP && (XF & RX_APRON), cuffs = lod >= 1 && ((XF & (RX_JACKET | RX_KNIT)) || mascot);
    /* [appeal] an arm: a near arm lays a soft shadow on the body under it; a cuff; the paw with its thumb */
#define ARM(i) do { if (smn[i]) smear_arm(shx[i], shy[i], smex[i], smey[i], smhx[i], smhy[i], smn[i], s, of, mascot ? PAL_WHITE : fur); /* [mechanics] */ \
        if (lod >= 1 && body_done && aang[i] < 1.3f) shade_in(ell_w((shx[i] + elx[i]) * 0.5f + 0.8f * s, (shy[i] + ely[i]) * 0.5f + 1.1f * s, 4.0f * s, 2.7f * s, atan2f(ely[i] - shy[i], elx[i] - shx[i])), &bodyE, 1); \
        joined_arm(shx[i],shy[i],elx[i],ely[i],hax[i],hay[i],s,of); \
        if (cuffs) bl(hax[i] - cosf(rig_hand_a[i]) * 2.1f * s, hay[i] - sinf(rig_hand_a[i]) * 2.1f * s, 0.9f * s, 2.35f * s, rig_hand_a[i], mascot ? PAL_GRAY_L : wd_lt(of), 0); \
        paw(hax[i], hay[i], rig_hand_a[i], i ? 1.0f : -1.0f, s, mascot ? PAL_WHITE : fur, i ? p->pawR : p->pawL, floury); } while (0)
    /* Recompute exactly the same joints, but draw only the selected arm.
     * No second shadow, tail, face, torso or feet can overpaint the partner. */
    if (rig_hug_layer == RIG_HUG_FORE) {
        if (p->hug_front == 1 || p->hug_front == 2) ARM(p->hug_front-1);
        return;
    }
    if (far_arm >= 0) ARM(far_arm);
    /* legs and feet */
    for (int i = 0; i < 2; i++) {
        float side = i ? 1.0f : -1.0f;
        float leg = i ? p->legR : p->legL, foot = i ? p->footR : p->footL, sole = c01(i ? p->soleR : p->soleL);
        float fx = side * 3.2f * wdt * (1 - 0.35f * at) + leg * tdir * (0.35f + 0.65f * at), fyy = -0.6f - foot;
        float hx = side * 2.6f * wdt, hy = bodyy + 5.5f * sq;
        /* [mechanics] start: the feet stay under the place the character stands on when the hips shift.
         * Planted feet: the walker gives this foot's place on the ground (world units from its rest
         * place); the squash, the lean and the springs can not move it */
        fx -= hips;
        if (p->plant > 0) {
            float wx = side * 3.2f * (1 - 0.35f * at) + turn * 0.9f + (i ? p->plantRx : p->plantLx) / s - hips, wy = -0.6f - foot;
            fx = wx * cl + wy * sl - turn * 0.9f; fyy = wy * cl - wx * sl;
        }
        rig_foot_x[i] = LX(fx + turn * 0.9f, fyy); rig_foot_y[i] = LY(fx + turn * 0.9f, fyy);
        /* [mechanics] end */
        uint8_t footc = kind == SK_BUNNY || mascot ? fur : furd;
        bl(LX((fx + hx) / 2, (fyy + hy) / 2 - 0.5f), LY((fx + hx) / 2, (fyy + hy) / 2 - 0.5f), 3.0f * s, 3.0f * s, 0, of, WB_SHADE);
        bl(rig_foot_x[i], rig_foot_y[i], (3.1f - 0.4f * sole) * s, (1.7f + 1.2f * sole) * s, 0, footc, 0);
        /* [appeal] start: a sole that faces us shows its pads; in close-up a foot has toes */
        if (!g_sil && sole > 0.4f) {
            float X = rig_foot_x[i], Y = rig_foot_y[i]; uint8_t pad = PAL_PAINT(PAINT_ROSE, footc == PAL_PAINT(PAINT_ROSE, 2) ? 1 : 2);
            bn(X, Y + 0.7f * s * sole, 1.5f * s, 1.0f * s * sole, 0, pad);
            if (lod >= 1) for (int q = -1; q <= 1; q++) bn(X + q * 1.25f * s, Y - (1.2f - 0.3f * (q != 0)) * s * sole, 0.55f * s, 0.6f * s * sole, 0, pad);
        } else if (!g_sil && lod >= 2 && at < 0.6f)
            for (int q = -1; q <= 1; q += 2) wd_line(rig_foot_x[i] + q * 1.0f * s, rig_foot_y[i] + 0.2f * s, rig_foot_x[i] + q * 1.0f * s, rig_foot_y[i] + 1.5f * s, 0.3f * s, wd_dk(wd_dk(footc)));
        /* [appeal] end */
    }
#define BP(lx, ly) LX(lx, bodyy + (ly) * sq), LY(lx, bodyy + (ly) * sq)
    /* [appeal] a robe hangs from the body to just above the ground; the feet show under its hem */
    if (XF & RX_ROBE) {
        /* [fix] the hem is not rigid: each corner swings with the leg on its side and rises with that foot, so
         * a run or a jump still shows the legs working under the robe. Standing still it is the hem it was */
        float hem = -1.9f, hw = 7.9f * bw, lk = tdir * (0.35f + 0.65f * at);
        float xL = -hw + 0.75f * p->legL * lk, xR = hw + 0.75f * p->legR * lk;
        float yL = hem - 1.0f * fmaxf(p->footL, 0), yR = hem - 1.0f * fmaxf(p->footR, 0);
        if (g_sil) wd_quad(BP(-6.6f * wdt * bw, 1), BP(6.6f * wdt * bw, 1), LX(xR, yR), LY(xR, yR), LX(xL, yL), LY(xL, yL), g_silc, 0);
        else {
            wd_quad(BP(-6.6f * wdt * bw, 1), BP(6.6f * wdt * bw, 1), LX(xR, yR), LY(xR, yR), LX(xL, yL), LY(xL, yL), of, 0);
            wd_line(BP(-6.9f * wdt * bw, 1.5f), LX(xL, yL), LY(xL, yL), 0.01f, INK); wd_line(BP(6.9f * wdt * bw, 1.5f), LX(xR, yR), LY(xR, yR), 0.01f, INK);
            wd_line(LX(xL, yL), LY(xL, yL), LX(xR, yR), LY(xR, yR), 0.01f, INK);
            float sx0 = hem_at(xL, xR, hw - 0.4f, hw), sy0 = hem_at(yL, yR, hw - 0.4f, hw) - 0.3f, sx1 = hem_at(xL, xR, 3.6f, hw), sy1 = hem_at(yL, yR, 3.6f, hw) - 0.3f;
            wd_quad(BP(2.5f * wdt * bw, 2), BP(6.6f * wdt * bw, 2), LX(sx0, sy0), LY(sx0, sy0), LX(sx1, sy1), LY(sx1, sy1), wd_dk(of), 0);   /* the shaded side */
            if (lod >= 1) for (int q = -1; q <= 1; q++) { float fx_ = hem_at(xL, xR, q * 3.4f, hw), fy_ = hem_at(yL, yR, q * 3.4f, hw) - 0.4f;
                wd_line(BP(q * 2.6f, 5.5f), LX(fx_, fy_), LY(fx_, fy_), 0.3f * s, q > 0 ? INK : wd_dk(of)); }   /* folds */
        }
    }
    /* body */
    float bx = LX(0, bodyy), by = LY(0, bodyy);
    rig_body_x = bx; rig_body_y = by;
    bodyE = ell_w(bx, by, 7.4f * s * wdt * bw, 7.0f * s * sq, p->lean);
    if (kind == SK_SHEEP && !g_sil)
        for (int q = 0; q < 10; q++) { float a = q * 0.628f; wd_blob_ol(bx + cosf(a) * 8 * s * wdt, by + sinf(a) * 8.6f * s * sq, 3.8f * s, 3.8f * s, 0, q & 1 ? PAL_PAINT(PAINT_BONE, 2) : PAL_WHITE, PAL_PAINT(PAINT_BONE, 0), WB_OUT); }
    bl(bx, by, 7.4f * s * wdt * bw, 7.0f * s * sq, p->lean, of, WB_SHADE);
    body_done = 1;
    if (!g_sil) {
        if ((XF & RX_KNIT) && lod >= 1) pattern_in(bodyE, 0, 0, 0, fmaxf(3.0f, 1.45f * g_dz));          /* [appeal] knitted ribs */
        if (XF & RX_BIB) bn(BP(turn * 1.2f, 1.4f), 4.3f * s * bw, 4.9f * s * sq, p->lean, wd_lt(fur));    /* [appeal] a pale front */
        if (XF & RX_JACKET) {
            bn(BP(turn * 1.5f, 1), 3.0f * s, 5.0f * s * sq, p->lean, fur);
            if (lod >= 1) {                                    /* [appeal] the jacket: lapels, its open edges, a tuft of chest fur, buttons */
                for (int q = -1; q <= 1; q += 2) {
                    wd_tri(BP(turn * 1.5f + q * 0.8f, -3.6f), BP(turn * 1.5f + q * 4.8f, -3.6f), BP(turn * 1.5f + q * 3.1f, -0.2f), wd_lt(of));
                    wd_line(BP(turn * 1.5f + q * 3.0f, -0.2f), BP(turn * 1.5f + q * 2.9f, 5.4f), 0.3f * s, wd_dk(of));
                }
                for (int q = -1; q <= 1; q++) wd_tri(BP(turn * 1.5f + q * 1.3f - 0.8f, -2.9f), BP(turn * 1.5f + q * 1.3f + 0.8f, -2.9f), BP(turn * 1.5f + q * 1.5f, q ? -1.2f : -0.5f), PAL_WHITE);
                if (lod >= 2) for (int q = 0; q < 2; q++) bn(BP(turn * 1.5f + 4.2f, 1.0f + q * 2.3f), 0.5f * s, 0.5f * s, 0, PAL_PAINT(PAINT_LEMON, 2));
            }
        }
        if (XF & RX_APRON) {
            if (lod >= 1) for (int q = -1; q <= 1; q += 2) wd_line(BP(q * 4.6f * wdt, -1.6f), BP(q * 5.6f * wdt, -5.6f), 1.0f * s, PAL_WHITE);     /* [appeal] the straps */
            /* [fix] the frill is a scalloped hem in one colour that peeks out from behind the apron's edge (outlined
             * circles in front of it read as beads) */
            if (lod >= 1) for (int q = -2; q <= 2; q++) bn(LX(q * 2.45f * wdt, bodyy + 6.9f * sq), LY(q * 2.45f * wdt, bodyy + 6.9f * sq), 1.35f * s, 1.05f * s, 0, PAL_PAINT(PAINT_ROSE, 2));
            wd_quad(BP(-5.2f * wdt, -2), BP(5.2f * wdt, -2), BP(6 * wdt, 7), BP(-6 * wdt, 7), PAL_WHITE, PAL_PAINT(PAINT_ROSE, 1)); bn(BP(0, 3), 2.2f * s, 1.5f * s, 0, PAL_PAINT(PAINT_ROSE, 2));
            if (lod >= 2) {                                    /* [fix] a floury paw print, only where it can read as one: a pad and three toes */
                bn(BP(-2.6f, 0.9f), 1.05f * s, 0.8f * s * sq, 0, PAL_GRAY_L);
                for (int q = -1; q <= 1; q++) bn(BP(-2.6f + q * 1.05f, -0.45f + 0.25f * (q != 0)), 0.42f * s, 0.48f * s * sq, 0, PAL_GRAY_L);
            }
        }
        if (XF & RX_COLLAR) {
            wd_rect(LX(-2 + turn, bodyy - 7.6f * sq) , LY(0, bodyy - 7.6f * sq), 4 * s, 2 * s, PAL_WHITE, INK); for (int q = 0; q < 3; q++) bn(BP(turn, -3 + q * 3), 0.6f * s, 0.6f * s, 0, ac);
            bl(BP(turn * 0.9f, -2.3f), 2.5f * s, 0.95f * s, p->lean, PAL_WHITE, 0);           /* [appeal] the white collar, where it can be seen: under the chin */
            if (lod >= 1) wd_line(BP(turn * 0.9f, 0.4f), BP(turn * 0.9f, 6.6f), 0.3f * s, INK);           /* the front seam of the cassock */
        }
        if (XF & RX_SCRUBS) {                                   /* [appeal] a V neck, a chest pocket with a pen */
            wd_tri(BP(turn - 2.6f, -3.2f), BP(turn + 2.6f, -3.2f), BP(turn, 0.2f), fur);
            if (lod >= 1) { wd_line(BP(turn - 2.6f, -3.0f), BP(turn, 0.3f), 0.45f * s, wd_lt(of)); wd_line(BP(turn + 2.6f, -3.0f), BP(turn, 0.3f), 0.45f * s, wd_lt(of));
                            wd_rect(LX(turn + 2.4f, bodyy + 1.2f * sq), LY(turn + 2.4f, bodyy + 1.2f * sq), 2.6f * s, 2.4f * s, wd_lt(of), wd_dk(of)); wd_line(BP(turn + 4.2f, -0.2f), BP(turn + 4.2f, 1.8f), 0.5f * s, ac); }
        }
        if (XF & RX_STETHO) { wd_line(BP(-3, -6.5f), BP(-1, 1), 0.5f * s, PAL_GRAY); wd_line(BP(3, -6.5f), BP(1, 1), 0.5f * s, PAL_GRAY); bl(BP(0, 2), 1.3f * s, 1.3f * s, 0, PAL_GRAY_L, 0); if (lod >= 1) bn(BP(-0.3f, 1.7f), 0.5f * s, 0.5f * s, 0, PAL_WHITE); }
        if (XF & RX_SASH) {
            wd_line(BP(-5.5f * wdt, -5.5f), BP(5.5f * wdt, 5.5f), 2 * s, ac);
            if (lod >= 1) { wd_blob_ol(BP(1.3f, 1.3f), 1.5f * s, 1.5f * s, 0, PAL_UI_GOLD, INK, WB_OUT); bn(BP(1.3f, 1.3f), 0.6f * s, 0.6f * s, 0, PAL_WHITE); }   /* [appeal] the patrol badge */
        }
        if (XF & RX_SATCHEL) {
            wd_line(BP(-6 * wdt, -6.5f), BP(5 * wdt, 4), 0.8f * s, PAL_PAINT(PAINT_CHOCOLATE, 1)); bl(BP(5.5f * wdt, 5), 2.8f * s, 2.3f * s, 0, PAL_PAINT(PAINT_CARAMEL, 1), 0);
            if (lod >= 1) { bn(BP(5.5f * wdt, 4.1f), 2.7f * s, 1.2f * s, 0, PAL_PAINT(PAINT_CARAMEL, 0)); bn(BP(5.5f * wdt, 5.3f), 0.55f * s, 0.55f * s, 0, PAL_PAINT(PAINT_LEMON, 2)); }   /* [appeal] the flap and its clasp */
        }
        if (XF & RX_BOW) { for (int q = -1; q <= 1; q += 2) wd_tri(BP(turn, -6.6f), BP(turn + q * 3.2f, -8.4f), BP(turn + q * 3.2f, -4.8f), ac); bn(BP(turn, -6.6f), 0.9f * s, 0.9f * s, 0, wd_dk(ac));
            for (int q = -1; q <= 1; q += 2) { wd_tri(BP(turn, -1.9f), BP(turn + q * 3.3f, -3.3f), BP(turn + q * 3.3f, -0.5f), ac); if (lod >= 1) wd_line(BP(turn + q * 3.3f, -3.3f), BP(turn + q * 3.3f, -0.5f), 0.01f, wd_dk(ac)); }   /* [appeal] the bow tie, where it can be seen */
            bn(BP(turn, -1.9f), 0.9f * s, 0.9f * s, 0, wd_dk(ac)); }
        if (XF & RX_SCARF) { wd_line(BP(-5, -6.4f), BP(5, -6.4f), 2.2f * s, ac); limb(BP(3.5f, -6), BP(4.5f + d->tail * 4, -1), 1.2f * s, ac);
            if (lod >= 1) wd_line(BP(4.2f + d->tail * 3, -2.4f), BP(5.3f + d->tail * 4, -2.0f), 0.4f * s, wd_dk(ac)); }           /* [appeal] a stripe at its end */
        if (XF & RX_PATCH) { wd_rect(LX(1.5f, bodyy + 0.5f), LY(1.5f, bodyy + 0.5f), 3.4f * s, 3.2f * s, ac, wd_dk(ac));
            if (lod >= 2) for (int q = 0; q < 3; q++) wd_line(LX(2.1f + q * 1.1f, bodyy + 0.1f), LY(2.1f + q * 1.1f, bodyy + 0.1f), LX(2.1f + q * 1.1f, bodyy + 0.9f), LY(2.1f + q * 1.1f, bodyy + 0.9f), 0.01f, wd_dk(ac)); }   /* [fix] stitches: short ticks across the edge, in a big close-up only */
        if (mascot) {
            bn(BP(0, 0.5f), 3.6f * s, 3.6f * s, 0, PAL_WHITE); wd_text(LX(-2.5f, bodyy - 2.6f), LY(-2.5f, bodyy - 2.6f), "M", 0.95f * s, ac, 0);
            if (lod >= 1) { wd_line(BP(0, 4.3f), BP(0, 6.9f), 0.3f * s, wd_dk(of)); wd_rect(LX(-0.5f, bodyy + 4.3f * sq), LY(-0.5f, bodyy + 4.3f * sq), 1.0f * s, 1.3f * s, PAL_GRAY_L, PAL_GRAY_D); }   /* [appeal] the zip of the suit */
        }
        if (furry && lod >= 1 && !(XF & (RX_JACKET | RX_COLLAR | RX_BOW | RX_SCARF | RX_SASH | RX_SCRUBS)))      /* [appeal] a tuft of chest fur over the collar of the outfit */
            for (int q = -1; q <= 1; q++) wd_tri(BP(turn + q * 1.5f - 1.0f, -3.2f), BP(turn + q * 1.5f + 1.0f, -3.2f), BP(turn + q * 1.7f, q ? -1.0f : -0.2f), fur);
    }
    /* head */
    float hdx = p->head_dx + d->head * 5 + hturn * 0.8f - hips * 0.45f;   /* [mechanics] the head leads a turn, and stays over the feet */
    float hx = LX(hdx, heady), hy = LY(hdx, heady);
    float ha = p->lean * 0.45f + p->head_tilt + d->head * 0.4f, ch = cosf(ha), sh_ = sinf(ha);
    float hs = s * hsz;
    rig_head_x = hx; rig_head_y = hy; rig_top_y = hy - 9 * hs;
    float tip = mascot ? 0 : clampf(p->head_pitch, -1, 1);       /* [mechanics] the head tips: the face goes up the ball, what sits on top goes with it, the ears sink behind */
#define HX(fx, fyy) (hx + ((fx) * ch - (fyy) * sh_) * hs)
#define HY(fx, fyy) (hy + ((fx) * sh_ + (fyy) * ch) * hs)
    float hrx = (kind == SK_SHEEP ? 7.8f : 10.0f) * hs * (0.5f + 0.5f * wdt), hry = (kind == SK_SHEEP ? 7.2f : 9.0f) * hs * (0.6f + 0.4f * sq);
    /* [appeal] the head lays a soft shadow on the chest (a hard one on the plastic of the suit) */
    if (lod >= 1) shade_in(ell_w(hx + 0.7f * hs, hy + 2.4f * hs, hrx * 0.9f, hry * 0.92f, ha), &bodyE, mascot ? 0 : 1);
    float ed = d->ear, el = d->lift;
    if (kind == SK_BUNNY || (kind == SK_MASCOT)) {
        for (int q = -1; q <= 1; q += 2) {
            float droop = (1 - clampf(p->ears, -0.3f, 1.2f)) * 1.15f, sway = mascot ? 0 : 0.04f * sinf(t * 0.11f + q);
            float a0 = -PI / 2 + q * (0.17f + droop * 0.55f + clampf(el, -0.5f, 0.9f) * 0.35f) + ha + ed * 0.55f + sway;
            float a1 = a0 + q * droop * 0.9f + ed * 0.75f + q * clampf(el, -0.5f, 0.9f) * 0.3f;
            if (p->ear_one[q > 0] != 0) { a0 += p->ear_one[q > 0] * 0.7f; a1 += p->ear_one[q > 0] * 1.5f; }   /* this ear only */
            float earx = q * 3.3f * face_s + hturn*0.55f*facew;
            float bx0 = HX(earx, -5.8f - 1.7f * tip), by0 = HY(earx, -5.8f - 1.7f * tip);
            float L = mascot ? 5.0f : 6.6f * (1 + 0.12f * tip);
            float mx = bx0 + cosf(a0) * L * hs, my = by0 + sinf(a0) * L * hs;
            float ex = mx + cosf(a1) * L * hs, ey = my + sinf(a1) * L * hs;
            /* [mechanics] start: smear. When the ear tip whips, the ear of the drawing before and one
             * between stay behind it as flat copies */
            if (d->sm > 0) {
                float b0, b1; ear_angles(q, droop, el + d->sm_lift, ed + d->sm_ear, ha, sway, &b0, &b1);
                float tx = bx0 + (cosf(b0) + cosf(b1)) * L * hs, ty = by0 + (sinf(b0) + sinf(b1)) * L * hs;
                if (sqrtf((tx - ex) * (tx - ex) + (ty - ey) * (ty - ey)) * d->sm > 3.0f * hs)
                    for (int g = 0; g < 2; g++) {
                        float w = g * 0.5f, c0 = b0 + (a0 - b0) * w, c1 = b1 + (a1 - b1) * w;
                        float gx = bx0 + cosf(c0) * L * hs, gy_ = by0 + sinf(c0) * L * hs;
                        limb_flat(bx0, by0, gx, gy_, 2.6f * hs, furd); limb_flat(gx, gy_, gx + cosf(c1) * L * hs, gy_ + sinf(c1) * L * hs, 2.4f * hs, furd);
                    }
            }
            /* [mechanics] end */
            limb(bx0, by0, mx, my, 2.7f * hs, fur); limb(mx, my, ex, ey, 2.5f * hs, fur);
            if (!g_sil && !mascot) { wd_line(bx0 + (mx - bx0) * 0.3f, by0 + (my - by0) * 0.3f, mx, my, 1.3f * hs, PAL_PAINT(PAINT_ROSE, 2)); wd_line(mx, my, mx + (ex - mx) * 0.7f, my + (ey - my) * 0.7f, 1.2f * hs, PAL_PAINT(PAINT_ROSE, 2)); }
            if (!g_sil && mascot && lod >= 1) wd_line(bx0 + (mx - bx0) * 0.5f, by0 + (my - by0) * 0.5f, mx + (ex - mx) * 0.6f, my + (ey - my) * 0.6f, 0.01f, PAL_GRAY_L);   /* [appeal] a seam */
        }
    } else if (kind == SK_BEAR || kind == SK_PLUSH) {
        for (int q = -1; q <= 1; q += 2) {
            float ex = q * 7.4f + ed * 2.5f, ey = -7.4f - fabsf(el) * 1.0f - 1.8f * tip;
            if (kind == SK_PLUSH && q > 0) { limb(HX(5.5f, -6.5f), HY(5.5f, -6.5f), HX(9.5f + ed * 6, -1.5f + el * 3), HY(9.5f + ed * 6, -1.5f + el * 3), 2.2f * hs, furd); continue; }
            bl(HX(ex, ey), HY(ex, ey), 3.4f * hs, 3.4f * hs, 0, fur, 0);
            if (!g_sil) bn(HX(ex, ey), HY(ex, ey), 1.5f * hs, 1.5f * hs, 0, furd);
        }
    } else if (kind == SK_CAT) {
        for (int q = -1; q <= 1; q += 2) {
            float ex = q * 6.2f + ed * 2, eb = -1.5f * tip;
            wd_tri(HX(ex - 3.2f, -5.5f + eb), HY(ex - 3.2f, -5.5f + eb), HX(ex + 3.2f, -5.5f + eb), HY(ex + 3.2f, -5.5f + eb), HX(ex + q * 1.4f, -12.5f + eb), HY(ex + q * 1.4f, -12.5f + eb), C(INK));
            wd_tri(HX(ex - 2.2f, -5.5f + eb), HY(ex - 2.2f, -5.5f + eb), HX(ex + 2.2f, -5.5f + eb), HY(ex + 2.2f, -5.5f + eb), HX(ex + q * 1.2f, -11.0f + eb), HY(ex + q * 1.2f, -11.0f + eb), C(fur));
            if (!g_sil && lod >= 1) wd_tri(HX(ex - 1.0f, -6.0f + eb), HY(ex - 1.0f, -6.0f + eb), HX(ex + 1.2f, -6.0f + eb), HY(ex + 1.2f, -6.0f + eb), HX(ex + q * 0.9f, -9.6f + eb), HY(ex + q * 0.9f, -9.6f + eb), PAL_PAINT(PAINT_ROSE, 2));   /* [appeal] the inside of the ear */
        }
    } else if (kind == SK_IMP) {
        for (int q = -1; q <= 1; q += 2)
            wd_tri(HX(q * 3.0f, -7.0f), HY(q * 3.0f, -7.0f), HX(q * 6.8f, -6.0f), HY(q * 6.8f, -6.0f), HX(q * 7.4f, -13.0f), HY(q * 7.4f, -13.0f), C(fur));
    } else if (kind == SK_SHEEP) {
        for (int q = -1; q <= 1; q += 2) {
            bl(HX(q * 8.4f, 1 + fabsf(ed) * 2), HY(q * 8.4f, 1 + fabsf(ed) * 2), 3.4f * hs, 1.8f * hs, q * 0.5f + ed, PAL_SKIN(SKIN_PEACH, 2), 0);
            if (XF & RX_HORNS) { bl(HX(q * 6, -5), HY(q * 6, -5), 2.2f * hs, 2.2f * hs, 0, PAL_PAINT(PAINT_CARAMEL, 2), 0); bn(HX(q * 6, -5), HY(q * 6, -5), 0.9f * hs, 0.9f * hs, 0, PAL_PAINT(PAINT_CARAMEL, 1)); }
        }
    } else if (kind == SK_FROG) {
        for (int q = -1; q <= 1; q += 2) bl(HX(q * 4.6f, -7.2f - 0.7f * tip), HY(q * 4.6f, -7.2f - 0.7f * tip), 3.6f * hs, 3.4f * hs, 0, fur, 0);
    }
    uint8_t facec = kind == SK_SHEEP ? PAL_SKIN(SKIN_PEACH, 2) : fur;
    /* [appeal] tufts of fur stand out from the cheeks (the head is drawn over their roots) */
    if (furry && lod >= 1 && !g_sil) for (int q = -1; q <= 1; q += 2) {
        for (int j = 0; j < 3; j++) {                 /* three short locks along the edge of the cheek */
            float a0 = 0.18f + j * 0.2f, a1 = a0 + 0.2f, am = a0 + 0.17f, rr = 10.9f - 0.25f * j;
            spike(HX(q * 9.2f * cosf(a0), 8.3f * sinf(a0)), HY(q * 9.2f * cosf(a0), 8.3f * sinf(a0)), HX(q * 9.2f * cosf(a1), 8.3f * sinf(a1)), HY(q * 9.2f * cosf(a1), 8.3f * sinf(a1)),
                  HX(q * rr * cosf(am), rr * 0.92f * sinf(am)), HY(q * rr * cosf(am), rr * 0.92f * sinf(am)), fur);
        }
    }
    bl(hx, hy, hrx, hry, ha, facec, mascot && lod >= 1 ? 0 : WB_SHADE);
    if (g_sil) {   /* a silhouette keeps only its eyes */
        if (k->accent) for (int q = -1; q <= 1; q += 2) wd_blob_ol(HX(q * 3.6f + hturn * 1.8f, -0.5f), HY(q * 3.6f + hturn * 1.8f, -0.5f), 1.2f * hs, p->blink > 0.5f ? 0.3f * hs : 1.3f * hs, 0, k->accent, k->accent, 0);
        if (far_arm != 0) ARM(0);
        if (far_arm != 1) ARM(1);
        g_sil = 0; return;
    }
    Ell headE = ell_w(hx, hy, hrx, hry, ha);
    if (mascot && lod >= 1) {      /* [appeal] moulded plastic: flat white, one hard shadow, one hard glint, a seam */
        Ell lit = ell_w(hx - 1.6f * hs, hy - 1.8f * hs, hrx, hry, ha);
        ELL_LOOP(headE, 0) { float X = x + 0.5f, Y = y + 0.5f; if (ell_d(&headE, X, Y, -1.0f) <= 1 && ell_d(&lit, X, Y, 0) > 1 && tk_fb[y][x] == PAL_WHITE) tk_fb[y][x] = PAL_GRAY_L; }
        wd_line(HX(0, -8.6f), HY(0, -8.6f), HX(0, -4.6f), HY(0, -4.6f), 0.01f, PAL_GRAY);
    }
    if (kind == SK_SHEEP) for (int q = 0; q < 7; q++) wd_blob_ol(HX(-6 + q * 2, -6 - (q % 2) * 1.2f), HY(-6 + q * 2, -6 - (q % 2) * 1.2f), 2.4f * hs, 2.2f * hs, 0, q & 1 ? PAL_PAINT(PAINT_BONE, 2) : PAL_WHITE, PAL_PAINT(PAINT_BONE, 0), WB_OUT);
    if (tip != 0) { hx -= 1.5f * tip * sh_ * hs; hy += 1.5f * tip * ch * hs; }      /* [mechanics] from here on: what sits on the head, 1.5 up at most; the face adds its own below */
    if (XF & RX_BUN) { bl(HX(0, -8.2f), HY(0, -8.2f), 3.2f * hs, 2.6f * hs, 0, ac, 0); bl(HX(0, -4.2f), HY(0, -4.2f), 7.8f * hs, 3.0f * hs, ha, ac, 0);
        if (lod >= 1) bn(HX(-1.0f, -9.0f), HY(-1.0f, -9.0f), 1.0f * hs, 0.7f * hs, 0, wd_lt(ac)); }   /* [appeal] a shine on the bun */
    if (XF & RX_CAP) { bl(HX(0, -7.0f), HY(0, -7.0f), 7.0f * hs, 3.4f * hs, ha, ac, WB_SHADE); wd_line(HX(2, -5.2f), HY(2, -5.2f), HX(10.5f * htdir, -4.6f), HY(10.5f * htdir, -4.6f), 1.5f * hs, wd_dk(ac)); }
    /* [appeal] start: what sits on a head */
    if (XF & RX_SPOTS) {
        if (kind == SK_CAT) { if (lod >= 1) for (int q = -1; q <= 1; q++) wd_line(HX(q * 2.0f, -8.0f - 1.5f * tip), HY(q * 2.0f, -8.0f - 1.5f * tip), HX(q * 1.7f, -5.8f + fabsf((float)q) * 0.6f), HY(q * 1.7f, -5.8f + fabsf((float)q) * 0.6f), 0.7f * hs, furd); }     /* a tabby's stripes */
        else if (kind == SK_FROG) {     /* [fix] a frog's eyes sit on top of his head: his spots go on the cheeks, off the face */
            bn(HX(-7.3f, -1.6f), HY(-7.3f, -1.6f), 1.5f * hs, 1.15f * hs, ha, furd); bn(HX(7.5f, 0.6f), HY(7.5f, 0.6f), 1.05f * hs, 0.85f * hs, ha, furd);
            if (lod >= 1) bn(HX(-6.1f, 2.9f), HY(-6.1f, 2.9f), 0.75f * hs, 0.55f * hs, ha, furd); }
        else { bn(HX(-5.2f, -5.0f), HY(-5.2f, -5.0f), 1.6f * hs, 1.2f * hs, ha, furd); bn(HX(5.6f, -3.6f), HY(5.6f, -3.6f), 1.1f * hs, 0.9f * hs, ha, furd); if (lod >= 1) bn(HX(-2.8f, -6.8f), HY(-2.8f, -6.8f), 0.8f * hs, 0.6f * hs, ha, furd); }
    }
    if (XF & RX_MASK) bn(HX(-3.8f + hturn * 1.5f, -0.8f + 1.2f * tip), HY(-3.8f + hturn * 1.5f, -0.8f + 1.2f * tip), 3.3f * hs, 3.4f * hs, ha, furd);
    if (XF & RX_TOWEL) {           /* [fix] small and high, in the dip between the eye bumps: clear of the eyes at every size */
        bl(HX(0, -10.6f), HY(0, -10.6f), 2.6f * hs, 1.3f * hs, ha, PAL_WHITE, 0);
        wd_line(HX(-1.6f, -10.6f), HY(-1.6f, -10.6f), HX(1.6f, -10.6f), HY(1.6f, -10.6f), 0.45f * hs, ac); }
    if ((XF & RX_TUFT) && lod >= 1)    /* [fix] only where there are pixels for it: in fur colour, inked only in a big close-up (far away it read as a black scribble) */
        for (int q = -1; q <= 1; q++) {
            float ax_ = q * 1.5f - 1.1f, bx_ = q * 1.5f + 1.1f, tx_ = q * 2.4f + 0.6f, ty_ = -11.2f + fabsf((float)q) * 1.0f;
            if (lod >= 2) spike(HX(ax_, -8.3f), HY(ax_, -8.3f), HX(bx_, -8.3f), HY(bx_, -8.3f), HX(tx_, ty_), HY(tx_, ty_), fur);
            else wd_tri(HX(ax_, -8.3f), HY(ax_, -8.3f), HX(bx_, -8.3f), HY(bx_, -8.3f), HX(tx_, ty_), HY(tx_, ty_), fur);
        }
    if (XF & RX_PARTYHAT) { spike(HX(-3.4f, -7.6f), HY(-3.4f, -7.6f), HX(3.0f, -8.2f), HY(3.0f, -8.2f), HX(1.2f, -15.5f), HY(1.2f, -15.5f), ac); bl(HX(1.2f, -15.5f), HY(1.2f, -15.5f), 1.1f * hs, 1.1f * hs, 0, PAL_WHITE, 0); if (lod >= 1) wd_line(HX(-1.8f, -10.4f), HY(-1.8f, -10.4f), HX(2.4f, -11.0f), HY(2.4f, -11.0f), 0.6f * hs, PAL_WHITE); }
    if (XF & RX_FLOWER) { for (int q = 0; q < 5; q++) bn(HX(5.6f + 1.5f * cosf(q * 1.257f), -7.0f + 1.5f * sinf(q * 1.257f)), HY(5.6f + 1.5f * cosf(q * 1.257f), -7.0f + 1.5f * sinf(q * 1.257f)), 1.1f * hs, 1.1f * hs, 0, ac); bn(HX(5.6f, -7.0f), HY(5.6f, -7.0f), 0.9f * hs, 0.9f * hs, 0, PAL_PAINT(PAINT_LEMON, 2)); }
    if (XF & RX_BERET) { bl(HX(-1.0f, -8.0f), HY(-1.0f, -8.0f), 6.6f * hs, 2.6f * hs, ha - 0.18f, ac, WB_SHADE); bl(HX(-0.6f, -10.6f), HY(-0.6f, -10.6f), 0.8f * hs, 0.8f * hs, 0, wd_dk(ac), 0); }
    /* [appeal] end */
    if (kind == SK_PLUSH) for (int q = 0; q < 5; q++) wd_line(HX(0.2f, -8.5f + q * 3.4f), HY(0.2f, -8.5f + q * 3.4f), HX(0.2f, -7.0f + q * 3.4f), HY(0.2f, -7.0f + q * 3.4f), 0.4f * hs, furd);
    if ((XF & RX_PATCH) && kind == SK_PLUSH) { wd_rect(HX(-8.5f, -6.5f), HY(-8.5f, -6.5f), 4.4f * hs, 4.0f * hs, ac, wd_dk(ac));
        if (lod >= 2) {                /* [fix] stitches: short ticks across the bottom and the inner edge, in the patch's own darker colour (ink ones read as eyelashes) */
            for (int q = 0; q < 4; q++) wd_line(HX(-7.9f + q * 1.1f, -2.9f), HY(-7.9f + q * 1.1f, -2.9f), HX(-7.9f + q * 1.1f, -2.1f), HY(-7.9f + q * 1.1f, -2.1f), 0.01f, wd_dk(ac));
            for (int q = 0; q < 3; q++) wd_line(HX(-4.5f, -5.9f + q * 1.1f), HY(-4.5f, -5.9f + q * 1.1f), HX(-3.7f, -5.9f + q * 1.1f), HY(-3.7f, -5.9f + q * 1.1f), 0.01f, wd_dk(ac)); } }
    /* face */
    if (tip != 0) { float d = kind == SK_FROG ? -0.4f : 1.3f; hx -= d * tip * sh_ * hs; hy += d * tip * ch * hs; }
    float fxo = hturn * (1.9f+1.25f*facew);                                             /* [mechanics] the face goes with the head's turn */
    float eyy = kind == SK_FROG ? -7.4f : -0.6f, esp = kind == SK_FROG ? 4.6f : kind == SK_SHEEP ? 3.0f : 3.8f;
    esp *= face_s;
    float ebig = kind == SK_BUNNY ? 1.35f : kind == SK_FROG ? 1.15f : kind == SK_SHEEP ? 0.75f : 1.0f;
    int eyes = mascot ? EY_DOT : p->eyes;
    /* [fix] canon: only Kevin's third eye blinks. With RX_EYE3 a blink (a shot's, act_idle's or the head-turn one)
     * closes the third eye and leaves the other two open */
    float blink2 = (XF & RX_EYE3) ? 0 : p->blink;
    float mo = c01(p->mouth);
    int ms = mascot ? MO_GRIN : p->mshape;
    /* [appeal] start: what the pose asks of the eyes, as numbers. The new looks are built from them */
    float lid = c01(p->lid), lidlo = c01(p->lidlo), pupil = clampf(p->pupil, -1, 1), tears = c01(p->tears), scowl = clampf(p->scowl, -1, 1), slant = 0;
    float sm = clampf(p->smile, -1, 1);
    int hl = lod >= 1 ? 2 : 1;
    switch (eyes) {
    case EY_SLEEPY: eyes = EY_DOT; lid = fmaxf(lid, 0.42f); break;
    case EY_SMUG: eyes = EY_DOT; lid = fmaxf(lid, 0.36f); lidlo = fmaxf(lidlo, 0.32f); break;
    case EY_SHOCK: eyes = EY_WIDE; pupil = fminf(pupil, -0.8f); break;
    case EY_SPARKLE: eyes = EY_STAR; pupil = fmaxf(pupil, 0.6f); break;
    case EY_TEARY: eyes = EY_DOT; tears = fmaxf(tears, 0.45f); pupil = fmaxf(pupil, 0.4f); break;
    default: break;
    }
    if (mascot) { lid = lidlo = pupil = tears = scowl = sm = 0; }
    if (eyes == EY_ANGRY && lod >= 1) scowl = fmaxf(scowl, 0.7f);
    if (eyes == EY_STAR) hl = 3;
    if (scowl > 0) slant = 0.9f * scowl; else if (scowl < 0) slant = 0.5f * scowl;
    /* a smiling mouth pushes the lower lids up (only where there are pixels to show it) */
    if (lod >= 1 && !mascot && eyes != EY_WIDE && scowl == 0)     /* [fix] MO_OPEN is a neutral open mouth (a shout, a gasp): it adds no smile to the eyes */
        lidlo = fmaxf(lidlo, sm > 0 ? 0.3f * sm : ms == MO_GRIN ? 0.24f : (ms == MO_SMILE && mo > 0.12f) ? 0.18f : 0);
    int newface = lod >= 1 || lid > 0.02f || lidlo > 0.02f || pupil != 0 || tears > 0.02f || scowl != 0;
    uint8_t lidc = lod >= 1 ? wd_dk(facec) : 0;
    uint8_t iris = k->iris ? k->iris : kind == SK_CAT ? PAL_PAINT(PAINT_TEAL, 0) : kind == SK_FROG ? PAL_PAINT(PAINT_LIME, 0) : kind == SK_GHOUL ? PAL_PAINT(PAINT_GRAPE, 0) : PAL_PAINT(PAINT_CHOCOLATE, 1);
    /* [appeal] end */
    if (kind != SK_GHOUL && kind != SK_FROG && kind != SK_SHEEP && !mascot)
        bn(HX(fxo, 2.5f), HY(fxo, 2.5f), 3.1f * hs, 2.3f * hs, ha, (kind == SK_BUNNY || fur == PAL_WHITE) ? PAL_WHITE : PAL_PAINT(PAINT_BONE, 2));
    if (kind == SK_GHOUL && lod >= 1) for (int q = -1; q <= 1; q += 2) arc3(HX(q * esp + fxo * 0.8f - 1.6f, eyy + 2.3f), HY(q * esp + fxo * 0.8f - 1.6f, eyy + 2.3f), HX(q * esp + fxo * 0.8f, eyy + 3.0f), HY(q * esp + fxo * 0.8f, eyy + 3.0f), HX(q * esp + fxo * 0.8f + 1.6f, eyy + 2.3f), HY(q * esp + fxo * 0.8f + 1.6f, eyy + 2.3f), 0.45f * hs, furd);   /* [appeal] a ghoul's tired eyes */
    if (XF & RX_GLASSES) {
        for (int q = 0; q < 2; q++) { rig_lens_x[q] = HX((q ? esp : -esp) + fxo * 0.8f, eyy); rig_lens_y[q] = HY((q ? esp : -esp) + fxo * 0.8f, eyy); } rig_lens_r = 2.4f * hs;
        for (int q = -1; q <= 1; q += 2) wd_blob_ol(HX(q * esp + fxo * 0.8f, eyy), HY(q * esp + fxo * 0.8f, eyy), 2.4f * hs, 2.2f * hs, 0, PAL_PAINT(PAINT_SKY, 2), PAL_PAINT(PAINT_CARAMEL, 0), WB_OUT);
        if (lod >= 1) { wd_line(HX(fxo * 0.8f - esp + 2.4f, eyy - 0.2f), HY(fxo * 0.8f - esp + 2.4f, eyy - 0.2f), HX(fxo * 0.8f + esp - 2.4f, eyy - 0.2f), HY(fxo * 0.8f + esp - 2.4f, eyy - 0.2f), 0.4f * hs, PAL_PAINT(PAINT_CARAMEL, 0));      /* [appeal] the bridge, a glint on each lens */
                        for (int q = -1; q <= 1; q += 2) wd_line(HX(q * esp + fxo * 0.8f - 1.5f, eyy - 0.5f), HY(q * esp + fxo * 0.8f - 1.5f, eyy - 0.5f), HX(q * esp + fxo * 0.8f - 0.5f, eyy - 1.5f), HY(q * esp + fxo * 0.8f - 0.5f, eyy - 1.5f), 0.35f * hs, PAL_WHITE); }
    }
    for (int q = -1; q <= 1; q += 2) {
        /* The eye toward the turned-away edge is the foreshortened one.
         * Blend continuously through frontal views; don't swap the whole face. */
        float near = (q * htdir > 0) ? 1.0f-0.44f*project : 1.0f-0.22f*hat_*(1-facew);
        float ex = q * esp + fxo * (kind == SK_FROG ? 0.3f : 0.8f) + (mascot ? 0 : p->look_x * 0.5f), ey = eyy + (mascot ? 0 : p->look_y * 0.4f);
        /* Same gaze for both eyes; far eye height stays natural. */
        float X = HX(ex, ey), Y = HY(ex, ey), r = hs * ebig;
        float bv = clampf(p->brow + (q < 0 ? p->browL : p->browR), -1.5f, 1.5f);
        int button = (XF & RX_BUTTON) && q < 0;
        float eyetop = eyes == EY_WIDE ? 2.7f * ebig : 1.85f * ebig;
        if (!mascot && (blink2 > 0.5f || eyes == EY_SQUINT || lid > 0.94f)) {
            if (eyes == EY_SQUINT) { wd_line(HX(ex - q * 1.4f, ey - 1), HY(ex - q * 1.4f, ey - 1), HX(ex + q * 0.9f, ey), HY(ex + q * 0.9f, ey), 0.6f * hs, INK); wd_line(HX(ex + q * 0.9f, ey), HY(ex + q * 0.9f, ey), HX(ex - q * 1.4f, ey + 1), HY(ex - q * 1.4f, ey + 1), 0.6f * hs, INK); }
            else if (lod >= 1) arc3(HX(ex - 1.6f * ebig, ey + 0.1f), HY(ex - 1.6f * ebig, ey + 0.1f), HX(ex, ey + 0.9f), HY(ex, ey + 0.9f), HX(ex + 1.6f * ebig, ey + 0.1f), HY(ex + 1.6f * ebig, ey + 0.1f), 0.6f * hs, INK);     /* [appeal] a shut lid is a curve */
            else wd_line(HX(ex - 1.5f * ebig, ey), HY(ex - 1.5f * ebig, ey), HX(ex + 1.5f * ebig, ey), HY(ex + 1.5f * ebig, ey), 0.6f * hs, INK);
            if (lod >= 1 && eyes != EY_SQUINT) goto brows;       /* [appeal] close up the brows stay through a blink */
            continue;
        }
        switch (eyes) {
        case EY_HAPPY: arc3(HX(ex - 1.5f * ebig, ey + 0.7f), HY(ex - 1.5f * ebig, ey + 0.7f), HX(ex, ey - 0.9f), HY(ex, ey - 0.9f), HX(ex + 1.5f * ebig, ey + 0.7f), HY(ex + 1.5f * ebig, ey + 0.7f), 0.65f * hs, INK); break;
        case EY_CLOSED: arc3(HX(ex - 1.5f * ebig, ey - 0.4f), HY(ex - 1.5f * ebig, ey - 0.4f), HX(ex, ey + 0.7f), HY(ex, ey + 0.7f), HX(ex + 1.5f * ebig, ey - 0.4f), HY(ex + 1.5f * ebig, ey - 0.4f), 0.6f * hs, INK); break;
        case EY_WIDE:
            if (newface) { EyeP E = { lid, lidlo, slant, p->look_x, p->look_y, 0.56f * (1 + 0.45f * pupil), fminf(2 * tears, 1), PAL_WHITE, iris, lidc, 0, hl, q }; eye_px(X, Y, 2.3f * r * near, 2.7f * r, ha, &E); }
            else { wd_blob_ol(X, Y, 2.3f * r * near, 2.7f * r, 0, PAL_WHITE, INK, WB_OUT); bn(HX(ex + p->look_x * 0.6f, ey + p->look_y * 0.6f), HY(ex + p->look_x * 0.6f, ey + p->look_y * 0.6f), 0.9f * r, 1.0f * r, 0, INK); }
            break;
        case EY_HEART: bn(HX(ex - 0.8f, ey - 0.5f), HY(ex - 0.8f, ey - 0.5f), 1.1f * r, 1.1f * r, 0, PAL_UI_RED); bn(HX(ex + 0.8f, ey - 0.5f), HY(ex + 0.8f, ey - 0.5f), 1.1f * r, 1.1f * r, 0, PAL_UI_RED);
                       wd_tri(HX(ex - 1.8f, ey), HY(ex - 1.8f, ey), HX(ex + 1.8f, ey), HY(ex + 1.8f, ey), HX(ex, ey + 2.2f), HY(ex, ey + 2.2f), PAL_UI_RED);
                       if (lod >= 1) { bn(HX(ex - 0.9f, ey - 0.8f), HY(ex - 0.9f, ey - 0.8f), 0.4f * r, 0.4f * r, 0, PAL_WHITE); }
                       break;
        case EY_DIZZY: wd_blob_ol(X, Y, 1.9f * r, 1.9f * r, 0, PAL_WHITE, INK, WB_OUT); bn(HX(ex + 0.8f * cosf(t * 0.6f), ey + 0.8f * sinf(t * 0.6f)), HY(ex + 0.8f * cosf(t * 0.6f), ey + 0.8f * sinf(t * 0.6f)), 0.6f * r, 0.6f * r, 0, INK); break;
        default:
            if (button) {                                        /* [appeal] a sewn-on button: it does not look anywhere */
                wd_blob_ol(HX(q * esp + fxo * 0.8f, eyy), HY(q * esp + fxo * 0.8f, eyy), 1.75f * r, 1.75f * r, 0, ac, INK, WB_OUT);
                if (lod >= 1) { wd_blob_ol(HX(q * esp + fxo * 0.8f, eyy), HY(q * esp + fxo * 0.8f, eyy), 1.1f * r, 1.1f * r, 0, wd_dk(ac), wd_dk(ac), 0); for (int h = -1; h <= 1; h += 2) bn(HX(q * esp + fxo * 0.8f + h * 0.5f, eyy), HY(q * esp + fxo * 0.8f + h * 0.5f, eyy), 0.3f * r, 0.3f * r, 0, INK); }
                else bn(HX(q * esp + fxo * 0.8f, eyy), HY(q * esp + fxo * 0.8f, eyy), 0.6f * r, 0.6f * r, 0, INK);
            } else if (mascot) {                                 /* dead plastic: flat black, no light in it; close up, a moulded rim */
                if (lod >= 1) wd_blob_ol(X, Y, 1.5f * r * 1.2f + 0.45f * hs, 1.85f * r * 1.5f + 0.45f * hs, 0, PAL_GRAY_L, PAL_GRAY_L, 0);
                bn(X, Y, 1.5f * r * near * 1.2f, 1.85f * r * 1.5f, 0, INK);
            } else if (newface) {
                float ps = 1 + 0.22f * pupil;
                EyeP E = { lid, lidlo, slant, 0, 0, 0, fminf(2 * tears, 1), INK, iris, lidc, 1, hl, q };
                eye_px(X, Y, 1.5f * r * near * ps, 1.85f * r * ps, ha, &E);
            } else {
                bn(X, Y, 1.5f * r * near, 1.85f * r, 0, INK);
                bn(HX(ex - 0.45f, ey - 0.65f), HY(ex - 0.45f, ey - 0.65f), 0.55f * r, 0.55f * r, 0, PAL_WHITE);
                if (eyes == EY_STAR) bn(HX(ex + 0.6f, ey + 0.6f), HY(ex + 0.6f, ey + 0.6f), 0.4f * r, 0.4f * r, 0, PAL_WHITE);
            }
            if (eyes == EY_ANGRY && lod < 1) wd_line(HX(ex - q * 2.2f, ey - 3.2f), HY(ex - q * 2.2f, ey - 3.2f), HX(ex + q * 1.2f, ey - 1.9f), HY(ex + q * 1.2f, ey - 1.9f), 0.7f * hs, INK);
        }
        /* [appeal] tears: a drop grows at the outer corner, runs down the cheek and falls; the two eyes are out of step */
        if (tears > 0.5f && !mascot) {
            float ph = fmodf(t * 0.07f + (q > 0 ? 0.45f : 0), 1.0f), fall = ph * ph * 7.5f, rr = (0.45f + 0.5f * fminf(ph * 4, 1)) * (0.6f + 0.8f * (tears - 0.5f));
            wd_blob_ol(HX(ex + q * 1.0f * ebig, ey + eyetop * 0.8f + fall), HY(ex + q * 1.0f * ebig, ey + eyetop * 0.8f + fall), rr * 0.8f * hs, rr * 1.15f * hs, 0, PAL_PAINT(PAINT_SKY, 2), PAL_PAINT(PAINT_SKY, 1), lod >= 1 ? WB_OUT : 0);
        }
    brows:
        if (mascot) continue;
        /* [appeal] brows. Far away and with only p->brow they are the single strokes they were. In close-up,
         * or with browL / browR / scowl, a brow is a shape through three joints, thick at the nose end */
        if (lod < 1 && scowl == 0 && bv == p->brow) {
            if (p->brow > 0.05f) wd_line(HX(ex - 1.6f, ey - 3.3f - p->brow), HY(ex - 1.6f, ey - 3.3f - p->brow), HX(ex + 1.6f, ey - 3.5f - p->brow * 1.2f), HY(ex + 1.6f, ey - 3.5f - p->brow * 1.2f), 0.5f * hs, INK);
            if (p->brow < -0.05f) wd_line(HX(ex - q * 2.0f, ey - 3.4f), HY(ex - q * 2.0f, ey - 3.4f), HX(ex + q * 1.2f, ey - 2.2f + p->brow * 0.6f), HY(ex + q * 1.2f, ey - 2.2f + p->brow * 0.6f), 0.6f * hs, INK);
        } else if (fabsf(bv) > 0.05f || fabsf(scowl) > 0.05f) {
            float up = fmaxf(bv, 0), dn = fmaxf(-bv, 0), an = fmaxf(scowl, 0), pl = fmaxf(-scowl, 0);
            float y0 = ey - fmaxf(3.3f, eyetop + 0.9f) + 0.5f * an;
            float yi = y0 - 0.9f * up - 0.3f * dn + 1.5f * an - 1.3f * pl, ym = y0 - 0.45f - 1.3f * up + 0.2f * dn + 0.35f * an - 0.3f * pl, yo = y0 - 0.9f * up + 1.5f * dn - 0.7f * an + 0.8f * pl;
            float xi = ex - q * 1.9f, xm = ex + q * 0.1f, xo = ex + q * 2.0f, w = lod >= 1 ? 0.5f * hs : 0.4f * hs;
            arc3(HX(xi, yi), HY(xi, yi), HX(xm, ym), HY(xm, ym), HX(xo, yo), HY(xo, yo), w, INK);
            if (lod >= 1) wd_line(HX(xi, yi), HY(xi, yi), HX((xi + xm) * 0.5f, (yi + ym) * 0.5f - 0.1f), HY((xi + xm) * 0.5f, (yi + ym) * 0.5f - 0.1f), 0.8f * hs, INK);
        }
    }
    if (XF & RX_EYE3) {
        int shut3 = p->blink > 0.5f || (!rig_eye3 && fmodf(t, 70) < 3);           /* [fix] every blink is the third eye's (it also blinks by itself) */
        float lx3 = rig_eye3 ? rig_eye3_x : p->look_x, ly3 = rig_eye3 ? rig_eye3_y : p->look_y;
        if (lod >= 1) { EyeP E = { shut3 ? 1.0f : 0.0f, 0, 0, lx3, ly3, 0.6f, 0, PAL_WHITE, iris, lidc, 0, 2, 1 }; eye_px(HX(fxo * 0.6f, -4.6f), HY(fxo * 0.6f, -4.6f), 1.5f * hs, 1.9f * hs, ha, &E); }     /* [appeal] the third eye looks where the other two look */
        else wd_blob_ol(HX(fxo * 0.6f, -4.6f), HY(fxo * 0.6f, -4.6f), 1.5f * hs, shut3 ? 0.3f * hs : 1.7f * hs, 0, INK, INK, 0);
    }
    if (kind != SK_GHOUL && kind != SK_FROG && !mascot) { bn(HX(fxo, 1.4f), HY(fxo, 1.4f), 1.1f * hs, 0.8f * hs, 0, kind == SK_BUNNY || kind == SK_SHEEP ? PAL_PAINT(PAINT_ROSE, 1) : INK);
        if (lod >= 2 && kind != SK_BUNNY && kind != SK_SHEEP) bn(HX(fxo - 0.35f, 1.15f), HY(fxo - 0.35f, 1.15f), 0.3f * hs, 0.22f * hs, 0, PAL_WHITE); }     /* [appeal] a shine on a button nose */
    if (kind == SK_FROG && lod >= 1) for (int q = -1; q <= 1; q += 2) bn(HX(fxo + q * 0.9f, -1.0f), HY(fxo + q * 0.9f, -1.0f), 0.32f * hs, 0.32f * hs, 0, furd);        /* [appeal] nostrils */
    if ((XF & RX_WHISKERS) && lod >= 1) for (int q = -1; q <= 1; q += 2) for (int j = 0; j < 2; j++) wd_line(HX(fxo * 0.7f + q * 4.2f, 2.4f + j * 1.1f), HY(fxo * 0.7f + q * 4.2f, 2.4f + j * 1.1f), HX(fxo * 0.4f + q * 9.6f, 1.6f + j * 2.2f), HY(fxo * 0.4f + q * 9.6f, 1.6f + j * 2.2f), 0.01f, INK);
    float my = kind == SK_FROG ? 2.4f : kind == SK_GHOUL ? 3.0f : 3.7f;
    float MX = HX(fxo, my), MY = HY(fxo, my);
    rig_mouth_x = MX; rig_mouth_y = MY;
    uint8_t mc = PAL_PAINT(PAINT_CHERRY, 0);
    float mw = (kind == SK_FROG ? 1.9f : 1.0f)*(1-0.14f*project);
    /* [fix] MO_OPEN barely open (below 0.15) stays the small open oval of the far drawing at every size */
    if ((lod >= 1 || ms >= MO_POUT || sm != 0) && !(ms == MO_OPEN && mo < 0.15f && sm == 0)) {
        /* [appeal] the mouth as a shape: an inside, teeth, a tongue, corners that pull */
        MouthP M = { 1.3f * mw, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
        float myo = 0; int cat = 0;
        switch (ms) {
        /* [fix] a neutral open mouth: the corners stay level and there are no teeth, so a shout, a gasp or a
         * word does not read as a laugh. A smile is opt-in: p->smile > 0 lifts the corners and shows the teeth */
        case MO_OPEN: M.w = (1.4f + 0.4f * mo) * mw; M.top = -0.3f - 0.45f * mo; M.bot = 0.35f + 2.3f * mo; M.corner = 0; M.teeth = sm > 0 && mo > 0.4f && kind != SK_FROG; M.tongue = mo > 0.5f ? 0.9f : 0; break;
        case MO_O: M.round = 1; M.w = 0.8f + 0.3f * mo; M.top = 0.3f - (1.0f + 0.6f * mo); M.bot = 0.3f + 1.0f + 0.6f * mo; break;
        case MO_GRIN: M.w = (2.7f + 0.3f * mo) * (mascot ? 1.6f : mw); M.top = 0.2f - (0.9f + 0.7f * mo); M.bot = 0.2f + 0.9f + 0.7f * mo; M.teeth = 2; if (mascot) M.round = 1; else M.corner = 0.75f + 0.3f * mo; break;
        case MO_FLAT: break;
        case MO_FROWN: M.w = 1.4f; M.corner = -0.7f; break;
        case MO_CAT: cat = 1; break;
        case MO_WOBBLE: M.w = 2.0f; M.corner = -0.45f; M.wob = 0.42f; M.ph = floorf(t * 0.5f) * 2.3f; break;
        case MO_POUT: M.w = 0.9f; M.corner = -0.5f; myo = -0.5f; break;
        case MO_SAY:
            switch (p->say) {
            case SAY_SMALL: M.w = 0.95f; M.top = -0.15f - 0.25f * mo; M.bot = 0.35f + 0.9f * mo; break;
            case SAY_WIDE: M.w = 1.5f + 0.3f * mo; M.top = -0.4f - 0.3f * mo; M.bot = 0.7f + 2.3f * mo; M.corner = 0.2f; M.teeth = 1; M.tongue = 0.8f; break;
            case SAY_ROUND: M.round = 1; M.w = 0.75f + 0.35f * mo; M.top = -0.6f - 0.5f * mo; M.bot = 0.8f + 0.8f * mo; break;
            case SAY_EE: M.w = 2.1f; M.top = -0.5f - 0.2f * mo; M.bot = 0.55f + 0.5f * mo; M.corner = 0.35f; M.teeth = 2; break;
            case SAY_F: M.w = 1.25f; M.top = -0.35f; M.bot = 0.6f; M.corner = 0.05f; M.bite = 1; break;
            default: M.w = 1.15f; M.corner = 0.1f; break;
            }
            M.w *= mw; break;
        default:
            if (mo > 0.12f) { M.top = -0.15f - 0.3f * mo; M.bot = 0.3f + 1.9f * mo; M.corner = 0.3f; M.tongue = mo > 0.6f ? 0.8f : 0; }
            else { M.top = M.bot = 0.5f; M.corner = 0.2f; }
        }
        M.corner += 0.65f * sm; M.w *= 1 + 0.12f * fabsf(sm);
        if (cat) for (int q = -1; q <= 1; q += 2) arc3(HX(fxo, my - 0.3f), HY(fxo, my - 0.3f), HX(fxo + q * 0.9f, my + 0.5f + 0.2f * sm), HY(fxo + q * 0.9f, my + 0.5f + 0.2f * sm), HX(fxo + q * 1.8f, my - 0.2f - 0.4f * sm), HY(fxo + q * 1.8f, my - 0.2f - 0.4f * sm), 0.4f * hs, INK);
        else mouth_px(HX(fxo, my + myo), HY(fxo, my + myo), ha, hs, &M);
        if (lod >= 1 && (ms == MO_POUT || ms == MO_WOBBLE)) arc3(HX(fxo - 0.9f, my + myo + 1.25f), HY(fxo - 0.9f, my + myo + 1.25f), HX(fxo, my + myo + 0.95f), HY(fxo, my + myo + 0.95f), HX(fxo + 0.9f, my + myo + 1.25f), HY(fxo + 0.9f, my + myo + 1.25f), 0.35f * hs, wd_dk(facec == PAL_WHITE ? PAL_PAINT(PAINT_BONE, 2) : facec));   /* the lower lip pushed up */
        if ((XF & RX_FANG) && !cat) wd_tri(HX(fxo - 1.0f, my + myo - 0.2f), HY(fxo - 1.0f, my + myo - 0.2f), HX(fxo - 0.2f, my + myo - 0.2f), HY(fxo - 0.2f, my + myo - 0.2f), HX(fxo - 0.6f, my + myo + 1.0f), HY(fxo - 0.6f, my + myo + 1.0f), PAL_WHITE);
    } else switch (ms) {
    case MO_OPEN:
        bn(MX, MY + mo * 0.6f * hs, (1.4f + 0.4f * mo) * hs * mw, (0.35f + mo * 1.7f) * hs, 0, mc);
        if (mo > 0.5f) { bn(MX, MY + (0.6f + mo * 1.1f) * hs, 0.9f * hs * mw, 0.6f * hs, 0, PAL_PAINT(PAINT_ROSE, 1)); }
        break;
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
    if (mascot && lod >= 2) pattern_in(ell_w(MX, MY + 0.2f * hs, 4.3f * hs, 0.9f * hs, ha), PAL_WHITE, PAL_GRAY_L, 2, 3.0f);      /* [appeal] the mesh the wearer sees through */
    if (kind != SK_FROG) for (int q = -1; q <= 1; q += 2) {
        bn(HX(q * 5.2f + fxo * 0.5f, 2.1f), HY(q * 5.2f + fxo * 0.5f, 2.1f), (1.3f + 0.5f * p->blush) * hs, (0.8f + 0.3f * p->blush) * hs, 0, PAL_PAINT(PAINT_ROSE, p->blush > 0.5f ? 1 : 2));
        if (lod >= 1 && p->blush > 0.5f && !mascot) bn(HX(q * 5.2f + fxo * 0.5f - 0.5f, 1.75f), HY(q * 5.2f + fxo * 0.5f - 0.5f, 1.75f), 0.5f * hs, 0.3f * hs, ha, PAL_WHITE);   /* [appeal] a shine on a hot cheek */
    }
    if (p->sweat > 0.05f) { float dy = fmodf(t * 0.25f, 5.0f); bl(HX(8.2f, -5 + dy), HY(8.2f, -5 + dy), 1.0f * hs, 1.5f * hs, 0, PAL_PAINT(PAINT_SKY, 2), 0); if (lod >= 1) bn(HX(7.9f, -5.4f + dy), HY(7.9f, -5.4f + dy), 0.3f * hs, 0.4f * hs, 0, PAL_WHITE); }
    /* [fix] RX_FLOPS_TUCK (opt-in): Mr. Flops tucked under the left forearm, drawn before the near arms (the appeal pass's place) */
    if ((XF & RX_FLOPS) && (XF & RX_FLOPS_TUCK)) { float fa_ = rig_hand_a[0]; flops_draw((elx[0] + hax[0]) * 0.5f + cosf(fa_) * 0.6f * s - 3.1f * s, (ely[0] + hay[0]) * 0.5f - 1.2f * s, s, d, lod); }
    /* near arms last, so a raised paw is in front of the head */
    if (rig_hug_layer != RIG_HUG_BODY || !p->hug_front) {
        if (far_arm != 0) ARM(0);
        if (far_arm != 1 && !(p->flops_cup && (XF & RX_FLOPS))) ARM(1);
    }
    /* [fix] Mr. Flops held in the left paw and pressed to the body, as the old rig held him: over the arms, then
     * the paw that holds him once more over his middle, so he reads as held, also when that arm is the far one */
    if ((XF & RX_FLOPS) && !(XF & RX_FLOPS_TUCK)) {
        flops_draw(hax[0], hay[0] - 1.5f * s, s, d, lod);
        paw(hax[0], hay[0], rig_hand_a[0], -1.0f, s, mascot ? PAL_WHITE : fur, p->pawL, floury);
        if (p->flops_cup) ARM(1); /* second paw is attached and visibly cups the toy */
    }
#undef LX
#undef LY
#undef HX
#undef HY
#undef BP
#undef ARM
}

/* ------------------------------------------------------------ [mechanics] drawn timing
 * A drawing is held for two frames (or three) while the pose moves slowly. A frame is a NEW drawing
 * when it is on the grid (frame 0, 2, 4.. of the shot), when the pose asks for ones (p->step = 1),
 * or, with p->step left at 0, when the pose moves fast on that frame: then the move is on ones and
 * no key, hit or blink can fall between two drawings.
 * The springs (ears, tail, belly, arms) are held with the drawing: tried both ways on a sheet
 * (show/build/rig_pass/mechanics/sheets/springs_ab.png); with the springs on ones the ears slip
 * against a frozen body, which reads as a puppet with physics and not as a drawing. */
#ifndef RIG_AUTO_STEP
#define RIG_AUTO_STEP 2        /* what p->step = 0 means: 2 = twos, ones when fast. Build with -DRIG_AUTO_STEP=1 for ones everywhere */
#endif
static int on_ones(float st) { return st > 0.5f && st < 1.5f; }
static int fast_pose(const Skin *k, const Pose *a, const Pose *b) {        /* a = the frame, b = the frame before it */
    float is = 1.0f / k->s;
    if (fabsf(a->x - b->x) * is > 1.6f || fabsf((a->y - a->lift) - (b->y - b->lift)) * is > 1.6f) return 1;
    if (fabsf(a->armL - b->armL) > 0.30f || fabsf(a->armR - b->armR) > 0.30f) return 1;
    if (fabsf(a->elbL - b->elbL) > 0.40f || fabsf(a->elbR - b->elbR) > 0.40f) return 1;
    if (fabsf(a->sq - b->sq) > 0.055f || fabsf(a->lean - b->lean) > 0.07f || fabsf(a->turn - b->turn) > 0.22f) return 1;
    if (a->face_weight>0 || b->face_weight>0) {
        if (fabsf(a->head_pitch-b->head_pitch)>0.14f || fabsf(a->head_yaw-b->head_yaw)>0.10f || fabsf(a->look_x-b->look_x)>0.23f || fabsf(a->look_y-b->look_y)>0.23f) return 1;
    }
    if (fabsf(a->head_tilt - b->head_tilt) > 0.09f || fabsf(a->head_dy - b->head_dy) > 1.2f || fabsf(a->head_dx - b->head_dx) > 1.2f) return 1;
    if (fabsf(a->legL - b->legL) > 1.6f || fabsf(a->legR - b->legR) > 1.6f || fabsf(a->footL - b->footL) > 1.2f || fabsf(a->footR - b->footR) > 1.2f) return 1;
    if (fabsf(a->kneel - b->kneel) > 0.25f || fabsf(a->ears - b->ears) > 0.3f) return 1;
    if (fabsf(a->ear_one[0] - b->ear_one[0]) > 0.2f || fabsf(a->ear_one[1] - b->ear_one[1]) > 0.2f) return 1;
    if (a->plant > 0 && (fabsf(a->plantLx - b->plantLx) * is > 1.6f || fabsf(a->plantRx - b->plantRx) * is > 1.6f)) return 1;   /* [fix] a foot carried fast */
    for (int i=0;i<2;i++) if (fabsf(a->contact_w[i]-b->contact_w[i])>0.2f ||
        (a->contact_w[i]>0 && (fabsf(a->contact_x[i]-b->contact_x[i])*is>1.6f || fabsf(a->contact_y[i]-b->contact_y[i])*is>1.6f))) return 1;
    if (a->eyes != b->eyes || a->mshape != b->mshape || (a->blink > 0.5f) != (b->blink > 0.5f)) return 1;   /* a new face is a new drawing */
    if (a->say != b->say || a->pawL != b->pawL || a->pawR != b->pawR || fabsf(a->lid - b->lid) > 0.3f || fabsf(a->pupil - b->pupil) > 0.5f) return 1;   /* [appeal] so is a new mouth shape, a new paw, a lid that drops */
    return 0;
}
/* [fix] a planted foot lifts off or lands between b (the frame before) and a. That frame is always a new drawing,
 * also on forced twos or threes: else a fast walk on threes can show the foot on the ground in two drawings in a
 * row, a whole stride apart, with no drawing of it in the air. Only for poses with planted feet (the walkers) */
static int foot_event(const Pose *a, const Pose *b) {
    if (a->plant <= 0 && b->plant <= 0) return 0;
    return (a->footL > 1e-4f) != (b->footL > 1e-4f) || (a->footR > 1e-4f) != (b->footR > 1e-4f);
}
static float hold_time(const Skin *k, PoseFn fn, void *ctx, float t, float force) {
    Pose a, b;
    fn(t, &a, ctx);
    float st = force > 0 ? force : a.step;
    if (on_ones(st) || (st < 0.5f && RIG_AUTO_STEP == 1)) return t;
    int n = st >= 2.5f ? 3 : 2;
    float f = floorf(t + 0.01f);
    for (int j = 0; j < n; j++) {
        float c = f - j;
        if (fmodf(fmodf(c, (float)n) + (float)n, (float)n) < 0.5f) return j ? c : t;     /* on the grid */
        if (j) fn(c, &a, ctx);
        if (force <= 0 && on_ones(a.step)) return j ? c : t;                            /* the pose asked for ones here */
        fn(c - 1, &b, ctx);
        if (foot_event(&a, &b)) return j ? c : t;                                       /* [fix] a foot lifts or lands */
        if (force <= 0 && a.step < 0.5f && fast_pose(k, &a, &b)) return j ? c : t;      /* auto: fast = ones */
    }
    return f;
}
float rig_time(const Skin *k, PoseFn fn, void *ctx, float t) { return hold_time(k, fn, ctx, t, 0); }

/* [mechanics] a ghost: the character once more, flat, in one colour, through a dither, on the way from
 * where it was on the drawing before. level 0 = every second pixel, 1 = one in four, 2 = one in eight */
static uint8_t g_keep[TH][TW];
static void ghost(const Skin *k, const Pose *p, const Dyn *d, float t, float ox, float oy, int level) {
    Skin g = *k; Pose q = *p; Dyn z = *d;
    if (!(g.extras & RX_SILHOUETTE)) { g.fur = k->outfit; g.extras |= RX_SILHOUETTE; }
    g.accent = 0; q.x += ox; q.y += oy; z.sm = 0;
    memcpy(g_keep, tk_fb, sizeof g_keep);
    rig_draw(&g, &q, &z, t);
    for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) {
        int on = level == 0 ? ((x + y) & 1) == 0 : level == 1 ? !(x & 1) && !(y & 1) : !(y & 1) && (x & 3) == (y & 2);
        if (!on) tk_fb[y][x] = g_keep[y][x];
    }
}

/* [mechanics] what the overlap may add to an arm (or elbow) that is at `ang`: a raised arm is not pushed
 * further up and in (the paw would cross the face), a hanging arm is not pushed through the body */
static float drag_lim(float ang, float off, float lim) {
    off = clampf(off, -lim, lim);
    if (off > 0) off *= 1 - c01((ang - 1.9f) / 0.7f);
    return off;
}
static void play(const Skin *k, PoseFn fn, void *ctx, float t0, Pose *out, float force) {
    enum { N = 26, LEAD = 3, REC = 4 };
    Dyn d = { 0 };
    Pose p, q;
    float t = hold_time(k, fn, ctx, t0, force);            /* [mechanics] the drawing that is on screen at t0 */
    float pvx = 0, pvy = 0, pl;
    /* [mechanics] overlap state, and a short record of the last frames for the smear */
    float ao[2] = { 0, 0 }, aov[2] = { 0, 0 }, eo[2] = { 0, 0 }, eov[2] = { 0, 0 };
    float r_arm[REC][2], r_elb[REC][2], r_x[REC], r_y[REC], r_ear[REC], r_lift[REC];
    /* looks ahead and back are taken first, so that the LAST call of fn is the frame that is drawn, as it
     * always was (a pose function may leave something in its ctx for the shot) */
    fn(t + LEAD - 1, &q, ctx); float lead0 = q.turn;
    fn(t + LEAD, &q, ctx); float lead1 = q.turn;           /* the head is where the body will be in three frames */
    int back = (int)(t - hold_time(k, fn, ctx, t - 1, force) + 0.5f);     /* frames since the drawing before this one */
    back = back < 1 ? 1 : back > REC - 1 ? REC - 1 : back;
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
        /* [mechanics] start: overlap in the arms. The upper arm is a little late, the forearm drags
         * behind the upper arm and swings past it when it stops; a rising body presses the arms down,
         * a falling one floats them up, a body moving sideways leaves them behind */
        {
            float pa[2] = { p.armL, p.armR }, qa[2] = { q.armL, q.armR }, pe[2] = { p.elbL, p.elbR }, qe[2] = { q.elbL, q.elbR };
            for (int j = 0; j < 2; j++) {
                float side = j ? 1.0f : -1.0f;
                float va = clampf(pa[j] - qa[j], -0.8f, 0.8f), ve = clampf(pe[j] - qe[j], -0.8f, 0.8f);
                float body = clampf(vy * 0.055f - side * vx * 0.025f, -0.5f, 0.5f);
                aov[j] += (body - va * 0.30f - ao[j]) * 0.42f; aov[j] *= 0.62f; ao[j] += aov[j];
                eov[j] += (-va * 0.85f - ve * 0.35f - eo[j]) * 0.30f; eov[j] *= 0.70f; eo[j] += eov[j];
                if (i < REC) { r_arm[i][j] = pa[j] + fmaxf(drag_lim(pa[j], ao[j], 0.35f), fminf(0, -0.15f - pa[j])); r_elb[i][j] = pe[j] + drag_lim(pa[j], eo[j], 0.6f); }
            }
            if (i < REC) { r_x[i] = p.x; r_y[i] = p.y - p.lift; r_ear[i] = d.ear; r_lift[i] = d.lift; }
        }
        /* [mechanics] end */
        pvx = vx; pvy = vy; pl = p.lean; q = p;
    }
    d.belly = clampf(d.belly, -0.2f, 0.2f); d.head = clampf(d.head, -0.5f, 0.5f);
    /* [mechanics] start: overlap out (p->drag < 0 switches all of it off) */
    float g = p.drag < 0 ? 0 : p.drag > 0 ? p.drag : 1;
    for (int j = 0; j < 2; j++) {
        float ang = j ? p.armR : p.armL;
        d.arm[j] = fmaxf(drag_lim(ang, ao[j], 0.35f), fminf(0, -0.15f - ang)) * g; d.elb[j] = drag_lim(ang, eo[j], 0.6f) * g;
    }
    if (g > 0) {
        d.hturn = clampf(lead1 - p.turn, -1.2f, 1.2f) * fminf(g, 1);
        if (p.face_weight<=0 && fabsf(lead1 - lead0) > 0.25f && (p.eyes == EY_DOT || p.eyes == EY_WIDE || p.eyes == EY_STAR || p.eyes == EY_ANGRY)) p.blink = 1;   /* a blink while the head whips round */
        float lo = fminf(p.footL, p.footR);                    /* one foot up: the hips go over the other one */
        if (p.hips == 0 && lo < 0.4f) { float w = clampf(p.footL - p.footR, -2, 2) * 0.45f * (1 - lo / 0.4f) * fminf(g, 1); p.hips += w; p.twist -= 0.35f * w; }
    }
    /* smear (p->smear > 0): what moved far since the drawing before. Only on the first frame of a
     * drawing: when the drawing is held for a second frame, the smear is gone from it */
    if (p.smear > 0 && t0 - t < 0.5f) {
        int b = back;
        d.sm = p.smear;
        for (int j = 0; j < 2; j++) {
            d.sm_arm[j] = r_arm[b][j] - ((j ? p.armR : p.armL) + d.arm[j]);
            d.sm_elb[j] = r_elb[b][j] - ((j ? p.elbR : p.elbL) + d.elb[j]);
        }
        d.sm_ear = r_ear[b] - d.ear; d.sm_lift = r_lift[b] - d.lift;
        float dx = r_x[b] - p.x, dy = r_y[b] - (p.y - p.lift);
        float gone = sqrtf(dx * dx + dy * dy) * p.smear / k->s;       /* design units since the drawing before */
        if (gone > 5.0f) {                                           /* the whole body jumped: ghosts on the way, thinner the further back */
            int n = gone > 26 ? 4 : gone > 16 ? 3 : 2;
            for (int i = n; i >= 1; i--) { float w = 0.8f * (float)i / (float)n; ghost(k, &p, &d, t, dx * w, dy * w, i - 1 > 2 ? 2 : i - 1); }
        }
    }
    /* [mechanics] end */
    rig_draw(k, &p, &d, t);
    if (out) *out = p;
}
void rig_play(const Skin *k, PoseFn fn, void *ctx, float t, Pose *out) { play(k, fn, ctx, t, out, 0); }
void rig_play_on(const Skin *k, PoseFn fn, void *ctx, float t, Pose *out, float step) { play(k, fn, ctx, t, out, step); }

/* ------------------------------------------------------------ [appeal] faces */
void act_say(Pose *p, int shape, float open) { p->mshape = MO_SAY; p->say = shape; p->mouth = c01(open); }
void act_lip(Pose *p, int lv, float open) {
    /* scenes/title_lip.h: LV_REST, LV_MBP, LV_FV, LV_EE, LV_AH, LV_OH, LV_OO, LV_ER, LV_CONS */
    static const int S[9] = { SAY_CLOSED, SAY_CLOSED, SAY_F, SAY_EE, SAY_WIDE, SAY_ROUND, SAY_ROUND, SAY_SMALL, SAY_SMALL };
    act_say(p, S[lv < 0 || lv > 8 ? 0 : lv], lv == 6 ? open * 0.4f : open);
}
void act_cry(Pose *p, float amt) {
    amt = c01(amt);
    if (amt <= 0) return;
    p->scowl = fminf(p->scowl, -amt); p->tears = fmaxf(p->tears, amt < 0.7f ? 0.5f * amt / 0.7f : 0.5f + (amt - 0.7f) / 0.6f);
    p->mshape = MO_WOBBLE; p->pupil = fmaxf(p->pupil, 0.5f * amt); p->lidlo = fmaxf(p->lidlo, 0.2f * amt);
    p->ears -= 0.5f * amt; p->head_dy += 0.6f * amt; p->blush = fmaxf(p->blush, 0.6f * amt);
}

/* ------------------------------------------------------------ the cast
 * [appeal] every one of them has two or three things that make it that character at a glance:
 *   Sunny     a tuft between the ears, the blue jacket with lapels and cuffs, big eyes with a blue iris
 *   Pip       a child's big head, the patrol sash with its badge, Mr. Flops held in the left paw
 *   Fuzz      the cassock to the ground, the white collar under the chin, the satchel
 *   Bloom     scrubs with a V neck and a pen, the bun, tired ghoul eyes and one small fang
 *   Nana      wool, round glasses with a bridge, a knitted cardigan, the frilled apron, floury paws
 *   Steamy    a folded towel on his head, spots, the towel round his neck
 *   Hattie    one button eye, the patches and their stitches, a bow tie under the chin
 *   Kevin     whiskers, tabby stripes, the third eye that looks and blinks by itself
 *   Mascotty  moulded plastic: flat, hard-edged, dead black eyes, a zip, a mesh in the grin. Never moves */
Skin sk_sunny(void) { return (Skin){ SK_BUNNY, 0.9f, PAL_PAINT(PAINT_BONE, 2), PAL_PAINT(PAINT_BONE, 1), PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_ROSE, 2), RX_JACKET | RX_TUFT, .iris = PAL_PAINT(PAINT_COBALT, 1) }; }   /* [fix] cobalt, not the sky blue of tears */
Skin sk_pip(void) { return (Skin){ SK_BUNNY, 0.55f, PAL_WHITE, PAL_PAINT(PAINT_BONE, 1), PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_LEMON, 1), RX_SASH | RX_FLOPS, .headsz = 0.07f }; }
Skin sk_fuzz(void) { return (Skin){ SK_BEAR, 1.0f, PAL_PAINT(PAINT_CARAMEL, 1), PAL_PAINT(PAINT_CARAMEL, 0), PAL_PAINT(PAINT_CHARCOAL, 1), PAL_PAINT(PAINT_CHARCOAL, 2), RX_COLLAR | RX_SATCHEL | RX_ROBE, .rim = 0 }; }
Skin sk_bloom(void) { return (Skin){ SK_GHOUL, 0.95f, PAL_PAINT(PAINT_MINT, 2), PAL_PAINT(PAINT_MINT, 1), PAL_PAINT(PAINT_BUBBLEGUM, 2), PAL_PAINT(PAINT_GRAPE, 1), RX_STETHO | RX_BUN | RX_SCRUBS | RX_FANG, .rim = 0 }; }
Skin sk_nana(void) { return (Skin){ SK_SHEEP, 1.0f, PAL_PAINT(PAINT_BONE, 2), PAL_PAINT(PAINT_CHARCOAL, 1), PAL_PAINT(PAINT_LAVENDER, 1), PAL_PAINT(PAINT_ROSE, 1), RX_APRON | RX_GLASSES | RX_HORNS | RX_KNIT, .rim = 0 }; }
Skin sk_steamy(void) { return (Skin){ SK_FROG, 0.9f, PAL_PAINT(PAINT_LIME, 2), PAL_PAINT(PAINT_LIME, 1), PAL_PAINT(PAINT_CYAN, 1), PAL_PAINT(PAINT_LEMON, 2), RX_SCARF | RX_TOWEL | RX_SPOTS, .rim = 0 }; }
Skin sk_hattie(void) { return (Skin){ SK_PLUSH, 0.9f, PAL_PAINT(PAINT_ROSE, 2), PAL_PAINT(PAINT_ROSE, 1), PAL_PAINT(PAINT_GRAPE, 2), PAL_PAINT(PAINT_LEMON, 2), RX_BOW | RX_PATCH | RX_BUTTON, .rim = 0 }; }
Skin sk_kevin(void) { return (Skin){ SK_CAT, 0.95f, PAL_PAINT(PAINT_HONEY, 2), PAL_PAINT(PAINT_HONEY, 1), PAL_PAINT(PAINT_TEAL, 1), PAL_PAINT(PAINT_CHERRY, 1), RX_EYE3 | RX_SCARF | RX_WHISKERS | RX_SPOTS, .rim = 0 }; }
Skin sk_mascotty(void) { return (Skin){ SK_MASCOT, 1.0f, PAL_WHITE, PAL_GRAY_L, PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_BUBBLEGUM, 1), 0, .rim = 0 }; }
Skin sk_citizen(uint32_t i) {
    static const int kinds[6] = { SK_BEAR, SK_BUNNY, SK_CAT, SK_BEAR, SK_FROG, SK_BUNNY };
    static const uint8_t furs[8] = { PAINT_HONEY, PAINT_ROSE, PAINT_BONE, PAINT_MINT, PAINT_PEACH, PAINT_LAVENDER, PAINT_CARAMEL, PAINT_SKY };
    static const uint8_t outs[8] = { PAINT_TANGERINE, PAINT_GRAPE, PAINT_MINT, PAINT_BUBBLEGUM, PAINT_TEAL, PAINT_LEMON, PAINT_SKY, PAINT_ROSE };
    static const int ex[6] = { 0, RX_BOW, RX_SCARF, RX_CAP, 0, RX_JACKET };
    uint32_t h = tk_hash(i * 2654435761u + 77);
    int f = furs[h % 8], o = outs[(h >> 4) % 8];
    Skin k = (Skin){ kinds[(h >> 8) % 6], 0.78f + ((h >> 12) % 5) * 0.05f, PAL_PAINT(f, 2), PAL_PAINT(f, 1), PAL_PAINT(o, 1 + ((h >> 16) & 1)), PAL_PAINT(outs[(h >> 20) % 8], 2), ex[(h >> 24) % 6], .rim = 0 };
    /* [appeal] more people from the same number: builds, head sizes, hats, markings. What the old hash chose stays */
    static const float fat[6] = { -0.13f, 0, 0, 0.1f, 0.2f, 0.3f }, hd[4] = { -0.07f, 0, 0, 0.07f };
    static const int hats[8] = { RX_PARTYHAT, RX_FLOWER, RX_BERET, RX_TUFT, 0, 0, 0, RX_TUFT }, marks[8] = { RX_SPOTS, RX_MASK, RX_BIB, 0, 0, 0, RX_MASK, 0 };
    uint32_t g = tk_hash(i * 2246822519u + 1013);
    k.fat = fat[g % 6]; k.headsz = hd[(g >> 4) % 4];
    if (!(k.extras & RX_CAP)) k.extras |= hats[(g >> 8) % 8];
    k.extras |= marks[(g >> 12) % 8];
    if ((k.extras & RX_BIB) && (k.extras & RX_JACKET)) k.extras &= ~RX_BIB;
    if (k.kind == SK_FROG) k.extras &= ~(RX_MASK | RX_TUFT);
    if (k.kind == SK_CAT) k.extras |= RX_WHISKERS;
    return k;
}
Skin sk_shade(uint32_t i) {   /* the other side: silhouettes with small horns and lit eyes. [appeal] kept as pure shapes: no detail is ever added to a silhouette */
    uint32_t h = tk_hash(i * 40503u + 9);
    return (Skin){ (h & 3) ? SK_IMP : SK_BEAR, 0.8f + ((h >> 4) % 5) * 0.06f, PAL_PAINT(PAINT_JET, 1), PAL_PAINT(PAINT_JET, 1), PAL_PAINT(PAINT_JET, 1), (h >> 9) & 1 ? PAL_PAINT(PAINT_HELLFIRE, 2) : PAL_UI_RED, RX_SILHOUETTE, .rim = 0 };
}

/* ------------------------------------------------------------ the pet
 * A round hatchling still wearing the top of its shell.
 * mood 0 calm, 1 happy, 2 beep, 3 glare, 4 chomp (the mouth opens far too wide), 5 asleep.
 * [appeal] It breathes and blinks by itself; its feet step (walk); the shell cap is loose (cap_tilt, cap_lift,
 * with follow-through from rig_pet_play); close up it has an iris and two highlights, a mouth in every mood,
 * teeth above and below in the chomp, a crack in the shell. */
void rig_pet_rest(Pet *p, float x, float y, float s, float t) { *p = (Pet){ .x = x, .y = y, .s = s, .t = t, .sq = 1, .mouth = 1, .breath = 1 }; }
/* turn a small thing on the front of a round body of radius R by a radians: where it is then, and how narrow. 0 = it is round the back */
static int pet_yaw(float *x, float *k, float R, float a) {
    if (a == 0) return 1;
    float q = asinf(clampf(*x / R, -0.98f, 0.98f)), c = cosf(q + a);
    if (c < 0.16f) return 0;
    *x = R * sinf(q + a); *k = c / cosf(q); return 1;
}
void rig_pet_draw(const Pet *pp) {
    Pet p = *pp;
    float s = p.s, t = p.t, dz = (rig_lod_z > 0 ? rig_lod_z : wd_z) * s;     /* [fix] rig_lod_z: the shot's zoom for the detail */
    int lod = rig_lod >= 0 ? rig_lod : dz >= 5.0f ? 2 : dz >= 2.4f ? 1 : 0, mood = p.mood, keep_lod = g_lod;
    g_lod = lod;
    float br = p.breath * (mood == 5 ? 0.035f * sinf(t * 0.055f) : 0.016f * sinf(t * 0.1f));       /* breath: slow and deep asleep */
    float sq = clampf(p.sq * (1 + br), 0.4f, 1.8f), w = 1.0f / sqrtf(sq), m = c01(p.mouth);
    int stepping = p.walk != 0;
    const float turn = p.yaw * PI, R = 4.6f * w; float kx = 1;                                       /* a turn to show its back: the face slides round the body */
    float wa = p.walk * 2 * PI, lean = p.lean + (stepping ? 0.08f * sinf(wa) : 0);                     /* a waddle */
    float x = p.x, y = p.y - (stepping ? 0.3f * s * fabsf(sinf(wa)) : 0), cl = cosf(lean), sl = sinf(lean), cyl = -4.2f * sq;
#define PX(lx, ly) (x + ((lx) * cl - (ly) * sl) * s)
#define PY(lx, ly) (y + ((lx) * sl + (ly) * cl) * s)
    uint8_t body = PAL_PAINT(PAINT_MINT, 2), shell = PAL_PAINT(PAINT_BONE, 2);
    if (rig_shadow) wd_blob_ol(p.x, p.y + 0.2f * s, 4.6f * s, 1.0f * s, 0, rig_shadow, rig_shadow, 0);
    for (int q = -1; q <= 1; q += 2) {                                   /* stubby feet: one lifts while the other stands */
        float up = stepping ? fmaxf(0, sinf(wa) * q) : 0, fwd = stepping ? 0.6f * cosf(wa) * q : 0;
        float fx = p.x + (q * 2.2f + fwd) * s, fy = p.y - (0.4f + 1.2f * up) * s;
        wd_blob_ol(fx, fy, 1.5f * s, 0.9f * s, 0, PAL_PAINT(PAINT_MINT, 1), INK, WB_OUT);
        if (lod >= 2) for (int j = -1; j <= 1; j += 2) wd_line(fx + j * 0.5f * s, fy + 0.1f * s, fx + j * 0.5f * s, fy + 0.8f * s, 0.01f, PAL_PAINT(PAINT_MINT, 0));
    }
    wd_blob_ol(PX(0, cyl), PY(0, cyl), 4.6f * s * w, 4.2f * s * sq, lean, body, INK, WB_OUT | WB_SHADE);
    float ty = cyl - 2.2f * sq - p.cap_lift, ct = cosf(p.cap_tilt), st = sinf(p.cap_tilt);
#define CX(a, b) PX((a) * ct - (b) * st, ty + (a) * st + (b) * ct)
#define CY(a, b) PY((a) * ct - (b) * st, ty + (a) * st + (b) * ct)
    if (p.horn > 0.05f) for (int q = -1; q <= 1; q += 2) {               /* horn nubs: they come through beside the cap */
        float hh = 2.2f + 2.6f * fminf(p.horn, 1.6f), bx0 = q * 1.4f, bx1 = q * 3.2f, bx2 = q * 2.9f, by = cyl - 2.2f * sq;
        if (turn != 0) { float d = q * 2.3f * (cosf(turn) - 1); bx0 += d; bx1 += d; bx2 += d; }
        wd_tri(PX(bx0, by - 2.2f), PY(bx0, by - 2.2f), PX(bx1, by - 2.0f), PY(bx1, by - 2.0f), PX(bx2, by - hh), PY(bx2, by - hh), PAL_PAINT(PAINT_CHERRY, 1));
        if (lod >= 1) { wd_line(PX(bx0, by - 2.2f), PY(bx0, by - 2.2f), PX(bx2, by - hh), PY(bx2, by - hh), 0.01f, INK); wd_line(PX(bx1, by - 2.0f), PY(bx1, by - 2.0f), PX(bx2, by - hh), PY(bx2, by - hh), 0.01f, INK);
                        if (turn == 0) wd_line(PX(q * 2.3f, by - 2.6f), PY(q * 2.3f, by - 2.6f), PX(q * 2.7f, by - hh + 0.8f), PY(q * 2.7f, by - hh + 0.8f), 0.01f, PAL_PAINT(PAINT_CHERRY, 2)); }
    }
    if (p.cap_lift > 0.25f && lod >= 1) wd_blob_ol(PX(0, cyl - 2.6f * sq), PY(0, cyl - 2.6f * sq), 3.6f * s * w, 0.8f * s, lean, PAL_PAINT(PAINT_MINT, 1), PAL_PAINT(PAINT_MINT, 1), 0);   /* the shadow under a raised cap */
    wd_quad(CX(-4 * w, 0), CY(-4 * w, 0), CX(4 * w, 0), CY(4 * w, 0), CX(2.5f * w, -3.4f * sq), CY(2.5f * w, -3.4f * sq), CX(-2.5f * w, -3.4f * sq), CY(-2.5f * w, -3.4f * sq), shell, INK);
    for (int q = 0; q < 3; q++) wd_tri(CX((q - 1.5f) * 2.6f * w, 0), CY((q - 1.5f) * 2.6f * w, 0), CX((q - 0.5f) * 2.6f * w, 0), CY((q - 0.5f) * 2.6f * w, 0), CX((q - 1) * 2.6f * w, 1.3f), CY((q - 1) * 2.6f * w, 1.3f), shell);
    if (lod >= 1) {                                                      /* the shell: a shaded side, a crack, the jagged edge */
        wd_quad(CX(2.4f * w, -0.2f), CY(2.4f * w, -0.2f), CX(3.7f * w, -0.2f), CY(3.7f * w, -0.2f), CX(2.35f * w, -3.2f * sq), CY(2.35f * w, -3.2f * sq), CX(1.5f * w, -3.2f * sq), CY(1.5f * w, -3.2f * sq), PAL_PAINT(PAINT_BONE, 1), 0);
        /* [fix] the jagged edge sits right over the eyes: inked, its V shapes read as angry brows. It is drawn in
         * the shell's own dark tone, and only in a big close-up */
        if (lod >= 2) for (int q = 0; q < 3; q++) { wd_line(CX((q - 1.5f) * 2.6f * w, 0), CY((q - 1.5f) * 2.6f * w, 0), CX((q - 1) * 2.6f * w, 1.3f), CY((q - 1) * 2.6f * w, 1.3f), 0.01f, PAL_PAINT(PAINT_BONE, 0)); wd_line(CX((q - 0.5f) * 2.6f * w, 0), CY((q - 0.5f) * 2.6f * w, 0), CX((q - 1) * 2.6f * w, 1.3f), CY((q - 1) * 2.6f * w, 1.3f), 0.01f, PAL_PAINT(PAINT_BONE, 0)); }
        if (p.yaw < 0.35f) { wd_line(CX(-0.8f * w, -3.3f * sq), CY(-0.8f * w, -3.3f * sq), CX(-1.5f * w, -2.2f * sq), CY(-1.5f * w, -2.2f * sq), 0.01f, PAL_PAINT(PAINT_BONE, 0)); wd_line(CX(-1.5f * w, -2.2f * sq), CY(-1.5f * w, -2.2f * sq), CX(-0.7f * w, -1.6f * sq), CY(-0.7f * w, -1.6f * sq), 0.01f, PAL_PAINT(PAINT_BONE, 0)); }
        if (lod >= 2 && p.yaw < 0.35f) { wd_line(CX(-0.7f * w, -1.6f * sq), CY(-0.7f * w, -1.6f * sq), CX(-1.1f * w, -0.9f * sq), CY(-1.1f * w, -0.9f * sq), 0.01f, PAL_PAINT(PAINT_BONE, 0)); wd_line(CX(-2.6f * w, -2.9f * sq), CY(-2.6f * w, -2.9f * sq), CX(-1.6f * w, -2.9f * sq), CY(-1.6f * w, -2.9f * sq), 0.3f * s, PAL_WHITE); }
    }
    float eyl = cyl - 0.2f;
    int shut = p.blink > 0.5f || (p.blink >= 0 && fmodf(t + 31, 110) < 3);
    for (int q = -1; q <= 1; q += 2) {
        float exl = q * 1.7f * w + p.look_x * 0.7f, eyy = eyl + p.look_y * 0.4f;
        if (!pet_yaw(&exl, &kx, R, turn)) continue;
        float ex = PX(exl, eyy), ey = PY(exl, eyy);
        if (mood == 1) arc3(PX(exl - 0.9f * kx, eyy + 0.4f), PY(exl - 0.9f * kx, eyy + 0.4f), PX(exl, eyy - 0.5f), PY(exl, eyy - 0.5f), PX(exl + 0.9f * kx, eyy + 0.4f), PY(exl + 0.9f * kx, eyy + 0.4f), 0.45f * s, INK);
        else if (mood == 5) { if (lod >= 1) arc3(PX(exl - 0.9f * kx, eyy - 0.1f), PY(exl - 0.9f * kx, eyy - 0.1f), PX(exl, eyy + 0.5f), PY(exl, eyy + 0.5f), PX(exl + 0.9f * kx, eyy - 0.1f), PY(exl + 0.9f * kx, eyy - 0.1f), 0.45f * s, INK); else wd_line(ex - 0.9f * s * kx, ey, ex + 0.9f * s * kx, ey, 0.45f * s, INK); }
        else {
            if (lod >= 1) {
                if (shut) arc3(PX(exl - 0.85f * kx, eyy + 0.1f), PY(exl - 0.85f * kx, eyy + 0.1f), PX(exl, eyy + 0.55f), PY(exl, eyy + 0.55f), PX(exl + 0.85f * kx, eyy + 0.1f), PY(exl + 0.85f * kx, eyy + 0.1f), 0.4f * s, INK);
                else { EyeP E = { 0, mood == 3 ? 0.12f : 0, mood == 3 ? 0.9f : 0, 0, 0, 0, 0, INK, PAL_PAINT(PAINT_TEAL, 0), PAL_PAINT(PAINT_MINT, 1), 1, 2, q }; eye_px(ex, ey, 0.9f * s * kx, 1.1f * s, lean, &E); }
                if (mood == 3) { wd_line(PX(exl - q * 1.4f, eyy - 0.9f), PY(exl - q * 1.4f, eyy - 0.9f), PX(exl + q * 1.0f, eyy - 1.9f), PY(exl + q * 1.0f, eyy - 1.9f), 0.5f * s, INK); wd_line(PX(exl - q * 1.4f, eyy - 0.9f), PY(exl - q * 1.4f, eyy - 0.9f), PX(exl - q * 0.2f, eyy - 1.4f), PY(exl - q * 0.2f, eyy - 1.4f), 0.75f * s, INK); }
            } else {
                wd_blob_ol(ex, ey, 0.8f * s * kx, (shut ? 0.2f : 1.0f) * s, 0, INK, INK, 0); wd_blob_ol(ex - 0.25f * s, ey - 0.35f * s, 0.3f * s, 0.3f * s, 0, PAL_WHITE, PAL_WHITE, 0);
                if (mood == 3) wd_line(ex - q * 1.3f * s, ey - 1.8f * s, ex + q * 0.8f * s, ey - 1.0f * s, 0.5f * s, INK);
            }
        }
    }
    float mxl = p.look_x * 0.5f;
    const int seen = pet_yaw(&mxl, &kx, R, turn);
    if (!seen) { }                                                       /* its back is to us: no mouth */
    else if (mood == 2) {                                                     /* "beep": a small round mouth, m = how open */
        wd_blob_ol(PX(mxl, cyl + 1.7f), PY(mxl, cyl + 1.7f), (0.45f + 0.35f * m) * s, (0.25f + 0.45f * m) * s, 0, PAL_PAINT(PAINT_CHERRY, 0), lod >= 1 ? INK : PAL_PAINT(PAINT_CHERRY, 0), lod >= 1 ? WB_OUT : 0);
        if (lod >= 1 && m > 0.5f) wd_blob_ol(PX(mxl, cyl + 1.95f), PY(mxl, cyl + 1.95f), 0.45f * s, 0.22f * s, 0, PAL_PAINT(PAINT_ROSE, 1), PAL_PAINT(PAINT_ROSE, 1), 0);
    } else if (mood == 4) {                                              /* the chomp: far too wide. m = how far it gapes */
        float rx = 3.6f * w * (0.55f + 0.45f * m) * (lod >= 1 ? 1.12f : 1), ry = 2.6f * (0.35f + 0.65f * m);
        wd_blob_ol(PX(0, cyl + 1.2f), PY(0, cyl + 1.2f), rx * s, ry * s, lean, PAL_PAINT(PAINT_CHERRY, 0), INK, WB_OUT);
        if (lod >= 1) wd_blob_ol(PX(0, cyl + 1.2f + ry * 0.55f), PY(0, cyl + 1.2f + ry * 0.55f), rx * 0.55f * s, ry * 0.36f * s, lean, PAL_PAINT(PAINT_ROSE, 1), PAL_PAINT(PAINT_ROSE, 1), 0);
        float tw_ = rx / 3.6f * 1.3f, top = cyl + 1.2f - ry * 0.82f;
        for (int q = -2; q <= 2; q++) wd_tri(PX((q - 0.4f) * tw_, top), PY((q - 0.4f) * tw_, top), PX((q + 0.4f) * tw_, top), PY((q + 0.4f) * tw_, top), PX(q * tw_, top + 1.2f * (0.4f + 0.6f * m)), PY(q * tw_, top + 1.2f * (0.4f + 0.6f * m)), PAL_WHITE);
        if (lod >= 1) for (int q = -1; q <= 2; q++) wd_tri(PX((q - 0.9f) * tw_, top + ry * 1.6f), PY((q - 0.9f) * tw_, top + ry * 1.6f), PX((q - 0.1f) * tw_, top + ry * 1.6f), PY((q - 0.1f) * tw_, top + ry * 1.6f), PX((q - 0.5f) * tw_, top + ry * 1.6f - 0.9f * m), PY((q - 0.5f) * tw_, top + ry * 1.6f - 0.9f * m), PAL_WHITE);
    } else if (mood == 1) {
        if (lod >= 1) { MouthP M = { 0.95f, -0.1f, 0.2f + 0.7f * m, 0.25f, 0, 0, 0, 0, 0, 0 }; mouth_px(PX(mxl, cyl + 1.35f), PY(mxl, cyl + 1.35f), lean, s, &M); }
        else wd_blob_ol(PX(mxl, cyl + 1.6f), PY(mxl, cyl + 1.6f), 0.9f * s, 0.5f * s, 0, PAL_PAINT(PAINT_CHERRY, 0), PAL_PAINT(PAINT_CHERRY, 0), 0);
    } else if (lod >= 1) {                                               /* calm, glare, asleep: far away they have no mouth; close up a small one */
        if (mood == 5) wd_blob_ol(PX(mxl, cyl + 1.6f), PY(mxl, cyl + 1.6f), 0.4f * s, (0.3f + 6.0f * fmaxf(br, 0)) * s, 0, PAL_PAINT(PAINT_CHERRY, 0), PAL_PAINT(PAINT_CHERRY, 0), 0);
        else if (mood == 3) { MouthP M = { 0.6f, 0.15f, 0.15f, -0.3f, 0, 0, 0, 0, 0, 0 }; mouth_px(PX(mxl, cyl + 1.5f), PY(mxl, cyl + 1.5f), lean, s, &M); }
        else if (lod >= 2) { MouthP M = { 0.6f, 0.15f, 0.15f, -0.15f, 0, 0, 0, 0, 0, 0 }; mouth_px(PX(mxl, cyl + 1.5f), PY(mxl, cyl + 1.5f), lean, s, &M); }   /* [fix] calm: a flat line, and only in a big close-up. Its blank stare stays blank */
    }
    for (int q = -1; q <= 1; q += 2) { float chx = q * 3.0f * w; if (!pet_yaw(&chx, &kx, R, turn)) continue; wd_blob_ol(PX(chx, cyl + 1.2f), PY(chx, cyl + 1.2f), (0.8f + 0.3f * p.blush) * s * kx, (0.5f + 0.2f * p.blush) * s, 0, PAL_PAINT(PAINT_ROSE, p.blush > 0.5f ? 1 : 2), PAL_PAINT(PAINT_ROSE, 2), 0); }
#undef PX
#undef PY
#undef CX
#undef CY
    g_lod = keep_lod;
}
void rig_pet(float x, float y, float s, float t, float look_x, float sq, int mood, float horn) {
    Pet p; rig_pet_rest(&p, x, y, s, t);
    p.look_x = look_x; p.sq = sq; p.mood = mood; p.horn = horn;
    p.cap_tilt = 0.03f * sinf(t * 0.13f);                                                                /* the cap is loose: it rocks a little */
    p.cap_lift = fmaxf(0, sq - 1) * 1.2f;                                                               /* a stretch leaves it behind */
    rig_pet_draw(&p);
}
void rig_pet_play(PetFn fn, void *ctx, float t, Pet *out) {
    enum { N = 24 };
    Pet p, q;
    float tilt = 0, tv = 0, lift = 0, lv = 0, pvx = 0, pvy = 0;
    fn(t - N, &q, ctx);
    for (int i = N - 1; i >= 0; i--) {
        fn(t - i, &p, ctx);
        float vx = (p.x - q.x) / p.s, vy = ((p.y - 6.4f * p.s * p.sq) - (q.y - 6.4f * q.s * q.sq)) / p.s;       /* the top of the head, design units a frame */
        float ax = clampf(vx - pvx, -3, 3), ay = clampf(vy - pvy, -3, 3);
        tv += (-ax * 0.2f - vx * 0.04f - tilt) * 0.24f; tv *= 0.80f; tilt += tv;       /* it tips back when the body starts, forward when it stops */
        if (pvy > 0.3f && ay < -0.4f) tv += (p.look_x < 0 ? -1.0f : 1.0f) * fminf(-ay, 3.0f) * 0.06f;   /* [fix] a landing knocks it: it tips toward where the pet looks and rocks back */
        lv += (clampf(ay * 1.1f, -0.3f, 2.2f) - lift) * 0.26f; lv *= 0.78f; lift += lv;   /* the head drops away under it: the cap hangs, then lands and bounces */
        pvx = vx; pvy = vy; q = p;
    }
    p.cap_tilt += clampf(tilt, -0.5f, 0.5f); p.cap_lift += clampf(lift, -0.2f, 2.0f);
    rig_pet_draw(&p);
    if (out) *out = p;
}

/* mayor.c - MAYOR GIGGS, drawn natively in the toolkit style.
 *
 * A round turkey with Mad Hatter energy: tall lavender top hat (no card),
 * wild white hair, peach head, orange beak, red wattle on a spring, teal tail
 * coat, magenta bow tie, wing-hands and a tail fan that opens on emotions.
 * Local design space: feet at (0,0), y up is negative, about 66 units tall
 * to the hat top. Everything is drawn through the world camera (wd.h).
 *
 * 2026-12: the acting layer (mayor_play: follow-through from the motion itself), a walk and a hurry
 * with planted feet and a bird's head, a turn through a front view, hands that go to a world point,
 * three more faces, a sweat bead, and close-up detail by zoom. A Mayor whose new fields are all zero
 * and who is drawn small is drawn exactly as before (set mayor_lod = 0 to compare pixel for pixel).
 */
#include "mayor.h"
#include "wd.h"
#include <math.h>

float mayor_hand_x[2], mayor_hand_y[2];
float mayor_head_x, mayor_head_y;
float mayor_beak_x, mayor_beak_y, mayor_hat_x, mayor_hat_y, mayor_foot_x[2], mayor_foot_y[2];
float mayor_eye_x[2], mayor_eye_y[2], mayor_eye_r;
#ifndef CAST_LOD_DEFAULT
#define CAST_LOD_DEFAULT -1
#endif
int mayor_lod = CAST_LOD_DEFAULT;

#define PI 3.14159265f
static const Mayor *M;
static float sqx, sqy;   /* squash */
static float fr;         /* front view 0..1 */
static float bdy;        /* body_dy: added to every local y above the feet */
static float live;       /* 1 = the idle life is on, 0 = a dead stop */
static float breath;
static float dt;         /* close-up detail 0..1 */

static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float c01(float v) { return clampf(v, 0, 1); }
static float mixf(float a, float b, float u) { return a + (b - a) * u; }
/* side-view value a, front-view value b (exactly a while front == 0) */
#define FR(a, b) ((a) + ((b) - (a)) * fr)

/* local -> world */
static float WX(float lx, float ly) {
    float sx = lx * sqx - ly * M->lean;           /* lean = shear of the upper body */
    return M->x + sx * M->flip * M->s;
}
static float WXK(float lx, float ly, float k) {   /* the same with part of the lean (k = 0: a foot on the ground does not shear) */
    float sx = lx * sqx - ly * M->lean * k;
    return M->x + sx * M->flip * M->s;
}
static float WY(float lx, float ly) { (void)lx; return M->y + (ly + bdy) * sqy * M->s; }
/* [fix] a point of a walking foot (the ankle, the toes): its height is not scaled by the squash, the way its place on
 * the ground already was not, so a planted foot does not bob while the body breathes and squashes over it */
static float WYG(float ly) { return M->y + ly * M->s; }
static float WR(float r) { return r * M->s; }
static void B(float lx, float ly, float rx, float ry, float rot, uint8_t c, int fl) {
    wd_blob(WX(lx, ly), WY(lx, ly), WR(rx) * sqx, WR(ry) * sqy, rot * M->flip, c, fl);
}
static void BO(float lx, float ly, float rx, float ry, float rot, uint8_t c, uint8_t ol, int fl) {
    wd_blob_ol(WX(lx, ly), WY(lx, ly), WR(rx) * sqx, WR(ry) * sqy, rot * M->flip, c, ol, fl);
}
static void T(float ax, float ay, float bx, float by, float cx, float cy, uint8_t c) {
    wd_tri(WX(ax, ay), WY(ax, ay), WX(bx, by), WY(bx, by), WX(cx, cy), WY(cx, cy), c);
}
static void L(float ax, float ay, float bx, float by, float w, uint8_t c) {
    wd_line(WX(ax, ay), WY(ax, ay), WX(bx, by), WY(bx, by), WR(w), c);
}
static void Q(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy, uint8_t c, uint8_t ol) {
    wd_quad(WX(ax, ay), WY(ax, ay), WX(bx, by), WY(bx, by), WX(cx, cy), WY(cx, cy), WX(dx, dy), WY(dx, dy), c, ol);
}

#define TEAL   PAL_PAINT(PAINT_TEAL, 1)
#define TEALD  PAL_PAINT(PAINT_TEAL, 0)
#define TEALL  PAL_PAINT(PAINT_TEAL, 2)
#define LAV    PAL_PAINT(PAINT_LAVENDER, 1)
#define LAVL   PAL_PAINT(PAINT_LAVENDER, 2)
#define LAVD   PAL_PAINT(PAINT_LAVENDER, 0)
#define MAG    PAL_PAINT(PAINT_MAGENTA, 1)
#define MAGL   PAL_PAINT(PAINT_MAGENTA, 2)
#define MAGD   PAL_PAINT(PAINT_MAGENTA, 0)
#define PEACH  PAL_SKIN(SKIN_PEACH, 2)
#define PEACHM PAL_SKIN(SKIN_PEACH, 1)
#define BEAK   PAL_PAINT(PAINT_TANGERINE, 1)
#define BEAKD  PAL_PAINT(PAINT_TANGERINE, 0)
#define BEAKL  PAL_PAINT(PAINT_HONEY, 2)
#define RED    PAL_PAINT(PAINT_CHERRY, 1)
#define REDD   PAL_PAINT(PAINT_CHERRY, 0)
#define HAIR   PAL_WHITE
#define HAIRD  PAL_PAINT(PAINT_SILVER, 2)
#define INK    PAL_PAINT(PAINT_JET, 1)
#define FEATH1 PAL_PAINT(PAINT_CARAMEL, 1)
#define FEATH2 PAL_PAINT(PAINT_CHOCOLATE, 2)
#define FEATH3 PAL_PAINT(PAINT_RUST, 2)
#define TIP    PAL_PAINT(PAINT_BONE, 2)
#define PANTS  PAL_PAINT(PAINT_CHARCOAL, 2)
#define GOLD   PAL_UI_GOLD

/* everything the drawing and the hand helpers share */
static void setup(const Mayor *m) {
    M = m;
    live = 1.0f - c01(m->still);
    breath = sinf(m->t * 0.16f) * live;
    sqy = m->squash * (1.0f + 0.02f * breath);
    sqx = 1.0f / sqrtf(sqy);
    fr = c01(m->front);
    bdy = m->body_dy;
    dt = mayor_lod == 0 ? 0 : mayor_lod > 0 ? 1 : c01((m->s * wd_z - 2.6f) / 0.9f);
}

static void tail_fan(float t) {
    float hipx = -1.5f * (1.0f - fr), hipy = -17;
    float spread = 0.55f + M->fan * 0.95f;              /* half-angle */
    float len = 15 + M->fan * 9;
    int n = 9;
    static const uint8_t cols[3] = { FEATH1, FEATH2, FEATH3 };
    for (int i = 0; i < n; i++) {
        float u = (float)i / (n - 1) * 2 - 1;           /* -1..1 */
        float a = -1.5708f + u * spread;
        a += 0.035f * live * sinf(t * 0.23f + i * 0.9f); /* breathing ripple */
        a += M->flutter * 0.09f * sinf(t * 1.9f + i * 1.3f);
        a += M->fan_kick * (0.7f + 0.3f * (float)((i * 5) % 3));   /* the follow-through: a ripple, feather by feather */
        float l = len * (1.0f - 0.18f * fabsf(u));
        float cx = hipx + cosf(a) * l * 0.55f, cy = hipy + sinf(a) * l * 0.55f;
        uint8_t c = cols[(i + 1) % 3];
        /* rotation of the feather's long axis (local, before flip) */
        B(cx, cy, 3.4f, l * 0.55f, a + 1.5708f, c, WB_ALL);
        float tx = hipx + cosf(a) * l * 0.98f, ty = hipy + sinf(a) * l * 0.98f;
        B(tx, ty, 2.6f, 1.8f, a + 1.5708f, TIP, WB_OUT);
        float ex = hipx + cosf(a) * l * 0.82f, ey = hipy + sinf(a) * l * 0.82f;
        B(ex, ey, 2.2f, 0.7f, a + 1.5708f, FEATH2, 0);
        if (dt > 0.2f) {                                 /* close-up: the shaft, then two barbs (the fine lines come in one kind at a time as the camera closes) */
            float ca = cosf(a), sa = sinf(a);
            L(hipx + ca * l * 0.3f, hipy + sa * l * 0.3f, hipx + ca * l * 0.76f, hipy + sa * l * 0.76f, 0.3f * dt, wd_lt(c));
            if (dt > 0.6f) for (int k = -1; k <= 1; k += 2)
                L(hipx + ca * l * 0.6f, hipy + sa * l * 0.6f, hipx + ca * l * 0.5f - sa * k * 1.9f, hipy + sa * l * 0.5f + ca * k * 1.9f, 0.25f * dt, wd_dk(c));
        }
    }
}

/* one arm: side -1 = far arm, +1 = near arm. The angle: 0 = hanging, 1.57 = straight forward, 3 = up.
 * A hand with an aim goes to its world point instead (the arm stretches to get there). */
static void arm_solve(int side, float t, float *oshx, float *oshy, float *oa, float *olen) {
    int idx = side > 0;
    float shx = side > 0 ? 6.5f : -6.0f, shy = -23.5f;
    shx = shx + (side * 6.3f - shx) * fr;
    float len = 8.0f + (side > 0 ? M->reach : M->reachL);
    float a = 1.5708f - (side > 0 ? M->armR : M->armL);   /* local angle (0 = +x) */
    float fl = M->flutter * 0.25f * sinf(t * 2.1f + side);
    a -= fl;
    if (M->aim[idx]) {
        float ty = (M->aim_y[idx] - M->y) / (sqy * M->s) - bdy;
        float tx = ((M->aim_x[idx] - M->x) / (M->flip * M->s) + ty * M->lean) / sqx;
        float dx = tx - shx, dy = ty - shy;
        len = clampf(sqrtf(dx * dx + dy * dy), 2.0f, 26.0f);
        a = atan2f(dy, dx);
    }
    *oshx = shx; *oshy = shy; *oa = a; *olen = len;
}
/* A continuous sleeve: outline the two joined links, then fill their
 * shared elbow. Palm anchors remain those returned by arm_solve. */
static void wing_link(float ax,float ay,float bx,float by,float ra,float rb,uint8_t c) {
    float dx=bx-ax,dy=by-ay,d=sqrtf(dx*dx+dy*dy);
    float nx=d>0.001f?-dy/d:0,ny=d>0.001f?dx/d:1;
    wd_quad(ax+nx*ra,ay+ny*ra,bx+nx*rb,by+ny*rb,bx-nx*rb,by-ny*rb,ax-nx*ra,ay-ny*ra,c,0);
    wd_blob(ax,ay,ra,ra,0,c,0);wd_blob(bx,by,rb,rb,0,c,0);
}
static void wing_sleeve(float sx,float sy,float ex,float ey,float hx,float hy,float th,uint8_t ol,uint8_t c) {
    float x0=WX(sx,sy),y0=WY(sx,sy),x1=WX(ex,ey),y1=WY(ex,ey),x2=WX(hx,hy),y2=WY(hx,hy);
    float a=WR(3.15f*th),b=WR(2.75f*th),w=WR(2.02f*th),o=1.0f/wd_z;
    wing_link(x0,y0,x1,y1,a+o,b+o,ol);wing_link(x1,y1,x2,y2,b+o,w+o,ol);
    wing_link(x0,y0,x1,y1,a,b,c);wing_link(x1,y1,x2,y2,b,w,c);
    if(dt>.15f)wd_line(x0,y0-a*.28f,x1,y1-b*.28f,WR(.52f*th),wd_lt(c));
}
static void arm(int side, float t, int front) {
    float shx, shy, a, len;
    arm_solve(side, t, &shx, &shy, &a, &len);
    float hx = shx + cosf(a) * len, hy = shy + sinf(a) * len;
    /* a plush wing-sleeve: when stretched it stays thick and rubbery */
    float th = front ? 1.0f : 0.88f;
    uint8_t ol = PAL_PAINT(PAINT_JET, 1);
    uint8_t mcol = front ? TEAL : TEALD;
    float ex=shx,ey=shy;
    if(M->articulated){
        float bend=(1.85f*cosf(a)+.65f*side*sinf(a))*clampf(len/6.0f,0,1)*clampf((27-len)/14,.25f,1);
        ex=shx+cosf(a)*len*.48f-sinf(a)*bend;
        ey=shy+sinf(a)*len*.48f+cosf(a)*bend;
        wing_sleeve(shx,shy,ex,ey,hx,hy,th,ol,mcol);
        a=atan2f(hy-ey,hx-ex);
    }else{
        wd_plush(WX(shx,shy),WY(shx,shy),WX(hx,hy),WY(hx,hy),WR(3.4f*th),ol,mcol);
        BO(shx,shy,3.6f*th,3.4f*th,0,mcol,ol,WB_SHADE);
    }
    if(front){
        float u=M->articulated?.73f:.86f;
        float cx=ex+(hx-ex)*u,cy=ey+(hy-ey)*u;
        BO(cx,cy,M->articulated?2.15f:2.6f,2.2f,M->articulated?a:0,PAL_WHITE,ol,WB_SHADE);
        if (dt > 0) B(cx + sinf(a) * 0.9f, cy - cosf(a) * 0.9f, 0.55f * dt, 0.55f * dt, 0, GOLD, WB_OUT);   /* close-up: a cuff link */
    }
    /* A folded wing-hand has one palm and a short connected feather edge.
     * Keep the gripping point hx/hy unchanged for all existing props. */
    float spread = 0.23f + 0.17f * clampf(M->grip,0,1);
    for (int k=-1;k<=1;k++) {
        float fa=a+k*spread, fx=hx+cosf(fa)*2.05f, fy=hy+sinf(fa)*2.05f;
        B(fx,fy,1.45f,2.55f,fa+1.5708f,k==0?FEATH1:FEATH3,WB_OUT|WB_SHADE);
    }
    BO(hx+cosf(a)*0.55f,hy+sinf(a)*0.55f,2.65f,2.25f,a,FEATH1,ol,WB_SHADE);
    if (dt>0.4f) for (int k=-1;k<=1;k+=2) {
        float fa=a+k*spread;
        L(hx+cosf(fa)*1.9f,hy+sinf(fa)*1.9f,hx+cosf(fa)*3.55f,hy+sinf(fa)*3.55f,0.27f,FEATH3);
    }
    int idx = side > 0 ? 1 : 0;
    mayor_hand_x[idx] = WX(hx, hy);
    mayor_hand_y[idx] = WY(hx, hy);
}

/* one leg and its foot: i = 0 far, 1 near */
static void leg(int i) {
    float side = i ? 1.0f : -1.0f;
    float lx = side * 3.4f;
    float lift = side > 0 ? M->step : -M->step;
    float ly = lift > 0 ? -lift : 0;
    float lg = i ? M->legR : M->legL, ft = i ? M->footR : M->footL;
    float toe = 0.8f * (1.0f - fr);
    uint8_t ink = PAL_PAINT(PAINT_JET, 1), dk = PAL_PAINT(PAINT_TANGERINE, 0), li = PAL_PAINT(PAINT_TANGERINE, 2);
    if (!M->articulated && lg == 0 && ft == 0 && M->body_dy == 0) {       /* standing (or the old `step`): the old leg, exactly */
        wd_tube(WX(lx, -9 + ly * 0.3f), WY(lx, -9 + ly * 0.3f), WX(lx, -2 + ly), WY(lx, -2 + ly), WR(1.1f), WR(0.9f), ink, dk, BEAK, li);
        for (int k = -1; k <= 1; k++) wd_tube(WX(lx, -1.5f + ly), WY(lx, -1.5f + ly), WX(lx + k * 2.4f + toe, -0.2f + ly), WY(lx + k * 2.4f + toe, -0.2f + ly), WR(0.75f), WR(0.55f), ink, dk, BEAK, BEAK);
        B(lx, -9.5f + ly * 0.4f, 3.4f, 3.6f, 0, PANTS, WB_ALL);
        mayor_foot_x[i] = WX(lx, -2 + ly); mayor_foot_y[i] = WY(lx, -2 + ly);
        return;
    }
    /* a walking leg: the foot is where the gait put it; the joint bends backward, the way a bird's does */
    float save = bdy; bdy = 0;                          /* the feet are on the ground, whatever the body does */
    float ax = (lx + lg) / sqx, ay = -2 + ly - ft;      /* the ankle: its place on the ground does not breathe with the squash */
    float kx = lx, ky = -9 + save + (ly - ft) * 0.3f;   /* the top of the leg, inside the trousers */
    float dx = ax - kx, dy = ay - ky, d = sqrtf(dx * dx + dy * dy), Lh = 3.5f;
    float jx = (kx + ax) * 0.5f, jy = (ky + ay) * 0.5f;
    if (d < 2 * Lh && d > 0.01f) { float b = sqrtf(Lh * Lh - d * d * 0.25f); jx -= dy / d * b; jy += dx / d * b; }
    wd_tube(WX(kx, ky), WY(kx, ky), WXK(jx, jy, 0.5f), WY(jx, jy), WR(1.1f), WR(1.0f), ink, dk, BEAK, li);
    wd_tube(WXK(jx, jy, 0.5f), WY(jx, jy), WXK(ax, ay, 0), WYG(ay), WR(1.0f), WR(0.9f), ink, dk, BEAK, li);
    float q = c01((ft + (lift > 0 ? lift : 0)) / 2.6f);                 /* a lifted foot: the toes gather and hang */
    for (int k = -1; k <= 1; k++) {
        float tx = ax + (k * 2.4f + toe) * (1 - 0.55f * q) + 0.7f * q, ty = ay + 1.8f + 1.3f * q;
        wd_tube(WXK(ax, ay + 0.5f, 0), WYG(ay + 0.5f), WXK(tx, ty, 0), WYG(ty), WR(0.75f), WR(0.55f), ink, dk, BEAK, BEAK);
    }
    mayor_foot_x[i] = WXK(ax, ay, 0); mayor_foot_y[i] = WYG(ay);
    bdy = save;
    B(lx + lg / sqx * 0.12f, -9.5f + (ly - ft) * 0.25f, 3.4f, 3.6f, 0, PANTS, WB_ALL);
}

void mayor_draw(const Mayor *m) {
    setup(m);
    float t = m->t;
    int far_front = fr > 0.5f;                 /* facing us: both wings are in front of the coat */
    float lit = (far_front && m->flip < 0) ? -1.0f : 1.0f;   /* highlights stay on the lit side through a turn */

    /* --- tail fan (behind everything) --- */
    tail_fan(t);

    /* --- far arm --- */
    if (!far_front) arm(-1, t, 0);

    /* --- legs + feet --- */
    leg(0); leg(1);

    /* --- coat tails --- */
    {
        float tl = m->tails * 3.4f, tu = fabsf(m->tails) * 1.6f;
        T(-8, -16, -1, -16, -5.5f + tl, FR(-5.0f, -5.5f) - tu, TEALD);
        T(8, -16, 1, -16, 5.5f + tl, -5.5f - tu, TEALD);
    }

    /* --- body: round teal coat --- */
    B(0, -17.5f, 10.5f, 10.0f, 0, TEAL, WB_ALL);
    /* shirt front + lapels */
    float shf = FR(1.2f, 0.0f);
    B(shf, -19, 4.0f, 7.0f, 0, PAL_WHITE, WB_OUT | WB_SHADE);
    T(FR(-2.5f, -3.65f), -26, FR(1.0f, -0.25f), -26, FR(-1.0f, -2.2f), -16, TEALL);
    T(FR(4.8f, 3.65f), -26, FR(1.5f, 0.25f), -26, FR(3.4f, 2.2f), -16, TEALL);
    B(shf, -16, 0.9f, 0.9f, 0, GOLD, WB_OUT);
    B(shf, -12.8f, 0.9f, 0.9f, 0, GOLD, WB_OUT);
    if (dt > 0) {                              /* close-up: the lapel edges, a shirt pleat, buttons with a shine and a thread */
        if (dt > 0.3f) {
            L(FR(-2.5f, -3.65f), -26, FR(-1.0f, -2.2f), -16, 0.3f * dt, TEALD);
            L(FR(4.8f, 3.65f), -26, FR(3.4f, 2.2f), -16, 0.3f * dt, TEALD);
        }
        if (dt > 0.5f) L(shf, -22.5f, shf, -17.4f, 0.25f * dt, PAL_GRAY_L);
        for (int k = 0; k < 2; k++) {
            float by = k ? -12.8f : -16;
            B(shf - 0.3f * lit, by - 0.3f, 0.32f * dt, 0.32f * dt, 0, PAL_WHITE, 0);
            if (dt > 0.7f) L(shf - 0.3f, by + 0.25f, shf + 0.3f, by + 0.25f, 0.2f * dt, PAL_PAINT(PAINT_CARAMEL, 0));
        }
        if (dt > 0.8f) L(-7.2f, -12.5f, -4.4f, -12.0f, 0.3f * dt, TEALD);      /* a pocket flap */
    }

    /* --- neck --- */
    B(FR(0.5f, 0.0f), -26.5f, 3.4f, 3.0f, 0, PEACHM, WB_OUT | WB_SHADE);

    /* --- head --- */
    float hx = FR(0.6f, 0.0f) + m->head_dx * (1.0f - fr), hy = -33.5f + m->head_dy + 0.4f * breath;
    mayor_head_x = WX(hx, hy);
    mayor_head_y = WY(hx, hy);
    float ht = m->head_tilt;
    if (m->articulated || fabsf(m->head_dx) > 2.0f || fabsf(m->head_dy) > 2.0f)          /* neck follows restrained turns too */
        wd_plush(WX(FR(0.5f, 0.0f), -26.0f), WY(0, -26.0f), WX(hx - 0.6f, hy + 4.5f), WY(0, hy + 4.5f), WR(3.0f), PAL_RAMP(RAMP_PEACH, 2), PEACHM);

    /* wild white hair behind the head (bounces with lag) */
    float hb = 0.6f * live * sinf(t * 0.16f - 0.8f) + m->hair_kick;
    float hdx = m->hair_dx;
    for (int i = 0; i < 7; i++) {
        float a = 3.14159f + (float)i / 6 * 3.14159f;   /* back half circle */
        float r = 7.5f + (i % 2) * 1.2f;
        float px = hx - (1.0f - fr) + cosf(a) * r * 1.05f + hdx * (i % 2 ? 1.0f : 0.6f), py = hy - 1.5f + sinf(a) * r * 0.55f + hb * (i % 3 == 0 ? 1 : 0.5f);
        B(px, py, 3.2f, 2.6f, a, (i & 1) ? HAIR : HAIRD, WB_ALL);
    }
    B(hx - 7.8f + hdx, hy + FR(1.5f, 1.25f) + hb, FR(3.0f, 2.8f), FR(3.8f, 3.6f), 0.4f, lit > 0 ? HAIR : HAIRD, WB_ALL);  /* side puff */
    B(hx + 7.8f + hdx, hy + FR(1.0f, 1.25f) + hb, FR(2.6f, 2.8f), FR(3.4f, 3.6f), -0.4f, lit > 0 ? HAIRD : HAIR, WB_ALL);

    BO(hx, hy, 7.6f, 7.2f, ht, PEACH, PAL_RAMP(RAMP_PEACH, 2), WB_ALL);
    const float hy0 = hy, tip = m->head_pitch;     /* the face goes up the ball; the hat tips back behind it */
    hy += 1.7f * tip;
    /* snood: little red droop over the beak */
    B(hx + FR(2.2f, 0.0f), hy - 1.6f, 1.1f, 2.4f, (0.35f + 0.1f * live * sinf(t * 0.2f)) * (1.0f - fr), RED, WB_OUT | WB_SHADE);

    /* eyes */
    int ex_ = m->expr;
    float ex = hx + FR(1.6f, 0.0f), ey = hy - 1.2f;
    float es = 1.0f + m->eye_pop * 0.45f;
    float esp = FR(3.0f, 3.2f);
    float lkx = m->look_x, lky = m->look_y;
    if (ex_ == MX_GUILTY && lkx == 0 && lky == 0) { lkx = -0.95f; lky = 0.25f; }   /* the glance goes away from whoever he faces */
    mayor_eye_r = 0;
    for (int s = -1; s <= 1; s += 2) {
        float cx = ex + s * esp, cy = ey;
        float rx = 2.3f * es, ry = 2.8f * es;
        if (ex_ == MX_HAPPY) {
            L(cx - 1.8f, cy + 0.6f, cx, cy - 1.0f, 0.9f, INK);
            L(cx, cy - 1.0f, cx + 1.8f, cy + 0.6f, 0.9f, INK);
            continue;
        }
        if (ex_ == MX_GRIN) {                           /* bigger, rounder arcs: the eyes are squeezed shut by the grin */
            L(cx - 2.2f, cy + 0.9f, cx - 1.0f, cy - 0.9f, 1.0f, INK);
            L(cx - 1.0f, cy - 0.9f, cx + 1.0f, cy - 0.9f, 1.0f, INK);
            L(cx + 1.0f, cy - 0.9f, cx + 2.2f, cy + 0.9f, 1.0f, INK);
            continue;
        }
        float lid = m->blink;
        if (ex_ == MX_SMUG && lid < 0.45f) lid = 0.45f;
        if (ex_ == MX_SQUINT && lid < 0.55f) lid = 0.55f;
        if (ex_ == MX_GUILTY && lid < 0.3f) lid = 0.3f;
        if (lid > 0.85f) {
            L(cx - rx, cy + 0.3f, cx + rx, cy + 0.3f, 0.9f, INK);
            if (dt > 0.3f) for (int k = -1; k <= 1; k++) L(cx + k * rx * 0.6f, cy + 0.3f, cx + k * rx * 0.75f, cy + 1.1f, 0.3f * dt, INK);   /* close-up: lashes */
            continue;
        }
        B(cx, cy, rx, ry, 0, PAL_WHITE, WB_OUT);
        float pr = (ex_ == MX_SHOCK ? 0.8f : ex_ == MX_BLANK ? 0.6f : ex_ == MX_GUILTY ? 1.1f : ex_ == MX_FIXED ? 1.05f : 1.35f) * (es > 1.2f ? 0.85f : 1.0f);
        float pxo = lkx * (rx - pr - 0.3f), pyo = lky * (ry - pr - 0.3f);
        if (dt > 0 && ex_ != MX_SHOCK && ex_ != MX_BLANK)             /* close-up: a thin brown iris round the pupil */
            B(cx + pxo * 0.95f, cy + pyo * 0.95f, pr + 0.36f * dt, (pr + 0.36f * dt) * 1.13f, 0, PAL_PAINT(PAINT_CARAMEL, 1), 0);
        B(cx + pxo, cy + pyo, pr, pr * 1.15f, 0, INK, 0);
        { const int e = s > 0; mayor_eye_x[e] = WX(cx + pxo, cy + pyo); mayor_eye_y[e] = WY(cx + pxo, cy + pyo); mayor_eye_r = WR(pr) * sqx; }
        if (ex_ != MX_BLANK) B(cx + pxo - pr * 0.35f, cy + pyo - pr * 0.45f, pr * 0.35f, pr * 0.35f, 0, PAL_WHITE, 0);
        if (dt > 0 && ex_ != MX_BLANK && ex_ != MX_SHOCK)             /* close-up: the second, small shine */
            B(cx + pxo + pr * 0.42f, cy + pyo + pr * 0.5f, pr * 0.2f * dt, pr * 0.2f * dt, 0, PAL_WHITE, 0);
        if (lid > 0.02f) {
            /* eyelid: peach band drawn from the top */
            float lh = ry * 2 * lid;
            BO(cx, cy - ry + lh * 0.5f - 0.3f, rx + 0.3f, lh * 0.5f + 0.3f, 0, PEACH, PAL_RAMP(RAMP_PEACH, 2), WB_OUT);
            if (dt > 0.25f) L(cx - rx * 0.95f, cy - ry + lh - 0.2f, cx + rx * 0.95f, cy - ry + lh - 0.2f, 0.4f * dt, INK);   /* close-up: the lash line of a lowered lid */
        } else if (dt > 0.45f) {                        /* close-up: an upper lid line */
            L(cx - rx * 0.92f, cy - ry * 0.5f, cx - rx * 0.45f, cy - ry * 0.93f, 0.4f * dt, INK);
            L(cx - rx * 0.45f, cy - ry * 0.93f, cx + rx * 0.45f, cy - ry * 0.93f, 0.4f * dt, INK);
            L(cx + rx * 0.45f, cy - ry * 0.93f, cx + rx * 0.92f, cy - ry * 0.5f, 0.4f * dt, INK);
        }
    }
    /* brows: bushy white */
    for (int s = -1; s <= 1; s += 2) {
        float cx = ex + s * esp, cy = ey - 3.6f * es - m->brow_up * 1.5f;
        float tilt = 0;
        if (ex_ == MX_ANGRY || ex_ == MX_SQUINT) tilt = -0.35f * s;
        if (ex_ == MX_WORRY) tilt = 0.4f * s;
        if (ex_ == MX_GUILTY) { tilt = (s < 0 ? 0.5f : 0.2f) * s; cy += s < 0 ? -1.0f : 0.3f; }   /* uneven: one brow climbs */
        if (ex_ == MX_GRIN) { tilt = -0.18f * s; cy -= 0.9f; }
        if (ex_ == MX_BLANK) cy += 0.5f;
        if (ex_ == MX_FIXED) { tilt = 0.24f * s; cy -= 0.7f; }
        B(cx, cy, 2.4f, 0.9f, tilt, HAIR, WB_OUT);
    }
    /* blush */
    B(hx - FR(3.4f, 4.8f), hy + FR(2.6f, 2.5f), FR(1.4f, 1.3f), 0.8f, 0, PAL_PAINT(PAINT_ROSE, 2), 0);
    B(hx + FR(6.0f, 4.8f), hy + FR(2.4f, 2.5f), FR(1.2f, 1.3f), 0.8f, 0, PAL_PAINT(PAINT_ROSE, 2), 0);
    const int grin = ex_ == MX_GRIN || ex_ == MX_FIXED; const float gmin = ex_ == MX_FIXED ? 0.28f : 0.55f;
    if (grin) {                                         /* the cheeks ride up under the eyes */
        B(hx - FR(3.4f, 4.8f), hy + 1.9f, 1.7f, 1.0f, 0, PAL_PAINT(PAINT_ROSE, 2), 0);
        B(hx + FR(6.0f, 4.8f), hy + 1.8f, 1.5f, 1.0f, 0, PAL_PAINT(PAINT_ROSE, 2), 0);
    }

    /* the sweat bead: it runs down the temple, drops off, and the next one starts */
    if (m->sweat > 0.02f) {
        float ph = fmodf(t * 0.22f + 700.0f, 7.0f), sz = c01(m->sweat) * (ph < 0.8f ? ph / 0.8f : ph > 5.6f ? (7.0f - ph) / 1.4f : 1.0f);
        float sxl = hx - FR(5.6f, 6.2f) - ph * 0.22f, syl = hy - 4.6f + ph * 1.15f;
        if (sz > 0.15f) {
            BO(sxl, syl, 1.05f * sz, 1.55f * sz, 0, PAL_PAINT(PAINT_SKY, 2), INK, WB_OUT);
            B(sxl - 0.3f * lit, syl - 0.45f, 0.32f * sz, 0.42f * sz, 0, PAL_WHITE, 0);
        }
    }

    /* beak + wattle */
    float bx = hx + FR(3.4f, 0.0f), by = hy + 1.0f;
    float open = m->mouth;
    float btip = 0.6f * (1.0f - fr);
    /* wattle on a spring: idle sway + kicks from the shots */
    float wa = 0.12f * live * (1.0f - fr) * sinf(t * 0.21f) + m->wattle;
    float w1x = bx - 0.6f * (1.0f - fr) + sinf(wa) * 2.6f, w1y = by + 2.6f + cosf(wa) * 2.6f;
    float wa2 = wa * 1.6f + 0.08f * live * (1.0f - fr) * sinf(t * 0.37f);
    float w2x = w1x + sinf(wa2) * 2.4f, w2y = w1y + cosf(wa2) * 2.4f;
    if (grin) { float g = open > gmin ? open : gmin; w1y += 0.6f + g * 2.9f; w2y += 0.6f + g * 2.9f; }   /* the wattle hangs under the open beak */
    B(w1x, w1y, 1.6f, 2.2f, -wa, RED, WB_ALL);
    B(w2x, w2y, 1.4f, 1.8f, -wa2, RED, WB_ALL);
    if (dt > 0) B(w1x - 0.45f * lit, w1y - 0.7f, 0.4f * dt, 0.55f * dt, -wa, PAL_PAINT(PAINT_CHERRY, 2), 0);   /* close-up: a wet shine */
    if (grin) {
        /* a real grin: the lower beak drops and widens, the mouth shows dark with a tongue in it, the corners pull up */
        float g = open > gmin ? open : gmin, mx_ = bx + btip * 0.45f, my_ = by + 1.1f + g * 1.25f;
        BO(mx_, my_, 2.7f + 0.3f * g, 1.0f + g * 1.75f, 0, BEAK, BEAKD, WB_OUT | WB_SHADE);           /* the lower beak: a scoop */
        B(mx_, my_ - 0.25f, 2.0f + 0.3f * g, 0.45f + g * 1.4f, 0, REDD, 0);                            /* the dark of the mouth */
        B(mx_ + 0.1f, my_ + 0.25f + g * 0.75f, 1.2f, 0.3f + 0.45f * g, 0, PAL_PAINT(PAINT_ROSE, 1), 0); /* the tongue */
        L(bx - 2.6f, by + 0.7f, bx - 3.6f, by - 0.4f, 0.45f, INK);                                     /* the corners pull up into the cheeks */
        L(bx + 2.8f, by + 0.7f, bx + 3.6f, by - 0.3f, 0.45f, INK);
        T(bx - 2.4f, by - 1.6f, bx + 2.6f, by - 0.9f, bx + 2 * btip, by + 1.2f, BEAKD);                 /* upper beak, lifted */
        T(bx - 1.8f, by - 1.2f, bx + 2.0f, by - 0.8f, bx + 1.7f * btip, by + 0.6f, BEAK);
    } else {
        /* lower beak (opens) */
        T(bx - 1.6f, by + 0.6f, bx + 1.6f, by + 0.6f, bx + btip, by + 1.6f + open * 2.6f, BEAKD);
        if (dt > 0 && open > 0.3f) B(bx + btip * 0.6f, by + 1.0f + open * 0.8f, 0.9f * dt, (0.2f + open * 0.7f) * dt, 0, REDD, 0);   /* close-up: the inside of the mouth */
        /* upper beak */
        T(bx - FR(2.2f, 2.3f), by - FR(1.3f, 1.0f), bx + FR(2.4f, 2.3f), by - FR(0.6f, 1.0f), bx + 2 * btip, by + 1.6f - open * 0.4f, BEAKD);
        T(bx - FR(1.6f, 1.7f), by - FR(0.9f, 0.7f), bx + FR(1.8f, 1.7f), by - FR(0.5f, 0.7f), bx + FR(1.0f, 0.0f), by + 1.0f - open * 0.4f, BEAK);
        if (ex_ == MX_GUILTY) L(bx - 1.7f, by + 0.5f, bx - 3.1f, by + 1.1f, 0.4f, INK);                 /* the corner of a smile that is not one */
    }
    B(bx - 0.5f * lit, by - 0.6f, 0.6f, 0.4f, 0, BEAKL, 0);
    if (dt > 0) B(bx + FR(0.7f, 0.0f) + 0.5f * fr, by - 0.35f, 0.26f * dt, 0.2f * dt, 0, BEAKD, 0);    /* close-up: a nostril */
    mayor_beak_x = WX(bx + btip, by + 1.6f); mayor_beak_y = WY(0, by + 1.6f);

    /* --- top hat (tilted, lags behind the head) --- */
    {
        float ha = ht + m->hat_tilt + 0.12f * (1.0f - fr);
        float cx = hx - 0.4f * (1.0f - fr), cy = hy0 - 6.2f + 2.0f * tip;
        float hh = (15.0f + m->hat_stretch) * (1.0f + 0.30f * tip), wb = 5.6f, wt = 6.6f;
        float ux = sinf(ha), uy = -cosf(ha);      /* up vector */
        float rx = cosf(ha), ry = sinf(ha);       /* right vector */
        float ax_ = cx - rx * wb, ay_ = cy - ry * wb, bx_ = cx + rx * wb, by_ = cy + ry * wb;
        float tx = cx + ux * hh, ty = cy + uy * hh;
        float qx = tx + rx * wt, qy = ty + ry * wt, dx = tx - rx * wt, dy = ty - ry * wt;
        wd_quad(WX(ax_, ay_), WY(ax_, ay_), WX(bx_, by_), WY(bx_, by_), WX(qx, qy), WY(qx, qy), WX(dx, dy), WY(dx, dy), LAV, PAL_PAINT(PAINT_GRAPE, 0));
        if (dt > 0) {                             /* close-up: the far side of the tube falls into shade (the band of shade widens as the camera closes) */
            float e0 = 0.96f - 0.34f * dt, sd = lit;
            Q(cx + sd * rx * wb * e0 + ux * 0.4f, cy + sd * ry * wb * e0 + uy * 0.4f, cx + sd * rx * wb * 0.96f + ux * 0.4f, cy + sd * ry * wb * 0.96f + uy * 0.4f,
              tx + sd * rx * wt * 0.96f - ux * 0.4f, ty + sd * ry * wt * 0.96f - uy * 0.4f, tx + sd * rx * wt * e0 - ux * 0.4f, ty + sd * ry * wt * e0 - uy * 0.4f, LAVD, 0);
        }
        /* highlight stripe */
        float h0x = cx - rx * wb * 0.45f * lit, h0y = cy - ry * wb * 0.45f * lit;
        float h1x = tx - rx * wt * 0.5f * lit, h1y = ty - ry * wt * 0.5f * lit;
        L(h0x + ux * 3, h0y + uy * 3, h1x - ux * 1, h1y - uy * 1, 1.2f, LAVL);
        /* magenta band */
        float b0 = 2.0f, b1 = 4.4f;
        float k0 = wb + (wt - wb) * b0 / hh, k1 = wb + (wt - wb) * b1 / hh;
        wd_quad(WX(cx - rx * k0 + ux * b0, cy - ry * k0 + uy * b0), WY(0, cy - ry * k0 + uy * b0),
                WX(cx + rx * k0 + ux * b0, cy + ry * k0 + uy * b0), WY(0, cy + ry * k0 + uy * b0),
                WX(cx + rx * k1 + ux * b1, cy + ry * k1 + uy * b1), WY(0, cy + ry * k1 + uy * b1),
                WX(cx - rx * k1 + ux * b1, cy - ry * k1 + uy * b1), WY(0, cy - ry * k1 + uy * b1), MAG, 0);
        if (dt > 0) {                             /* close-up: the band has a lit edge, a dark edge and a gold buckle */
            if (dt > 0.35f) {
                L(cx - rx * k1 + ux * b1, cy - ry * k1 + uy * b1, cx + rx * k1 + ux * b1, cy + ry * k1 + uy * b1, 0.35f * dt, MAGL);
                L(cx - rx * k0 + ux * b0, cy - ry * k0 + uy * b0, cx + rx * k0 + ux * b0, cy + ry * k0 + uy * b0, 0.35f * dt, MAGD);
            }
            float gw = dt < 0.5f ? dt * 2 : 1;       /* the buckle grows out of the band */
            float qx0 = FR(1.6f, -1.0f) + 1.0f * (1 - gw), qx1 = qx0 + 2.0f * gw, q0 = b0 - 0.25f * gw, q1 = b1 + 0.25f * gw;
            Q(cx + rx * qx0 + ux * q0, cy + ry * qx0 + uy * q0, cx + rx * qx1 + ux * q0, cy + ry * qx1 + uy * q0,
              cx + rx * qx1 + ux * q1, cy + ry * qx1 + uy * q1, cx + rx * qx0 + ux * q1, cy + ry * qx0 + uy * q1, GOLD, PAL_PAINT(PAINT_CARAMEL, 0));
            float mx_ = (qx0 + qx1) * 0.5f, my_ = (q0 + q1) * 0.5f, iw = 0.4f * gw, ih = 0.7f * gw;
            Q(cx + rx * (mx_ - iw) + ux * (my_ - ih), cy + ry * (mx_ - iw) + uy * (my_ - ih), cx + rx * (mx_ + iw) + ux * (my_ - ih), cy + ry * (mx_ + iw) + uy * (my_ - ih),
              cx + rx * (mx_ + iw) + ux * (my_ + ih), cy + ry * (mx_ + iw) + uy * (my_ + ih), cx + rx * (mx_ - iw) + ux * (my_ + ih), cy + ry * (mx_ - iw) + uy * (my_ + ih), MAG, 0);
        }
        /* top ellipse + brim */
        wd_blob_ol(WX(tx, ty), WY(tx, ty), WR(wt) * sqx, WR(1.6f) * sqy, ha * m->flip, LAVL, PAL_PAINT(PAINT_GRAPE, 0), WB_OUT);
        wd_blob_ol(WX(cx, cy), WY(cx, cy), WR(9.6f) * sqx, WR(2.0f) * sqy, ha * m->flip, LAV, PAL_PAINT(PAINT_GRAPE, 0), WB_OUT | WB_SHADE);
        mayor_hat_x = WX(tx, ty); mayor_hat_y = WY(tx, ty);
    }

    /* --- bow tie --- */
    {
        float cx = FR(1.0f, 0.0f), cy = -25.6f, w = 1.0f + 0.12f * live * sinf(t * 0.3f);
        T(cx, cy, cx - 4.2f * w, cy - 2.4f, cx - 4.2f * w, cy + 2.4f, MAGD);
        T(cx, cy, cx + 4.2f * w, cy - 2.4f, cx + 4.2f * w, cy + 2.4f, MAGD);
        T(cx, cy, cx - 3.4f * w, cy - 1.6f, cx - 3.4f * w, cy + 1.6f, MAG);
        T(cx, cy, cx + 3.4f * w, cy - 1.6f, cx + 3.4f * w, cy + 1.6f, MAG);
        B(cx - 2.2f * lit, cy - 0.7f, 0.6f, 0.4f, 0, MAGL, 0);
        if (dt > 0.55f) for (int k = -1; k <= 1; k += 2) L(cx + k * 1.3f, cy, cx + k * 3.0f * w, cy + 0.9f, 0.25f * dt, MAGD);   /* close-up: the folds of the bow */
        B(cx, cy, 1.2f, 1.2f, 0, MAGL, WB_OUT);
    }

    /* --- near arm (in front) --- */
    if (far_front) arm(-1, t, 1);
    arm(1, t, 1);
}

void mayor_default(Mayor *m, float x, float y, float s, float t) {
    *m = (Mayor){ 0 };
    m->x = x; m->y = y; m->s = s; m->flip = 1; m->t = t;
    m->squash = 1; m->fan = 0.25f; m->flutter = 0.6f;
    m->armL = 0.35f; m->armR = 0.4f;
    /* natural blink every ~2.7 s */
    float bt = fmodf(t + 37.0f, 81.0f);
    m->blink = bt < 3 ? 1.0f - fabsf(bt - 1.5f) / 1.5f : 0;
    if (m->blink > 0) m->blink = m->blink > 0.5f ? 1 : 0.6f;
}

/* ------------------------------------------------------------ hands and props */
void mayor_hand_at(const Mayor *m, int near, float *hx, float *hy) {
    float shx, shy, a, len;
    setup(m);
    arm_solve(near ? 1 : -1, m->t, &shx, &shy, &a, &len);
    float lx = shx + cosf(a) * len, ly = shy + sinf(a) * len;
    if (hx) *hx = WX(lx, ly);
    if (hy) *hy = WY(lx, ly);
}
static int hand_to(Mayor *m, int idx, float tx, float ty, float *hx, float *hy) {
    float ax, ay;
    m->aim[idx] = 1; m->aim_x[idx] = tx; m->aim_y[idx] = ty;
    mayor_hand_at(m, idx, &ax, &ay);
    if (hx) *hx = ax;
    if (hy) *hy = ay;
    return fabsf(ax - tx) + fabsf(ay - ty) < 0.2f * m->s;
}
int mayor_near_hand(Mayor *m, float tx, float ty, float *hx, float *hy) { return hand_to(m, 1, tx, ty, hx, hy); }
int mayor_far_hand(Mayor *m, float tx, float ty, float *hx, float *hy) { return hand_to(m, 0, tx, ty, hx, hy); }

/* ------------------------------------------------------------ the acting layer */
static void spring(float *x, float *v, float target, float k, float damp) { *v += (target - *x) * k; *v *= damp; *x += *v; }
static float head_fwd(const Mayor *p) { return p->flip * ((0.6f + p->head_dx) * (1.0f - c01(p->front)) + 33.5f * p->lean); }
static float facing(const Mayor *p) { return p->flip * (1.0f - c01(p->front)); }

void mayor_solve(MayorFn fn, void *ctx, float t, Mayor *out) {
    enum { N = 26 };
    Mayor p, q;
    float w = 0, wv = 0, ht = 0, htv = 0, hs = 0, hsv = 0, hk = 0, hkv = 0, hd = 0, hdv = 0, fk = 0, fkv = 0,
          tl = 0, tlv = 0, bl = 0, blv = 0, sx = 0, sxv = 0, sy = 0, syv = 0;
    float pbvx = 0, pbvy = 0, phvx = 0, phvy = 0, pturn = 0;
    int blink_age = 99;
    fn(t - N, &q, ctx);
    p = q;
    for (int i = N - 1; i >= 0; i--) {
        fn(t - i, &p, ctx);
        float s = p.s > 0.01f ? p.s : 0.01f;
        /* how the body and the head moved this frame: design units, world directions (x to the right, y down) */
        float bvx = clampf((p.x - q.x) / s, -6, 6);
        float bvy = clampf((p.y - q.y) / s + (p.body_dy - q.body_dy), -6, 6);
        float hvx = clampf(bvx + head_fwd(&p) - head_fwd(&q), -6, 6);
        float hvy = clampf(bvy + (p.head_dy - q.head_dy) - 33.5f * (p.squash - q.squash), -6, 6);
        float bax = clampf(bvx - pbvx, -4, 4), bay = clampf(bvy - pbvy, -4, 4);
        float hax = clampf(hvx - phvx, -4, 4), hay = clampf(hvy - phvy, -4, 4);
        spring(&w, &wv, clampf(-hvx * 0.10f - hax * 0.15f, -1.1f, 1.1f), 0.22f, 0.84f);                      /* the wattle: a pendulum under the beak */
        spring(&ht, &htv, clampf(-hvx * 0.03f - hax * 0.06f - (p.head_tilt - q.head_tilt) * 0.6f, -0.45f, 0.45f), 0.25f, 0.78f);   /* the hat tips back */
        spring(&hs, &hsv, clampf(hvy * 0.25f + hay * 0.4f, -3.2f, 3.5f), 0.30f, 0.74f);                      /* and squashes on a landing */
        spring(&hk, &hkv, clampf(-hvy * 0.2f - hay * 0.3f, -2, 2), 0.22f, 0.80f);                            /* the hair floats and drops */
        spring(&hd, &hdv, clampf(-hvx * 0.12f - hax * 0.2f, -1.6f, 1.6f), 0.22f, 0.80f);
        spring(&fk, &fkv, clampf(-bvx * 0.035f - bax * 0.06f + bay * 0.02f, -0.4f, 0.4f), 0.16f, 0.86f);     /* the tail fan: slow, it ripples longest */
        spring(&tl, &tlv, clampf(-bvx * 0.10f - bax * 0.14f, -0.9f, 0.9f), 0.20f, 0.80f);                    /* the coat tails */
        spring(&bl, &blv, bay * 0.022f, 0.30f, 0.72f);                                                       /* the belly */
        spring(&sx, &sxv, clampf(-bax * 0.45f, -1.8f, 1.8f), 0.28f, 0.74f);                                  /* the head overshoots, then settles */
        spring(&sy, &syv, clampf(-bay * 0.35f, -1.5f, 1.5f), 0.28f, 0.74f);
        /* a fast head turn starts with a blink */
        /* (a turn of the whole body blinks by itself, in mayor_act_turn; this is for the eyes and the head) */
        float turn = fabsf(p.look_x * facing(&p) - q.look_x * facing(&q)) * 0.5f + fabsf(p.head_tilt - q.head_tilt) * 2.5f;
        if (turn >= 0.42f && pturn < 0.42f) blink_age = i;
        pturn = turn;
        pbvx = bvx; pbvy = bvy; phvx = hvx; phvy = hvy; q = p;
    }
    float dir = p.flip >= 0 ? 1.0f : -1.0f, side = 1.0f - c01(p.front);
    p.wattle += w * dir;
    p.hat_tilt += ht * dir;
    p.hat_stretch += hs;
    p.hair_kick += hk;
    p.hair_dx += hd * dir;
    p.fan_kick += fk * dir;
    p.tails += tl * dir;
    p.flutter += clampf(fabsf(fkv) * 5.0f, 0, 0.35f);            /* the feathers ruffle while the fan is still swinging */
    p.squash += clampf(bl, -0.18f, 0.18f);
    p.head_dx += sx * dir * side;
    p.head_dy += sy;
    p.head_tilt += sx * dir * 0.05f;
    if (blink_age <= 2 && p.blink < 1) p.blink = blink_age < 2 ? 1.0f : 0.6f;
    *out = p;
}
void mayor_play(MayorFn fn, void *ctx, float t, Mayor *out) {
    Mayor m;
    mayor_solve(fn, ctx, t, &m);
    mayor_draw(&m);
    if (out) *out = m;
}

/* ------------------------------------------------------------ actions */
void gait_solve(float dist, float total, float stride, Gait *g) {
    float S = stride > 0.001f ? stride : 0.001f, p = dist > 0 ? dist : 0;
    int N = 0;
    if (total > 0) { N = (int)(total / S + 0.5f); if (N < 1) N = 1; S = total / N; if (p > total) p = total; }
    int k = (int)floorf(p / S + 1.5f);                  /* the step in progress: step k lands its foot at k strides */
    if (k < 1) k = 1;
    if (N && k > N + 1) k = N + 1;
    float p0 = (k - 1.5f) * S, p1 = (k - 0.5f) * S, from = (k - 2) * S, to = k * S, hgt = 1;
    if (k == 1) { p0 = 0; from = 0; hgt = 0.7f; }                       /* the first step starts from standing */
    if (N && k == N + 1) { p1 = N * S; to = N * S; hgt = 0.7f; }        /* the last one brings the feet together */
    float u = c01((p - p0) / (p1 - p0));
    float e = c01((u - 0.06f) / 0.86f); e = e * e * (3 - 2 * e);
    int sw = k & 1;                                     /* odd steps move foot 1 */
    g->fx[sw] = from + (to - from) * e - p;
    g->fx[!sw] = (k - 1) * S - p;                       /* the other foot stays where it landed */
    g->lift[sw] = hgt * powf(fmaxf(sinf(PI * c01((u - 0.03f) / 0.9f)), 0), 0.7f);   /* [fix] sinf(PI) is a hair below 0 in floats: powf of it was NaN, and the foot vanished after every walk */
    g->lift[!sw] = 0;
    /* the feet come in under the body for the walk and go back out for the stand, each during its own swing */
    float in_from = k > 2 ? 1.0f : 0.0f, in_to = (N && k >= N) ? 0.0f : 1.0f;
    g->in[sw] = in_from + (in_to - in_from) * e;
    g->in[!sw] = (k == 1 || (N && k - 1 >= N)) ? 0.0f : 1.0f;
    g->u = u; g->step = k; g->stride = S;
    float env = p / (0.5f * S);
    if (N && (total - p) / (0.5f * S) < env) env = (total - p) / (0.5f * S);
    g->env = c01(env);
}
float mayor_stride(const Mayor *m, int hurry) { return (hurry ? 6.0f : 8.5f) * m->s; }

static void walk(Mayor *m, float dist, float total, int hurry) {
    Gait g;
    gait_solve(dist, total, mayor_stride(m, hurry), &g);
    float dir = m->flip >= 0 ? 1.0f : -1.0f, s = m->s, env = g.env;
    float d = dist > 0 ? dist : 0;
    if (total > 0 && d > total) d = total;
    m->x += d * dir;
    /* the feet: planted by the gait, a little closer together than when he stands */
    float narrow = 3.4f * 0.55f, lh = hurry ? 2.2f : 4.4f;
    m->legR += g.fx[1] / s - narrow * g.in[1];  m->legL += g.fx[0] / s + narrow * g.in[0];
    m->footR += lh * g.lift[1];       m->footL += lh * g.lift[0];
    /* the body rides over the planted foot: lowest as a foot lands, highest as the other passes */
    float u = g.u, sw = cosf(PI * u) * ((g.step & 1) ? 1.0f : -1.0f);
    m->body_dy += (hurry ? 0.7f : 1.5f) * (0.5f - sinf(PI * u)) * env;
    m->squash -= 0.03f * expf(-u * 5.0f) * env;
    /* the bird's head: it darts forward as the foot lands, then stays where it is in space while the body catches up */
    float D = 0.3f, H = (hurry ? 0.45f : 0.7f) * g.stride / s * env, hd;
    if (u < D) { float v = 1 - u / D; hd = 0.5f - v * v * v; }
    else hd = 0.5f - (u - D) / (1 - D);
    m->head_dx += H * hd;
    if (u < D) m->head_dy += (hurry ? 0.5f : 0.9f) * sinf(u / D * PI) * env;
    if (hurry) {                                        /* head low, coat flying, wings pumping */
        m->lean += 0.13f * env; m->head_dx += 1.0f * env; m->head_dy += 0.7f * env;
        m->fan = clampf(m->fan - 0.15f * env, 0, 1.2f);
        if (m->flutter < 0.5f * env) m->flutter = 0.5f * env;
        m->armR = mixf(m->armR, 1.15f + 0.65f * sw, env); m->armL = mixf(m->armL, 1.15f - 0.65f * sw, env);
    } else {                                            /* the strut: chest out, chin up, fan up, wings swinging a little */
        m->lean -= 0.07f * env; m->head_tilt -= 0.07f * env;
        m->fan = clampf(m->fan + 0.25f * env, 0, 1.2f);
        m->armR += 0.24f * sw * env; m->armL -= 0.24f * sw * env;
    }
}
void mayor_act_walk(Mayor *m, float dist, float total) { walk(m, dist, total, 0); }
void mayor_act_hurry(Mayor *m, float dist, float total) { walk(m, dist, total, 1); }

void mayor_act_turn(Mayor *m, float u, int to) {
    float dir = to >= 0 ? 1.0f : -1.0f;
    if (u <= 0) { m->flip = -dir; return; }
    if (u >= 1) { m->flip = dir; return; }
    float f = 1 - fabsf(2 * u - 1);
    f = f * f * (3 - 2 * f);                            /* 0 side .. 1 front .. 0 side */
    m->flip = u < 0.5f ? -dir : dir;
    if (m->front < f) m->front = f;
    m->lean *= 1 - f;
    /* at the front view the two wings mirror each other, so the change of side cannot be seen */
    float mean = 0.5f * (m->armL + m->armR), mr = 0.5f * (m->reach + m->reachL);
    m->armL = mixf(m->armL, mean, f); m->armR = mixf(m->armR, mean, f);
    m->reach = mixf(m->reach, mr, f); m->reachL = mixf(m->reachL, mr, f);
    m->look_x = mixf(m->look_x, dir * m->flip, sinf(PI * c01(u * 1.2f)));   /* the eyes go first, and arrive first */
    m->fan = clampf(m->fan + 0.2f * f, 0, 1.2f);
    m->squash *= 1 - 0.05f * sinf(PI * u);
    if (u > 0.06f && u < 0.5f) m->footR += 1.4f * sinf((u - 0.06f) / 0.44f * PI);    /* he steps round: one foot, then the other */
    if (u > 0.5f && u < 0.94f) m->footL += 1.4f * sinf((u - 0.5f) / 0.44f * PI);
    if (u > 0.42f && u < 0.58f) m->blink = 1;           /* one blink, as he passes the front */
}
void mayor_act_freeze(Mayor *m, float u) {
    u = c01(u);
    m->armL = mixf(m->armL, 1.85f, u); m->armR = mixf(m->armR, 1.15f, u);
    m->grip = mixf(m->grip, 1.7f, u);                   /* every feather-finger spread and stiff */
    m->flutter *= 1 - u;
    if (m->still < u) m->still = u;
}
void mayor_act_bob(Mayor *m, float beat, float amt) {
    float ph = beat - floorf(beat);
    m->squash *= 1 + amt * (0.06f * sinf(PI * ph) - 0.09f * expf(-ph * 7));
}

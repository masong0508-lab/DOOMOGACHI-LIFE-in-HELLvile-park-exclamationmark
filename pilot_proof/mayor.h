/* mayor.h - MAYOR GIGGS (turkey, Mad Hatter energy) for the pilot proof.
 *
 * Two ways to use him:
 *   1. the old way: fill a Mayor by hand every frame and call mayor_draw() (every old shot does this);
 *   2. the acting way: write a pose FUNCTION of time that fills a Mayor with the primary acting only,
 *      and call mayor_play(). It replays the last 26 frames and adds the follow-through itself
 *      (wattle, hat, hair, tail fan, coat tails, a head that settles, a blink on a fast head turn).
 * Every field added in 2026-12 is zero by default and then changes nothing.
 */
#ifndef MAYOR_H
#define MAYOR_H

/* the first seven values are frozen; new faces are added at the end */
enum { MX_NEUTRAL, MX_HAPPY, MX_SHOCK, MX_SMUG, MX_SQUINT, MX_WORRY, MX_ANGRY,
       MX_GRIN,      /* a real grin: happy eyes, the beak wide open, the tongue showing   */
       MX_GUILTY,    /* a guilty side-glance: eyes slide away, uneven brows, a tight beak */
       MX_BLANK,     /* the dead stare of a man caught: pin pupils, flat brows            */
       MX_FIXED,     /* the smile stays, the eyes don't: the grin's beak under open eyes  */
       MX_COUNT };

typedef struct Mayor {
    float x, y;        /* world position of the feet            */
    float s;           /* world units per design unit           */
    float flip;        /* +1 faces right, -1 faces left         */
    float t;           /* animation clock (frames)              */
    float squash;      /* 1 = rest, >1 stretch, <1 squash       */
    float lean;        /* shear of the upper body (+ = forward) */
    float fan;         /* tail fan 0 folded .. 1 full display   */
    float flutter;     /* busy wing/tail flutter 0..1           */
    float armL, armR;  /* far / near arm angle (0 hang, 1.57 fwd, 3 up) */
    float grip;        /* finger spread                          */
    int   expr;        /* MX_*                                   */
    float blink;       /* 0 open .. 1 shut                       */
    float eye_pop;     /* 0..1 eyes bulge (shock)                */
    float look_x, look_y; /* pupil direction -1..1               */
    float brow_up;     /* 0..1                                   */
    float mouth;       /* beak open 0..1                         */
    float wattle;      /* extra wattle swing (radians), from springs */
    float head_dx, head_dy, head_tilt;
    float hat_tilt, hat_stretch, hair_kick;
    float step;        /* foot lift for walking/climbing (+ near foot, - far foot) */
    float reach;       /* cartoon stretch of the near arm (design units) */
    /* ---- added 2026-12: all zero = the old behaviour ---- */
    float front;       /* 0 = three-quarter view facing `flip` .. 1 = facing the camera (a turn passes through it) */
    float legL, legR;  /* far / near foot forward (+) or back (-) of the hip, design units */
    float footL, footR;/* far / near foot lifted off the ground, design units               */
    float body_dy;     /* the body sinks (+) or rises (-) over planted feet, design units   */
    float reachL;      /* cartoon stretch of the far arm                                    */
    float sweat;       /* 0..1 a sweat bead on the temple, drawn by the rig                  */
    float still;       /* 0..1 switches off the idle life (breath, ripple, sways): a dead stop */
    float fan_kick;    /* the tail fan swings about the hip, radians (+ = forward)          */
    float tails;       /* the coat tails swing (+ = forward)                                 */
    float hair_dx;     /* the hair lags sideways, design units (+ = forward)                */
    int   aim[2];      /* [0] far, [1] near: 1 = that hand goes to (aim_x, aim_y), world    */
    float aim_x[2], aim_y[2];
    int articulated;   /* opt-in connected wings and grounded stance */
    float head_pitch;  /* opt-in: the head tips back. -1 = beak to the sky .. 0 as before */
} Mayor;

void mayor_default(Mayor *m, float x, float y, float s, float t);
void mayor_draw(const Mayor *m);
extern float mayor_hand_x[2], mayor_hand_y[2];   /* [0] far, [1] near, world coords */
extern float mayor_head_x, mayor_head_y;
/* more results of the last draw (world coords): the beak tip, the top of the hat, the two ankles */
extern float mayor_beak_x, mayor_beak_y, mayor_hat_x, mayor_hat_y, mayor_foot_x[2], mayor_foot_y[2];
/* the two pupils and their radius (world coords): something he looks at can shine in them. Radius 0 = the eyes are shut */
extern float mayor_eye_x[2], mayor_eye_y[2], mayor_eye_r;
/* close-up detail (eye shine, lids, feather shafts, hat band, buttons): -1 = by zoom (default),
 * 0 = never (the drawing is then exactly the old one), 1 = always */
extern int mayor_lod;

/* ---- the acting way ---- */
typedef void (*MayorFn)(float t, Mayor *m, void *ctx);   /* must fill *m (start with mayor_default) for ANY t, also t < 0 */
void mayor_solve(MayorFn fn, void *ctx, float t, Mayor *out);   /* pose at t + follow-through; draws nothing            */
void mayor_play(MayorFn fn, void *ctx, float t, Mayor *out);    /* the same, then mayor_draw. out may be NULL           */

/* ---- hands and props ---- */
/* Put a hand ON a world point. The arm aims and stretches (the cartoon stretch) when the picture is drawn, so
 * the hand stays on the point through squash, lean and the follow-through. (*hx, *hy) receives where the hand
 * ends up (NULL = not wanted); returns 1 when the point is within reach. Draw the prop at (*hx, *hy), or at
 * mayor_hand_x/y[] after the draw. */
int  mayor_near_hand(Mayor *m, float tx, float ty, float *hx, float *hy);
int  mayor_far_hand(Mayor *m, float tx, float ty, float *hx, float *hy);
/* where a hand will be drawn for the pose as it stands (near = 1 or 0), without drawing */
void mayor_hand_at(const Mayor *m, int near, float *hx, float *hy);

/* ---- actions: they ADD to a pose (call after mayor_default and your own keys) ---- */
/* A walk with planted feet. dist = how far he has walked so far, in world units; it may ease in and out, the
 * feet follow the DISTANCE, so they never slide. total = the whole walk (he arrives with his feet together;
 * 0 = he keeps walking). The action moves m->x by dist toward m->flip. The head bobs like a bird's: it stays
 * still in space while the body moves, then darts forward. */
void  mayor_act_walk(Mayor *m, float dist, float total);     /* the strut: about 9 frames a step  */
void  mayor_act_hurry(Mayor *m, float dist, float total);    /* the hurry: about 5 frames a step  */
float mayor_stride(const Mayor *m, int hurry);               /* world units per step               */
/* Turn to face `to` (+1 right, -1 left) through a front view; u runs 0..1 (6 to 10 frames reads best).
 * Before u = 0 he faces away from `to`; after u = 1 he faces it. The eyes go first. */
void  mayor_act_turn(Mayor *m, float u, int to);
void  mayor_act_freeze(Mayor *m, float u);                   /* the wings stop dead, mid-gesture   */
void  mayor_act_bob(Mayor *m, float beat, float amt);        /* a bounce on every beat, feet planted */

/* ---- the gait under both walks (Bonejangles uses it too) ---- */
typedef struct Gait {
    float fx[2];       /* each foot, forward (+) or back (-) of the body, world units ([1] steps first) */
    float lift[2];     /* 0..1 how far through its lift each foot is (0 = planted)                      */
    float u;           /* 0..1 through the current step                                                 */
    float env;         /* 0 at the first and the last moment of the walk, 1 in between                  */
    int   step;        /* the number of the current step, from 1                                        */
    float stride;      /* the stride really used (total is cut into whole steps)                        */
    float in[2];       /* 0..1 how far each foot is brought in under the body (0 while he stands). It   */
                       /* changes only while that foot is in the air, so a planted foot never slides    */
} Gait;
void gait_solve(float dist, float total, float stride, Gait *g);
#endif

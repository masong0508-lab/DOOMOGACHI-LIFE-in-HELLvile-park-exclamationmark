/* rig.h - the acting rig: one jointed plush puppet for the critter-folk cast.
 *
 * A character is a Skin (who it is) and a Pose (what the body does this frame).
 * A shot writes a pose FUNCTION of time. rig_play() replays the last frames of
 * that function through a few springs, so ears, tails, bellies and heads lag
 * behind the body and overshoot when it stops: follow-through comes from the
 * motion itself and never has to be keyed by hand.
 *
 * Rules the helpers keep: every move starts with an anticipation, lands with a
 * squash and settles with an overshoot; feet stay on the ground unless a step
 * or a jump lifts them; a shadow stays on the ground under a jump.
 */
#ifndef RIG_H
#define RIG_H
#include <stdint.h>

enum { EY_DOT, EY_HAPPY, EY_WIDE, EY_SQUINT, EY_CLOSED, EY_ANGRY, EY_HEART, EY_STAR, EY_DIZZY };
enum { MO_SMILE, MO_OPEN, MO_O, MO_GRIN, MO_FLAT, MO_FROWN, MO_CAT, MO_WOBBLE };

typedef struct Pose {
    float x, y;            /* the feet stand on the ground at (x, y)             */
    float lift;            /* whole body raised off the ground (a jump)          */
    float sq;              /* 1 rest, <1 squash, >1 stretch (volume is kept)     */
    float lean;            /* body lean, radians, + = to screen right            */
    float turn;            /* -1 faces screen left .. 0 front .. +1 right        */
    float head_tilt;       /* radians                                            */
    float head_dx, head_dy;/* head offset in design units                        */
    float look_x, look_y;  /* pupils -1..1                                       */
    float blink;           /* 0 open .. 1 shut                                   */
    int   eyes;            /* EY_*                                               */
    float mouth;           /* 0 shut .. 1 wide open                              */
    int   mshape;          /* MO_*                                               */
    float brow;            /* -1 angry .. 0 none .. +1 raised                    */
    float armL, armR;      /* shoulder: 0 hangs, 1.57 straight out, 3.14 up      */
    float elbL, elbR;      /* elbow bend, radians (+ folds the paw up and in)    */
    float legL, legR;      /* foot forward (+) or back (-) of the hip, units     */
    float footL, footR;    /* foot lifted off the ground, units                  */
    float ears;            /* long ears: 1 up .. 0 drooped                       */
    float blush;           /* 0..1 extra blush                                   */
    float sweat;           /* 0..1 a sweat drop                                  */
    float kneel;           /* 0 stands .. 1 kneels (the body sinks, feet stay)   */
} Pose;

enum { SK_BUNNY, SK_BEAR, SK_GHOUL, SK_SHEEP, SK_FROG, SK_PLUSH, SK_MASCOT, SK_CAT, SK_IMP };
enum { RX_COLLAR = 1, RX_SATCHEL = 2, RX_STETHO = 4, RX_BUN = 8, RX_SASH = 16, RX_FLOPS = 32,
       RX_JACKET = 64, RX_APRON = 128, RX_GLASSES = 256, RX_BOW = 512, RX_EYE3 = 1024,
       RX_SCARF = 2048, RX_CAP = 4096, RX_PATCH = 8192, RX_SILHOUETTE = 16384, RX_HORNS = 32768 };
typedef struct Skin {
    int kind;
    float s;               /* world units per design unit */
    uint8_t fur, furd, outfit, accent;
    int extras;
} Skin;

/* secondary motion state, filled by rig_play (or zero for a held pose) */
typedef struct Dyn { float ear, earv, lift, liftv, belly, bellyv, head, headv, tail, tailv; } Dyn;

typedef void (*PoseFn)(float t, Pose *p, void *ctx);

void pose_rest(Pose *p, float x, float y);
/* draw one frame of a pose with given secondary state (d may be NULL) */
void rig_draw(const Skin *k, const Pose *p, const Dyn *d, float t);
/* evaluate fn at t (frames), simulate the springs over the frames before it, draw */
void rig_play(const Skin *k, PoseFn fn, void *ctx, float t, Pose *out);
/* results of the last draw (world coordinates) */
extern float rig_hand_x[2], rig_hand_y[2], rig_head_x, rig_head_y, rig_top_y, rig_mouth_x, rig_mouth_y,
             rig_body_x, rig_body_y;
extern uint8_t rig_shadow;   /* colour of the contact shadow, 0 = none */

/* ---- timing helpers (t and the marks in frames) ---- */
float k_ease(float t, float a, float b);                 /* 0 -> 1, slow in and out          */
float k_out(float t, float a, float b);                  /* 0 -> 1, fast then settling        */
float k_back(float t, float a, float b, float over);     /* 0 -> 1 with an overshoot          */
float k_antic(float t, float a, float b, float back);    /* dips to -back, then 0 -> 1 + over */
float k_pulse(float t, float a, float len);              /* 0 -> 1 -> 0 bump                  */
float k_beat(float beat);                                /* a bounce on every beat, 0..1      */
float k_spring(float t, float a, float amp, float freq, float damp);
float k_blink(float t, float seed);                      /* natural blinks, 0/1               */
/* ---- body actions: they ADD to a pose ---- */
void act_jump(Pose *p, float t, float t0, float air, float h);  /* squat, launch, hang, land, settle */
void act_run(Pose *p, float phase, float amt);           /* phase in cycles                   */
void act_walk(Pose *p, float phase, float amt);
void act_bob(Pose *p, float beat, float amt);            /* on-the-beat bounce, feet planted   */
void act_cheer(Pose *p, float u);                        /* arms up, 0..1                      */
void act_hug(Pose *p, float u, int side);                /* arms wrap toward side (+1 right)   */

/* the cast */
Skin sk_sunny(void), sk_pip(void), sk_fuzz(void), sk_bloom(void), sk_nana(void), sk_steamy(void),
     sk_hattie(void), sk_kevin(void), sk_mascotty(void), sk_citizen(uint32_t i), sk_shade(uint32_t i);
void rig_pet(float x, float y, float s, float t, float look_x, float sq, int mood, float horn);
#endif

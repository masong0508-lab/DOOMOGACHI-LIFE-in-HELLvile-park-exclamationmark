/* cast.h - the cast library. The Mayor lives in mayor.c/h (from the cold
 * open); the others follow the same pattern: world position, scale, a clock
 * and a few acting controls, drawn natively at any zoom with wd_tube limbs. */
#ifndef CAST_H
#define CAST_H
#include "mayor.h"
#include <stdint.h>

typedef struct Sunny {     /* silent bunnykin newcomer: acts with ears, eyes and posture */
    float x, y, s, t, flip;
    float ears;            /* 0 droop .. 1 up */
    float look_x, look_y, blink, squash;
    float page;            /* 0 no page; >0 holds up the soggy page (0..1 raise) */
    int suitcase;
    int no_page;           /* raise the paw without the page (holding a muffin, key...) */
} Sunny;
extern float sunny_hand_x, sunny_hand_y;
void sunny_default(Sunny *u, float x, float y, float s, float t);
void sunny_draw(const Sunny *u);

typedef struct Bones {     /* Bonejangles: skeleton bandleader who plays his own ribs */
    float x, y, s, t, flip;
    float jaw;             /* 0..1 */
    float hitL, hitR;      /* mallet swing 0 rest .. 1 striking */
    float squash;
    float look;            /* skull turn -1..1 (eye sockets slide) */
    float possess;         /* 0..1 purple possession glow (dims as water lands) */
    /* ---- added 2026-12: all zero = the old behaviour ---- */
    float lean;            /* the spine leans from the pelvis, radians (+ = to screen right)    */
    float hip_dy;          /* the pelvis sinks (+) over planted feet: the knees bend            */
    float legL, legR;      /* screen-left / right foot, forward (+ = toward flip) of the hip    */
    float footL, footR;    /* that foot lifted off the ground                                   */
    float skull_dx, skull_dy, skull_tilt;   /* the skull, loose on top of the spine             */
    float jaw_dx;          /* the jaw slides sideways (a rattle)                                */
    float rib_dx, rib_gap; /* the ribs shake sideways (every other one the other way), spread   */
    float mal_dx, mal_dy;  /* the mallet heads lag behind the hands                             */
    int   ribL, ribR;      /* the rib each mallet strikes: 0 = the old ones, else 1 (top) .. 6  */
    float ring[6];         /* 0..1 a struck rib rings: it swells, flashes and shakes            */
    float clack;           /* 0..1 the impact marks of a jaw clack                              */
    float open;            /* 0 = the old rest (mallets crossed in front of the skull) .. 1 = arms open, mallets up beside the ribs */
    /* ---- added 2026-12-31 (SC36): opt-in, all zero = as before ---- */
    float reach[2];        /* that hand has put its mallet in the other one and points: 0 = as before .. 1 = its fingertip is at reach_x, reach_y */
    float reach_x[2], reach_y[2], reach_a[2];   /* world; reach_a = where the finger points, radians on the screen */
    float reach_b[2];      /* which way that elbow bends: -1 = the other way */
    int   aura_body;       /* the possession glow follows the leaning body instead of standing where he stood */
    /* ---- added 2026-12-31 (SC52, SC51): opt-in, all zero = as before ---- */
    float slack, slack_a;  /* 0..1 the arms hang from the shoulders, empty; how far they swing, radians     */
    float sit;             /* 0..1 he sits (hip_dy says how deep): the knees stand apart in front of him     */
    float eyes_out;        /* 0 as before .. 1 no light in the sockets: nobody is at home                    */
    uint8_t eye_c;         /* the colour of that light (0 = as before)                                       */
    float eye_r;           /* its size (0 = as before)                                                       */
    float hold[2];         /* 0..1 that hand is told where to be: its wrist at hold_x, hold_y (world)        */
    float hold_x[2], hold_y[2], hold_a[2];      /* hold_a = where the mallet (or the fingers) point, radians */
    uint8_t hold_n[2];     /* 1 = his mallet is in it, 0 = the hand is empty                                 */
    float hold_b[2];       /* which way that elbow bends: -1 = inward                                        */
    /* ---- added 2027-01-01 (SC31): opt-in, zero = as before ---- */
    float swell;           /* 0..1 the ribcage fills with breath like a paper lantern: the bars grow wide in the middle */
} Bones;
static inline float bones_rib_w(const Bones *b, int k) { const float d = k - 2.5f; return 6.5f - (d < 0 ? -d : d) * 0.6f + b->swell * (3.6f - 0.42f * d * d); }      /* half a rib, without his size */
void bones_default(Bones *b, float x, float y, float s, float t);
void bones_draw(const Bones *b);
void bones_hand(float x, float y, float s, float a, float side, float *wx, float *wy);   /* a bare pointing hand: (x, y) = the fingertip, a = where it points, side = +1 / -1: where the other fingers are; returns the wrist */
/* results of the last draw (world): [0] screen-left, [1] screen-right */
extern float bones_hand_x[2], bones_hand_y[2], bones_mallet_x[2], bones_mallet_y[2], bones_skull_x, bones_skull_y, bones_jaw_x, bones_jaw_y;
extern int bones_lod;            /* close-up detail: -1 by zoom (default), 0 never (exactly the old drawing), 1 always */
/* the acting way (the same idea as mayor_play and rig_play): a pose function of time; the skull, jaw, ribs and
 * mallets rattle and settle by themselves after a move, and a hard stop ends in a jaw clack */
typedef void (*BonesFn)(float t, Bones *b, void *ctx);   /* must fill *b (start with bones_default) for ANY t, also t < 0 */
void bones_solve(BonesFn fn, void *ctx, float t, Bones *out);
void bones_play(BonesFn fn, void *ctx, float t, Bones *out);     /* out may be NULL */
extern float bones_clack_age;    /* after bones_play / bones_solve: frames since the clack of a hard stop, -1 = none */
/* possessed: the pose is HELD `hold` frames at a time (no springs, nothing eases), and a twitch runs on ones over it */
void bones_play_held(BonesFn fn, void *ctx, float t, float hold, Bones *out);
/* actions: they add to a pose */
/* play the ribs on a pattern, looped: one character is half a beat; '1'..'6' strikes that rib (1 = the top one),
 * '.' rests, 'x' is both mallets at once. The mallets alternate, left first: each lifts, hangs, comes down ON the
 * beat and bounces off; the rib rings. beat = song position in beats, fpb = frames per beat. */
void bones_act_ribs(Bones *b, float beat, float fpb, const char *pat);
void bones_act_walk(Bones *b, float dist, float total);   /* planted feet, like mayor_act_walk; moves b->x toward b->flip */
float bones_stride(const Bones *b);                        /* world units per step */
void bones_act_bob(Bones *b, float beat, float amt);       /* knees dip on the beat */
void bones_act_twitch(Bones *b, float t, float amt);       /* the on-ones twitch by itself */

typedef struct Nana {      /* Nana Puddin: sheepkin head baker, all wool and flour */
    float x, y, s, t, flip;
    float mouth, blink, look_x, squash;
    float armL, armR;      /* 0 hang .. 1.57 forward .. 3 up (far, near) */
    int buttons;           /* cardigan buttons showing (4 = all) */
} Nana;
void nana_default(Nana *n, float x, float y, float s, float t);
void nana_draw(const Nana *n);
extern float nana_hand_x[2], nana_hand_y[2], nana_mouth_x, nana_mouth_y;

/* one rig for the critter-folk cast (Fuzz, Bloom, Pip, ...): parts swapped by flags */
enum { CR_EARS_ROUND, CR_EARS_LONG, CR_EARS_NONE };
enum { CX_COLLAR = 1, CX_STETHO = 2, CX_SASH = 4, CX_FLOPS = 8, CX_SATCHEL = 16, CX_BUN = 32 };
typedef struct Critter {
    float x, y, s, t, flip;
    uint8_t fur, furd, outfit, outfitd, outfitl;
    int ears, extras;
    float mouth, blink, look_x, look_y, squash, kneel;
    float armL, armR;      /* 0 hang .. 1.57 forward .. 3 up */
    float ear_turn;        /* -1..1 ears swivel */
    float cover_flops;     /* 0..1: move the toy-holding palm over its eyes */
} Critter;
void critter_draw(const Critter *c);
extern float critter_hand_x[2], critter_hand_y[2], critter_mouth_x, critter_mouth_y, critter_head_y;
Critter cast_fuzz(float x, float y, float t);
Critter cast_bloom(float x, float y, float t);
Critter cast_pip(float x, float y, float t);
void pet_draw(float x, float y, float s, float t, float look_x, int beep);
#endif

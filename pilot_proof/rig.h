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
 *
 * Motion rules (mechanics pass, 2026-12; how to use them: show/build/rig_pass/mechanics/NOTES.md)
 *  - Drawn timing: rig_play holds a drawing for two frames ("on twos") while the
 *    pose moves slowly, and goes to ones by itself on a frame where the pose moves
 *    fast. A pose function overrides it with p->step (1 ones, 2 twos, 3 threes). Whatever the step, a frame
 *    where a planted foot lifts or lands starts a new drawing [fix], so a walk on threes never skips a swing.
 *    Cameras, effects and sets are not touched: they stay on ones.
 *  - Overlap: the forearm drags behind the upper arm and overshoots, arms trail a
 *    moving body, the head turns three frames before the body and blinks on a fast
 *    turn, the hips lean over the standing foot. p->drag < 0 switches it off.
 *  - Planted feet: act_stride / act_walk_to put each foot on a place on the
 *    ground and leave it there while the body passes over it.
 *  - Smear: p->smear > 0 draws a smear on a frame where a paw, the ears or the
 *    whole body jump more than a few units.
 * Everything is still a pure function of the frame number.
 */
#ifndef RIG_H
#define RIG_H
#include <stdint.h>

enum { EY_DOT, EY_HAPPY, EY_WIDE, EY_SQUINT, EY_CLOSED, EY_ANGRY, EY_HEART, EY_STAR, EY_DIZZY,
       /* [appeal] ready-made looks built from the lid / pupil / tear fields of the pose (those still add) */
       EY_SLEEPY, EY_SMUG, EY_SHOCK, EY_SPARKLE, EY_TEARY };
/* [fix] MO_OPEN is a neutral open mouth (a shout, a gasp, a word): level corners, no teeth, and below mouth 0.15 the
 * small open oval. p->smile > 0 turns it into a laugh (corners up, teeth from mouth 0.4) */
enum { MO_SMILE, MO_OPEN, MO_O, MO_GRIN, MO_FLAT, MO_FROWN, MO_CAT, MO_WOBBLE,
       /* [appeal] a pout; a sung or spoken shape (p->say picks it, p->mouth opens it) */
       MO_POUT, MO_SAY };
enum { SAY_CLOSED, SAY_SMALL, SAY_WIDE, SAY_ROUND, SAY_EE, SAY_F };      /* [appeal] p->say, with MO_SAY */
enum { PW_MITT, PW_POINT, PW_HOLD, PW_SPREAD, PW_FIST, PW_PALM, PW_THUMB };                 /* [appeal] p->pawL / p->pawR  */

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
    /* ---- mechanics: pose_rest leaves all of these 0 = the rig decides ---- */
    float step;            /* frames a drawing is held: 0 auto (twos, ones when fast), 1, 2, 3 */
    float drag;            /* overlap in the body: 0 = on, < 0 = off, else its strength (1 = normal). Off also drops the
                              automatic shoulder lift of a raised arm: step 1 + drag -1 = the old rig's arm and paw */
    float smear;           /* 0 off .. 1 full: smears on the frames of a fast move   */
    float hips;            /* hips pushed sideways over one foot, design units       */
    float twist;           /* shoulder line tipped, design units (+ = right one up)  */
    float shrugL, shrugR;  /* a shoulder raised, design units (a raised arm adds its own) */
    float plant;           /* > 0: the feet stand where plantLx / plantRx say        */
    float plantLx, plantRx;/* a foot's place on the ground: world units from its rest place under the body */
    /* ---- appeal (the drawing side): pose_rest leaves all of these 0 = the face and paws as they were ---- */
    float lid;             /* upper lids: 0 open .. 1 shut. 0.35 sleepy, 0.5 suspicious              */
    float lidlo;           /* lower lids pushed up, 0..1: the smile in the eyes (a smiling mouth adds its own) */
    float pupil;           /* -1 pin-point (shock) .. 0 .. +1 swollen (delight)                      */
    float browL, browR;    /* one brow more than the other: added to brow for the screen-left / right eye */
    float scowl;           /* 0..1 brows pulled down, inner ends low (anger); below 0: inner ends up (pleading) */
    float tears;           /* 0..0.5 the eyes well up, 0.5..1 drops fall                             */
    float smile;           /* the corners of the mouth: -1 pulled down (grimace) .. +1 pulled up     */
    int   say;             /* SAY_*: the shape MO_SAY shows                                          */
    int   pawL, pawR;      /* PW_*: 0 the mitten, point, hold, spread, fist                          */
    float gripL, gripR;    /* PW_HOLD: width of the prop in that paw, design units (0 = 2); used by rig_grip(hand, a, 0) */
    float soleL, soleR;    /* 0..1: the sole of that foot faces the camera (pads)                    */
    /* Opt-in contact: desired palm centre in world space; 0 weight is the original FK.
     * bend is a stable elbow side (+/-1), not a per-frame guess. Reach is bounded. */
    float contact_x[2], contact_y[2], contact_w[2];
    int contact_bend[2];
    int hug_front;         /* 0 normal, 1 left or 2 right foreground arm */
    int flops_cup;         /* Pip's right arm draws over the toy, never behind it */
    float head_yaw, face_weight; /* opt-in absolute head yaw and 3/4 projection (0 = legacy) */
    float head_pitch;      /* opt-in: the head tips. -1 = face to the sky .. 0 level .. +1 chin on the chest */
    float ear_one[2];      /* opt-in: one ear leans by itself, radians, + = to screen right; [0] the screen-left ear */
} Pose;

enum { SK_BUNNY, SK_BEAR, SK_GHOUL, SK_SHEEP, SK_FROG, SK_PLUSH, SK_MASCOT, SK_CAT, SK_IMP };
enum { RX_COLLAR = 1, RX_SATCHEL = 2, RX_STETHO = 4, RX_BUN = 8, RX_SASH = 16, RX_FLOPS = 32,
       RX_JACKET = 64, RX_APRON = 128, RX_GLASSES = 256, RX_BOW = 512,
       RX_EYE3 = 1024,         /* a third eye. [fix] canon: only it blinks; p->blink closes it and not the other two */
       RX_SCARF = 2048, RX_CAP = 4096, RX_PATCH = 8192, RX_SILHOUETTE = 16384, RX_HORNS = 32768,
       /* [appeal] */
       RX_ROBE = 1 << 16,      /* a long robe to the feet (the cassock)                    */
       RX_TOWEL = 1 << 17,     /* a folded towel on the head (the bath-house keeper)       */
       RX_TUFT = 1 << 18,      /* a tuft of fur on top of the head                         */
       RX_BUTTON = 1 << 19,    /* the screen-left eye is a sewn-on button                  */
       RX_KNIT = 1 << 20,      /* the outfit is knitted (a cardigan)                       */
       RX_SCRUBS = 1 << 21,    /* a V neck and a chest pocket with a pen                   */
       RX_FANG = 1 << 22,      /* one small fang                                           */
       RX_WHISKERS = 1 << 23,
       RX_PARTYHAT = 1 << 24, RX_FLOWER = 1 << 25, RX_BERET = 1 << 26,
       RX_SPOTS = 1 << 27,     /* darker spots in the fur                                  */
       RX_MASK = 1 << 28,      /* a patch of darker fur round one eye                      */
       RX_BIB = 1 << 29,       /* a pale chest and belly                                   */
       RX_FLOPS_TUCK = 1 << 30 };   /* [fix] with RX_FLOPS: Mr. Flops tucked under the left forearm instead of held in the paw */
typedef struct Skin {
    int kind;
    float s;               /* world units per design unit */
    uint8_t fur, furd, outfit, accent;
    int extras;
    /* ---- appeal: all 0 = as before ---- */
    uint8_t iris;          /* the colour low in the eye, seen in close-up (0 = by kind)        */
    uint8_t rim;           /* rim light for night shots: its colour, 0 = off                   */
    float rim_side;        /* the side the rim light comes from: +1 screen right (default), -1 left */
    float fat;             /* the body this much wider (+) or slimmer (-): 0.15 is plump       */
    float headsz;          /* the head this much bigger (+) or smaller (-)                     */
} Skin;

/* secondary motion state, filled by rig_play (or zero for a held pose) */
typedef struct Dyn { float ear, earv, lift, liftv, belly, bellyv, head, headv, tail, tailv;
    /* mechanics, filled by rig_play: 0 = none */
    float arm[2], elb[2];           /* drag and follow-through, added to the arm and elbow angles  */
    float hturn;                    /* the head is this far ahead of the body in a turn            */
    float sm;                       /* smear strength on this frame                                */
    float sm_arm[2], sm_elb[2];     /* the arm on the drawing before: offsets to this one's angles */
    float sm_ear, sm_lift;          /* the ears on the drawing before: offsets to ear and lift     */
} Dyn;

typedef void (*PoseFn)(float t, Pose *p, void *ctx);

void pose_rest(Pose *p, float x, float y);
/* draw one frame of a pose with given secondary state (d may be NULL) */
void rig_draw(const Skin *k, const Pose *p, const Dyn *d, float t);
/* evaluate fn at t (frames), simulate the springs over the frames before it, draw */
void rig_play(const Skin *k, PoseFn fn, void *ctx, float t, Pose *out);
/* results of the last draw (world coordinates) */
extern float rig_hand_x[2], rig_hand_y[2], rig_head_x, rig_head_y, rig_top_y, rig_mouth_x, rig_mouth_y,
             rig_body_x, rig_body_y;
extern float rig_foot_x[2], rig_foot_y[2];   /* centre of the left / right foot, world coordinates */
extern float rig_lens_x[2], rig_lens_y[2], rig_lens_r;   /* RX_GLASSES: the middle of each lens and its radius, world coordinates */
/* Opt-in pair compositing. Body pass then foreground-arm pass, with the
 * same deterministic pose. Ordinary shots retain layer zero. */
enum { RIG_ALL, RIG_HUG_BODY, RIG_HUG_FORE };
extern int rig_hug_layer;
extern uint8_t rig_shadow;   /* colour of the contact shadow, 0 = none */
/* [appeal] close-up detail: -1 by zoom (default: 0 below about 2 px a design unit, 1 from 2, 2 from 3.4),
 * 0 never (the far drawing at any zoom), 1 or 2 always (every character in the frame).
 * [fix] By zoom, the level can change on one frame in the middle of a shot: a push-in that crosses 2.0 or 3.4 px,
 * a zoom that overshoots, a pop-in cut. Such a shot chooses the level once, at its top: rig_lod_z = its largest
 * settled zoom (each character then keeps the level that zoom gives its size), or rig_lod = 0..2 for all. The scene
 * puts both back (rig_lod = -1, rig_lod_z = 0) at every cut, so nothing carries over. Mascotty is locked to 1 by her
 * skin: she never moves, so nothing may pop on her */
extern int rig_lod;
/* RX_EYE3, opt-in: 1 = the scene steers the third eye by itself (it looks at rig_eye3_x / _y, -1..1, and closes
 * only with p->blink); 0 (default) = it looks where the other two look. Put it back to 0 at the end of the shot */
extern int rig_eye3;
extern float rig_eye3_x, rig_eye3_y;
extern float rig_lod_z;                  /* > 0: the zoom the detail is chosen from, instead of the camera's (0 = default) */
int rig_lod_at(float zoom, float s);     /* the level a zoom (px per world unit) gives a character of scale s */
/* [appeal] results of the last draw: the direction each forearm points, radians (screen), for a prop in the paw */
extern float rig_hand_a[2];
/* [appeal] PW_HOLD: call it AFTER the prop is drawn. Three fingers of that paw (0 left, 1 right) close over a
 * prop that lies at angle prop_a (radians, screen) and is `width` world units thick (0 = the pose's gripL / gripR) */
void rig_grip(int hand, float prop_a, float width);

/* ---- drawn timing ---- */
/* rig_play with the step forced: 1 = ones, 2 = twos, 3 = threes (0 = what the pose asks, as rig_play) */
void rig_play_on(const Skin *k, PoseFn fn, void *ctx, float t, Pose *out, float step);
/* the frame whose drawing rig_play shows at t (t itself when a new drawing starts there) */
float rig_time(const Skin *k, PoseFn fn, void *ctx, float t);
/* first frame of the drawing on screen at t when every drawing is held n frames: a FIXED grid, for a camera, a
 * prop or an old-rig character (the Mayor) that should move on twos. It is not the clock of a rig character's
 * drawing (auto timing goes to ones on its fast frames): anything that must stay with a character (a prop in
 * its paw, a camera locked on it) uses rig_time(&skin, fn, ctx, t) of that character */
float k_hold(float t, float n);

/* ---- timing helpers (t and the marks in frames) ---- */
float k_ease(float t, float a, float b);                 /* 0 -> 1, slow in and out          */
float k_out(float t, float a, float b);                  /* 0 -> 1, fast then settling        */
float k_back(float t, float a, float b, float over);     /* 0 -> 1 with an overshoot          */
float k_antic(float t, float a, float b, float back);    /* dips to -back, then 0 -> 1 + over */
float k_pulse(float t, float a, float len);              /* 0 -> 1 -> 0 bump                  */
float k_beat(float beat);                                /* a bounce on every beat, 0..1      */
float k_spring(float t, float a, float amp, float freq, float damp);
float k_blink(float t, float seed);                      /* natural blinks, 0/1               */
/* snap: 0 -> 1 in n frames (2..4), ONE overshoot frame at 1 + over, then a 3-frame settle */
float k_snap(float t, float a, float n, float over);
/* hold then pop: creeps the wrong way to -0.1 for `hold` frames, then is on the key one frame later */
float k_pop(float t, float a, float hold, float over);
/* moving hold: 0 -> 1 from frame a, slowing for ever (len = frames to two thirds). key * (1 + 0.03 * k_drift) */
float k_drift(float t, float a, float len);
/* blinks in natural clusters: uneven gaps, now and then a double blink. 0/1 */
float k_blinks(float t, float seed);
/* ---- body actions: they ADD to a pose ---- */
void act_jump(Pose *p, float t, float t0, float air, float h);  /* squat, launch, hang, land, settle */
/* the old walkers: legs from a phase, so the feet skate. While amt > 0 they ask for ones (p->step = 1 unless
 * the pose chose a step). For feet that stay put use act_stride or act_walk_to */
void act_run(Pose *p, float phase, float amt);           /* phase in cycles                   */
void act_walk(Pose *p, float phase, float amt);
void act_bob(Pose *p, float beat, float amt);            /* on-the-beat bounce, feet planted   */
void act_cheer(Pose *p, float u);                        /* arms up, 0..1                      */
void act_hug(Pose *p, float u, int side);                /* arms wrap toward side (+1 right)   */
void rig_contact(Pose *p, int hand, float x, float y, float weight, int bend);
/* Opt-in toy transfer: call after drawing Pip without RX_FLOPS. Both
 * hand anchors are from that draw; blend=0 left, 1 right. */
void rig_flops_transfer(float blend);
/* Authored attention: eyes and head can lead or disagree with the torso.
 * Yaw -1..1, gaze offsets -1..1; zero weight preserves the old drawing. */
void act_focus(Pose *p, float yaw, float gx, float gy, float weight);
/* ---- mechanics: more body actions ---- */
void act_hop(Pose *p, float t, float t0, float air, float h);   /* a light hop: 3-frame dip, tucked feet, soft landing */
void act_land_heavy(Pose *p, float t, float t0, float amt);     /* a heavy landing at t0: deep squash, arms thrown out, a slow rise */
/* a moving hold: call it last. From frame a (the key) the pose keeps 2-3 % of life: it breathes and
 * goes on creeping the way it already leans. seed = any number, a different one per character */
void act_hold(Pose *p, float t, float a, float seed);
/* idle life: call it last. Breath, a weight shift now and then, eye darts, blinks in clusters, an ear
 * flick. Never moves a foot: it pins the feet (p->plant) unless the pose planted or stepped them itself.
 * seed = a different number per character; amt 1 = normal */
void act_idle(Pose *p, float t, float seed, float amt);
/* planted feet from the distance walked. dist = how far the body has gone along the ground, world
 * units, signed along screen x (for a straight walk: p->x - x0). stride = one left + one right step,
 * world units (about 11 * skin.s for a walk, 20 * skin.s for a run). run 0 = walk .. 1 = run */
void act_stride(Pose *p, float dist, float stride, float run);
/* walk from x0 to x1 between frames t0 and t1 in `steps` steps (>= 2): sets p->x, starts and ends
 * with the feet together, every foot stays where it lands. Returns the progress 0..1 */
float act_walk_to(Pose *p, float t, float t0, float t1, float x0, float x1, int steps);

/* ---- [appeal] faces: they SET the face of a pose ---- */
/* a sung or spoken shape: shape = SAY_*, open 0..1 (how loud). Sets mshape = MO_SAY */
void act_say(Pose *p, int shape, float open);
/* the same from the title's lip track (scenes/title_lip.h): lv = an LV_* code 0..8, open 0..1 */
void act_lip(Pose *p, int lv, float open);
/* about to cry, amt 0..1: the brows go up in the middle, the eyes well up, the mouth wobbles; from 0.7 tears fall */
void act_cry(Pose *p, float amt);

/* the cast */
Skin sk_sunny(void), sk_pip(void), sk_fuzz(void), sk_bloom(void), sk_nana(void), sk_steamy(void),
     sk_hattie(void), sk_kevin(void), sk_mascotty(void), sk_citizen(uint32_t i), sk_shade(uint32_t i);
/* the pet: mood 0 calm, 1 happy, 2 beep, 3 glare, 4 chomp, 5 asleep. It blinks and breathes by itself */
void rig_pet(float x, float y, float s, float t, float look_x, float sq, int mood, float horn);
/* [appeal] the pet with everything it can do. rig_pet_rest gives the calm pet; change fields; rig_pet_draw */
typedef struct Pet {
    float x, y, s, t;      /* the feet stand at (x, y); s = world units per design unit; t = frames    */
    float look_x, look_y;  /* -1..1                                                                    */
    float sq;              /* 1 rest, <1 squash, >1 stretch                                            */
    int   mood;            /* 0 calm, 1 happy, 2 beep, 3 glare, 4 chomp, 5 asleep                      */
    float horn;            /* 0 none .. 1: the horn nubs (they pop in with a bounce between 0 and 1)   */
    float mouth;           /* 0..1 how far the mouth of the mood is open (beep, chomp, happy)          */
    float blink;           /* 0 = it blinks by itself, > 0.5 shut, < 0 never                           */
    float walk;            /* steps walked so far (1 = one left + one right): the stubby feet step     */
    float cap_tilt, cap_lift;  /* the shell cap: tipped (radians), raised (design units). rig_pet_play fills them */
    float lean;            /* radians                                                                  */
    float blush;           /* 0..1 more cheek                                                          */
    float breath;          /* 1 = it breathes (default), 0 = held still                                */
    float yaw;             /* 0 = its face to us .. 1 = its back to us: half a turn, to the right      */
} Pet;
typedef void (*PetFn)(float t, Pet *p, void *ctx);
void rig_pet_rest(Pet *p, float x, float y, float s, float t);
void rig_pet_draw(const Pet *p);
/* a pet pose FUNCTION of time, like rig_play: the shell cap lags behind the body, tips and settles */
void rig_pet_play(PetFn fn, void *ctx, float t, Pet *out);
#endif

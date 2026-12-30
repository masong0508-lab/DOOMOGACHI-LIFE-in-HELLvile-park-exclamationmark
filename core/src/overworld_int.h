/* overworld_int.h - internals of SCENE_STORY, the overworld (owner: story):
 * overworld.c (scene, player, camera, collision, events, pause panel),
 * overworld_npc.c (citizens, the cast, demon packs, props),
 * overworld_fx.c (billboard markers, particles, fireworks, HUD, minimap).
 */
#ifndef DOOMO_OVERWORLD_INT_H
#define DOOMO_OVERWORLD_INT_H

#include "story_int.h"
#include "doomo/tween.h"
#include "doomo/beat.h"

/* Positions are world units x 16 ("q4"): a 64x64-cell map is 65536 wide. */
#define OWQ 16
#define OW_CELL (DOOMO_CELL_UNITS * OWQ)
#define OW_NPC_MAX 40
#define OW_PROP_MAX 256
#define OW_BB_MAX 120

enum { NK_RESIDENT, NK_DEMON };
enum { NS_IDLE, NS_WALK, NS_TALK };

typedef struct OwNpc {
    int16_t id;              /* resident id, or THING_* for demons          */
    uint8_t kind;            /* NK_*                                         */
    uint8_t flags;           /* NPCF_*                                       */
    int32_t x, y;            /* q4 world units                               */
    int32_t hx, hy;          /* home                                         */
    int32_t tx, ty;          /* walk target                                  */
    uint8_t dir, state;      /* dir 0 down 1 left 2 right 3 up               */
    uint16_t timer;
    uint8_t nest;            /* demons: nest index                           */
    uint8_t emote;           /* EMO_*                                        */
    uint8_t phase;           /* animation offset                             */
    uint8_t speed;           /* q4 units per tick                            */
    /* --- S1 M5: scripted acts (overworld_npc.c ownpc_act) --- */
    uint8_t sflags;          /* NSF_* | clock mode (BCLK_*) in bits 0-1      */
    uint8_t emote_t;         /* forced emote frames left (> 60: delayed)    */
    int8_t  hop;             /* z offset of a hop, px                        */
    uint8_t emote_f;         /* the forced emote (EMO_*)                     */
} OwNpc;
enum { NSF_CLOCK = 3, NSF_TWITCH = 4, NSF_TOOK = 8, NSF_SCRIPTED = 16,
       NSF_LENT = 32 };         /* SP4: one of the plot's people, out on a side mission (ownpc_lend) */

typedef struct OwProp {
    int16_t x, y;            /* world units (cell centre)                    */
    uint8_t type;            /* THING_*                                      */
    uint8_t r;               /* collision radius (0 = walk through)          */
    /* what never changes while the props live, worked out once by
     * ownpc_load_props() so that build_billboards() does not redo it on
     * every drawn frame (V13): its sprite (SPR_*, 0 = none) and, in `art`,
     * the sprite's frame count (bits 0-5) and the billboard flags code
     * (bits 6-7: OWP_FL_*). The cell is x / DOOMO_CELL_UNITS (a constant
     * divide); the floor height and the animation frame are NOT stored:
     * a lift can move a cell's floor.
     * 8 bytes ON PURPOSE (V13b): the GBA keeps its lit-tile cache and tile
     * frame only while scene_scratch_used() <= GBA_ARENA_BB - GBA_BIG_OW
     * (7,440 B); a 14-byte prop pushed the scratch to 8.5 KB and took both
     * away on every overworld map (changed pixels, +ms). See the assert
     * on OwScratch below. */
    uint8_t spr, art;
} OwProp;
#define OWP_FL_SHADOW 1
#define OWP_FL_FULLBRIGHT 2
#define OWP_NFR(p)  ((p)->art & 63)
#define OWP_FL(p)   (((p)->art >> 6) == OWP_FL_SHADOW ? BB_SHADOW \
                     : ((p)->art >> 6) == OWP_FL_FULLBRIGHT ? BB_FULLBRIGHT : 0)
DOOMO_STATIC_ASSERT(sizeof(OwProp) == 8, owprop_is_8_bytes);

enum { EMO_NONE, EMO_TALK, EMO_HEART, EMO_NOTE, EMO_ZZZ, EMO_SWEAT, EMO_SKULL,
       EMO_BANG /* S1: the double-take "!" */ };

typedef struct OwState {
    int32_t px, py;          /* player, q4                                   */
    uint8_t dir, moving, running;
    uint16_t anim;           /* stride phase in 1/15-frame units, 0..59 */
    int16_t push_t;          /* ticks spent pushing into a door             */
    int8_t last_cx, last_cy; /* cell for trigger edges                      */
    int32_t camx, camy;      /* camera centre, q4                            */
    int32_t trail_x[16], trail_y[16];
    uint8_t trail_i;
    int32_t petx, pety;
    uint8_t visit;           /* free play stroll: no plot                    */
    uint8_t map;
    uint8_t fade;            /* 0..15 black                                  */
    uint8_t shake, flash, flash_col;
    uint16_t banner_t;
    const char *banner;
    const char *region;
    uint8_t pause, pause_sel;
    uint16_t pause_t;
    uint8_t minimap;
    uint8_t started;
    uint8_t hero_offer;      /* CL2 (C2): open the hero cards after the arrival */
    uint8_t card;            /* SP3: OW_CARD_*, what `banner` is              */
    int16_t near_npc;        /* index into ow_npcs or -1                     */
    int16_t near_prop;       /* index into ow_props or -1                    */
    int16_t near_door;       /* place id or 0                                */
    int16_t near_spot;       /* side quest spot or -1                        */
    uint16_t hint_t;
    uint32_t t;
} OwState;

/* SP3: the banner is a region's name, an episode card, or the card a load opens with. That one stands still at
 * OW_CARD_HOLD while the picture fades in (WAIT) and while its "Last time" box is up (HELD: so the held dialogue
 * backdrop, SP5, may keep it). */
enum { OW_CARD_NONE, OW_CARD_EPISODE, OW_CARD_WAIT, OW_CARD_HELD };
#define OW_CARD_HOLD 60
#define OW_CARD_SINK 10        /* the banner's last ticks, on its way out */
#define OW_CARD_STILL() (ow.card >= OW_CARD_WAIT)

extern OwState ow;

/* (integration, memory budget) The per-map state that is big but can be
 * rebuilt from the map, the day and the story - the citizens, the props
 * and the generated bubble / mini-map images (~5.6 KB) - lives in the
 * shared scene scratch (scene.h, tag OWLD), not in .bss. Any scene the
 * overworld pushes may take the scratch; ow_scratch_claim() notices that
 * and the overworld respawns the cast (it did so after every pushed scene
 * anyway). The per-frame billboard list is the shared doomo_frame_bb. */
/* overworld_fx.c's generated images: quest markers, emote bubbles and the
 * mini-map (2x2 cells per pixel, drawn at 2x so it keeps its size) */
#define OWFX_MK_W 13
#define OWFX_MK_H 15
#define OWFX_MK_COUNT 4
#define OWFX_THREAD_COL PAL_RAMP(RAMP_VAPE, 4)   /* SP4: the thread's purple (marker, map dot, quest log) */
#define OWFX_EM_W 11
#define OWFX_EM_H 12
#define OWFX_MM_W (DOOMO_MAP_MAX_W / 2)
#define OWFX_MM_H (DOOMO_MAP_MAX_H / 2)
typedef struct OwFxPix {
    uint8_t mk[OWFX_MK_COUNT][OWFX_MK_W * OWFX_MK_H];
    uint8_t em[8][OWFX_EM_W * OWFX_EM_H];
    uint8_t mm[OWFX_MM_W * OWFX_MM_H];
} OwFxPix;
/* --- S1 M5: NPC script slots, the camera field, the gag spawner and the
 * script extension area (SPEC R17, C9: everything here is a cache that a
 * scratch claim may destroy; it is rebuilt from STRY / the VM) --- */
#define OW_ACT_MAX 8
typedef struct OwAct {
    int8_t   npc;            /* ow_npcs index, -1 = free                     */
    uint8_t  act;            /* NACT_* (beat.h)                              */
    uint16_t t;              /* age, frames                                  */
    int16_t  arg;
    int16_t  ax, ay;         /* per-act scratch (flee start, turn target)    */
    uint16_t dur;            /* frames, 0 = until done                       */
} OwAct;                     /* 12 B */
typedef struct OwCam {
    uint8_t  mode;           /* CAM_PAN_TO while panned, else CAM_FOLLOW     */
    uint8_t  pan_t;          /* frames into the 12-frame move                */
    int16_t  creep_q8;       /* px per frame, Q8                             */
    int32_t  fx, fy, tx, ty; /* pan from / to, q4                            */
    int32_t  creep;          /* accumulated creep, Q8 px                     */
    TwSpring brake;          /* x overshoot, Q4 px                           */
} OwCam;
typedef struct OwSpawn {
    uint16_t next;           /* frames until the next gag may fire           */
    uint16_t minute;         /* frames toward a cooldown minute              */
    uint8_t  gag, live;      /* the gag running (GAG_*), 0 none              */
    uint16_t t;              /* its age                                      */
    int32_t  x, y;           /* where, q4                                    */
    int16_t  npc;            /* an actor it borrowed, -1                     */
    uint8_t  wrong;          /* a wrongness row waiting to fire (1 + index)  */
    uint8_t  wrong_t;        /* frames until it fires                        */
} OwSpawn;
#define OW_SCRATCH_EXT 512
typedef struct OwScratch {
    OwNpc npcs[OW_NPC_MAX];
    OwProp props[OW_PROP_MAX];
    OwFxPix fx;
    OwAct acts[OW_ACT_MAX];
    OwCam cam;
    OwSpawn spawn;
    uint8_t ext[OW_SCRATCH_EXT];
} OwScratch;
DOOMO_STATIC_ASSERT(sizeof(OwScratch) <= DOOMO_SCENE_SCRATCH, ow_scratch_fits);
/* GBA: GBA_ARENA_SIZE 26992 - GBA_BB_BYTES 2400 - GBA_BIG_OW 17152 = 7,440. Over it the overworld loses its full tile
 * cache and the tile frame (gba_big_fits(GBA_BIG_OW)), which changes the pixels' path and the frame time. */
DOOMO_STATIC_ASSERT(sizeof(OwScratch) <= 7440u, ow_scratch_keeps_the_gba_tile_cache);
extern OwScratch *ow_scr;
#define ow_npcs (ow_scr->npcs)
#define ow_props (ow_scr->props)
extern int ow_npc_count;
extern int ow_prop_count;
extern uint8_t ow_prop_gen;               /* changes when the props are loaded */
/* 1 if the scratch is the overworld's (ow_scr valid). */
int  ow_scratch_mine(void);
/* Take the scratch for the overworld; returns 1 when it had to be
 * (re)claimed, i.e. citizens, props and images are gone (counts are 0). */
int  ow_scratch_claim(void);
#define ow_bb doomo_frame_bb
DOOMO_STATIC_ASSERT(OW_BB_MAX <= DOOMO_FRAME_BB_MAX, ow_billboards_fit_frame_bb);
extern int ow_bb_count;
extern uint16_t ow_bb_overflows;          /* scenery a full list turned away or evicted */
void ow_bb_focus(int32_t x, int32_t y);  /* the camera (q4) a full list keeps nearest */

/* ---- S1 M5: NPC / camera scripting, the spawner, the wrongness table ----
 * Called from story-group code (the VM's VM_EXT host, beat scripts), never
 * through function pointers (SPEC C6). */
/* Place (flags NPCF_*) or remove (OWC_REMOVE) a cast member at a cell
 * (spot = x | y << 8); returns its npc index or -1. */
#define OWC_REMOVE 0x80
#define OWC_GUEST  0x40        /* SP4: a side mission's, not the plot's: afterwards they walk on */
int  ownpc_cast(int id, int spot, int flags);
void ownpc_lend(int id);                   /* SP4: a side mission takes one of the plot's people along */
void ownpc_send(int id, int cx, int cy);   /* SP4: a verb needs somebody who is here at another cell */
int  ownpc_come(int id, int cx, int cy);   /* SP4: ... and you wait there already: they come on foot. 0: no way */
/* Run an NACT_* on resident `id` (0 = the player's pet is not an actor). */
int  ownpc_act(int id, int act, int arg);
int  ownpc_acting(int id);                 /* 1 while an act runs on id    */
void ownpc_acts_update(void);              /* once per tick                */
void ownpc_acts_reset(void);               /* all slots free (claim / respawn) */
void ownpc_double_take_check(void);        /* the walk-by double-take      */
int  ownpc_clock(const OwNpc *n);          /* animation clock (BCLK_*)     */
/* overworld.c: the camera field and the beat host */
void ow_cam(int mode, int arg);
void ow_cam_offset(int32_t *dx, int32_t *dy);
void ow_run_beat(const BeatScript *s);     /* the overworld hosts a beat    */
int  ow_beat_live(void);
/* overworld_spawn.c: running gags + wrongness (rate-limited together) */
enum { GAG_NONE, GAG_STARER, GAG_CROWN_CLOUD, GAG_PET_BEEP, GAG_DAYS_SINCE,
       GAG_GRUMBLE_BACKS_IN, GAG_COUNT };
typedef struct OwGagRow {
    uint8_t gag, weight, cooldown_min, chapter_mask, night_only;
} OwGagRow;
/* A wrongness row (the rows are content: S2's data, ch1/ ch2/). */
typedef struct OwWrongRow {
    uint8_t  w;                /* 0..15 (W1..W16), the noticed bit SF_WRONG(w) */
    uint8_t  map;              /* MAPID_*                                       */
    uint8_t  x, y, r;          /* trigger cell and radius in cells              */
    uint8_t  chapter_mask;     /* bit c = chapter c (1..4)                      */
    uint8_t  flags;            /* OWW_*                                         */
    uint8_t  delay;            /* frames after noticing (W1: R8 late)           */
    uint8_t  sfx;              /* SFX_* or 0                                    */
    uint8_t  pal;              /* PAL_LILAC etc. for one frame, or 0            */
    uint16_t caption;          /* txt.h id, TXT_NONE = none                     */
    uint16_t script;           /* VM script id, 0 = none                        */
} OwWrongRow;
enum { OWW_NIGHT = 1, OWW_DAY = 2, OWW_STILL = 4 /* the player must stand still */ };
extern const OwWrongRow *const doomo_ow_wrong_rows;   /* weak NULL until S2's data */
extern const OwGagRow *const doomo_ow_gag_rows;       /* weak: the default table   */
void ow_spawn_reset(void);
void ow_spawn_update(void);
void ow_spawn_quiet(int frames);           /* after a big beat: 5-15 s     */
void ow_spawn_draw(void);                  /* screen-space parts, after the world */
void ow_spawn_under_dialog(void);          /* runs while a dialogue is on top */
int  ow_spawn_idle(void);                  /* SP5: nothing of the gags moves on screen */
void ow_wrong_rows_override(const OwWrongRow *rows, int n);   /* tests */
int  ow_spawn_debug(int set_next);          /* tests: the live gag; set_next >= 0 sets the cadence */
void ow_beat_step(void);
/* R17: 512 B for scripted overworld scenes (Feast guests, the Say It walk). */
void *ow_scratch_ext(void);

/* overworld_npc.c */
void ownpc_load_props(void);
void ownpc_spawn_all(void);                /* everybody at their spot: a new picture */
void ownpc_recast(void);                   /* SP4: the same town, a changed cast     */
void ownpc_cast_tick(void);                /* SP4: once per tick, whoever waits goes to their spot unseen */
int  ownpc_cast_waiting(void);             /* SP4: how many wait (tests)             */
void ownpc_update(void);
int  ownpc_find(int id);
int  ownpc_blocks(int32_t x, int32_t y, int self);    /* NPC at q4 pos?     */
void ownpc_face_player(int i);
void ownpc_add_billboards(int32_t vx0, int32_t vy0, int32_t vx1, int32_t vy1);
int  ownpc_nest_near(int32_t x, int32_t y);             /* nest or -1      */

/* overworld.c */
int  ow_walkable_cell(int cx, int cy, int from_fh);
int  ow_floor_h(int cx, int cy);
int  ow_sees(int32_t x, int32_t y);        /* SP4: may this q4 position be on screen? */
int  ow_prop_blocks(int32_t x, int32_t y, int r);
#ifdef DOOMO_PLATFORM_GBA
/* Body and ground shadow against this billboard batch's exact GBA view.
 * This does not decide whether an overhead marker or emote is visible. */
int  ow_body_in_view(int32_t x, int32_t y, int z);
int  ow_image_in_view(int32_t x, int32_t y, int z, const DoomoImage *img, int flags);
#endif

/* overworld_fx.c */
void owfx_scratch_lost(void);              /* images must be made again  */
void owfx_init(void);
void owfx_update(void);
void owfx_draw_world(void);                /* particles, fireworks          */
void owfx_draw_hud(void);
/* CL1 (clarity C1): the bottom row of the HUD band (objective pill + clock) the last HUD frame drew, and the
 * objective pill's rect (w 0: none). The toast lane and the region banner sit under it. */
int  owfx_hud_band(int *obj_x, int *obj_y, int *obj_w, int *obj_h);
/* CL1: the story's first controls hint, shown in the bottom prompt slot for OW_HINT_TICKS once the banner is gone */
#define OW_CONTROLS_HINT STR_ICON_A " Talk  " STR_ICON_B " Run  START Menu  SEL Map"
#define OW_HINT_TICKS 120
void owfx_draw_pause(void);
void owfx_draw_pause_ex(int settled);   /* 1: backdrop already dimmed in the held pages */
const DoomoImage *owfx_marker(int flags, int t);
const DoomoImage *owfx_emote(int emo);
int  owfx_minimap(int x, int y, int scale, int map_id);   /* returns how many thread dots it drew (SP4) */
void owfx_thread_dot(int x, int y, int scale);
/* clarity C7: the "you" marker the mini-map and the quest log's Map tab share (centre, map scale, frame),
 * and the top of the goal arrow's area (the HUD band above it holds the objective pill and the clock) */
void owfx_you_marker(int cx, int cy, int scale, uint32_t t);
#define OWFX_ARROW_TOP 30
int  owfx_daylight(void);
void owfx_world_to_screen(int32_t x, int32_t y, int *sx, int *sy);

/* (ST1) the left stick's walking speed, 1/256 of the walk (overworld.c) */
int ow_stick_speed_q8(int mag, int run);
/* One stride frame takes five walking ticks or three running ticks.
 * Integrate phase rather than reinterpreting elapsed ticks at a new rate. */
static inline uint16_t ow_stride_step(uint16_t phase, int moved, int running)
{
    if (!moved) return 0;
    phase = (uint16_t)(phase + (running ? 5 : 3));
    return phase >= 60 ? (uint16_t)(phase - 60) : phase;
}
static inline int ow_stride_frame(uint16_t phase)
{
    return (phase >= 30 ? 2 : 0) + (phase >= 45 || (phase >= 15 && phase < 30));
}
void ow_add_billboard(int32_t x, int32_t y, int z, const DoomoImage *img, int flags, int light);

#endif

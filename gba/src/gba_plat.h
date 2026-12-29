/* gba_plat.h - internal interfaces between the GBA platform modules
 * (owner: gba). The public contract is core/include/doomo/platform.h. */
#ifndef GBA_PLAT_H
#define GBA_PLAT_H

#include "gba_hw.h"
#include "doomo/types.h"
#include "doomo/platform.h"
#include "doomo/scene.h"

#define SCREEN_W 240
#define SCREEN_H 160

/* ---- main / timing (main.c) ------------------------------------------- */
extern volatile uint32_t gba_vblanks;      /* incremented by the VBlank IRQ */
extern void (*volatile gba_vbl_hook)(void);   /* SP5: called by the VBlank IRQ while set (loadfade.c; main.c flip_irq) */
extern volatile uint32_t gba_key_latch;    /* LS-IN: every key seen held at any VBlank since read_pad last ran */
extern uint32_t gba_frames;                /* doomo_frame() calls          */
extern uint32_t gba_work_last;   /* V10: cycles the last drawn frame took */
extern uint32_t gba_keys;                  /* raw KEYINPUT bits (1 = held)  */
/* 1 while the current doomo_frame() is a catch-up tick whose drawing is
 * skipped (the renderer could not keep 30 fps). All plat_* drawing calls
 * return immediately when set. */
extern int gba_nodraw;
/* gba_nodraw values other than 0 (draw in Mode 4) and 1 (a skipped tick;
 * the only value plat_draw_skipped() reports): every 2D call's fast path
 * tests gba_nodraw == 0 only, and its slow path (vid_route, canvas.c)
 * tells these apart (G5, docs/GBA.md section 6b) */
#define GBA_NODRAW_CANVAS  2     /* a tile frame: 2D goes to the canvas  */
#define GBA_NODRAW_MEASURE 3     /* Mode 4 + the canvas tile estimate    */
#define GBA_NODRAW_FIRST   4     /* nothing drawn yet this frame         */
#define GBA_NODRAW_PANEL   5     /* Mode 4, panels up (G7, panel.c): 2D calls are checked */
#define GBA_NODRAW_TRACK   6     /* Mode 4 after plat_stage_end (SP7, stage.c): 2D calls widen
                                    the page's overlay box (and panels are checked as with 5) */
#define GBA_NODRAW_CLIP    7     /* Mode 4 inside plat_clip .. plat_clip_end (G2-EX, stage.c): plat_rect,
                                    plat_shade_rect and plat_image draw only inside the clip box */
uint32_t gba_read_pad(void);             /* BTN_* mask incl. SYNTH_XY flag */
void cutview_enter(void);                 /* debug cutscene viewer (cutview.c) */
void gba_pacing_reset(void);             /* forget frame debt (after loads) */
uint32_t gba_stack_used(void);          /* main stack high-water mark, bytes */
void plat_init_hw(void);

#define GBA_MAILBOX_MAGIC 0x42474D44u    /* "DMGB" */
typedef struct GbaMailbox {
    uint32_t magic;                      /* GBA_MAILBOX_MAGIC once booted  */
    uint32_t ticks;                      /* doomo_frame() calls (30 Hz)    */
    uint32_t drawn;                      /* frames actually presented      */
    uint32_t fps10;                      /* engine test: fps x 10          */
    /* harness commands (game ROM, hcmd.c): the harness writes arg, then
     * cmd; the ROM runs it between two logic ticks, writes result and
     * clears cmd */
    uint32_t cmd, arg, result, cycles;
    /* profiling (harness "fps"): CPU cycles of the logic ticks' work
     * (plat_begin_frame .. plat_end_frame, before the vblank wait) of the
     * drawn ticks: sum, count, worst; the harness reads and resets them */
    uint32_t work_sum, work_n, work_max;
    char name[20];                       /* GBA_HC_SCENE / _PUSH argument   */
    /* harness "sync on" (G1): the game loop stops at its top once
     * hold_at ticks have run (gba_harness_hold) and runs the harness's
     * commands there until the harness moves hold_at on, so scripts act
     * on exact ticks whatever the frame rate. ~0 (set at boot) = never. */
    uint32_t hold_at;
    /* harness "vhash-seq" (G1): nonzero = draw every tick (no catch-up
     * ticks), so every tick's frame can be hashed */
    uint32_t draw_all;
    /* (CL4) plat_test_flags() (plat_ext.h PLAT_TEST_*): 0 at boot (a real
     * cartridge); the harness writes PLAT_TEST_NO_TIPS once the ROM is up,
     * or 0 after a script's "tips on" */
    uint32_t test_flags;
} GbaMailbox;
extern volatile GbaMailbox gba_mailbox;
enum { GBA_HC_NONE, GBA_HC_SAVE, GBA_HC_LOAD, GBA_HC_EXISTS, GBA_HC_TOWN_FILL,
       GBA_HC_TOWN_CRC, GBA_HC_VERIFY, GBA_HC_SCENE, GBA_HC_PUSH };
void gba_harness_cmd(void);              /* hcmd.c */
void gba_irq_init(void) IWRAM_CALL;          /* irq.iwram.c */
/* Cycle counter: timers 2+3 cascaded at 16.78 MHz. */
static inline uint32_t gba_cycles(void) {
    uint16_t hi, lo, hi2;
    do { hi = REG_TM3D; lo = REG_TM2D; hi2 = REG_TM3D; } while (hi != hi2);
    return ((uint32_t)hi << 16) | lo;
}
void gba_pslice_frame_end(uint32_t work);   /* pslice.c (SP2) */
void gba_pslice_idle(uint32_t target_vblank, int lines_before);
uint32_t gba_work_now(void);             /* main.c: cycles of this tick's work so far, without the waits */
void gba_log(const char *msg);
void gba_logf(const char *fmt, ...);   /* tiny printf: %d %u %x %s %c   */

/* ---- video (video.c) ---------------------------------------------------- */
/* The page being drawn (not displayed). 240x160 bytes, halfword access only. */
extern uint16_t *gba_back;
void video_init(void);
void video_load_palette(void);
void video_flip(void);                   /* wait for vblank pacing + flip */
void gba_flip_settle(void);              /* the page handed to the VBlank IRQ is on screen: before the first drawing */
void gba_flip_race(int rows);            /* ... or only its top `rows` rows are free to draw into */
int  gba_flip_pending(void);             /* 1 while it still waits for its VBlank */

/* ---- the arena (bigbuf.c; G0, task #77) --------------------------------- */
/* ONE EWRAM block holds, in turn or side by side, what used to be three:
 * the core's scene scratch (12 KB), the platform's 17 KB gba_big and the
 * core's per-frame billboard list (2.4 KB) - 32,096 B, now 26,992 B:
 *
 *   [0, claim)              the scene scratch: scene_scratch(owner, size)
 *                           claims `size` <= DOOMO_SCENE_SCRATCH from 0
 *   ... free ...
 *   [BB - bytes, BB)        the region of the platform owner that claimed
 *                           it last (gba_big_claim): the overworld's lit
 *                           tiles, the raycaster's buffers, the house
 *   [BB, GBA_ARENA_SIZE)    doomo_frame_bb (filled and read inside a draw)
 *   [claim, GBA_ARENA_SIZE) plat_save_scratch(): saves run in an update,
 *                           when no billboards are live
 *
 * A scene owns [0, claim) and nothing more; whatever a platform owner keeps
 * in its region is a cache that is rebuilt when another owner or a save
 * took the memory, or (overworld, house) after a new scratch claim
 * (scene_scratch_gen()). The r3d region fits beside the largest claim
 * (12 KB: the weapon views of combat), so claims never cost it its roof
 * table; the overworld's tile cache (17 KB) fits beside the story
 * overworld's 6.5 KB and uses only its upper half beside a larger claim;
 * the house needs a claim <= 7.2 KB (the house scene's is 2.8 KB). Measured
 * fps-neutral on every scene of the G0 tour (docs/GBA.md section 3). */
/* (plain integers: bigbuf.c hands them to the assembler too) */
#define GBA_ARENA_SIZE 26992
#define GBA_BB_BYTES   2400             /* DOOMO_FRAME_BB_MAX billboards (asserted) */
#define GBA_ARENA_BB   (GBA_ARENA_SIZE - GBA_BB_BYTES)
extern uint8_t gba_arena[];
/* a platform owner's region: the `bytes` right below the billboards */
#define GBA_BIG(bytes) (gba_arena + GBA_ARENA_BB - (bytes))
#define GBA_BIG_R3D    12296            /* the raycaster's region:        */
#define GBA_BIG_CLIPS  0                /*   clip checkpoints     6,720 B */
#define GBA_BIG_BOT    5632             /*   (in an update: the autopilot's BFS, H10) */
#define GBA_BIG_LOOK   6720             /*   look number per cell 4,096 B */
#define GBA_BIG_SPR    10816            /*   sprite order         1,024 B */
#define GBA_BIG_ROOF   11840            /*   roof height per look   256 B */
#define GBA_BIG_LIMIT  12096            /*   looks up to a height   200 B */
#define GBA_BIG_OW     17152            /* the overworld's lit tiles (32 x 2 x 268) */
#define GBA_BIG_ROOM   17200            /* the house: RBig + harness RTest (H8: +328, the lamp pools) */
/* the hot regions' bases as plain symbols (bigbuf.c), so the renderers'
 * addressing is the same as with a block of their own */
extern uint8_t gba_r3d[];               /* == GBA_BIG(GBA_BIG_R3D) */
extern uint8_t gba_ow[];                /* == GBA_BIG(GBA_BIG_OW)  */
extern uint32_t gba_big_epoch;          /* (SP5) bumps whenever gba_big_claim changes the owner or the claim */
extern uint8_t gba_room[];              /* == GBA_BIG(GBA_BIG_ROOM) */
enum { GBA_BIG_FREE, GBA_BIG_BY_OW, GBA_BIG_BY_R3D, GBA_BIG_BY_SAVE, GBA_BIG_BY_ROOM, GBA_BIG_BY_ISL };
void gba_big_claim(int who);
/* (H10) the autopilot's BFS work area (core/src/combat_bot.c, demo mode
 * and tests): GBA_BIG_BOT bytes at the bottom of the raycaster's clip
 * checkpoints, which hold data only inside plat_view3d() (a draw); the BFS
 * runs in an update. gba_bot_claim() claims the region as the raycaster
 * (its look table stays valid; any other owner rebuilds its cache). A
 * symbol of its own like gba_r3d, so the BFS addresses it as it did its
 * statics. 5,632 B borrowed with no new EWRAM allocation. */
extern uint8_t gba_bot_work[];          /* == gba_r3d + GBA_BIG_CLIPS */
void gba_bot_claim(void);
/* 1 if a region of `bytes` clears the scene scratch's current claim */
int  gba_big_fits(uint32_t bytes);
/* scene_scratch.c: the claimed size (0: none) and a counter that changes
 * on every claim */
uint32_t scene_scratch_used(void);
uint32_t scene_scratch_gen(void);

/* ---- 3D (r3d*.c) --------------------------------------------------------- */
void r3d_init(void);
extern uint8_t gba_view3d_frame, gba_view3d_pace;
void r3d_gov_flip(int frame, uint32_t took, uint32_t work);
uint32_t r3d_presentation_cap(int frame);
typedef struct R3DStats {
    uint32_t cycles_total, cycles_cols, cycles_planes, cycles_sprites;
    uint16_t holes, spans, events_overflow, columns;   /* holes: near characters hid parts of the last picture */
    uint16_t indoors, occluded_sprites;
} R3DStats;
extern R3DStats r3d_stats;

/* ---- overworld (overworld.c) --------------------------------------------- */
void ow_init(void);

/* ---- audio (audio.c, mixer in irq.iwram.c) ------------------------------- */
void audio_hw_init(void);

/* ---- save (save_flash.c) ------------------------------------------------- */
void flash_init(void);
int  flash_detected(void);               /* 0 none, else chip size in KB */
const char *flash_chip_name(void);

#endif

/* pslice.c - when the portrait cache's sliced jobs run on the GBA (SP2, X1; owner: gba).
 *
 * The core cuts every portrait / figure / chibi re-render into slices (portrait.c: the set-up and 25 pieces of
 * the layer groups; mostly 1-8 ms each on the GBA). This file decides where they go:
 *
 *   - Idle time (gba_pslice_idle, from video_flip): after a drawn frame, while it waits for its vblank, slices
 *     run as long as the next one's measured cost fits before that vblank. A frame of 20 ms leaves ~13 ms a
 *     tick, and nothing on screen waits for it.
 *   - Inside a frame (plat_portrait_slice_ok): a slice runs when the last frame's own work (without the slices
 *     it ran) plus the slices already run this tick plus this one stay inside the vblank the frame needs anyway
 *     (a 22 ms frame has room up to 33.4 ms, a 40 ms one up to 50.1 ms), or when the job has waited PATIENCE
 *     ticks (PATIENCE_BIG for a slice over ~5 ms; one slice then: animations always move on).
 *   - The core forces slices itself for a job behind a stand-in that is due (portrait.c, PC_STANDIN).
 *
 * Costs are learned per slice class (PORTRAIT_SLICE_CLASSES: kind x slice): the newest sample, or the old
 * value less an eighth if that is more (a slow outlier fades in a few samples, a fast one never lowers the
 * guess at once). 172 B of EWRAM. Idle time takes a class that was never timed by its usual cost (cost_first).
 *
 * (S2-9) The weapon picture of Rivet's workshop is composed in idle time too (core/src/weld_slice.c): after the
 * portrait cache's slices, when at least WELD_MIN_CYC are left before the vblank, weld_idle_run() gets the time up
 * to WELD_MARGIN_CYC before it and stops by its own clock (gba_work_now(), main.c): one pass of whatever length
 * fits, because a pass costs ~0.9 ms before its first unit. Its row loops are ARM code of the IWRAM overlay's UI
 * group: gba_weld_rows_in() / gba_weld_rows_out() bring the group in around a pass and put back what was there
 * (the workshop keeps the UI group in, plat_ui_loops(), so nothing is copied there). A slice inside a frame (only
 * when the frames leave no idle time for 4 ticks) is forced by the core and only timed here (its class is none of
 * the table's: nothing is learned). */
#include "gba_plat.h"
#include "iwram_ovl.h"
#include "doomo/portrait.h"
#include "doomo/pslice_policy.h"

/* weak references: the engine test's NOCORE build links no portrait cache (then there is nothing to run) */
extern int portrait_idle_next(void) __attribute__((weak));
extern void portrait_idle_run(void) __attribute__((weak));
extern int weld_idle_next(void) __attribute__((weak));      /* (S2-9) core/src/weld_slice.c */
extern void weld_idle_run(uint32_t until) __attribute__((weak));

#define FRAME_CYC   280896u                 /* one video frame */
#define LINE_CYC    1232u
#define MARGIN_CYC  6000u
#define MARGIN_WIDE_CYC 60000u
#define PATIENCE    4                       /* ticks a job may wait for room before one cheap slice is forced */
#define PATIENCE_BIG 15                     /* ... before one dear slice (over CHEAP_CYC) is */
#define CHEAP_CYC   90000u
#define BLANK_CYC   30000u                  /* a page change still fits the blank this long after the VBlank (of 83,776) */
#define NCLS        PORTRAIT_SLICE_CLASSES
#define IDLE_MIN_CYC    26000u              /* choosing a slice costs up to ~1.1 ms (three cache searches): with less idle
                                             * time than that, or a frame that is already late, do not even look */
#define WELD_MIN_CYC    50000u              /* (S2-9) a weapon pass is worth starting with 3 ms of idle time */
#define WELD_MARGIN_CYC 25000u              /* ... and stops looking for work 1.5 ms before the vblank (it looks at
                                             * the clock every ~1 ms of work, and a row is up to 0.5 ms) */

static uint16_t cost64[NCLS];               /* learned cost, 64-cycle units (0: never timed) */
static uint32_t c0;                         /* gba_cycles() when the slice started */
static uint32_t spent;                      /* cycles of slices run inside this tick's frame */
static uint32_t spent_tick;                 /* the tick `spent` belongs to */
static uint32_t base_last;                  /* the last drawn frame's work without its slices */
static uint8_t  in_idle;

/* Portrait finishing may use spare overlay code only while it is
 * already resident. Never replace an overlay beneath a live caller. */
int gba_portrait_overlay_ready(void)
{
#ifdef DOOMO_HOOF_SLICE
    return iwram_ovl_current() == OVL_UI;
#else
    return iwram_ovl_current() == OVL_OW;
#endif
}

/* What a slice costs on most faces, bodies and poses, in 1,024 cycles, for the first one of its class since the
 * console was switched on. */
static const uint8_t cost_first[NCLS] = {
    /* portrait */ 18, 2, 19, 73, 1, 64, 48, 55, 13, 54, 48, 31, 144, 17, 103, 41, 1, 89, 17, 27, 38, 26, 39, 46, 2, 9,
    /* figure */ 23, 136, 48, 55, 116, 61, 65, 38, 20, 52, 63, 20, 87, 18, 56, 4, 1, 111, 22, 40, 51, 56, 54, 47, 2, 9,
    /* chibi, fighter */ 15, 9, 1, 27, 54, 16, 28, 18, 1, 1, 3, 2, 41, 2, 2, 1, 48, 48, 3, 25, 20, 21, 29, 33, 2, 4,
};
DOOMO_STATIC_ASSERT(sizeof cost_first == NCLS, a_first_cost_for_every_slice_class);

static uint32_t cost_of(int cls)
{
    return cost64[cls] ? (uint32_t)cost64[cls] << 6 : (uint32_t)cost_first[cls] << 10;
}

static uint32_t est(int cls)
{
    uint32_t c = cost_of(cls);
    return c + c / 10 + MARGIN_CYC;
}

static void learn(int cls, uint32_t c)
{
    uint32_t old, v;
    if (cls < 0 || cls >= NCLS) return;
    old = cost_of(cls);                 /* (one cheap face says little about the next: a bald one's hair) */
    v = old - old / 8;
    if (c > v) v = c;
    v >>= 6;
    cost64[cls] = (uint16_t)(v > 0xFFFFu ? 0xFFFFu : v ? v : 1);
}

/* (G2-EX) `make PSLICE_DET=1`: every slice goes at once and none runs in idle time, so a ROM's frames depend on
 * its ticks only (frame-for-frame checks between two ROMs; never a game build) */
#ifndef GBA_PSLICE_DET
#define GBA_PSLICE_DET 0
#endif

int plat_portrait_slice_ok(int cls, int waited)
{
    uint32_t base = base_last;
    c0 = gba_cycles();
    if (in_idle || GBA_PSLICE_DET) return 1;
    if (spent_tick != gba_frames) { spent_tick = gba_frames; spent = 0; }
    if (waited < 0) return 1;                               /* forced by the core: just timed */
    /* (a frame that is over 2 vblanks anyway varies more from tick to tick: a wider margin keeps its slices off the
     * next vblank; S3-2: a forced slice costs at most one more vblank: doomo/pslice_policy.h) */
    if (cls < 0 || cls >= NCLS || !cost64[cls])             /* never timed: nothing to compare, so it waits its patience (S3-2; the old rule used a guessed cost) */
        return spent ? 0 : waited >= PATIENCE_BIG;
    /* a frame that ends a little after its VBlank is still shown in that blank: not late, so no room for slices either */
    if (base - 2 * FRAME_CYC < BLANK_CYC) base = 2 * FRAME_CYC;
    return pslice_ok(base, spent, est(cls), FRAME_CYC, MARGIN_CYC, MARGIN_WIDE_CYC, waited, PATIENCE, PATIENCE_BIG,
                     CHEAP_CYC);
}

void plat_portrait_slice_done(int cls)
{
    uint32_t c = gba_cycles() - c0;
    learn(cls, c);
    if (!in_idle) {
        if (spent_tick != gba_frames) { spent_tick = gba_frames; spent = 0; }
        spent += c;
    }
}

/* plat_end_frame (after its gba_frames++): the work of the drawn frame of tick gba_frames - 1 (gba_work_last),
 * so the next tick knows its base */
void gba_pslice_frame_end(uint32_t work)
{
    uint32_t s = spent_tick == gba_frames - 1 ? spent : 0;
    base_last = work > s ? work - s : 0;
}

/* cycles until `idle_early` scanlines before gba_vblanks reaches `target` (0 if that is past) */
static uint8_t idle_early;
static uint32_t cycles_until(uint32_t target)
{
    uint32_t v, vc, v2, lines;
    do { v = gba_vblanks; vc = REG_VCOUNT; v2 = gba_vblanks; } while (v != v2);
    if ((int32_t)(target - v) <= 0) return 0;
    if (vc >= 160 && vc < 228) lines = 228 - vc + 160;
    else lines = 160 - (vc < 160 ? vc : 160);
    lines += (target - v - 1) * 228u;
    return lines > idle_early ? (lines - idle_early) * LINE_CYC : 0;
}

/* the frame loop, before it waits for vblank `target` (or `early` scanlines less: the beam's race, main.c): run
 * slices while the next one fits */
void gba_pslice_idle(uint32_t target, int early)
{
    int n;
    if (GBA_PSLICE_DET) return;
    idle_early = (uint8_t)early;
    in_idle = 1;
    if (portrait_idle_next && portrait_idle_run)
        for (n = 0; n < 24; n++) {
            int cls;
            if (cycles_until(target) < IDLE_MIN_CYC) break;
            cls = portrait_idle_next();
            if (cls < 0 || cls >= NCLS || est(cls) > cycles_until(target)) break;
            portrait_idle_run();            /* calls plat_portrait_slice_ok / _done: timed and learned */
        }
    in_idle = 0;
    /* (S2-9) then the weapon picture under way, if the frame just drawn asked for one: one pass until the vblank */
    if (weld_idle_next && weld_idle_run && weld_idle_next() >= 0) {
        uint32_t left = cycles_until(target);
        if (left >= WELD_MIN_CYC) weld_idle_run(gba_work_now() + left - WELD_MARGIN_CYC);
    }
}

/* (S2-9) core/src/weld_slice.c, around a slice: the IWRAM overlay's UI group in (returns the group that was
 * there), and that group back. Never called from an IRQ (iwram_ovl.h). */
int gba_weld_rows_in(void)
{
    int had = iwram_ovl_current();
    if (had != OVL_UI) iwram_ovl_use(OVL_UI);
    return had;
}

void gba_weld_rows_out(int had)
{
    if (had != OVL_UI && had != OVL_NONE) iwram_ovl_use(had);
}

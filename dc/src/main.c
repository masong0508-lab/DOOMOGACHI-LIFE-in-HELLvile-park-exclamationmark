/* main.c - Dreamcast entry point, video and PVR setup, the 30 Hz frame
 * loop and its pacing (owner: dreamcast). The controls are pad.c (DC4),
 * the sound audio.c (DC5: one record per logic tick, dc_audio_frame).
 *
 * Frame protocol (ARCHITECTURE.md, platform.h):
 *     plat_init_hw(); doomo_init();
 *     for (;;) { b = dc_read_pad(); plat_begin_frame(); doomo_frame(b);
 *                plat_end_frame(); }
 *
 * Logic runs at 30 Hz, scheduled on the SH4's microsecond timer so the game
 * runs at the same speed on 60 Hz (VGA, NTSC) and 50 Hz (PAL) displays. A
 * drawn tick is one PVR scene: the 2D layer (DC3, gfx2d.c) collects the
 * tick's drawing as a prim list, and plat_end_frame submits it (pvr2d.c:
 * wait until the PVR takes a new scene, send the list); the PVR shows it
 * at the next vblank while the game builds the next tick. When the game
 * falls more than a tick behind (a slow
 * scene), the next tick runs with drawing skipped (dc_nodraw), but never
 * two in a row, like the GBA's catch-up ticks. Video mode: 640x480 in
 * RGB565; KOS picks VGA (480p) or interlaced NTSC/PAL from the cable. The
 * core draws a 320x240 logical screen at 2x (DC3, dc2d.h).
 */
#include <kos.h>
#include <dc/video.h>
#include <dc/pvr.h>
#include <dc/vblank.h>
#include <arch/timer.h>
#include "dc_plat.h"
#include "vmupet.h"
#include "dc2d.h"
#include "dc3d.h"
#include "room_int.h"
#include "doomo/game.h"
#include "doomo/talk.h"
#include "doomo/input.h"
#include "doomo/palette.h"
#ifdef DOOMO_HOOF_SLICE
#include "hoof_dc.h"
#include "game.h"
#endif

KOS_INIT_FLAGS(INIT_DEFAULT);

#define DC_TICK_US 33333u               /* 30 Hz logic */

volatile uint32_t dc_vblanks;
uint32_t dc_frames;
int dc_nodraw;

static uint64_t boot_us;                /* timer at main() */
static uint64_t logic_base_us;          /* timer at logic tick 0 */
static uint64_t work_us0;               /* timer at plat_begin_frame */
static int      skipped_in_row;
static int      scene_open;             /* this tick draws (a PVR scene at its end) */

#ifdef DOOMO_HOOF_SLICE
static uint32_t hoof_field;
int dc_hoof_two_fields;
#endif

uint32_t dc_us(void) { return (uint32_t)(timer_us_gettime64() - boot_us); }

static void on_vblank(uint32_t code, void *data)
{
    (void)code; (void)data;
    dc_vblanks++;
}

/* ---- video ----------------------------------------------------------------------- */
static void video_init(void)
{
    int cable = vid_check_cable();
    vid_set_mode(DM_640x480, PM_RGB565);
    dc2d_be_init();                     /* pvr2d.c: the PVR for the 2D layer */
    dc_logf("DC: video 640x480 %s", cable == CT_VGA ? "VGA" :
            cable == CT_RGB ? "RGB" : cable == CT_COMPOSITE ? "composite" : "?");
}

/* ---- frame pacing ------------------------------------------------------------------- */
void dc_pacing_reset(void)
{
    logic_base_us = timer_us_gettime64() - (uint64_t)dc_frames * DC_TICK_US;
    skipped_in_row = 0;
#ifdef DOOMO_HOOF_SLICE
    hoof_field = dc_vblanks;
#endif
}

/* DC6B: microseconds since this tick's plat_begin_frame (the view sizes itself by what is left of the tick) */
uint32_t dc3d_be_tick_us(void) { return (uint32_t)(timer_us_gettime64() - work_us0); }

void plat_begin_frame(void)
{
    uint64_t now = timer_us_gettime64();
    uint32_t due = (uint32_t)((now - logic_base_us) / DC_TICK_US);
    work_us0 = now;
#ifdef DOOMO_HOOF_SLICE
    if (!(vid_mode->flags & VID_PAL)) {
        /* Keep the audio producer and simulation at 30 Hz even when
         * NTSC refresh is slightly slower than 60 Hz. Occasionally a
         * tick owns one refresh and presents the accepted endpoint. */
        if (dc_vblanks - hoof_field > 2 || due > dc_frames + 2)
            dc_pacing_reset();
        uint64_t next = logic_base_us + (uint64_t)(dc_frames + 1) * DC_TICK_US;
        dc_hoof_two_fields = next > now + 25000u;
        due = dc_frames;
    }
#endif
    if (due > dc_frames + 6) {          /* way behind (loading): forget the debt */
        dc_pacing_reset();
        due = dc_frames;
    }
    if (due > dc_frames + 1 && !skipped_in_row && !dc_mailbox.draw_all) {
        dc_nodraw = 1;
        skipped_in_row = 1;
        dc2d_begin(0);
        return;
    }
    dc_nodraw = 0;
    skipped_in_row = 0;
    dc2d_begin(1);
    scene_open = 1;
}

int plat_draw_skipped(void) { return dc_nodraw == 1; }

#ifdef DOOMO_HOOF_SLICE
static uint32_t hoof_last_draw_us;      /* the last drawn frame's work */
#endif

static void submit_frame(void)
{
    if (scene_open) {
        uint32_t w;
        dc2d_end();                     /* submit the tick's prims to the PVR */
        w = (uint32_t)(timer_us_gettime64() - work_us0);
#ifdef DOOMO_HOOF_SLICE
        hoof_last_draw_us = w;
#endif
        dc_view3d_work(w);              /* enables bounded optional texture warmup; visibility stays fixed */
        dc_mailbox.work_sum += w;
        dc_mailbox.work_n++;
        if (w > dc_mailbox.work_max) dc_mailbox.work_max = w;
        scene_open = 0;
        dc_mailbox.drawn++;
        dc_mailbox.gfx_prims = dc2d_stats.prims;
        dc_mailbox.gfx_prims_max = dc2d_stats.prims_max;
        dc_mailbox.gfx_vbytes = dc2d_stats.vbytes;
        dc_mailbox.gfx_vbytes_max = dc2d_stats.vbytes_max;
        dc_mailbox.gfx_dropped = dc2d_stats.dropped;
        dc_mailbox.gfx_uploads = dc2d_stats.uploads;
        dc_mailbox.gfx_evictions = dc2d_stats.evictions;
        dc_mailbox.gfx_tex_live = (uint32_t)dc2d_tex_live();
        dc_mailbox.g3d_us = dc3d_stats.us_last;          /* DC7: the 3D views */
        dc_mailbox.g3d_us_max = dc3d_stats.us_max;
        dc_mailbox.g3d_us_sum = dc3d_stats.us_sum;
        dc_mailbox.g3d_n = dc3d_stats.us_n;
        dc_mailbox.g3d_polys = dc3d_stats.polys;
        dc_mailbox.g3d_polys_max = dc3d_stats.polys_max;
        dc_mailbox.g3d_bytes_max = dc3d_stats.bytes_max;
        dc_mailbox.g3d_dropped = dc3d_stats.dropped;
        dc_mailbox.g3d_cut = dc3d_stats.cut_n;
        dc_mailbox.g3d_dist_min = dc3d_stats.cast_min;
        dc_mailbox.g3d_held = dc3d_stats.held_n;          /* DC6D */
        dc_mailbox.g3d_bare = dc3d_stats.bare_n;
        dc_mailbox.room_us = dc_room_stats.us_last;      /* DC8: the house */
        dc_mailbox.room_us_max = dc_room_stats.us_max;
        dc_mailbox.room_us_sum = dc_room_stats.us_sum;
        dc_mailbox.room_n = dc_room_stats.n;
        dc_mailbox.room_shells = dc_room_stats.shells;
        dc_mailbox.room_shell_us_max = dc_room_stats.shell_us_max;
        dc_mailbox.room_decodes = dc_room_stats.decodes;
        dc_mailbox.room_prims_max = dc_room_stats.prims_max;
    }
}

#ifdef DOOMO_HOOF_SLICE
static void wait_hoof_field(void)
{
    ++hoof_field;
    while ((int32_t)(hoof_field - dc_vblanks) > 0) vid_waitvbl();
}
#endif

void plat_end_frame(void)
{
    uint64_t next;
    dc_frames++;
    dc_mailbox.ticks = dc_frames;
#ifndef DOOMO_HOOF_SLICE
    dc_busy_end();                      /* S2-10: a save / load / build card ends with its tick */
#endif
    dc_audio_frame();                   /* DC5: this tick's sound, queued */
    submit_frame();
#ifdef DOOMO_HOOF_SLICE
    if (!(vid_mode->flags & VID_PAL)) {
        wait_hoof_field();
        if (!dc_hoof_two_fields) return;
        /* The in-between picture needs its draw to fit in one field: a
         * frame as heavy as the PVR field's (20-30 ms) shows once a tick. */
        if (hoof_last_draw_us > 12000u) { wait_hoof_field(); return; }
        hoof_game_sample(dc_read_pad());
        if (hoof_game_needs_endpoint()) {
            work_us0 = timer_us_gettime64();
            dc2d_begin(1);
            scene_open = 1;
            dc_hoof_draw(0);
            submit_frame();
        }
        wait_hoof_field();
        return;
    }
#endif
    /* wait for the next tick's slot; the vblank wait keeps the CPU idle */
    next = logic_base_us + (uint64_t)dc_frames * DC_TICK_US;
#ifndef DOOMO_HOOF_SLICE
    {   /* TD1: one slice of the Talk bank's disc read, if the slot has the time (talkdisc.c) */
        uint64_t now = timer_us_gettime64();
        dc_talk_pump(now + 2000u < next ? (uint32_t)(next - now - 2000u) : 0u);
    }
#endif
    while (timer_us_gettime64() + 2000u < next)
        vid_waitvbl();
    while (timer_us_gettime64() < next) {}
}

/* ---- boot ------------------------------------------------------------------------------ */
void plat_init_hw(void)
{
    dc_mailbox.ticks = 0;
    dc_mailbox.drawn = 0;
    dc_mailbox.hold_at = 0xFFFFFFFFu;  /* harness sync: no hold */
    dc_mailbox.draw_all = 0;
    /* the magic last: a harness that sees it may post a hold_at at once */
    __asm__ __volatile__("" ::: "memory");
    dc_mailbox.magic = DC_MAILBOX_MAGIC;
    vblank_handler_add(on_vblank, NULL);
    video_init();
    dc2d_init();                        /* palettes, font pages, texture cache */
#ifdef DOOMO_HOOF_SLICE
    dc_log("UNIVERSE'S HOOF DC: boot ok");
#else
    dc2d_text_hd_fn(talk_text_hd);      /* DC10B: HD glyphs while the Talk screen is open */
    dc_log("DOOMOGACHI DC: boot ok");
#endif
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    boot_us = timer_us_gettime64();
    plat_init_hw();
#ifdef DOOMO_HOOF_SLICE
    dc_hoof_run();
#else
    dc_boot_egg();                      /* X8: hold A+B+X+Y+START at power-on */
    dc_vmu_init();                      /* DC4: learn the VMU once (vmusave.c) */
    dc_audio_init();                    /* DC5: the AICA stream (audio.c) */
    dc_fmv_play();                      /* DC9C: the boot FMV, START skips (fmv.c) */
    doomo_init();
    dc_pad_init();                      /* DC4: analog feel on (pad.c) */
    dc_pacing_reset();
    dc_logf("DC: core up in %u us, loop at 30 Hz", (unsigned)dc_us());
    for (;;) {
        uint32_t b;
        dc_harness_hold();
        if (dc_mailbox.cmd) {
            dc_audio_stall(1);          /* DC5: a harness save may take seconds */
            dc_harness_cmd();
        }
        b = dc_read_pad();
        plat_begin_frame();
        doomo_frame(b);
        plat_end_frame();
        dc_vmu_poll();                  /* DC4: a changed config record, written behind */
        dc_vmupet_poll(dc_frames);      /* the pet on the VMU's screen (vmupet.c) */
    }
#endif
    return 0;
}

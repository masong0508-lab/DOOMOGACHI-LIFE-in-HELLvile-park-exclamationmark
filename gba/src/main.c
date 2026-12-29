/* main.c - GBA entry point, frame pacing, input and misc platform calls
 * (owner: gba).
 *
 * Frame protocol (ARCHITECTURE.md):
 *     plat_init_hw(); doomo_init();
 *     for (;;) { b = read_pad(); plat_begin_frame(); doomo_frame(b);
 *                plat_end_frame(); }
 * Logic runs at 30 Hz: a drawn frame is presented every 2nd vblank. When
 * a frame takes longer (heavy 3D), the next tick runs as a "catch-up"
 * tick with drawing skipped (gba_nodraw), so game speed stays 30 Hz while
 * the display drops to 20/15 fps instead of the game slowing down.
 * (SP8, G-C1) After a 3D frame two catch-up ticks may run in a row, so the
 * shooter's logic keeps its 30 ticks/s even when a frame takes 4-5
 * vblanks (the display then drops to 10 fps at worst, which the
 * governor in r3d.c avoids by going back to the sharp level).
 */
#include <stdarg.h>
#include "gba_plat.h"
#include "hcmd.h"
#ifdef DOOMO_HOOF_SLICE
#include "game.h"
#endif
#include "postfx.h"
#include "canvas_int.h"
#include "doomo/game.h"
#include "doomo/input.h"
#include "doomo/town.h"

volatile uint32_t gba_vblanks;
uint32_t gba_frames;
uint32_t gba_work_last;
uint32_t gba_keys;
int gba_nodraw;

/* Test-harness mailbox at 0x02000000 (gba.ld): the harness counts logic
 * ticks with it, so scripts are independent of the render frame rate. */
__attribute__((section(".mailbox"), used)) volatile GbaMailbox gba_mailbox;

static volatile uint32_t last_flip_vbl;
static uint32_t work_c0;            /* gba_cycles() at plat_begin_frame */
static uint32_t settle_cyc;         /* of these, spent waiting for the last frame's page (gba_flip_settle) */
static int      skipped_in_row;
/* (SP8) catch-up ticks allowed in a row: 2 after a frame with a 3D view
 * (the shooter keeps 30 logic ticks/s), 1 otherwise (>= 15 fps, as before) */
static uint8_t  skip_max = 1;
static uint32_t logic_base_vbl;     /* vblank count at logic tick 0 */

/* ---------------------------------------------------------------------- */
/* debug log (mGBA: 0x04FFF780 enable, 0x04FFF600 string, 0x04FFF700 flags) */
static int mgba_log_ok = -1;

void gba_log(const char *msg)
{
    if (mgba_log_ok < 0) {
        REG_MGBA_ENABLE = 0xC0DE;
        mgba_log_ok = (REG_MGBA_ENABLE == 0x1DEA);
    }
    if (!mgba_log_ok || !msg) return;
    {
        volatile char *dst = MGBA_STRING;
        int i = 0;
        while (msg[i] && i < 255) { dst[i] = msg[i]; i++; }
        dst[i] = 0;
        REG_MGBA_FLAGS = 3 | 0x100;    /* level INFO, send */
    }
}

static char *fmt_uint(char *p, char *end, uint32_t v, int base, int width,
                      char pad)
{
    char tmp[12];
    int n = 0;
    do {
        uint32_t d = v % (uint32_t)base;
        tmp[n++] = (char)(d < 10 ? '0' + d : 'a' + d - 10);
        v /= (uint32_t)base;
    } while (v && n < 11);
    while (n < width && n < 11) tmp[n++] = pad;
    while (n > 0 && p < end) *p++ = tmp[--n];
    return p;
}

void gba_logf(const char *fmt, ...)
{
    char buf[200];
    char *p = buf, *end = buf + sizeof(buf) - 1;
    va_list ap;
    va_start(ap, fmt);
    while (*fmt && p < end) {
        if (*fmt != '%') { *p++ = *fmt++; continue; }
        fmt++;
        {
            char pad = ' ';
            int width = 0;
            if (*fmt == '0') { pad = '0'; fmt++; }
            while (*fmt >= '0' && *fmt <= '9') width = width * 10 + (*fmt++ - '0');
            switch (*fmt) {
            case 'd': {
                int v = va_arg(ap, int);
                if (v < 0 && p < end) { *p++ = '-'; v = -v; }
                p = fmt_uint(p, end, (uint32_t)v, 10, width, pad);
                break; }
            case 'u': p = fmt_uint(p, end, va_arg(ap, uint32_t), 10, width, pad); break;
            case 'x': p = fmt_uint(p, end, va_arg(ap, uint32_t), 16, width, pad); break;
            case 's': {
                const char *s = va_arg(ap, const char *);
                while (s && *s && p < end) *p++ = *s++;
                break; }
            case 'c': *p++ = (char)va_arg(ap, int); break;
            case '%': *p++ = '%'; break;
            default: break;
            }
            if (*fmt) fmt++;
        }
    }
    va_end(ap);
    *p = 0;
    gba_log(buf);
}

/* ---------------------------------------------------------------------- */
/* platform.h misc */
void plat_log(const char *msg) { gba_log(msg); }

/* main stack high-water mark: crt0 paints the free IWRAM between the
 * last IWRAM variable and the stack with 0x5AC35AC3 */
uint32_t gba_stack_used(void)
{
    extern uint32_t __iwram_bss_end[], __sp_usr[];
    const uint32_t *p = __iwram_bss_end;
    while (p < __sp_usr && *p == 0x5AC35AC3u) p++;
    return (uint32_t)((uintptr_t)__sp_usr - (uintptr_t)p);
}
const char *plat_name(void) { return "GBA"; }
uint32_t plat_ticks(void) { return gba_frames; }

uint32_t plat_entropy(void)
{
    static uint32_t mix = 0x9E3779B9u;
    if (gba_entropy_pinned) return gba_entropy_pin;   /* harness "seed N" */
    mix ^= gba_cycles() + (gba_vblanks << 16) + REG_VCOUNT + (gba_keys << 7) +
           gba_frames * 2654435761u;
    mix = (mix << 13) | (mix >> 19);
    mix *= 0x85EBCA6Bu;
    mix ^= mix >> 16;
    return mix;
}

/* ---------------------------------------------------------------------- */
/* input */
static uint32_t read_pad(void)
{
    uint16_t ime = REG_IME;
    uint32_t k, b = DOOMO_INPUT_SYNTH_XY;
    REG_IME = 0;                                   /* LS-IN: take and clear the VBlank latch atomically */
    k = ((~(uint32_t)REG_KEYINPUT) & KEY_MASK) | gba_key_latch;
    gba_key_latch = 0;
    REG_IME = ime;
    gba_keys = k;
    if (k & KEY_UP)     b |= BTN_UP;
    if (k & KEY_DOWN)   b |= BTN_DOWN;
    if (k & KEY_LEFT)   b |= BTN_LEFT;
    if (k & KEY_RIGHT)  b |= BTN_RIGHT;
    if (k & KEY_A)      b |= BTN_A;
    if (k & KEY_B)      b |= BTN_B;
    if (k & KEY_L)      b |= BTN_L;
    if (k & KEY_R)      b |= BTN_R;
    if (k & KEY_START)  b |= BTN_START;
    if (k & KEY_SELECT) b |= BTN_SELECT;
    return b;
}
uint32_t gba_read_pad(void) { return read_pad(); }
/* CR9: cycles of this frame's work so far (portrait.c portrait_pump) */
uint32_t gba_work_now(void) { return gba_cycles() - work_c0 - settle_cyc; }
/* plat_ext.h: 0.1 ms since the VBlank the screen's frame came up in (a scanline is 0.0734 ms) */
int plat_frame_age(void)
{
#if defined(GBA_PSLICE_DET) && GBA_PSLICE_DET
    return 0;                                   /* (the exact-comparison ROM's frames never depend on time) */
#else
    uint32_t vb, vc;
    do { vb = gba_vblanks; vc = REG_VCOUNT; } while (vb != gba_vblanks);
    vc = vc >= 160 ? vc - 160 : vc + 68;
    vb = (vb - last_flip_vbl) * 228u + vc;
    return vb > 1000u ? 734 : (int)(vb * 47u >> 6);
#endif
}

/* ---------------------------------------------------------------------- */
/* frame pacing */
void plat_begin_frame(void)
{
    /* Catch up when the logic has fallen more than one tick behind the
     * 30 Hz schedule, but never skip more than skip_max ticks in a row
     * (1: >= 15 fps; SP8: 2 after a 3D frame, >= 10 fps). */
    uint32_t due = (gba_vblanks - logic_base_vbl) >> 1;
    work_c0 = gba_cycles();
    settle_cyc = 0;
    if (due > gba_frames + 6) {
        /* way behind (loading, saving): forget the debt */
        logic_base_vbl = gba_vblanks - gba_frames * 2;
        due = gba_frames;
    }
    if (due > gba_frames + 1 && skipped_in_row < skip_max && !gba_mailbox.draw_all) {
        gba_nodraw = 1;
        skipped_in_row++;
    } else {
#if defined(ENGINE_TEST)
        gba_nodraw = 0;
#else
        gba_nodraw = GBA_NODRAW_FIRST;          /* G5: the first draw call decides */
#endif
        skipped_in_row = 0;
    }
    cv_frame_begin();
    pn_frame_begin();                           /* G7 */
    hold_frame_begin();                         /* S2-11 */
}

/* G5 (canvas.c): a tile frame that cannot be shown after all (its pool
 * overflowed while the screen shows page 1) is not presented: the rest of
 * its drawing is skipped like a catch-up tick's, and the next tick is not
 * skipped on top of it */
void gba_drop_frame(void)
{
    gba_nodraw = 1;
    skipped_in_row = 2;                         /* >= skip_max: never skipped on top */
}

/* platform.h: a catch-up tick's drawing is skipped (all 2D/3D calls are
 * no-ops then), so the core may skip its own drawing work too */
int plat_draw_skipped(void)
{
    return gba_nodraw == 1;
}

void plat_end_frame(void)
{
    static uint32_t stack_hw;
    gba_frames++;
    if ((gba_frames & 127) == 0) {
        uint32_t u = gba_stack_used();
        if (u >= stack_hw + 256) {
            stack_hw = u;
            gba_logf("GBA: main stack high-water %u bytes", (unsigned)u);
        }
    }
    gba_mailbox.ticks = gba_frames;
    if (gba_nodraw == GBA_NODRAW_CANVAS && cv.overflow) cv_drop();   /* G5 */
    if (gba_nodraw != 1) {
        uint32_t w = gba_work_now();
        gba_work_last = w;
        gba_pslice_frame_end(w);                /* SP2: the next tick's room for portrait slices */
        gba_mailbox.work_sum += w;
        gba_mailbox.work_n++;
        if (w > gba_mailbox.work_max) gba_mailbox.work_max = w;
        video_flip();
    }
}

#ifdef DOOMO_HOOF_SLICE
/* Scanlines left before the flip vblank (0 once it has come). */
static uint32_t flip_target;
static int lines_to_flip(void)
{
    uint32_t v = REG_VCOUNT;
    int32_t blanks = (int32_t)(flip_target - gba_vblanks);
    if (blanks <= 0) return 0;
    /* The next vblank starts at line 160. */
    int lines = v < 160 ? (int)(160 - v) : (int)(228 - v + 160);
    return lines + (blanks - 1) * 228;
}
#endif

/* ---- the page handed to the VBlank IRQ ---------------------------------------------------------------------
 * A finished frame used to hold the main thread until its VBlank, 5 ms on average in a 35 ms scene, and only then
 * did the next tick begin. A Mode 4 frame with no OBJs, no tile maps and no loading fade needs only a few registers
 * (and sometimes the palette) in that VBlank. So the IRQ presents it, and the next tick's logic runs meanwhile.
 *
 * The page the next frame draws into is still on screen until then: gba_flip_settle() waits for it. It runs right
 * before the drawing (game.c doomo_frame through plat_draw_begin), at the first 2D or 3D call in case an update
 * draws, before a loading watch, the pocket nap and the harness's hold. All page bookkeeping (panels, held
 * frames, gba_back) is done at the hand-over: it describes the pages, not the screen.
 * The IRQ copies with the CPU only: the main thread may be in the middle of a DMA 3 set-up. It is called through
 * gba_vbl_hook, the loading fade's: a frame is handed over only while no fade is up, and plat_loading() / plat_busy()
 * settle the frame before they take the hook. */
#if !defined(ENGINE_TEST) && !defined(DOOMO_HOOF_SLICE)
#define FLIP_BY_IRQ 1
EWRAM_BSS static struct {
    FlipRegs regs;
    const uint32_t *pal;            /* 128 words, or NULL */
    uint32_t due;                   /* gba_vblanks it may be shown at */
    uint16_t dispcnt, lines;        /* scanlines the copy needs */
} handed;

static volatile uint8_t flip_waits;  /* 1 until the IRQ has presented the frame */
static volatile uint8_t flip_raced;  /* 1: the shown page is being drawn into below the beam: no later blank will do */
static uint8_t after_view;           /* the frame handed over last held a 3D view (plat_draw_begin) */

/* in the VBlank IRQ, after the mixing (up to ~14 lines) */
static void flip_irq(void)
{
    uint32_t vc = REG_VCOUNT;
    if ((int32_t)(gba_vblanks - handed.due) < 0) return;
    if (!flip_raced && (vc < 160 || vc + handed.lines > 227)) return;     /* the IRQ came late in the blank: the next one */
    REG_DISPCNT = handed.dispcnt;
    postfx_write(&handed.regs);
    if (handed.pal) {
        const uint32_t *p = handed.pal;
        vu32 *bg = (vu32 *)BG_PALETTE, *obj = (vu32 *)OBJ_PALETTE;
        int i;
        for (i = 0; i < 128; i++) { uint32_t w = p[i]; bg[i] = w; obj[i] = w; }
    }
    last_flip_vbl = gba_vblanks;
    gba_mailbox.drawn++;
    gba_vbl_hook = NULL;
    flip_waits = 0;
}

/* after cv_pre_flip and postfx_pre_flip: 1 when the IRQ will present this frame */
static int hand_over(uint32_t need)
{
    int page = gba_back == (uint16_t *)VRAM_PAGE1;
    uint32_t v = gba_vblanks;
    if (cv.mode != CV_OFF || (REG_DISPCNT & 7u) != 4u || hold_building() || !ld_idle() || !obj_idle()) return 0;
    handed.lines = (uint16_t)postfx_vblank_lines();
    if ((int32_t)(last_flip_vbl + need - v) <= 0) {
        uint32_t vc = REG_VCOUNT;
        if (vc >= 160 && vc + handed.lines <= 227) return 0;    /* due, and this blank still has room: now */
    }
    handed.pal = postfx_hand_over(&handed.regs);
    handed.dispcnt = (uint16_t)(DCNT_MODE4 | DCNT_BG2 | DCNT_OBJ | DCNT_OBJ_1D | (page ? DCNT_PAGE : 0));
    handed.due = last_flip_vbl + need;
    if ((int32_t)(handed.due - v) <= 0) handed.due = v + 1;
    flip_raced = 0;
    flip_waits = 1;
    gba_vbl_hook = flip_irq;
    cv_shown_m4(page);
    pn_flipped(page);
    hold_flipped(page);
    stage_flipped(page);
    gba_back = page ? (uint16_t *)VRAM_PAGE0 : (uint16_t *)VRAM_PAGE1;
    obj_bb_buffer(NULL);
    return 1;
}
#endif

void gba_flip_settle(void)
{
#ifdef FLIP_BY_IRQ
    uint32_t c0;
    if (!flip_waits) return;
    c0 = gba_cycles();
    if (!flip_raced) gba_pslice_idle(handed.due, 0);     /* SP2: portrait slices in what is left of the wait */
    while (flip_waits) vblank_intr_wait();
    settle_cyc += gba_cycles() - c0;
#endif
}

int gba_flip_pending(void)
{
#ifdef FLIP_BY_IRQ
    return flip_waits;
#else
    return 0;
#endif
}

/* The caller is about to write rows [0, rows) of the page that is still on screen (r3d.iwram.c: rays that end above a
 * panel of the fight display). On the last refresh before its flip the beam does not come back to a row it has
 * passed: from scanline `rows` on they are free, up to 2.9 ms before the VBlank for 120 rows. Anything below them
 * needs gba_flip_settle() first. */
void gba_flip_race(int rows)
{
#ifdef FLIP_BY_IRQ
    uint32_t c0;
    if (!flip_waits) return;
    if (rows >= SCREEN_H) { gba_flip_settle(); return; }
    c0 = gba_cycles();
    if (!flip_raced) gba_pslice_idle(handed.due, SCREEN_H - rows);
    while (flip_waits) {
        uint32_t vc;
        if ((int32_t)(handed.due - gba_vblanks) > 1) { vblank_intr_wait(); continue; }
        vc = REG_VCOUNT;
        if (vc >= (uint32_t)rows && vc < 160) { flip_raced = 1; break; }
    }
    settle_cyc += gba_cycles() - c0;
#else
    (void)rows;
#endif
}

/* plat_ext.h: the core is about to draw. After a 3D view the next frame most likely starts with one: then the
 * first drawing call waits itself, and plat_view3d only once its set-up is done. */
void plat_draw_begin(void)
{
#ifdef FLIP_BY_IRQ
    if (gba_nodraw != 1 && !after_view) gba_flip_settle();
#endif
}

void video_flip(void)
{
    int waited = 0, tiles, page = -1;
    uint16_t bb_oam[OBJ_BB_ENT_N * 4] __attribute__((aligned(4)));  /* G6: obj.c */
    gba_flip_settle();                      /* (a tick that drew nothing) */
    obj_bb_buffer(bb_oam);
    cv_pre_flip();              /* G5: finish a tile frame (or convert it) */
    postfx_pre_flip();          /* S1: squash OBJ checks + OAM (postfx.h) */
    {
        /* Balanced and Smooth can present a frame every two vblanks
         * (~30 FPS) when it fits. Max keeps three vblanks at full detail.
         * Hold the slower cadence after a miss, up to the cap for this
         * detail tier. A smaller cap lets an already reduced view show
         * more ready frames while the governor tracks actual misses. */
        uint32_t need = (gba_view3d_frame == 1 &&
                         opt_get(OPT_3D_FAST) == OPT3D_MAX) ? 3u : 2u;
        if (gba_view3d_frame) {
            uint32_t base = need, pace = gba_view3d_pace & 7u, fit = gba_view3d_pace >> 3;
            uint32_t max_pace = r3d_presentation_cap(gba_view3d_frame);
            uint32_t took = gba_vblanks - last_flip_vbl + (REG_VCOUNT < 160 ? 1u : 0u);
            r3d_gov_flip(gba_view3d_frame, took, gba_work_last);
            if (pace > max_pace) { pace = max_pace; fit = 0; }
            if (pace < base) { pace = base; fit = 0; }
            if (took > pace) {
                pace = took > max_pace ? max_pace : took;
                fit = 0;
            } else if (pace > base && took < pace) {
                if (++fit >= 8u) { pace--; fit = 0; }
            } else {
                fit = 0;
            }
            gba_view3d_pace = (uint8_t)(pace | fit << 3);
            need = pace;
            skip_max = 2;
        } else {
            gba_view3d_pace = 0;
            skip_max = 1;
        }
#if defined(ENGINE_TEST)
        need = 2u;
#endif
#ifdef FLIP_BY_IRQ
        after_view = gba_view3d_frame != 0;
#endif
        gba_view3d_frame = 0;
#ifdef FLIP_BY_IRQ
        if (hand_over(need)) return;
#endif
#ifndef DOOMO_HOOF_SLICE
        gba_pslice_idle(last_flip_vbl + need, 0);  /* SP2: portrait slices in the wait (pslice.c) */
#else
        flip_target = last_flip_vbl + need;
        hoof_game_idle(lines_to_flip);          /* Hoof: a new landform's rows in the wait */
#endif
        while (gba_vblanks - last_flip_vbl < need) {
            vblank_intr_wait();
            waited = 1;
        }
    }
    if (!waited && REG_VCOUNT < 160) vblank_intr_wait();
    /* Visible tile and palette transfers must finish before scanout.
     * The VBlank IRQ's mixer can use much of the blank, so check the
     * actual scanline before publishing either display mode.
     * The music's timer IRQ (every 57 lines) waits from that check to the
     * last write: a tick between the two put the page change into scanline
     * 0 or 1, one refresh with the whole picture a pixel low. Less than 57
     * lines are left after the mixer, so no tick is lost. */
    {
        int need = cv_vblank_lines() + postfx_vblank_lines();
        for (REG_IME = 0;; REG_IME = 0) {
            uint32_t vc = REG_VCOUNT;
            if (vc >= 160 && vc + (uint32_t)need <= 227) break;
            REG_IME = 1;
            vblank_intr_wait();
        }
    }
    /* G5: a tile frame shows Mode 0 (maps + canvas copied in now); a Mode 4
     * frame shows the page it was drawn into */
    tiles = cv_vblank();
    if (!tiles && !hold_building()) {
        page = gba_back == (uint16_t *)VRAM_PAGE1;
        REG_BG2CNT = 0;
        REG_DISPCNT = (uint16_t)(DCNT_MODE4 | DCNT_BG2 | DCNT_OBJ | DCNT_OBJ_1D | (page ? DCNT_PAGE : 0));
    }
    postfx_vblank(tiles);       /* publish palette, affine, BLDY and OAM in this blank */
    gba_mailbox.drawn++;        /* (the harness reads the scanline here) */
    REG_IME = 1;

    if (!tiles && page < 0) {
        /* I10: a frame is being built in the hidden page over several ticks: the shown page is presented again
         * (its news strip moves), no flip; the pacing above kept this at 30 Hz */
        stage_flipped(-1);                      /* SP7: neither page holds a stage frame */
    } else if (!tiles) {
        /* S2-10: a busy card was painted on the page that was shown (loadfade.c): ld_flipped copies its rows back
         * from the page shown now, so a held frame holds in both pages again (U4: the hold stays, a full redraw
         * there was +58 ms after a load); kept panels and a stage frame are drawn again */
        int card = ld_flipped(page);
        int kept = card ? -1 : page;
        cv_shown_m4(page);
        pn_flipped(kept);                       /* G7: kept panels are in it */
        hold_flipped(card == 2 ? -1 : page);    /* U4 */
        stage_flipped(kept);                    /* SP7 */
        gba_back = page ? (uint16_t *)VRAM_PAGE0 : (uint16_t *)VRAM_PAGE1;
    } else {
        (void)ld_flipped(-1);                   /* S2-10 */
        pn_flipped(-1);
        hold_flipped(-1);
        stage_flipped(-1);
        gba_back = (uint16_t *)VRAM_PAGE1;      /* the next Mode 4 frame: page 1 */
    }
    obj_bb_buffer(NULL);
    last_flip_vbl = gba_vblanks;
}

/* ---------------------------------------------------------------------- */
static void timers_init(void)
{
    /* timers 2+3: free-running 32-bit cycle counter */
    REG_TM2CNT = 0; REG_TM3CNT = 0;
    REG_TM2D = 0;   REG_TM3D = 0;
    REG_TM3CNT = TM_ENABLE | TM_CASCADE;
    REG_TM2CNT = TM_ENABLE | TM_FREQ_1;
}

void plat_init_hw(void)
{
    gba_mailbox.test_flags = 0;             /* (CL4) a real cartridge: no test flags */
    gba_mailbox.magic = GBA_MAILBOX_MAGIC;
    gba_mailbox.ticks = 0;
    gba_mailbox.drawn = 0;
    gba_mailbox.hold_at = 0xFFFFFFFFu;      /* harness sync: no hold */
    gba_mailbox.draw_all = 0;
    timers_init();
    video_init();
    gba_irq_init();
    audio_hw_init();
    flash_init();
    r3d_init();
    ow_init();
#ifdef DOOMO_HOOF_SLICE
    gba_logf("HOOF GBA: boot ok, flash=%dKB (%s)", flash_detected(), flash_chip_name());
#else
    gba_logf("DOOMOGACHI GBA: boot ok, flash=%dKB (%s)", flash_detected(),
             flash_chip_name());
#endif
}

void gba_pacing_reset(void)
{
    logic_base_vbl = gba_vblanks - gba_frames * 2;
    last_flip_vbl = gba_vblanks;
    skipped_in_row = 0;
}

#ifdef ENGINE_TEST
void enginetest_main(void);
#endif

int main(void)
{
    plat_init_hw();
#ifdef ENGINE_TEST
    enginetest_main();
#elif defined(DOOMO_HOOF_SLICE)
    hoof_game_init();
    gba_pacing_reset();
    for (;;) {
        uint32_t b;
        /* Normal-input replay may stop the clock, but no first-game mailbox
         * command can open a scene or touch this cartridge's flash. */
        while (gba_mailbox.hold_at == gba_frames) { }
        b = read_pad();
        plat_begin_frame();
        hoof_game_frame(b);
        plat_end_frame();
    }
#else
    doomo_init();
    /* debug mode: hold SELECT while powering on -> cutscene viewer (cutview.c) */
    if (read_pad() & BTN_SELECT)
        cutview_enter();
    gba_pacing_reset();
    for (;;) {
        uint32_t b;
        gba_harness_hold();
        if (gba_mailbox.cmd) gba_harness_cmd();
        b = read_pad();
        plat_begin_frame();
        doomo_frame(b);
        plat_end_frame();
    }
#endif
    return 0;
}

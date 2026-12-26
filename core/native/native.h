/* native.h - internals of the headless native platform (owner:
 * foundation). See core/native/README.md. */
#ifndef DOOMO_NATIVE_H
#define DOOMO_NATIVE_H

#include "doomo/doomo.h"

/* (Saturn) a console build of these renderers may set a smaller maximum before including this file */
#ifndef NAT_MAX_W
#define NAT_MAX_W 640
#endif
#ifndef NAT_MAX_H
#define NAT_MAX_H 480
#endif

/* the 8bpp framebuffer (row-major, nat_w * nat_h) */
extern uint8_t nat_fb[NAT_MAX_W * NAT_MAX_H];
/* Pixels of an art image or texture before reading them. Identity here; a platform whose art pointers are virtual
 * (the Saturn: packed art decoded on demand, saturn/src/artcache.c) defines it before including the renderers. The
 * pointer it gives is read before the next NAT_PIX. */
#ifndef NAT_PIX
#define NAT_PIX(p) (p)
#endif
extern int nat_w, nat_h;
extern int nat_band_off;                /* SP5: plat_hold_band says "cannot" (tests: the full redraw) */
extern int nat_fast2d;                  /* S2-4d: plat_tile_rows / plat_hshapes draw (tests); 0: the core's rects */
extern uint32_t nat_band_saves, nat_band_restores;

typedef struct NatOptions {
    int w, h;
    const char *save_dir;     /* where slotN.sav files live          */
    uint32_t seed;            /* plat_entropy() value                */
    int quiet;                /* suppress plat_log echo              */
    int verbose;              /* also log audio calls                */
} NatOptions;

void nat_init(const NatOptions *o);
void nat_set_entropy(uint32_t v);      /* S2: the runner's `seed N` (SPEC C18) */
/* "STUB:" lines logged so far (unique names). */
int  nat_stub_count(void);
/* SP3: the rows the last plat_strip(PLAT_STRIP_SAVE) kept (the island hub's toast band at its lane); 0: none yet */
int  nat_strip_band(int *y, int *h);
/* SP3: lend the core a scene scratch (plat_ext.h plat_scene_scratch) or not; wipe = overwrite it and change its
 * generation, as a PS1 overlay load does (core/tests/test_island_replay.c) */
void nat_scene_scratch(int on, int wipe);
const char *nat_stub_name(int i);
/* > 0: plat_save_scratch() offers only a window of this many bytes (plus
 * the codec's DOOMO_SAVE_WORK_SIZE, save.h), so saves stream through
 * plat_save_stream_* / plat_save_read_at (the GBA's way); 0: the
 * whole-image path. Counters of streamed chunks (tests). */
extern int nat_save_stream;
extern uint32_t nat_stream_writes, nat_stream_reads;
extern int nat_stream_fail_at;          /* > 0: that stream write fails  */
extern int nat_save_read_failures;      /* tests: fail this many plat_save_read calls */
enum { NAT_ERASE_NORMAL, NAT_ERASE_FAIL, NAT_ERASE_FALSE_SUCCESS };
extern int nat_save_erase_mode;         /* tests: forced results leave the save in place */
/* audio call counters (tests) */
extern uint32_t nat_tone_calls, nat_sample_calls;
extern uint8_t nat_tone_vol[4];         /* the last tone volume per channel 0..3 */
extern uint8_t nat_tone_pan[4];         /* the last plat_tone_pan per channel 0..3 (0 left, 1 middle = the start, 2 right) */
extern uint8_t nat_tone_pan_calls;      /* how many plat_tone_pan calls so far (wraps) */
extern int nat_last_sample;

/* draw-call counters (runner "stats"): calls since start, per primitive */
enum { NC_RECT, NC_TEXT, NC_IMAGE, NC_CHECKER, NC_SHADE, NC_LINE, NC_CLEAR, NC_VIEW, NC_N };
extern uint32_t nat_calls[NC_N];

/* (G7) retained panels (panel.c): off by default, so every panel is
 * drawn on every frame; tests turn it on and compare. nat_panel_op() is
 * called by every 2D call of plat_native.c before it draws (NP_* kind,
 * the box it touches, exclusive); nat_panel_op_end() after it. */
enum { NP_RECT, NP_OTHER, NP_SHADE, NP_CLEAR, NP_SHAPE };
typedef struct NatPanelStats {
    uint32_t begins, kept, drawn;  /* plat_panel_begin calls, kept (returned 0), drawn */
    uint32_t spoiled;              /* drawn over later on their frame   */
    uint32_t empty;                /* captures that drew nothing inside: the core drew the panel before its begin
                                      (S3-3: a solid panel takes the rect as it is) */
    uint32_t rule;                 /* captures that broke a panel rule  */
    int      rule_panel;           /* the last one's id                 */
    const char *first_rule;        /* the first rule broken             */
} NatPanelStats;
extern int nat_panel_cache;
extern NatPanelStats nat_panel_stats;
void nat_panel_reset(void);
int  nat_panel_op(int kind, int x0, int y0, int x1, int y1);
void nat_panel_op_end(void);
void nat_panel_bad(const char *why);
/* a plat_image that is the bitmap of a cached UI shape (core/src/ui_raster.c):
 * its opaque pixels are panel body, as the shape's rects are on the GBA */
int  ur_shape_image(const DoomoImage *img);
void nat_panel_body_image(int x, int y, const DoomoImage *img, int scale, int flags);

/* (SP7) the kept backdrop, stage_native.c: off by default (plat_stage_begin says "cannot");
 * tests turn it on. nat_stage_buffers: 1 or 2 emulated frame buffers (2: the GBA's pages).
 * nat_stage_note: every 2D call's box (from nat_panel_op). The frame hooks run in
 * plat_begin_frame / plat_end_frame. nat_bake_backdrops writes every family's every key at
 * the current screen size (runner --bake-backdrops; the GBA build links the file into the ROM)
 * and returns the count (0 on failure). */
extern int nat_stage_on, nat_stage_buffers;
void nat_stage_note(int x0, int y0, int x1, int y1);
void nat_stage_frame_begin(void);
void nat_stage_frame_end(void);
void nat_stage_reset(void);
int  nat_stage_kept(void);          /* (S2-4) the last frame was drawn over a kept backdrop */
int  nat_stage_pics(uint32_t *out, int cap);   /* (S2-4b) the pictures asked for since nat_stage_reset: id << 24 | key */
int  nat_stage_stamps(void);        /* (S2-4b) stamps drawn since nat_stage_reset */
/* (G2-CO) plat_keep_rows as the GBA keeps rows in its OBJ VRAM: off by default (0: the call says "cannot");
 * tests turn it on. A DRAW sets the frame aside and lets the 2D calls land on the kept rows; END takes them
 * back (and counts in nat_keep_overflow any pixel drawn below them, which on the GBA would have hit other
 * memory); nat_keep_lose() forgets the rows, as another user of that memory would. */
extern int nat_keep_on, nat_keep_overflow;
void nat_keep_lose(void);
int  nat_bake_backdrops(const char *path);
int  nat_bake_poses(const char *path);    /* (S2-4c) Granny's poses, cookpose_native.c */
int  nat_bake_body_poses(const char *path); /* exact canonical chibis, compressed per pose */
int  nat_cook_pose_unlisted(int *asked);  /* (S2-4c, tests) poses drawn that the baker would not bake */
/* (G2-EX) plat_clip: the box in force, and the 2D calls made inside it that a platform's clip does not
 * honour (text, lines, checkers, clears, scaled or flipped images; tests check it stays 0) */
extern int nat_clip_on, nat_clipbox[4], nat_clip_viol;
int nat_in_clip(int x, int y);

/* PNG writer: 8bpp indexed image -> indexed PNG with the master palette,
 * optionally zoomed by an integer factor. Returns 1 on success. */
int nat_png_write(const char *path, const uint8_t *pix, int w, int h, int zoom);
/* Generic PNG encoder used by the above (stored deflate, no zlib). */
int nat_png_encode(const char *path, const uint8_t *pix, int w, int h,
                   const uint8_t *rgb_palette /* 768 bytes */);

/* framebuffer helpers shared by the renderers */
static inline void nat_px(int x, int y, uint8_t c)
{
    if ((unsigned)x < (unsigned)nat_w && (unsigned)y < (unsigned)nat_h)
        nat_fb[y * nat_w + x] = c;
}

/* 4x4 ordered dither threshold 0..15 */
static inline int nat_bayer(int x, int y)
{
    static const uint8_t b[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 },
                                     { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    return b[y & 3][x & 3];
}

#endif

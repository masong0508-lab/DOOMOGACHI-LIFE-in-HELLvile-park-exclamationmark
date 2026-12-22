/* ps1.h - internal interfaces of the PlayStation platform layer (owner: ps1).
 *
 * VRAM layout (1024 x 512 halfwords):
 *
 *   x 0..319    y   0..239  framebuffer 0
 *   x 0..319    y 240..479  framebuffer 1
 *   x 0..255    y 480       master CLUT (doomo_palette, STP set, 0 = clear)
 *   x 0..255    y 481..495  silhouette CLUT cache (15 slots, LRU)
 *   x 0..255    y 496..511  font CLUTs: 256 colours x 16 entries (4bpp)
 *   x 256..319  y 480..511  misc CLUTs (shadow blob, ...)
 *   x 320..959  y   0..255  world textures: 5 8bpp tpages x 16 slots of 64x64
 *   x 960..1023 y   0..191  sky: 256x96 8bpp split in two 128x96 halves
 *   x 960..991  y 192..255  font: 128 glyphs, 4bpp, 16x8 grid of 8x8 cells
 *   x 992..999  y 192..223  shadow blob (32x32 4bpp)
 *   x 1000..1015 y 192..207 font glyphs 128..143 (the Spanish letters,
 *                           0xA0..0xAF): 8x8 cells, 8 per row
 *   x 1000..1015 y 208..231 the same 16 glyphs dilated (8x12 cells, 8 per row)
 *   x 320..1023 y 256..511  image cache: 5 256x256 8bpp pages + one
 *                           128x256 strip, shelf packed, LRU per page
 */
#ifndef PS1_H
#define PS1_H

#include <stdint.h>
#include <stddef.h>
#include <psxgpu.h>
#include <psxgte.h>
#include "doomo/doomo.h"

#define SCR_W 320
#define SCR_H 240

/* ---- VRAM layout ---------------------------------------------------------- */
#define VR_CLUT_MASTER_X   0
#define VR_CLUT_MASTER_Y   480
#define VR_CLUT_SIL_Y      481
#define VR_CLUT_SIL_SLOTS  15
#define VR_CLUT_FONT_Y     496
#define VR_CLUT_MISC_X     256
#define VR_CLUT_MISC_Y     480
#define VR_WTEX_X          320
#define VR_WTEX_PAGES      5
#define VR_WTEX_SLOTS      (VR_WTEX_PAGES * 16)
#define VR_SKY_X           960
#define VR_SKY_Y           0
#define VR_FONT_X          960
#define VR_FONT_Y          192
/* the glyphs dilated for plat_text_outline (7x11 in 8x12 cells, 4bpp, 16
 * per row): the bottom 96 rows of the image cache's 128-wide strip */
#define VR_FONTD_X         960
#define VR_FONTD_Y         416
#define VR_FONTD_CELL_H    12
#define VR_BLOB_X          992
#define VR_BLOB_Y          192
/* glyphs 128.. of the font (FONT_FIRST + 128 = 0xA0: the Spanish letters) do
 * not fit the 16x8 grid above; they sit right of the shadow blob */
#define VR_FONTX_X         1000
#define VR_FONTX_Y         192
#define VR_FONTXD_Y        208                /* their dilated cells (8x12) */
#define VR_FONTX_U         ((VR_FONTX_X - VR_FONT_X) * 4)   /* = 160 */
#define FONT_GRID_GLYPHS   128
/* texture coordinates of font glyph g (g = char - FONT_FIRST) in the font tpage */
#define FONT_U(g) ((g) < FONT_GRID_GLYPHS ? ((g) & 15) * 8 : VR_FONTX_U + (((g) - FONT_GRID_GLYPHS) & 7) * 8)
#define FONT_V(g) ((g) < FONT_GRID_GLYPHS ? VR_FONT_Y + ((g) >> 4) * 8 : VR_FONTX_Y + (((g) - FONT_GRID_GLYPHS) >> 3) * 8)
/* the dilated cell of an extra glyph (also in the font tpage, not the fontd one) */
#define FONTD_X_U(g) (VR_FONTX_U + (((g) - FONT_GRID_GLYPHS) & 7) * 8)
#define FONTD_X_V(g) (VR_FONTXD_Y + (((g) - FONT_GRID_GLYPHS) >> 3) * VR_FONTD_CELL_H)
#define VR_IMG_Y           256

/* ---- frame / display list (gfx.c) ----------------------------------------- */
#define OT_LEN        1536   /* depth slots per 3D view                     */
#define OT_VIEWS      2      /* 3D views per frame (view3d / overworld)     */
/* Display-list bytes per frame. Both frames' lists together are the save
 * scratch (gfx.c plat_save_scratch): 2 x PRIM_BYTES must hold
 * DOOMO_SAVE_SCRATCH_MIN (save.h: a whole slot plus the codec's work area,
 * 102.25 KB) so saves never stream on the PS1. A frame has needed at most
 * ~36 KB; a packed sky's first upload needs 2 x 24 KB + 4 KB at the start
 * of a 3D view (vram.c). */
/* RAM pass: 56 -> 53 KB originally, with a further 256 B trimmed
 * per frame when the PS1 executable reached the stack safety floor.
 * Both halves still provide 108,032 B for the 104,704 B save scratch.
 * A 52 KB sky upload still fits (768 B spare; vram.c also has a fallback),
 * and the busiest measured concert list (48 KB) retains 4.75 KB.
 * Never reduce this without confirming the sky/scene display lists and
 * the scratch_fits compile-time check in gfx.c. */
#define PRIM_BYTES    (53 * 1024 - 256)

typedef struct GfxPerf {
    uint32_t cpu_us;              /* begin_frame .. end_frame (CPU)       */
    uint32_t sync_us;             /* waiting for the GPU (GPU-bound)       */
    uint32_t frame_vblanks;       /* vblanks between presented frames     */
    uint32_t fps_x10;             /* presented frames per second x10      */
    uint32_t prim_bytes, prims;   /* display list size of the last frame  */
    uint32_t prim_peak;           /* largest display list so far (bytes)  */
    uint32_t prim_drops;          /* gfx_alloc calls refused (full), total */
} GfxPerf;
extern GfxPerf g_perf;

extern int      g_cur;            /* buffer being built                  */
extern uint32_t g_frame;          /* frames presented                    */
extern volatile uint32_t g_loop_frames; /* game loop iterations (harness) */
void model_set_look(const DoomoLook *l); /* engine test showcase */
void hcmd_poll(void);                   /* harness mailbox, between frames */
void cutview_enter(void);               /* debug cutscene viewer (cutview.c) */
extern uint16_t g_last_draw_y;          /* VRAM y of the newest frame */
void gfx_busy_banner(const char *msg);  /* "Saving..." while the BIOS blocks */
void gfx_busy_end(void);                /* ... and remove it again */
void gfx_load_fade_begin(void);         /* SP5 G-LD: a scene group load starts (overlay.c) */
void gfx_load_fade(void);               /* ... and waits for the drive: darken the frame on screen when late */
/* full-screen "Saving... / Loading..." screen with a progress bar (done of
 * total steps); call again after every step, total 0 = empty bar; detail
 * NULL: no detail line and no memory card warning */
void gfx_loading_screen(const char *title, const char *detail, int done, int total);
extern uint32_t g_busy_v;               /* S2-10: VSync(-1) at its last picture (memcard.c paces its steps) */
extern uint32_t g_rgb[256];       /* palette -> 0x00BBGGRR for prims      */
extern uint16_t g_pal15[256];     /* palette -> VRAM 15-bit (STP set)     */

void  gfx_init(void);
void  gfx_begin(void);
void  ps1_pslice_frame_end(uint32_t cpu_us);   /* pslice.c (SP2) */
void  ps1_pslice_idle(uint32_t t_begin);
void  gfx_end(void);
void *gfx_alloc(size_t bytes);    /* prim memory in the current buffer, or NULL */
extern uint8_t *g_prim_ptr, *g_prim_end;
size_t gfx_free_bytes(void);
/* Display-list bytes that VRAM uploads leave for the frame's drawing: an upload (they share the
 * display list) is put off to a later frame rather than eat the room the rest of the frame's
 * primitives need. Without it a scene's first frame (sky, image cache and world textures all at
 * once) filled the list and dropped primitives (status/SPRITES.md, "Flicker and overflow guards"). */
#define GFX_DRAW_RESERVE (20 * 1024)
/* Append a primitive (tag word with len set) to the painter's chain. */
void  gfx_chain(void *prim);
/* Begin/finish a 3D view: returns a cleared OT (index 0 = nearest), links
 * it into the chain with the viewport clip applied, restores full clip. */
uint32_t *gfx_ot_begin(int vx, int vy, int vw, int vh);
void  gfx_ot_end(void);
/* --- H3: an E5 draw-offset word that follows the frame's (S1 post-FX
 * shake): set to the frame's current offset now, and patched with it by
 * gfx_post_offset later in the frame. One per frame (room.c, which draws
 * its static layer off screen and must come back to the shaken offset). */
void  gfx_ofs_follow(uint32_t *e5);
/* --- end H3 --- */
/* Queue a VRAM upload (executed in order at the start of this frame's list,
 * data copied into the prim buffer). w is in halfwords. Returns 0 if the
 * prim buffer is full (caller may retry next frame). */
int   gfx_upload(int x, int y, int w, int h, const uint16_t *data);
/* Synchronous upload (boot time / when no frame is in flight). */
int   gfx_upload_strided(int x, int y, int w, int h, const uint8_t *src, int stride);
/* an image-cache tile with its transparent border, straight into the upload packets (gfx.c) */
int   gfx_upload_tile(int x, int y, int sw, int th, const uint8_t *src, int stride, int tw, int step);
void  gfx_upload_now(int x, int y, int w, int h, const void *data);
/* Set the GPU texpage / semi-transparency mode for following 2D prims. */
void  gfx_tpage(uint16_t tpage);
extern uint16_t g_tpage_cur;      /* the one last set, 0xffff = unknown  */
void  gfx_fb_xy(int *x, int *y);  /* VRAM origin of the buffer being built */
uint32_t gfx_prims_used(void);

/* ---- texture cache (vram.c) ------------------------------------------------ */
typedef struct TexRef {
    uint16_t tpage;               /* 8bpp tpage, semi-trans mode 0       */
    uint16_t clut;
    uint8_t  u, v;                /* top-left texel                      */
    uint8_t  ok;
} TexRef;

void vram_init(void);
void vram_frame(void);
/* World texture (64x64) for the current frame, by texture id. */
const TexRef *vram_wtex(int tex_id, uint16_t time);
/* Image cache: tile (tx,ty) of an image, tiles are IMG_TILE texels. */
#define IMG_TILE 128
int  vram_image(const DoomoImage *img, int tx, int ty, TexRef *out);
uint16_t vram_sil_clut(uint8_t color);   /* all opaque pixels -> color */
uint16_t vram_font_clut(uint8_t color);
uint16_t vram_font_tpage(void);
uint16_t vram_fontd_tpage(void);         /* dilated glyphs (4bpp page)  */
/* Sky: uploads if the sky id / frame changed. Returns 0 if no sky. */
int  vram_sky(int sky_id, uint16_t time, TexRef *left, TexRef *right);
void vram_blob(TexRef *out);             /* soft round shadow (4bpp)   */
uint32_t vram_uploads(void);             /* bytes uploaded this frame  */
/* --- H3: the house lends the first `pages` world-texture pages (x 320..,
 * y 0..255) for its backdrop (room.c): what they held is forgotten, and
 * vram_wtex_lent_uploads() counts later uploads into them (the backdrop is
 * stale when it changed). */
void vram_wtex_lend(int pages);
uint32_t vram_wtex_lent_uploads(void);
/* --- end H3 --- */

/* ---- 2D layer (gfx2d.c) ---------------------------------------------------- */
void gfx2d_init(void);
/* plat_rect() batches runs of rects (merging adjacent spans, turning 50%
 * checker rows into one blended tile); anything else that appends to the
 * display list must flush the pending run first (gfx.c does). The check
 * is inline: every text sprite and image goes through gfx_chain(). */
enum { RUN_NONE, RUN_TILE, RUN_DOTS };
extern int g_run_kind;
void gfx2d_flush_run(void);
static inline void gfx2d_flush(void)
{
    if (g_run_kind != RUN_NONE) gfx2d_flush_run();
}
void gfx2d_reset(void);
extern uint32_t *g_chain_tail;
/* append prim p (len words after the tag) to the draw chain, no flush */
static inline void gfx_link_raw(uint32_t *p, uint32_t len)
{
    *g_chain_tail = (*g_chain_tail & 0xff000000u) | ((uint32_t)p & 0x00ffffffu);
    p[0] = len << 24;
    g_chain_tail = p;
}

/* ---- 3D (r3d.c, view3d.c, overworld.c, model.c) ---------------------------- */
typedef struct R3Stats {
    uint16_t cells, faces, polys, subdiv, clipped, sprites, culled, backing;
    uint32_t cpu_us, t_setup, t_vis, t_cells;
} R3Stats;
extern R3Stats g_r3stats;

/* ---- core access (coreref.c): optional core pieces during bring-up ---------- */
int  core_has_game(void);
void core_doomo_init(void);
void core_doomo_frame(uint32_t buttons);
void core_input_analog(int present, int lx, int ly, int rx, int ry, uint32_t mask);
void core_input_feel(int on);
const uint8_t *core_texture_pixels(int tex_id, uint16_t time);
const uint8_t *core_sky_pixels(int sky_id, uint16_t time);
const DoomoImage *core_sprite_image(int spr, int frame);
const uint8_t (*core_font(void))[5];
int  core_has_maps(void);
int  core_map_load(int map_id);          /* 1 if loaded into doomo_map */
DoomoMap *core_map(void);
const DoomoResident *core_premade(int id);    /* roster citizen or NULL */
const DoomoResident *core_resident(int id);
uint8_t core_look_paint(uint8_t paint, int shade);
uint8_t core_look_skin(const DoomoLook *l, int shade);
int  core_has_combat(void);
void core_combat_start(int map_id);
void core_combat_build_view(DoomoView3D *v);
DoomoPlayerState *core_player(void);
void core_palette_init(void);
const int8_t *core_sfx_pcm(int sfx, uint32_t *len, uint32_t *rate);
const uint16_t *core_palette(void);
int  core_opt(int opt, int def);                 /* opt_get() or default */
int  core_floor_z(const DoomoMap *m, int cx, int cy);   /* incl. door/lift anim */
int  core_ceil_z(const DoomoMap *m, int cx, int cy);

/* ---- packed art (packart.c, tools/packart.py) ------------------------------ */
/* The core's texture and sky frames are LZ-compressed in RAM; the pointers
 * texture_pixels() / sky_pixels() return are virtual and never read
 * directly. packart_resolve(p): readable pixels for p (a texture pointer
 * is decoded into a one-frame buffer, valid until the next call; any other
 * pointer is returned as is). packart_sky_decode(p, dst): a whole sky
 * frame into dst (SKY_W * SKY_H bytes), 0 if p is not a packed sky. */
int  packart_is_tex(const uint8_t *p);
int  packart_is_sky(const uint8_t *p);
const uint8_t *packart_resolve(const uint8_t *p);
int  packart_sky_decode(const uint8_t *p, uint8_t *dst);
int  packart_sky_edges(const uint8_t *p, uint8_t *top, uint8_t *bottom);

/* ---- scene overlays (overlay.c, tools/ovl_plan.py) --------------------------
 * The game disc reads scene code from OVL.BIN into one RAM slot when a
 * scene starts (core scene.h plat_scene_code). overlay_init(): CD init +
 * the OVL.BIN header (boot). The engine test links everything resident. */
void     overlay_init(void);
uint32_t overlay_loads(void);
/* H3: the house group is linked over world.c's and view3d.c's tables
 * (ovl_plan.py BORROW). They call this before touching them: it unloads
 * the house and returns 1 (and updates *seen) when it was loaded since
 * the caller last looked, i.e. the tables must be rebuilt. */
int      ovl_borrow_take(uint32_t *seen);
/* (HOUSE CHARACTERS FLAT) Platform code that lives in a scene group (ovl_plan.py
 * PLAT_GROUPS) is called from resident code only behind this guard: 1 = the
 * code is in RAM now (its group is in the slot; on the engine-test disc all
 * code is resident). The ids are the positions in ovl_plan.py GUARDED. */
enum { OVL_CODE_MODEL };          /* model.c: the third-person chibi (combat group) */
int      ovl_code_in(int code);

/* ---- engine test / fallback assets (etest*.c) ------------------------------- */
const uint8_t *etest_texture(int tex_id, uint16_t time);
const uint8_t *etest_sky(uint16_t time);
const DoomoImage *etest_sprite(int which, int frame);
void etest_build_map(DoomoMap *m);
void etest_run(void);                    /* never returns */
extern const uint8_t etest_font[FONT_LAST - FONT_FIRST + 1][5];
const uint16_t *etest_palette(void);

/* boot-up FMV (fmv.c, DOOMO_INTRO_FMV): plays INTRO.STR if the disc has it */
void     fmv_intro_play(void);

/* ---- pad / audio / memcard / timing ------------------------------------------ */
void     pad_init(void);
uint32_t pad_read(void);                 /* BTN_* bitmask */
int      pad_analog(int *lx, int *ly, int *rx, int *ry);
uint32_t pad_stick_mask(void);           /* BTN_ bits mirrored from the left stick */
/* (ST1) the harness's `stick` line writes here (run.py finds it in the map): on, lx, ly, rx, ry */
extern volatile int32_t g_pad_force[5];
void     audio_hw_init(void);
void     audio_hw_sfx_preload(void);   /* after overlay_init(): SFX.BIN -> SPU RAM */
/* CR10: PARTS.BIN (the part scripts) -> SPU RAM, right after the effects (partstore.c). The store lives from
 * SPU_PARTS_BASE up; the effects stop below it (spu.c SPU_SFX_END). */
#define SPU_PARTS_BASE 0x50000u
#define SPU_REVERB_BASE 0x7e000u
#ifdef DOOMO_SPRITES_SPU
/* The Talk disc keeps packed sprites below the part store. SFX remain
 * below the data area and the remaining space can cache Talk sectors. */
#define SPU_TALK_BASE 0x0c000u
#define SPU_SPRITES_BASE 0x34000u
void     talkdisc_prewarm(void);
void     packart_boot(void);
uint32_t partstore_spu_end(void);
#endif
void     partstore_boot(void);
uint32_t partstore_reads(void);
void     audio_hw_frame(void);
void     audio_hw_hush(int on);      /* silence the SPU while the BIOS blocks the loop */
int      audio_selftest(void);       /* SPU checks, PASS/FAIL on the TTY */
void     memcard_early(void);
void     memcard_init(void);
int      memcard_config_erase(void);  /* U1p self test: remove bu00:BASLUS-DOOMOC */
void     timer_init(void);
uint32_t timer_us(void);                 /* microseconds since boot (wraps) */

/* Debug output to the TTY (pcsx-redux -stdout), printf-like subset. */
void dbg(const char *fmt, ...);

/* the LZ codec of tools/packart.py (packart.c): n bytes out */
void ps1_unlz(const uint8_t *src, uint8_t *dst, uint32_t n);

#endif

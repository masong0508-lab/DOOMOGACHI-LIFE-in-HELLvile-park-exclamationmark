/* r3d_int.h - internals of the GBA height raycaster (owner: gba).
 *
 * Pipeline of plat_view3d() (see r3d.c for the overview):
 *   r3d.c        THUMB  camera setup, colormaps, texture cache, sprites
 *   r3d.iwram.c  ARM    column pass (DDA, step faces, walls, sky),
 *                       visplanes -> horizontal spans, sprite columns
 * r3d.iwram.c's code and r3d_loops.s are the IWRAM overlay's 3D group
 * (G4, iwram_ovl.h): callable only after plat_view3d()'s
 * iwram_ovl_use(OVL_3D), i.e. from inside plat_view3d(). Their .bss
 * (r3f, r3d_texc, ...) stays resident.
 */
#ifndef GBA_R3D_INT_H
#define GBA_R3D_INT_H

#include "gba_plat.h"
#include "doomo/map.h"
#include "doomo/platform.h"

#include "r3d_bounds.h"           /* clip layout and wall-bin bounds */

#define R3D_MAXROWS   160
#define R3D_KROWS     256          /* |row - horizon| range of rowK      */
#define R3D_FADE_N    128          /* fade buckets of 32 world units     */
#define R3D_MAXTEX    64
#define R3D_MAXDIST   40           /* max ray length in cells            */
#define R3D_MINDIST   8            /* shortest per-level view distance (LV4) */

typedef struct R3DFrame {
    /* camera (16.16 world units unless noted) */
    int32_t ex, ey, ez;
    int32_t ez4;                   /* eye z in 1/16 units                */
    int32_t fx, fy, rx, ry;        /* forward / right unit vectors       */
    int32_t rxpp, rypp;            /* rx/proj, ry/proj in 0.32           */
    int32_t hor;                   /* horizon row (viewport relative)    */
    int32_t hor12;                 /* hor << 12                          */
    int32_t proj;                  /* focal length in pixels             */
    uint32_t invproj;              /* 2^32 / proj                        */
    int32_t vw, vh, ncol;
    int32_t halfw;                 /* vw / 2                             */
    uint16_t *dst;                 /* viewport (0,0) in the back page    */
    /* map */
    const DoomoMap *map;
    const DoomoCell *cells;
    int32_t mw, mh;
    uint32_t maxd;                 /* max DDA distance (16.16 cells)     */
    int32_t maxtop4;               /* tallest floor/ceiling/top, 1/16 u. */
    /* textures resolved for this frame (lazily) */
    uint16_t time;
    uint8_t  indoors;             /* camera eye is inside a roofed Bone cell */
    uint8_t  pair_wall;            /* sample each half of a wide wall ray */
    const uint8_t *sky;            /* 256 x 96                           */
    int32_t skyang;
    uint32_t frame;
    /* stats */
    uint8_t interior_quality, quality_pad;
    uint16_t nspans;
    uint16_t cp_over, plane_over;
    uint32_t dbg_steps, dbg_facepx, dbg_skypx, dbg_flatpx;
    int32_t amb;                   /* light of cells whose light is 0     */
    int32_t sky_dv, sky_ya, sky_yb;  /* sky rows per screen row (16.16), rows */
} R3DFrame;

extern R3DFrame r3f;
/* The colormap's 16 light levels (rows of 256 bytes: texel -> colour),
 * copied into the two 2.5 KB VRAM gaps the mode 4 pages leave unused
 * (rows 0-9 at 0x06009600, rows 10-15 at 0x06013600): a CPU byte read
 * from VRAM costs what one from IWRAM does, and IWRAM keeps the 4 KB.
 * r3d_cmrow[level] is the row; a pointer to this table is what the
 * column / flat / face code calls "cm". */
#define R3D_CM_GAP_A  ((uint8_t *)0x06009600)
#define R3D_CM_GAP_B  ((uint8_t *)0x06013600)
typedef const uint8_t *const *R3DRows;
extern const uint8_t *r3d_cmrow[16];
/* proj / (m + 0.5), 16.16, with 4 guard entries on each side (the flat
 * loop may read a few rows past the end of a run) */
extern int32_t  r3d_rowk_buf[R3D_KROWS + 8];
#define r3d_rowk (r3d_rowk_buf + 4)
extern uint8_t  r3d_fade[R3D_FADE_N];
extern int32_t  r3d_colt[R3D_MAXCOLS];     /* camera-plane t per column, 16.16 */
extern int16_t  r3d_colang[R3D_MAXCOLS];   /* angle offset per column */
extern int16_t  r3d_ray_end[R3D_MAXCOLS];  /* final visited map cell per ray */
extern const uint8_t *r3d_texc[R3D_MAXTEX]; /* per-frame texture cache (IWRAM) */
extern uint16_t r3d_texpix[R3D_MAXTEX];      /* pixels drawn per texture this frame */
extern uint8_t r3d_avgc[R3D_MAXTEX];        /* texture average colours (IWRAM) */
extern uint8_t r3d_plane_ids[R3D_MAXTEX];   /* material IDs for floors and ceilings */

/* per-column clip checkpoints, in the raycaster's arena region (bigbuf.c) */
#define r3d_clips ((R3DClip (*)[R3D_MAXCP])(gba_r3d + GBA_BIG_CLIPS))
extern uint8_t  r3d_nclips[R3D_MAXCOLS];

static inline void r3d_clip_at(int c, uint32_t depth8, int *top, int *bot)
{
    r3d_clip_take(r3d_clips[c], &r3d_nclips[c], depth8, r3f.vh, top, bot);
}

extern const int32_t  gba_sin16[5120];
extern const uint32_t gba_recip8[32768];

/* Standard full-screen 3D tiers, with one preset per FOV. */
#define R3D_VIEWPORT_PRESET_N 6
typedef struct R3DViewportPreset {
    int32_t proj;
    uint32_t invproj;
    const int32_t *colt;
    const int16_t *colang;
    int32_t rowk[R3D_KROWS];
} R3DViewportPreset;
extern const uint8_t gba_viewport_widths[R3D_VIEWPORT_PRESET_N];
extern const R3DViewportPreset gba_viewport_presets[R3D_VIEWPORT_PRESET_N][3];

/* texture lookup with per-frame cache (r3d.c, THUMB). Never NULL. */
const uint8_t *r3d_texture(int id) ROM_CALL;
uint8_t r3d_texavg(int id) ROM_CALL;
/* door / lift aware heights for flagged cells, world units (r3d.c) */
int r3d_cell_floor(int cx, int cy, const DoomoCell *c) ROM_CALL;
int r3d_cell_ceil(int cx, int cy, const DoomoCell *c) ROM_CALL;

/* hand-written ARM pixel loops (r3d_loops.s, IWRAM; call from IWRAM only) */
void r3d_sky_loop(uint16_t *p, int n, const uint8_t *col, int32_t v16, int32_t dv16);
void r3d_fill_loop(uint16_t *p, int n, uint32_t c2, int stride_bytes);

/* floor / ceiling column cast (layout fixed by r3d_loops.s) */
typedef struct R3DFlat {
    uint16_t *p;
    int32_t  n;
    const int32_t *kp;             /* &r3d_rowk[m] of the first row       */
    int32_t  kdir;                 /* +4 floors, -4 ceilings              */
    uint32_t u0, v0;               /* eye x / y, 26 fractional bits       */
    int32_t  A, B;                 /* rdx * hd, rdy * hd, 10 frac bits    */
    const uint8_t *tex;
    R3DRows  cm;                   /* colormap rows (r3d_cmrow)           */
    int32_t  L, hd;                /* sector light, |eye - plane| units   */
    const uint8_t *fade;
    uint32_t far;                  /* distance for average colour, 24.8   */
    uint32_t avg;                  /* texture's average texel             */
} R3DFlat;
extern R3DFlat FL;
void r3d_flat_loop(R3DFlat *f);

/* DDA state of r3d_column_asm() (layout fixed by r3d_loops.s) */
typedef struct R3DWalk {
    uint32_t sdx, sdy, ddx, ddy;   /* 16.16 cells                         */
    int32_t  cx, cy;               /* steps left before leaving the map   */
    int32_t  idx, ix, iy;          /* cell numbers: current, x, y step    */
    const uint8_t *look;           /* r3d_look                            */
    uint32_t cls;                  /* the region's look number, 256 none  */
    const DoomoCell *cells;
    uint32_t maxd;
    uint32_t d, w0, w1;            /* out: boundary distance, next cell   */
    int32_t  side;                 /* out: 0 = x step, 1 = y step         */
} R3DWalk;

/* Everything a column needs between walker calls (r3d.iwram.c). Kept in
 * memory and handed around by pointer; the layout is shared with the
 * assembly fast path r3d_boundary_fast() (offsets checked in r3d.c). */
typedef struct ColState {
    R3DWalk wk;                     /*   0: first (R3DWalk layout)          */
    int32_t rdx, rdy, stx, sty;     /*  68: ray direction / step signs     */
    int32_t fz4, cz4;               /*  84: region floor / ceiling, 1/16 u */
    int32_t ftex, ctex, light, sky; /*  92                                 */
    int32_t ytop, ybot;             /* 108: open window                    */
    int32_t c, ncp;                 /* 116                                 */
    uint16_t *col;                  /* 124                                 */
    R3DRows cm;                     /* 128: colormap rows (r3d_cmrow)      */
    R3DClip *cps;                   /* 132                                 */
    /* frame constants for the assembly */
    int32_t ez4, hor12r;            /* 136: eye z, (hor << 12) + 0x800     */
    int32_t proj;                   /* 144                                 */
    int32_t early_top4;             /* 148: sky early-out height or MIN    */
    int32_t ex, ey;                 /* 152                                 */
    int32_t hor;                    /* 160                                 */
    uint32_t invproj;               /* 164                                 */
    int32_t ez;                     /* 168                                 */
    uint32_t d16, k8;               /* 172: scratch                        */
    int32_t amb;                    /* 180: light for cells with light 0   */
    uint32_t face_style;            /* 184: bit 0 split ray, bits 8.. key strength */
    const uint8_t *limit;           /* 188: r3d_look_limit                 */
} ColState;
/* one column boundary in ARM assembly (everything but door / lift cells
 * and roofed cells seen from under the sky, which boundary() in C does).
 * Returns 0 continue, 1 column done, 2 not handled. */
/* 1 = column done, 2 = max distance, 3 / 4 = run boundary() with res 0 / 1 */
int r3d_column_asm(ColState *s);
void r3d_boundary_face(int y0, int y1, int tex, int light, ColState *s);
/* sky background rows [y0, y1) of column c (r3d.iwram.c) */
#ifdef R3D_STRIP_SKY
/* Row 88 falls on the horizon. At height 80, 66 rows lie between the
 * clamped top and bottom bands. The ROM stores them in column order. */
#define R3D_SKY_ROWS 66
extern const uint16_t *r3d_projected_sky;
void r3d_copy_sky(uint16_t *dst, int rows, const uint16_t *src);
#endif
void r3d_draw_sky(uint16_t *p, int c, int y0, int y1);

/* Look numbers (r3d.c setup_looks), one byte a cell: two cells with the same number are the same to the column
 * pass (textures, heights, light, door / lift flags, and the roof below). Numbers rise with the height of what
 * the cell shows under the sky: r3d_look_limit[h] (h: -71..126, in height steps; [-72] is 0) is the first number
 * that is taller than h. Doors, lifts, roofed cells and blocks with no top of their own come last: never below a
 * limit. R3D_LOOK_NONE: no number (too many, or a cell that changed): always a boundary. */
#define R3D_LOOK_NONE 255
#define r3d_look (gba_r3d + GBA_BIG_LOOK)
#define r3d_look_limit (gba_r3d + GBA_BIG_LIMIT + 72)
/* roof height (x 8 units) of an open roofed cell of this look seen from the sky (max explicit top of its solid
 * neighbours), 127 = none */
#define r3d_look_roof ((int8_t *)(gba_r3d + GBA_BIG_ROOF))
int r3d_cell_roof(int idx) ROM_CALL;

/* ARM / IWRAM entry points (r3d.iwram.c) */
typedef struct RayStart {
    int32_t px, py, idx;
    uint32_t cls;
    int32_t floor, ceil, floor_tex, ceil_tex, light, sky;
} RayStart;

void r3d_columns(const RayStart *start) IWRAM_CALL;

typedef struct R3DSprite {
    const DoomoImage *img;
    int32_t  depth16;              /* view depth, 16.16                  */
    int32_t  x0_12;                /* screen x of the left edge, 20.12   */
    int32_t  ytop12;               /* screen y of the top edge, 20.12    */
    uint32_t step16;               /* texels per screen pixel, 16.16     */
    uint32_t u16_start;             /* tex u at first visible ray column  */
    int32_t  w12, h12;             /* screen size in pixels, 20.12       */
    uint8_t  level, flags, trans, pairs;
    int32_t  shadow_y12;           /* floor y under the feet (shadow)     */
    int32_t  shadow_hh;            /* shadow ellipse half height, pixels  */
} R3DSprite;

/* A clipped sprite can start with an offset on either side of its edge. */
static inline uint32_t r3d_sprite_u16(int32_t offset12, uint32_t step16)
{
    return (uint32_t)(((int64_t)offset12 * step16) >> 12);
}

void r3d_draw_sprite(const R3DSprite *s) ROM_CALL;
void r3d_render_sprite(const R3DSprite *s, int r0, int r1, int32_t vr0) IWRAM_CALL;
void r3d_sprite_loop(uint16_t *p, int n, const uint8_t *src, uint32_t v, uint32_t dv,
                     const uint8_t *cm, int stride, int iw) IWRAM_CALL;
void r3d_sprite_pair_loop(uint16_t *p, int n, const uint8_t *src, uint32_t v, uint32_t dv,
                          const uint8_t *cm, int iw, int du) IWRAM_CALL;

/* 32 x 32 -> 64-bit signed multiply: ARM smull in IWRAM (THUMB code
 * would call libgcc's generic __muldi3, ~10x slower) */
int64_t r3d_smull(int32_t a, int32_t b) IWRAM_CALL;
#define R3D_MULSHR(a, b, s) ((int32_t)(r3d_smull((int32_t)(a), (int32_t)(b)) >> (s)))

static inline int32_t r3d_k8(uint32_t d16)
{
    /* pixels per world unit at distance d16, 24.8 */
    uint32_t i = d16 >> 13;
    if (i > 32767) i = 32767;
    return (int32_t)(((uint32_t)r3f.proj * gba_recip8[i]) >> 15);
}

#endif

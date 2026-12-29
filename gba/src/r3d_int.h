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
    int32_t vw, vh, ncol;          /* pixels, rows, rays                 */
    int32_t halfw;                 /* vw / 2: also the halfword columns  */
    int32_t sharp;                 /* 1: a ray covers two halfword columns (four pixels), 0: one */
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
    uint32_t dbg_skypx;
    int32_t amb;                   /* light of cells whose light is 0     */
    const uint8_t (*cover)[2];     /* the view's, or NULL                */
    int32_t sky_dv, sky_ya, sky_yb;  /* sky rows per screen row (16.16), rows */
    int32_t holes;                 /* r3d_holes has some (r3d_hide_behind) */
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
/* (sixteen more rows below it, all level 1: light minus fade needs no test) */
extern const uint8_t *r3d_cmrow_buf[32];
#define r3d_cmrow (r3d_cmrow_buf + 16)
/* proj / (m + 0.5), 16.16, with 8 guard entries on each side (the flat
 * loops may read a few rows past the end of a run) */
extern int32_t  r3d_rowk_buf[R3D_KROWS + 16];
#define r3d_rowk (r3d_rowk_buf + 8)
extern uint8_t  r3d_fade[R3D_FADE_N];
extern int32_t  r3d_colt[R3D_MAXCOLS];     /* camera-plane t per column, 16.16 */
extern int16_t  r3d_colang[R3D_MAXCOLS];   /* angle offset per column */
/* per texture id (IWRAM; layout fixed by r3d_loops.s) */
typedef struct R3DTexTables {
    const uint8_t *pix[R3D_MAXTEX];   /* this frame's pixels, NULL: not looked up yet */
    uint16_t count[R3D_MAXTEX];       /* pixels drawn this frame                      */
    uint8_t  avg[R3D_MAXTEX];         /* average texel, 0: not worked out yet         */
    uint8_t  plane[R3D_MAXTEX];       /* the material floors and ceilings use for it  */
} R3DTexTables;
extern R3DTexTables r3d_tex;
#define r3d_texc r3d_tex.pix
#define r3d_texpix r3d_tex.count
#define r3d_avgc r3d_tex.avg
#define r3d_plane_ids r3d_tex.plane

/* per-column clip checkpoints, in the raycaster's arena region (bigbuf.c) */
#define r3d_clips ((R3DClip (*)[R3D_MAXCP])(gba_r3d + GBA_BIG_CLIPS))
extern uint8_t  r3d_nclips[R3D_MAXCOLS];

/* c: a halfword column of the page. Rows that the core paints over down to the last one are never open: a ray ends
 * above them (r3d_rays), and so does what stands before its first checkpoint. */
static inline void r3d_clip_at(int c, uint32_t depth8, int *top, int *bot)
{
    const int ray = c >> r3f.sharp;
    r3d_clip_take(r3d_clips[ray], &r3d_nclips[ray], depth8, r3f.vh, top, bot);
    if (r3d_nclips[ray] == 0 && r3f.cover) {
        const uint8_t *e = r3f.cover[c >> 1];
        if (e[1] >= r3f.vh && e[0] < *bot) *bot = e[0];
    }
}

extern const int32_t  gba_sin16[5120];
extern const uint32_t gba_recip8[32768];

/* The full-screen 3D view, with one preset per FOV. */
#define R3D_VIEWPORT_PRESET_N 1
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

/* the pixel kernel in r3d_px (r3d_px.s, IWRAM; call from IWRAM only) */
void r3d_sky_loop(uint16_t *p, int n, const uint8_t *col, int32_t v16, int32_t dv16);
void r3d_fill_loop(uint16_t *p, int n, uint32_t c4);

/* what the floors and ceilings of a frame share (layout fixed by r3d_px.s) */
typedef struct R3DFlat {
    R3DRows  cm;                   /* colormap rows (r3d_cmrow)           */
    int32_t  L, hd;                /* full kernel: light, |eye - plane|   */
    const uint8_t *fade;
    uint32_t far;                  /* distance for average colour, 24.8   */
    uint32_t avg;                  /* full kernel: average texel          */
    int32_t  latx, laty;           /* one pixel to the right at distance 1, 16.16 */
} R3DFlat;
extern R3DFlat FL;

/* The sharp kernel's plane records (r3d_px.s, .Ls_plane_new): what depends
 * only on a plane's height, for every eight rows. They last for a frame.
 * The first few are in VRAM, in what the colormap leaves of the gap after
 * page 1, the others and the table (one entry per height step, -128..159)
 * in the clip lists of the rays a sharp view does not cast. */
#define R3D_PLANE_BYTES  176
#define R3D_PLANE_ENTRY  172       /* at its end: where the table points to it */
#define R3D_PLANE_VRAM   (R3D_CM_GAP_B + 6 * 256)
#define R3D_PLANE_VRAM_N 5
#define R3D_PLANE_TABLE  (gba_r3d + GBA_BIG_CLIPS + R3D_MAXCOLS / 2 * R3D_MAXCP * 4)
#define R3D_PLANE_STEPS  288
#define R3D_PLANE_EWRAM  (R3D_PLANE_TABLE + R3D_PLANE_STEPS * 4)
#define R3D_PLANE_EWRAM_N 12
typedef struct R3DPlanes {
    uint8_t *next, *wrap, *wrap_to, *end;
    uint32_t *entry;               /* of the record handed out last       */
    uint32_t moving;               /* record of a plane between two steps */
    int32_t  vh, moving_z4;
} R3DPlanes;
extern R3DPlanes r3d_plane;

/* what a region has besides its floor height (1/16 u) */
typedef struct R3DSector { int32_t cz4, ftex, ctex, light; } R3DSector;

/* DDA state of r3d_column_asm() (layout fixed by r3d_loops.s) */
typedef struct R3DWalk {
    uint32_t sdx, sdy, ddx, ddy;   /* 16.16 cells                         */
    int32_t  cx, cy;               /* steps left before leaving the map   */
    int32_t  idx, ix, iy;          /* cell numbers: current, x, y step    */
    const uint8_t *look;           /* r3d_look                            */
    uint32_t cls;                  /* the region's look number, 256 none  */
    const DoomoCell *cells;
    uint32_t maxd;                 /* the walk stops to think: far, or the next hole */
    int32_t  sky;                  /* the region is under the sky         */
    uint32_t far;                  /* the view distance                   */
    const R3DClip *hole;           /* the ray's next one (r3d_hide_behind) */
    int32_t  side;                 /* out: 0 = x step, 1 = y step         */
} R3DWalk;

/* A ray's direction and the reciprocals of its two components. */
typedef struct RayDirection {
    uint32_t ddx, ddy;
    int32_t x, y;
} RayDirection;

/* What stepping along an axis starts with: cells left before the map ends, the step in cell numbers, its sign, and
 * how far into its cell the eye is (16.16). */
typedef struct R3DRayAxis {
    int32_t left, cell, sign;
    uint32_t frac;
} R3DRayAxis;

/* Everything a column needs (layout shared with r3d_loops.s, checked in r3d.c). */
typedef struct ColState {
    R3DWalk wk;                     /*   0: first (R3DWalk layout)          */
    uint32_t u0, v0;                /*  68: eye x / y, 26 fractional bits   */
    int32_t rdx, rdy;               /*  76: ray direction                   */
    R3DRows rows;                   /*  84: colormap rows (r3d_cmrow)       */
    int32_t stx, sty;               /*  88: step signs                      */
    int32_t fz4;                    /*  96: region floor, 1/16 u            */
    const uint32_t *recip;          /* 100: gba_recip8                      */
    int32_t proj;                   /* 104                                  */
    int32_t ytop, ybot;             /* 108: open window                     */
    int32_t ez4, hor12r;            /* 116: eye z, (hor << 12) + 0x800      */
    R3DSector sec;                  /* 124: the region's other properties   */
    R3DClip *cp, *cpend;            /* 140: next checkpoint, end of the list */
    uint32_t d16;                   /* 148: distance of the boundary        */
    uint32_t face_style;            /* 152: bit 0 split ray, bit 1 sharp, bits 8.. key strength */
    uint32_t invproj;               /* 156                                  */
    R3DRows cm;                     /* 160: colormap rows (r3d_cmrow)       */
    int32_t hor, ez;                /* 164                                  */
    uint16_t *col;                  /* 172                                  */
    int32_t ex, ey;                 /* 176                                  */
    int32_t early_top4;             /* 184: sky early-out height or MIN     */
    int32_t amb;                    /* 188: light for cells with light 0    */
    const uint8_t *limit;           /* 192: r3d_look_limit                  */
    int32_t c;                      /* 196                                  */
    uint32_t hide;                  /* 200: the smaller of cover0 and hole0 */
    uint32_t *planes;               /* 204: plane records, middle of the table */
    uint32_t cover0, cover1;        /* 208: rows the core paints over (DoomoView3D.cover) */
    uint32_t hole0, hole1;          /* 216: rows that near characters will cover */
    /* What r3d_rays starts every ray with. */
    const RayDirection *dir;        /* 224: the next ray's                  */
    int32_t n;                      /* 228: rays; 0: r3d_column_asm() casts one */
    uint32_t step;                  /* 232: from a ray's column to the next, bytes */
    const uint8_t (*covers)[2];     /* 236: DoomoView3D.cover or NULL       */
    int32_t cover_shift;            /* 240: a ray's column there is c >> this */
    int32_t holes;                  /* 244: r3d_holes has some              */
    R3DSector sec0;                 /* 248: the region of the eye           */
    R3DClip *cp0, *cpend0;          /* 264: the next ray's checkpoint list  */
    int32_t idx0, sky0, vh, fz0;    /* 272                                  */
    uint32_t cls0;                  /* 288                                  */
    R3DRayAxis x[2], y[2];          /* 292: a step up, a step down          */
    uint16_t *bins;                 /* 356: RayStart.bins                   */
} ColState;
/* 1 = column done, 2 = at the view distance */
int r3d_column_asm(ColState *s);
void r3d_rays(ColState *s);
/* for r3d_rays (r3d.iwram.c): what a ray left open; the holes of a ray */
void r3d_ray_end(ColState *s, int status);
void r3d_ray_holes(ColState *s);
void r3d_boundary_flat(int z4, int tex, int light, int y0, int y1, ColState *s);
/* Heights of the door or lift cell that the walk met last (idx -1: none yet), 1/16 u. Neighbour rays often cross the
 * same one. */
extern struct R3DMover { int32_t idx, floor4, ceil4; } r3d_mover;
void r3d_mover_look_up(const ColState *s, uint32_t w1) ROM_CALL;
/* sky background rows [y0, y1) of column c (r3d.iwram.c) */
#ifdef R3D_STRIP_SKY
/* Row 88 falls on the horizon. In a full-height view 131 rows lie between
 * the clamped top and bottom bands. The ROM stores them in column order. */
#define R3D_SKY_ROWS 132
extern const uint8_t *r3d_projected_sky;
void r3d_copy_sky(uint16_t *dst, int rows, const uint8_t *src);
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
    int32_t floor;
    R3DSector sec;
    int32_t sky;
    uint16_t *bins;        /* out: the farthest wall that closes each eight rays (r3d_bounds.h r3d_wall_bounds), from 0 */
    int race;              /* the page is still on screen: see r3d_columns */
} RayStart;

void r3d_columns(const RayStart *start) IWRAM_CALL;

typedef struct R3DSprite {
    const DoomoImage *img;
    int32_t  depth16;              /* view depth, 16.16                  */
    int32_t  x0_12;                /* screen x of the left edge, 20.12   */
    int32_t  ytop12;               /* screen y of the top edge, 20.12    */
    uint32_t step16;               /* texels per screen pixel, 16.16     */
    int32_t  rows12;               /* screen pixels per texel, 20.12     */
    uint32_t u16_start;             /* tex u at first visible ray column  */
    int32_t  w12, h12;             /* screen size in pixels, 20.12       */
    uint8_t  level, flags, trans, pairs;
    int32_t  shadow_y12;           /* floor y under the feet (shadow)     */
    int32_t  shadow_hh;            /* shadow ellipse half height, pixels  */
} R3DSprite;

/* The column edges of an image, one word a column: its first opaque row, the end of the last one, then the first
 * row and the end of its longest run without a hole (bytes, low to high; an empty column: 255, 0, 0, 0). NULL: an
 * image without a table (r3d.c). */
const uint32_t *r3d_spans(const DoomoImage *img) ROM_CALL;

/* A clipped sprite can start with an offset on either side of its edge. */
static inline uint32_t r3d_sprite_u16(int32_t offset12, uint32_t step16)
{
    return (uint32_t)(((int64_t)offset12 * step16) >> 12);
}

void r3d_draw_sprite(const R3DSprite *s) ROM_CALL;
void r3d_render_sprite(const R3DSprite *s, int r0, int r1, int32_t vr0) IWRAM_CALL;
void r3d_sprite_loop(uint16_t *p, int n, const uint8_t *src, uint32_t v, uint32_t dv,
                     const uint8_t *cm, int stride, int iw) IWRAM_CALL;
/* full kernel: both image columns of a ray at once, n > 0 rows: src and src + du, for the two pixels of the halfword
 * p. Texel 0 is transparent (the pixel kernel, r3d_px.s) */
void r3d_sprite_two(uint16_t *p, int n, const uint8_t *src, uint32_t v, uint32_t dv,
                    const uint8_t *cm, int iw, int du) IWRAM_CALL;
/* sharp kernel: the rays that a sprite covers from edge to edge (layout fixed by r3d_px.s) */
typedef struct SpriteRays {
    const uint8_t *pix;
    int32_t  iw;
    const uint32_t *spans;         /* r3d_spans, or NULL                  */
    int32_t  top12, rpt12;         /* texel row e starts at screen row (top12 + e * rpt12) >> 12, or one below */
    int32_t  r0, r1;               /* the image's rows on the screen      */
    uint32_t v0, dv;               /* v of row r0, 16.16                  */
    const uint8_t *cm;             /* colormap row                        */
    uint32_t depth;                /* depth8 << 16 | 0xFFFF               */
    int32_t  du;                   /* from one halfword column to the next, 16.16 */
    int32_t  left;                 /* rays to go; the rest moves with them */
    uint16_t *p;                   /* row 0. One byte further: see-through, a checkerboard of halfwords (lanes(), r3d.iwram.c),
                                    * for less than a texel a row */
    int32_t  u;                    /* of the left column                  */
    const R3DClip *clips;
    uint8_t  *counts;
    uint32_t cover;                /* r3f.cover less twice r3d_nclips (a ray's count leads to its rows), 0: none */
} SpriteRays;
void r3d_sprite_rays(SpriteRays *j) IWRAM_CALL;

/* Sharp views: a wall or a floor is not painted where a character stands before it. Up to R3D_HOLES near sprites,
 * nearest first, are placed before the column pass, and every ray that one covers from edge to edge gets a hole: the
 * rows of the sprite's longest run without a gap, with those of the holes before it, from the first distance behind
 * the sprite on (R3DClip, its d8 one more than the sprite's). An entry with d8 = 0xFFFF ends the list. r3d_nclips has
 * the count until the ray is cast. What is left out has the pixels of another picture until the sprite is painted, so
 * the same sprite must be drawn, opaque, at the same place. */
#define R3D_HOLES 3
extern R3DClip r3d_holes[R3D_MAXCOLS / 2][R3D_HOLES + 1];
void r3d_hide_behind(const R3DSprite *s) IWRAM_CALL;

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

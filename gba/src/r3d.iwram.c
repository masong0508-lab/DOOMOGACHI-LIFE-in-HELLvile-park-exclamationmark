/* r3d.iwram.c - the GBA height raycaster's hot code: ARM, in IWRAM
 * (owner: gba). See r3d.c for the overview; pixel loops are hand-written
 * in r3d_loops.s.
 *
 * Column pass (one ray per 2-pixel-wide column, front to back):
 *   The ray walks the cell grid (DDA). The column keeps an open window of
 *   rows [ytop, ybot) that are still unpainted - Doom's per-column clip.
 *   Cells identical to the region the ray is in cost a few cycles (raw
 *   8-byte compare). At every boundary where something changes it
 *     - closes the current floor / ceiling run (when height, texture or
 *       light change) by drawing its visible rows,
 *     - draws the step face between different floor heights (riser) and
 *       ceiling heights (upper face, lintels, doors),
 *     - draws solid walls; a solid cell whose ceil_h > floor_h is a block
 *       of that height (crates, pillars, hedges, low walls, buildings
 *       under the sky): its side is drawn, its top becomes the new floor
 *       and the ray CONTINUES over it,
 *     - records a clip checkpoint (distance, window) for sprites.
 *   Sky is the background: it fills whatever rows are still open when
 *   the ray ends, and the opening above a sky cell where a roofed cell
 *   starts (skylights, doorways: up to the roof of the doorway).
 * Floor and ceiling pixels are cast down each column. Four-row groups
 * interpolate texture coordinates. Distant rows use the average texel.
 * Sprites: drawn far to near, every column clipped by the checkpoint
 *   window at the sprite's depth, with transparency, dithered
 *   translucency, light and drop shadows.
 */
#include "r3d_int.h"
#include "doomo/surface_light.h"
#include "doomo/palette.h"

R3DFrame r3f;
const uint8_t *r3d_cmrow_buf[32];
int32_t  r3d_rowk_buf[R3D_KROWS + 16];
uint8_t  r3d_fade[R3D_FADE_N];
EWRAM_BSS int32_t r3d_colt[R3D_MAXCOLS];
EWRAM_BSS int16_t r3d_colang[R3D_MAXCOLS];
R3DTexTables r3d_tex;

int64_t r3d_smull(int32_t a, int32_t b)
{
    return (int64_t)a * b;
}

/* Combined signed projection. THUMB sprite setup otherwise crosses into
 * the ARM overlay four times per billboard for two paired 64-bit products.
 * One ARM call computes each dot using two SMULLs plus a carry-aware sum;
 * the single >>16 after the addition is deliberately retained so neither
 * negative rounding nor sprite depth/occlusion changes. */
int32_t r3d_dot16(int32_t ax, int32_t bx, int32_t ay, int32_t by)
{
    int64_t sum = (int64_t)ax * bx + (int64_t)ay * by;
    return (int32_t)(sum >> 16);
}

uint8_t  r3d_nclips[R3D_MAXCOLS];

#define LINE 120                         /* halfwords per screen row */

static inline const uint8_t *tex_get(int id)
{
    const uint8_t *t = r3d_texc[id & (R3D_MAXTEX - 1)];
    return t ? t : r3d_texture(id & (R3D_MAXTEX - 1));
}

/* row edge of height z4 (1/16 units) at scale k8: rows >= result are
 * below the edge. */
static inline int rowof(int32_t z4, int32_t k8)
{
    int32_t dz = r3f.ez4 - z4;
    if (dz > 32767) dz = 32767;
    if (dz < -32767) dz = -32767;
    return (r3f.hor12 + dz * k8 + 0x800) >> 12;
}

static void fill_col(uint16_t *p, int y0, int y1, uint32_t c)
{
    if (y1 <= y0) return;
    r3d_fill_loop(p + y0 * LINE, y1 - y0, c * 0x01010101u);
}

/* sky background: rows [y0, y1) of column c. As in the reference
 * renderer the sky's row 88 sits on the horizon and its top 3/4 of the
 * view height above it (row = 88 - (hor - y) * 88 / (vh * 3 / 4)),
 * clamped: higher rows repeat row 0, rows below the horizon row 95. The
 * sky is not colour-mapped (view tints are a pass of their own). */
void r3d_draw_sky(uint16_t *p, int c, int y0, int y1)
{
    const uint8_t *col;
    int r, ya, yb;
    int32_t dv = r3f.sky_dv, v;
    if (y1 <= y0) return;
    r3f.dbg_skypx += (uint32_t)(y1 - y0);
    col = r3f.sky + (((r3f.skyang + r3d_colang[c]) >> 4) & 255);
    p += y0 * LINE;
    r = y0;
    ya = r3f.sky_ya;            /* first row with row >= 0  */
    yb = r3f.sky_yb;            /* first row with row > 95  */
    if (r < ya) {
        int n = (ya < y1 ? ya : y1) - r;
        uint32_t c0 = col[0];
        r3d_fill_loop(p, n, c0 * 0x01010101u);
        p += n * LINE;
        r += n;
    }
    if (r < y1 && r < yb) {
        int n = (yb < y1 ? yb : y1) - r;
#ifdef R3D_STRIP_SKY
        if (r3d_projected_sky) {
            int x = (int)(col - r3f.sky);
            r3d_copy_sky(p, n, r3d_projected_sky + x * R3D_SKY_ROWS + (r - ya));
        } else
#endif
        {
            v = (88 << 16) - (r3f.hor - r) * dv;
            if (v < 0) v = 0;
            r3d_sky_loop(p, n, col, v, dv);
        }
        p += n * LINE;
        r += n;
    }
    if (r < y1) {
        uint32_t c0 = col[95 << 8];
        r3d_fill_loop(p, y1 - r, c0 * 0x01010101u);
    }
}

/* the end of a ray: sky under the open sky, the darkest stone indoors */
static void ray_end(uint16_t *p, int c, int y0, int y1, R3DRows cm, int sky)
{
    if (y1 <= y0) return;
    if (sky) r3d_draw_sky(p, c, y0, y1);
    else {
        uint32_t k = PAL_RAMP(RAMP_STONE, 0);
        k = cm[15][k];
        r3d_fill_loop(p + y0 * LINE, y1 - y0, k * 0x01010101u);
    }
}

/* ------------------------------------------------------------------------ */
/* floors and ceilings: cast down the column                                 */

R3DFlat FL;
R3DPlanes r3d_plane;

/* ------------------------------------------------------------------------ */
/* the column pass                                                           */

static inline uint32_t dir_recip(int32_t r)
{
    /* |1/r| in 16.16 cells per cell (r is 16.16), from the 1/x table:
     * gba_recip8[i] = 2^26 / i  ->  2^32 / r = recip8[r >> 2] << 4 */
    uint32_t a = (uint32_t)(r < 0 ? -r : r) >> 2;
    if (a < 64) return 0x40000000u;
    if (a > 32767) a = 32767;
    return gba_recip8[a] << 4;
}

/* Signed 16.16 multiply, with exactly the old ((int64_t)a*b)>>16
 * rounding and wraparound. ARM7TDMI executes SMULL natively; spelling
 * out the two result words avoids a possible THUMB/libgcc long-multiply
 * path in the per-ray and per-wall-face hot loops. No table, heap, RAM,
 * ray distance, texture coordinate or frame pixel changes. */
static inline int32_t mul16s(int32_t a, int32_t b)
{
    uint32_t lo, hi;
    __asm__ volatile ("smull %0, %1, %2, %3"
                      : "=&r"(lo), "=&r"(hi) : "r"(a), "r"(b));
    return (int32_t)((hi << 16) | (lo >> 16));
}

static inline uint32_t mul16u(uint32_t a, uint32_t b)
{
    uint32_t lo, hi;
    /* a is a cell fraction in [0, 1] and b is capped at 0x40000000. */
    __asm__ volatile ("umull %0, %1, %2, %3"
                      : "=&r"(lo), "=&r"(hi) : "r"(b), "r"(a));
    return (hi << 16) | (lo >> 16);
}

#define CW1_DYN  ((uint32_t)(CELL_DOOR | CELL_LIFT) << 16)

/* textured face of the boundary at d16: rows [y0, y1), light `lit` */
static void face(ColState *s, int y0, int y1, int tex, int lit, uint32_t d16)
{
    r3f.dbg_facepx += (uint32_t)(y1 - y0);
    s->d16 = d16;
    r3d_boundary_face(y0, y1, tex, lit + s->wk.side, s);
}

/* close the region's floor run at row edge yf */
static inline void close_floor(ColState *s, int yf)
{
    if (s->fz4 < r3f.ez4 && yf < s->ybot) {
        int tp = yf > s->ytop ? yf : s->ytop;
        r3d_boundary_flat(s->fz4, s->sec.ftex, s->sec.light, tp, s->ybot, s);
        s->ybot = tp;
    }
}

static inline void close_ceil(ColState *s, int yc)
{
    if (s->sec.cz4 > r3f.ez4 && yc > s->ytop) {
        int bt = yc < s->ybot ? yc : s->ybot;
        r3d_boundary_flat(s->sec.cz4, s->sec.ctex, s->sec.light, s->ytop, bt, s);
        s->ytop = bt;
    }
}

static inline void sky_to(ColState *s, int y)
{
    if (y > s->ytop) {
        int bt = y < s->ybot ? y : s->ybot;
        r3d_draw_sky(s->col, s->c, s->ytop, bt);
        s->ytop = bt;
    }
}

/* The assembly handles ordinary solid cells and map edges. A solid
 * cell with mover flags can still reach the fallback. Keep its full
 * roof, wall and checkpoint semantics without using the overlay. */
static ROM_COLD int solid_boundary(ColState *s, int res, uint32_t w0, uint32_t w1,
                                   uint32_t d16, int32_t k8, int lit)
{
    int done = 0;
    int wtex = w0 & 0xFF;
    int fh = (int8_t)(w0 >> 24), ch = (int8_t)(w1 & 0xFF);
    int32_t top4;
    close_floor(s, rowof(s->fz4, k8));
    if (s->wk.sky) {
        /* under the sky: as tall as its ceil_h, else 256 units */
        top4 = (res == 0 && ch > fh) ? (int32_t)ch << 7 : s->fz4 + (256 << 4);
        if (top4 > s->fz4) {
            int yt = rowof(top4, k8), yf = rowof(s->fz4, k8);
            int y0 = yt > s->ytop ? yt : s->ytop;
            int y1 = yf < s->ybot ? yf : s->ybot;
            if (y0 < y1) face(s, y0, y1, wtex, lit, d16);
            if (y0 < s->ybot) s->ybot = y0;
        }
        if (res) {
            /* the map's edge: the sky above, column done */
            sky_to(s, s->ybot);
            done = 1;
        } else {
            /* walk across its roof */
            int nl = (w1 >> 8) & 0xFF;
            s->fz4 = top4;
            s->sec.ftex = ((w0 >> 8) & 0xFF) ? (int)((w0 >> 8) & 0xFF) : wtex;
            s->sec.light = nl ? nl : s->amb;
            if (w1 & CW1_DYN) s->wk.cls = 256;      /* identical blocks walk fast */
        }
    } else {
        /* under a roof: a wall up to the ceiling closes the column */
        close_ceil(s, rowof(s->sec.cz4, k8));
        if (s->ytop < s->ybot) face(s, s->ytop, s->ybot, wtex, lit, d16);
        s->ytop = s->ybot;
        done = 1;
    }
    return done;
}

/* Adjacent rays often cross the same door. Heights can change between
 * frames, but all columns of this pass see the same map state. */
static struct {
    int idx, floor4, ceil4;
} mover_height;

static ROM_COLD void mover_look_up(const ColState *s, uint32_t w1)
{
    int mx = s->stx > 0 ? r3f.mw - 1 - s->wk.cx : s->wk.cx;
    int my = s->sty > 0 ? r3f.mh - 1 - s->wk.cy : s->wk.cy;
    const DoomoCell *cl = &s->wk.cells[s->wk.idx];
    mover_height.floor4 = (w1 & (CELL_LIFT << 16)) ? r3d_cell_floor(mx, my, cl) * 16 : (int32_t)cl->floor_h * 128;
    mover_height.ceil4 = (w1 & (CELL_DOOR << 16)) ? r3d_cell_ceil(mx, my, cl) * 16 : (int32_t)cl->ceil_h * 128;
    mover_height.idx = s->wk.idx;
}

/* One boundary where the next cell differs from the region (res 0) or
 * the map ends (res 1). Returns 1 when the column is finished. This is
 * the reference for r3d_column_asm() and also handles what the
 * assembly leaves out (door / lift cells, roofed cells seen from under
 * the sky). Semantics: core/native/README.md (plat_view3d). */
static int __attribute__((noinline, optimize("Os"))) boundary(ColState *s, int res)
{
    const uint32_t d16 = s->d << 6;
    const int32_t k8 = r3d_k8(d16);
    const int otop = s->ytop, obot = s->ybot;
    const int lit = s->sec.light - s->wk.side;      /* walls: y-sides darker */
    uint32_t w0, w1;
    int done = 0;
    if (res == 0) { w0 = s->wk.w0; w1 = s->wk.w1; }
    else { w0 = 1; w1 = 0; }                          /* outside: solid */
    if (!(w0 & 0xFF)) {
        /* ---- open cell ---- */
        int32_t nfz4, ncz4;
        int nftex = (w0 >> 8) & 0xFF, nctex = (w0 >> 16) & 0xFF;
        int nl = (w1 >> 8) & 0xFF, nsky = nctex == DOOMO_TEX_SKY;
        if (!nl) nl = s->amb;
        if (w1 & CW1_DYN) {
            if (mover_height.idx != s->wk.idx) mover_look_up(s, w1);
            nfz4 = mover_height.floor4;
            ncz4 = mover_height.ceil4;
            s->wk.cls = 256;
        } else {
            nfz4 = ((int32_t)w0 >> 24) << 7;
            ncz4 = (int32_t)(int8_t)(w1 & 0xFF) << 7;
        }
        if (nfz4 != s->fz4 || nftex != s->sec.ftex || nl != s->sec.light)
            close_floor(s, rowof(s->fz4, k8));
        if (!s->wk.sky && (nsky || ncz4 != s->sec.cz4 || nctex != s->sec.ctex || nl != s->sec.light))
            close_ceil(s, rowof(s->sec.cz4, k8));
        /* lower step face: the next floor is higher (one level darker) */
        if (nfz4 > s->fz4 && s->ytop < s->ybot) {
            int yr = rowof(nfz4, k8), yf = rowof(s->fz4, k8);
            int y0 = yr > s->ytop ? yr : s->ytop;
            int y1 = yf < s->ybot ? yf : s->ybot;
            if (y0 < y1) face(s, y0, y1, nftex, lit - 1, d16);
            if (y0 < s->ybot) s->ybot = y0;
        }
        if (s->ytop < s->ybot) {
            if (s->wk.sky && !nsky) {
                /* a roofed cell seen from under the sky: sky above its
                 * roof, the lintel (or door) below. The roof is the
                 * tallest explicit top of its solid neighbours, else as
                 * tall as a default wall under the sky (floor + 256). */
                int look = s->wk.look[s->wk.idx];
                int roof = look != R3D_LOOK_NONE ? r3d_look_roof[look] : r3d_cell_roof(s->wk.idx);
                int32_t top4 = roof != 127 ? (int32_t)roof << 7 : s->fz4 + (256 << 4);
                if (top4 < ncz4) top4 = ncz4;
                sky_to(s, rowof(top4, k8));
                if (ncz4 < top4 && s->ytop < s->ybot) {
                    int yu = rowof(ncz4, k8);
                    int y1 = yu < s->ybot ? yu : s->ybot;
                    if (s->ytop < y1) { face(s, s->ytop, y1, nctex, lit - 1, d16); s->ytop = y1; }
                }
            } else if (ncz4 < s->sec.cz4 && !s->wk.sky && !nsky) {
                /* upper step face: the next ceiling is lower */
                int yu = rowof(ncz4, k8);
                int y1 = yu < s->ybot ? yu : s->ybot;
                if (s->ytop < y1) {
                    face(s, s->ytop, y1, nctex, lit - 1, d16);
                    s->ytop = y1;
                }
            }
        }
        s->fz4 = nfz4; s->sec.cz4 = ncz4;
        s->sec.ftex = nftex; s->sec.ctex = nctex; s->sec.light = nl;
        /* a roofed region stays roofed until a sky cell is entered */
        s->wk.sky = nsky;
    } else {
        done = solid_boundary(s, res, w0, w1, d16, k8, lit);
    }
    if (s->ytop != otop || s->ybot != obot) {
        uint32_t d8 = d16 >> 13;
        R3DClip *k;
        if (s->cp < s->cpend) k = s->cp++;
        else { k = s->cpend - 1; r3f.cp_over++; }
        k->d8 = (uint16_t)(d8 > 65535 ? 65535 : d8);
        k->top = (uint8_t)(s->ytop > 255 ? 255 : (s->ytop < 0 ? 0 : s->ytop));
        k->bot = (uint8_t)(s->ybot > 255 ? 255 : (s->ybot < 0 ? 0 : s->ybot));
    }
    if (done || s->ytop >= s->ybot) return 1;
    /* early out under the sky: the open rows are all above anything
     * that can still come (the map's tallest top) */
    if (s->wk.sky && s->early_top4 != (int32_t)0x80000000 && s->ybot <= rowof(s->early_top4, k8))
        return 1;
    return 0;
}

/* Translation and head bob change the ray origin. The directions and
 * their reciprocals depend only on the camera basis and projection.
 * Store the four words per ray in EWRAM so the overlay can use them
 * while the player walks. Rebuild them on turns and FOV/tier changes. */
typedef struct RayDirection {
    int32_t x, y;
    uint32_t ddx, ddy;
} RayDirection;

static EWRAM_BSS RayDirection directions[R3D_MAXCOLS];
static EWRAM_BSS struct {
    int32_t fx, fy, proj, ncol;
} direction_key;

static void update_directions(void)
{
    int c;
    for (c = 0; c < r3f.ncol; ++c) {
        int32_t t = r3d_colt[c];
        int32_t x = r3f.fx + mul16s(r3f.rx, t);
        int32_t y = r3f.fy + mul16s(r3f.ry, t);
        directions[c] = (RayDirection){ x, y, dir_recip(x), dir_recip(y) };
    }
    direction_key.fx = r3f.fx;
    direction_key.fy = r3f.fy;
    direction_key.proj = r3f.proj;
    direction_key.ncol = r3f.ncol;
}

static inline void column(int c, const RayStart *start, const RayDirection *dir, ColState *s)
{
    R3DFrame *const f = &r3f;
    const RayDirection d = *dir;
    const uint32_t fx = (uint32_t)start->px & 0xFFFF, fy = (uint32_t)start->py & 0xFFFF;
    const int w = f->mw;
    R3DClip *cps = r3d_clips[c];

    s->c = c;
    s->ytop = 0;
    s->ybot = f->vh;
    if (f->cover) {
        const uint8_t *k = f->cover[c >> (1 - f->sharp)];
        s->cover0 = k[0];
        s->cover1 = k[1];
    }
    s->cp = cps;
    s->cpend = cps + R3D_MAXCP;
    s->rdx = d.x;
    s->rdy = d.y;
    s->wk.ddx = d.ddx;
    s->wk.ddy = d.ddy;
    if (d.x < 0) { s->stx = s->wk.ix = -1; s->wk.sdx = mul16u(fx, d.ddx); s->wk.cx = start->px >> 16; }
    else { s->stx = s->wk.ix = 1; s->wk.sdx = mul16u(0x10000u - fx, d.ddx); s->wk.cx = w - 1 - (start->px >> 16); }
    if (d.y < 0) { s->sty = -1; s->wk.iy = -w; s->wk.sdy = mul16u(fy, d.ddy); s->wk.cy = start->py >> 16; }
    else { s->sty = 1; s->wk.iy = w; s->wk.sdy = mul16u(0x10000u - fy, d.ddy); s->wk.cy = f->mh - 1 - (start->py >> 16); }
    s->wk.idx = start->idx;
    s->wk.cls = start->cls;
    s->fz4 = start->floor;
    s->sec = start->sec;
    s->wk.sky = start->sky;

    for (;;) {
        int r = r3d_column_asm(s);
        if (r == 1) break;
        if (r == 2) {
            /* far end: floor and ceiling run to the horizon */
            close_floor(s, f->hor);
            if (!s->wk.sky) close_ceil(s, f->hor);
            break;
        }
        f->dbg_steps++;
        if (boundary(s, r - 3)) break;
    }
    /* whatever is still open shows the sky, or dark fog indoors */
    if (s->ytop < s->ybot) ray_end(s->col, c, s->ytop, s->ybot, s->cm, s->wk.sky);
    r3d_nclips[c] = (uint8_t)(s->cp - cps);
}

/* the eye is off the map: fog */
static ROM_COLD void outside(void)
{
    int c;
    for (c = 0; c < r3f.ncol; c++) {
        fill_col(r3f.dst + (c << r3f.sharp), 0, r3f.vh, r3d_cmrow[15][1]);
        r3d_nclips[c] = 0;
    }
}

/* What every ray of the frame shares: once a frame, so it can run from ROM. */
static ROM_COLD void frame_constants(ColState *s)
{
    R3DFrame *const f = &r3f;
    /* per-frame constants of the column state (read-only in the pass) */
    s->ez4 = f->ez4;
    s->hor12r = f->hor12 + 0x800;
    s->proj = f->proj;
    s->early_top4 = f->maxtop4 > f->ez4 ? f->maxtop4 : (int32_t)0x80000000;
    s->ex = f->ex;
    s->ey = f->ey;
    s->hor = f->hor;
    s->invproj = f->invproj;
    s->ez = f->ez;
    s->amb = f->amb;
    s->face_style = (unsigned)(world_key_strength(f->amb) << 8) | f->pair_wall | (unsigned)f->sharp << 1;
    s->wk.cells = f->cells;
    s->wk.look = r3d_look;
    s->limit = r3d_look_limit;
    s->wk.maxd = f->maxd;
    s->u0 = (uint32_t)f->ex << 10;
    s->v0 = (uint32_t)f->ey << 10;
    s->rows = r3d_cmrow;
    s->recip = gba_recip8;
    s->cover0 = s->cover1 = 255;
    s->planes = (uint32_t *)R3D_PLANE_TABLE + 128;
    FL.fade = r3d_fade;
    FL.latx = f->rxpp >> 16;
    FL.laty = f->rypp >> 16;
    s->cm = FL.cm = r3d_cmrow;
}

void r3d_columns(const RayStart *start)
{
    R3DFrame *const f = &r3f;
    /* Keep the walker in fast stack RAM for the entire column pass.
     * One record serves all rays, including the C door and lift paths.
     * Only the clip, count and endpoint arrays outlive this call. */
    ColState state;
    ColState *const s = &state;
    int c, n = f->ncol;
    mover_height.idx = -1;
    f->dbg_steps = f->dbg_facepx = f->dbg_skypx = f->dbg_flatpx = 0;
    if (start->idx < 0) {
        outside();
        return;
    }
    /* rx/ry are the perpendicular of fx/fy. Both viewport code paths
     * construct colt[c] from the integer projection and column count. */
    if (direction_key.fx != f->fx || direction_key.fy != f->fy ||
        direction_key.proj != f->proj || direction_key.ncol != n)
        update_directions();
    frame_constants(s);
    s->col = f->dst;
    for (c = 0; c < n; c++) {
        column(c, start, &directions[c], s);
        s->col += 1 << f->sharp;
    }
}

/* ------------------------------------------------------------------------ */
/* sprites                                                                    */

/* Resolve two sprite samples per geometry ray. They share the wall
 * checkpoint, but each lane has its own silhouette and transparency.
 * Full views only, so the set-up stays in ROM. */
static ROM_COLD void draw_sprite_pairs(const R3DSprite *s, int r0, int r1, int32_t vr0)
{
    const DoomoImage *img = s->img;
    const int iw = img->w;
    const uint8_t *cm = r3d_cmrow[s->level];
    const uint32_t depth8 = (uint32_t)s->depth16 >> 13;
    const int32_t x0 = s->x0_12, x1 = x0 + s->w12;
    int c = DOOMO_MAX(0, (x0 + 0x7FF) >> 13);
    int end = DOOMO_MIN(r3f.halfw, (x1 + 0x17FF) >> 13);
    int32_t left = (c << 13) + 0x800;
    uint32_t step = s->step16;
    uint32_t u = r3d_sprite_u16(left - x0, step);
    for (; c < end; c++, left += 0x2000, u += step << 1) {
        int top, bot, from, to, u0, u1;
        uint32_t v;
        volatile uint16_t *dst;
        r3d_clip_at(c, depth8, &top, &bot);
        from = DOOMO_MAX(r0, top);
        to = DOOMO_MIN(r1, bot);
        if (from >= to) continue;
        u0 = left >= x0 && left < x1 ? DOOMO_CLAMP((int32_t)u >> 16, 0, iw - 1) : -1;
        u1 = left + 0x1000 >= x0 && left + 0x1000 < x1 ?
             DOOMO_CLAMP((int32_t)(u + step) >> 16, 0, iw - 1) : -1;
        if (s->flags & BB_FLIPX) {
            if (u0 >= 0) u0 = iw - 1 - u0;
            if (u1 >= 0) u1 = iw - 1 - u1;
        }
        v = (uint32_t)vr0 + (uint32_t)(from - r0) * step;
        dst = r3f.dst + from * (SCREEN_W / 2) + c;
        if (u0 == u1) {
            if (u0 >= 0)
                r3d_sprite_loop((uint16_t *)dst, to - from, img->pix + u0, v, step, cm, SCREEN_W, iw);
        } else if (u0 >= 0 && u1 >= 0) {
            r3d_sprite_two((uint16_t *)dst, to - from, img->pix + u0, v, step, cm, iw, u1 - u0);
        } else {
            for (; from < to; from++, dst += SCREEN_W / 2, v += step) {
                const uint8_t *row = img->pix + (v >> 16) * iw;
                unsigned lo = u0 < 0 ? 0 : row[u0], hi = u1 < 0 ? 0 : row[u1];
                if (lo) *dst = (uint16_t)((*dst & 0xFF00u) | cm[lo]);
                else if (hi) *dst = (uint16_t)((*dst & 0xFFu) | (cm[hi] << 8));
            }
        }
    }
}


/* A drop shadow: an ellipse on the floor under the feet, darkened row by row. It has four half heights, each for
 * the columns within 1, 231/256, 3/4 and 1/2 of its half width. */
static __attribute__((noinline, optimize("Os"))) void shadow(const R3DSprite *s, uint32_t d8)
{
    R3DFrame *const f = &r3f;
    const uint8_t *dk = r3d_cmrow[8];
    const int32_t hw12 = (s->w12 * 3) >> 3, cx12 = s->x0_12 + (s->w12 >> 1) - 0x1000;
    const int sy = (s->shadow_y12 + 0x800) >> 12, hh = s->shadow_hh;
    int lo[4], hi[4], tall[4], k, c;
    if (hw12 <= 0 || r3d_shadow_offscreen(sy, hh, f->vh)) return;
    for (k = 0; k < 4; k++) {
        /* columns whose centre is less than `edge` from the middle */
        int32_t edge = k == 0 ? hw12 : k == 1 ? (hw12 >> 8) * 231 + (((hw12 & 255) * 231 + 255) >> 8) :
                       k == 2 ? hw12 - (hw12 >> 2) : (hw12 >> 1) + (hw12 & 1);
        lo[k] = ((cx12 - edge) >> 13) + 1;
        hi[k] = (cx12 + edge + 0x1FFF) >> 13;
        if (lo[k] < 0) lo[k] = 0;
        if (hi[k] > f->halfw) hi[k] = f->halfw;
        tall[k] = (hh * (k + 1) + 2) >> 2;
        if (tall[k] < 1) tall[k] = 1;
    }
    for (c = lo[0]; c < hi[0]; ) {
        int top, bot, y, end = c;
        const int first = c;
        /* neighbours with the same open rows go together */
        r3d_clip_at(c, d8, &top, &bot);
        for (;;) {
            int t, b;
            end = (end | f->sharp) + 1;
            if (end >= hi[0]) { end = hi[0]; break; }
            r3d_clip_at(end, d8, &t, &b);
            if (t != top || b != bot) break;
        }
        c = end;
        y = sy - tall[3];
        if (y < top) y = top;
        if (bot > sy + tall[3]) bot = sy + tall[3];
        for (; y < bot; y++) {
            const int away = y < sy ? sy - y : y - sy + 1;
            uint16_t *p;
            int n;
            for (k = 0; tall[k] < away; k++) ;
            n = hi[k] < end ? hi[k] : end;
            k = lo[k] > first ? lo[k] : first;
            p = f->dst + y * LINE + k;
            for (n -= k; n > 0; n--, p++) {
                uint32_t w = *p;
                *p = (uint16_t)(dk[w & 0xFF] | dk[w >> 8] << 8);
            }
        }
    }
}

/* One image column to a halfword column [c, end): full views, and in sharp ones the columns of a sprite's sides
 * that are half a ray, and translucent sprites. */
static __attribute__((noinline, optimize("Os"))) void lanes(const R3DSprite *s, int c, int end, int32_t u, int r0, int r1,
                                                            int32_t vr0, const uint32_t *spans)
{
    R3DFrame *const f = &r3f;
    const int iw = s->img->w;
    const uint32_t dv = s->step16;
    const uint32_t d8 = (uint32_t)s->depth16 >> 13;
    const uint8_t *cm = r3d_cmrow[s->level];
    for (; c < end; c++, u += (int32_t)(dv << 1)) {
        int x, top, bot;
        uint16_t *p;
        r3d_clip_at(c, d8, &top, &bot);
        if (top < r0) top = r0;
        if (bot > r1) bot = r1;
        if (top >= bot) continue;
        x = u >> 16;
        if (x >= iw) x = iw - 1;
        if (x < 0) x = 0;
        if (s->flags & BB_FLIPX) x = iw - 1 - x;
        if (spans) {
            /* a row to spare for the rounding */
            const uint32_t w = spans[x];
            const int a = ((s->ytop12 + (int)(w & 255) * s->rows12) >> 12) - 1;
            const int b = ((s->ytop12 + (int)(w >> 8 & 255) * s->rows12) >> 12) + 2;
            if (top < a) top = a;
            if (bot > b) bot = b;
        }
        /* Screen-locked half coverage. Flipping the pattern on each redraw made smoke and close camera fades flash
         * at half the presentation rate. */
        if (s->trans) top += (top + c) & 1;
        if (top >= bot) continue;
        p = f->dst + top * LINE + c;
        r3d_sprite_loop(p, (bot - top + s->trans) >> s->trans, s->img->pix + x,
                        (uint32_t)(vr0 + (top - r0) * (int32_t)dv), dv << s->trans, cm, (LINE * 2) << s->trans, iw);
    }
}

/* A sprite with rows [r0, r1) on the screen, the image's row vr0 (16.16) at r0. */
__attribute__((optimize("Os")))
void r3d_render_sprite(const R3DSprite *s, int r0, int r1, int32_t vr0)
{
    R3DFrame *const f = &r3f;
    const uint32_t d8 = (uint32_t)s->depth16 >> 13, *spans;
    const int32_t x0 = s->x0_12, x1 = x0 + s->w12;
    int c0 = (x0 - 1) >> 13;                   /* first column whose centre >= x0 */
    /* The exclusive final sprite column is exactly the first whose
     * centre reaches x1. */
    int cend = (x1 >> 13) + (((uint32_t)x1 & 0x1FFFu) > 0x1000u);
    int32_t u = (int32_t)s->u16_start, du = (int32_t)(s->step16 << 1);
    if (c0 < 0) c0 = 0;
    if (cend > f->halfw) cend = f->halfw;
    if (s->flags & BB_SHADOW) shadow(s, d8);
    /* A visible shadow can accompany an entirely clipped body. */
    if (r1 <= r0) return;
    if (s->pairs) {
        draw_sprite_pairs(s, r0, r1, vr0);
        return;
    }
    if (c0 >= cend) return;
    spans = r3d_spans(s->img);
    if (!f->sharp || s->trans) {
        lanes(s, c0, cend, u, r0, r1, vr0, spans);
        return;
    }
    if (cend & 1) lanes(s, cend - 1, cend, u + (cend - 1 - c0) * du, r0, r1, vr0, spans);
    if (c0 & 1) {
        lanes(s, c0, c0 + 1, u, r0, r1, vr0, spans);
        c0++;
        u += du;
    }
    {
        SpriteRays j;
        const DoomoImage *img = s->img;
        const int ray = c0 >> 1;
        j.left = (cend >> 1) - ray;
        if (j.left <= 0) return;
        j.pix = img->pix;
        j.iw = img->w;
        j.spans = spans;
        j.top12 = s->ytop12 + 0x7FF - 0x1000;
        j.rpt12 = s->rows12;
        j.r0 = r0;
        j.r1 = r1;
        j.v0 = (uint32_t)vr0;
        j.dv = s->step16;
        j.cm = r3d_cmrow[s->level];
        j.depth = d8 << 16 | 0xFFFFu;
        j.u = u;
        j.du = du;
        if (s->flags & BB_FLIPX) {             /* iw - 1 - (u >> 16) */
            j.u = (img->w << 16) - 1 - u;
            j.du = -du;
        }
        j.p = f->dst + c0;
        j.clips = r3d_clips[ray];
        j.counts = r3d_nclips + ray;
        r3d_sprite_rays(&j);
    }
}

/* (SP8) r3d_tint_pass, the view tint's set-up, moved to r3d.c (ROM): once a frame, it does not
 * need the IWRAM overlay (its row loop r3d_tint_rows stays in r3d_loops.s) */

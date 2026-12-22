/* raycast.c - the reference SOFTWARE HEIGHT RAYCASTER behind the native
 * plat_view3d() (owner: foundation). The GBA renderer implements the same
 * semantics in optimised form; PS1 renders the same maps as polygons.
 *
 * Semantics (shared with the console renderers):
 *  - one ray per screen column, DDA through the cell grid, front to back,
 *    with a per-column open window [ytop, ybot] that shrinks as geometry
 *    is drawn (pitch is a vertical shear of the horizon)
 *  - every open cell draws its textured floor (and ceiling, unless its
 *    ceil_tex is DOOMO_TEX_SKY) between the distances the ray enters and
 *    leaves it
 *  - entering a cell whose floor is higher draws a lower STEP FACE with the
 *    new cell's floor texture; a lower ceiling draws an upper face with its
 *    ceiling texture
 *  - a solid cell (wall != 0) draws a wall face with texture `wall`; under
 *    a roofed cell it closes the column; under open sky the wall is as tall
 *    as the wall cell's ceil_h (when above its floor_h) and the ray
 *    continues over its roof (roof texture = its floor_tex, else wall)
 *  - light = the cell's light (0 = map ambient) minus distance fade,
 *    plus a northwest key on upright faces. North and west faces catch
 *    the light; y-boundaries keep their extra one-step orientation cue.
 *    Floors receive the same corner shadows as the polygon views.
 *  - whatever stays open at the end shows the sky (or dark fog indoors)
 *  - billboards are sorted far to near and clipped per column against the
 *    window that was open at their depth, so low walls hide feet only
 */
#include <string.h>
#include "frame_ref.h"

#include "doomo/depth_clip.h"
#include "doomo/surface_light.h"
#include "doomo/view_tint.h"

#define NEAR_UNITS 4            /* sprites closer than this are not drawn */
#define MAX_STEPS 96
#define MAX_DIST_UNITS (48 * DOOMO_CELL_UNITS)
/* (LV4) a level's view distance (DoomoView3D.view_dist, 8..48 cells): rays stop there and the light falls
 * off fast enough to reach the darkest step at it, so the cut is not a visible edge. 0 = the old values. */
#define VIEW_MIN 8
#ifdef NAT_CLIP_MAX           /* a platform short of RAM (the Saturn until its own renderer, S5) */
#define CLIP_MAX NAT_CLIP_MAX
#else
#define CLIP_MAX MAX_STEPS  /* one boundary per DDA step, no lost late wall */
#endif
#define FADE_LAST 14
#define FADE_DIV_MAX (MAX_DIST_UNITS / DOOMO_CELL_UNITS * 4)

static DoomoDepthClip clips[NAT_MAX_W][CLIP_MAX];
static uint8_t nclips[NAT_MAX_W];
static int16_t clip_top0[NAT_MAX_W], clip_bot0[NAT_MAX_W];

/* per-frame camera */
static const DoomoView3D *V;
static const DoomoMap *M;
static int64_t eye;             /* fix16 world units */
static int64_t camx, camy;      /* fix16 world units */
static int focal;               /* pixels */
static int horizon;             /* screen row */
static int vx0, vy0, vw0, vh0;
static int64_t max_dist;        /* fix16 world units: rays stop here */
static int fade_div;            /* world units per light step */
static int fade_far;
static uint8_t fade_step[FADE_LAST * FADE_DIV_MAX];
static const uint8_t *sky;
static uint8_t sky_rows[NAT_MAX_H];

/* Before clipping to a cell, depth depends only on the plane height and
 * absolute screen row. Adjacent rays often sample the same plane. */
static struct PlaneRow {
    int64_t height, depth;
} planes[NAT_MAX_H];

static int light_at(const DoomoCell *c)
{
    int l = c->light ? c->light : (M->ambient ? M->ambient : 12);
    return DOOMO_CLAMP(l, 0, 15);
}

static void fade_setup(int div)
{
    int i;
    if (div == fade_div) return;
    fade_div = div;
    fade_far = div * FADE_LAST;
    for (i = 0; i < FADE_LAST; i++) memset(fade_step + i * div, i, (size_t)div);
}

static int fade(int light, int64_t dist_fx)
{
    unsigned distance = (unsigned)(dist_fx >> 16);
    if (distance >= (unsigned)fade_far) return 1;
    return DOOMO_CLAMP(light - fade_step[distance], 1, 15);
}

/* screen row of world height z (fix16) at distance d (fix16, > 0) */
static int proj_y(int64_t z, int64_t d)
{
    int64_t r;
    if (d < 64) d = 64;
    r = ((z - eye) * focal) / d;
    if (r > 1000000) r = 1000000;
    if (r < -1000000) r = -1000000;
    return horizon - (int)r;
}

static const uint8_t *tex_of(int tex)
{
    if (tex <= 0 || tex >= 255) return NULL;
    return NAT_PIX(texture_pixels(tex, V->time));
}

/* Vertical face between two projected rows (the bottom is exclusive). */
static void face(int x, int ys, int bottom, int64_t d, int tex, int u,
                 int light, int ytop, int ybot)
{
    int ye = bottom - 1, y;
    if (ys < ytop) ys = ytop;
    if (ye > ybot) ye = ybot;
    if (ys <= ye) {
        const uint8_t *tp = tex_of(tex);
        const uint8_t *cm = doomo_colormap[fade(light, d)];
        uint8_t flat = tp ? 0 : texture_avg(tex);
        int den = 2 * focal;
        int64_t num = (int64_t)(2 * (ys - horizon) + 1) * d;
        int64_t step = d / focal;
        int step_rem = (int)(d - step * focal) * 2;
        int64_t q = num / den;
        int rem = (int)(num - q * den);
        /* Advance the exact quotient and remainder instead of dividing
         * per pixel. Undo floor rounding for negative sample rows. */
        if (rem < 0) {
            q--;
            rem += den;
        }
        for (y = ys; y <= ye; y++) {
            int64_t z = eye - (q + (q < 0 && rem != 0));
            int v = (int)((-(z >> 16)) & 63);
            uint8_t c = tp ? tp[v * 64 + (u & 63)] : flat;
            nat_fb[y * nat_w + vx0 + x] = cm[c];
            q += step;
            rem += step_rem;
            if (rem >= den) {
                q++;
                rem -= den;
            }
        }
    }
}

/* Floor or ceiling between projected rows and distances d0..d1. */
static void flat(int x, int64_t rdx, int64_t rdy, int64_t z, int64_t d0, int64_t d1,
                 int tex, int light, int ys, int bottom, int ytop, int ybot, int mx, int my)
{
    unsigned shadow = 0;
    const uint8_t *tp;
    uint8_t avg;
    int ye = bottom - 1, y;
    if (ys < ytop) ys = ytop;
    if (ye > ybot) ye = ybot;
    if (ys > ye) return;
    /* Compute the three NW key samples once per visible floor span.
     * Roofs and ceilings don't receive ground contact shadows. */
    if ((unsigned)mx < M->w && (unsigned)my < M->h && !map_cell(M, mx, my)->wall)
        shadow = surface_floor_shadow(M, mx, my, (int)(z >> 16));
    tp = tex_of(tex);
    avg = tp ? 0 : texture_avg(tex);
    for (y = ys; y <= ye; y++) {
        struct PlaneRow *row = &planes[y];
        int64_t d;
        int u, v;
        if (row->height != z) {
            int den = 2 * (y - horizon) + 1;
            int64_t depth = ((eye - z) * 2 * focal) / den;
            row->height = z;
            row->depth = depth < 0 ? -depth : depth;
        }
        d = row->depth;
        if (d < d0) d = d0;
        if (d > d1) d = d1;
        u = (int)(((camx + ((rdx * d) >> 16)) >> 16) & 63);
        v = (int)(((camy + ((rdy * d) >> 16)) >> 16) & 63);
        int level = fade(light, d);
        if (shadow) {
            /* Interpolate the 0..3 corner strengths at the world-space
             * texel. SE is the receiver itself (zero occlusion). */
            int north = (int)(shadow & 3u) * (64 - u) + (int)((shadow >> SURFACE_NE) & 3u) * u;
            int south = (int)((shadow >> SURFACE_SW) & 3u) * (64 - u);
            int loss = (north * (64 - v) + south * v + 2048) >> 12;
            level = DOOMO_MAX(1, level - loss);
        }
        nat_fb[y * nat_w + vx0 + x] = doomo_colormap[level][tp ? tp[v * 64 + u] : avg];
    }
}

static void sky_column(int x, int64_t rdx, int64_t rdy, int ytop, int ybot)
{
    int ang = fx_atan2((int32_t)(rdy >> 4), (int32_t)(rdx >> 4));
    int sx = (ang * SKY_W / DOOMO_ANG_FULL) & (SKY_W - 1), y;
    for (y = ytop; y <= ybot; y++)
        nat_fb[y * nat_w + vx0 + x] = sky ? sky[sky_rows[y] * SKY_W + sx] : PAL_RAMP(RAMP_SKY, 5);
}

/* (action, additive) The roof of a roofed open cell seen from under the
 * sky, as the GBA renderer: the tallest explicit top of its solid
 * neighbours (a doorway in a house), else 127 = none. */
static int roof_of(int cx, int cy)
{
    static const int8_t nb[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    int k, roof = 127;
    for (k = 0; k < 4; k++) {
        int nx = cx + nb[k][0], ny = cy + nb[k][1];
        const DoomoCell *o;
        if (nx < 0 || ny < 0 || nx >= M->w || ny >= M->h) continue;
        o = &M->cells[ny * M->w + nx];
        if (o->wall && o->ceil_h > o->floor_h && (roof == 127 || o->ceil_h > roof)) roof = o->ceil_h;
    }
    return roof;
}

static void push_clip(int x, int64_t d, int ytop, int ybot)
{
    int64_t units=d >> 16;
    int32_t dist=(int32_t)(units>0x7FFFFFFF ? 0x7FFFFFFF : units);
    nclips[x]=(uint8_t)doomo_depth_clip_note(clips[x],nclips[x],CLIP_MAX,dist,
                                             ytop,ybot,clip_top0[x],clip_bot0[x]);
}

static int64_t cell_delta(int32_t direction)
{
    uint32_t magnitude = direction < 0 ? 0u - (uint32_t)direction : (uint32_t)direction;
    if (!magnitude) return (int64_t)1 << 40;
    /* 2^32 and UINT32_MAX give different quotients exactly when the
     * divisor divides 2^32, which means it is a power of two. */
    return (int64_t)(UINT32_MAX / magnitude) + ((magnitude & (magnitude - 1)) == 0);
}

static void cast_column(int x, int32_t camx_c, int64_t dirx, int64_t diry, int64_t plx, int64_t ply)
{
    int32_t rdx = (int32_t)(dirx + ((plx * camx_c) >> 16));
    int32_t rdy = (int32_t)(diry + ((ply * camx_c) >> 16));
    int64_t posx = camx / DOOMO_CELL_UNITS, posy = camy / DOOMO_CELL_UNITS; /* fix16 cells */
    int mx = (int)(posx >> 16), my = (int)(posy >> 16);
    int64_t deltax = cell_delta(rdx);
    int64_t deltay = cell_delta(rdy);
    int stepx = rdx < 0 ? -1 : 1, stepy = rdy < 0 ? -1 : 1;
    int key = world_key_strength(M->ambient);
    int face_bias[2] = { stepx * key, stepy * key - 1 };
    int64_t sidex = rdx < 0 ? (((posx - ((int64_t)mx * 65536)) * deltax) >> 16)
                            : ((((int64_t)(mx + 1) * 65536) - posx) * deltax >> 16);
    int64_t sidey = rdy < 0 ? (((posy - ((int64_t)my * 65536)) * deltay) >> 16)
                            : ((((int64_t)(my + 1) * 65536) - posy) * deltay >> 16);
    int ytop = vy0, ybot = vy0 + vh0 - 1, step;
    const DoomoCell *cur = map_cell_safe(M, mx, my);
    int64_t cur_f = (int64_t)map_floor_z(M, mx, my) * 65536;
    int64_t cur_c = (int64_t)map_ceil_z(M, mx, my) * 65536;
    int cur_sky = cur->ceil_tex == DOOMO_TEX_SKY;
    int cur_ftex = cur->floor_tex, cur_ctex = cur->ceil_tex, cur_light = light_at(cur);
    int64_t d0 = (int64_t)1 << 16;
    int floor_row = proj_y(cur_f, d0);
    int ceil_row = cur_sky ? 0 : proj_y(cur_c, d0);

    nclips[x] = 0;
    clip_top0[x] = (int16_t)ytop;
    clip_bot0[x] = (int16_t)ybot;
    /* local window: rows are absolute screen rows */
    for (step = 0; step < MAX_STEPS; step++) {
        int side, nmx = mx, nmy = my, u, far_floor, far_ceil;
        int64_t dcell, d1;
        const DoomoCell *n;
        if (sidex < sidey) { dcell = sidex; sidex += deltax; nmx += stepx; side = 0; }
        else { dcell = sidey; sidey += deltay; nmy += stepy; side = 1; }
        d1 = dcell * DOOMO_CELL_UNITS;
        if (d1 < d0) d1 = d0;
        /* A boundary projection serves both adjoining spans and also
         * their faces and clip window. Carry it into the next step. */
        far_floor = proj_y(cur_f, d1);
        far_ceil = cur_sky ? 0 : proj_y(cur_c, d1);
        flat(x, rdx, rdy, cur_f, d0, d1, cur_ftex, cur_light, far_floor, floor_row, ytop, ybot, mx, my);
        if (!cur_sky)
            flat(x, rdx, rdy, cur_c, d0, d1, cur_ctex, cur_light, ceil_row, far_ceil, ytop, ybot, -1, -1);
        /* texture u along the face we hit */
        if (side == 0) u = (int)(((camy + ((rdy * d1) >> 16)) >> 16) & 63);
        else u = (int)(((camx + ((rdx * d1) >> 16)) >> 16) & 63);
        if ((side == 0 && stepx < 0) || (side == 1 && stepy > 0)) u = 63 - u;
        n = map_cell_safe(M, nmx, nmy);
        if (n->wall) {
            int64_t top;
            int wall_top;
            int lit = cur_light + face_bias[side];
            if (cur_sky) {
                top = n->ceil_h > n->floor_h ? ((int64_t)map_ceil_z(M, nmx, nmy) * 65536)
                                             : cur_f + ((int64_t)256 * 65536);
            } else {
                top = cur_c;
            }
            wall_top = cur_sky ? proj_y(top, d1) : far_ceil;
            face(x, wall_top, far_floor, d1, n->wall, u, lit, ytop, ybot);
            if (!cur_sky || nmx < 0 || nmy < 0 || nmx >= M->w || nmy >= M->h) {
                if (cur_sky) {
                    /* the map's edge under the open sky: the sky above it
                     * (action, additive: as the GBA renderer does) */
                    int ny = wall_top - 1;
                    if (ny < ybot) ybot = ny;
                    if (ytop <= ybot) sky_column(x, rdx, rdy, ytop, ybot);
                }
                ytop = ybot + 1;
                push_clip(x, d1, ytop, ybot);
                break;
            }
            {
                int ny = wall_top - 1;
                if (ny < ybot) ybot = ny;
            }
            cur_f = top;
            floor_row = wall_top;
            cur_ftex = n->floor_tex ? n->floor_tex : n->wall;
            cur_light = light_at(n);
            cur_sky = 1;
        } else {
            int64_t nf = (int64_t)map_floor_z(M, nmx, nmy) * 65536;
            int64_t nc = (int64_t)map_ceil_z(M, nmx, nmy) * 65536;
            int nsky = n->ceil_tex == DOOMO_TEX_SKY;
            int next_floor = nf == cur_f ? far_floor : proj_y(nf, d1);
            int next_ceil = nsky ? 0 : (!cur_sky && nc == cur_c ? far_ceil : proj_y(nc, d1));
            int lit = cur_light + face_bias[side];
            if (nf > cur_f)
                face(x, next_floor, far_floor, d1, n->floor_tex, u, lit - 1, ytop, ybot);
            if (!nsky && (cur_sky || nc < cur_c)) {
                int lintel_top = far_ceil;
                if (cur_sky) {
                    /* (action, additive) a roofed cell seen from under the
                     * sky: sky above its roof, the lintel below; the roof
                     * is roof_of() or 256 units above the floor it is
                     * seen from (as the GBA renderer) */
                    int roof = roof_of(nmx, nmy), ys;
                    int64_t ftop = roof != 127 ? (int64_t)roof * DOOMO_HEIGHT_STEP * 65536
                                               : cur_f + ((int64_t)256 * 65536);
                    if (ftop < nc) ftop = nc;
                    lintel_top = proj_y(ftop, d1);
                    ys = lintel_top;
                    if (ys > ybot + 1) ys = ybot + 1;
                    if (ys > ytop) { sky_column(x, rdx, rdy, ytop, ys - 1); ytop = ys; }
                }
                face(x, lintel_top, next_ceil, d1, n->ceil_tex, u, lit - 1, ytop, ybot);
            }
            ybot = DOOMO_MIN(ybot, DOOMO_MIN(next_floor, far_floor) - 1);
            if (!cur_sky && far_ceil > ytop) ytop = far_ceil;
            if (!nsky && next_ceil > ytop) ytop = next_ceil;
            cur_f = nf;
            cur_c = nc;
            floor_row = next_floor;
            ceil_row = next_ceil;
            cur_sky = nsky;
            cur_ftex = n->floor_tex;
            cur_ctex = n->ceil_tex;
            cur_light = light_at(n);
        }
        mx = nmx;
        my = nmy;
        d0 = d1;
        push_clip(x, d1, ytop, ybot);
        if (ytop > ybot || d1 > max_dist) break;
    }
    if (ytop <= ybot) {
        if (cur_sky) sky_column(x, rdx, rdy, ytop, ybot);
        else {
            int y;
            for (y = ytop; y <= ybot; y++) nat_fb[y * nat_w + vx0 + x] = PAL_RAMP(RAMP_STONE, 0);
        }
    }
}

/* ---- billboards ----------------------------------------------------------- */
static int64_t spr_depth[256];
static int16_t spr_order[256];

static void window_at(int x, int64_t depth_units, int *top, int *bot)
{
    /* Sprites are submitted in descending depth; shadows query the
     * same depth as their body. cast_column resets the cursor each view. */
    doomo_depth_clip_take(clips[x],&nclips[x],depth_units,clip_top0[x],clip_bot0[x],top,bot);
}

static void draw_sprite(int idx, int64_t depth, int64_t dirx, int64_t diry)
{
    const DoomoBillboard *b = &V->sprites[idx];
    const DoomoImage *img = b->img;
    const uint8_t *pix;
    int64_t rx, ry, lat, wwu, hwu;
    uint32_t row_offsets[NAT_MAX_H];
    const uint8_t *cm;
    int first_row, last_row, first_col, last_col, y;
    DoomoSpriteAxis axis;
    int sw, sh, sx0, sy0, sx, cx, base_light, lvl, translucent;
    /* The immutable per-frame sprite list was validated and projected
     * during collection. Use that exact depth rather than doing the
     * same two wide multiplications a second time. */
    rx = (int64_t)b->x - camx;
    ry = (int64_t)b->y - camy;
    lat = (rx * -diry + ry * dirx) >> 16;
    wwu = (int64_t)img->w * (b->scale ? b->scale : 256) * 256;   /* fix16 */
    hwu = (int64_t)img->h * (b->scale ? b->scale : 256) * 256;
    sw = (int)(wwu * focal / depth);
    sh = (int)(hwu * focal / depth);
    if (sw < 1 || sh < 1) return;
    cx = vw0 / 2 + (int)(lat * focal / depth);
    sy0 = proj_y((int64_t)b->z + hwu, depth);
    /* Like the GBA, keep close impact effects bounded about their true
     * projected centre, retaining their actual depth for wall clipping.
     * Ordinary actors and projectiles keep their original size. */
    if ((b->flags & BB_EFFECT) && (sw > vw0 / 2 || sh > vh0 / 2)) {
        int mw = DOOMO_MAX(1, vw0 / 2), mh = DOOMO_MAX(1, vh0 / 2);
        int cy = proj_y((int64_t)b->z + hwu / 2, depth);
        if ((int64_t)mw * sh <= (int64_t)mh * sw) {
            sh = DOOMO_MAX(1, (int)((int64_t)sh * mw / sw));
            sw = mw;
        } else {
            sw = DOOMO_MAX(1, (int)((int64_t)sw * mh / sh));
            sh = mh;
        }
        sy0 = cy - sh / 2;
    }
    if (sw > 4 * nat_w || sh > 4 * nat_h) return;
    sx0 = cx - sw / 2;
    {
        int ccx = (int)((b->x >> 16) / DOOMO_CELL_UNITS), ccy = (int)((b->y >> 16) / DOOMO_CELL_UNITS);
        base_light = light_at(map_cell_safe(M, ccx, ccy));
    }
    lvl = (b->flags & BB_FULLBRIGHT) ? 15 : DOOMO_CLAMP(fade(base_light, depth) + b->light, 1, 15);
    translucent = (b->flags & BB_TRANSLUCENT) ||
                  (idx == V->player_sprite && depth < ((int64_t)40 * 65536));
    if (b->flags & BB_SHADOW) {
        int ccx = b->x >> 22, ccy = b->y >> 22;
        int64_t floor = (int64_t)map_floor_z(M, ccx, ccy) * 65536;
        int64_t ground = floor < b->z ? floor : b->z;
        int fy = proj_y(ground, depth), half = sw / 3;
        /* Keep a jumping/floating actor's contact shadow on its actual
         * floor (including moving lifts), and never shade outside the view. */
        if (eye > ground && fy >= vy0 && fy < vy0 + vh0)
            for (sx = DOOMO_MAX(0, cx - half); sx <= DOOMO_MIN(vw0 - 1, cx + half); sx++) {
                int top, bot;
                window_at(sx, depth >> 16, &top, &bot);
                if (fy >= top && fy <= bot) {
                    uint8_t *p = &nat_fb[fy * nat_w + vx0 + sx];
                    *p = doomo_colormap[6][*p];
                }
            }
    }
    first_row = DOOMO_MAX(sy0, vy0);
    last_row = DOOMO_MIN(sy0 + sh, vy0 + vh0);
    if (first_row >= last_row || sx0 >= vw0 || sx0 + sw <= 0) return;
    /* Reuse exact quotient/remainder stepping on both texture axes.
     * Clipped offsets retain the old floor((pixel-origin)*size/span)
     * mapping; no per-row or per-column division. */
    axis = doomo_sprite_axis_init((uint32_t)(first_row - sy0), img->h, (uint32_t)sh);
    for (y = first_row; y < last_row; y++)
        row_offsets[y] = doomo_sprite_axis_next(&axis) * img->w;
    pix = NAT_PIX(img->pix);
    if (!pix) return;
    cm = doomo_colormap[lvl];
    first_col = DOOMO_MAX(0, sx0);
    last_col = DOOMO_MIN(vw0, sx0 + sw);
    axis = doomo_sprite_axis_init((uint32_t)(first_col - sx0), img->w, (uint32_t)sw);
    for (sx = first_col; sx < last_col; sx++) {
        int top, bot, tx;
        window_at(sx, depth >> 16, &top, &bot);
        tx = (int)doomo_sprite_axis_next(&axis);
        if (b->flags & BB_FLIPX) tx = img->w - 1 - tx;
        for (y = DOOMO_MAX(first_row, top); y < last_row && y <= bot; y++) {
            uint8_t c = pix[row_offsets[y] + tx];
            if (!c) continue;
            if (translucent && ((sx + y) & 1)) continue;
            nat_fb[y * nat_w + vx0 + sx] = cm[c];
        }
    }
}

void plat_view3d(const DoomoView3D *v)
{
    int64_t dirx, diry, plx, ply, plane;
    int x, i, n, count, fov;
    if (!v) return;
    V = v;
    M = v->map;
    vx0 = v->vw > 0 ? v->vx : 0;
    vy0 = v->vh > 0 ? v->vy : 0;
    vw0 = v->vw > 0 ? v->vw : nat_w;
    vh0 = v->vh > 0 ? v->vh : nat_h;
    if (vx0 < 0) { vw0 += vx0; vx0 = 0; }
    if (vy0 < 0) { vh0 += vy0; vy0 = 0; }
    if (vx0 + vw0 > nat_w) vw0 = nat_w - vx0;
    if (vy0 + vh0 > nat_h) vh0 = nat_h - vy0;
    if (vw0 <= 0 || vh0 <= 0) return;
    if (!M) { plat_rect(vx0, vy0, vw0, vh0, PAL_RAMP(RAMP_SKY, 5)); return; }

    fov = opt_get(OPT_FOV);
    plane = fov == 0 ? 36000 : fov == 2 ? 52000 : 43250;    /* tan(fov/2) */
    dirx = fx_cos(v->angle);
    diry = fx_sin(v->angle);
    plx = (-diry * plane) >> 16;
    ply = (dirx * plane) >> 16;
    {
        int vd = v->view_dist;
        if (vd < VIEW_MIN || vd > MAX_DIST_UNITS / DOOMO_CELL_UNITS) {
            max_dist = (int64_t)MAX_DIST_UNITS * 65536;
            fade_setup(128);
        } else {
            max_dist = (int64_t)vd * DOOMO_CELL_UNITS * 65536;
            fade_setup(vd * 4);               /* vd = 32 is the old 128; 12 cells: 48 units a step */
        }
    }
    focal = (int)(((int64_t)vw0 / 2 * 65536) / plane);
    horizon = vy0 + vh0 / 2 + (int)((int64_t)v->pitch * focal * 84 / (256 * 100));
    camx = v->x;
    camy = v->y;
    eye = (int64_t)v->z + ((int64_t)v->bob * 65536);

    sky = NAT_PIX(sky_pixels(M->sky, V->time));
    {
        int span = DOOMO_MAX(1, vh0 * 3 / 4);
        for (i = vy0; i < vy0 + vh0; i++) {
            int row = SKY_H - 8 - (horizon - i) * (SKY_H - 8) / span;
            sky_rows[i] = (uint8_t)DOOMO_CLAMP(row, 0, SKY_H - 1);
            planes[i].height = INT64_MIN;
        }
    }
    {
        int32_t num = (1 - vw0) * 65536;
        int32_t ray = num / vw0, rem = num % vw0;
        int32_t step = 131072 / vw0, step_rem = 131072 % vw0;
        /* Step the exact quotient of (2*x + 1 - vw0) * 65536 / vw0.
         * Use floor internally, then restore C's truncation toward zero. */
        if (rem < 0) { ray--; rem += vw0; }
        for (x = 0; x < vw0; x++) {
            cast_column(x, ray + (ray < 0 && rem != 0), dirx, diry, plx, ply);
            ray += step;
            rem += step_rem;
            if (rem >= vw0) { ray++; rem -= vw0; }
        }
    }

    /* The combat list is usually nearest-first. Reverse collection
     * makes more far-to-near insertions simple appends. Explicit source
     * indices preserve the original order at equal depths. */
    count = v->sprites ? DOOMO_MIN(v->sprite_count, 256) : 0;
    n = 0;
    for (i = count - 1; i >= 0; i--) {
        const DoomoBillboard *b = &v->sprites[i];
        const DoomoImage *img = b->img;
        int64_t rx, ry, d;
        if (!img || !img->pix || !img->w || !img->h) continue;
        rx = (int64_t)b->x - camx; ry = (int64_t)b->y - camy;
        d = (rx * dirx + ry * diry) >> 16;
        if (d < ((int64_t)NEAR_UNITS * 65536) || d > max_dist) continue;
        doomo_sprite_insert(spr_depth, spr_order, n, d, (int16_t)i);
        n++;
    }
    for (i = 0; i < n; i++) draw_sprite(spr_order[i], spr_depth[i], dirx, diry);

    /* Fade to the target palette once per colour. The same stone now
     * keeps the same tint as it crosses the screen during a hit. */
    if (v->tint != TINT_NONE && v->tint < TINT_COUNT && v->tint_level > 0) {
        const uint8_t *blend = palette_tint_blend(v->tint, v->tint_level);
        int y;
        for (y = vy0; y < vy0 + vh0; y++) {
            uint8_t *row = &nat_fb[y * nat_w + vx0];
            for (x = 0; x < vw0; x++) row[x] = blend[row[x]];
        }
    }
}

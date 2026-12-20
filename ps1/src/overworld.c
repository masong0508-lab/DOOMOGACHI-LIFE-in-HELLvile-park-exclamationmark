/* overworld.c - plat_overworld(): the cutesy town as real 3D terrain.
 *
 * The same cells as the GBA's top-down view, built as geometry:
 *  - open cells are floor quads at their floor height; where a neighbour is
 *    lower, a cliff/terrace face drops down to it (south, east and west
 *    sides - the camera looks north, so north faces are never visible)
 *  - solid cells are extruded blocks (houses, hedges, fences, trees) with a
 *    roof: height = ceil_h above floor_h when set (else a default by
 *    texture), walls textured `wall`, roof textured floor_tex (else wall;
 *    building fronts get roof tiles)
 *  - beyond the map edge a gentle sea of water tiles surrounds the island
 *  - residents, the pet, the player and props are camera-facing billboards
 *    standing on their feet, with soft blob shadows
 *  - daylight (0 midnight .. 15 noon) tints every vertex colour (warm
 *    sunrise/sunset, blue night) while cells with light >= 13 keep glowing
 *    at night (street lamps, windows), then the tint overlay
 * The camera is a tilted third-person view looking north at (cx,cy),
 * smoothed so that small focus jumps glide instead of snapping.
 */
#include "doomo/ow_contact.h"
#include "doomo/ow_roof.h"
#include <string.h>
#include "r3d.h"
#include "world.h"
#include "postfx.h"

#define CELL      DOOMO_CELL_UNITS
#define OW_PITCH  (-TOWN_CAMERA_PITCH)
#define OW_DIST   TOWN_CAMERA_DISTANCE
#define OW_TAN    1843            /* tan(hfov/2) = 0.45 */
#define OW_SPRITE 2               /* billboard scale vs the 3D view: chibi
                                     residents ~ as tall as a cottage        */

static const DoomoMap *s_map;
static uint16_t s_time;
static uint32_t s_day;             /* daylight colour multiplier 0x00BBGGRR (128 = 1) */
static int      s_night;           /* 0..15, for lamp glow */
static int32_t  s_camx, s_camy;    /* smoothed focus, 16.16 */
static int      s_have_cam;
static int32_t  s_prevx, s_prevy;  /* last focus, for the look-ahead */
static int32_t  s_leadx, s_leady;  /* smoothed look-ahead, 16.16 */
static uint32_t s_tex_seen[2];
static const TexRef *s_tref[64];

static inline const TexRef *tex(int id)
{
    if (id <= 0 || id >= 64)
        id = 1;
    uint32_t bit = 1u << (id & 31);
    if (!(s_tex_seen[id >> 5] & bit)) {
        s_tref[id] = vram_wtex(id, s_time);
        s_tex_seen[id >> 5] |= bit;
    }
    return s_tref[id];
}

static inline uint32_t col_scale(uint32_t c, uint32_t f)
{
    return ((((c & 0xff00ffu) * f) >> 8) & 0xff00ffu) | ((((c & 0xff00u) * f) >> 8) & 0xff00u);
}

/* per-channel multiply by the daylight colour (128 = 1.0) */
static inline uint32_t daylit(uint32_t c)
{
    uint32_t r = ((c & 0xff) * (s_day & 0xff)) >> 7;
    uint32_t g = (((c >> 8) & 0xff) * ((s_day >> 8) & 0xff)) >> 7;
    uint32_t b = (((c >> 16) & 0xff) * ((s_day >> 16) & 0xff)) >> 7;
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    return r | (g << 8) | (b << 16);
}

static uint32_t corner_lit(int gx, int gy)
{
    uint32_t c;
    if (gx < 0 || gy < 0 || gx > s_map->w || gy > s_map->h)
        return daylit(0x707070);
    c = world_corner(gx, gy);
    return daylit(c);
}

/* lamps / windows: cells with light >= 13 glow when it is dark */
static uint32_t glow(const DoomoCell *c, uint32_t lit)
{
    if (c->light >= 13 && s_night > 4) {
        uint32_t add = (uint32_t)(s_night - 4) * 7;
        uint32_t r = (lit & 0xff) + add * 2, g = ((lit >> 8) & 0xff) + add + add / 2,
                 b = ((lit >> 16) & 0xff) + add / 2;
        return r3_rgb((int)r, (int)g, (int)b);
    }
    return lit;
}

static void quad(int x0, int y0, int x1, int y1, int z0, int z1, const TexRef *t,
                 uint32_t c0, uint32_t c1, uint32_t c2, uint32_t c3, int vt, int vb)
{
    /* generic quad: (x0,y0,z1) TL, (x1,y1,z1) TR, (x0,y0,z0) BL, (x1,y1,z0) BR */
    R3V q[4];
    int px = g_cam.px, py = g_cam.py, pz = g_cam.pz;
    if (!t)
        return;
    q[0].x = (int16_t)(x0 - px); q[0].y = (int16_t)(y0 - py); q[0].z = (int16_t)(z1 - pz);
    q[1].x = (int16_t)(x1 - px); q[1].y = (int16_t)(y1 - py); q[1].z = (int16_t)(z1 - pz);
    q[2].x = (int16_t)(x0 - px); q[2].y = (int16_t)(y0 - py); q[2].z = (int16_t)(z0 - pz);
    q[3].x = (int16_t)(x1 - px); q[3].y = (int16_t)(y1 - py); q[3].z = (int16_t)(z0 - pz);
    q[0].u = 0;  q[0].v = (uint8_t)vt;  q[0].c = c0;
    q[1].u = 64; q[1].v = (uint8_t)vt;  q[1].c = c1;
    q[2].u = 0;  q[2].v = (uint8_t)vb;  q[2].c = c2;
    q[3].u = 64; q[3].v = (uint8_t)vb;  q[3].c = c3;
    r3_quad(q, t, R3F_NOFOG, 0);
}

static void flat(int cx, int cy, int z, const TexRef *t, int floor, uint32_t c00, uint32_t c10,
                 uint32_t c01, uint32_t c11)
{
    R3V q[4];
    int px = g_cam.px, py = g_cam.py;
    int x0 = cx * CELL, y0 = cy * CELL;
    int16_t zz = (int16_t)(z - g_cam.pz);
    if (!t)
        return;
    q[0].x = (int16_t)(x0 - px);        q[0].y = (int16_t)(y0 - py);        q[0].u = 0;  q[0].v = 0;  q[0].c = c00;
    q[1].x = (int16_t)(x0 + CELL - px); q[1].y = (int16_t)(y0 - py);        q[1].u = 64; q[1].v = 0;  q[1].c = c10;
    q[2].x = (int16_t)(x0 - px);        q[2].y = (int16_t)(y0 + CELL - py); q[2].u = 0;  q[2].v = 64; q[2].c = c01;
    q[3].x = (int16_t)(x0 + CELL - px); q[3].y = (int16_t)(y0 + CELL - py); q[3].u = 64; q[3].v = 64; q[3].c = c11;
    q[0].z = q[1].z = q[2].z = q[3].z = zz;
    if (floor) world_shade_floor(cx, cy, z, q);
    r3_quad(q, t, R3F_NOFOG, 0);
}

/* vertical face split at 64-unit texture rows (top anchored) */
static void wall(int x0, int y0, int x1, int y1, int zb, int zt, const TexRef *t,
                 uint32_t cl, uint32_t cr)
{
    int s1 = zt;
    uint32_t bl = col_scale(cl, 176), br = col_scale(cr, 176);
    while (s1 > zb) {
        int s0 = s1 - 64 < zb ? zb : s1 - 64;
        int vb = s1 - s0;
        int fb = 176 + ((s0 - zb) * 80) / (zt - zb + 1), ft = 176 + ((s1 - zb) * 80) / (zt - zb + 1);
        (void)bl; (void)br;
        quad(x0, y0, x1, y1, s0, s1, t, col_scale(cl, (uint32_t)ft), col_scale(cr, (uint32_t)ft),
             col_scale(cl, (uint32_t)fb), col_scale(cr, (uint32_t)fb), 0, vb);
        s1 = s0;
    }
}

static int block_top(const DoomoCell *c)
{
    if (c->ceil_h > c->floor_h)
        return c->ceil_h * DOOMO_HEIGHT_STEP;
    switch (c->wall) {
    case TEX_HEDGE: case TEX_PICKET_FENCE: return c->floor_h * DOOMO_HEIGHT_STEP + 24;
    case TEX_TREE: return c->floor_h * DOOMO_HEIGHT_STEP + 56;
    default: return c->floor_h * DOOMO_HEIGHT_STEP + 48;
    }
}

static int roof_tex(const DoomoCell *c)
{
    if (c->floor_tex)
        return c->floor_tex;
    switch (c->wall) {
    case TEX_SHOP_FRONT: case TEX_CAFE_FRONT: case TEX_APARTMENT_FRONT:
    case TEX_WORKSHOP_FRONT: case TEX_VAPE_SHOP_FRONT: case TEX_CHURCH_WALL:
    case TEX_PASTEL_BRICK: case TEX_WOOD_WALL:
        return TEX_ROOF_TILES;
    default:
        return c->wall;
    }
}

/* (roofs, doomo/ow_roof.h) a roof or gable piece from four corners: a
 * TL, b TR, c BL, d BR (world units; uv 0..64 across the piece) */
typedef struct { int x, y, z; uint8_t u, v; } RoofPt;
static void roof_piece(const RoofPt *a, const RoofPt *b, const RoofPt *c, const RoofPt *d,
                       const TexRef *t, uint32_t col)
{
    R3V q[4];
    const RoofPt *p[4] = { a, b, c, d };
    int i;
    if (!t)
        return;
    for (i = 0; i < 4; i++) {
        q[i].x = (int16_t)(p[i]->x - g_cam.px);
        q[i].y = (int16_t)(p[i]->y - g_cam.py);
        q[i].z = (int16_t)(p[i]->z - g_cam.pz);
        q[i].u = p[i]->u;
        q[i].v = p[i]->v;
        q[i].c = col;
    }
    r3_quad(q, t, R3F_NOFOG, 0);
}

/* A gable roof over one building cell: the slopes (split at the ridge
 * when it crosses the cell), the eaves overhanging the outer walls, and
 * the gable wall above the eave on an exposed end. The slope facing the
 * sun (south, or west for a north-south ridge) is lit, the other shaded.
 * `lit` is open daylight: the corner light under a roof is the dark
 * inside of the block. */
static void roof_cell(int cx, int cy, int top, const DoomoRoof *r, const TexRef *rt, const TexRef *wt,
                      uint32_t lit)
{
    const int o = DOOMO_ROOF_OVERHANG;
    int x0 = cx * CELL, y0 = cy * CELL, x1 = x0 + CELL, y1 = y0 + CELL;
    int ex0 = cx == r->x0 ? x0 - o : x0, ex1 = cx == r->x1 ? x1 + o : x1;
    int ey0 = cy == r->y0 ? y0 - o : y0, ey1 = cy == r->y1 ? y1 + o : y1;
    uint32_t sun = col_scale(lit, 255), shade = col_scale(lit, 196), gable = col_scale(lit, 210);
    if (r->kind == OWROOF_GABLE_X) {
        int ym = (r->y0 + r->y1 + 1) * CELL / 2, cuts[3], n = 0, i;
        cuts[n++] = ey0;
        if (ym > ey0 && ym < ey1) cuts[n++] = ym;
        cuts[n++] = ey1;
        for (i = 0; i + 1 < n; i++) {
            int ya = cuts[i], yb = cuts[i + 1];
            int za = top + doomo_roof_z(r, x0, ya), zb = top + doomo_roof_z(r, x0, yb);
            uint8_t va = (uint8_t)((ya - ey0) * 64 / (ey1 - ey0)), vb = (uint8_t)((yb - ey0) * 64 / (ey1 - ey0));
            RoofPt a = { ex0, ya, za, 0, va }, b = { ex1, ya, za, 64, va };
            RoofPt c = { ex0, yb, zb, 0, vb }, d = { ex1, yb, zb, 64, vb };
            roof_piece(&a, &b, &c, &d, rt, yb <= ym ? shade : sun);
        }
        /* the gable ends: west / east faces above the eave, when exposed */
        if ((cx == r->x0 && x0 > g_cam.px) || (cx == r->x1 && x1 < g_cam.px)) {
            int gx = cx == r->x0 ? x0 : x1;
            n = 0;
            cuts[n++] = y0;
            if (ym > y0 && ym < y1) cuts[n++] = ym;
            cuts[n++] = y1;
            for (i = 0; i + 1 < n; i++) {
                int ya = cuts[i], yb = cuts[i + 1];
                int ha = doomo_roof_z(r, gx, ya), hb = doomo_roof_z(r, gx, yb);
                uint8_t ua = (uint8_t)((ya - y0) * 64 / CELL), ub = (uint8_t)((yb - y0) * 64 / CELL);
                RoofPt a = { gx, ya, top + ha, ua, (uint8_t)(64 - DOOMO_MIN(ha, 64)) };
                RoofPt b = { gx, yb, top + hb, ub, (uint8_t)(64 - DOOMO_MIN(hb, 64)) };
                RoofPt c = { gx, ya, top, ua, 64 }, d = { gx, yb, top, ub, 64 };
                if (gx == x0) roof_piece(&a, &b, &c, &d, wt, gable);
                else roof_piece(&b, &a, &d, &c, wt, gable);     /* the east face: its walls' winding */
            }
        }
        return;
    }
    {   /* OWROOF_GABLE_Y: the ridge runs north-south, the gable faces the street */
        int xm = (r->x0 + r->x1 + 1) * CELL / 2, cuts[3], n = 0, i;
        cuts[n++] = ex0;
        if (xm > ex0 && xm < ex1) cuts[n++] = xm;
        cuts[n++] = ex1;
        for (i = 0; i + 1 < n; i++) {
            int xa = cuts[i], xb = cuts[i + 1];
            int za = top + doomo_roof_z(r, xa, y0), zb = top + doomo_roof_z(r, xb, y0);
            uint8_t ua = (uint8_t)((xa - ex0) * 64 / (ex1 - ex0)), ub = (uint8_t)((xb - ex0) * 64 / (ex1 - ex0));
            RoofPt a = { xa, ey0, za, ua, 0 }, b = { xb, ey0, zb, ub, 0 };
            RoofPt c = { xa, ey1, za, ua, 64 }, d = { xb, ey1, zb, ub, 64 };
            roof_piece(&a, &b, &c, &d, rt, xb <= xm ? sun : shade);
        }
        if (cy == r->y1) {          /* the south gable, toward the camera */
            n = 0;
            cuts[n++] = x0;
            if (xm > x0 && xm < x1) cuts[n++] = xm;
            cuts[n++] = x1;
            for (i = 0; i + 1 < n; i++) {
                int xa = cuts[i], xb = cuts[i + 1];
                int ha = doomo_roof_z(r, xa, y1), hb = doomo_roof_z(r, xb, y1);
                uint8_t ua = (uint8_t)((xa - x0) * 64 / CELL), ub = (uint8_t)((xb - x0) * 64 / CELL);
                RoofPt a = { xa, y1, top + ha, ua, (uint8_t)(64 - DOOMO_MIN(ha, 64)) };
                RoofPt b = { xb, y1, top + hb, ub, (uint8_t)(64 - DOOMO_MIN(hb, 64)) };
                RoofPt c = { xa, y1, top, ua, 64 }, d = { xb, y1, top, ub, 64 };
                roof_piece(&a, &b, &c, &d, wt, gable);
            }
        }
    }
}

static const DoomoCell s_sea = { 0, TEX_WATER, DOOMO_TEX_SKY, -2, 0, 12, CELL_WATER, 0 };

static const DoomoCell *cell_at(int cx, int cy)
{
    if (cx < 0 || cy < 0 || cx >= s_map->w || cy >= s_map->h)
        return &s_sea;
    return &s_map->cells[cy * s_map->w + cx];
}

static int floor_of(const DoomoCell *c, int cx, int cy)
{
    if (c == &s_sea)
        return -2 * DOOMO_HEIGHT_STEP;
    return world_floor(s_map, c, cx, cy);
}

/* lit corners: lt = the cell's two north corners, lb = its two south ones
 * (rows of corner_lit() computed once per frame by plat_overworld: every
 * corner is shared by four cells, and corner_lit was 20% of a frame) */
static void emit_cell(int cx, int cy, const uint32_t *lt, const uint32_t *lb)
{
    const DoomoCell *c = cell_at(cx, cy);
    int x0 = cx * CELL, y0 = cy * CELL;
    int fz = floor_of(c, cx, cy);
    uint32_t c00 = glow(c, lt[0]), c10 = glow(c, lt[1]);
    uint32_t c01 = glow(c, lb[0]), c11 = glow(c, lb[1]);
    g_r3stats.cells++;
    if (c->wall) {
        int top = block_top(c);
        const TexRef *wt = tex(c->wall);
        const DoomoCell *s = cell_at(cx, cy + 1), *e = cell_at(cx + 1, cy), *w = cell_at(cx - 1, cy);
        /* roof: a gable roof over a building (ow_roof.h), else flat */
        DoomoRoof rf;
        if (doomo_roof_at(s_map, cx, cy, &rf) >= OWROOF_GABLE_X && top == rf.eave)
            roof_cell(cx, cy, top, &rf, tex(roof_tex(c)), wt, glow(c, daylit(0x7c7c7c)));
        else
            flat(cx, cy, top, tex(roof_tex(c)), 0, col_scale(c00, 250), col_scale(c10, 250),
                 col_scale(c01, 250), col_scale(c11, 250));
        /* south face (toward the camera), then east / west when exposed */
        if (!s->wall || block_top(s) < top) {
            int base = s->wall ? block_top(s) : floor_of(s, cx, cy + 1);
            wall(x0, y0 + CELL, x0 + CELL, y0 + CELL, base < fz ? base : fz, top, wt,
                 col_scale(c01, 228), col_scale(c11, 228));
        }
        if (x0 + CELL < g_cam.px && (!e->wall || block_top(e) < top)) {
            int base = e->wall ? block_top(e) : floor_of(e, cx + 1, cy);
            wall(x0 + CELL, y0 + CELL, x0 + CELL, y0, base < fz ? base : fz, top, wt,
                 col_scale(c11, 192), col_scale(c10, 192));
        }
        if (x0 > g_cam.px && (!w->wall || block_top(w) < top)) {
            int base = w->wall ? block_top(w) : floor_of(w, cx - 1, cy);
            wall(x0, y0, x0, y0 + CELL, base < fz ? base : fz, top, wt,
                 col_scale(c00, 246), col_scale(c01, 246));
        }
        return;
    }
    flat(cx, cy, fz, tex(c->floor_tex ? c->floor_tex : TEX_GRASS),
         c->light < 13 || s_night <= 4, c00, c10, c01, c11);
    /* terrace / cliff faces down to lower neighbours */
    {
        const DoomoCell *s = cell_at(cx, cy + 1), *e = cell_at(cx + 1, cy), *w = cell_at(cx - 1, cy);
        int t = c->floor_tex ? c->floor_tex : TEX_GRASS;
        const TexRef *ct = tex(t == TEX_GRASS || t == TEX_FLOWERS ? TEX_HELL_ROCK : t);
        if (!s->wall) {
            int sz = floor_of(s, cx, cy + 1);
            if (sz < fz)
                wall(x0, y0 + CELL, x0 + CELL, y0 + CELL, sz, fz, ct,
                     col_scale(c01, 220), col_scale(c11, 220));
        }
        if (!e->wall && x0 + CELL < g_cam.px) {
            int ez = floor_of(e, cx + 1, cy);
            if (ez < fz)
                wall(x0 + CELL, y0 + CELL, x0 + CELL, y0, ez, fz, ct,
                     col_scale(c11, 190), col_scale(c10, 190));
        }
        if (!w->wall && x0 > g_cam.px) {
            int wz = floor_of(w, cx - 1, cy);
            if (wz < fz)
                wall(x0, y0, x0, y0 + CELL, wz, fz, ct, col_scale(c00, 230), col_scale(c01, 230));
        }
    }
}

static void day_colour(int d)
{
    /* noon white, warm sunrise / sunset, blue moonlit night */
    static const uint8_t k[16][3] = {
        { 52, 60, 104}, { 56, 64, 108}, { 62, 70, 112}, { 70, 76, 116},
        { 84, 82, 116}, {104, 92, 112}, {124, 104, 104}, {132, 116, 108},
        {132, 122, 114}, {132, 126, 120}, {130, 128, 124}, {130, 128, 126},
        {130, 129, 127}, {130, 130, 128}, {131, 130, 129}, {132, 132, 132} };
    if (d < 0) d = 0;
    if (d > 15) d = 15;
    s_day = (uint32_t)k[d][0] | ((uint32_t)k[d][1] << 8) | ((uint32_t)k[d][2] << 16);
    s_night = 15 - d;
}

int plat_overworld_edge_follow(void) { return 1; }

void plat_overworld(const DoomoOverworldView *v)
{
    int i, cx, ccx, ccy, row;
    int32_t ex, ey, ez, fx, fy;
    uint32_t t0 = timer_us();
    if (!v || !v->map || !v->map->w || !v->map->h ||
        v->vw < 2 || v->vw > SCR_W || v->vh < 1 || v->vh > SCR_H)
        return;
    s_map = v->map;
    s_time = v->time;
    s_tex_seen[0] = s_tex_seen[1] = 0;
    world_sync(s_map);
    r3_stats_reset();
    day_colour(v->daylight);

    /* smoothed focus; snap on big jumps (scene changes, teleports) */
    if (!s_have_cam || (v->cx - s_camx) > (4 * CELL << 16) || (s_camx - v->cx) > (4 * CELL << 16) ||
        (v->cy - s_camy) > (4 * CELL << 16) || (s_camy - v->cy) > (4 * CELL << 16)) {
        s_camx = v->cx;
        s_camy = v->cy;
        s_prevx = v->cx;
        s_prevy = v->cy;
        s_leadx = s_leady = 0;
        s_have_cam = 1;
    } else {
        /* look-ahead: lead the camera along the walking direction (about
         * 12 frames of motion, at most 1.25 cells), smoothed so starts and
         * stops glide instead of jerking */
        int32_t lim = (5 * CELL << 16) / 4;
        int32_t tx = (v->cx - s_prevx) * 12, ty = (v->cy - s_prevy) * 12;
        if (tx > lim) tx = lim;
        if (tx < -lim) tx = -lim;
        if (ty > lim) ty = lim;
        if (ty < -lim) ty = -lim;
        s_leadx += (tx - s_leadx) >> 3;
        s_leady += (ty - s_leady) >> 3;
        s_camx += ((v->cx + s_leadx) - s_camx) >> 2;
        s_camy += ((v->cy + s_leady) - s_camy) >> 2;
    }
    s_prevx = v->cx;
    s_prevy = v->cy;
    fx = s_camx; fy = s_camy;
    ccx = fx >> 22; ccy = fy >> 22;
    /* camera south of the focus, above it, looking north and down */
    {
        int fz = 0;
        if (ccx >= 0 && ccy >= 0 && ccx < s_map->w && ccy < s_map->h)
            fz = floor_of(cell_at(ccx, ccy), ccx, ccy);
        ex = fx;
        ey = fy + ((icos(-OW_PITCH) * OW_DIST) << 4);
        ez = ((fz + 8) << 16) + ((isin(-OW_PITCH) * OW_DIST) << 4);
    }
    r3_camera(ex, ey, ez, 3072, OW_PITCH, v->vx, v->vy, v->vw, v->vh,
              ((((v->vw / 2) << 12) / OW_TAN) * postfx_zoom_q8()) >> 8,   /* S1: GTE H zoom */
              40 * CELL, 40 * CELL, 0);
    if (!r3_begin())
        return;
    /* backdrop: sky colour behind everything (tilted view: horizon at top) */
    r3_sky(s_map->sky, v->time, 96 + (v->daylight * 32) / 15, 0);

    /* One light calculation per shared corner. The row spans shrink
     * southward, so the previous south edge already covers the north edge. */
    TownFootprint fp = town_footprint(g_cam.px, g_cam.py, g_cam.pz, g_town_heights,
                                      v->vw, v->vh, g_cam.H);
    {
        int half = town_row_half(&fp, fp.first_y);
        int left = (fp.x - half) >> 6, right = (fp.x + half) >> 6;
        uint32_t lit[2][right - left + 2], *top = lit[0], *bot = lit[1], *sw;
        for (cx = left; cx <= right + 1; cx++)
            top[cx - left] = corner_lit(cx, fp.first_y);
        for (row = fp.first_y; row <= fp.last_y; row++) {
            int x0, x1;
            half = town_row_half(&fp, row);
            x0 = (fp.x - half) >> 6; x1 = (fp.x + half) >> 6;
            for (cx = x0; cx <= x1 + 1; cx++)
                bot[cx - left] = corner_lit(cx, row + 1);
            for (cx = x0; cx <= x1; cx++)
                emit_cell(cx, row, top + (cx - left), bot + (cx - left));
            sw = top; top = bot; bot = sw;
        }
    }

    /* billboards: camera-facing, standing on their feet */
    for (i = 0; i < v->sprite_count; i++) {
        const DoomoBillboard *b = &v->sprites[i];
        int bx = b->x >> 22, by = b->y >> 22;
        uint32_t col;
        if (!b->img)
            continue;
        if (by < fp.first_y - 2 || by > fp.last_y + 4 || bx < ccx - 12 || bx > ccx + 12)
            continue;
        if (b->flags & BB_FULLBRIGHT)
            col = 0x808080;
        else
            col = glow(cell_at(bx, by), corner_lit(bx, by));
        {
            DoomoBillboard big = *b;
            big.scale = (uint16_t)((b->scale ? b->scale : 256) * OW_SPRITE);
            if (b->flags & BB_SHADOW) {
                int w = (b->img->w * big.scale) >> 8;
                int ground = floor_of(cell_at(bx,by),bx,by);
                r3_shadow(b->x,b->y,ground * 65536,
                          ow_contact_radius((w*3 >> 3)+2,(b->z >> 16)-ground));
            }
            r3_billboard(&big, b->x, b->y, b->z, col,
                         R3F_FACECAM | R3F_NOFOG | ((b->flags & BB_TRANSLUCENT) ? R3F_SEMI : 0));
        }
    }
    r3_end();

    /* tint overlay (vape haze over the invaded town, night...) */
    if (v->tint != TINT_NONE && v->tint < TINT_COUNT && v->tint_level > 0) {
        int lv = v->tint_level > 15 ? 15 : v->tint_level;
        static const uint8_t tint_rgb[TINT_COUNT][3] = {
            {0, 0, 0}, {200, 20, 20}, {220, 180, 40}, {40, 200, 60}, {150, 50, 210}, {0, 0, 0} };
        TILE *t = (TILE *)gfx_alloc(sizeof(TILE));
        if (t) {
            if (v->tint == TINT_NIGHT) {
                int s = lv * 6;
                gfx_tpage(getTPage(0, 2, 0, 0));
                setTile(t);
                setColor0(t, r3_rgb(s * 2, s * 2, s));
            } else {
                gfx_tpage(getTPage(0, 1, 0, 0));
                setTile(t);
                setColor0(t, r3_rgb(tint_rgb[v->tint][0] * lv / 24, tint_rgb[v->tint][1] * lv / 24,
                                    tint_rgb[v->tint][2] * lv / 24));
            }
            setSemiTrans(t, 1);
            setXY0(t, v->vx, v->vy);
            setWH(t, v->vw, v->vh);
            gfx_chain(t);
        }
    }
    g_r3stats.cpu_us = timer_us() - t0;
}

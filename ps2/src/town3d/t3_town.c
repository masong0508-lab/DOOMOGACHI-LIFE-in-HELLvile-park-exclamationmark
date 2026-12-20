/* The original game's town on the PS2 GS (see t3_town.h).
 *
 * Each frame the renderer walks the cells the shared town footprint says
 * the camera can see and writes GS triangles straight into the packet,
 * one texture at a time: terrain (subdivided so baked shadows and
 * ambient occlusion read smoothly), building walls with their facades
 * anchored at the street, gable roofs with eaves, hedges, picket fences,
 * and the forest as layered tree crowns. Props the story places as flat
 * billboards (trees, lamps, benches, the fountain) become models; every
 * other billboard (residents, the pet, markers, signs) stays the art,
 * Scale2x'd and drawn upright with the depth of the vertical plane
 * through its feet, as the indexed town did. Water reflects the sky and
 * what stands at its edge. Light follows the story clock: sun and
 * drifting cloud shadows by day, a low warm sun at dusk, moonlight, lit
 * windows and lamp pools at night; the invaded town and Hellvile keep
 * their own tint. Ambient life (birds, butterflies, falling leaves and
 * petals, chimney smoke, flags, fountain spray, sparkles, fireflies,
 * embers) is a pure function of the clock and the map: no state, no
 * allocation. */
#include <math.h>
#include <string.h>
#include "t3_int.h"
#include "doomo/ow_contact.h"
#include "doomo/palette.h"
#include "doomo/sprites.h"
#include "doomo/textures.h"
#include "doomo/town_camera.h"
#include "doomo/ow_roof.h"

#define CELL DOOMO_CELL_UNITS
#define CP 0.5298036f
#define SP 0.8481203f
static const float NEAR = 64.0f, ZK = 64.0f * 65000.0f;
#define PI2 6.2831853f

/* ---- Frame state -------------------------------------------------------- */
static const DoomoMap *map;
static const DoomoOverworldView *view;
static H3Packet *pk;
static T3Stats *st;
static unsigned clk;
static float ex, ey, ez, scx, scy, focal;
static float clip_l, clip_t, clip_r, clip_b;
static uint64_t zbuf_value;

/* Light for this frame (GS colour units: 1.0 = texel as drawn). */
static float amb[3], sun[3], tint[3], fogc[3];
static float day, dusk, night, fog_near, fog_far, fog_max, cloud_amount;
static const float sun_dir[3] = {-0.48f, 0.50f, 0.72f};  /* towards the sun: south-west, high */
static int hell;

/* ---- Map bake: corner light grid and buildings -------------------------- */
enum { GRID = 2 * DOOMO_MAP_MAX_W + 1, MAX_COMPS = 128 };
static uint8_t grid_ao[GRID * GRID], grid_sun[GRID * GRID];
static uint8_t comp_of[DOOMO_MAP_MAX_W * DOOMO_MAP_MAX_H];
typedef struct {
    uint8_t x0, y0, x1, y1, kind, tex, roof, flags, rtex;
    int16_t top;
    uint16_t seen;
} Comp;
enum { RF_FLAT, RF_GABLE_X, RF_GABLE_Y };
enum { CF_CHIMNEY = 1, CF_FLAG = 2 };
static Comp comps[MAX_COMPS];
static unsigned comp_count;
static const DoomoMapDef *baked_def;
static int baked_w, baked_h;
static uint8_t baked_wall[DOOMO_MAP_MAX_W * DOOMO_MAP_MAX_H];
static int8_t baked_top[DOOMO_MAP_MAX_W * DOOMO_MAP_MAX_H];
static unsigned check_row;
static uint16_t frame_no;

/* Prop art the story draws as billboards and the GS draws as models. */
enum { P_NONE, P_TREE, P_LAMP, P_BENCH, P_FOUNTAIN };
static const DoomoImage *prop_img[24];
static uint8_t prop_kind[24];
static unsigned prop_n;

static const DoomoCell sea_cell = {0, TEX_WATER, DOOMO_TEX_SKY, -2, 0, 12, CELL_WATER, 0};

static const DoomoCell *cell(int x, int y)
{
    return (unsigned)x < map->w && (unsigned)y < map->h ? &map->cells[y * map->w + x] : &sea_cell;
}
static int is_water(const DoomoCell *c)
{
    return !c->wall && ((c->flags & CELL_WATER) || c->floor_tex == TEX_WATER);
}
static int floor_z(const DoomoCell *c, int x, int y)
{
    return (c->flags & CELL_LIFT) && (unsigned)x < map->w && (unsigned)y < map->h
               ? map_floor_z(map, x, y) : c->floor_h * DOOMO_HEIGHT_STEP;
}
/* Walls that are not buildings: they become trees, hedges and fences. */
static int is_greenery(int wall)
{
    return wall == TEX_TREE || wall == TEX_HEDGE || wall == TEX_PICKET_FENCE;
}
static int is_building(const DoomoCell *c) { return c->wall && !is_greenery(c->wall); }
/* The indexed town's block heights, kept so collision, cameras and the
 * other ports agree on where a wall's eave is. */
static int wall_top(const DoomoCell *c)
{
    if (c->ceil_h > c->floor_h) return c->ceil_h * DOOMO_HEIGHT_STEP;
    int rise = c->wall == TEX_TREE ? 56 : (c->wall == TEX_HEDGE || c->wall == TEX_PICKET_FENCE) ? 24 : 48;
    return c->floor_h * DOOMO_HEIGHT_STEP + rise;
}
/* Where a neighbour's solid face stops: a building's eave, else ground. */
static int block_top(const DoomoCell *c, int x, int y)
{
    return is_building(c) ? wall_top(c) : floor_z(c, x, y);
}
/* What blocks the sun: buildings to the eave plus a little roof, trees
 * to their crowns, hedges and fences low. */
static int shadow_top(const DoomoCell *c)
{
    if (!c->wall) return c->floor_h * DOOMO_HEIGHT_STEP;
    if (c->wall == TEX_TREE) return c->floor_h * DOOMO_HEIGHT_STEP + 80;
    if (c->wall == TEX_HEDGE) return c->floor_h * DOOMO_HEIGHT_STEP + 24;
    if (c->wall == TEX_PICKET_FENCE) return c->floor_h * DOOMO_HEIGHT_STEP + 6;
    return wall_top(c) + 20;
}

static int cute_wall(int tex)
{
    switch (tex) {
    case TEX_PASTEL_BRICK: case TEX_WOOD_WALL: case TEX_SHOP_FRONT: case TEX_CHURCH_WALL:
    case TEX_APARTMENT_FRONT: case TEX_WORKSHOP_FRONT: case TEX_CAFE_FRONT: case TEX_CANDY_STRIPE:
    case TEX_VAPE_SHOP_FRONT: case TEX_DOOR_CUTE: case TEX_STAINED_GLASS: case TEX_WALLPAPER_HEARTS:
        return 1;
    default:
        return 0;
    }
}

static uint32_t hash(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x;
}
static float hashf(uint32_t x) { return (float)(hash(x) & 0xffff) / 65535.0f; }

static void bake_light(void)
{
    int gw = map->w * 2 + 1, gh = map->h * 2 + 1;
    const float tan_e = sun_dir[2] / sqrtf(sun_dir[0] * sun_dir[0] + sun_dir[1] * sun_dir[1]);
    for (int gy = 0; gy < gh; ++gy) for (int gx = 0; gx < gw; ++gx) {
        float px = gx * 32.0f, py = gy * 32.0f;
        int cx = (int)(px - 1) >> 6, cy = (int)(py - 1) >> 6;
        int z = 1 << 20;
        for (int k = 0; k < 4; ++k) {
            const DoomoCell *c = cell(cx + (k & 1), cy + (k >> 1));
            if (!is_building(c)) { int f = c->floor_h * DOOMO_HEIGHT_STEP; if (f < z) z = f; }
        }
        if (z == 1 << 20) z = cell(cx, cy)->floor_h * DOOMO_HEIGHT_STEP;
        float ao = 1.0f;
        for (int k = 0; k < 8; ++k) {
            static const int8_t ox[8] = {-1, 0, 1, -1, 1, -1, 0, 1}, oy[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
            float sx = px + ox[k] * 36.0f, sy = py + oy[k] * 36.0f;
            const DoomoCell *c = cell((int)floorf(sx / CELL), (int)floorf(sy / CELL));
            int rise = shadow_top(c) - z;
            if (rise > 10) ao -= rise > 40 ? 0.075f : 0.04f;
        }
        float lit = 0;
        for (int r = -1; r <= 1; r += 2) {
            float a = 0.12f * r, dx = sun_dir[0] * cosf(a) - sun_dir[1] * sinf(a), dy = sun_dir[0] * sinf(a) + sun_dir[1] * cosf(a);
            float l = sqrtf(dx * dx + dy * dy), blocked = 0;
            dx /= l; dy /= l;
            for (float s = 12; s < 240; s += 19) {
                const DoomoCell *c = cell((int)floorf((px + dx * s) / CELL), (int)floorf((py + dy * s) / CELL));
                if (shadow_top(c) > z + s * tan_e + 2) { blocked = 1; break; }
            }
            lit += blocked ? 0 : 1;
        }
        grid_ao[gy * GRID + gx] = (uint8_t)(ao < 0.5f ? 127 : ao * 255);
        grid_sun[gy * GRID + gx] = (uint8_t)(lit * 127);
    }
}

static int roof_tex(const DoomoCell *c)
{
    /* The map gives a building's roof in its floor texture (tiles, candy
     * stripes, cloud puffs); interior floors fall back to tiles. */
    switch (c->floor_tex) {
    case TEX_ROOF_TILES: case TEX_CANDY_STRIPE: case TEX_CLOUD_PUFF: case TEX_WALLPAPER_HEARTS:
    case TEX_PLAYGROUND: case TEX_METAL_FLOOR: case TEX_GRATE: case TEX_RUST_METAL: case TEX_TECH_PANEL:
        return c->floor_tex;
    default: break;
    }
    if (cute_wall(c->wall)) return TEX_ROOF_TILES;
    if (c->floor_tex && c->floor_tex != TEX_GRASS) return c->floor_tex;
    return c->wall;
}

static void bake_buildings(void)
{
    static uint16_t stack[DOOMO_MAP_MAX_W * DOOMO_MAP_MAX_H];
    memset(comp_of, 0xff, sizeof comp_of);
    comp_count = 0;
    for (int y = 0; y < map->h; ++y) for (int x = 0; x < map->w; ++x) {
        const DoomoCell *c = cell(x, y);
        if (!is_building(c) || comp_of[y * map->w + x] != 0xff || comp_count >= MAX_COMPS - 1) continue;
        Comp *k = &comps[comp_count];
        int top = wall_top(c), n = 0, filled = 0;
        *k = (Comp){(uint8_t)x, (uint8_t)y, (uint8_t)x, (uint8_t)y, 0, c->wall, 0, 0, (uint8_t)roof_tex(c), (int16_t)top, 0};
        stack[n++] = (uint16_t)(y * map->w + x);
        comp_of[y * map->w + x] = (uint8_t)comp_count;
        while (n) {
            int i = stack[--n], cx = i % map->w, cy = i / map->w;
            ++filled;
            if (cx < k->x0) k->x0 = (uint8_t)cx;
            if (cx > k->x1) k->x1 = (uint8_t)cx;
            if (cy < k->y0) k->y0 = (uint8_t)cy;
            if (cy > k->y1) k->y1 = (uint8_t)cy;
            static const int8_t dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
            for (int d = 0; d < 4; ++d) {
                int nx = cx + dx[d], ny = cy + dy[d];
                if ((unsigned)nx >= map->w || (unsigned)ny >= map->h) continue;
                const DoomoCell *m = &map->cells[ny * map->w + nx];
                if (!is_building(m) || comp_of[ny * map->w + nx] != 0xff || wall_top(m) != top) continue;
                comp_of[ny * map->w + nx] = (uint8_t)comp_count;
                stack[n++] = (uint16_t)(ny * map->w + nx);
            }
        }
        int w = k->x1 - k->x0 + 1, h = k->y1 - k->y0 + 1;
        /* The main wall material: the most common non-door wall. */
        /* One count per cell, instead of rescanning an entire block for
         * every brick. Keep the first material in scan order on ties. */
        int best = c->wall, best_n = 0;
        uint16_t counts[256] = {0};
        uint8_t order[256];
        int kinds = 0;
        for (int yy = k->y0; yy <= k->y1; ++yy) for (int xx = k->x0; xx <= k->x1; ++xx) {
            if (comp_of[yy * map->w + xx] != comp_count) continue;
            uint8_t t = cell(xx, yy)->wall;
            if (t != TEX_DOOR_CUTE && t != TEX_DOOR_HELL && !counts[t]++) order[kinds++] = t;
        }
        for (int j = 0; j < kinds; ++j) {
            int t = order[j];
            if (counts[t] > best_n) { best_n = counts[t]; best = t; }
        }
        k->tex = (uint8_t)best;
        k->roof = RF_FLAT;
        /* The roof every port gives this building (doomo/ow_roof.h): a
         * gable where the shared rule finds one over exactly this block
         * (Hellvile's shacks included); long thin runs (the Wall, rows of
         * rock), factories and fences stay flat-topped. */
        {
            DoomoRoof rf;
            if (filled == w * h && doomo_roof_at(map, x, y, &rf) >= OWROOF_GABLE_X &&
                rf.x0 == k->x0 && rf.x1 == k->x1 && rf.y0 == k->y0 && rf.y1 == k->y1)
                k->roof = rf.kind == OWROOF_GABLE_X ? RF_GABLE_X : RF_GABLE_Y;
        }
        uint32_t hs = hash((uint32_t)(x * 131 + y * 977 + comp_count));
        k->kind = (uint8_t)(hs & 3);
        if (k->roof != RF_FLAT && w * h >= 6 && (hs & 16)) k->flags |= CF_CHIMNEY;
        if (k->roof != RF_FLAT && (best == TEX_SHOP_FRONT || best == TEX_CHURCH_WALL || best == TEX_CAFE_FRONT ||
                                     ((hs & 32) && !(k->flags & CF_CHIMNEY))))
            k->flags |= CF_FLAG;
        k->seen = 0xffff;
        ++comp_count;
    }
}

static void bake(void)
{
    baked_def = map->def;
    baked_w = map->w;
    baked_h = map->h;
    for (int i = 0; i < map->w * map->h; ++i) {
        baked_wall[i] = map->cells[i].wall;
        baked_top[i] = (int8_t)(map->cells[i].wall ? map->cells[i].ceil_h : map->cells[i].floor_h);
    }
    bake_buildings();
    bake_light();
    t3_tex_new_map();
}

/* A new map, or cells that changed (a gate opened): bake again. Two rows
 * are compared each frame, so a change is seen within a second. */
static void check_map(void)
{
    if (map->def != baked_def || map->w != baked_w || map->h != baked_h) { bake(); return; }
    for (int r = 0; r < 2; ++r) {
        int y = (int)(check_row++ % map->h);
        for (int x = 0; x < map->w; ++x) {
            const DoomoCell *c = &map->cells[y * map->w + x];
            int i = y * map->w + x;
            if (baked_wall[i] != c->wall || baked_top[i] != (int8_t)(c->wall ? c->ceil_h : c->floor_h)) {
                bake();
                return;
            }
        }
    }
}

/* ---- GS state ------------------------------------------------------------ */
enum { M_OPAQUE, M_CUTOUT, M_BLEND, M_ADD, M_DARKEN, M_BLEND_Z };
static struct { const T3Tex *tex; int mode, clamp, prim, nearest, fog; } cur;

static uint64_t tex0(const T3Tex *t)
{
    return (uint64_t)t->tbp | ((uint64_t)t->tbw << 14) | ((uint64_t)t->psm << 20) |
           ((uint64_t)t->tw << 26) | ((uint64_t)t->th << 30) | ((uint64_t)1 << 34);
}

/* Bind a texture (or none) and a blend mode; open a run of primitives. */
static void bind(const T3Tex *t, int mode, int clamp, int prim)
{
    int fog = mode == M_OPAQUE || mode == M_CUTOUT || mode == M_BLEND_Z;
    int nearest = 0;
    if (pk->tag && cur.tex == t && cur.mode == mode && cur.clamp == clamp && cur.prim == prim) return;
    if (t && (t != cur.tex || clamp != cur.clamp || !pk->tag)) {
        h3_ad(pk, H3_TEX0, tex0(t));
        h3_ad(pk, H3_TEX1, nearest ? 0 : (1u << 5) | (1u << 6));
        h3_ad(pk, H3_CLAMP, clamp ? 5 : 0);
    }
    if (mode != cur.mode || !pk->tag) {
        uint64_t zb = zbuf_value;
        unsigned ate = 0, aref = 0;
        switch (mode) {
        case M_CUTOUT: ate = 1; aref = 0x40; break;
        case M_BLEND: zb |= (uint64_t)1 << 32; ate = 1; aref = 0x02; h3_ad(pk, H3_ALPHA, h3_alpha(0, 1, 0, 1, 0)); break;
        case M_BLEND_Z: ate = 1; aref = 0x02; h3_ad(pk, H3_ALPHA, h3_alpha(0, 1, 0, 1, 0)); break;
        case M_ADD: zb |= (uint64_t)1 << 32; h3_ad(pk, H3_ALPHA, h3_alpha(0, 2, 0, 1, 0)); break;
        case M_DARKEN: zb |= (uint64_t)1 << 32; h3_ad(pk, H3_ALPHA, h3_alpha(2, 1, 0, 1, 0)); break;
        default: break;
        }
        h3_ad(pk, H3_ZBUF, zb);
        h3_ad(pk, H3_TEST, h3_test(ate, 5, aref, 2));
    }
    unsigned p = (unsigned)prim | H3_IIP;
    if (t) p |= H3_TME;
    if (fog) p |= H3_FGE;
    if (mode >= M_BLEND) p |= H3_ABE;
    h3_begin(pk, p);
    cur.tex = t; cur.mode = mode; cur.clamp = clamp; cur.prim = prim; cur.nearest = nearest; cur.fog = fog;
}

/* ---- Transform, clip, emit ----------------------------------------------- */
typedef struct { float x, y, z, s, t; uint8_t c[4]; } WV;
/* A camera-space vertex; sx, sy, q are its screen position and 1/depth,
 * valid when d >= NEAR. */
typedef struct { float vx, vy, d, s, t, sx, sy, q; uint8_t c[4]; } CV;

/* The story's props are drawn by the art taller than a model of the same
 * world size would look under the steep town camera: models of props are
 * stretched upwards from their base by this factor. */
static float stretch_base, stretch_ax, stretch = 1;
static const float PROP_STRETCH = 1.7f, TREE_STRETCH = 1.7f, FOUNTAIN_STRETCH = 1.5f;
static void stretch_from(float ax, float base, float k) { stretch_ax = ax; stretch_base = base; stretch = k; }
static float guard_l, guard_r, guard_t, guard_b;

static void screen(CV *c)
{
    if (c->d < NEAR) { c->q = 0; return; }
    c->q = 1.0f / c->d;
    c->sx = scx + c->vx * focal * c->q;
    c->sy = scy + c->vy * focal * c->q;
}

static CV to_cam(const WV *w)
{
    float wz = stretch != 1 ? stretch_base + (w->z - stretch_base) * stretch : w->z;
    float y = w->y - ey, z = wz - ez;
    CV c = {w->x - ex, SP * y - CP * z, -CP * y - SP * z, w->s, w->t, 0, 0, 0, {w->c[0], w->c[1], w->c[2], w->c[3]}};
    /* Props stand upright on screen like the art they replace: undo the
     * outward lean of their verticals under the steep camera. */
    if (stretch != 1) {
        float ax = stretch_ax - ex;
        c.vx = ax * c.d / (-CP * y - SP * (stretch_base - ez)) + (c.vx - ax);
    }
    screen(&c);
    ++st->transforms;
    return c;
}

static uint8_t fog_of(float d)
{
    float f = (d - fog_near) / (fog_far - fog_near);
    f = f < 0 ? 0 : f > 1 ? 1 : f;
    return (uint8_t)(255 - f * fog_max * 255);
}

static void out(const CV *c)
{
    H3Vert o;
    o.x = c->sx; o.y = c->sy;
    o.q = c->q; o.s = c->s * c->q; o.t = c->t * c->q;
    float z = ZK * c->q;
    o.z = z > 65535 ? 65535 : (uint32_t)z;
    o.r = c->c[0]; o.g = c->c[1]; o.b = c->c[2]; o.a = c->c[3];
    o.fog = fog_of(c->d);
    h3_vert(pk, &o);
    ++st->vertices;
}

static CV lerp_cv(const CV *a, const CV *b, float t)
{
    CV r;
    r.vx = a->vx + (b->vx - a->vx) * t; r.vy = a->vy + (b->vy - a->vy) * t; r.d = a->d + (b->d - a->d) * t;
    r.s = a->s + (b->s - a->s) * t; r.t = a->t + (b->t - a->t) * t;
    for (int k = 0; k < 4; ++k) r.c[k] = (uint8_t)(a->c[k] + (b->c[k] - a->c[k]) * t);
    screen(&r);
    return r;
}
/* >= 0 inside: the near plane, then the four sides of the GS guard band. */
static float plane(const CV *c, int k)
{
    const float G = 900.0f;
    switch (k) {
    case 0: return c->d - NEAR;
    case 1: return (G + scx) * c->d / focal + c->vx;
    case 2: return (G + H3_W - scx) * c->d / focal - c->vx;
    case 3: return (G + scy) * c->d / focal + c->vy;
    default: return (G + H3_H - scy) * c->d / focal - c->vy;
    }
}

static void tri_cv(const CV *c0, const CV *c1, const CV *c2)
{
    if (c0->q > 0 && c1->q > 0 && c2->q > 0) {
        /* All in front: reject off the viewport, accept inside the guard band. */
        if ((c0->sx < clip_l && c1->sx < clip_l && c2->sx < clip_l) || (c0->sx > clip_r && c1->sx > clip_r && c2->sx > clip_r) ||
            (c0->sy < clip_t && c1->sy < clip_t && c2->sy < clip_t) || (c0->sy > clip_b && c1->sy > clip_b && c2->sy > clip_b))
            return;
        if (c0->sx > guard_l && c0->sx < guard_r && c1->sx > guard_l && c1->sx < guard_r && c2->sx > guard_l &&
            c2->sx < guard_r && c0->sy > guard_t && c0->sy < guard_b && c1->sy > guard_t && c1->sy < guard_b &&
            c2->sy > guard_t && c2->sy < guard_b) {
            out(c0); out(c1); out(c2);
            ++st->triangles;
            return;
        }
    }
    CV a[9], b[9];
    int n = 3;
    a[0] = *c0; a[1] = *c1; a[2] = *c2;
    for (int k = 0; k < 5; ++k) {
        int m = 0;
        for (int i = 0; i < n; ++i) {
            const CV *s = &a[i], *e = &a[(i + 1) % n];
            float ps = plane(s, k), pe = plane(e, k);
            if (ps >= 0) b[m++] = *s;
            if ((ps >= 0) != (pe >= 0) && m < 9) b[m++] = lerp_cv(s, e, ps / (ps - pe));
        }
        n = m;
        if (n < 3) return;
        memcpy(a, b, sizeof(CV) * (size_t)n);
    }
    ++st->clipped;
    for (int i = 1; i + 1 < n; ++i) {
        out(&a[0]); out(&a[i]); out(&a[i + 1]);
        ++st->triangles;
    }
}

static void tri(const WV *a, const WV *b, const WV *c)
{
    CV p = to_cam(a), q = to_cam(b), r = to_cam(c);
    tri_cv(&p, &q, &r);
}
static void quad(const WV *a, const WV *b, const WV *c, const WV *d)
{
    CV p = to_cam(a), q = to_cam(b), r = to_cam(c), s = to_cam(d);
    tri_cv(&p, &q, &r);
    tri_cv(&p, &r, &s);
}

/* ---- Lighting ------------------------------------------------------------- */
static uint8_t c8(float v) { v *= 128.0f; return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v + 0.5f); }

/* Drifting cloud shadow over the ground, by day: a wrapping 64x64 table
 * of soft cloud cover (built once), 24 world units a cell, sampled with
 * bilinear weights. */
static uint8_t cloud_tab[64 * 64];
static void build_clouds(void)
{
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 64; ++x) {
        float u = x * PI2 / 64, v = y * PI2 / 64;
        float n = sinf(u * 2 + 0.7f) * sinf(v * 3 + 1.3f) + 0.6f * sinf(u * 5 - v * 2 + 2.1f) + 0.3f * sinf(u * 3 + v * 7);
        float sh = n > 0.35f ? (n - 0.35f) * 1.4f : 0;
        cloud_tab[y * 64 + x] = (uint8_t)(sh > 1 ? 255 : sh * 255);
    }
}
static float cloud_shade(float x, float y)
{
    if (cloud_amount <= 0) return 1;
    float t = clk * 0.9f;
    float u = (x + t) * (1 / 24.0f) + 4096.0f, v = (y + t * 0.35f) * (1 / 24.0f) + 4096.0f;
    int iu = (int)u, iv = (int)v;
    float fu = u - iu, fv = v - iv;
    const uint8_t *r0 = &cloud_tab[(iv & 63) * 64], *r1 = &cloud_tab[((iv + 1) & 63) * 64];
    float a = r0[iu & 63] + (r0[(iu + 1) & 63] - r0[iu & 63]) * fu;
    float b = r1[iu & 63] + (r1[(iu + 1) & 63] - r1[iu & 63]) * fu;
    return 1 - (a + (b - a) * fv) * (0.32f / 255.0f) * cloud_amount;
}

/* albedo * (sky * hemisphere * ao + sun * lambert * shadow) * tint, plus
 * emission (lit glass, lamps) that ignores the time of day. */
static void light_rgb(float out_c[3], const float n[3], float ao, float vis, const float alb[3], float emit)
{
    float lam = n[0] * sun_dir[0] + n[1] * sun_dir[1] + n[2] * sun_dir[2];
    if (lam < 0) lam = 0;
    float hemi = 0.78f + 0.22f * n[2];
    for (int k = 0; k < 3; ++k)
        out_c[k] = (alb[k] * (amb[k] * hemi * ao + sun[k] * lam * vis) + emit * alb[k]) * tint[k];
}
static void lit(WV *w, const float n[3], float ao, float vis, const float alb[3], float emit, int alpha)
{
    float c[3];
    light_rgb(c, n, ao, vis, alb, emit);
    w->c[0] = c8(c[0]); w->c[1] = c8(c[1]); w->c[2] = c8(c[2]); w->c[3] = (uint8_t)alpha;
}

static const float WHITE[3] = {1, 1, 1};
static float paint_alb[3];
static const float *paint(uint8_t index)
{
    int c[3];
    t3_rgb(index, c);
    for (int k = 0; k < 3; ++k) paint_alb[k] = c[k] / 255.0f;
    return paint_alb;
}

/* Corner light at a world point on the ground (grid of 32 units). */
static void ground_light(float x, float y, float *ao, float *vis)
{
    if (x < -16 || y < -16) { *ao = 1; *vis = 1; return; }
    int gx = (int)(x * (1 / 32.0f) + 0.5f), gy = (int)(y * (1 / 32.0f) + 0.5f);
    if (gx > map->w * 2 || gy > map->h * 2) { *ao = 1; *vis = 1; return; }
    *ao = grid_ao[gy * GRID + gx] / 255.0f;
    *vis = grid_sun[gy * GRID + gx] / 255.0f;
}

/* Light a resident or sprite standing at (x,y): what the ground there gets. */
static void point_light(float x, float y, uint8_t out_c[3], int extra)
{
    float ao, vis, c[3];
    static const float up[3] = {0, 0.45f, 0.89f};
    ground_light(x, y, &ao, &vis);
    vis *= cloud_shade(x, y);
    light_rgb(c, up, 0.6f + 0.4f * ao, 0.35f + 0.65f * vis, WHITE, 0);
    /* Residents stay readable at night: never darker than a cool
     * moonlit 0.7 (the indexed town kept them about this light). */
    static const float moon[3] = {0.70f, 0.72f, 0.84f};
    for (int k = 0; k < 3; ++k) {
        float v = c[k] * 1.08f + extra * 0.05f, floor_v = moon[k] * tint[k];
        out_c[k] = c8(v > floor_v ? v : floor_v);
    }
}

/* ---- Terrain -------------------------------------------------------------- */
static int floor_tex_of(const DoomoCell *c)
{
    return c->floor_tex ? c->floor_tex : TEX_GRASS;
}

/* Flat ground faces the same sun everywhere: its sky and sun terms are
 * worked out once a frame. */
static float flat_sky[3], flat_sun[3];
static void flat_light(void)
{
    float lam = sun_dir[2] > 0 ? sun_dir[2] : 0;
    for (int k = 0; k < 3; ++k) { flat_sky[k] = amb[k] * tint[k] * 128; flat_sun[k] = sun[k] * lam * tint[k] * 128; }
}

static void ground_cell(int cx, int cy, const DoomoCell *c)
{
    float z = (float)floor_z(c, cx, cy), x0 = cx * (float)CELL, y0 = cy * (float)CELL;
    float dark = c->light && c->light < 8 ? 0.55f + 0.05f * c->light : 1.0f;
    dark *= 1.0f - 0.065f * day;
    CV v[9];
    for (int j = 0; j < 3; ++j) for (int i = 0; i < 3; ++i) {
        WV w = {x0 + i * 32.0f, y0 + j * 32.0f, z, (x0 + i * 32.0f) * (1.0f / CELL), (y0 + j * 32.0f) * (1.0f / CELL), {0, 0, 0, 128}};
        float ao, vis;
        ground_light(w.x, w.y, &ao, &vis);
        vis *= cloud_shade(w.x, w.y) * dark;
        ao *= dark;
        for (int k = 0; k < 3; ++k) {
            float l = flat_sky[k] * ao + flat_sun[k] * vis;
            w.c[k] = (uint8_t)(l > 255 ? 255 : l);
        }
        v[j * 3 + i] = to_cam(&w);
    }
    for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) {
        const CV *a = &v[j * 3 + i], *b = &v[j * 3 + i + 1], *c2 = &v[j * 3 + i + 4], *d = &v[j * 3 + i + 3];
        tri_cv(a, b, c2);
        tri_cv(a, c2, d);
    }
}

/* A vertical face from bottom to top along one cell edge. Facades are
 * anchored at the street: the bottom 64 units show the whole storefront
 * and anything above repeats the building's plain wall. */
static void wall_face(float x0, float y0, float x1, float y1, float bottom, float top, int side,
                      float shade, float vofs)
{
    if (top <= bottom) return;
    float n[3] = {side == 0 ? 0.0f : (float)side, side == 0 ? 1.0f : 0.0f, 0};
    float u0 = side == 0 ? x0 / CELL : y0 / CELL, u1 = side == 0 ? x1 / CELL : y1 / CELL;
    WV a = {x0, y0, bottom, u0, vofs + (top - bottom) / CELL, {0}}, b = {x1, y1, bottom, u1, a.t, {0}};
    WV c = {x1, y1, top, u1, vofs, {0}}, d = {x0, y0, top, u0, vofs, {0}};
    float ao_low = top - bottom > 30 ? 0.62f : 0.8f;
    lit(&a, n, ao_low * shade, shade, WHITE, 0, 128);
    lit(&b, n, ao_low * shade, shade, WHITE, 0, 128);
    lit(&c, n, shade, shade, WHITE, 0, 128);
    lit(&d, n, shade, shade, WHITE, 0, 128);
    quad(&a, &b, &c, &d);
}

/* The texture a wall face shows between two heights of the block. */
static int upper_tex(int tex, int cx, int cy)
{
    if (tex == TEX_DOOR_CUTE || tex == TEX_DOOR_HELL) {
        for (int d = 1; d <= 3; ++d) {
            const DoomoCell *w = cell(cx - d, cy), *e = cell(cx + d, cy);
            if (is_building(w) && w->wall != tex) return upper_tex(w->wall, cx - d, cy);
            if (is_building(e) && e->wall != tex) return upper_tex(e->wall, cx + d, cy);
        }
        return tex == TEX_DOOR_CUTE ? TEX_PASTEL_BRICK : TEX_RUST_METAL;
    }
    if (tex == TEX_SHOP_FRONT || tex == TEX_CAFE_FRONT || tex == TEX_WORKSHOP_FRONT) return TEX_PASTEL_BRICK;
    if (tex == TEX_VAPE_SHOP_FRONT) return TEX_WOOD_WALL;
    return tex;
}

/* Emit the faces of one cell that use texture `tex`. */
static void cell_faces(int cx, int cy, int tex, int pass_upper)
{
    const DoomoCell *c = cell(cx, cy);
    float x0 = cx * (float)CELL, y0 = cy * (float)CELL, x1 = x0 + CELL, y1 = y0 + CELL;
    int building = is_building(c);
    int top = building ? wall_top(c) : floor_z(c, cx, cy);
    int base = floor_z(c, cx, cy);
    int ftex = building ? c->wall : floor_tex_of(c);
    if (!building && (ftex == TEX_GRASS || ftex == TEX_FLOWERS)) ftex = TEX_HELL_ROCK;
    if (!building && is_water(c)) return;
    float dark = c->light && c->light < 8 ? 0.6f + 0.05f * c->light : 1.0f;
    int utex = building ? upper_tex(c->wall, cx, cy) : ftex;
    for (int side = 0; side < 3; ++side) {
        const DoomoCell *nb;
        int nx = cx, ny = cy;
        if (side == 0) ny = cy + 1;
        else if (side == 1) { if (x1 >= ex) continue; nx = cx + 1; }
        else { if (x0 <= ex) continue; nx = cx - 1; }
        nb = cell(nx, ny);
        int bottom = block_top(nb, nx, ny);
        if (is_water(nb)) bottom = floor_z(nb, nx, ny) - 6;
        if (bottom >= top) continue;
        int sgn = side == 0 ? 0 : side == 1 ? 1 : -1;
        float fx0 = side == 1 ? x1 : x0, fy0 = side == 0 ? y1 : y0;
        float fx1 = side == 0 ? x1 : fx0, fy1 = side == 0 ? y1 : y1;
        float shade = (side == 0 ? 0.92f : side == 1 ? 0.8f : 1.0f) * dark;
        if (!building) {
            if (tex == ftex && !pass_upper) wall_face(fx0, fy0, fx1, fy1, (float)bottom, (float)top, sgn, shade, 0);
            continue;
        }
        /* Lower storey: the facade art fitted to the street floor. */
        float split = (float)base + 64;
        if (split > top) split = (float)top;
        float lo = (float)(bottom > base ? bottom : base);
        if (!pass_upper && tex == c->wall && lo < split) {
            float h = split - (float)base, v0 = (lo - (float)base) / h;
            /* v runs top (0) to street (1) across the 64-unit storey */
            float vt = 0, vb = 1 - v0 * 1.0f;
            (void)vb;
            if (split - (float)base < 64) {
                /* a low block: fit the whole art */
                WV a = {fx0, fy0, lo, side == 0 ? fx0 / CELL : fy0 / CELL, 1 - v0, {0}};
                WV b = {fx1, fy1, lo, side == 0 ? fx1 / CELL : fy1 / CELL, 1 - v0, {0}};
                WV cc = {fx1, fy1, split, b.s, vt, {0}}, d = {fx0, fy0, split, a.s, vt, {0}};
                float n[3] = {(float)sgn, sgn ? 0.0f : 1.0f, 0};
                lit(&a, n, 0.7f * shade, shade, WHITE, 0, 128); lit(&b, n, 0.7f * shade, shade, WHITE, 0, 128);
                lit(&cc, n, shade, shade, WHITE, 0, 128); lit(&d, n, shade, shade, WHITE, 0, 128);
                quad(&a, &b, &cc, &d);
            } else {
                wall_face(fx0, fy0, fx1, fy1, lo, split, sgn, shade, ((float)base + 64 - split) / CELL);
            }
        }
        if (pass_upper && tex == utex && split < top) {
            float lo2 = split > bottom ? split : (float)bottom;
            wall_face(fx0, fy0, fx1, fy1, lo2, (float)top, sgn, shade, 0);
        }
    }
}

/* Night glow of the lit glass on a facade cell's street storey. */
static void glow_faces(int cx, int cy)
{
    const DoomoCell *c = cell(cx, cy);
    if (!is_building(c)) return;
    float x0 = cx * (float)CELL, y0 = cy * (float)CELL, x1 = x0 + CELL, y1 = y0 + CELL;
    int base = floor_z(c, cx, cy), top = wall_top(c);
    float split = base + 64 < top ? (float)base + 64 : (float)top;
    float g = night * 0.95f + dusk * 0.35f;
    uint8_t k = c8(g * (hell ? 0.8f : 1.0f));
    for (int side = 0; side < 3; ++side) {
        int nx = cx, ny = cy;
        if (side == 0) ny = cy + 1;
        else if (side == 1) { if (x1 >= ex) continue; nx = cx + 1; }
        else { if (x0 <= ex) continue; nx = cx - 1; }
        const DoomoCell *nb = cell(nx, ny);
        if (is_building(nb)) continue;
        float fx0 = side == 1 ? x1 : x0, fy0 = side == 0 ? y1 : y0;
        float fx1 = side == 0 ? x1 : fx0, fy1 = y1;
        float s0 = side == 0 ? fx0 / CELL : fy0 / CELL, s1 = side == 0 ? fx1 / CELL : fy1 / CELL;
        float vt = split - base < 64 ? 0 : 0;
        WV a = {fx0, fy0, (float)base, s0, 1, {k, k, k, 128}}, b = {fx1, fy1, (float)base, s1, 1, {k, k, k, 128}};
        WV cc = {fx1, fy1, split, s1, vt, {k, k, k, 128}}, d = {fx0, fy0, split, s0, vt, {k, k, k, 128}};
        if (side == 0) { a.y = b.y = cc.y = d.y = y1 + 0.6f; }
        else { float o = side == 1 ? 0.6f : -0.6f; a.x += o; b.x += o; cc.x += o; d.x += o; }
        quad(&a, &b, &cc, &d);
        /* Apartments light their upper windows too. */
        if (c->wall == TEX_APARTMENT_FRONT && split < top) {
            WV e = a, f = b, h = cc, i = d;
            e.z = f.z = split; h.z = i.z = (float)top;
            e.t = f.t = (top - split) / CELL; h.t = i.t = 0;
            quad(&e, &f, &h, &i);
        }
    }
}

/* ---- Roofs ---------------------------------------------------------------- */
static const float roof_tints[4][3] = {{1, 1, 1}, {0.86f, 0.94f, 1.12f}, {1.06f, 0.92f, 0.82f}, {0.92f, 1.06f, 0.96f}};

static void roof_quad(WV *p, const float n[3], const float alb[3], int k)
{
    float c[3];
    for (int i = 0; i < k; ++i) {
        float ao, vis;
        ground_light(p[i].x, p[i].y, &ao, &vis);
        light_rgb(c, n, 1.0f, cloud_shade(p[i].x, p[i].y), alb, 0);
        p[i].c[0] = c8(c[0]); p[i].c[1] = c8(c[1]); p[i].c[2] = c8(c[2]); p[i].c[3] = 128;
    }
    if (k == 4) quad(&p[0], &p[1], &p[2], &p[3]);
    else tri(&p[0], &p[1], &p[2]);
}

/* Gable roof over a rectangular building: tiles on the slopes, the wall
 * art in the gable ends, eaves that overhang the walls. */
static void gable_roof(const Comp *k, int pass_tex, int wall_pass)
{
    float X0 = k->x0 * (float)CELL, X1 = (k->x1 + 1) * (float)CELL;
    float Y0 = k->y0 * (float)CELL, Y1 = (k->y1 + 1) * (float)CELL;
    float top = k->top, o = 9;
    int along_x = k->roof == RF_GABLE_X;
    float half = along_x ? (Y1 - Y0) / 2 : (X1 - X0) / 2;
    float rise = half * 0.6f;
    if (rise > 44) rise = 44;
    float slope = rise / half, ze = top - o * slope, zr = top + rise;
    const float *alb = roof_tints[k->kind];
    if (pass_tex == k->rtex && !wall_pass) {
        float sl = sqrtf(half * half + rise * rise) + o * sqrtf(1 + slope * slope);
        if (along_x) {
            float Ym = (Y0 + Y1) / 2, nz = half / sqrtf(half * half + rise * rise), ny = rise / sqrtf(half * half + rise * rise);
            float ns[3] = {0, ny, nz}, nn[3] = {0, -ny, nz};
            WV s[4] = {{X0 - o, Y1 + o, ze, (X0 - o) / CELL, sl / CELL, {0}}, {X1 + o, Y1 + o, ze, (X1 + o) / CELL, sl / CELL, {0}},
                       {X1 + o, Ym, zr, (X1 + o) / CELL, 0, {0}}, {X0 - o, Ym, zr, (X0 - o) / CELL, 0, {0}}};
            roof_quad(s, ns, alb, 4);
            WV n[4] = {{X0 - o, Y0 - o, ze, (X0 - o) / CELL, sl / CELL, {0}}, {X1 + o, Y0 - o, ze, (X1 + o) / CELL, sl / CELL, {0}},
                       {X1 + o, Ym, zr, (X1 + o) / CELL, 0, {0}}, {X0 - o, Ym, zr, (X0 - o) / CELL, 0, {0}}};
            roof_quad(n, nn, alb, 4);
        } else {
            float Xm = (X0 + X1) / 2, nz = half / sqrtf(half * half + rise * rise), nx = rise / sqrtf(half * half + rise * rise);
            float nw[3] = {-nx, 0, nz}, ne[3] = {nx, 0, nz};
            WV w[4] = {{X0 - o, Y0 - o, ze, (Y0 - o) / CELL, sl / CELL, {0}}, {X0 - o, Y1 + o, ze, (Y1 + o) / CELL, sl / CELL, {0}},
                       {Xm, Y1 + o, zr, (Y1 + o) / CELL, 0, {0}}, {Xm, Y0 - o, zr, (Y0 - o) / CELL, 0, {0}}};
            roof_quad(w, nw, alb, 4);
            WV e[4] = {{X1 + o, Y0 - o, ze, (Y0 - o) / CELL, sl / CELL, {0}}, {X1 + o, Y1 + o, ze, (Y1 + o) / CELL, sl / CELL, {0}},
                       {Xm, Y1 + o, zr, (Y1 + o) / CELL, 0, {0}}, {Xm, Y0 - o, zr, (Y0 - o) / CELL, 0, {0}}};
            roof_quad(e, ne, alb, 4);
        }
        return;
    }
    if (!wall_pass) return;
    /* Gable ends in the plain wall art, facing the camera only. */
    int gtex = upper_tex(k->tex, k->x0, k->y1);
    if (pass_tex != gtex) return;
    if (along_x) {
        float Ym = (Y0 + Y1) / 2;
        if (X0 > ex) {
            float n[3] = {-1, 0, 0};
            WV t3[3] = {{X0, Y0, top, Y0 / CELL, rise / CELL, {0}}, {X0, Y1, top, Y1 / CELL, rise / CELL, {0}},
                        {X0, Ym, zr, Ym / CELL, 0, {0}}};
            roof_quad(t3, n, WHITE, 3);
        }
        if (X1 < ex) {
            float n[3] = {1, 0, 0};
            WV t3[3] = {{X1, Y0, top, Y0 / CELL, rise / CELL, {0}}, {X1, Y1, top, Y1 / CELL, rise / CELL, {0}},
                        {X1, Ym, zr, Ym / CELL, 0, {0}}};
            for (int i = 0; i < 3; ++i) t3[i].c[3] = 128;
            roof_quad(t3, n, WHITE, 3);
        }
    } else {
        float Xm = (X0 + X1) / 2, n[3] = {0, 1, 0};
        WV t3[3] = {{X0, Y1, top, X0 / CELL, rise / CELL, {0}}, {X1, Y1, top, X1 / CELL, rise / CELL, {0}},
                    {Xm, Y1, zr, Xm / CELL, 0, {0}}};
        roof_quad(t3, n, WHITE, 3);
    }
}

/* A flat roof cell: the roof material, with a lip where the building ends. */
static void flat_roof(int cx, int cy, const DoomoCell *c)
{
    float x0 = cx * (float)CELL, y0 = cy * (float)CELL, z = (float)wall_top(c);
    static const float up[3] = {0, 0, 1};
    WV p[4] = {{x0, y0, z, x0 / CELL, y0 / CELL, {0}}, {x0 + CELL, y0, z, (x0 + CELL) / CELL, y0 / CELL, {0}},
               {x0 + CELL, y0 + CELL, z, (x0 + CELL) / CELL, (y0 + CELL) / CELL, {0}}, {x0, y0 + CELL, z, x0 / CELL, (y0 + CELL) / CELL, {0}}};
    for (int i = 0; i < 4; ++i) {
        float ao = 0.9f;
        lit(&p[i], up, ao, cloud_shade(p[i].x, p[i].y), WHITE, 0, 128);
    }
    quad(&p[0], &p[1], &p[2], &p[3]);
}

/* ---- Greenery ------------------------------------------------------------- */
/* A lumpy crown: a fan from the top and two rings, wobbling in the wind.
 * Seen from the town camera the underside never shows. */
static void crown(float x, float y, float z, float r, float h, uint32_t seed, float sway_amp, float base_z,
                  const float alb[3])
{
    enum { SEG = 7 };
    static const float ring_z[3] = {1.0f, 0.62f, -0.15f}, ring_r[3] = {0.0f, 0.82f, 1.0f};
    float phase = hashf(seed) * PI2, t = clk * 0.055f + phase;
    float sx = sinf(t) * sway_amp + sinf(t * 2.3f) * sway_amp * 0.3f, sy = cosf(t * 0.7f) * sway_amp * 0.4f;
    WV ring[3][SEG + 1];
    for (int r_i = 0; r_i < 3; ++r_i) for (int i = 0; i <= SEG; ++i) {
        int ii = i % SEG;
        float a = PI2 * ii / SEG + (r_i & 1) * 0.45f;
        float wob = 1 + (hashf(seed * 31 + (uint32_t)(r_i * 17 + ii)) - 0.5f) * 0.28f;
        float rr = r * ring_r[r_i] * wob, zz = z + h * ring_z[r_i];
        float k = (zz - base_z) / (z + h - base_z + 1);
        k = k < 0 ? 0 : k * k;
        WV *w = &ring[r_i][i];
        w->x = x + cosf(a) * rr + sx * k;
        w->y = y + sinf(a) * rr * 0.92f + sy * k;
        w->z = zz;
        w->s = (w->x + 0.5f * zz) / 46.0f + (float)(seed & 3) * 0.25f;
        w->t = (w->y - 0.8f * zz) / 46.0f;
        float nx = cosf(a) * ring_r[r_i], ny = sinf(a) * ring_r[r_i], nz = ring_z[r_i] + 0.35f;
        float l = sqrtf(nx * nx + ny * ny + nz * nz), n[3] = {nx / l, ny / l, nz / l};
        float ao = 0.72f + 0.28f * (ring_z[r_i] + 0.15f) / 1.15f, vis = cloud_shade(w->x, w->y);
        float bright[3] = {alb[0] * 1.18f, alb[1] * 1.18f, alb[2] * 1.12f};
        lit(w, n, ao, vis, bright, 0, 128);
    }
    for (int i = 0; i < SEG; ++i) {
        tri(&ring[0][i], &ring[1][i], &ring[1][i + 1]);
        quad(&ring[1][i], &ring[2][i], &ring[2][i + 1], &ring[1][i + 1]);
    }
}

static void trunk(float x, float y, float z0, float z1, float r0, float r1, int sides)
{
    float alb[3] = {0.78f, 0.62f, 0.52f};
    for (int i = 0; i < sides; ++i) {
        float a0 = PI2 * i / sides + 0.3f, a1 = PI2 * (i + 1) / sides + 0.3f, am = (a0 + a1) / 2;
        float n[3] = {cosf(am), sinf(am), 0};
        if (n[1] < -0.3f) continue;  /* faces away from the camera */
        WV p[4] = {{x + cosf(a0) * r0, y + sinf(a0) * r0, z0, (float)i / sides, 1, {0}},
                   {x + cosf(a1) * r0, y + sinf(a1) * r0, z0, (float)(i + 1) / sides, 1, {0}},
                   {x + cosf(a1) * r1, y + sinf(a1) * r1, z1, (float)(i + 1) / sides, 0, {0}},
                   {x + cosf(a0) * r1, y + sinf(a0) * r1, z1, (float)i / sides, 0, {0}}};
        lit(&p[0], n, 0.55f, 0.5f, alb, 0, 128); lit(&p[1], n, 0.55f, 0.5f, alb, 0, 128);
        lit(&p[2], n, 0.8f, 0.8f, alb, 0, 128); lit(&p[3], n, 0.8f, 0.8f, alb, 0, 128);
        quad(&p[0], &p[1], &p[2], &p[3]);
    }
}

static const float leaf_tint[4][3] = {{0.95f, 1, 0.95f}, {0.88f, 1.02f, 0.92f}, {1.0f, 1.0f, 0.86f}, {0.86f, 0.98f, 1.02f}};

static void forest_cell(int cx, int cy, const DoomoCell *c)
{
    uint32_t h = hash((uint32_t)(cx * 7919 + cy * 104729));
    float x = cx * (float)CELL + 32 + (hashf(h) - 0.5f) * 18, y = cy * (float)CELL + 32 + (hashf(h >> 3) - 0.5f) * 14;
    float z = (float)floor_z(c, cx, cy);
    const float *alb = leaf_tint[h & 3];
    crown(x, y, z + 30 + (h >> 5 & 7), 40 + (h >> 9 & 7), 34, h, 2.2f, z, alb);
    if (h & 0x400) crown(x + (hashf(h >> 11) - 0.5f) * 20, y - 6, z + 62, 26, 22, h ^ 0x55, 2.8f, z, alb);
}

/* The story's tree: a short trunk under a broad, lumpy round crown of
 * four lobes, as wide as its art. */
static void tree_prop(float x, float y, float z, uint32_t seed)
{
    const float *alb = leaf_tint[seed & 3];
    crown(x, y - 14, z + 60, 44, 28, seed, 2.0f, z, alb);
    crown(x - 27, y - 8, z + 54, 26, 22, seed * 3 + 1, 2.2f, z, alb);
    crown(x + 27, y - 10, z + 56, 26, 22, seed * 5 + 3, 2.2f, z, alb);
    crown(x - 4, y - 18, z + 82, 30, 18, seed * 7 + 2, 2.6f, z, alb);
}

/* A hedge: a box with a softened top, open where it joins the next one. */
static void hedge_cell(int cx, int cy, const DoomoCell *c)
{
    float z = (float)floor_z(c, cx, cy), h = 26;
    int w_join = cell(cx - 1, cy)->wall == TEX_HEDGE, e_join = cell(cx + 1, cy)->wall == TEX_HEDGE;
    int n_join = cell(cx, cy - 1)->wall == TEX_HEDGE, s_join = cell(cx, cy + 1)->wall == TEX_HEDGE;
    float x0 = cx * (float)CELL + (w_join ? 0 : 6), x1 = (cx + 1) * (float)CELL - (e_join ? 0 : 6);
    float y0 = cy * (float)CELL + (n_join ? 0 : 10), y1 = (cy + 1) * (float)CELL - (s_join ? 0 : 10);
    float b = 7;  /* bevel */
    float up[3] = {0, 0, 1}, sn[3] = {0, 0.7f, 0.7f}, s[3] = {0, 1, 0}, wn[3] = {-1, 0, 0}, en[3] = {1, 0, 0};
    WV top[4] = {{x0 + (w_join ? 0 : b), y0, z + h, x0 / 40, y0 / 40, {0}}, {x1 - (e_join ? 0 : b), y0, z + h, x1 / 40, y0 / 40, {0}},
                 {x1 - (e_join ? 0 : b), y1 - (s_join ? 0 : b), z + h, x1 / 40, y1 / 40, {0}}, {x0 + (w_join ? 0 : b), y1 - (s_join ? 0 : b), z + h, x0 / 40, y1 / 40, {0}}};
    for (int i = 0; i < 4; ++i) lit(&top[i], up, 1, cloud_shade(top[i].x, top[i].y), WHITE, 0, 128);
    quad(&top[0], &top[1], &top[2], &top[3]);
    if (!s_join) {
        WV f[4] = {{x0 + (w_join ? 0 : b), y1 - b, z + h, x0 / 40, 0, {0}}, {x1 - (e_join ? 0 : b), y1 - b, z + h, x1 / 40, 0, {0}},
                   {x1, y1, z + h - b, x1 / 40, b / 40, {0}}, {x0, y1, z + h - b, x0 / 40, b / 40, {0}}};
        for (int i = 0; i < 4; ++i) lit(&f[i], sn, 0.95f, 0.9f, WHITE, 0, 128);
        quad(&f[0], &f[1], &f[2], &f[3]);
        WV g[4] = {{x0, y1, z + h - b, x0 / 40, b / 40, {0}}, {x1, y1, z + h - b, x1 / 40, b / 40, {0}},
                   {x1, y1, z, x1 / 40, h / 40, {0}}, {x0, y1, z, x0 / 40, h / 40, {0}}};
        lit(&g[0], s, 0.9f, 0.9f, WHITE, 0, 128); lit(&g[1], s, 0.9f, 0.9f, WHITE, 0, 128);
        lit(&g[2], s, 0.5f, 0.6f, WHITE, 0, 128); lit(&g[3], s, 0.5f, 0.6f, WHITE, 0, 128);
        quad(&g[0], &g[1], &g[2], &g[3]);
    }
    if (!w_join && x0 > ex) {
        WV f[4] = {{x0, y0, z + h - b, y0 / 40, 0, {0}}, {x0, y1, z + h - b, y1 / 40, 0, {0}},
                   {x0, y1, z, y1 / 40, h / 40, {0}}, {x0, y0, z, y0 / 40, h / 40, {0}}};
        for (int i = 0; i < 4; ++i) lit(&f[i], wn, i < 2 ? 0.95f : 0.5f, 0.8f, WHITE, 0, 128);
        quad(&f[0], &f[1], &f[2], &f[3]);
        WV t2[4] = {{x0 + b, y0, z + h, y0 / 40, 0, {0}}, {x0 + b, y1 - (s_join ? 0 : b), z + h, y1 / 40, 0, {0}},
                    {x0, y1, z + h - b, y1 / 40, b / 40, {0}}, {x0, y0, z + h - b, y0 / 40, b / 40, {0}}};
        for (int i = 0; i < 4; ++i) lit(&t2[i], up, 0.95f, 0.9f, WHITE, 0, 128);
        quad(&t2[0], &t2[1], &t2[2], &t2[3]);
    }
    if (!e_join && x1 < ex) {
        WV f[4] = {{x1, y0, z + h - b, y0 / 40, 0, {0}}, {x1, y1, z + h - b, y1 / 40, 0, {0}},
                   {x1, y1, z, y1 / 40, h / 40, {0}}, {x1, y0, z, y0 / 40, h / 40, {0}}};
        for (int i = 0; i < 4; ++i) lit(&f[i], en, i < 2 ? 0.9f : 0.45f, 0.6f, WHITE, 0, 128);
        quad(&f[0], &f[1], &f[2], &f[3]);
        WV t2[4] = {{x1 - b, y0, z + h, y0 / 40, 0, {0}}, {x1 - b, y1 - (s_join ? 0 : b), z + h, y1 / 40, 0, {0}},
                    {x1, y1, z + h - b, y1 / 40, b / 40, {0}}, {x1, y0, z + h - b, y0 / 40, b / 40, {0}}};
        for (int i = 0; i < 4; ++i) lit(&t2[i], up, 0.9f, 0.85f, WHITE, 0, 128);
        quad(&t2[0], &t2[1], &t2[2], &t2[3]);
    }
}

/* A picket fence panel through the cell, along each direction it joins. */
static void fence_cell(int cx, int cy, const DoomoCell *c)
{
    const T3Rect *r = &t3_fx_rect[FX_FENCE];
    float z = (float)floor_z(c, cx, cy), h = 30, mx = cx * (float)CELL + 32, my = cy * (float)CELL + 32;
    int we = cell(cx - 1, cy)->wall == TEX_PICKET_FENCE || cell(cx + 1, cy)->wall == TEX_PICKET_FENCE;
    int ns = cell(cx, cy - 1)->wall == TEX_PICKET_FENCE || cell(cx, cy + 1)->wall == TEX_PICKET_FENCE;
    float s0 = r->x / 128.0f, s1 = (r->x + r->w) / 128.0f, t0 = r->y / 128.0f, t1 = (r->y + r->h) / 128.0f;
    if (we || !ns) {
        float x0 = cell(cx - 1, cy)->wall == TEX_PICKET_FENCE ? cx * (float)CELL : mx - 8;
        float x1 = cell(cx + 1, cy)->wall == TEX_PICKET_FENCE ? (cx + 1) * (float)CELL : mx + 8;
        float n[3] = {0, 1, 0};
        WV p[4] = {{x0, my, z, s0, t1, {0}}, {x1, my, z, s0 + (s1 - s0) * (x1 - x0) / CELL, t1, {0}},
                   {x1, my, z + h, s0 + (s1 - s0) * (x1 - x0) / CELL, t0, {0}}, {x0, my, z + h, s0, t0, {0}}};
        for (int i = 0; i < 4; ++i) lit(&p[i], n, i < 2 ? 0.75f : 1, 0.9f, WHITE, 0, 128);
        quad(&p[0], &p[1], &p[2], &p[3]);
    }
    if (ns) {
        float y0 = cell(cx, cy - 1)->wall == TEX_PICKET_FENCE ? cy * (float)CELL : my - 8;
        float y1 = cell(cx, cy + 1)->wall == TEX_PICKET_FENCE ? (cy + 1) * (float)CELL : my + 8;
        float n[3] = {mx > ex ? -1.0f : 1.0f, 0, 0};
        WV p[4] = {{mx, y0, z, s0, t1, {0}}, {mx, y1, z, s0 + (s1 - s0) * (y1 - y0) / CELL, t1, {0}},
                   {mx, y1, z + h, s0 + (s1 - s0) * (y1 - y0) / CELL, t0, {0}}, {mx, y0, z + h, s0, t0, {0}}};
        for (int i = 0; i < 4; ++i) lit(&p[i], n, i < 2 ? 0.75f : 1, 0.8f, WHITE, 0, 128);
        quad(&p[0], &p[1], &p[2], &p[3]);
    }
}

/* ---- Visible cells ------------------------------------------------------- */
enum { MAX_VIS = 900 };
static int16_t vis_x[MAX_VIS], vis_y[MAX_VIS];
static unsigned vis_n;

static TownHeightRange heights(void)
{
    static const DoomoMap *last;
    static const DoomoMapDef *def;
    static TownHeightRange z;
    if (map != last || map->def != def) {
        last = map; def = map->def;
        z = (TownHeightRange){-2 * DOOMO_HEIGHT_STEP, 0};
        for (int i = 0; i < map->w * map->h; ++i) town_include_cell(&z, &map->cells[i]);
        z.high += 60;  /* roofs and crowns rise above the eaves */
    }
    return z;
}

static void visible_cells(int vw, int vh)
{
    TownFootprint f = town_footprint((int)ex, (int)ey, (int)ez, heights(), vw, vh, (int)(focal / T3_SCALE));
    vis_n = 0;
    for (int row = f.first_y - 1; row <= f.last_y + 2 && vis_n < MAX_VIS; ++row) {
        int half = town_row_half(&f, row) + 40;
        for (int x = (f.x - half) >> 6; x <= (f.x + half) >> 6 && vis_n < MAX_VIS; ++x) {
            vis_x[vis_n] = (int16_t)x;
            vis_y[vis_n] = (int16_t)row;
            ++vis_n;
        }
    }
    st->cells = vis_n;
}

/* ---- Water ---------------------------------------------------------------- */
static float water_z(const DoomoCell *c, int x, int y) { return (float)floor_z(c, x, y) - 2; }

/* The water surface: the art, darkened with depth and brightened towards
 * the far edge where it reflects more sky; translucent so the mirrored
 * shore shows through. */
static void water_cell(int cx, int cy, const DoomoCell *c, float alpha)
{
    float z = water_z(c, cx, cy), x0 = cx * (float)CELL, y0 = cy * (float)CELL;
    float drift = clk * 0.004f;
    WV w[4];
    for (int k = 0; k < 4; ++k) {
        float x = x0 + ((k == 1 || k == 2) ? CELL : 0), y = y0 + (k >= 2 ? CELL : 0);
        CV probe;
        w[k] = (WV){x, y, z, x / CELL + drift, y / CELL + drift * 0.6f, {0}};
        probe = to_cam(&w[k]);
        float far_k = (probe.d - 700) / 400;
        far_k = far_k < 0 ? 0 : far_k > 1 ? 1 : far_k;
        float sky_c[3] = {0.72f + 0.25f * far_k, 0.86f + 0.15f * far_k, 1.0f + 0.1f * far_k};
        static const float up[3] = {0, 0, 1};
        float ao, vis;
        ground_light(x, y, &ao, &vis);
        lit(&w[k], up, 0.9f, vis * cloud_shade(x, y), sky_c, 0, (int)(128 * alpha * (0.86f + 0.14f * far_k)));
    }
    quad(&w[0], &w[1], &w[2], &w[3]);
}

/* Drifting cloud reflections: the sky is at infinity, so they slide
 * against the shore as the camera moves (parallax). */
static void water_sky(int cx, int cy, const DoomoCell *c)
{
    float z = water_z(c, cx, cy) + 0.5f, x0 = cx * (float)CELL, y0 = cy * (float)CELL;
    float k = (day * 0.55f + dusk * 0.45f) * (1 - night);
    if (k <= 0.02f) return;
    float u0 = clk * 0.0007f - ex * 0.0011f, v0 = -ey * 0.0006f;
    uint8_t r = c8(k * (0.9f + dusk * 0.2f) * tint[0]), g = c8(k * (0.9f - dusk * 0.15f) * tint[1]), b = c8(k * 0.95f * tint[2]);
    WV w[4];
    for (int i = 0; i < 4; ++i) {
        float x = x0 + ((i == 1 || i == 2) ? CELL : 0), y = y0 + (i >= 2 ? CELL : 0);
        w[i] = (WV){x, y, z, x / 420.0f + u0, y / 300.0f + v0, {r, g, b, 70}};
    }
    quad(&w[0], &w[1], &w[2], &w[3]);
}

/* ---- Billboards and models ---------------------------------------------- */
static int prop_of(const DoomoImage *img)
{
    for (unsigned i = 0; i < prop_n; ++i) if (prop_img[i] == img) return prop_kind[i];
    return P_NONE;
}

static void sprite_screen(const DoomoBillboard *b, int mirror_z, int *ok, float out_v[4][3], float uv[4],
                          const T3Tex **tex, float *ground_out)
{
    const DoomoImage *im = b->img;
    *ok = 0;
    if (!im || !im->pix || !im->w || !im->h) return;
    float x = b->x / 65536.0f, y = b->y / 65536.0f, z = b->z / 65536.0f;
    int cx = (b->x >> 16) >> 6, cy = (b->y >> 16) >> 6;
    const DoomoCell *c = cell(cx, cy);
    float ground = (float)floor_z(c, cx, cy);
    *ground_out = ground;
    float scale = 3.0f * (b->scale ? b->scale : 256) / 256.0f;
    WV fw = {x, y, z < ground ? z : ground, 0, 0, {0}};
    if (mirror_z) fw.z = 2 * water_z(cell(cx, cy + 1), cx, cy + 1) - fw.z;
    CV p = to_cam(&fw);
    if (p.d < NEAR || y >= ey) return;
    float ratio = focal / p.d;
    float fx = scx + p.vx * ratio, fy = scy + p.vy * ratio;
    if (z > ground) fy += (mirror_z ? 1 : -1) * (z - ground) * 0.75f * ratio;
    float width = im->w * scale * ratio, height = im->h * scale * ratio;
    float left = fx - width * 0.5f;
    float top = mirror_z ? fy : fy - height, bottom = mirror_z ? fy + height : fy;
    if (left > clip_r || left + width < clip_l || top > clip_b || bottom < clip_t) return;
    /* Depth of the vertical plane through the feet, per screen row. */
    float rz[2];
    for (int k = 0; k < 2; ++k) {
        float sy = k ? bottom : top, a = (sy - scy) / focal, ry = -CP + SP * a;
        float d = ry < -1e-4f ? (y - ey) / ry : 1e6f;
        if (d < NEAR) d = NEAR;
        rz[k] = ZK / d;
    }
    *tex = t3_sprite_tex(im, uv);
    if (!*tex) return;
    if (b->flags & BB_FLIPX) { float s = uv[0]; uv[0] = uv[2]; uv[2] = s; }
    if (mirror_z) { float s = uv[1]; uv[1] = uv[3]; uv[3] = s; }
    out_v[0][0] = left; out_v[0][1] = top; out_v[0][2] = rz[0];
    out_v[1][0] = left + width; out_v[1][1] = bottom; out_v[1][2] = rz[1];
    out_v[2][0] = fog_of(p.d);
    *ok = 1;
}

static void emit_screen_quad(float l, float t, float r, float b, float zt, float zb, const float uv[4],
                             const uint8_t col[4], uint8_t fog)
{
    H3Vert v[4];
    float s0 = uv[0] / 512.0f, t0 = uv[1] / 512.0f, s1 = uv[2] / 512.0f, t1 = uv[3] / 512.0f;
    v[0] = (H3Vert){l, t, s0, t0, 1, (uint32_t)zt, col[0], col[1], col[2], col[3], fog};
    v[1] = (H3Vert){r, t, s1, t0, 1, (uint32_t)zt, col[0], col[1], col[2], col[3], fog};
    v[2] = (H3Vert){r, b, s1, t1, 1, (uint32_t)zb, col[0], col[1], col[2], col[3], fog};
    v[3] = (H3Vert){l, b, s0, t1, 1, (uint32_t)zb, col[0], col[1], col[2], col[3], fog};
    h3_vert(pk, &v[0]); h3_vert(pk, &v[1]); h3_vert(pk, &v[2]);
    h3_vert(pk, &v[0]); h3_vert(pk, &v[2]); h3_vert(pk, &v[3]);
    st->vertices += 6;
    st->triangles += 2;
}

static void draw_billboard(const DoomoBillboard *b, int translucent_pass, int mirror)
{
    int ok;
    float v[4][3], uv[4], ground;
    const T3Tex *tex;
    int tr = (b->flags & BB_TRANSLUCENT) != 0;
    if (tr != translucent_pass && !mirror) return;
    sprite_screen(b, mirror, &ok, v, uv, &tex, &ground);
    if (!ok) return;
    uint8_t col[4] = {128, 128, 128, (uint8_t)(tr ? 0x48 : 0x80)};
    if (!(b->flags & BB_FULLBRIGHT)) point_light(b->x / 65536.0f, b->y / 65536.0f, col, b->light);
    else { uint8_t k = (uint8_t)(128 + b->light * 4); col[0] = col[1] = col[2] = k; }
    if (mirror) { col[0] = (uint8_t)(col[0] * 3 / 4); col[1] = (uint8_t)(col[1] * 3 / 4); col[2] = (uint8_t)(col[2] * 4 / 5); }
    bind(tex, tr ? M_BLEND : M_CUTOUT, 1, H3_TRI);
    emit_screen_quad(v[0][0], v[0][1], v[1][0], v[1][1], v[0][2], v[1][2], uv, col, (uint8_t)v[2][0]);
    ++st->sprites;
}

/* A soft contact shadow on the ground (darken, no depth write). */
static void ground_blob(float x, float y, float z, float rx, float ry, float strength, int fx)
{
    const T3Rect *r = &t3_fx_rect[fx];
    float s0 = r->x / 128.0f, t0 = r->y / 128.0f, s1 = (r->x + r->w) / 128.0f, t1 = (r->y + r->h) / 128.0f;
    uint8_t a = c8(strength);
    WV p[4] = {{x - rx, y - ry, z, s0, t0, {0, 0, 0, a}}, {x + rx, y - ry, z, s1, t0, {0, 0, 0, a}},
               {x + rx, y + ry, z, s1, t1, {0, 0, 0, a}}, {x - rx, y + ry, z, s0, t1, {0, 0, 0, a}}};
    quad(&p[0], &p[1], &p[2], &p[3]);
    ++st->shadows;
}
static void ground_glow(float x, float y, float z, float r, const float rgb[3], float k)
{
    const T3Rect *q = &t3_fx_rect[FX_GLOW];
    float s0 = q->x / 128.0f, t0 = q->y / 128.0f, s1 = (q->x + q->w) / 128.0f, t1 = (q->y + q->h) / 128.0f;
    uint8_t cr = c8(rgb[0] * k), cg = c8(rgb[1] * k), cb = c8(rgb[2] * k);
    WV p[4] = {{x - r, y - r, z, s0, t0, {cr, cg, cb, 128}}, {x + r, y - r, z, s1, t0, {cr, cg, cb, 128}},
               {x + r, y + r, z, s1, t1, {cr, cg, cb, 128}}, {x - r, y + r, z, s0, t1, {cr, cg, cb, 128}}};
    quad(&p[0], &p[1], &p[2], &p[3]);
}

/* Camera-facing particle: a GS sprite at the depth of its centre. */
static void particle(float x, float y, float z, float size, int fx, const uint8_t col[4], int flip)
{
    WV w = {x, y, z, 0, 0, {0}};
    CV c = to_cam(&w);
    if (c.d < NEAR) return;
    float q = focal / c.d, sx = scx + c.vx * q, sy = scy + c.vy * q, r = size * q * 0.5f;
    const T3Rect *rc = &t3_fx_rect[fx];
    if (sx + r < clip_l || sx - r > clip_r || sy + r < clip_t || sy - r > clip_b) return;
    float aspect = (float)rc->h / rc->w;
    float s0 = rc->x / 128.0f, s1 = (rc->x + rc->w) / 128.0f, t0 = rc->y / 128.0f, t1 = (rc->y + rc->h) / 128.0f;
    if (flip) { float s = s0; s0 = s1; s1 = s; }
    H3Vert a = {sx - r, sy - r * aspect, s0, t0, 1, (uint32_t)(ZK / c.d), col[0], col[1], col[2], col[3], fog_of(c.d)};
    H3Vert b = a;
    b.x = sx + r; b.y = sy + r * aspect; b.s = s1; b.t = t1;
    h3_vert(pk, &a);
    h3_vert(pk, &b);
    st->vertices += 2;
    ++st->particles;
}

/* ---- Models for the story's props ----------------------------------------- */
static void ring_wall(float x, float y, float z0, float z1, float r0, float r1, int sides, const float alb[3],
                      float s_scale, float emit, int alpha, int inner)
{
    for (int i = 0; i < sides; ++i) {
        float a0 = PI2 * i / sides, a1 = PI2 * (i + 1) / sides, am = (a0 + a1) / 2;
        float sl = (r0 - r1) / (z1 - z0 + 0.01f);
        float n[3] = {cosf(am) * (inner ? -1 : 1), sinf(am) * (inner ? -1 : 1), sl * (inner ? -1 : 1)};
        float l = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
        n[0] /= l; n[1] /= l; n[2] /= l;
        if (!inner && n[1] < -0.55f && z1 - z0 > 2) continue;
        if (inner && n[1] > 0.55f) continue;
        WV p[4] = {{x + cosf(a0) * r0, y + sinf(a0) * r0, z0, a0 * s_scale, (z1 - z0) / 32.0f, {0}},
                   {x + cosf(a1) * r0, y + sinf(a1) * r0, z0, a1 * s_scale, (z1 - z0) / 32.0f, {0}},
                   {x + cosf(a1) * r1, y + sinf(a1) * r1, z1, a1 * s_scale, 0, {0}},
                   {x + cosf(a0) * r1, y + sinf(a0) * r1, z1, a0 * s_scale, 0, {0}}};
        float vis = cloud_shade(x, y);
        lit(&p[0], n, 0.7f, vis, alb, emit, alpha); lit(&p[1], n, 0.7f, vis, alb, emit, alpha);
        lit(&p[2], n, 1.0f, vis, alb, emit, alpha); lit(&p[3], n, 1.0f, vis, alb, emit, alpha);
        quad(&p[0], &p[1], &p[2], &p[3]);
    }
}
static void disc(float x, float y, float z, float r, int sides, const float alb[3], float s_scale, float s_off,
                 float emit, int alpha)
{
    static const float up[3] = {0, 0, 1};
    WV c = {x, y, z, x * s_scale + s_off, y * s_scale + s_off * 0.7f, {0}};
    lit(&c, up, 1, cloud_shade(x, y), alb, emit, alpha);
    for (int i = 0; i < sides; ++i) {
        float a0 = PI2 * i / sides, a1 = PI2 * (i + 1) / sides;
        WV p = {x + cosf(a0) * r, y + sinf(a0) * r, z, 0, 0, {0}}, q = {x + cosf(a1) * r, y + sinf(a1) * r, z, 0, 0, {0}};
        p.s = p.x * s_scale + s_off; p.t = p.y * s_scale + s_off * 0.7f;
        q.s = q.x * s_scale + s_off; q.t = q.y * s_scale + s_off * 0.7f;
        lit(&p, up, 0.9f, cloud_shade(x, y), alb, emit, alpha);
        lit(&q, up, 0.9f, cloud_shade(x, y), alb, emit, alpha);
        tri(&c, &p, &q);
    }
}
static void annulus(float x, float y, float z, float r0, float r1, int sides, const float alb[3])
{
    static const float up[3] = {0, 0, 1};
    for (int i = 0; i < sides; ++i) {
        float a0 = PI2 * i / sides, a1 = PI2 * (i + 1) / sides;
        WV p[4] = {{x + cosf(a0) * r0, y + sinf(a0) * r0, z, 0, 0, {0}}, {x + cosf(a1) * r0, y + sinf(a1) * r0, z, 0, 0, {0}},
                   {x + cosf(a1) * r1, y + sinf(a1) * r1, z, 0, 0, {0}}, {x + cosf(a0) * r1, y + sinf(a0) * r1, z, 0, 0, {0}}};
        for (int k = 0; k < 4; ++k) {
            p[k].s = p[k].x / 40.0f; p[k].t = p[k].y / 40.0f;
            lit(&p[k], up, 1, cloud_shade(x, y), alb, 0, 128);
        }
        quad(&p[0], &p[1], &p[2], &p[3]);
    }
}

typedef struct { float x, y, z; uint32_t seed; uint8_t kind, near_water; } Prop;
enum { MAX_PROPS = 64 };
static Prop props[MAX_PROPS];
static unsigned prop_count;

static const float GOLD[3] = {1.0f, 0.78f, 0.42f};

/* The plaza fountain: an octagonal basin, a fluted column, an upper bowl
 * spilling a ring of water, and the spray (drawn with the particles). */
static void fountain_stone(const Prop *p)
{
    float x = p->x, y = p->y, z = p->z;
    static const float RIM[3] = {1.08f, 1.06f, 1.16f}, BASE[3] = {0.82f, 0.8f, 0.94f};
    ring_wall(x, y, z, z + 13, 64, 62, 8, BASE, 0.9f, 0, 128, 0);
    annulus(x, y, z + 13, 52, 64, 8, RIM);
    ring_wall(x, y, z + 13, z + 6, 52, 52, 8, BASE, 0.9f, 0, 128, 1);
    ring_wall(x, y, z + 6, z + 52, 10, 8, 6, RIM, 0.6f, 0, 128, 0);
    ring_wall(x, y, z + 30, z + 37, 13, 13, 6, GOLD, 0.6f, 0, 128, 0);
    ring_wall(x, y, z + 48, z + 62, 8, 33, 8, GOLD, 0.6f, 0, 128, 0);
    annulus(x, y, z + 62, 26, 34, 8, GOLD);
    ring_wall(x, y, z + 62, z + 76, 5, 3, 6, RIM, 0.6f, 0, 128, 0);
}
static void fountain_water(const Prop *p)
{
    float x = p->x, y = p->y, z = p->z, flow = clk * 0.03f;
    static const float W[3] = {0.78f, 0.95f, 1.15f};
    disc(x, y, z + 9, 52, 12, W, 1 / 40.0f, flow * 0.4f, 0.1f, 112);
    disc(x, y, z + 61, 26, 8, W, 1 / 30.0f, flow, 0.15f, 112);
    /* four arcs of water from the bowl's lip to the basin, as in the art */
    for (int i = 0; i < 4; ++i) {
        float a = PI2 * (i + 0.5f) / 4, ca = cosf(a), sa = sinf(a), px = -sa, py = ca;
        WV q[2][7];
        for (int k = 0; k <= 6; ++k) {
            float t = k / 6.0f, r = 33 + t * 17, h = z + 62 + 10 * t - 54 * t * t;
            for (int side = 0; side < 2; ++side) {
                float o = side ? 2.6f : -2.6f;
                WV *w = &q[side][k];
                w->x = x + ca * r + px * o; w->y = y + sa * r + py * o; w->z = h;
                w->s = t * 2; w->t = side * 0.2f - flow * 3;
                float n[3] = {ca, sa, 0.5f};
                lit(w, n, 1, 1, W, 0.45f, 100);
            }
        }
        for (int k = 0; k < 6; ++k) quad(&q[0][k], &q[0][k + 1], &q[1][k + 1], &q[1][k]);
    }
}
static void fountain_spray(const Prop *p)
{
    uint8_t col[4] = {c8(1.0f * tint[0]), c8(1.0f * tint[1]), c8(1.05f * tint[2]), 120};
    for (int i = 0; i < 26; ++i) {
        float period = 34 + (i % 5) * 3, t = fmodf(clk + i * 7.3f, period) / period;
        float a = i * 2.39996f, sp = 18 + (i % 4) * 4;
        float x = p->x + cosf(a) * sp * t, y = p->y + sinf(a) * sp * t;
        float z = p->z + 76 + 26 * t - 40 * t * t;
        if (z < p->z + 62 && sp * t < 30) continue;
        particle(x, y, z, 6.5f, FX_DROP, col, 0);
    }
    /* splashes where the curtain meets the basin */
    uint8_t sp_col[4] = {c8(0.9f * tint[0]), c8(0.95f * tint[1]), c8(1.0f * tint[2]), 90};
    for (int i = 0; i < 10; ++i) {
        float t = fmodf(clk * 1.3f + i * 11.0f, 20) / 20;
        float a = PI2 * (i + 0.5f) / 10;
        particle(p->x + cosf(a) * 48, p->y + sinf(a) * 48, p->z + 10 + t * 7, 6 + t * 5, FX_DROP, sp_col, 0);
    }
}
static void fountain_sparkle(const Prop *p)
{
    float k = day * 0.9f + night * 0.5f;
    for (int i = 0; i < 9; ++i) {
        uint32_t h = hash((uint32_t)i * 977u + (clk / 9) * 131u);
        float tw = sinf((clk % 9) / 9.0f * 3.14159f);
        float a = hashf(h) * PI2, r = 12 + hashf(h >> 4) * 34;
        uint8_t c = c8(k * tw * 1.2f);
        uint8_t col[4] = {c, c, c, 128};
        particle(p->x + cosf(a) * r, p->y + sinf(a) * r, p->z + 12, 7, FX_SPARK, col, 0);
    }
}

static const float LAMP_IRON[3] = {0.40f, 0.86f, 0.76f};
static const float LAMP_LIGHT[3] = {1.0f, 0.78f, 0.46f};

static void lamp_model(const Prop *p)
{
    float x = p->x, y = p->y, z = p->z;
    static const float GLASS[3] = {1.0f, 0.86f, 0.42f}, BRASS[3] = {1.0f, 0.78f, 0.36f};
    const float lift = 0.3f;   /* painted iron reads bright, as in the art */
    ring_wall(x, y, z, z + 6, 13, 11, 6, LAMP_IRON, 0.5f, lift, 128, 0);
    disc(x, y, z + 6, 11, 6, LAMP_IRON, 0, 0, lift, 128);
    ring_wall(x, y, z + 6, z + 12, 6.5f, 6.5f, 6, BRASS, 0.5f, 0.2f, 128, 0);
    ring_wall(x, y, z + 12, z + 96, 6.5f, 5.0f, 6, LAMP_IRON, 0.5f, lift, 128, 0);
    /* the curled arm over to the lantern */
    float up[3] = {0, 0.5f, 0.85f};
    WV a[4] = {{x - 3, y + 2, z + 102, 0, 0, {0}}, {x + 22, y + 2, z + 106, 0, 0, {0}},
               {x + 22, y + 2, z + 98, 0, 0, {0}}, {x - 3, y + 2, z + 92, 0, 0, {0}}};
    for (int i = 0; i < 4; ++i) lit(&a[i], up, 1, 1, LAMP_IRON, lift, 128);
    quad(&a[0], &a[1], &a[2], &a[3]);
    ring_wall(x, y, z + 96, z + 104, 6, 3, 6, LAMP_IRON, 0.5f, lift, 128, 0);
    disc(x, y, z + 104, 3, 6, LAMP_IRON, 0, 0, lift, 128);
    float glow = night * 1.1f + dusk * 0.4f;
    ring_wall(x + 22, y + 3, z + 94, z + 100, 10, 3, 6, LAMP_IRON, 0.5f, lift, 128, 0);
    ring_wall(x + 22, y + 3, z + 76, z + 94, 8, 10, 6, GLASS, 0.5f, 1.05f + glow, 128, 0);
    ring_wall(x + 22, y + 3, z + 74, z + 79, 7, 9, 6, BRASS, 0.5f, 0.3f, 128, 0);
}

static void bench_model(const Prop *p)
{
    static const float WOOD[3] = {0.98f, 0.82f, 0.66f};
    float x = p->x, y = p->y - 6, z = p->z;
    float up[3] = {0, 0, 1}, s[3] = {0, 1, 0}, back[3] = {0, 0.85f, 0.5f};
    for (int k = 0; k < 2; ++k) {
        float yy = y - 6 + k * 9;
        WV a[4] = {{x - 44, yy, z + 20, (x - 44) / 48, 0, {0}}, {x + 44, yy, z + 20, (x + 44) / 48, 0, {0}},
                   {x + 44, yy + 8, z + 20, (x + 44) / 48, 0.15f, {0}}, {x - 44, yy + 8, z + 20, (x - 44) / 48, 0.15f, {0}}};
        for (int i = 0; i < 4; ++i) lit(&a[i], up, 1, cloud_shade(x, y), WOOD, 0, 128);
        quad(&a[0], &a[1], &a[2], &a[3]);
        WV f[4] = {{x - 44, yy + 8, z + 20, (x - 44) / 48, 0, {0}}, {x + 44, yy + 8, z + 20, (x + 44) / 48, 0, {0}},
                   {x + 44, yy + 8, z + 17, (x + 44) / 48, 0.06f, {0}}, {x - 44, yy + 8, z + 17, (x - 44) / 48, 0.06f, {0}}};
        for (int i = 0; i < 4; ++i) lit(&f[i], s, 0.8f, 0.8f, WOOD, 0, 128);
        quad(&f[0], &f[1], &f[2], &f[3]);
    }
    for (int k = 0; k < 2; ++k) {
        float zz = z + 28 + k * 10;
        WV a[4] = {{x - 44, y - 10 - k * 2, zz + 7, (x - 44) / 48, 0, {0}}, {x + 44, y - 10 - k * 2, zz + 7, (x + 44) / 48, 0, {0}},
                   {x + 44, y - 8 - k * 2, zz, (x + 44) / 48, 0.12f, {0}}, {x - 44, y - 8 - k * 2, zz, (x - 44) / 48, 0.12f, {0}}};
        for (int i = 0; i < 4; ++i) lit(&a[i], back, 1, cloud_shade(x, y), WOOD, 0, 128);
        quad(&a[0], &a[1], &a[2], &a[3]);
    }
    for (int k = 0; k < 2; ++k) {
        float lx = x + (k ? 36 : -36);
        WV l[4] = {{lx - 3, y + 4, z, 0, 0, {0}}, {lx + 3, y + 4, z, 0, 0, {0}}, {lx + 3, y + 4, z + 20, 0, 0, {0}}, {lx - 3, y + 4, z + 20, 0, 0, {0}}};
        for (int i = 0; i < 4; ++i) lit(&l[i], s, i < 2 ? 0.6f : 1, 0.8f, LAMP_IRON, 0, 128);
        quad(&l[0], &l[1], &l[2], &l[3]);
        WV b2[4] = {{lx - 3, y - 11, z + 20, 0, 0, {0}}, {lx + 3, y - 11, z + 20, 0, 0, {0}}, {lx + 3, y - 11, z + 44, 0, 0, {0}}, {lx - 3, y - 11, z + 44, 0, 0, {0}}};
        for (int i = 0; i < 4; ++i) lit(&b2[i], s, 0.8f, 0.8f, LAMP_IRON, 0, 128);
        quad(&b2[0], &b2[1], &b2[2], &b2[3]);
    }
}

/* ---- Ambient life ---------------------------------------------------------- */
static void chimney(const Comp *k, float *x, float *y, float *z0, float *z1)
{
    float X0 = k->x0 * (float)CELL, X1 = (k->x1 + 1) * (float)CELL, Y0 = k->y0 * (float)CELL, Y1 = (k->y1 + 1) * (float)CELL;
    int ax = k->roof == RF_GABLE_X;
    float half = ax ? (Y1 - Y0) / 2 : (X1 - X0) / 2, rise = half * 0.6f > 44 ? 44 : half * 0.6f;
    *x = ax ? X0 + (X1 - X0) * 0.7f : (X0 + X1) / 2 + half * 0.4f;
    *y = ax ? (Y0 + Y1) / 2 - half * 0.4f : Y0 + (Y1 - Y0) * 0.3f;
    *z0 = k->top + rise * 0.5f;
    *z1 = k->top + rise + 18;
}

static void chimneys(int pass_tex)
{
    if (pass_tex != TEX_PASTEL_BRICK) return;
    for (unsigned i = 0; i < comp_count; ++i) {
        const Comp *k = &comps[i];
        if (k->seen != frame_no || !(k->flags & CF_CHIMNEY)) continue;
        float x, y, z0, z1;
        chimney(k, &x, &y, &z0, &z1);
        float s[3] = {0, 1, 0}, w[3] = {-1, 0, 0}, e[3] = {1, 0, 0}, up[3] = {0, 0, 1};
        float r = 8;
        WV f[4] = {{x - r, y + r, z0, (x - r) / 32, (z1 - z0) / 32, {0}}, {x + r, y + r, z0, (x + r) / 32, (z1 - z0) / 32, {0}},
                   {x + r, y + r, z1, (x + r) / 32, 0, {0}}, {x - r, y + r, z1, (x - r) / 32, 0, {0}}};
        for (int j = 0; j < 4; ++j) lit(&f[j], s, 0.9f, 1, WHITE, 0, 128);
        quad(&f[0], &f[1], &f[2], &f[3]);
        float sx = x > ex ? x - r : x + r;
        WV g[4] = {{sx, y - r, z0, (y - r) / 32, (z1 - z0) / 32, {0}}, {sx, y + r, z0, (y + r) / 32, (z1 - z0) / 32, {0}},
                   {sx, y + r, z1, (y + r) / 32, 0, {0}}, {sx, y - r, z1, (y - r) / 32, 0, {0}}};
        for (int j = 0; j < 4; ++j) lit(&g[j], x > ex ? w : e, 0.9f, 1, WHITE, 0, 128);
        quad(&g[0], &g[1], &g[2], &g[3]);
        WV t[4] = {{x - r - 1, y - r - 1, z1, 0, 0, {0}}, {x + r + 1, y - r - 1, z1, 0.5f, 0, {0}},
                   {x + r + 1, y + r + 1, z1, 0.5f, 0.5f, {0}}, {x - r - 1, y + r + 1, z1, 0, 0.5f, {0}}};
        for (int j = 0; j < 4; ++j) lit(&t[j], up, 0.6f, 1, WHITE, 0, 128);
        quad(&t[0], &t[1], &t[2], &t[3]);
    }
}

static void smoke(void)
{
    for (unsigned i = 0; i < comp_count; ++i) {
        const Comp *k = &comps[i];
        if (k->seen != frame_no || !(k->flags & CF_CHIMNEY)) continue;
        float x, y, z0, z1;
        chimney(k, &x, &y, &z0, &z1);
        for (int j = 0; j < 6; ++j) {
            float t = fmodf(clk + j * 13.0f + i * 5.0f, 78) / 78;
            float g = (0.75f * day + 0.35f * night + 0.6f * dusk);
            uint8_t col[4] = {c8(g * tint[0]), c8(g * tint[1]), c8((g + 0.05f) * tint[2]), (uint8_t)(110 * (1 - t))};
            particle(x + t * 38 + sinf(t * 6 + j) * 5, y - t * 10, z1 + 4 + t * 64, 12 + t * 26, FX_SMOKE, col, j & 1);
        }
    }
}

static void flags_cloth(void)
{
    const T3Rect *r = &t3_fx_rect[FX_FLAG];
    for (unsigned i = 0; i < comp_count; ++i) {
        const Comp *k = &comps[i];
        if (k->seen != frame_no || !(k->flags & CF_FLAG)) continue;
        float X0 = k->x0 * (float)CELL, X1 = (k->x1 + 1) * (float)CELL, Y0 = k->y0 * (float)CELL, Y1 = (k->y1 + 1) * (float)CELL;
        int ax = k->roof == RF_GABLE_X;
        float half = ax ? (Y1 - Y0) / 2 : (X1 - X0) / 2, rise = half * 0.6f > 44 ? 44 : half * 0.6f;
        float x = ax ? X0 + 10 : (X0 + X1) / 2, y = ax ? (Y0 + Y1) / 2 : Y1 - 10, z = k->top + rise - (ax ? 3 : 2);
        float s[3] = {0, 1, 0};
        WV pole[4] = {{x - 1.2f, y, z, 0, 0, {0}}, {x + 1.2f, y, z, 0, 0, {0}}, {x + 1.2f, y, z + 46, 0, 0, {0}}, {x - 1.2f, y, z + 46, 0, 0, {0}}};
        for (int j = 0; j < 4; ++j) lit(&pole[j], s, 1, 1, paint(PAL_GRAY_L), 0, 128);
        bind(0, M_OPAQUE, 0, H3_TRI);
        quad(&pole[0], &pole[1], &pole[2], &pole[3]);
        bind(t3_fx_tex(), M_OPAQUE, 1, H3_TRI);
        WV cl[2][5];
        for (int j = 0; j < 5; ++j) for (int row = 0; row < 2; ++row) {
            float u = j / 4.0f, wave = sinf(clk * 0.22f - u * 4.2f + i) * 4.5f * u;
            WV *w = &cl[row][j];
            w->x = x + u * 30; w->y = y + wave; w->z = z + 44 - row * 18 - u * u * 3;
            w->s = (r->x + 1 + u * (r->w - 2)) / 128.0f; w->t = (r->y + 1 + row * (r->h - 2)) / 128.0f;
            float n[3] = {0, 1, 0};
            lit(w, n, 0.85f + 0.15f * cosf(clk * 0.22f - u * 4.2f), 1, WHITE, 0, 128);
        }
        for (int j = 0; j < 4; ++j) quad(&cl[0][j], &cl[0][j + 1], &cl[1][j + 1], &cl[1][j]);
    }
}

static void birds(void)
{
    if (hell || day < 0.45f) return;
    uint8_t col[4] = {c8(0.9f * tint[0]), c8(0.9f * tint[1]), c8(0.95f * tint[2]), 128};
    for (int f = 0; f < 2; ++f) {
        float span = 3400, t = fmodf(clk * (2.4f + f * 0.7f) + f * 1700, span);
        float fx = ex - 1400 + t, fy = ey - 900 - f * 260 + sinf(clk * 0.01f + f) * 120, fz = 190 + f * 40;
        for (int b = 0; b < 5; ++b) {
            float ox = -b * 26 + (b & 1) * 8, oy = (b & 1 ? 1 : -1) * b * 14;
            float bob = sinf(clk * 0.2f + b) * 4;
            int frame = ((clk + b * 3) >> 2) & 1;
            particle(fx + ox, fy + oy, fz + bob, 20, frame ? FX_BIRD1 : FX_BIRD0, col, 0);
        }
    }
}

static void bird_shadows(void)
{
    if (hell || day < 0.45f) return;
    for (int f = 0; f < 2; ++f) {
        float span = 3400, t = fmodf(clk * (2.4f + f * 0.7f) + f * 1700, span);
        float fx = ex - 1400 + t, fy = ey - 900 - f * 260 + sinf(clk * 0.01f + f) * 120, fz = 190 + f * 40;
        for (int b = 0; b < 5; ++b) {
            float ox = -b * 26 + (b & 1) * 8, oy = (b & 1 ? 1 : -1) * b * 14;
            float sx = fx + ox - sun_dir[0] / sun_dir[2] * fz, sy = fy + oy - sun_dir[1] / sun_dir[2] * fz;
            int gx = (int)floorf(sx / CELL), gy = (int)floorf(sy / CELL);
            const DoomoCell *c = cell(gx, gy);
            if (c->wall) continue;
            ground_blob(sx, sy, (float)floor_z(c, gx, gy) + 1, 8, 5, 0.22f * day, FX_BLOB);
        }
    }
}

static void butterflies(void)
{
    if (hell || day < 0.5f) return;
    unsigned shown = 0;
    for (unsigned i = 0; i < vis_n && shown < 7; ++i) {
        const DoomoCell *c = cell(vis_x[i], vis_y[i]);
        if (c->wall || c->floor_tex != TEX_FLOWERS) continue;
        uint32_t h = hash((uint32_t)(vis_x[i] * 31 + vis_y[i] * 1009));
        if (h & 3) continue;
        float t = clk * 0.05f + hashf(h) * 10;
        float x = vis_x[i] * (float)CELL + 32 + sinf(t * 1.3f) * 22 + sinf(t * 3.1f) * 6;
        float y = vis_y[i] * (float)CELL + 32 + cosf(t * 0.9f) * 18;
        float z = (float)floor_z(c, vis_x[i], vis_y[i]) + 14 + sinf(t * 2.2f) * 7;
        uint8_t col[4] = {c8(1.05f * tint[0]), c8(1.05f * tint[1]), c8(1.05f * tint[2]), 128};
        particle(x, y, z, 10, ((clk + h) / 3) & 1 ? FX_FLY1 : FX_FLY0, col, (h >> 4) & 1);
        ++shown;
    }
}

/* Pink blossoms on the story's trees, as in their art. */
static void blossoms(void)
{
    uint8_t col[4] = {c8((0.8f * day + 0.35f + 0.3f * dusk) * tint[0]), c8((0.8f * day + 0.35f) * tint[1]),
                      c8((0.8f * day + 0.4f) * tint[2]), 128};
    for (unsigned i = 0; i < prop_count; ++i) {
        const Prop *p = &props[i];
        if (p->kind != P_TREE) continue;
        stretch_from(p->x, p->z, TREE_STRETCH);
        for (int j = 0; j < 9; ++j) {
            uint32_t h = hash(p->seed + (uint32_t)j * 7717u);
            float a = hashf(h) * PI2, r = 20 + hashf(h >> 5) * 30, zz = p->z + 62 + hashf(h >> 11) * 40;
            float sway = sinf(clk * 0.055f + hashf(p->seed) * PI2) * 3 * (zz - p->z) / 140;
            particle(p->x + cosf(a) * r + sway, p->y + 16 + sinf(a) * 8, zz, 8, FX_PETAL, col, j & 1);
        }
        stretch = 1;
    }
}

static void falling_leaves(void)
{
    unsigned shown = 0;
    for (unsigned i = 0; i < prop_count && shown < 10; ++i) {
        const Prop *p = &props[i];
        if (p->kind != P_TREE) continue;
        for (int j = 0; j < 2; ++j) {
            float period = 150 + (p->seed >> 3 & 63);
            float t = fmodf(clk + j * 75 + (p->seed & 255), period) / period;
            float x = p->x - 30 + (j * 50) + t * 55 + sinf(t * 12 + j) * 10;
            float y = p->y + 6 - t * 10;
            float z = p->z + 100 - t * 100;
            uint8_t g = c8(0.6f * night + 1.0f * day + 0.8f * dusk);
            uint8_t col[4] = {(uint8_t)(g * tint[0]), (uint8_t)(g * tint[1]), (uint8_t)(g * tint[2]), 128};
            particle(x, y, z, 7 + 2 * sinf(clk * 0.3f + j), (j & 1) ? FX_PETAL : FX_LEAF, col, ((clk >> 3) + j) & 1);
            ++shown;
        }
    }
}

static void fireflies(void)
{
    if (night < 0.4f || hell) return;
    unsigned shown = 0;
    for (unsigned i = 0; i < vis_n && shown < 14; ++i) {
        const DoomoCell *c = cell(vis_x[i], vis_y[i]);
        if (c->wall || (c->floor_tex != TEX_GRASS && c->floor_tex != TEX_FLOWERS && c->floor_tex)) continue;
        uint32_t h = hash((uint32_t)(vis_x[i] * 131 + vis_y[i] * 7));
        if (h % 5) continue;
        float t = clk * 0.03f + hashf(h) * 20;
        float blink = sinf(clk * 0.12f + hashf(h >> 5) * 6);
        if (blink < 0) continue;
        uint8_t k = c8(blink * night * 1.4f);
        uint8_t col[4] = {(uint8_t)(k * 0.85f), k, (uint8_t)(k * 0.35f), 128};
        particle(vis_x[i] * (float)CELL + 32 + sinf(t) * 24, vis_y[i] * (float)CELL + 32 + cosf(t * 1.3f) * 20,
                 (float)floor_z(c, vis_x[i], vis_y[i]) + 18 + sinf(t * 2) * 8, 9, FX_GLOW, col, 0);
        ++shown;
    }
}

static void hell_life(void)
{
    unsigned shown = 0;
    for (unsigned i = 0; i < vis_n && shown < 24; ++i) {
        const DoomoCell *c = cell(vis_x[i], vis_y[i]);
        int lava = !c->wall && (c->floor_tex == TEX_LAVA || (c->flags & CELL_LAVA));
        int vape = c->wall == TEX_VAPE_CLOUD_WALL;
        if (!lava && !vape) continue;
        uint32_t h = hash((uint32_t)(vis_x[i] * 71 + vis_y[i] * 113));
        if (h & 1) continue;
        float period = 60 + (h >> 4 & 31), t = fmodf(clk + (h & 255), period) / period;
        float x = vis_x[i] * (float)CELL + 32 + (hashf(h >> 7) - 0.5f) * 40, y = vis_y[i] * (float)CELL + 32;
        if (lava) {
            uint8_t col[4] = {255, (uint8_t)(170 - t * 90), 60, (uint8_t)(128 * (1 - t))};
            particle(x + sinf(t * 9) * 6, y, (float)floor_z(c, vis_x[i], vis_y[i]) + t * 90, 5, FX_GLOW, col, 0);
        } else {
            uint8_t col[4] = {c8(0.7f), c8(0.45f), c8(0.85f), (uint8_t)(70 * (1 - t))};
            particle(x - t * 30, y + 20, (float)wall_top(c) + t * 50, 30 + t * 30, FX_SMOKE, col, h & 1);
        }
        ++shown;
    }
}

static void water_glints(void)
{
    float k = day * 0.8f + dusk * 0.6f;
    if (k < 0.1f) return;
    unsigned shown = 0;
    for (unsigned i = 0; i < vis_n && shown < 22; ++i) {
        const DoomoCell *c = cell(vis_x[i], vis_y[i]);
        if (!is_water(c)) continue;
        uint32_t h = hash((uint32_t)(vis_x[i] * 3 + vis_y[i] * 101) + (clk / 12) * 7u);
        if (h & 3) continue;
        float tw = sinf((clk % 12) / 12.0f * 3.14159f);
        uint8_t v = c8(k * tw * (dusk > 0.3f ? 1.0f : 0.9f));
        uint8_t col[4] = {v, (uint8_t)(v * (1 - dusk * 0.3f)), (uint8_t)(v * (1 - dusk * 0.5f)), 128};
        particle(vis_x[i] * (float)CELL + hashf(h) * 64, vis_y[i] * (float)CELL + hashf(h >> 8) * 64,
                 water_z(c, vis_x[i], vis_y[i]) + 1, 8 + hashf(h >> 16) * 6, FX_SPARK, col, 0);
        ++shown;
    }
}

/* ---- Frame ---------------------------------------------------------------- */
static void setup_light(const DoomoOverworldView *v)
{
    int d = v->daylight > 15 ? 15 : v->daylight;
    day = (d - 5) / 9.0f;
    day = day < 0 ? 0 : day > 1 ? 1 : day;
    night = 1 - day;
    dusk = 1 - fabsf(d - 9.0f) / 3.5f;
    dusk = dusk < 0 ? 0 : dusk;
    static const float amb_d[3] = {0.60f, 0.62f, 0.68f}, sun_d[3] = {0.60f, 0.56f, 0.48f};
    static const float amb_n[3] = {0.22f, 0.26f, 0.44f}, sun_n[3] = {0.12f, 0.15f, 0.26f};
    static const float amb_k[3] = {0.54f, 0.47f, 0.50f}, sun_k[3] = {0.82f, 0.56f, 0.34f};
    static const float fog_d[3] = {0.74f, 0.82f, 0.90f}, fog_n[3] = {0.10f, 0.12f, 0.26f}, fog_k[3] = {0.70f, 0.56f, 0.52f};
    for (int k = 0; k < 3; ++k) {
        amb[k] = amb_n[k] + (amb_d[k] - amb_n[k]) * day;
        sun[k] = sun_n[k] + (sun_d[k] - sun_n[k]) * day;
        fogc[k] = fog_n[k] + (fog_d[k] - fog_n[k]) * day;
        amb[k] += (amb_k[k] - amb[k]) * dusk * 0.6f;
        sun[k] += (sun_k[k] - sun[k]) * dusk * 0.7f;
        fogc[k] += (fog_k[k] - fogc[k]) * dusk * 0.6f;
        tint[k] = 1;
    }
    float lvl = v->tint ? (v->tint_level > 16 ? 16 : v->tint_level) / 16.0f * 1.6f : 0;
    if (lvl > 1) lvl = 1;
    static const float tints[TINT_COUNT][3] = {{1, 1, 1}, {1.08f, 0.62f, 0.62f}, {1.1f, 0.96f, 0.62f},
                                               {0.72f, 1.04f, 0.72f}, {0.88f, 0.66f, 1.06f}, {0.6f, 0.62f, 0.92f}};
    int t = v->tint < TINT_COUNT ? v->tint : 0;
    for (int k = 0; k < 3; ++k) {
        tint[k] = 1 + (tints[t][k] - 1) * lvl;
        /* the invaded town stays a dim red, as on every port */
        if (t == TINT_RED && v->tint_level) tint[k] *= 0.66f;
        fogc[k] *= 1 + (tints[t][k] - 1) * lvl * 1.4f;
    }
    hell = map->def && map->sky == SKY_HELL;
    if (t == TINT_PURPLE && lvl > 0.3f) hell = hell || (v->tint_level >= 4 && map->sky != SKY_PASTEL_DAY);
    cloud_amount = day * (hell ? 0.4f : 1.0f);
    fog_near = 760; fog_far = 1450; fog_max = 0.30f - dusk * 0.12f + night * 0.25f + (t ? lvl * 0.2f : 0);
}

static void collect_props(const DoomoOverworldView *v)
{
    prop_count = 0;
    for (int i = 0; i < v->sprite_count && prop_count < MAX_PROPS; ++i) {
        const DoomoBillboard *b = &v->sprites[i];
        int k = prop_of(b->img);
        if (!k) continue;
        int cx = (b->x >> 16) >> 6, cy = (b->y >> 16) >> 6;
        {   /* models wholly off screen are skipped */
            WV base = {b->x / 65536.0f, b->y / 65536.0f, (float)floor_z(cell(cx, cy), cx, cy), 0, 0, {0}};
            CV c = to_cam(&base);
            if (c.q <= 0 || c.sx < clip_l - 160 || c.sx > clip_r + 160 || c.sy < clip_t - 40 || c.sy > clip_b + 320) continue;
        }
        Prop *p = &props[prop_count++];
        p->x = b->x / 65536.0f; p->y = b->y / 65536.0f - 8;  /* the story adds 8 to put feet in front */
        p->z = (float)floor_z(cell(cx, cy), cx, cy);
        p->seed = hash((uint32_t)b->x ^ ((uint32_t)b->y << 3));
        p->kind = (uint8_t)k;
        p->near_water = is_water(cell(cx, cy + 1)) || is_water(cell(cx + 1, cy)) || is_water(cell(cx - 1, cy));
    }
}

static int textures_in_view(int *list, int max)
{
    static uint8_t seen[256];
    int n = 0;
    memset(seen, 0, sizeof seen);
    for (unsigned i = 0; i < vis_n; ++i) {
        int cx = vis_x[i], cy = vis_y[i];
        const DoomoCell *c = cell(cx, cy);
        int t[4] = {0, 0, 0, 0};
        if (is_building(c)) {
            t[0] = c->wall; t[1] = upper_tex(c->wall, cx, cy);
            if (comp_of[cy * map->w + cx] == 0xff || comps[comp_of[cy * map->w + cx]].roof == RF_FLAT)
                t[2] = roof_tex(c);
            else { t[2] = comps[comp_of[cy * map->w + cx]].rtex; if (comps[comp_of[cy * map->w + cx]].flags & CF_CHIMNEY) t[3] = TEX_PASTEL_BRICK; }
        } else if (!is_water(c)) {
            t[0] = floor_tex_of(c);
            if (t[0] == TEX_GRASS || t[0] == TEX_FLOWERS) t[1] = TEX_HELL_ROCK;
            if (c->wall == TEX_HEDGE) t[2] = TEX_HEDGE;
        }
        for (int k = 0; k < 4; ++k)
            if (t[k] > 0 && t[k] < TEX_COUNT && !seen[t[k]] && n < max) { seen[t[k]] = 1; list[n++] = t[k]; }
    }
    return n;
}

static void draw_world(void)
{
    int texs[64], nt = textures_in_view(texs, 64);
    /* mark components seen this frame */
    for (unsigned i = 0; i < vis_n; ++i) {
        int cx = vis_x[i], cy = vis_y[i];
        if ((unsigned)cx < map->w && (unsigned)cy < map->h && comp_of[cy * map->w + cx] != 0xff)
            comps[comp_of[cy * map->w + cx]].seen = frame_no;
    }
    for (int k = 0; k < nt; ++k) {
        int tex = texs[k];
        const T3Tex *t = t3_world_tex(tex, view->time);
        if (!t) continue;
        bind(t, M_OPAQUE, 0, H3_TRI);
        for (unsigned i = 0; i < vis_n; ++i) {
            int cx = vis_x[i], cy = vis_y[i];
            const DoomoCell *c = cell(cx, cy);
            if (is_building(c)) {
                int ci = (unsigned)cx < map->w && (unsigned)cy < map->h ? comp_of[cy * map->w + cx] : 0xff;
                int flat = ci == 0xff || comps[ci].roof == RF_FLAT;
                if (flat && roof_tex(c) == tex) flat_roof(cx, cy, c);
            } else if (!is_water(c) && floor_tex_of(c) == tex) {
                ground_cell(cx, cy, c);
            }
            if (c->wall == TEX_HEDGE && tex == TEX_HEDGE) hedge_cell(cx, cy, c);
            int wt = is_building(c) ? c->wall : floor_tex_of(c);
            if (tex == wt || tex == TEX_HELL_ROCK || (is_building(c) && tex == upper_tex(c->wall, cx, cy))) {
                cell_faces(cx, cy, tex, 0);
                cell_faces(cx, cy, tex, 1);
            }
        }
        for (unsigned i = 0; i < comp_count; ++i)
            if (comps[i].seen == frame_no && comps[i].roof != RF_FLAT) { gable_roof(&comps[i], tex, 0); gable_roof(&comps[i], tex, 1); }
        chimneys(tex);
    }
}

static void draw_trees(void)
{
    const T3Tex *leaves = t3_world_tex(TEX_HEDGE, 0);
    if (!leaves) return;
    bind(leaves, M_OPAQUE, 0, H3_TRI);
    for (unsigned i = 0; i < vis_n; ++i) {
        const DoomoCell *c = cell(vis_x[i], vis_y[i]);
        if (c->wall == TEX_TREE) forest_cell(vis_x[i], vis_y[i], c);
    }
    for (unsigned i = 0; i < prop_count; ++i)
        if (props[i].kind == P_TREE) { stretch_from(props[i].x, props[i].z, TREE_STRETCH); tree_prop(props[i].x, props[i].y, props[i].z, props[i].seed); }
    stretch = 1;
    const T3Tex *bark = t3_world_tex(TEX_WOOD_WALL, 0);
    if (bark) {
        bind(bark, M_OPAQUE, 0, H3_TRI);
        for (unsigned i = 0; i < prop_count; ++i)
            if (props[i].kind == P_TREE) { stretch_from(props[i].x, props[i].z, TREE_STRETCH); trunk(props[i].x, props[i].y + 2, props[i].z, props[i].z + 64, 9, 6, 6); }
        stretch = 1;
        for (unsigned i = 0; i < vis_n; ++i) {
            const DoomoCell *c = cell(vis_x[i], vis_y[i]);
            if (c->wall != TEX_TREE || cell(vis_x[i], vis_y[i] + 1)->wall == TEX_TREE) continue;
            uint32_t h = hash((uint32_t)(vis_x[i] * 7919 + vis_y[i] * 104729));
            float x = vis_x[i] * (float)CELL + 32 + (hashf(h) - 0.5f) * 18, y = vis_y[i] * (float)CELL + 32 + (hashf(h >> 3) - 0.5f) * 14;
            float z = (float)floor_z(c, vis_x[i], vis_y[i]);
            trunk(x, y, z, z + 34, 6, 4, 5);
        }
    }
}

static void draw_greenery_ground(void)
{
    /* Ground under trees, hedges and fences (they are walls in the map). */
    const T3Tex *g = t3_world_tex(TEX_GRASS, view->time);
    if (!g) return;
    bind(g, M_OPAQUE, 0, H3_TRI);
    for (unsigned i = 0; i < vis_n; ++i) {
        const DoomoCell *c = cell(vis_x[i], vis_y[i]);
        if (!is_greenery(c->wall)) continue;
        DoomoCell open = *c;
        open.wall = 0;
        if (!open.floor_tex || open.floor_tex == c->wall) open.floor_tex = TEX_GRASS;
        ground_cell(vis_x[i], vis_y[i], &open);
    }
}

static void draw_models(void)
{
    const T3Tex *stone = t3_world_tex(TEX_COBBLE, 0);
    for (unsigned i = 0; i < prop_count; ++i) {
        const Prop *p = &props[i];
        if (p->kind == P_FOUNTAIN && stone) { bind(stone, M_OPAQUE, 0, H3_TRI); stretch_from(p->x, p->z, FOUNTAIN_STRETCH); fountain_stone(p); ++st->props3d; }
    }
    bind(0, M_OPAQUE, 0, H3_TRI);
    for (unsigned i = 0; i < prop_count; ++i) {
        const Prop *p = &props[i];
        if (p->kind == P_LAMP) { stretch_from(p->x, p->z, PROP_STRETCH); lamp_model(p); ++st->props3d; }
    }
    const T3Tex *wood = t3_world_tex(TEX_WOOD_FLOOR, 0);
    for (unsigned i = 0; i < prop_count; ++i) {
        const Prop *p = &props[i];
        if (p->kind == P_BENCH && wood) { bind(wood, M_OPAQUE, 0, H3_TRI); stretch_from(p->x, p->z, 1.3f); bench_model(p); ++st->props3d; }
        if (p->kind == P_TREE) ++st->props3d;
    }
    stretch = 1;
    const T3Tex *fence = t3_fx_tex();
    bind(fence, M_CUTOUT, 1, H3_TRI);
    for (unsigned i = 0; i < vis_n; ++i) {
        const DoomoCell *c = cell(vis_x[i], vis_y[i]);
        if (c->wall == TEX_PICKET_FENCE) fence_cell(vis_x[i], vis_y[i], c);
    }
}

/* Awnings over storefronts: the art's own striped rows, tilted out. */
static void awnings(void)
{
    for (unsigned i = 0; i < vis_n; ++i) {
        int cx = vis_x[i], cy = vis_y[i];
        const DoomoCell *c = cell(cx, cy);
        if (c->wall != TEX_SHOP_FRONT && c->wall != TEX_CAFE_FRONT) continue;
        const DoomoCell *s = cell(cx, cy + 1);
        if (is_building(s)) continue;
        const T3Tex *t = t3_world_tex(c->wall, view->time);
        if (!t) continue;
        bind(t, M_OPAQUE, 0, H3_TRI);
        float base = (float)floor_z(c, cx, cy), x0 = cx * (float)CELL, x1 = x0 + CELL, y = (cy + 1) * (float)CELL;
        float v0 = c->wall == TEX_SHOP_FRONT ? 0.0f : 0.19f, v1 = c->wall == TEX_SHOP_FRONT ? 0.17f : 0.34f;
        float ztop = base + 64 - v0 * 64 + 1, depth = 15, drop = 11;
        float n[3] = {0, 0.6f, 0.8f}, f[3] = {0, 1, 0};
        WV a[4] = {{x0, y, ztop, x0 / CELL, v0, {0}}, {x1, y, ztop, x1 / CELL, v0, {0}},
                   {x1, y + depth, ztop - drop, x1 / CELL, v1, {0}}, {x0, y + depth, ztop - drop, x0 / CELL, v1, {0}}};
        for (int k = 0; k < 4; ++k) lit(&a[k], n, 1, cloud_shade(a[k].x, a[k].y), WHITE, 0, 128);
        quad(&a[0], &a[1], &a[2], &a[3]);
        WV b[4] = {{x0, y + depth, ztop - drop, x0 / CELL, v1 - 0.05f, {0}}, {x1, y + depth, ztop - drop, x1 / CELL, v1 - 0.05f, {0}},
                   {x1, y + depth, ztop - drop - 5, x1 / CELL, v1, {0}}, {x0, y + depth, ztop - drop - 5, x0 / CELL, v1, {0}}};
        for (int k = 0; k < 4; ++k) lit(&b[k], f, 0.9f, 1, WHITE, 0, 128);
        quad(&b[0], &b[1], &b[2], &b[3]);
        /* the awning's shadow on the wall and pavement */
        bind(t3_fx_tex(), M_DARKEN, 1, H3_TRI);
        ground_blob((x0 + x1) / 2, y + 12, base + 1, 30, 12, 0.25f * day, FX_BLOB);
    }
}

static void draw_water(void)
{
    const T3Tex *w = t3_world_tex(TEX_WATER, view->time);
    if (!w) return;
    bind(w, M_BLEND_Z, 0, H3_TRI);
    for (unsigned i = 0; i < vis_n; ++i) {
        const DoomoCell *c = cell(vis_x[i], vis_y[i]);
        if (is_water(c)) water_cell(vis_x[i], vis_y[i], c, 0.84f);
    }
    for (unsigned i = 0; i < prop_count; ++i)
        if (props[i].kind == P_FOUNTAIN) { stretch_from(props[i].x, props[i].z, FOUNTAIN_STRETCH); fountain_water(&props[i]); }
    stretch = 1;
    bind(t3_cloud_tex(), M_ADD, 0, H3_TRI);
    for (unsigned i = 0; i < vis_n; ++i) {
        const DoomoCell *c = cell(vis_x[i], vis_y[i]);
        if (is_water(c)) water_sky(vis_x[i], vis_y[i], c);
    }
}

/* Mirror images in the water: pier posts, props and residents at the edge. */
static void draw_reflections(const DoomoOverworldView *v)
{
    const T3Tex *wood = t3_world_tex(TEX_WOOD_WALL, 0);
    if (wood) {
        bind(wood, M_OPAQUE, 0, H3_TRI);
        for (unsigned i = 0; i < vis_n; ++i) {
            int cx = vis_x[i], cy = vis_y[i];
            const DoomoCell *c = cell(cx, cy);
            if (c->wall || c->floor_tex != TEX_WOOD_FLOOR) continue;
            int wet = is_water(cell(cx - 1, cy)) || is_water(cell(cx + 1, cy)) || is_water(cell(cx, cy + 1));
            if (!wet) continue;
            float z = (float)floor_z(c, cx, cy);
            const DoomoCell *wc = is_water(cell(cx, cy + 1)) ? cell(cx, cy + 1) : is_water(cell(cx - 1, cy)) ? cell(cx - 1, cy) : cell(cx + 1, cy);
            float wl = water_z(wc, 0, 0);
            for (int k = 0; k < 2; ++k) {
                float px = cx * (float)CELL + (k ? CELL - 6 : 6), py = (cy + 1) * (float)CELL - 6;
                trunk(px, py, wl - 30, z + 14, 4, 4, 5);
                trunk(px, py, 2 * wl - z - 14, wl, 4, 4, 5);
            }
        }
    }
    for (int i = 0; i < v->sprite_count; ++i) {
        const DoomoBillboard *b = &v->sprites[i];
        int cx = (b->x >> 16) >> 6, cy = (b->y >> 16) >> 6;
        if (prop_of(b->img) || !is_water(cell(cx, cy + 1)) || is_water(cell(cx, cy))) continue;
        draw_billboard(b, 0, 1);
    }
}

static void draw_shadows_and_light(const DoomoOverworldView *v)
{
    bind(t3_fx_tex(), M_DARKEN, 1, H3_TRI);
    for (int i = 0; i < v->sprite_count; ++i) {
        const DoomoBillboard *b = &v->sprites[i];
        const DoomoImage *im = b->img;
        if (!im || !(b->flags & BB_SHADOW) || prop_of(im)) continue;
        int cx = (b->x >> 16) >> 6, cy = (b->y >> 16) >> 6;
        const DoomoCell *c = cell(cx, cy);
        float ground = (float)floor_z(c, cx, cy), z = b->z / 65536.0f;
        float scale = 3.0f * (b->scale ? b->scale : 256) / 256.0f;
        int radius = ow_contact_radius(((int)(im->w * scale) * 3 >> 3) + 2, (int)z - (int)ground);
        if (radius < 1) continue;
        ground_blob(b->x / 65536.0f, b->y / 65536.0f, ground + 1, radius * 1.3f, radius * 0.8f, 0.8f, FX_BLOB);
    }
    for (unsigned i = 0; i < prop_count; ++i) {
        const Prop *p = &props[i];
        float sx = -sun_dir[0] / sun_dir[2], sy = -sun_dir[1] / sun_dir[2];
        float vis = 0.35f + 0.4f * day;
        if (p->kind == P_TREE) ground_blob(p->x + sx * 30, p->y + sy * 30 + 6, p->z + 1, 60, 40, 0.45f * vis, FX_BLOB);
        if (p->kind == P_FOUNTAIN) ground_blob(p->x + sx * 8, p->y + sy * 8, p->z + 1, 78, 68, 0.5f * vis, FX_BLOB);
        if (p->kind == P_LAMP) ground_blob(p->x + sx * 40, p->y + sy * 40, p->z + 1, 14, 46, 0.3f * vis, FX_BLOB);
        if (p->kind == P_BENCH) ground_blob(p->x + sx * 10, p->y + sy * 10 - 4, p->z + 1, 54, 18, 0.45f * vis, FX_BLOB);
    }
    bird_shadows();
    float glow = night * 1.0f + dusk * 0.35f;
    if (glow > 0.05f) {
        bind(t3_fx_tex(), M_ADD, 1, H3_TRI);
        for (unsigned i = 0; i < prop_count; ++i)
            if (props[i].kind == P_LAMP) ground_glow(props[i].x + 22, props[i].y, props[i].z + 1.5f, 120, LAMP_LIGHT, 0.55f * glow);
        /* lamp-lit cells of the map glow softly too */
        for (unsigned i = 0; i < vis_n; ++i) {
            const DoomoCell *c = cell(vis_x[i], vis_y[i]);
            if (c->wall || c->light < 14 || is_water(c)) continue;
            uint32_t h = hash((uint32_t)(vis_x[i] * 17 + vis_y[i] * 59));
            if (h & 3) continue;
            ground_glow(vis_x[i] * (float)CELL + 32, vis_y[i] * (float)CELL + 32, (float)floor_z(c, vis_x[i], vis_y[i]) + 1.5f,
                        80, LAMP_LIGHT, 0.25f * glow);
        }
    }
}

static void draw_window_glow(void)
{
    float g = night * 0.95f + dusk * 0.35f;
    if (g < 0.05f) return;
    for (unsigned i = 0; i < vis_n; ++i) {
        const DoomoCell *c = cell(vis_x[i], vis_y[i]);
        if (!is_building(c) || !t3_has_glow(c->wall)) continue;
        const T3Tex *t = t3_glow_tex(c->wall, view->time);
        if (!t) continue;
        bind(t, M_ADD, 0, H3_TRI);
        glow_faces(vis_x[i], vis_y[i]);
    }
    /* the lanterns' halos */
    bind(t3_fx_tex(), M_ADD, 1, H3_SPRITE);
    for (unsigned i = 0; i < prop_count; ++i) {
        if (props[i].kind != P_LAMP) continue;
        uint8_t k = c8(g * 0.8f);
        uint8_t col[4] = {k, (uint8_t)(k * 0.8f), (uint8_t)(k * 0.5f), 128};
        stretch_from(props[i].x, props[i].z, PROP_STRETCH);
        particle(props[i].x + 22, props[i].y + 3, props[i].z + 85, 70, FX_GLOW, col, 0);
        stretch = 1;
    }
}

static void draw_particles(void)
{
    bind(t3_fx_tex(), M_BLEND, 1, H3_SPRITE);
    for (unsigned i = 0; i < prop_count; ++i)
        if (props[i].kind == P_FOUNTAIN) { stretch_from(props[i].x, props[i].z, FOUNTAIN_STRETCH); fountain_spray(&props[i]); }
    stretch = 1;
    smoke();
    falling_leaves();
    butterflies();
    bind(t3_fx_tex(), M_CUTOUT, 1, H3_SPRITE);
    blossoms();
    bind(t3_fx_tex(), M_CUTOUT, 1, H3_SPRITE);
    birds();
    bind(t3_fx_tex(), M_ADD, 1, H3_SPRITE);
    for (unsigned i = 0; i < prop_count; ++i)
        if (props[i].kind == P_FOUNTAIN) { stretch_from(props[i].x, props[i].z, FOUNTAIN_STRETCH); fountain_sparkle(&props[i]); }
    stretch = 1;
    water_glints();
    fireflies();
    hell_life();
}

static void background(void)
{
    float d = 0.3f + 0.4f * day;
    uint8_t r = c8(fogc[0] * 0.55f + 0.05f * d), g = c8(fogc[1] * 0.62f + 0.1f * d), b = c8(fogc[2] * 0.75f + 0.12f * d);
    h3_ad(pk, H3_TEST, h3_test(0, 1, 0, 1));
    h3_ad(pk, H3_ZBUF, zbuf_value);
    h3_begin(pk, H3_SPRITE);
    H3Vert a = {clip_l, clip_t, 0, 0, 1, 0, r, g, b, 128, 255}, c = a;
    c.x = clip_r; c.y = clip_b;
    h3_vert(pk, &a);
    h3_vert(pk, &c);
    cur.tex = 0; cur.mode = -1;
}

void t3_frame(H3Packet *p, const DoomoOverworldView *v, unsigned clock, T3Stats *stats)
{
    static T3Stats scratch;
    pk = p;
    st = stats ? stats : &scratch;
    memset(st, 0, sizeof *st);
    unsigned start = p->used;
    clk = clock;
    view = v;
    cur.tex = 0; cur.mode = -1; cur.prim = -1;
    if (!v || !v->map || !v->map->w || !v->map->h) return;
    map = v->map;
    ++frame_no;
    if (frame_no == 0xffff) frame_no = 1;
    check_map();
    t3_tex_begin_frame();
    int w = v->vw > 0 ? DOOMO_MIN(v->vw, 320) : 320, h = v->vh > 0 ? DOOMO_MIN(v->vh, 240) : 240;
    int vx = v->vw > 0 ? v->vx : 0, vy = v->vh > 0 ? v->vy : 0;
    clip_l = (float)(vx * T3_SCALE); clip_t = (float)(vy * T3_SCALE);
    clip_r = (float)((vx + w) * T3_SCALE); clip_b = (float)((vy + h) * T3_SCALE);
    if (clip_l < 0) clip_l = 0;
    if (clip_t < 0) clip_t = 0;
    if (clip_r > H3_W) clip_r = H3_W;
    if (clip_b > H3_H) clip_b = H3_H;
    if (clip_r <= clip_l || clip_b <= clip_t) return;
    ex = v->cx / 65536.0f;
    int fcx = v->cx >> 22, fcy = v->cy >> 22;
    float focus_z = ((unsigned)fcx < map->w && (unsigned)fcy < map->h) ? (float)floor_z(cell(fcx, fcy), fcx, fcy) : 0;
    ey = v->cy / 65536.0f + CP * TOWN_CAMERA_DISTANCE;
    ez = focus_z + 8.0f + SP * TOWN_CAMERA_DISTANCE;
    scx = (vx + 0.5f * w) * T3_SCALE;
    scy = (vy + 0.5f * h) * T3_SCALE;
    focal = w * T3_SCALE * (0.5f / 0.45f);
    guard_l = -890; guard_r = H3_W + 890; guard_t = -890; guard_b = H3_H + 890;
    setup_light(v);
    flat_light();
    h3_ad(p, H3_SCISSOR, (uint64_t)(unsigned)clip_l | (uint64_t)((unsigned)clip_r - 1) << 16 |
                         (uint64_t)(unsigned)clip_t << 32 | (uint64_t)((unsigned)clip_b - 1) << 48);
    h3_ad(p, T3_REG_TEXA, T3_TEXA);
    h3_ad(p, H3_FOGCOL, (uint64_t)c8(fogc[0] * 1.9f) | (uint64_t)c8(fogc[1] * 1.9f) << 8 | (uint64_t)c8(fogc[2] * 1.9f) << 16);
    h3_ad(p, H3_DTHE, 1);
    background();
    visible_cells(w, h);
    collect_props(v);
    draw_world();
    draw_greenery_ground();
    draw_trees();
    draw_models();
    awnings();
    draw_reflections(v);
    draw_water();
    draw_shadows_and_light(v);
    draw_window_glow();
    for (int i = 0; i < v->sprite_count; ++i)
        if (!prop_of(v->sprites[i].img)) draw_billboard(&v->sprites[i], 0, 0);
    bind(0, M_OPAQUE, 0, H3_TRI);
    flags_cloth();
    draw_particles();
    for (int i = 0; i < v->sprite_count; ++i)
        if (!prop_of(v->sprites[i].img)) draw_billboard(&v->sprites[i], 1, 0);
    h3_close(p);
    h3_ad(p, H3_SCISSOR, (uint64_t)(H3_W - 1) << 16 | (uint64_t)(H3_H - 1) << 48);
    if (t3_tex_exhausted()) p->overflow = 1;
    st->uploads = t3_tex_uploads();
    st->qwords = p->used - start;
}

void t3_shade(H3Packet *p, int x, int y, int w, int h, int level)
{
    if (level >= 15 || w <= 0 || h <= 0) return;
    if (level < 0) level = 0;
    int a = (15 - level) * 128 / 15;
    h3_ad(p, H3_TEST, h3_test(0, 1, 0, 1));
    h3_ad(p, H3_ZBUF, zbuf_value | (uint64_t)1 << 32);
    h3_ad(p, H3_ALPHA, h3_alpha(2, 1, 0, 1, 0));
    h3_begin(p, H3_SPRITE | H3_ABE);
    H3Vert a0 = {(float)(x * T3_SCALE), (float)(y * T3_SCALE), 0, 0, 1, 0, 0, 0, 0, (uint8_t)a, 255}, a1 = a0;
    a1.x = (float)((x + w) * T3_SCALE); a1.y = (float)((y + h) * T3_SCALE);
    h3_vert(p, &a0);
    h3_vert(p, &a1);
    h3_close(p);
}

unsigned t3_vram_blocks(void) { return t3_tex_blocks(); }

unsigned t3_init(unsigned tbp_base, uint64_t zbuf_reg)
{
    zbuf_value = zbuf_reg;
    baked_def = 0;
    build_clouds();
    prop_n = 0;
    static const struct { int spr; uint8_t kind; } art[] = {
        {SPR_TREE, P_TREE}, {SPR_LAMP, P_LAMP}, {SPR_BENCH, P_BENCH}, {SPR_FOUNTAIN, P_FOUNTAIN}};
    for (unsigned i = 0; i < sizeof art / sizeof art[0]; ++i) {
        int n = sprite_frames(art[i].spr);
        for (int f = 0; f < n && f < 6 && prop_n < 24; ++f) {
            const DoomoImage *im = sprite_image(art[i].spr, f);
            if (!im) continue;
            prop_img[prop_n] = im;
            prop_kind[prop_n++] = art[i].kind;
        }
    }
    return t3_tex_init(tbp_base);
}

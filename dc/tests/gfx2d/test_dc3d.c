/* test_dc3d.c - unit tests of the Dreamcast 3D batches and the overworld
 * on the host (DC7; owner: dreamcast). Built like test_dc2d.c (tee.c, the
 * software PVR swpvr.c), but the views are the Dreamcast's own
 * (dc/src/overworld.c through dc3d.c), rasterised by the software PVR.
 *
 *   camera     the focus is the viewport's centre; the camera looks north
 *              and down; a nearer point has a bigger z (1/w)
 *   clip       a polygon through the near plane is cut, every vertex in
 *              front with a finite z; one wholly behind adds nothing
 *   cover      every pixel of the viewport is opaque terrain (the depth
 *              buffer is written everywhere) on all four overworld maps
 *   order      a 2D rect drawn before the view is under it, one drawn
 *              after is on top (the marker keeps the painter's order)
 *   depth      a billboard behind a block is hidden at its feet, one in
 *              front of it shows: per pixel, through the depth buffer
 *   lift       a billboard lifted off the floor (a quest mark, a jump) at
 *              the screen's side stays over its feet: the same columns as
 *              on the ground, higher by the native runner's z / 4 pixels
 *   shade      a full-screen exact shade multiplies the view by the fitted
 *              factor; a partial one over it is the MUL fallback
 *   hold       plat_hold_frame keeps the view's polygons under new frames
 *   post       plat_post_offset moves the view with the other prims
 *   lerp       plat_pal_lerp switches the view to the lerp bank
 *   tint       the red tint pushes the picture toward red
 *   repeat     the same view twice gives the same polygons, byte for byte
 *   budget     the busiest views (every map, 400 billboards) stay inside
 *              the batch and the TA budget, nothing dropped
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "native.h"
#include "dc2d.h"
#include "dc3d.h"
#include "swpvr.h"
#include "png.h"
#include "doomo/doomo.h"
#include "doomo/map.h"
#include "doomo/textures.h"
#include "doomo/camfx.h"
#include "doomo/town_camera.h"
#include "../../../core/src/overworld_int.h"
#include "doomo/beat.h"

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); \
                           printf(__VA_ARGS__); printf("\n"); } } while (0)

static uint8_t rgb[DC2D_W * DC2D_H * 3], rgb2[DC2D_W * DC2D_H * 3];

static int x5to8(int v) { return (v << 3) | (v >> 2); }
static void pal565(uint8_t idx, int *r, int *g, int *b)
{
    uint16_t c = doomo_palette[idx];
    int g5 = (c >> 5) & 31, g6 = (g5 << 1) | (g5 >> 4);
    *r = x5to8(c & 31); *g = (g6 << 2) | (g6 >> 4); *b = x5to8((c >> 10) & 31);
}
static const uint8_t *px(const uint8_t *p, int x, int y) { return &p[(y * DC2D_W + x) * 3]; }
static int is_pal(const uint8_t *p, uint8_t idx)
{
    int r, g, b;
    pal565(idx, &r, &g, &b);
    return p[0] == r && p[1] == g && p[2] == b;
}

/* ---- a small synthetic map: grass, one tall block ---------------------------------- */
static DoomoMap tmap;
static void make_map(int w, int h)
{
    int i;
    memset(&tmap, 0, sizeof(tmap));
    tmap.w = (uint8_t)w; tmap.h = (uint8_t)h;
    tmap.ambient = 15;
    for (i = 0; i < w * h; i++) {
        DoomoCell *c = &tmap.cells[i];
        c->floor_tex = TEX_GRASS; c->ceil_tex = DOOMO_TEX_SKY; c->light = 15;
    }
}
static DoomoCell *tcell(int x, int y) { return &tmap.cells[y * tmap.w + x]; }

static void view_at(DoomoOverworldView *v, const DoomoMap *m, float cx_cells, float cy_cells)
{
    memset(v, 0, sizeof(*v));
    v->map = m;
    v->cx = (fix16)(cx_cells * 64.0f * 65536.0f);
    v->cy = (fix16)(cy_cells * 64.0f * 65536.0f);
    v->vw = DC2D_LW; v->vh = DC2D_LH;
    v->daylight = 15;
    v->time = 100;
}

static void frame(const DoomoOverworldView *v)
{
    plat_begin_frame();
    plat_clear(PAL_BLACK);
    if (v) dc2d_overworld(v);
    plat_end_frame();
}

/* a solid image for billboards */
static uint8_t solid_pix[16 * 32];
static DoomoImage solid_img;
static void make_solid(uint8_t idx)
{
    memset(solid_pix, idx, sizeof(solid_pix));
    solid_img.w = 16; solid_img.h = 32; solid_img.pix = solid_pix;
    solid_img.uid = 0;
}

/* ---- tests ---------------------------------------------------------------------------- */
static void test_camera(void)
{
    DoomoOverworldView v;
    const Dc3dCam *c;
    float sx, sy, z1, z2, sx2, sy2;
    make_map(32, 32);
    view_at(&v, &tmap, 16.5f, 16.5f);
    frame(&v);
    c = dc2d_overworld_cam();
    z1 = dc3d_project(c, 16.5f * 64, 16.5f * 64, 8.0f, &sx, &sy);
    CHECK(z1 > 0 && fabsf(sx - 320.0f) < 0.5f && fabsf(sy - 240.0f) < 0.5f,
          "camera: the focus projects to (%.1f, %.1f), want the centre (320, 240)", sx, sy);
    CHECK(fabsf(z1 - TOWN_CAMERA_DISTANCE) < 0.1f && c->focal / z1 > 0.84f,
          "camera: focus depth %.1f, magnification %.3f", z1, c->focal / z1);
    z2 = dc3d_project(c, 16.5f * 64, 13.5f * 64, 8.0f, &sx2, &sy2);
    CHECK(z2 > z1 && sy2 < sy, "camera: a point north is farther (%.0f > %.0f) and higher (%.1f < %.1f)",
          z2, z1, sy2, sy);
    z2 = dc3d_project(c, 18.5f * 64, 16.5f * 64, 8.0f, &sx2, &sy2);
    CHECK(sx2 > sx, "camera: east is to the right");
    z2 = dc3d_project(c, 16.5f * 64, 16.5f * 64, 64.0f, &sx2, &sy2);
    CHECK(z2 < z1 && sy2 < sy, "camera: a point above the focus is nearer and higher");
}

/* Both polygon ports traverse this footprint before any tile geometry is
 * built. Use floating-point projection as an independent visibility oracle,
 * including unequal subcell offsets, shoreline, tall roofs and PS1 FX zoom. */
static void test_town_footprint(void)
{
    const int focals[] = {177, 355, 710, 1420};
    const int heights[] = {-96, -16, 0, 64, 480};
    TownHeightRange z = {-16, 0};
    DoomoCell cell = {0};
    cell.flags = CELL_LIFT;
    cell.tag = (uint8_t)-12;
    town_include_cell(&z, &cell);
    cell.flags = 0; cell.wall = TEX_PASTEL_BRICK; cell.ceil_h = 60;
    town_include_cell(&z, &cell);
    CHECK(z.low == -96 && z.high == 480, "footprint: sea, lift and roof bounds");
    for (unsigned int i = 0; i < sizeof(focals) / sizeof(focals[0]); ++i) {
        int focal = focals[i], misses = 0, visible = 0, cells = 0;
        float ex = -9.75f, ey = 35.5f + 0.5298036f * TOWN_CAMERA_DISTANCE;
        float ez = 8.0f + 0.8481203f * TOWN_CAMERA_DISTANCE;
        TownFootprint f = town_footprint((int)ex, (int)ey, (int)ez, z, 320, 240, focal);
        for (int row = f.first_y; row <= f.last_y; row++) {
            int half = town_row_half(&f, row);
            cells += ((f.x + half) >> 6) - ((f.x - half) >> 6) + 1;
        }
        for (unsigned int h = 0; h < sizeof(heights) / sizeof(heights[0]); ++h) {
            for (int y = -1473; y <= 1600; y += 7) {
                float dy = (float)y - ey, dz = (float)heights[h] - ez;
                float depth = -0.5298036f * dy - 0.8481203f * dz;
                float vertical = 0.8481203f * dy - 0.5298036f * dz;
                if (depth <= 0 || fabsf(vertical * (float)focal / depth) > 120.0f) continue;
                int left = (int)ceilf(ex - 160.0f * depth / (float)focal);
                int right = (int)floorf(ex + 160.0f * depth / (float)focal);
                int row = y >> 6, half = town_row_half(&f, row);
                visible++;
                if (row < f.first_y || row > f.last_y ||
                    (left >> 6) < ((f.x - half) >> 6) ||
                    (right >> 6) > ((f.x + half) >> 6)) misses++;
            }
        }
        CHECK(visible > 50 && misses == 0, "footprint: focal %d missed %d of %d spans", focal, misses, visible);
        if (focal == 355)
            CHECK(cells <= 288, "footprint: %d candidate cells with a 480-unit roof and a deep lift", cells);
    }
}

static void test_clip(void)
{
    Dc3dCam c;
    Dc3dIn q[4];
    const DcBatch *b;
    int i, n0, ok = 1;
    uint32_t cl0 = dc3d_stats.clipped;
    memset(&c, 0, sizeof(c));
    c.rx = 1.0f; c.dz = -1.0f; c.fy = -1.0f;            /* looking north, level */
    c.cx = 320; c.cy = 240; c.focal = 400;
    c.vx0 = 0; c.vy0 = 0; c.vx1 = 640; c.vy1 = 480;
    memset(q, 0, sizeof(q));
    /* a floor quad from behind the eye to far in front of it */
    q[0].x = -50; q[0].y = -500; q[0].z = -20;
    q[1].x = 50;  q[1].y = -500; q[1].z = -20;
    q[2].x = 50;  q[2].y = 100;  q[2].z = -20;
    q[3].x = -50; q[3].y = 100;  q[3].z = -20;
    for (i = 0; i < 4; i++) { q[i].argb = 0xFF808080u; q[i].u = (float)(i & 1); q[i].v = (float)(i >> 1); }
    plat_begin_frame();
    dc3d_seg_begin(0, 0, DC2D_LW, DC2D_LH);
    b = dc3d_batch(dc3d_cur_slot());
    n0 = b->np;
    CHECK(dc3d_add(&c, DC3D_OPAQUE, -1, q, 4) == 1, "clip: the quad was not added");
    CHECK(dc3d_stats.clipped == cl0 + 1, "clip: not counted as clipped");
    if (b->np == n0 + 1) {
        const DcPoly *p = &b->p[n0];
        for (i = 0; i < p->nv; i++) {
            const DcVert *v = &b->v[p->first + (uint32_t)i];
            if (!(v->z > 0.0f && v->z <= DC3D_ZK / DC3D_ZNEAR + 1e-3f) || !isfinite(v->x) || !isfinite(v->y)) ok = 0;
        }
        CHECK(ok && p->nv == 4, "clip: %d vertices, all in front with a finite z: %d", p->nv, ok);
    }
    for (i = 0; i < 4; i++) q[i].y = 200;               /* wholly behind */
    q[0].y = q[1].y = 300;
    CHECK(dc3d_add(&c, DC3D_OPAQUE, -1, q, 4) == 0, "clip: a quad behind the eye was added");
    dc3d_seg_end();
    plat_end_frame();
}

static int covered_pixels(void)
{
    const float *z = swpvr_zbuf();
    int i, n = 0;
    for (i = 0; i < DC2D_W * DC2D_H; i++) n += z[i] > 0.001f;
    return n;
}

static void test_cover(void)
{
    static const int maps[4] = { MAPID_HAHALAND, MAPID_HAHALAND_INVADED, MAPID_HELLVILE, MAPID_PARK_UNITED };
    static const float spots[4][2] = { {0.3f, 0.3f}, {0.5f, 0.5f}, {0.8f, 0.7f}, {0.05f, 0.95f} };
    int m, k;
    for (m = 0; m < 4; m++) {
        map_load(maps[m]);
        for (k = 0; k < 4; k++) {
            DoomoOverworldView v;
            int n;
            view_at(&v, &doomo_map, doomo_map.w * spots[k][0], doomo_map.h * spots[k][1]);
            v.daylight = (uint8_t)(k * 5);
            frame(&v);
            swpvr_render(dc2d_last(), rgb);
            n = covered_pixels();
            CHECK(n == DC2D_W * DC2D_H, "cover: map %d spot %d: %d of %d pixels have terrain",
                  maps[m], k, n, DC2D_W * DC2D_H);
            if (n != DC2D_W * DC2D_H && getenv("DC7_DUMP")) {
                const float *z = swpvr_zbuf();
                int i, xmin = 9999, xmax = -1, ymin = 9999, ymax = -1;
                char path[64];
                for (i = 0; i < DC2D_W * DC2D_H; i++)
                    if (z[i] <= 0.001f) {
                        int x = i % DC2D_W, y = i / DC2D_W;
                        rgb[i * 3] = 255; rgb[i * 3 + 1] = 0; rgb[i * 3 + 2] = 255;
                        if (x < xmin) xmin = x;
                        if (x > xmax) xmax = x;
                        if (y < ymin) ymin = y;
                        if (y > ymax) ymax = y;
                    }
                printf("  uncovered box (%d,%d)-(%d,%d)\n", xmin, ymin, xmax, ymax);
                snprintf(path, sizeof(path), "cover_%d_%d.png", maps[m], k);
                png_write_rgb(path, rgb, DC2D_W, DC2D_H);
            }
            CHECK(dc3d_stats.polys > 100 && dc3d_stats.bytes < DC3D_SEG_BUDGET,
                  "cover: map %d spot %d: %u polygons, %u bytes", maps[m], k, dc3d_stats.polys, dc3d_stats.bytes);
        }
    }
}

/* Inspect the actual four vertices of a ground tile after projection. Its
 * (0,0) UV at world (x,y,z) distinguishes its NW corner from adjacent tiles. */
static int ground_colours(int x, int y, int z, uint32_t colour[4])
{
    const DcBatch *b = dc3d_batch(dc3d_cur_slot());
    float sx, sy;
    dc3d_project(dc2d_overworld_cam(), x * 64.0f, y * 64.0f, (float)z, &sx, &sy);
    for (int p = 0; p < b->np; p++) {
        const DcPoly *poly = &b->p[p];
        const DcVert *a = &b->v[poly->first];
        if (poly->mode != DC3D_OPAQUE || poly->nv != 4) continue;
        for (int i = 0; i < 4; i++) {
            if (a[i].u != 0.0f || a[i].v != 0.0f ||
                fabsf(a[i].x - sx) > 0.01f || fabsf(a[i].y - sy) > 0.01f) continue;
            for (int j = 0; j < 4; j++)
                colour[(a[j].u > 0.5f) + 2 * (a[j].v > 0.5f)] = a[j].argb;
            return 1;
        }
    }
    return 0;
}

static void test_ground_contact(void)
{
    DoomoOverworldView v;
    uint32_t clear[4] = {0}, shaded[4] = {0}, north[4] = {0};
    make_map(32, 32);
    view_at(&v, &tmap, 16.5f, 16.5f);
    frame(&v);
    CHECK(ground_colours(16, 16, 0, clear), "contact: missing ground");
    tcell(15, 15)->wall = TEX_PASTEL_BRICK;
    tcell(15, 15)->ceil_h = 8;
    frame(&v);
    CHECK(ground_colours(16, 16, 0, shaded), "contact: missing receiver");
    CHECK((shaded[0] & 255) + 40 < (clear[0] & 255), "contact: southeast of a wall stays bright");
    CHECK(!memcmp(shaded+1, clear+1, 3*sizeof(*clear)), "contact: wall darkened unoccluded corners");
    CHECK(ground_colours(16, 15, 0, north) && north[2] == shaded[0],
          "contact: the same corner has a seam between two floors");
    tcell(15, 15)->ceil_h = 1;
    frame(&v);
    CHECK(ground_colours(16, 16, 0, north) &&
          (north[0] & 255) > (shaded[0] & 255) && (north[0] & 255) < (clear[0] & 255),
          "contact: a curb must cast a weaker shadow than a wall");
    tcell(16, 16)->flags = CELL_PORTAL;
    frame(&v);
    CHECK(ground_colours(16, 16, 0, shaded) && !memcmp(shaded, clear, sizeof(shaded)),
          "contact: an emissive portal received ground shade");
}

static void test_order(void)
{
    DoomoOverworldView v;
    make_map(32, 32);
    view_at(&v, &tmap, 16.5f, 16.5f);
    plat_begin_frame();
    plat_clear(PAL_BLACK);
    dc2d_rect(10, 10, 20, 20, PAL_WHITE);       /* under the view */
    dc2d_overworld(&v);
    dc2d_rect(100, 100, 20, 20, PAL_WHITE);     /* over it */
    plat_end_frame();
    swpvr_render(dc2d_last(), rgb);
    CHECK(!is_pal(px(rgb, 40, 40), PAL_WHITE), "order: a rect drawn before the view shows through");
    CHECK(is_pal(px(rgb, 220, 220), PAL_WHITE), "order: a rect drawn after the view is not on top");
}

static void test_depth(void)
{
    DoomoOverworldView v;
    DoomoBillboard bb[2];
    const Dc3dCam *c;
    float sx, sy;
    int x, y;
    uint8_t col = PAL_RAMP(RAMP_VAPE, 5);
    make_map(32, 32);
    tcell(16, 14)->wall = TEX_PASTEL_BRICK;
    tcell(16, 14)->ceil_h = 12;                 /* a 96-unit block over cell (16, 14) */
    make_solid(col);
    memset(bb, 0, sizeof(bb));
    bb[0].x = (fix16)(16.5f * 64 * 65536); bb[0].y = (fix16)(13.6f * 64 * 65536);   /* behind it */
    bb[1].x = (fix16)(16.5f * 64 * 65536); bb[1].y = (fix16)(15.5f * 64 * 65536);   /* in front */
    bb[0].img = bb[1].img = &solid_img;
    bb[0].scale = bb[1].scale = 256;
    bb[0].flags = bb[1].flags = BB_FULLBRIGHT;
    view_at(&v, &tmap, 16.5f, 16.5f);
    v.sprites = bb; v.sprite_count = 2;
    frame(&v);
    swpvr_render(dc2d_last(), rgb);
    c = dc2d_overworld_cam();
    dc3d_project(c, 16.5f * 64, 13.6f * 64, 8.0f, &sx, &sy);     /* the hidden one's legs */
    x = (int)sx; y = (int)sy;
    CHECK(!is_pal(px(rgb, x, y), col), "depth: the billboard behind the block shows at its feet (%d, %d)", x, y);
    dc3d_project(c, 16.5f * 64, 15.5f * 64, 30.0f, &sx, &sy);    /* the front one's body */
    x = (int)sx; y = (int)sy;
    CHECK(is_pal(px(rgb, x, y), col), "depth: the billboard in front of the block is hidden at (%d, %d)", x, y);
}

/* the columns and the lowest row of colour idx in rgb[] (-1: none) */
static void extent(uint8_t idx, int *x0, int *x1, int *y1)
{
    int x, y;
    *x0 = DC2D_W; *x1 = -1; *y1 = -1;
    for (y = 0; y < DC2D_H; y++)
        for (x = 0; x < DC2D_W; x++)
            if (is_pal(px(rgb, x, y), idx)) {
                if (x < *x0) *x0 = x;
                if (x > *x1) *x1 = x;
                if (y > *y1) *y1 = y;
            }
}

static void test_lift(void)
{
    DoomoOverworldView v;
    DoomoBillboard bb;
    uint8_t col = PAL_RAMP(RAMP_VAPE, 5);
    int side, ax0, ax1, ay1, bx0, bx1, by1;
    make_map(32, 32);
    make_solid(col);
    for (side = -1; side <= 1; side += 2) {
        memset(&bb, 0, sizeof(bb));
        bb.x = (fix16)((16.5f + 6.0f * (float)side) * 64 * 65536);   /* near the screen's side */
        bb.y = (fix16)(16.5f * 64 * 65536);
        bb.img = &solid_img;
        bb.scale = 256;
        bb.flags = BB_FULLBRIGHT;
        view_at(&v, &tmap, 16.5f, 16.5f);
        v.sprites = &bb; v.sprite_count = 1;
        frame(&v);
        swpvr_render(dc2d_last(), rgb);
        extent(col, &ax0, &ax1, &ay1);
        bb.z = (fix16)(108 * 65536);                                 /* the quest mark's height */
        frame(&v);
        swpvr_render(dc2d_last(), rgb);
        extent(col, &bx0, &bx1, &by1);
        CHECK(ax1 >= 0 && bx1 >= 0 && abs(bx0 - ax0) <= 1 && abs(bx1 - ax1) <= 1,
              "lift: side %d: the lifted billboard spans x %d..%d, on the ground %d..%d",
              side, bx0, bx1, ax0, ax1);
        /* Lift is 3/4 of the world height at the new camera depth. */
        const Dc3dCam *c = dc2d_overworld_cam();
        float screen_x, screen_y;
        float depth = dc3d_project(c, (float)bb.x / 65536, (float)bb.y / 65536,
                                   0, &screen_x, &screen_y);
        float expected = 81.0f * c->focal / depth;
        CHECK(fabsf((float)(ay1 - by1) - expected) < 2,
              "lift: side %d lifted %d pixels, projected %.1f", side, ay1 - by1, expected);
    }
}

static void test_shade(void)
{
    DoomoOverworldView v;
    int i, bad = 0, n = 0;
    uint32_t f = dc2d_shade_argb(8), fb0;
    make_map(32, 32);
    view_at(&v, &tmap, 16.5f, 16.5f);
    frame(&v);
    swpvr_render(dc2d_last(), rgb);
    plat_begin_frame();
    plat_clear(PAL_BLACK);
    dc2d_overworld(&v);
    dc2d_shade_rect(0, 0, DC2D_LW, DC2D_LH, 8);
    plat_end_frame();
    swpvr_render(dc2d_last(), rgb2);
    for (i = 0; i < DC2D_W * DC2D_H; i += 97) {
        int k;
        for (k = 0; k < 3; k++) {
            int want = rgb[i * 3 + k] * (int)((f >> (16 - 8 * k)) & 255u) / 255;
            if (abs(rgb2[i * 3 + k] - want) > 12) bad++;
        }
        n++;
    }
    CHECK(bad == 0, "shade: %d of %d samples off the fitted factor", bad, n * 3);
    fb0 = dc2d_stats.shade_fallbacks;
    plat_begin_frame();
    plat_clear(PAL_BLACK);
    dc2d_overworld(&v);
    dc2d_shade_rect(40, 40, 100, 50, 8);
    plat_end_frame();
    CHECK(dc2d_stats.shade_fallbacks == fb0 + 1, "shade: a partial shade over the view is not the multiply");
}

static void test_hold(void)
{
    DoomoOverworldView v;
    make_map(32, 32);
    view_at(&v, &tmap, 12.5f, 20.5f);
    frame(&v);
    swpvr_render(dc2d_last(), rgb);
    plat_begin_frame();
    CHECK(dc2d_hold_frame(1) == 1, "hold: not held");
    plat_end_frame();
    swpvr_render(dc2d_last(), rgb2);
    CHECK(memcmp(rgb, rgb2, sizeof(rgb)) == 0, "hold: the held view differs");
    plat_begin_frame();                         /* two more frames: the batches turn over */
    plat_end_frame();
    plat_begin_frame();
    plat_end_frame();
    swpvr_render(dc2d_last(), rgb2);
    CHECK(memcmp(rgb, rgb2, sizeof(rgb)) == 0, "hold: the held view changed after two frames");
    plat_begin_frame();
    CHECK(dc3d_seg_begin(0, 0, 16, 16), "hold: could not start a second view");
    dc3d_seg_end();
    plat_end_frame();
    CHECK(dc2d_hold_frame(1) == 1 && dc3d_batch(DC3D_HELD)->nseg == 2,
          "hold: the new view was not captured with the old one");
    CHECK(dc2d_hold_frame(1) == 1 && dc3d_batch(DC3D_HELD)->nseg == 2,
          "hold: recapture duplicated a 3D segment");
    plat_begin_frame();
    dc2d_shade_rect(0, 0, DC2D_LW, DC2D_LH, 10);  /* a full shade copies the held view */
    plat_end_frame();
    swpvr_render(dc2d_last(), rgb2);
    CHECK(memcmp(rgb, rgb2, sizeof(rgb)) != 0 && covered_pixels() == DC2D_W * DC2D_H,
          "hold: the shaded copy of the held view is missing");
    dc2d_hold_frame(0);
}

static void test_post(void)
{
    DoomoOverworldView v;
    int x, y, bad = 0;
    make_map(32, 32);
    view_at(&v, &tmap, 16.5f, 16.5f);
    frame(&v);
    swpvr_render(dc2d_last(), rgb);
    plat_begin_frame();
    plat_clear(PAL_BLACK);
    dc2d_overworld(&v);
    dc2d_post_offset(3, 2);
    plat_end_frame();
    swpvr_render(dc2d_last(), rgb2);
    for (y = 100; y < 400; y += 7)
        for (x = 100; x < 500; x += 11)
            if (memcmp(px(rgb, x, y), px(rgb2, x + 6, y + 4), 3) != 0) bad++;
    CHECK(bad == 0, "post: %d samples not moved by (6, 4) pixels", bad);
}

static void test_lerp(void)
{
    DoomoOverworldView v;
    const DcFrame *f;
    int i, flagged = 0;
    make_map(32, 32);
    view_at(&v, &tmap, 16.5f, 16.5f);
    plat_begin_frame();
    plat_clear(PAL_BLACK);
    dc2d_overworld(&v);
    dc2d_pal_lerp(PAL_LERP_NONE + 1, 8);
    plat_end_frame();
    f = dc2d_last();
    for (i = 0; i < f->n; i++)
        if (f->prims[i].mode == DC2D_VIEW3D && (f->prims[i].flags & DC2D_PF_LERP)) flagged++;
    CHECK(flagged == 1 && f->lerp, "lerp: the view's marker is not on the lerp bank");
}

static void mean_rgb(const uint8_t *p, double *m)
{
    int i;
    m[0] = m[1] = m[2] = 0;
    for (i = 0; i < DC2D_W * DC2D_H; i++) { m[0] += p[i * 3]; m[1] += p[i * 3 + 1]; m[2] += p[i * 3 + 2]; }
    for (i = 0; i < 3; i++) m[i] /= DC2D_W * DC2D_H;
}

static void test_tint(void)
{
    DoomoOverworldView v;
    double a[3], b[3];
    make_map(32, 32);
    view_at(&v, &tmap, 16.5f, 16.5f);
    frame(&v);
    swpvr_render(dc2d_last(), rgb);
    v.tint = TINT_RED; v.tint_level = 8;
    frame(&v);
    swpvr_render(dc2d_last(), rgb2);
    mean_rgb(rgb, a);
    mean_rgb(rgb2, b);
    CHECK(b[0] - b[1] > a[0] - a[1] + 20.0, "tint: red minus green %.1f -> %.1f", a[0] - a[1], b[0] - b[1]);
}

static void test_repeat(void)
{
    static DcVert v1[DC3D_MAX_VERTS];
    DoomoOverworldView v;
    const DcBatch *b;
    int n1;
    map_load(MAPID_HELLVILE);
    view_at(&v, &doomo_map, 20.5f, 20.5f);
    frame(&v);
    b = dc3d_batch(dc3d_cur_slot());           /* the frame just shown */
    n1 = b->nv;
    memcpy(v1, b->v, (size_t)n1 * sizeof(DcVert));
    frame(&v);
    frame(&v);
    b = dc3d_batch(dc3d_cur_slot());
    CHECK(b->nv == n1 && memcmp(v1, b->v, (size_t)n1 * sizeof(DcVert)) == 0,
          "repeat: the same view gave different polygons (%d vs %d vertices)", b->nv, n1);
}

static void test_budget(void)
{
    static DoomoBillboard bb[400];
    static const int maps[4] = { MAPID_HAHALAND, MAPID_HAHALAND_INVADED, MAPID_HELLVILE, MAPID_PARK_UNITED };
    int m, i;
    uint32_t drop0 = dc3d_stats.dropped, d2 = dc2d_stats.dropped, worst = 0, worstp = 0;
    make_solid(PAL_WHITE);
    for (m = 0; m < 4; m++) {
        DoomoOverworldView v;
        map_load(maps[m]);
        view_at(&v, &doomo_map, doomo_map.w * 0.5f, doomo_map.h * 0.5f);
        for (i = 0; i < 400; i++) {
            memset(&bb[i], 0, sizeof(bb[i]));
            bb[i].x = v.cx + (fix16)(((i % 20) - 10) * 40) * 65536;
            bb[i].y = v.cy + (fix16)(((i / 20) - 12) * 30) * 65536;
            bb[i].img = &solid_img;
            bb[i].scale = 256;
            bb[i].flags = BB_SHADOW;
        }
        v.sprites = bb; v.sprite_count = 400;
        frame(&v);
        if (dc3d_stats.bytes > worst) worst = dc3d_stats.bytes;
        if (dc3d_stats.polys > worstp) worstp = dc3d_stats.polys;
    }
    printf("budget: worst view %u polygons, %u TA bytes (budget %u); total built %u, culled %u, clipped %u\n",
           worstp, worst, DC3D_SEG_BUDGET, dc3d_stats.segs, dc3d_stats.culled, dc3d_stats.clipped);
    CHECK(dc3d_stats.dropped == drop0, "budget: %u polygons dropped", dc3d_stats.dropped - drop0);
    CHECK(dc2d_stats.dropped == d2, "budget: %u 2D prims dropped", dc2d_stats.dropped - d2);
}

/* the texture sort: stable grouping by (mode, texture), through the hash; more kinds than it holds leave the order */
static int sort_run(int kinds, int per)
{
    DcBatch *b;
    int i, j, n = kinds * per, groups = 0, last = -1, seen[400];
    plat_begin_frame();
    CHECK(dc3d_seg_begin(0, 0, 320, 240), "sort: a segment opens");
    for (j = 0; j < per; j++)                       /* round robin: the worst order for the headers */
        for (i = 0; i < kinds; i++) {
            DcVert *v = dc3d_poly(DC3D_OPAQUE, i, 3);
            if (v) memset(v, 0, 3 * sizeof(*v));
        }
    b = dc3d_batch(dc3d_cur_slot());
    CHECK(b->np >= n, "sort: %d polygons built, %d wanted", b->np, n);
    dc3d_sort_from(b->np - n);
    memset(seen, 0, sizeof(seen));
    for (i = b->np - n; i < b->np; i++) {
        int t = b->p[i].tex;
        if (t != last) { groups++; last = t; }
        seen[t]++;
    }
    for (i = 0; i < kinds; i++) CHECK(seen[i] == per, "sort: texture %d kept %d of %d polygons", i, seen[i], per);
    dc3d_seg_end();
    plat_end_frame();
    return groups;
}

static void test_sort(void)
{
    int g;
    g = sort_run(100, 2);                           /* above the old 96 kinds */
    CHECK(g == 100, "sort: 100 textures give %d header runs, want 100", g);
    g = sort_run(300, 1);                           /* above 256: the order is left as it was */
    CHECK(g == 300, "sort: 300 kinds give %d runs", g);
    g = sort_run(40, 3);
    CHECK(g == 40, "sort: 40 textures x 3 give %d runs, want 40", g);
}

/* DC6D: the textures a segment remembers (the LRU marks): the distinct ones in order of first appearance,
 * a slot beyond the stamp table included, no more than DC3D_SEG_TEX with tex_more set; a stamp per slot
 * must not leak from one segment into the next */
static void seg_of(const int *tex, int n, const DcSeg **out, int *idx)
{
    DcBatch *b;
    int i;
    CHECK(dc3d_seg_begin(0, 0, 320, 240), "segtex: a segment opens");
    for (i = 0; i < n; i++) {
        DcVert *v = dc3d_poly(DC3D_OPAQUE, tex[i], 3);
        if (v) memset(v, 0, 3 * sizeof(*v));
    }
    b = dc3d_batch(dc3d_cur_slot());
    *idx = b->nseg - 1;
    dc3d_seg_end();
    *out = &b->seg[*idx];
}

static void test_seg_textures(void)
{
    static const int a[] = { 5, 3, 5, 9, 3, 200, 2500, 7, 2500, 5, -1, 7 };   /* -1: untextured, not remembered */
    static const int want[] = { 5, 3, 9, 200, 2500, 7 };
    static const int b[] = { 3, 7, 3 };
    int many[100], i, idx;
    const DcSeg *s;
    plat_begin_frame();
    seg_of(a, 12, &s, &idx);
    CHECK(s->ntex == 6 && !s->tex_more, "segtex: %d textures (want 6), more %d", s->ntex, s->tex_more);
    for (i = 0; i < 6 && i < s->ntex; i++) CHECK(s->tex[i] == want[i], "segtex: entry %d is %d, want %d", i, s->tex[i], want[i]);
    seg_of(b, 3, &s, &idx);                         /* the next segment starts with an empty set */
    CHECK(s->ntex == 2 && s->tex[0] == 3 && s->tex[1] == 7, "segtex: the second segment has %d textures (%d %d), want 3 7",
          s->ntex, s->tex[0], s->tex[1]);
    for (i = 0; i < 100; i++) many[i] = 10 + i;
    seg_of(many, 100, &s, &idx);                    /* more than it can hold */
    CHECK(s->ntex == DC3D_SEG_TEX && s->tex_more, "segtex: 100 textures give %d, more %d", s->ntex, s->tex_more);
    for (i = 0; i < DC3D_SEG_TEX && i < s->ntex; i++) CHECK(s->tex[i] == 10 + i, "segtex: entry %d is %d", i, s->tex[i]);
    plat_end_frame();
}

/* DC6D: a view call that shows an earlier segment again: only a marker, over the stored viewport */
static int markers_of(const DcFrame *f, int slot, int seg)
{
    int i, n = 0;
    for (i = 0; i < f->n; i++)
        if (f->prims[i].mode == DC2D_VIEW3D && dc3d_marker_slot(&f->prims[i]) == slot && dc3d_marker_seg(&f->prims[i]) == seg) n++;
    return n;
}

static void test_seg_repeat(void)
{
    static const int t[] = { 4, 4, 6 };
    const DcSeg *s;
    int idx, slot, n;
    plat_begin_frame();
    seg_of(t, 3, &s, &idx);
    slot = dc3d_cur_slot();
    plat_end_frame();
    plat_begin_frame();                             /* the next frame: that segment is in the other slot */
    n = (int)dc3d_stats.segs;
    CHECK(dc3d_cur_slot() != slot, "repeat: the next frame builds in slot %d", dc3d_cur_slot());
    CHECK(dc3d_seg_repeat(slot, idx) == 1, "repeat: the earlier segment cannot be shown again");
    CHECK(dc3d_seg_repeat(slot, idx + 1) == 0, "repeat: a segment that does not exist was shown");
    CHECK(dc3d_seg_repeat(dc3d_cur_slot(), 0) == 0, "repeat: the segment being built was shown");
    CHECK(dc3d_seg_repeat(DC3D_HELD, 0) == 0, "repeat: the held batch was shown");
    CHECK((int)dc3d_stats.segs == n, "repeat: a repeat counted as a built segment");
    plat_end_frame();
    CHECK(markers_of(dc2d_last(), slot, idx) == 1, "repeat: %d markers in the list, want 1", markers_of(dc2d_last(), slot, idx));
}

/* Exercise the actual Story camera at the map edges. The flat renderer's
 * 16-pixel tile clamp used to leave the hero offscreen along the west shore. */
static void test_follow_shores(void)
{
    static const int shore[8][2] = {{0,1},{2,1},{1,0},{1,2},{0,0},{2,0},{0,2},{2,2}};
    DoomoOverworldView view;
    extern void ow_view_fill(DoomoOverworldView *);
    setenv("DC7_OW", "dc", 1);
    doomo_init();
    scene_set(&SCENE_STORY, STORY_ARG_VISIT_HELLVILE);
    for (int i = 0; i < 8; i++) {
        ow.px = ((doomo_map.w - 1) * shore[i][0] / 2) * OW_CELL + OW_CELL / 2;
        ow.py = ((doomo_map.h - 1) * shore[i][1] / 2) * OW_CELL + OW_CELL / 2;
        ow.camx = ow.px; ow.camy = ow.py;
        for (int t = 0; t < 12; t++) {
            plat_begin_frame(); doomo_frame(0); plat_end_frame();
        }
        ow_view_fill(&view);
        const DoomoBillboard *player = &view.sprites[view.sprite_count - 1];
        const Dc3dCam *c = dc2d_overworld_cam();
        float x, y;
        float depth = dc3d_project(c, (float)player->x / 65536, (float)player->y / 65536,
                                   (float)player->z / 65536, &x, &y);
        float scale = 3.0f * c->focal / depth;
        float w = player->img->w * scale, h = player->img->h * scale;
        CHECK(player->x == (ow.px / OWQ) * 65536 && player->y == (ow.py / OWQ) * 65536 &&
              x - w / 2 >= 0 && x + w / 2 <= DC2D_W && y - h >= 0 && y <= DC2D_H,
              "shore %d: player rectangle (%.0f,%.0f) to (%.0f,%.0f)", i, x-w/2, y-h, x+w/2, y);
    }
    ow_cam(CAM_PAN_TO, 22 | (15 << 8));
    for (int t = 0; t < 16; t++) {
        plat_begin_frame(); doomo_frame(0); plat_end_frame();
    }
    ow_view_fill(&view);
    CHECK(view.cx == (22 * 64 + 32) * 65536 && view.cy == (15 * 64 + 32) * 65536,
          "shore: scripted pan missed its target");
}

int main(void)
{
    NatOptions o;
    memset(&o, 0, sizeof(o));
    o.w = 320; o.h = 240; o.save_dir = "."; o.seed = 1; o.quiet = 1;
    nat_init(&o);
    test_camera();
    test_town_footprint();
    test_clip();
    test_cover();
    test_order();
    test_depth();
    test_ground_contact();
    test_lift();
    test_shade();
    test_hold();
    test_post();
    test_lerp();
    test_tint();
    test_repeat();
    test_budget();
    test_sort();
    test_seg_textures();
    test_seg_repeat();
    test_follow_shores();
    printf("dc3d tests: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}

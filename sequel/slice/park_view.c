/* North-up chase camera. Tile corners, structures, flags and the resident
 * share a camera transform. Only the 240x109 field is rasterized. */
#include "park_view.h"
#include "slice.h"
#include "doomo/palette.h"
#include "doomo/platform.h"

#ifdef DOOMO_PLATFORM_GBA
#include "video_int.h"
#define PARK_HOT IWRAM_CODE
#else
#define PARK_HOT
#endif

enum { CELL = HOOF_SLICE_CELL, TOP = 15, BOTTOM = 124, WIDTH = 240,
       HORIZON = 27, FOCAL = 136, ARM = 176, CAMERA_HEIGHT = 94,
       NEAR_Z = 68, FAR_Z = 850, RECIP_SIZE = 1024 };
#define COL(r, s) PAL_RAMP(RAMP_##r, s)
typedef struct { int x, y; } Point;
typedef struct { int x, y, z; } World;
typedef struct { int x, step, end, index, dir; } Edge;

static int camera_x, camera_y, camera_z;
static uint16_t reciprocal[RECIP_SIZE], scale[RECIP_SIZE];
static char tile[HOOF_SLICE_H][HOOF_SLICE_W];
static int8_t height[HOOF_SLICE_H + 1][HOOF_SLICE_W + 1];
/* Each link includes its own column when that cell has something to draw. */
typedef struct {
    uint8_t surface, shrub;
    uint8_t last_surface, paint; /* end of the level strip and its palette index */
    int8_t mark_height;
} Column;
static Column next_column[HOOF_SLICE_H][HOOF_SLICE_W + 1];
static int anchor[HOOF_PLACES][2];


static int min(int a, int b) { return a < b ? a : b; }
static int max(int a, int b) { return a > b ? a : b; }

static int grass_tuft(int x, int y) { return (x * 11 + y * 7) % 5 == 0; }

static int shrub(int col, int row)
{
    if (tile[row][col] != '#') return 0;
    if (row>=9 && row<=10 && col>=9 && col<=10) return 0;
    return row < 11 || row > 12 || !((col >= 2 && col <= 4) || (col >= 19 && col <= 21));
}

static uint8_t terrain_paint(char t)
{
    switch (t) {
    case '=': case 'L': case 'H': case 'M': return COL(PEACH,6);
    case ':': return COL(STONE,5);
    case ',': case 'E': case 'S': case 'O': return COL(WOOD,6);
    case '~': return COL(SKY,4);
    default: return 0;
    }
}

void hoof_park_prepare(void)
{
    for (int i = 1; i < RECIP_SIZE; ++i) {
        reciprocal[i] = 32768 / i;
        if (i >= NEAR_Z) scale[i] = (FOCAL * 4096 + i / 2) / i;
    }
    for (int y = 0; y <= (int)HOOF_SLICE_H; ++y)
        for (int x = 0; x <= (int)HOOF_SLICE_W; ++x) {
            height[y][x] = hoof_slice_ground(x * CELL, y * CELL);
            if (x < (int)HOOF_SLICE_W && y < (int)HOOF_SLICE_H)
                tile[y][x] = hoof_slice_tile(x, y);
        }
    /* Flat, unmarked grass already has the background color. Index painted
     * ground and hedge cells separately so both passes can skip directly
     * to their next column while preserving the painter order. */
    for (int y = 0; y < (int)HOOF_SLICE_H; ++y) {
        Column next = {HOOF_SLICE_W, HOOF_SLICE_W, HOOF_SLICE_W, 0, 0};
        next_column[y][HOOF_SLICE_W] = next;
        for (int x = HOOF_SLICE_W - 1; x >= 0; --x) {
            char t = tile[y][x];
            int h = height[y][x];
            int level = h == height[y][x+1] && h == height[y+1][x] && h == height[y+1][x+1];
            if ((t != '.' && t != '#') || (t == '.' && grass_tuft(x, y)) || !level)
                next.surface = x;
            if (shrub(x, y)) next.shrub = x;
            /* Equal-height, equally painted tiles share the exact projected
             * edge. Only their outer edges need scan conversion. */
            uint8_t adjacent = next.paint;
            next.paint = terrain_paint(t);
            if (x+1 == HOOF_SLICE_W || !level || !next.paint || next.paint != adjacent ||
                h != height[y][x+2] || h != height[y+1][x+2])
                next.last_surface = x;
            if (next.paint == COL(PEACH,6))
                next.mark_height = hoof_slice_ground(x*CELL+19,y*CELL+39);
            else if (t == '~' || t == ':' || t == ',')
                next.mark_height = hoof_slice_ground(x*CELL+21,y*CELL+25);
            else next.mark_height = 0;
            next_column[y][x] = next;
        }
    }
    for (int i = 0; i < HOOF_PLACES; ++i)
        hoof_slice_anchor((HoofSlicePlace)i, &anchor[i][0], &anchor[i][1]);
}

static Point project(int x, int y, int z)
{
    int depth = camera_y - y;
    int k = scale[max(NEAR_Z, min(depth, RECIP_SIZE - 1))];
    return (Point){120 + (((x - camera_x) * k) >> 12),
                   HORIZON + (((camera_z - z) * k) >> 12)};
}

static PARK_HOT void advance(Edge *e, const Point *p, int n, int y)
{
    Point a, b;
    do {
        a = p[e->index];
        e->index += e->dir;
        if (e->index < 0) e->index = n - 1;
        if (e->index == n) e->index = 0;
        b = p[e->index];
    } while (b.y <= y);
    int dy = b.y - a.y;
    e->step = ((b.x - a.x) * reciprocal[dy]) >> 7;
    e->x = a.x * 256 + 128 + (y - a.y) * e->step;
    e->end = b.y;
}

#ifdef DOOMO_PLATFORM_GBA
/* Mode 4 ignores byte writes. Mask only partial words, then fill all the
 * aligned interior pixels with word stores. The convex rasterizer clips
 * both ends before calling this inner loop. */
static inline __attribute__((always_inline, target("arm"))) void
fill_span(volatile uint32_t *row, int x0, int x1, uint32_t ink)
{
    volatile uint32_t *p = row + (x0 >> 2), *end = row + (x1 >> 2);
    uint32_t first = 0xffffffffu << ((x0 & 3) * 8);
    uint32_t last = ~(0xffffffffu << ((x1 & 3) * 8));
    if (p == end) {
        uint32_t mask = first & last;
        *p = (*p & ~mask) | (ink & mask);
        return;
    }
    if (x0 & 3) { *p = (*p & ~first) | (ink & first); ++p; }
    while (p < end) {
        *p = ink;
        ++p;
    }
    if (last) *end = (*end & ~last) | (ink & last);
}

static PARK_HOT void fill_band(int y, int end, int ax, int bx, int da, int db, uint32_t ink)
{
    volatile uint32_t *row = (volatile uint32_t *)gba_back + y * (WIDTH / 4);
    for (; y < end; ++y) {
        int x0 = max(0, min(ax, bx) >> 8), x1 = min(WIDTH, max(ax, bx) >> 8);
        if (x1 > x0) fill_span(row, x0, x1, ink);
        ax += da;
        bx += db;
        row += WIDTH / 4;
    }
}

/* A terrain band or roof with two horizontal edges has no intermediate
 * vertices to walk. The bottom pair winds in the opposite direction to the
 * top pair. Keep the half-pixel bias and reciprocal rounding of advance(). */
static PARK_HOT void trapezoid(const Point *top, const Point *base, uint32_t ink)
{
    int y = max(TOP, top[0].y), end = min(BOTTOM, base[0].y);
    if (y >= end || max(max(top[0].x, top[1].x), max(base[0].x, base[1].x)) <= 0 ||
        min(min(top[0].x, top[1].x), min(base[0].x, base[1].x)) >= WIDTH) return;
    int inv = reciprocal[base[0].y - top[0].y];
    int da = ((base[1].x - top[0].x) * inv) >> 7;
    int db = ((base[0].x - top[1].x) * inv) >> 7;
    int ax = top[0].x * 256 + 128 + (y - top[0].y) * da;
    int bx = top[1].x * 256 + 128 + (y - top[0].y) * db;
    fill_band(y, end, ax, bx, da, db, ink);
}
#endif

static PARK_HOT void polygon(const Point *p, int n, uint8_t color)
{
#ifdef DOOMO_PLATFORM_GBA
    uint32_t ink = color * 0x01010101u;
    if (n == 4 && p[0].y == p[1].y && p[2].y == p[3].y) {
        if (p[0].y <= p[3].y) trapezoid(p, p + 2, ink);
        else trapezoid(p + 2, p, ink);
        return;
    }
#endif
    int first = 0, bottom = p[0].y, left = p[0].x, right = left;
    for (int i = 1; i < n; ++i) {
        if (p[i].y < p[first].y) first = i;
        bottom = max(bottom, p[i].y);
        left = min(left, p[i].x);
        right = max(right, p[i].x);
    }
    int y = max(TOP, p[first].y);
    bottom = min(bottom, BOTTOM);
    if (y >= bottom || right <= 0 || left >= WIDTH) return;
#ifndef DOOMO_PLATFORM_GBA
    int span_left = 0, span_right = 0, span_top = y;
#endif
    Edge a = {0, 0, y, first, 1}, b = {0, 0, y, first, -1};
    while (y < bottom) {
        if (a.end <= y) advance(&a, p, n, y);
        if (b.end <= y) advance(&b, p, n, y);
        int end = min(bottom, min(a.end, b.end));
#ifdef DOOMO_PLATFORM_GBA
        fill_band(y, end, a.x, b.x, a.step, b.step, ink);
        a.x += (end - y) * a.step;
        b.x += (end - y) * b.step;
        y = end;
#else
        do {
            int x0 = max(0, min(a.x, b.x) >> 8);
            int x1 = min(WIDTH, max(a.x, b.x) >> 8);
            /* Adjacent rows of one polygon can share a rectangle once
             * their clipped edges round to the same two pixels. */
            if (x0 != span_left || x1 != span_right) {
                if (span_left < span_right)
                    plat_rect(span_left, span_top, span_right - span_left, y - span_top, color);
                span_left = x0;
                span_right = x1;
                span_top = y;
            }
            a.x += a.step;
            b.x += b.step;
        } while (++y < end);
#endif
    }
#ifndef DOOMO_PLATFORM_GBA
    if (span_left < span_right)
        plat_rect(span_left, span_top, span_right - span_left, y - span_top, color);
#endif
}

/* Most faces are wholly in the frustum. Clip just the crossing faces in
 * world space so a roof or side wall can pass the lens one edge at a time. */
static void world_polygon(const World *world, int n, uint8_t color)
{
    int limit = camera_y - NEAR_Z;
    Point points[8];
    int count = 0;
    World a = world[n-1];
    for (int i = 0; i < n; ++i) {
        World b = world[i];
        if ((a.y < limit && b.y > limit) || (a.y > limit && b.y < limit)) {
            /* Anchor at the far end for identical integer rounding on both
             * polygons sharing an edge, even when their windings differ. */
            World far = a.y < b.y ? a : b;
            World near = a.y < b.y ? b : a;
            int dx = (near.x-far.x) * (limit-far.y) / (near.y-far.y);
            int dz = (near.z-far.z) * (limit-far.y) / (near.y-far.y);
            points[count++] = project(far.x+dx,limit,far.z+dz);
        }
        if (b.y <= limit) points[count++] = project(b.x,b.y,b.z);
        a = b;
    }
    if (count >= 3) polygon(points,count,color);
}

static void triangle(World a, World b, World c, uint8_t color)
{
    World vertices[] = {a,b,c};
    world_polygon(vertices,3,color);
}

static void face(World a, World b, World c, World d, uint8_t color)
{
    int limit = camera_y - NEAR_Z;
    if (a.y <= limit && b.y <= limit && c.y <= limit && d.y <= limit) {
        Point p[] = {project(a.x,a.y,a.z), project(b.x,b.y,b.z),
                     project(c.x,c.y,c.z), project(d.x,d.y,d.z)};
        polygon(p,4,color);
    } else {
        World vertices[] = {a,b,c,d};
        world_polygon(vertices,4,color);
    }
}

static void horizontal(int x0, int y0, int x1, int y1, int z, uint8_t color)
{
    int k0 = scale[max(NEAR_Z, min(camera_y - y0, RECIP_SIZE - 1))];
    int k1 = scale[max(NEAR_Z, min(camera_y - y1, RECIP_SIZE - 1))];
    int sy0 = HORIZON + (((camera_z - z) * k0) >> 12);
    int sy1 = HORIZON + (((camera_z - z) * k1) >> 12);
    /* Thin ground inlays often collapse to one projected edge. Reject
     * empty row ranges before projecting x or entering the scan converter.
     * The bottom edge is exclusive, including for planes above the camera. */
    if (sy0 == sy1 || max(sy0, sy1) <= TOP || min(sy0, sy1) >= BOTTOM) return;
    int dx0 = x0 - camera_x, dx1 = x1 - camera_x;
    Point p[] = {
        {120 + ((dx0 * k0) >> 12), sy0}, {120 + ((dx1 * k0) >> 12), sy0},
        {120 + ((dx1 * k1) >> 12), sy1}, {120 + ((dx0 * k1) >> 12), sy1}
    };
    polygon(p, 4, color);
}

/* South-facing rectangles project to rectangles for a north-up camera. */
static void facade(int x0, int x1, int y, int z0, int z1, uint8_t color)
{
    if (y > camera_y-NEAR_Z) return;
    Point a = project(x0,y,z1), b = project(x1,y,z0);
    int l = max(a.x,0), r = min(b.x,WIDTH), t = max(a.y,TOP), base = min(b.y,BOTTOM);
    if (r > l && base > t) plat_rect(l,t,r-l,base-t,color);
}

static void wall_side(int x, int back, int front, int z0, int z1, uint8_t color)
{
    face((World){x,back,z0}, (World){x,back,z1}, (World){x,front,z1}, (World){x,front,z0}, color);
}

static void box(int x0, int x1, int back, int front, int base, int top,
                uint8_t lid, uint8_t south, uint8_t side)
{
    if (camera_x < x0) wall_side(x0,back,front,base,top,side);
    if (camera_x > x1) wall_side(x1,back,front,base,top,side);
    facade(x0,x1,front,base,top,south);
    horizontal(x0,back,x1,front,top,lid);
}

/* Ridge vertices repeat outside the field, at two different parallax
 * speeds. A sunlit face on each nearer summit gives the skyline relief. */
static void skyline(int dusk)
{
    plat_clear(COL(GRASS,4));
    plat_rect(0,TOP,WIDTH,9,dusk ? COL(VAPE,2) : COL(SKY,6));
    plat_rect(0,TOP+9,WIDTH,17,dusk ? COL(PASTEL_PINK,4) : COL(SKY,7));
    int sun = 173-camera_x/48;
    plat_rect(sun,TOP+2,7,1,dusk ? COL(BONE,7) : COL(CANDY,7));
    plat_rect(sun-1,TOP+3,9,4,dusk ? COL(BONE,7) : COL(CANDY,7));
    plat_rect(sun,TOP+7,7,1,dusk ? COL(BONE,7) : COL(CANDY,7));
    for (int x = -(camera_x/28)%83-83; x < WIDTH; x += 83) {
        Point ridge[] = {{x,37},{x+21,27},{x+37,21},{x+45,22},{x+83,37}};
        polygon(ridge,5,dusk ? COL(VAPE,4) : PAL_PAINT(PAINT_SKY,2));
    }
    static const int8_t peaks[] = {27,22,30,25,24};
    int scroll = camera_x/12;
    for (int i = -1; i <= WIDTH/54+1; ++i) {
        int x = i*54 - scroll%54;
        int top = peaks[(i+scroll/54+5)%5];
        Point ridge[] = {{x-7,41},{x+11,top+4},{x+23,top},{x+34,top+3},{x+60,41}};
        polygon(ridge,5,dusk ? COL(SKY,2) : COL(MINT,5));
        Point shade[] = {{x+23,top},{x+34,top+3},{x+60,41},{x+17,41},{x+28,top+6}};
        polygon(shade,5,dusk ? COL(SKY,1) : COL(MINT,4));
    }
}

static void terrain_mark(int x, int y)
{
    int wx = x*CELL, wy = y*CELL;
    char t = tile[y][x];
    int z = next_column[y][x].mark_height;
    if (t == '=' || t == 'L' || t == 'H' || t == 'M') {
        /* The avenue has staggered stone joints, the narrower survey paths
         * have individual markers. All marks follow the walking surface. */
        if (y == 13) {
            horizontal(wx+8,wy+10,wx+10,wy+31,z,COL(PEACH,5));
            horizontal(wx+37,wy+34,wx+39,wy+54,z,COL(PEACH,5));
        } else {
            horizontal(wx+10,wy+37,wx+28,wy+40,z,COL(PEACH,5));
        }
    } else if (t == '~' || t == ':' || t == ',') {
        int offset = ((x * 13 + y * 9) & 15);
        horizontal(wx+9+offset,wy+25,wx+26+offset,wy+28,z,
                   t == '~' ? COL(MINT,6) : t == ':' ? COL(STONE,6) : COL(CANDY,6));
    }
}

static void terrain(int x, int end, int y, int near_y)
{
    int wx = x*CELL, wy = y*CELL, n = wy + CELL;
    char t = tile[y][x];
    n = min(n,near_y);
    int a = height[y][x], b = height[y][x+1];
    int c = height[y+1][x+1], d = height[y+1][x];
    if (n != wy + CELL && (a != d || b != c)) {
        c = hoof_slice_ground(wx+CELL,n);
        d = hoof_slice_ground(wx,n);
    }
    uint8_t color = next_column[y][x].paint;
    if (!color) {
        if (a == b && a == c && a == d) {
            if (t == '.' && camera_y-wy < 460 && grass_tuft(x, y)) {
                Point pt = project(wx+28,wy+12,a);
                int w = max(2,scale[camera_y-wy+12] >> 10);
                if (pt.y >= TOP && pt.y < BOTTOM) {
                    plat_rect(pt.x,pt.y,w,1,COL(GRASS,3));
                    plat_rect(pt.x+w,pt.y-1,2,1,COL(GRASS,6));
                }
            }
            return;
        }
        color = b < a || d < a ? COL(GRASS,3) : COL(GRASS,5);
    }
    int wx1 = (end+1)*CELL;
    face((World){wx,wy,a},(World){wx1,wy,b},(World){wx1,n,c},(World){wx,n,d},color);
    if (y == 13 && color == COL(PEACH,6)) {
        int start = wx;
        for (int i=x; i<=end; ++i) {
            char approach = tile[y-1][i];
            if (approach == ':' || approach == '=') {
                if (i*CELL > start) horizontal(start,wy+3,i*CELL,wy+8,a,COL(PEACH,4));
                start = (i+1)*CELL;
            }
        }
        if (start < wx1) horizontal(start,wy+3,wx1,wy+8,a,COL(PEACH,4));
        horizontal(wx,wy+31,wx1,wy+33,a,COL(PEACH,5));
        horizontal(wx,wy+55,wx1,wy+59,a,COL(BONE,7));
        horizontal(wx,wy+59,wx1,wy+64,a,COL(PEACH,4));
    }
    /* Insets stay inside their tiles, so draw them over the complete strip. */
    if (camera_y-wy <= 540 && n >= wy+39)
        for (int i = x; i <= end; ++i)
            terrain_mark(i, y);
}

static void window(int x, int y, int z, int w)
{
    facade(x-3,x+w+3,y,z-3,z+25,COL(WOOD,3));
    facade(x,x+w,y,z,z+22,COL(SKY,4));
    facade(x+2,x+w-2,y,z+13,z+20,COL(SKY,6));
    facade(x+w/2-1,x+w/2+2,y,z,z+22,COL(BONE,7));
    facade(x,x+w,y,z+11,z+14,COL(BONE,7));
    facade(x-5,x+w+5,y,z-4,z-1,COL(BONE,7));
}

/* Keep the chase view open when the character goes behind a building.
 * Alongside it, the camera can still see the clipped end of its roof. */
static int visible_building(int left, int right, int back, int front)
{
    return back < camera_y-NEAR_Z && front >= camera_y-FAR_Z &&
        right >= camera_x-(camera_y-back) && left <= camera_x+(camera_y-back) &&
        !(camera_y-ARM < back && camera_x >= left && camera_x <= right);
}

static void signboard(int x, int y, int z, int half, int reach, const char *name)
{
    if (camera_y-y < NEAR_Z || camera_y-y >= reach) return;
    Point sign = project(x,y,z);
    if (sign.x < half || sign.x+half > WIDTH || sign.y < TOP || sign.y+9 > BOTTOM) return;
    plat_rect(sign.x-half,sign.y,2*half,9,COL(MINT,1));
    plat_text(sign.x-half+2,sign.y,name,PAL_UI_CREAM);
}

/* The field station has a cross gable over its porch. Its ridge runs
 * north/south, perpendicular to the long main roof. */
static void porch(int door, int front, int z)
{
    int y = front+15;
    int left = door-27, right = door+27;
    box(left-4,right+4,front,y+4,z,z+4,COL(BONE,6),COL(WOOD,4),COL(WOOD,3));
    facade(left+3,left+7,y,z+4,z+48,COL(BONE,7));
    facade(right-7,right-3,y,z+4,z+48,COL(BONE,7));
    World tip = {door,y,z+79};
    World west = {left-3,y,z+49}, east = {right+3,y,z+49};
    World ridge = {door,front-26,z+79};
    if (camera_x < door)
        face((World){left-3,front-26,z+49},ridge,tip,west,COL(PASTEL_PINK,4));
    else
        face(ridge,(World){right+3,front-26,z+49},east,tip,COL(PASTEL_PINK,2));
    triangle(west,tip,east,COL(WOOD,3));
    triangle((World){left+3,y,z+51},(World){door,y,z+73},
             (World){right-3,y,z+51},COL(BONE,6));
    facade(left-3,right+3,y,z+47,z+51,COL(BONE,7));
    signboard(door,y,z+53,14,355,"HOME");
}

static void field_station(int left, int right, int back, int front, int door, int z)
{
    int ridge = back+(front-back)/2;
    int edge = camera_x < (left+right)/2 ? left-5 : right+5;
    box(left,right,back,front,z,z+66,COL(BONE,6),COL(BONE,6),COL(PEACH,4));
    if (camera_x < left || camera_x > right) {
        int side = camera_x < left ? left : right;
        wall_side(side,back,front,z,z+9,COL(WOOD,3));
        for (int wy=back+15; wy<front-22; wy+=57) {
            wall_side(side,wy,wy+27,z+21,z+47,COL(WOOD,3));
            wall_side(side,wy+3,wy+24,z+24,z+44,COL(SKY,4));
            wall_side(side,wy+4,wy+23,z+35,z+43,COL(SKY,6));
        }
    }
    facade(left,right,front,z,z+9,COL(WOOD,4));
    for (int i = 0; i < 2; ++i) {
        int wx = i ? right-43 : left+20;
        facade(wx-10,wx-4,front,z+19,z+47,COL(MINT,3));
        facade(wx+29,wx+35,front,z+19,z+47,COL(MINT,3));
        window(wx,front,z+23,26);
    }
    facade(door-15,door+15,front,z,z+44,COL(WOOD,2));
    facade(door-11,door+11,front,z,z+40,COL(MINT,3));
    facade(door-7,door+7,front,z+22,z+35,COL(SKY,5));
    facade(door+6,door+9,front,z+15,z+19,COL(CANDY,7));

    triangle((World){edge,back-4,z+66},(World){edge,ridge,z+98},
             (World){edge,front+4,z+66},COL(PASTEL_PINK,2));
    face((World){left-5,ridge,z+98},(World){right+5,ridge,z+98},
         (World){right+5,front+4,z+66},(World){left-5,front+4,z+66},COL(PASTEL_PINK,3));
    for (int i=1; i<=2; ++i) {
        int y = ridge+(front+4-ridge)*i/3, h = z+98-32*i/3;
        face((World){left-5,y,h},(World){right+5,y,h},
             (World){right+5,y+4,h-2},(World){left-5,y+4,h-2},COL(PASTEL_PINK,2));
    }
    facade(left-5,right+5,front+4,z+62,z+67,COL(WOOD,3));
    box(left+20,left+35,ridge-5,ridge+14,z+91,z+110,COL(WOOD,5),COL(WOOD,3),COL(WOOD,2));
    box(left+18,left+37,ridge-7,ridge+16,z+108,z+114,COL(BONE,6),COL(WOOD,4),COL(WOOD,2));
    porch(door,front,z);
}

/* The glass lantern on the lab roof has a hexagonal footprint. The two
 * front facets reflect the sky differently as the roof comes into view. */
static void lab_lantern(int x, int y, int z)
{
    World rim[] = {{x-31,y,z},{x-19,y+17,z},{x+16,y+17,z},{x+31,y,z}};
    World apex = {x,y-2,z+26};
    triangle(rim[0],apex,rim[1],COL(SKY,6));
    triangle(rim[1],apex,rim[2],COL(SKY,5));
    triangle(rim[2],apex,rim[3],COL(SKY,3));
    facade(x-19,x+16,y+17,z-5,z,COL(STEEL,3));
    facade(x-2,x+2,y-2,z+26,z+39,COL(STEEL,2));
    facade(x-5,x+5,y-2,z+35,z+38,COL(CANDY,5));
}

static void laboratory(int left, int right, int back, int front, int door, int z)
{
    box(left,right,back,front,z,z+65,COL(BONE,6),COL(MINT,6),COL(MINT,4));
    facade(left,right,front,z,z+8,COL(STEEL,3));
    box(left-5,right+5,back-3,front+4,z+62,z+69,COL(STEEL,5),COL(MINT,2),COL(STEEL,3));
    lab_lantern(right-53,front-54,z+70);
    facade(door-16,door+16,front,z,z+44,COL(STEEL,2));
    facade(door-11,door+11,front,z,z+40,COL(SKY,4));
    facade(door-8,door+8,front,z+21,z+36,COL(SKY,6));
    facade(door+5,door+9,front,z+15,z+19,COL(CANDY,7));
    int a = door+37, b = right-12;
    facade(a-4,b+4,front,z+16,z+47,COL(MINT,2));
    facade(a,b,front,z+20,z+43,COL(SKY,4));
    facade(a,b,front,z+32,z+41,COL(SKY,6));
    for (int i = a+12; i < b; i += 18)
        facade(i,i+3,front,z+19,z+45,COL(BONE,7));
    facade(a-5,b+5,front,z+14,z+18,COL(STEEL,5));
    signboard(door,front,z+60,12,355,"LAB");
}

static void building(int lab)
{
    int place = lab ? HOOF_PLACE_LAB : HOOF_PLACE_HOME;
    int door = anchor[place][0], front = anchor[place][1]-CELL/2;
    int left = (lab ? 19 : 2)*CELL+5, right = left+3*CELL-10, back = front-2*CELL+5;
    if (!visible_building(left-5,right+5,back-4,front+19)) return;
    int z = hoof_slice_ground(door,front);
    if (lab) laboratory(left,right,back,front,door,z);
    else field_station(left,right,back,front,door,z);
}

/* Grocer's open counter, with a striped canvas awning pitched out over
 * the paving. The fascia and the crates stay legible at avenue distance. */
static void market(void)
{
    int door = anchor[HOOF_PLACE_MARKET][0], front = anchor[HOOF_PLACE_MARKET][1]-CELL/2;
    int left = 9*CELL+5, right = 11*CELL-5, back = 9*CELL+5;
    if (!visible_building(left-5,right+5,back-3,front+21)) return;
    box(left,right,back,front,0,62,COL(BONE,6),COL(PEACH,5),COL(WOOD,4));
    box(left-3,right+3,back-3,front+2,59,65,COL(MINT,4),COL(MINT,2),COL(MINT,2));
    facade(left+8,right-8,front,10,46,COL(WOOD,2));
    facade(left+12,right-12,front,20,40,COL(WOOD,1));
    int outer = front+21;
    facade(left+1,left+5,outer,0,43,COL(MINT,2));
    facade(right-5,right-1,outer,0,43,COL(MINT,2));
    box(left+8,right-8,front+1,outer-3,0,18,COL(WOOD,5),COL(WOOD,4),COL(WOOD,2));
    facade(left+8,right-8,outer-3,14,18,COL(WOOD,3));
    static const uint8_t produce[] = {COL(PASTEL_PINK,3),COL(CANDY,4),COL(GRASS,3)};
    for (int i=0; i<3; ++i) {
        int x = left+15+i*31;
        box(x,x+22,front+5,outer-5,18,24,produce[i]+1,produce[i],COL(WOOD,3));
        facade(x-1,x+23,outer-5,18,21,COL(WOOD,5));
        facade(x+3,x+8,outer-7,24,28,produce[i]);
        facade(x+12,x+17,outer-8,24,27,produce[i]+1);
    }
    for (int i=0; i<7; ++i) {
        int x0=left-5+i*18, x1=x0+18;
        uint8_t canvas = (i&1) ? COL(BONE,7) : COL(PEACH,3);
        face((World){x0,front-1,59},(World){x1,front-1,59},
             (World){x1,outer,44},(World){x0,outer,44},canvas);
        facade(x0,x1,outer,39,44,(i&1) ? COL(BONE,6) : COL(PEACH,2));
    }
    facade(door-29,door+29,front,61,75,COL(MINT,1));
    signboard(door,front,74,20,355,"MARKET");
}

/* A raised canopy faces the avenue between the field station and lab. */
static void bandstand(int supplied, unsigned route_stage, unsigned call_stage)
{
    int x = HOOF_BANDSTAND_X, front = HOOF_BANDSTAND_Y - 30, back = front - 34;
    if (!visible_building(x-55,x+55,back-6,front+10)) return;
    box(x-48,x+48,back-3,front+3,0,7,COL(WOOD,5),COL(WOOD,3),COL(WOOD,2));
    box(x-23,x+23,front+3,front+10,0,3,COL(WOOD,6),COL(WOOD,4),COL(WOOD,3));
    facade(x-42,x-38,back+2,7,48,COL(MINT,2));
    facade(x+38,x+42,back+2,7,48,COL(MINT,2));
    facade(x-39,x+39,back+2,19,22,COL(MINT,3));
    facade(x-38,x-36,back+2,7,22,COL(MINT,3));
    facade(x-23,x-21,back+2,7,22,COL(MINT,3));
    facade(x+21,x+23,back+2,7,22,COL(MINT,3));

    /* Cornet-green soundboard with a pair of notes behind the performers. */
    facade(x-16,x+16,back+1,7,42,COL(MINT,2));
    facade(x-8,x-5,back+1,19,34,COL(CANDY,6));
    facade(x+3,x+6,back+1,22,36,COL(CANDY,6));
    facade(x-8,x+6,back+1,32,35,COL(CANDY,6));
    facade(x-13,x-5,back+1,17,21,COL(CANDY,6));
    facade(x-2,x+6,back+1,20,24,COL(CANDY,6));
    if (supplied) {
        /* Stacked linen and its folded teal hem on the shelter table. */
        box(x+11,x+35,back+12,front-3,7,16,COL(WOOD,5),COL(WOOD,3),COL(WOOD,2));
        box(x+12,x+34,back+13,front-4,16,24,PAL_UI_CREAM,COL(BONE,6),COL(BONE,5));
        facade(x+12,x+34,front-4,19,21,COL(MINT,3));
        facade(x+15,x+18,front-4,21,24,COL(MINT,4));
    }
    if (route_stage == HOOF_ROUTE_MAP) {
        facade(x-36,x-17,front,16,33,PAL_UI_CREAM);
        facade(x-32,x-21,front+1,24,26,COL(MINT,2));
        facade(x-23,x-21,front+1,20,25,COL(MINT,2));
    } else if (route_stage == HOOF_ROUTE_CHALK) {
        for (int i = 0; i < 3; ++i) {
            int ax = x+16+i*19, ay = front+34;
            Point arrow[] = {project(ax-6,ay,1),project(ax,ay-4,1),project(ax,ay-1,1),
                             project(ax+7,ay-1,1),project(ax+7,ay+1,1),project(ax,ay+1,1),
                             project(ax,ay+4,1)};
            polygon(arrow,7,PAL_UI_CREAM);
        }
    }
    if (call_stage >= HOOF_CALL_EN_ROUTE) {
        facade(x+34,x+41,front+1,26,35,COL(WOOD,2));
        facade(x+35,x+40,front+2,28,33,COL(CANDY,7));
        if (call_stage == HOOF_CALL_ANSWERED) {
            box(x-9,x+7,front-7,front-1,6,16,COL(BONE,6),COL(SKY,3),COL(SKY,2));
            facade(x-4,x+2,front-1,16,18,COL(WOOD,3));
        }
    }
    facade(x-44,x-40,front,7,47,COL(MINT,2));
    facade(x+40,x+44,front,7,47,COL(MINT,2));
    facade(x-45,x-39,front,7,13,COL(CANDY,5));
    facade(x+39,x+45,front,7,13,COL(CANDY,5));

    int eave = 47, crown = 74, lip = front+5;
    World ridge = {x,back+11,crown};
    World west = {x-55,front-12,eave}, east = {x+55,front-12,eave};
    World left = {x-40,lip,eave}, right = {x+40,lip,eave};
    triangle((World){x-48,back-5,eave},ridge,west,COL(MINT,3));
    triangle(east,ridge,(World){x+48,back-5,eave},COL(MINT,2));
    triangle(west,ridge,left,COL(MINT,4));
    triangle(right,ridge,east,COL(MINT,2));
    triangle(left,ridge,right,COL(MINT,3));
    facade(x-40,x+40,lip,42,46,COL(CANDY,5));
    facade(x-2,x+2,back+11,crown,crown+15,COL(WOOD,2));
    triangle((World){x+1,back+11,crown+15},(World){x+18,back+11,crown+12},
             (World){x+1,back+11,crown+6},COL(PASTEL_PINK,3));
    signboard(x,lip,55,17,300,"MUSIC");
}

/* Layered conifers are rooted inside the impassable shrub cells. Their
 * world-space width and height determine the silhouette at every distance. */
static void tree(int x, int y, int z, int variation)
{
    int h = 52 + variation*6;
    if (y >= camera_y-NEAR_Z || (y > camera_y-ARM+7 && x > camera_x-40 && x < camera_x+40)) return;
    Point base = project(x,y,z);
    int k = scale[camera_y-y];
    int r = (22*k)>>12;
    if (base.x+r < 0 || base.x-r >= WIDTH) return;
    Point top = project(x,y,z+h), low = project(x,y,z+16);
    if (low.y <= TOP || top.y >= BOTTOM) return;
    facade(x-4,x+5,y,z,z+28,COL(WOOD,3));
    int mid=(top.y+low.y)/2, cx=base.x;
    if (variation == 1 || variation == 3) {
        Point crown[] = {{cx-r,mid},{cx-r/2,top.y+1},{cx+r/4,top.y},
            {cx+r,mid-1},{cx+r-2,low.y-2},{cx,low.y},{cx-r+2,low.y-2}};
        polygon(crown,7,COL(MINT,2));
        Point leaves[] = {{cx-r,mid},{cx-r/2,top.y+1},{cx+r/4,top.y},
            {cx+r/2,mid-1},{cx-r/4,low.y-2},{cx-r+2,low.y-2}};
        polygon(leaves,6,variation==1 ? COL(GRASS,3) : COL(MINT,4));
    } else {
        /* A horizontal notch in each edge separates the two branch tiers
         * while each scanline still spans a single interval. */
        Point crown[] = {{cx,top.y},{cx+r*3/4,mid+1},{cx+r/2,mid+1},
            {cx+r,low.y-1},{cx,low.y},{cx-r,low.y-1},{cx-r/2,mid+1},
            {cx-r*3/4,mid+1}};
        Point light[] = {{cx,top.y},{cx,low.y},{cx-r,low.y-1},
            {cx-r/2,mid+1},{cx-r*3/4,mid+1}};
        polygon(crown,8,COL(MINT,2));
        polygon(light,5,COL(MINT,3));
    }
}

/* A continuous clipped hedge makes impassable cells readable between the
 * trees. Skip the portion behind the resident when the chase arm crosses it. */
static void hedge(int west, int east, int row, int player_y)
{
    int back = row*CELL+3, front = min(back+CELL-6,camera_y-NEAR_Z);
    if (front <= back) return;
    int l = west*CELL+2, r = (east+1)*CELL-2;
    int z = height[row][west];
    if (back > player_y && l < camera_x+32 && r > camera_x-32) {
        if (l < camera_x-32)
            box(l,camera_x-32,back,front,z,z+11,COL(GRASS,3),COL(MINT,2),COL(MINT,3));
        l = camera_x+32;
    }
    if (r > l) box(l,r,back,front,z,z+11,COL(GRASS,3),COL(MINT,2),COL(MINT,3));
}

static void peg(int place)
{
    int x = anchor[place][0], y = anchor[place][1], z = hoof_slice_ground(x,y);
    if (y >= camera_y-NEAR_Z || y < camera_y-FAR_Z) return;
    facade(x-2,x+2,y,z,z+30,COL(WOOD,2));
    Point flag[] = {project(x+1,y,z+31),project(x+21,y,z+26),project(x+1,y,z+20)};
    polygon(flag,3,place == HOOF_PLACE_SAMPLE ? COL(MINT,2) : COL(PASTEL_PINK,3));
    facade(x-2,x+2,y,z+29,z+33,COL(CANDY,7));
}

/* Deposited clay follows the grade around the impression. The two breaks
 * let the approach paths through the embankment. Pegs are drawn later. */
static void survey_basin(void)
{
    static const int8_t rim[][2] = {
        {-102,-11},{-86,-44},{-41,-66},{21,-64},{65,-52},{92,-27},
        {100,8},{75,43},{22,58},{-27,55},{-79,31},{-102,-11}
    };
    int x = (anchor[HOOF_PLACE_EDGE][0]+anchor[HOOF_PLACE_SOIL][0])/2;
    int y = anchor[HOOF_PLACE_EDGE][1];
    if (y-68 >= camera_y-NEAR_Z || y+58 < camera_y-FAR_Z ||
        x+102 < camera_x-(camera_y-y+68) || x-102 > camera_x+(camera_y-y+68)) return;
    for (unsigned i=0; i+1 < sizeof rim/sizeof rim[0]; ++i) {
        if (i == 4 || i == 8) continue;
        int ax = x+rim[i][0], ay = y+rim[i][1];
        int bx = x+rim[i+1][0], by = y+rim[i+1][1];
        int az = hoof_slice_ground(ax,ay), bz = hoof_slice_ground(bx,by);
        World a = {ax,ay,az}, b = {bx,by,bz};
        World c = {x+rim[i+1][0]*9/10,y+rim[i+1][1]*9/10,bz+4};
        World d = {x+rim[i][0]*9/10,y+rim[i][1]*9/10,az+4};
        face(a,b,c,d,i < 6 ? COL(BONE,6) : COL(PEACH,4));
    }
    if (y+26 >= camera_y-NEAR_Z || y < camera_y-FAR_Z) return;
    int z = hoof_slice_ground(x,y);
    Point bed[] = {project(x-47,y-16,z),project(x-24,y-37,z),project(x+19,y-39,z),
                   project(x+47,y-15,z),project(x+41,y+14,z),project(x+13,y+33,z),
                   project(x-27,y+29,z)};
    polygon(bed,7,COL(PEACH,5));
    for (int side = -1; side <= 1; side += 2) {
        Point outer[] = {project(x+side*13,y-27,z),project(x+side*26,y-17,z),
                         project(x+side*36,y+12,z),project(x+side*32,y+25,z),
                         project(x+side*13,y+18,z),project(x+side*5,y-5,z)};
        polygon(outer,6,COL(WOOD,2));
        Point inner[] = {project(x+side*14,y-16,z),project(x+side*24,y-10,z),
                         project(x+side*32,y+12,z),project(x+side*28,y+18,z),
                         project(x+side*15,y+11,z)};
        polygon(inner,5,COL(PEACH,4));
    }
}

/* The other resident waits on the porch while at home. Scale the indexed
 * art once per change of apparent size. Each port receives one transparent
 * image, at the same point in the terrain draw order as the player. */
static void porch_resident(const DoomoImage *src, int x, int y)
{
    enum { MAX_W = (16*ARM+NEAR_Z-1)/NEAR_Z, MAX_H = (24*ARM+NEAR_Z-1)/NEAR_Z };
    static uint8_t pixels[MAX_W*MAX_H];
    static DoomoImage pose;
    static uint32_t source_uid;
    int depth = camera_y-y;
    if (!src || depth < NEAR_Z || depth > FAR_Z) return;
    Point feet = project(x,y,hoof_slice_ground(x,y));
    int w = (src->w*ARM+depth/2)/depth, h = (src->h*ARM+depth/2)/depth;
    if (!w || !h || w>MAX_W || h>MAX_H || feet.x+w/2<0 || feet.x-w/2>=WIDTH ||
        feet.y<=TOP || feet.y-h>=BOTTOM) return;
    int left = feet.x-w/2;
    plat_rect(feet.x-max(1,w/3),feet.y-1,max(2,2*w/3),2,COL(WOOD,2));
    if (w==src->w && h==src->h) { plat_image(left,feet.y-h,src,1,0,0); return; }
    if (pose.w != w || pose.h != h || source_uid != src->uid) {
        uint8_t column[MAX_W];
        for (int i=0;i<w;++i) column[i]=(uint8_t)(((2*i+1)*src->w)/(2*w));
        for (int j=0;j<h;++j) {
            const uint8_t *row = src->pix + ((2*j+1)*src->h/(2*h))*src->w;
            for (int i=0;i<w;++i) pixels[j*w+i] = row[column[i]];
        }
        pose = (DoomoImage){w,h,pixels,doomo_image_new_uid()};
        source_uid = src->uid;
    }
    plat_image(left,feet.y-h,&pose,1,0,0);
}

/* Put the axles, pot, lid and handle in world space. Long axis follows
 * travel; the cart and its escort can pass in front of each other. */
static void broth_cart(int x, int y, int facing)
{
    int along_x = facing==1 || facing==2;
    int w = along_x ? 13 : 8, l = along_x ? 8 : 13, z = hoof_slice_ground(x,y);
    int side = facing==0 || facing==2 ? 1 : -1;
    horizontal(x-w-1,y-l-1,x+w+1,y+l+1,z+1,COL(GRASS,2));
    for (int axle=-1;axle<=1;axle+=2)
        for (int rail=-1;rail<=1;rail+=2) {
            int wx=x+(along_x?axle*8:rail*8), wy=y+(along_x?rail*8:axle*8);
            box(wx-2,wx+2,wy-2,wy+2,z,z+6,COL(STEEL,3),COL(WOOD,1),COL(STEEL,2));
        }
    box(x-w,x+w,y-l,y+l,z+4,z+10,COL(WOOD,5),COL(WOOD,4),COL(WOOD,2));
    box(x-6,x+6,y-5,y+5,z+10,z+19,COL(SKY,5),COL(SKY,3),COL(SKY,2));
    box(x-7,x+7,y-6,y+6,z+19,z+21,COL(BONE,7),COL(BONE,5),COL(STEEL,3));
    box(x-2,x+2,y-2,y+2,z+21,z+23,COL(WOOD,3),COL(WOOD,2),COL(WOOD,1));
    int hx=x+(along_x?side*15:0), hy=y+(along_x?0:side*15);
    box(hx-(along_x?5:2),hx+(along_x?5:2),hy-(along_x?2:5),hy+(along_x?2:5),
        z+8,z+10,COL(WOOD,5),COL(WOOD,3),COL(WOOD,3));
}

void hoof_park_view(int x, int y, const DoomoImage *resident, int shelter_supplied, unsigned route_stage, unsigned call_stage, int escorting, int facing, const DoomoImage *housemate)
{
    camera_x = x;
    camera_y = y + ARM;
    camera_z = hoof_slice_ground(x,y) + CAMERA_HEIGHT;
    skyline(call_stage == HOOF_CALL_EN_ROUTE);
    int near_y = camera_y-NEAR_Z;
    int first = max(0,(camera_y-FAR_Z)/CELL);
    int last = min(HOOF_SLICE_H-1,(near_y-1)/CELL);
    enum { PORCH, CART, WALKER };
    struct Figure { int x, y, kind; } figures[3];
    int count=0;
    if (housemate) figures[count++] = (struct Figure){anchor[HOOF_PLACE_HOME][0]+37,
                                                       anchor[HOOF_PLACE_HOME][1]-22,PORCH};
    if (escorting) figures[count++] = (struct Figure){x+(facing==1 ? 26 : facing==2 ? -26 : 0),
                                                      y+(facing==0 ? -26 : facing==3 ? 26 : 0),CART};
    figures[count++] = (struct Figure){x,y,WALKER};
    for (int i=1;i<count;++i) {
        struct Figure f=figures[i];
        int j=i;
        while (j && figures[j-1].y>f.y) { figures[j]=figures[j-1]; --j; }
        figures[j]=f;
    }
    for (int row = first; row <= last; ++row) {
        int spread = (camera_y-row*CELL)+CELL;
        int west = max(0,(x-spread)/CELL);
        int east = min(HOOF_SLICE_W-1,(x+spread)/CELL);
        if (west > east) continue;
        for (int col = next_column[row][west].surface; col <= east;) {
            int end = min(east, next_column[row][col].last_surface);
            terrain(col, end, row, near_y);
            col = next_column[row][end+1].surface;
        }
    }
    survey_basin();
    for (int row = first; row <= last; ++row) {
        int wy = row*CELL+CELL/2;
        int spread = (camera_y-row*CELL)+CELL;
        int west = max(0,(x-spread)/CELL);
        int east = min(HOOF_SLICE_W-1,(x+spread)/CELL);
        for (int col = west; col <= east;) {
            col = next_column[row][col].shrub;
            if (col > east) break;
            int end = col;
            while (end < east && next_column[row][end+1].shrub == end+1) ++end;
            hedge(col,end,row,y);
            for (int t = col; t <= end; ++t) {
                int wx = t*CELL+CELL/2;
                tree(wx,wy,hoof_slice_ground(wx,wy),(t+row*3)&3);
            }
            col = end + 1;
        }
        if (row == min(10,last)) market();
        if (row == min(12,last)) { building(0); bandstand(shelter_supplied,route_stage,call_stage); building(1); }
        for (int i = HOOF_PLACE_EDGE; i <= HOOF_PLACE_SAMPLE; ++i)
            if (anchor[i][1]/CELL == row) peg(i);
        for (int i=0;i<count;++i) {
            struct Figure f=figures[i];
            if (f.y/CELL != row) continue;
            if (f.kind == PORCH) porch_resident(housemate,f.x,f.y);
            else if (f.kind == CART) broth_cart(f.x,f.y,facing);
            else {
                Point feet = project(x,y,camera_z-CAMERA_HEIGHT);
                plat_rect(feet.x-5,feet.y-1,10,2,COL(GRASS,2));
                plat_image(feet.x-resident->w/2,feet.y-resident->h,resident,1,0,0);
            }
        }
    }
}

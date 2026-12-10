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
    case ',': case 'E': case 'S': case 'O': return COL(CANDY,5);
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

static void face(World a, World b, World c, World d, uint8_t color)
{
    Point p[] = {project(a.x,a.y,a.z), project(b.x,b.y,b.z),
                 project(c.x,c.y,c.z), project(d.x,d.y,d.z)};
    polygon(p, 4, color);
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

static void skyline(int dusk)
{
    plat_clear(COL(GRASS,4));
    plat_rect(0,TOP,WIDTH,7,dusk ? COL(VAPE,2) : COL(SKY,6));
    plat_rect(0,22,WIDTH,15,dusk ? COL(PASTEL_PINK,3) : COL(SKY,7));
    for (int i = -1; i < 11; ++i) {
        int x = i * 31 - ((camera_x / 24) % 31);
        int top = 29 - ((i + 12 + camera_x / (31 * 24)) % 3) * 3;
        Point p[] = {{x-9,39},{x+7,top+3},{x+15,top},{x+39,39}};
        polygon(p,4,dusk ? COL(SKY,2) : COL(MINT,4));
    }

}

static void terrain_mark(int x, int y)
{
    int wx = x*CELL, wy = y*CELL;
    char t = tile[y][x];
    int z = next_column[y][x].mark_height;
    if (t == '=' || t == 'L' || t == 'H' || t == 'M') {
        /* Inlaid pavers are world-space, including where the lane descends. */
        horizontal(wx+10,wy+37,wx+28,wy+39,z,COL(PEACH,5));
    } else if (t == '~' || t == ':' || t == ',') {
        int offset = ((x * 13 + y * 9) & 15);
        horizontal(wx+9+offset,wy+26,wx+22+offset,wy+29,z,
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
    /* Insets stay inside their tiles, so draw them over the complete strip. */
    if (camera_y-wy <= 540 && n >= wy+39)
        for (int i = x; i <= end; ++i)
            terrain_mark(i, y);
}

static void window(int x, int y, int z, int w)
{
    facade(x-3,x+w+3,y,z-3,z+25,COL(WOOD,3));
    facade(x,x+w,y,z,z+22,COL(SKY,5));
    facade(x+w/2-1,x+w/2+1,y,z,z+22,COL(BONE,7));
    facade(x,x+w,y,z+12,z+14,COL(BONE,7));
    facade(x-4,x+w+4,y,z-3,z-1,COL(BONE,7));
}

/* Foundations cover their authored blocked cells: two different stations
 * with the entrance aligned with the interaction point on the public road. */
static void building(int lab)
{
    int door = anchor[lab ? HOOF_PLACE_LAB : HOOF_PLACE_HOME][0];
    int front = anchor[lab ? HOOF_PLACE_LAB : HOOF_PLACE_HOME][1] - CELL/2;
    int x0 = (lab ? 19 : 2)*CELL+5, x1 = x0+3*CELL-10, back = front-2*CELL+5;
    if (front > camera_y-NEAR_Z || front < camera_y-FAR_Z ||
        x1 < camera_x-(camera_y-back) || x0 > camera_x+(camera_y-back)) return;
    int z = hoof_slice_ground(door,front);
    box(x0,x1,back,front,z,z+66,COL(BONE,6),lab ? COL(MINT,6) : COL(BONE,6),lab ? COL(MINT,4):COL(PEACH,4));
    facade(x0,x1,front,z,z+8,lab ? COL(STEEL,3) : COL(WOOD,4));
    if (lab) {
        box(x0-3,x1+3,back-3,front+3,z+65,z+74,COL(STEEL,5),COL(MINT,2),COL(STEEL,3));
        box(x0+88,x1-18,back+24,front-44,z+74,z+90,COL(SKY,6),COL(STEEL,3),COL(STEEL,4));
    } else {
        int ridge = back + (front-back)/2;
        int sx = camera_x < (x0+x1)/2 ? x0-5 : x1+5;
        Point end[] = {project(sx,back-4,z+67),project(sx,ridge,z+101),project(sx,front+4,z+67)};
        polygon(end,3,COL(PASTEL_PINK,2));
        face((World){x0-5,ridge,z+101},(World){x1+5,ridge,z+101},
             (World){x1+5,front+4,z+67},(World){x0-5,front+4,z+67},COL(PASTEL_PINK,4));
        /* Strips follow the pitch; their changing apparent widths expose
         * the roof plane as the camera travels along the avenue. */
        for (int seam = x0+27; seam < x1; seam += 39)
            face((World){seam,ridge,z+101},(World){seam+2,ridge,z+101},
                 (World){seam+2,front+4,z+67},(World){seam,front+4,z+67},COL(PASTEL_PINK,3));
        facade(x0-5,x1+5,front+4,z+63,z+68,COL(WOOD,3));
        box(x0+18,x0+31,ridge-8,ridge+8,z+98,z+117,COL(WOOD,5),COL(WOOD,3),COL(WOOD,2));
    }
    facade(door-15,door+15,front,z,z+45,COL(WOOD,2));
    facade(door-11,door+11,front,z,z+40,lab ? COL(STEEL,4) : COL(MINT,3));
    facade(door+5,door+8,front,z+17,z+20,COL(CANDY,7));
    if (door-x0 > 50) window(x0+12,front,z+22,29);
    window(x1-47,front,z+22,31);
    if (lab) window(x0+72,front,z+22,29);
    Point sign = project(door,front,z+61);
    if (camera_y-front < 355 && sign.x >= 14 && sign.x < WIDTH-15 &&
        sign.y >= TOP && sign.y+9 < BOTTOM) {
        int w = lab ? 23 : 28;
        plat_rect(sign.x-w/2,sign.y,w,9,COL(MINT,1));
        plat_text(sign.x-w/2+2,sign.y,lab ? "LAB" : "HOME",PAL_UI_CREAM);
    }
}

/* The provisions counter occupies the old two-cell grove beside the lane.
 * Its frontage and collision cells agree with the overhead map. */
static void market(void)
{
    int door=anchor[HOOF_PLACE_MARKET][0],front=anchor[HOOF_PLACE_MARKET][1]-CELL/2;
    int x0=9*CELL+5,x1=11*CELL-5,back=9*CELL+5;
    if(front>camera_y-NEAR_Z||front<camera_y-FAR_Z||
       x1<camera_x-(camera_y-back)||x0>camera_x+(camera_y-back)) return;
    box(x0,x1,back,front,0,58,COL(BONE,6),COL(PEACH,5),COL(WOOD,4));
    box(x0-3,x1+3,back-3,front+3,58,65,COL(MINT,5),COL(MINT,3),COL(MINT,2));
    facade(door-17,door+17,front,0,43,COL(WOOD,2));
    window(x0+8,front,20,24);
    box(x1-29,x1-5,front+1,front+14,0,14,COL(WOOD,5),COL(WOOD,3),COL(WOOD,2));
    box(x1-26,x1-8,front+3,front+12,14,20,COL(CANDY,6),COL(PEACH,5),COL(PEACH,4));
    Point sign=project(door,front,55);
    if(camera_y-front<355&&sign.x>=22&&sign.x<WIDTH-22&&sign.y>=TOP&&sign.y+9<BOTTOM) {
        plat_rect(sign.x-22,sign.y,44,9,COL(MINT,1));
        plat_text(sign.x-20,sign.y,"MARKET",PAL_UI_CREAM);
    }
}

/* A raised canopy faces the avenue between the field station and lab. */
static void bandstand(int supplied, unsigned route_stage, unsigned call_stage)
{
    int x = HOOF_BANDSTAND_X, front = HOOF_BANDSTAND_Y - 30, back = front - 34;
    if (front > camera_y-NEAR_Z || front < camera_y-FAR_Z ||
        x+48 < camera_x-(camera_y-back) || x-48 > camera_x+(camera_y-back)) return;
    box(x-45,x+45,back,front,0,6,COL(WOOD,5),COL(WOOD,3),COL(WOOD,2));
    if (supplied) {
        /* Folded sheets on a low table, beside the performance space. */
        box(x+13,x+33,back+12,front-5,6,14,COL(WOOD,5),COL(WOOD,3),COL(WOOD,2));
        box(x+14,x+32,back+13,front-6,14,21,PAL_UI_CREAM,COL(BONE,5),COL(BONE,6));
        facade(x+14,x+32,front-6,17,18,COL(MINT,4));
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
    facade(x-41,x-38,front,6,42,COL(MINT,2));
    facade(x+38,x+41,front,6,42,COL(MINT,2));
    box(x-47,x+47,back-2,front+2,40,45,COL(PASTEL_PINK,5),COL(PASTEL_PINK,3),COL(WOOD,3));
    Point sign = project(x, front, 43);
    if (camera_y-front < 300 && sign.x >= 20 && sign.x < WIDTH-20 &&
        sign.y >= TOP && sign.y+9 < BOTTOM) {
        plat_rect(sign.x-19,sign.y,38,9,COL(MINT,1));
        plat_text(sign.x-17,sign.y,"MUSIC",PAL_UI_CREAM);
    }
}

/* Layered conifers are rooted inside the impassable shrub cells. Their
 * world-space width and height determine the silhouette at every distance. */
static void tree(int x, int y, int z, int variation)
{
    int h = 52 + variation * 5;
    if (y >= camera_y-NEAR_Z || (y > camera_y-ARM+7 && x > camera_x-40 && x < camera_x+40)) return;
    Point base = project(x,y,z);
    if (base.x < -50 || base.x > WIDTH+50) return;
    facade(x-4,x+4,y,z,z+25,COL(WOOD,3));
    Point top = project(x-2,y,z+h);
    Point low = project(x,y,z+13);
    int r = max(2,project(x+19,y,z).x-base.x);
    if (low.y <= TOP || top.y >= BOTTOM) return;
    int mid = (top.y+low.y)/2;
    Point crown[] = {{top.x,top.y},{base.x+r-2,mid+1},{base.x+r+1,low.y-3},
                     {base.x+2,low.y},{base.x-r,low.y-2},{base.x-r+2,mid+3}};
    polygon(crown,6,COL(MINT,2));
    Point light[] = {{top.x,top.y},{base.x+2,mid},{base.x-2,low.y-3},
                     {base.x-r,low.y-2},{base.x-r+2,mid+3}};
    polygon(light,5,variation & 1 ? COL(GRASS,3) : COL(MINT,3));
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

static void track(void)
{
    int x = (anchor[HOOF_PLACE_EDGE][0]+anchor[HOOF_PLACE_SOIL][0])/2;
    int y = anchor[HOOF_PLACE_EDGE][1];
    if (y+26 >= camera_y-NEAR_Z || y < camera_y-FAR_Z) return;
    int z = hoof_slice_ground(x,y);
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
        if (row == 10) market();
        if (row == 12) { building(0); bandstand(shelter_supplied,route_stage,call_stage); building(1); }
        if (row == anchor[HOOF_PLACE_EDGE][1]/CELL) track();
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

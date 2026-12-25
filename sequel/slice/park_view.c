/* North-up chase camera. Tile corners, structures, flags and the resident
 * share a camera transform. Only the 240x109 field is rasterized. */
#include "park_view.h"
#include "park_camera.h"
#include "park_light.h"
#include "field_toys.h"
#include "slice.h"
#include "doomo/palette.h"
#include "doomo/platform.h"

#ifdef HOOF_PS1_FIELD_NATIVE
#include "../ports/ps1/field_gpu.h"
#endif

#if defined(HOOF_PS1_FIELD_NATIVE) || defined(DOOMO_PLATFORM_GBA)
#define PARK_STATION_DETAIL 1
#endif

#ifdef DOOMO_PLATFORM_GBA
#include "video_int.h"
#include "iwram_ovl.h"
/* The park and the HUD both draw direct to the Mode 4 page. Their hot
 * paths share a single overlay, selected once at the public view entry. */
#define PARK_HOT IWRAM_UI_CODE
/* What a hot function calls now and then: it stays in ROM. */
#define PARK_COLD __attribute__((noinline, long_call))
#else
#define PARK_HOT
#define PARK_COLD
#endif

#if defined(DOOMO_PLATFORM_PS2) && defined(DOOMO_HOOF_SLICE)
#include <string.h>
#include "../../ps2/src/game2d.h"
#define HOOF_PS2_FIELD 1
#ifndef HOOF_PS2_RASTER_REFERENCE
#define HOOF_PS2_SPANS 1
#endif
/* An off-axis lens follows just over the right shoulder. A longer arm
 * leaves space to the right of the walker while preserving the HUD bands. */
enum { FOCAL=156, ARM=196, CAMERA_HEIGHT=102, LENS_X=156, SHOULDER=64,
       LOW_ARM=162, LOW_HEIGHT=58 };
#else
enum { FOCAL=136, ARM=176, CAMERA_HEIGHT=94, LENS_X=120, SHOULDER=0,
       LOW_ARM=146, LOW_HEIGHT=54 };
#endif
/* The lower view (park_camera.h) drops the horizon LOW_SKY rows for more
 * sky; the skyline strip moves down with the far edge of the drawn land
 * (FAR_Z), which the lower lens sees nearer the horizon. */
enum { CELL = HOOF_SLICE_CELL, TOP = 15, BOTTOM = 124, WIDTH = 240,
       HORIZON = 27, NEAR_Z = 68, FAR_Z = 850, RECIP_SIZE = 1024,
       LOW_SKY = 24, LOW_RIDGE = LOW_SKY - (CAMERA_HEIGHT - LOW_HEIGHT) * FOCAL / FAR_Z };
#define COL(r, s) PAL_RAMP(RAMP_##r, s)
#if defined(HOOF_PS2_FIELD) && defined(HOOF_PS2_POLYGON_PREVIEW)
typedef HoofParkPoint Point;
static HoofParkPolygonSink park_polygon_sink;

void hoof_park_polygon_preview(HoofParkPolygonSink sink)
{
    park_polygon_sink = sink;
}
#else
typedef struct { int x, y; } Point;
#endif
typedef struct { int x, y, z; } World;
typedef struct { int x, step, end, index, dir; } Edge;

#ifndef HOOF_PS2_RASTER_REFERENCE   /* the PS2 test's second copy shares them */
HoofCamera hoof_camera;
int hoof_camera_free, hoof_camera_rx, hoof_camera_ry;
#endif
static int camera_x, camera_y, camera_z;
#ifndef HOOF_PS2_RASTER_REFERENCE
int hoof_park_hud_kept;
#endif
/* The view: raised (the chase lens) or lower. */
#ifdef DOOMO_PLATFORM_GBA
IWRAM_DATA static int horizon = HORIZON;   /* read by every projection */
#else
static int horizon = HORIZON;
#endif
static int cam_arm = ARM, cam_height = CAMERA_HEIGHT, sky_drop;
/* The walker itself. The eased camera trails it by a few units, so the
 * sight-line tests use the real position, not camera minus the arm. */
static int walker_x, walker_y;
static unsigned park_phase;

void hoof_park_phase(unsigned stride)
{
    park_phase = stride & 31u;
}
static uint16_t reciprocal[RECIP_SIZE], scale[RECIP_SIZE];
/* A window of the town (town.h) the size of the park. Inside the park it
 * is the park; outside it re-centres in steps of four cells. Rows and
 * columns elsewhere in this file are town cells; TILE and the others
 * turn them into window cells. */
enum { WIN_W = HOOF_SLICE_W, WIN_H = HOOF_SLICE_H };
static int win_c, win_r, win_loaded;
static char tile[WIN_H][WIN_W];
static int8_t height[WIN_H + 1][WIN_W + 1];
/* Functions that use these copy the origin once: WINDOW_ORIGIN. */
#define WINDOW_ORIGIN const int wc = win_c, wr = win_r
#define TILE(r,c) tile[(r)-wr][(c)-wc]
#define HEIGHT(r,c) height[(r)-wr][(c)-wc]
#define NEXT(r,c) next_column[(r)-wr][(c)-wc]
/* Each link includes its own column when that cell has something to draw. */
typedef struct {
    uint8_t surface, shrub;
    uint8_t last_surface, paint; /* end of the level strip and its palette index */
    int8_t mark_height;
} Column;
static Column next_column[WIN_H][WIN_W + 1];
/* Grass on the save's hills (town.h terrain): drawn two cells by two
 * (hill_blocks) rather than one face a cell. */
static uint8_t hill[WIN_H][WIN_W];
static int town_hills;   /* the save has a landform (seed != 0) */
static int anchor[HOOF_PLACES][2];


static int min(int a, int b) { return a < b ? a : b; }
static int max(int a, int b) { return a > b ? a : b; }

/* One cell in five. (v * 0xCCCD) >> 18 is v / 5 for v under 81920 (the
 * town's cells give under 1200): no library division per cell. */
static int grass_tuft(int x, int y)
{
    unsigned v = (unsigned)(x * 11 + y * 7);
    return v == ((v * 0xCCCDu) >> 18) * 5u;
}


static uint8_t terrain_paint(char t)
{
    switch (t) {
    case '=': case 'L': case 'H': case 'M': return COL(PEACH,6);
    case ':': return COL(STONE,5);
    case ',': case 'E': case 'S': case 'O': return COL(WOOD,6);
    case '~': return COL(SKY,4);
    case 'r': return COL(STONE,3);
    case 'w': return COL(WOOD,4);
    default: return 0;
    }
}

static void prepare_cast_shadows(void);
static void prepare_pond_bands(void);
#ifdef DOOMO_PLATFORM_GBA
static void bake_sky(int dusk);
#endif

/* Fill the window from the town map: tiles, corner heights and the
 * per-row links to the next column with something to draw. */
static void town_window_items(void);
/* Whether a window cell grows a hedge or a lone tree (shrub()'s rule). */
static int shrub_tile(char t, int col, int row)
{
    if (t == 'T') return 1;
    if (t != '#') return 0;
    if (row >= (int)HOOF_SLICE_H || col >= (int)HOOF_SLICE_W) return 1;
    if (row>=9 && row<=10 && col>=9 && col<=10) return 0;
    return row < 11 || row > 12 || !((col >= 2 && col <= 4) || (col >= 19 && col <= 21));
}

/* Fill window rows y0..y1-1 of the given arrays for origin (c0, r0):
 * tiles, corner heights and the per-row links to the next column with
 * something to draw. */
static void fill_window(char (*tl)[WIN_W], int8_t (*ht)[WIN_W + 1], Column (*nx)[WIN_W + 1],
                        uint8_t (*hl)[WIN_W], int c0, int r0, int y0, int y1)
{
    for (int y = y0; y <= y1; ++y) {
        for (int x = 0; x <= WIN_W; ++x)
            ht[y][x] = (int8_t)hoof_slice_corner_ground(c0 + x, r0 + y);
        if (y < y1) hoof_town_row(c0, r0 + y, WIN_W, tl[y]);
    }
    /* Flat, unmarked grass already has the background color. Index painted
     * ground and hedge cells separately so both passes can skip directly
     * to their next column while preserving the painter order. */
    for (int y = y0; y < y1; ++y) {
        Column next = {WIN_W, WIN_W, WIN_W, 0, 0};
        nx[y][WIN_W] = next;
        /* grass_tuft without a division: (11x + 7y) % 5 == (x + 2y) % 5. */
        int tuft = (c0 + WIN_W - 1 + 2 * (r0 + y)) % 5;
        for (int x = WIN_W - 1; x >= 0; --x, tuft = tuft ? tuft - 1 : 4) {
            char t = tl[y][x];
            int h = ht[y][x];
            int level = h == ht[y][x+1] && h == ht[y+1][x] && h == ht[y+1][x+1];
            hl[y][x] = (uint8_t)(!level && (t == '.' || t == '#' || t == 'T') &&
                                 (c0 + x >= (int)HOOF_SLICE_W || r0 + y >= (int)HOOF_SLICE_H));
            if ((t != '.' && t != '#' && t != 'T' && t != ' ' && t != 'B') || (t == '.' && !tuft && !hl[y][x]) ||
                (!level && !hl[y][x]))
                next.surface = x;
            if (shrub_tile(t, c0 + x, r0 + y)) next.shrub = x;
            /* Equal-height, equally painted tiles share the exact projected
             * edge. Only their outer edges need scan conversion. */
            uint8_t adjacent = next.paint;
            next.paint = terrain_paint(t);
            if (x+1 == WIN_W || !level || !next.paint || next.paint != adjacent ||
                h != ht[y][x+2] || h != ht[y+1][x+2])
                next.last_surface = x;
            int gx = (c0 + x) * CELL, gy = (r0 + y) * CELL;
            if (next.paint == COL(PEACH,6))
                next.mark_height = hoof_slice_ground(gx+19,gy+39);
            else if (t == '~' || t == ':' || t == ',')
                next.mark_height = hoof_slice_ground(gx+21,gy+25);
            else next.mark_height = 0;
            nx[y][x] = next;
        }
    }
}

static void load_window(int c0, int r0)
{
    win_c = c0; win_r = r0; win_loaded = 1;
    town_hills = hoof_town_seed() != 0;
    fill_window(tile, height, next_column, hill, c0, r0, 0, WIN_H);
    town_window_items();
}

/* A window shift is staged: a few rows a frame into a second copy, then
 * one copy into place (a whole fill costs the GBA about 15 ms). The old
 * window still covers the walker meanwhile. */
#ifdef DOOMO_PLATFORM_GBA
enum { STAGE_ROWS = 2 };   /* two rows a frame (about 2 ms with the hills): the town frames are full */
#else
enum { STAGE_ROWS = 3 };
#endif
static char stage_tile[WIN_H][WIN_W];
static int8_t stage_height[WIN_H + 1][WIN_W + 1];
static Column stage_next[WIN_H][WIN_W + 1];
static uint8_t stage_hill[WIN_H][WIN_W];
static int stage_c, stage_r, stage_row = -1;

/* The window for a walker: the park while it is in view, else centred
 * near the walker (the camera looks north, so mostly ahead). */
static unsigned win_terrain;   /* the terrain generation the window holds */
static void follow_window(int x, int y)
{
    int pc = x / CELL, pr = y / CELL;
    /* A new landform (a load, a new story): the window refills in stages
     * like a shift (the old ground stays drawn meanwhile), so a landform
     * that finishes while the household walks costs no frame. */
    static int restage;
    if (win_terrain != hoof_town_terrain_generation()) {
        win_terrain = hoof_town_terrain_generation();
        town_hills = hoof_town_seed() != 0;
        /* The park window holds the park only, which no landform touches. */
        if (!win_loaded || win_c || win_r) { restage = 1; stage_row = -1; }
    }
    int c0 = pc <= 18 ? 0 : max(0, min((int)HOOF_TOWN_W - WIN_W, (pc - 10) / 4 * 4));
    int r0 = pr <= 15 ? 0 : max(0, min((int)HOOF_TOWN_H - WIN_H, (pr - 12) / 4 * 4));
    if (win_loaded && !restage && c0 == win_c && r0 == win_r) { stage_row = -1; return; }
    /* A jump (a new game, a load) or a walker near the old window's edge:
     * fill it now. */
    if (!win_loaded || pc < win_c + 3 || pc > win_c + WIN_W - 4 || pr < win_r + 8 || pr > win_r + WIN_H - 2) {
        stage_row = -1; restage = 0;
        load_window(c0, r0);
        return;
    }
#ifdef DOOMO_PLATFORM_GBA
    /* The GBA stages a shift in frames with room (the last one under
     * 29 ms of work); a walker within two cells of the full-fill edge
     * stages it anyway. */
    if (!restage && gba_work_last > 29u * 16780u &&
        pc >= win_c + 5 && pc <= win_c + WIN_W - 6 && pr >= win_r + 10 && pr <= win_r + WIN_H - 4) return;
#endif
    if (stage_row < 0 || stage_c != c0 || stage_r != r0) { stage_c = c0; stage_r = r0; stage_row = 0; }
    int rows = STAGE_ROWS;
#ifdef DOOMO_PLATFORM_GBA
    /* With the hills each row costs more on the GBA: two a frame (a shift
     * takes nine frames; the walker would need six cells to reach the old
     * window's edge). A new landform under a window that stays put: the old
     * ground covers the walker as long as it takes, so one a frame. */
    rows = restage && c0 == win_c && r0 == win_r ? 1 : 2;
#endif
    int end = min(WIN_H, stage_row + rows);
    fill_window(stage_tile, stage_height, stage_next, stage_hill, c0, r0, stage_row, end);
    stage_row = end;
    if (stage_row < WIN_H) return;
    memcpy(tile, stage_tile, sizeof tile);
    memcpy(height, stage_height, sizeof height);
    memcpy(next_column, stage_next, sizeof next_column);
    memcpy(hill, stage_hill, sizeof hill);
    win_c = c0; win_r = r0; stage_row = -1; restage = 0;
    town_window_items();
}

void hoof_park_prepare(void)
{
    for (int i = 1; i < RECIP_SIZE; ++i) {
        reciprocal[i] = 32768 / i;
        if (i >= NEAR_Z) scale[i] = (FOCAL * 4096 + i / 2) / i;
    }
    load_window(0, 0);
    for (int i = 0; i < HOOF_PLACES; ++i)
        hoof_slice_anchor((HoofSlicePlace)i, &anchor[i][0], &anchor[i][1]);
    prepare_cast_shadows();
    prepare_pond_bands();
#ifdef DOOMO_PLATFORM_GBA
    /* Entering a timed evening game must not build an atlas on its first tick. */
    bake_sky(0);
    bake_sky(1);
#endif
}

static Point project(int x, int y, int z)
{
    int depth = camera_y - y;
    int k = scale[max(NEAR_Z, min(depth, RECIP_SIZE - 1))];
    return (Point){LENS_X + (((x - camera_x) * k) >> 12),
                   horizon + (((camera_z - z) * k) >> 12)};
}

#if defined(DOOMO_PLATFORM_GBA) || defined(HOOF_HOST_TESTS) || !(defined(PSN00BSDK) || defined(DOOMO_PLATFORM_PS1) || \
                                     defined(DOOMO_PLATFORM_PS2) || defined(DOOMO_PLATFORM_DC))
/* Where a point on the ground is in the last picture (the GBA's loupe). */
int hoof_park_point(int x, int y, int *sx, int *sy)
{
    int depth = camera_y - y;
    if (depth < NEAR_Z || depth > 460) return 0;
    Point p = project(x, y, hoof_slice_ground(x, y) + 3);
    *sx = p.x; *sy = p.y;
    return 1;
}
#endif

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
    while (end - p >= 4) {
        p[0] = ink; p[1] = ink; p[2] = ink; p[3] = ink;
        p += 4;
    }
    while (p < end) *p++ = ink;
    if (last) *end = (*end & ~last) | (ink & last);
}

static PARK_HOT void fill_band_pair(int y, int end, int ax, int bx, int da, int db, uint32_t ink);

/* A solid band between two edges. A field frame fills about 900 rows of
 * three words, so the cost is the row's set-up, not its stores: the edges
 * are put in order and a band outside the page dropped once, and each row
 * then takes one read-modify-write at either end (a solid ink shifted by
 * whole bytes is its own mask) and a jump into a run of stores. Edges
 * that cross inside the band (rounding at a vertex) keep the row-by-row
 * order of fill_band_pair, which draws a solid ink the same. */
static PARK_HOT void fill_band(int y, int end, int ax, int bx, int da, int db, uint32_t ink)
{
    int n = end - y;
    if (n <= 0) return;
    if (ax > bx) { int t = ax; ax = bx; bx = t; t = da; da = db; db = t; }
    int al = ax + (n - 1) * da, bl = bx + (n - 1) * db;
    if (al > bl) { fill_band_pair(y,end,ax,bx,da,db,ink); return; }
    if (max(bx, bl) < 256 || min(ax, al) >= WIDTH * 256) return;
    uint8_t *row = (uint8_t *)gba_back + y * WIDTH;
    int x0, x1, m, w;
    uint8_t *p;
    __asm__ volatile(
        "1:\n\t"
        "mov %[x0], %[ax], asr #8\n\t"
        "bic %[x0], %[x0], %[x0], asr #31\n\t"
        "mov %[x1], %[bx], asr #8\n\t"
        "cmp %[x1], #240\n\t"
        "movgt %[x1], #240\n\t"
        "cmp %[x1], %[x0]\n\t"
        "ble 9f\n\t"
        "bic %[m], %[x0], #3\n\t"
        "add %[p], %[row], %[m]\n\t"
        "rsb %[m], %[m], %[x1]\n\t"             /* bytes from the first word to the right edge */
        "ands %[x0], %[x0], #3\n\t"
        "beq 3f\n\t"
        "mov %[x0], %[x0], lsl #3\n\t"
        "cmp %[m], #4\n\t"
        "blt 7f\n\t"
        "ldr %[w], [%[p]]\n\t"
        "mvn %[x1], #0\n\t"
        "bic %[w], %[w], %[x1], lsl %[x0]\n\t"
        "orr %[w], %[w], %[ink], lsl %[x0]\n\t"
        "str %[w], [%[p]], #4\n\t"
        "sub %[m], %[m], #4\n\t"
        "3:\n\t"
        "subs %[m], %[m], #32\n\t"
        "blt 5f\n\t"
        "4:\n\t"
        ".rept 8\n\tstr %[ink], [%[p]], #4\n\t.endr\n\t"
        "subs %[m], %[m], #32\n\t"
        "bge 4b\n\t"
        "5:\n\t"                                /* m + 32 bytes left: 0 to 31 */
        "mvn %[w], %[m], asr #2\n\t"            /* 7 - whole words */
        "add pc, pc, %[w], lsl #2\n\t"
        "nop\n\t"
        ".rept 7\n\tstr %[ink], [%[p]], #4\n\t.endr\n\t"
        "ands %[m], %[m], #3\n\t"
        "beq 9f\n\t"
        "mov %[m], %[m], lsl #3\n\t"
        "ldr %[w], [%[p]]\n\t"
        "mov %[w], %[w], lsr %[m]\n\t"
        "mov %[w], %[w], lsl %[m]\n\t"
        "rsb %[m], %[m], #32\n\t"
        "orr %[w], %[w], %[ink], lsr %[m]\n\t"
        "str %[w], [%[p]]\n\t"
        "b 9f\n\t"
        "7:\n\t"                                /* both ends in one word */
        "mvn %[x1], #0\n\t"
        "mov %[x1], %[x1], lsl %[x0]\n\t"
        "mov %[m], %[m], lsl #3\n\t"
        "mvn %[w], #0\n\t"
        "bic %[x1], %[x1], %[w], lsl %[m]\n\t"
        "ldr %[w], [%[p]]\n\t"
        "bic %[w], %[w], %[x1]\n\t"
        "and %[x1], %[x1], %[ink]\n\t"
        "orr %[w], %[w], %[x1]\n\t"
        "str %[w], [%[p]]\n\t"
        "9:\n\t"
        "add %[ax], %[ax], %[da]\n\t"
        "add %[bx], %[bx], %[db]\n\t"
        "add %[row], %[row], #240\n\t"
        "subs %[n], %[n], #1\n\t"
        "bne 1b\n\t"
        : [row] "+r" (row), [n] "+r" (n), [ax] "+r" (ax), [bx] "+r" (bx),
          [x0] "=&r" (x0), [x1] "=&r" (x1), [m] "=&r" (m), [w] "=&r" (w), [p] "=&r" (p)
        : [da] "r" (da), [db] "r" (db), [ink] "r" (ink) : "cc", "memory");
}

/* A dithered band: ink is the even-row word and shifts one pixel a row.
 * Kept apart so the solid fill keeps its tight register use. */
static PARK_HOT void fill_band_pair(int y, int end, int ax, int bx, int da, int db, uint32_t ink)
{
    volatile uint32_t *row = (volatile uint32_t *)gba_back + y * (WIDTH / 4);
    uint32_t odd = ink >> 8 | ink << 24;
    if (y & 1) { uint32_t t = ink; ink = odd; odd = t; }
    for (; y < end; ++y) {
        int x0 = max(0, min(ax, bx) >> 8), x1 = min(WIDTH, max(ax, bx) >> 8);
        if (x1 > x0) fill_span(row, x0, x1, ink);
        uint32_t t = ink; ink = odd; odd = t;
        ax += da;
        bx += db;
        row += WIDTH / 4;
    }
}
#define FILL(y,e,a,b,da,db,ink) (((ink) ^ (ink) >> 8) & 0xffu ? \
    fill_band_pair(y,e,a,b,da,db,ink) : fill_band(y,e,a,b,da,db,ink))

#elif defined(HOOF_PS2_SPANS)
/* The scan converter already clipped the span. Send its bytes directly
 * to the same indexed page that holds the HUD and sprites. */
static void fill_band(int y, int end, int ax, int bx, int da, int db, uint32_t ink)
{
    uint8_t *row=ps2_indexed_fb+y*PS2_GAME_W;
    for (; y<end; ++y,row+=PS2_GAME_W) {
        int left=max(0,min(ax,bx)>>8), right=min(WIDTH,max(ax,bx)>>8);
        if (right>left) {
            if ((ink ^ ink >> 8) & 0xffu) {
                /* Dithered ink: the even-parity pixels take the low byte. */
                for (int x=left; x<right; ++x)
                    row[x]=(uint8_t)(((x+y)&1) ? ink >> 8 : ink);
            } else memset(row+left,(uint8_t)ink,(size_t)(right-left));
#ifdef HOOF_PS2_NATIVE
            ps2_hoof_index_span(left,y,right-left);
#endif
        }
        ax+=da; bx+=db;
    }
}
#define FILL fill_band
#endif

#if defined(DOOMO_PLATFORM_GBA) || defined(HOOF_PS2_SPANS)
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
    FILL(y, end, ax, bx, da, db, ink);
}
#endif

/* Second paint of a dithered fill (0 = solid). Set only around one draw. */
static uint8_t pair_ink;

#if defined(DOOMO_PLATFORM_GBA) || defined(HOOF_PS2_SPANS)
static inline __attribute__((always_inline)) uint32_t ink_word(uint8_t color)
{
    if (!pair_ink || pair_ink == color) return color * 0x01010101u;
    return (pair_ink | (uint32_t)color << 8) * 0x00010001u;
}
#endif

#ifdef HOOF_PS1_SOFT_FILL
/* The PS1 CPU frame: a and b alternate in one pass of word stores, b where
 * x+y is even. Returns 0 while the native field records the draw. */
int hoof_ps1_pair_rect(int x, int y, int w, int h, uint8_t a, uint8_t b);
#endif

#if !defined(DOOMO_PLATFORM_GBA) && !defined(HOOF_PS2_SPANS)
/* The pair paint covers the pixels where x+y is even. Ports differ on
 * whether plat_checker's phase follows the rect or the screen, so each
 * row starts on an even cell and both readings agree. */
static void pair_rect(int x, int y, int w, int h, uint8_t color)
{
#ifdef HOOF_PS1_FIELD_NATIVE
    if (pair_ink && pair_ink != color && hoof_ps1_field_blend(x,y,w,h,color,pair_ink)) return;
#endif
#ifdef HOOF_PS1_SOFT_FILL
    if (pair_ink && pair_ink != color && hoof_ps1_pair_rect(x,y,w,h,color,pair_ink)) return;
#endif
    plat_rect(x, y, w, h, color);
    if (!pair_ink || pair_ink == color) return;
    for (int j = 0; j < h; ++j) {
        int odd = (x + y + j) & 1;
        if (w > odd) plat_checker(x + odd, y + j, w - odd, 1, pair_ink);
    }
}
#endif

/* The lit paint of a surface, with its far-bank pair inside the blend. */
static inline __attribute__((always_inline)) uint8_t lit(unsigned color, int depth)
{
    pair_ink = park_band_ink(color, depth);
    return park_surface_ink(color, depth);
}

static PARK_HOT void polygon(const Point *p, int n, uint8_t color)
{
#if defined(DOOMO_PLATFORM_GBA) || defined(HOOF_PS2_SPANS)
    uint32_t ink = ink_word(color);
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
#if !defined(DOOMO_PLATFORM_GBA) && !defined(HOOF_PS2_SPANS)
    int span_left = 0, span_right = 0, span_top = y;
#endif
    Edge a = {0, 0, y, first, 1}, b = {0, 0, y, first, -1};
    while (y < bottom) {
        if (a.end <= y) advance(&a, p, n, y);
        if (b.end <= y) advance(&b, p, n, y);
        int end = min(bottom, min(a.end, b.end));
#if defined(DOOMO_PLATFORM_GBA) || defined(HOOF_PS2_SPANS)
        FILL(y, end, a.x, b.x, a.step, b.step, ink);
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
                    pair_rect(span_left, span_top, span_right - span_left, y - span_top, color);
                span_left = x0;
                span_right = x1;
                span_top = y;
            }
            a.x += a.step;
            b.x += b.step;
        } while (++y < end);
#endif
    }
#if !defined(DOOMO_PLATFORM_GBA) && !defined(HOOF_PS2_SPANS)
    if (span_left < span_right)
        pair_rect(span_left, span_top, span_right - span_left, y - span_top, color);
#endif
}

/* Export convex surfaces only. Hand-projected, potentially concave
 * decorations (pond outlines, arrows) keep the software path. */
#if defined(HOOF_PS2_FIELD) && defined(HOOF_PS2_POLYGON_PREVIEW)
static inline void surface_polygon(const Point *p, int n, uint8_t color)
{
    if (park_polygon_sink) park_polygon_sink(p,n,color,TOP,BOTTOM);
#ifdef HOOF_PS2_NATIVE
    ps2_hoof_terrain_ink(ps2_hoof_terrain_polygon(p,n,color,TOP,BOTTOM));
#endif
    polygon(p,n,color);
#ifdef HOOF_PS2_NATIVE
    ps2_hoof_terrain_ink(0);
#endif
}
#else
#define surface_polygon polygon
#endif

/* Most faces are wholly in the frustum. Clip just the crossing faces in
 * world space so a roof or side wall can pass the lens one edge at a time. */
static PARK_HOT void world_polygon(const World *world, int n, unsigned color)
{
    int limit = camera_y - NEAR_Z;
    Point points[10]; /* One extra vertex can enter at the near plane. */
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
    if (count >= 3) surface_polygon(points,count,lit(color,camera_y-world[0].y));
    pair_ink = 0;
}

static void triangle(World a, World b, World c, unsigned color)
{
    World vertices[] = {a,b,c};
    world_polygon(vertices,3,color);
}

#ifdef HOOF_PS1_FIELD_NATIVE
/* These known-convex world faces go to the PS1. Irregular pond outlines,
 * narrow markings and near-plane crossings retain their ordered span draw. */
static int ps1_quad(const Point *p, int z0, int z1, int z2, int z3, unsigned color)
{
    if (color < PAL_RAMP_BASE || color > 255) return 0;
    unsigned material;
    switch ((color-PAL_RAMP_BASE)/PAL_RAMP_SHADES) {
    case RAMP_STONE: case RAMP_STEEL: material=HOOF_GPU_STONE; break;
    case RAMP_WOOD: material=HOOF_GPU_WOOD; break;
    case RAMP_GRASS: material=HOOF_GPU_GRASS; break;
    case RAMP_PEACH: material=HOOF_GPU_STONE; break;
    case RAMP_PASTEL_PINK: material=HOOF_GPU_ROOF; break;
    case RAMP_BONE:
        // Keep the white trim crisp. Only broad upright plaster faces
        // have room for a siding pattern between the sills and eaves.
        if (z0!=z2 || p[1].x-p[0].x<26 || p[2].y-p[0].y<18) return 0;
        material=HOOF_GPU_SIDING;
        break;
    default: return 0;
    }
    const HoofPs1Vertex v[]={{p[0].x,p[0].y,z0},{p[1].x,p[1].y,z1},
                            {p[2].x,p[2].y,z2},{p[3].x,p[3].y,z3}};
    return hoof_ps1_field_quad(v,park_surface_ink(color,z0),material);
}
#endif

static PARK_HOT void face(World a, World b, World c, World d, unsigned color)
{
    int limit = camera_y - NEAR_Z;
    if (a.y <= limit && b.y <= limit && c.y <= limit && d.y <= limit) {
        Point p[] = {project(a.x,a.y,a.z), project(b.x,b.y,b.z),
                     project(c.x,c.y,c.z), project(d.x,d.y,d.z)};
#ifdef HOOF_PS1_FIELD_NATIVE
        if (ps1_quad(p,camera_y-a.y,camera_y-b.y,camera_y-c.y,camera_y-d.y,color)) return;
#endif
        surface_polygon(p,4,lit(color,camera_y-a.y));
        pair_ink = 0;
    } else {
        World vertices[] = {a,b,c,d};
        world_polygon(vertices,4,color);
    }
}

static PARK_HOT void horizontal(int x0, int y0, int x1, int y1, int z, unsigned color)
{
    int k0 = scale[max(NEAR_Z, min(camera_y - y0, RECIP_SIZE - 1))];
    int k1 = scale[max(NEAR_Z, min(camera_y - y1, RECIP_SIZE - 1))];
    int sy0 = horizon + (((camera_z - z) * k0) >> 12);
    int sy1 = horizon + (((camera_z - z) * k1) >> 12);
    /* Thin ground inlays often collapse to one projected edge. Reject
     * empty row ranges before projecting x or entering the scan converter.
     * The bottom edge is exclusive, including for planes above the camera. */
    if (sy0 == sy1 || max(sy0, sy1) <= TOP || min(sy0, sy1) >= BOTTOM) return;
    int dx0 = x0 - camera_x, dx1 = x1 - camera_x;
    Point p[] = {
        {LENS_X + ((dx0 * k0) >> 12), sy0}, {LENS_X + ((dx1 * k0) >> 12), sy0},
        {LENS_X + ((dx1 * k1) >> 12), sy1}, {LENS_X + ((dx0 * k1) >> 12), sy1}
    };
#ifdef HOOF_PS1_FIELD_NATIVE
    if (ps1_quad(p,camera_y-y0,camera_y-y0,camera_y-y1,camera_y-y1,color)) return;
#endif
    surface_polygon(p, 4, lit(color,camera_y-y0));
    pair_ink = 0;
}

/* A piece of ground between two edges of one row of cells: north corner
 * heights a and b, south corner heights c and d. The row lies in front of
 * the near plane. */
#ifdef DOOMO_PLATFORM_GBA
/* A field row holds up to fifteen of these on the survey grade, so the row
 * looks its two scales up once (ground_strip) and the pieces share them. */
static IWRAM_DATA struct { int k0, k1, depth; } strip;
static inline __attribute__((always_inline)) void ground_strip(int y0, int y1)
{
    strip.depth = camera_y - y0;
    strip.k0 = scale[max(NEAR_Z, min(camera_y - y0, RECIP_SIZE - 1))];
    strip.k1 = scale[max(NEAR_Z, min(camera_y - y1, RECIP_SIZE - 1))];
}
static PARK_HOT void ground_piece(int x0, int x1, int a, int b, int c, int d, unsigned color)
{
    int k0 = strip.k0, k1 = strip.k1, dx0 = x0 - camera_x, dx1 = x1 - camera_x;
    int z = camera_z, h = horizon;
    Point p[] = {
        {LENS_X + ((dx0 * k0) >> 12), h + (((z - a) * k0) >> 12)},
        {LENS_X + ((dx1 * k0) >> 12), h + (((z - b) * k0) >> 12)},
        {LENS_X + ((dx1 * k1) >> 12), h + (((z - c) * k1) >> 12)},
        {LENS_X + ((dx0 * k1) >> 12), h + (((z - d) * k1) >> 12)}
    };
    polygon(p, 4, lit(color, strip.depth));
    pair_ink = 0;
}
#define ground_quad(x0, x1, y0, y1, a, b, c, d, color) ground_piece(x0, x1, a, b, c, d, color)
#else
static void ground_quad(int x0, int x1, int y0, int y1, int a, int b, int c, int d, unsigned color)
{
    if (a==b && a==c && a==d) horizontal(x0,y0,x1,y1,a,color);
    else face((World){x0,y0,a},(World){x1,y0,b},(World){x1,y1,c},(World){x0,y1,d},color);
}
#endif

/* South-facing rectangles project to rectangles for a north-up camera. */
static PARK_HOT void facade(int x0, int x1, int y, int z0, int z1, unsigned color)
{
    if (y > camera_y-NEAR_Z) return;
    Point a = project(x0,y,z1), b = project(x1,y,z0);
#ifdef HOOF_PS1_FIELD_NATIVE
    if (a.x<b.x && a.y<b.y) {
        Point p[]={{a.x,a.y},{b.x,a.y},{b.x,b.y},{a.x,b.y}};
        int z=camera_y-y;
        if (ps1_quad(p,z,z,z,z,color)) return;
    }
#endif
    int l = max(a.x,0), r = min(b.x,WIDTH), t = max(a.y,TOP), base = min(b.y,BOTTOM);
    if (r <= l || base <= t) return;
    uint8_t ink = lit(color,camera_y-y);
#if defined(DOOMO_PLATFORM_GBA) || defined(HOOF_PS2_SPANS)
    if (pair_ink) FILL(t,base,l*256,r*256,0,0,ink_word(ink));
    else plat_rect(l,t,r-l,base-t,ink);
#else
    pair_rect(l,t,r-l,base-t,ink);
#endif
    pair_ink = 0;
}

/* Ground contact on a south wall: a dithered band one step darker at its
 * foot, so the building settles into the paving it stands on. */
static void wall_foot(int x0, int x1, int y, int z, unsigned color)
{
    int depth = camera_y-y;
    if (y > camera_y-NEAR_Z || depth > 470 || (color & 7u) == 0) return;
    Point a = project(x0,y,z+7), b = project(x1,y,z);
    int l = max(a.x,0), r = min(b.x,WIDTH), t = max(a.y,TOP), base = min(b.y,BOTTOM);
    if (r <= l || base <= t) return;
    uint8_t ink = park_surface_ink(color,depth);
    pair_ink = park_surface_ink(color-1,depth);
#if defined(DOOMO_PLATFORM_GBA) || defined(HOOF_PS2_SPANS)
    FILL(t,base,l*256,r*256,0,0,ink_word(ink));
#else
    pair_rect(l,t,r-l,base-t,ink);
#endif
    pair_ink = 0;
}

static void wall_side(int x, int back, int front, int z0, int z1, unsigned color)
{
    /* The west wall sees the low sun. East walls retain their authored
     * shadow paint; glass carries its own lamp/sky reflection. */
    if (camera_x < x && color >= PAL_RAMP_BASE && color < PARK_GLASS && (color & 7u) != 7u)
        ++color;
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

/* The skyline is drawn once per change of light. The eight opaque strips
 * wrap as the camera walks, with no per-frame mountain tessellation. */
enum { SKY_TILE_W = 64, SKY_TILES = 8, SKY_ROWS = 27 };
#ifdef DOOMO_PLATFORM_GBA
/* Only the visible width plus the full range of scroll needs storage. */
enum { SKY_WORDS = (WIDTH + (HOOF_SLICE_W*CELL + SHOULDER)/16 + 3)/4 };
static uint32_t ridge_pixels[2][SKY_ROWS][SKY_WORDS];
#else
static uint8_t ridge_pixels[SKY_TILES][SKY_TILE_W*SKY_ROWS];
static DoomoImage ridge_images[SKY_TILES];
#endif

static void bake_sky(int dusk)
{
    static const uint8_t far[] = {
        17,13,7,12,16,11,5,10,13,9,4,9,16,12,7,11,
        15,12,8,4,12,16,14,9,13,8,10,16,12,6,12,15
    };
    static const uint8_t near[] = {
        17,19,16,13,17,20,19,15,14,17,12,16,20,18,13,9,
        15,17,21,18,12,15,19,17,13,16,20,19,15,12,16,19
    };
    for (int i=0; i<SKY_TILES; ++i) {
        for (int col=0; col<SKY_TILE_W; ++col) {
            int wx=i*SKY_TILE_W+col, k=wx>>4, nk=(k+1)&31, f=wx&15;
#ifdef DOOMO_PLATFORM_GBA
            if (wx>=SKY_WORDS*4) return;
#endif
            int distant=(far[k]*(16-f)+far[nk]*f)>>4;
            int middle=(near[k]*(16-f)+near[nk]*f)>>4;
            int spur=(middle+near[k]+near[nk])/3+2;
            int foot=23+((wx>>4)&1);
            int tip=foot-3+((wx>>2)&1);
            tip += (wx&3)==0 ? 0 : (wx&3)==2 ? 2 : 1;
            for (int y=0; y<SKY_ROWS; ++y) {
                uint8_t ink;
                /* Graded sky: deeper at the zenith, paler toward the
                 * ridge, with one dithered row pair at each step. */
                int odd=(wx+y)&1;
                if (dusk) ink=y<5 || (y<7 && odd) ? COL(VAPE,2) :
                              y<12 || (y<14 && odd) ? COL(VAPE,4) : COL(PASTEL_PINK,4);
                else ink=y<3 || (y<5 && odd) ? COL(SKY,5) :
                         y<8 || (y<10 && odd) ? COL(SKY,6) : COL(SKY,7);
                /* Narrow horizontal cloud shelves separate the far peaks. */
                int cloud=(wx+(y<7 ? 0 : 103))&127;
                if ((y==4 && cloud>5 && cloud<30) || (y==5 && cloud<45) ||
                    (y==10 && cloud>27 && cloud<58))
                    ink=dusk ? COL(PASTEL_PINK,5) : COL(BONE,7);
#ifdef PARK_STATION_DETAIL
                /* The lamps and stars scroll with the baked skyline. */
                if (dusk && y<5 && ((wx+43*y)&63)==11) ink=COL(BONE,7);
#endif
                if (y>=distant) {
                    ink=dusk ? COL(VAPE,3) : PAL_PAINT(PAINT_SKY,2);
                    if (far[nk]>far[k] && y>distant+1) ink=dusk ? COL(VAPE,2) : COL(SKY,6);
                    if (distant<11 && y<distant+2 && far[k]>far[nk])
                        ink=dusk ? COL(PASTEL_PINK,5) : COL(SKY,7);
                }
                if (y>=middle)
                    ink=dusk ? (y<spur && near[nk]>near[k] ? COL(SKY,2) : COL(VAPE,3)) :
                        (y<spur && near[nk]>near[k] ? COL(MINT,4) : COL(MINT,5));
                /* Small groups of lit ridge houses. Bake into the
                 * scroll strips once, with no extra per-frame draws. */
                int block=(wx/37)*37, sx=wx-block, base=21-((block/37)&3);
                if (sx>=4 && sx<=12 && y>=base-6 && y<=base) {
                    int roof=(sx<8 ? 8-sx : sx-8)/2;
                    if (y>=base-4) {
                        ink=dusk ? COL(VAPE,1) : COL(MINT,4);
                        if ((sx==6 || sx==9) && y==base-3)
                            ink=dusk ? COL(CANDY,6) : COL(SKY,7);
                    } else if (y>=base-6+roof) ink=dusk ? COL(SKY,1) : COL(MINT,3);
                }
                if (y>=tip) ink=dusk ? COL(SKY,1) : COL(MINT,3);
                if (y>=foot+1) ink=dusk ? COL(MINT,1) : COL(MINT,4);
#ifdef DOOMO_PLATFORM_GBA
                ((uint8_t *)ridge_pixels[dusk][y])[wx]=ink;
#else
                ridge_pixels[i][y*SKY_TILE_W+col]=ink;
#endif
            }
        }
#ifndef DOOMO_PLATFORM_GBA
        ridge_images[i]=(DoomoImage){SKY_TILE_W,SKY_ROWS,ridge_pixels[i],doomo_image_new_uid()};
#endif
    }
}

#ifdef DOOMO_PLATFORM_GBA
/* One contiguous DMA per sky scanline. The walkable district only pans
 * through the first 96 columns, leaving room for all 240 visible pixels. */
static void blit_ridge(int dusk, int scroll)
{
    uint16_t *dst=gba_back+(TOP+sky_drop)*(WIDTH/2);
    for (int y=0; y<SKY_ROWS; ++y) {
        const uint16_t *src=(const uint16_t *)ridge_pixels[dusk][y]+scroll/2;
        dma3_copy16(dst,src,WIDTH/2);
        dst+=WIDTH/2;
    }
}
#endif

/* Open grass is graded by depth. Each field row samples the lawn at its
 * own ground distance: mown stripes stay fixed to the world as the walker
 * moves, and the far rows dither into the distant colour bank. On GBA a
 * two-colour row costs the same word stores as a plain one. */
#ifdef DOOMO_PLATFORM_GBA
/* A whole 240-pixel row in fifteen four-word store-multiples: VRAM takes
 * them in sequential cycles, quicker than a DMA fill and its set-up. */
static inline __attribute__((always_inline, target("arm"))) void fill_row(volatile uint32_t *row, uint32_t ink)
{
    __asm__ volatile(
        "mov r4, %[ink]\n\tmov r5, %[ink]\n\tmov r6, %[ink]\n\tmov r7, %[ink]\n\t"
        ".rept 15\n\tstmia %[p]!, {r4-r7}\n\t.endr"
        : [p] "+r" (row) : [ink] "r" (ink) : "r4", "r5", "r6", "r7", "memory");
}
#endif

static inline __attribute__((always_inline)) void ground_row(int y, uint8_t a, uint8_t b)
{
#ifdef DOOMO_PLATFORM_GBA
    uint32_t ink = (y & 1) ? (uint32_t)b | a << 8 : (uint32_t)a | b << 8;
    fill_row((volatile uint32_t *)gba_back + y * (WIDTH / 4), ink | ink << 16);
#else
#ifdef HOOF_PS1_SOFT_FILL
    if (b != a && hoof_ps1_pair_rect(0, y, WIDTH, 1, a, b)) return;
#endif
    plat_rect(0, y, WIDTH, 1, a);
    if (b != a) plat_checker(y & 1, y, WIDTH - (y & 1), 1, b);
#endif
}

static PARK_HOT void lawn(void)
{
    uint8_t near = park_light_rows[0][COL(GRASS,4)];
    uint8_t mown = park_light_rows[0][COL(GRASS,5)];
    uint8_t far = park_light_rows[1][COL(GRASS,4)];
    uint8_t haze = park_light_rows[1][COL(GRASS,5)];
    int lift = camera_z * FOCAL;
    for (int y = TOP + sky_drop + SKY_ROWS; y < BOTTOM; ++y) {
        int depth = (lift * reciprocal[y - horizon]) >> 15;
        int stripe = ((camera_y - depth) >> 5) & 1;
        if (depth > 640) ground_row(y, far, (y & 2) ? haze : far);
        else if (depth > 470) ground_row(y, near, far);
        else ground_row(y, near, stripe ? mown : near);
    }
}

/* The sky follows the town clock (town.h): the sun climbs from the east
 * (right of a north view) to the west and sinks low and warm; at night
 * the moon and a few stars; birds cross by day; grey cloud on wet and
 * misty days, mist over the far ridge. All from the life clock. */
static void life_sky(int dusk)
{
    int m = hoof_life_minute(), light = hoof_life_light(), weather = hoof_life_weather();
    int y0 = TOP + sky_drop;
    if (weather == HOOF_WEATHER_RAIN || weather == HOOF_WEATHER_FOG) {
        uint8_t grey = dusk ? COL(STONE,2) : COL(STONE,5), low = dusk ? COL(STONE,1) : COL(STONE,4);
        unsigned drift = hoof_life_tick / 6u + (unsigned)camera_x / 16u;
        for (int i = 0; i < 5; ++i) {
            int w = 40 + i * 7, cx = (int)((i * 97u + drift) % 300u) - 40, cy = y0 + 1 + (i * 3 & 7);
            plat_rect(cx, cy, w, 3, grey);
            plat_rect(cx + 4, cy + 3, w - 8, 1, low);
        }
        if (weather == HOOF_WEATHER_FOG) {
            /* Mist over the far ridge: its lower rows fade into one haze. */
            uint8_t haze = dusk ? COL(VAPE,2) : COL(SKY,6);
            plat_rect(0, y0 + SKY_ROWS - 14, WIDTH, 14, haze);
            plat_checker((y0 + SKY_ROWS - 19) & 1, y0 + SKY_ROWS - 19, WIDTH, 5, haze);
        }
        return;
    }
    if (light == HOOF_LIGHT_NIGHT || (dusk && light >= HOOF_LIGHT_DUSK)) {
        int moon = 60 + (m % 720) / 6 - camera_x / 64;
        plat_rect(moon + 1, y0 + 2, 4, 1, COL(BONE,7));
        plat_rect(moon, y0 + 3, 6, 3, COL(BONE,7));
        plat_rect(moon + 1, y0 + 6, 4, 1, COL(BONE,7));
        plat_rect(moon + 3, y0 + 3, 3, 3, COL(VAPE,2));
        for (int i = 0; i < 9; ++i) {
            int sx = (int)((i * 53u + (unsigned)camera_x / 32u) % 240u), sy = y0 + 1 + (i * 7) % 11;
            if (((hoof_life_tick >> 4) + (unsigned)i) % 7u) plat_rect(sx, sy, 1, 1, COL(BONE,7));
        }
        return;
    }
    /* 06:00 at the right edge to 20:00 at the left; highest at 13:00. */
    int t = m < 6 * 60 ? 0 : m > 20 * 60 ? 840 : m - 6 * 60;
    int sun = 226 - t * 216 / 840 - camera_x / 56;
    int y = y0 + 1 + ((t - 420) * (t - 420)) / 22000;
    uint8_t glow = light == HOOF_LIGHT_LOW_SUN ? COL(LAVA,6) : dusk ? COL(BONE,7) : COL(CANDY,7);
    plat_rect(sun+1,y,5,1,glow);
    plat_rect(sun,y+1,7,4,glow);
    plat_rect(sun+1,y+5,5,1,glow);
    if (light != HOOF_LIGHT_DAY && light != HOOF_LIGHT_LOW_SUN) return;
    /* Two little flocks cross the sky, wings up and down. */
    for (int f = 0; f < 2; ++f) {
        unsigned span = 330u, p = (hoof_life_tick * (unsigned)(2 + f) / 3u + (unsigned)f * 170u) % span;
        int bx = f ? (int)p - 40 : 280 - (int)p, by = y0 + 4 + f * 5 + (int)((p / 9u) & 1u);
        for (int b = 0; b < 3; ++b) {
            int x = bx + b * 7 * (f ? -1 : 1), yy = by + (b & 1) * 2, up = ((hoof_life_tick >> 2) + (unsigned)b) & 1;
            uint8_t ink = COL(STONE,2);
            plat_rect(x - 2, yy + up, 2, 1, ink);
            plat_rect(x, yy + 1 - up, 1, 1, ink);
            plat_rect(x + 1, yy + up, 2, 1, ink);
        }
    }
}

/* How far the field draws land and things. The GBA's town windows stop
 * at 660 units, the PS1's software field at 730 (their town frames are
 * full; the skyline cards stand in beyond); the park and the 3D fields
 * draw to FAR_Z. */
static int town_drawn_far = FAR_Z;
static int town_draw_z(void) { return town_drawn_far; }

/* The town beyond the drawn land (FAR_Z): each kit building farther off
 * stands on the horizon as a flat card in the far colours, so the clock
 * tower and the roofs of the next district show over the trees. */
static void skyline_cards(int dusk)
{
    if (hoof_life_weather() == HOOF_WEATHER_FOG) return;   /* lost in the mist */
    int base = TOP + sky_drop + SKY_ROWS - 1, roof_top = TOP + sky_drop + 1;
    /* Kit boxes straight from the ROM table (town.h's insets; no copy in RAM). */
    for (unsigned i = 0; i < hoof_town_kit_count(); ++i) {
        const HoofKit *k = hoof_town_kit(i);
        int y1 = (k->row + k->d) * CELL - HOOF_KIT_INSET;
        int depth = camera_y - y1;
        if (depth <= town_draw_z() + 40 || depth > 2800) continue;
        int x0 = k->col * CELL + HOOF_KIT_INSET, x1 = (k->col + k->w) * CELL - HOOF_KIT_INSET;
        int k12 = FOCAL * 4096 / depth;
        int sx0 = LENS_X + (((x0 - camera_x) * k12) >> 12), sx1 = LENS_X + (((x1 - camera_x) * k12) >> 12);
        if (sx1 < 0 || sx0 >= WIDTH || sx1 <= sx0) continue;
        int eave = (hoof_kit_eave(k) * k12) >> 12, rise = (hoof_kit_rise(k) * k12) >> 12;
        if (eave < 1) eave = 1;
        if (sx0 < 0) sx0 = 0;
        if (sx1 > WIDTH) sx1 = WIDTH;
        int w = sx1 - sx0;
        /* The building's own paint in the far bank, its roof a shade
         * darker; never above the strip (the HUD band is above it). */
        static const uint8_t walls[] = {COL(PEACH,4), COL(FLESH,3), COL(STONE,4), COL(WOOD,4), COL(MINT,4)};
        static const uint8_t roofs[] = {COL(PASTEL_PINK,2), COL(STEEL,2), COL(MINT,1)};   /* town_view.inc's sides */
        uint8_t wall = dusk ? COL(VAPE,2) : park_light_rows[1][walls[k->wall % 5u]];
        uint8_t roof = dusk ? COL(VAPE,1) : park_light_rows[1][roofs[k->roof % 3u]];
        int top = max(roof_top, base - eave);
        plat_rect(sx0, top, w, base - top, wall);
        if (k->style == HOOF_KIT_TOWER) {
            int t = max(roof_top, top - rise);
            if (top > t) plat_rect(sx0 + w / 4, t, max(1, w - w / 2), top - t, roof);
        } else if (rise > 0 && top > roof_top) {
            int t = max(roof_top, top - rise / 2);
            plat_rect(sx0, t, w, top - t, roof);
            int t2 = max(roof_top, t - (rise - rise / 2));
            if (w > 4 && t > t2) plat_rect(sx0 + w / 4, t2, w / 2, t - t2, roof);
        }
    }
}

/* Rain over the whole field: short streaks falling with the clock. */
static void life_rain(void)
{
    if (hoof_life_weather() != HOOF_WEATHER_RAIN) return;
    int h = BOTTOM - TOP - sky_drop;
    uint8_t ink = park_is_evening() ? COL(VAPE,4) : COL(SKY,6);
#ifdef DOOMO_PLATFORM_GBA
    enum { STREAKS = 14 };   /* the GBA's frame has the least room */
#else
    enum { STREAKS = 24 };
#endif
    for (int i = 0; i < STREAKS; ++i) {
        unsigned seed = (unsigned)i * 2654435761u;
        int x = (int)(((seed >> 8) + (unsigned)camera_x / 4u) & 255u);
        int y = (int)(((seed >> 16) + hoof_life_tick * 7u) & 127u);
        if (x >= WIDTH || y >= h) continue;
        y += TOP + sky_drop;
        plat_rect(x, y, 1, y + 4 < BOTTOM ? 4 : BOTTOM - y, ink);
    }
}

static void skyline(int dusk)
{
#ifndef DOOMO_PLATFORM_GBA
    static int baked=-1;
    if (dusk!=baked) { bake_sky(dusk); baked=dusk; }
#endif
    /* The ridge and lawn cover every field row; clear only the HUD bands
     * (every port since Dec 21: the PS1 spent a sixth of a field frame on
     * the full clear). */
    if (!hoof_park_hud_kept) {
        plat_rect(0,0,WIDTH,TOP,park_surface_ink(COL(GRASS,4),0));
        plat_rect(0,BOTTOM,WIDTH,160-BOTTOM,park_surface_ink(COL(GRASS,4),0));
    }
#ifdef DOOMO_PLATFORM_GBA
    if (!plat_draw_skipped()) lawn();
#else
    lawn();
#endif
    int scroll=(camera_x/16)&~1;
    /* The lower view's open sky above the strip: its zenith colour. */
    if (sky_drop) plat_rect(0,TOP,WIDTH,sky_drop,dusk ? COL(VAPE,2) : COL(SKY,5));
#ifdef DOOMO_PLATFORM_GBA
    blit_ridge(dusk,scroll);
#else
    for (int x=-(scroll%SKY_TILE_W), i=scroll/SKY_TILE_W; x<WIDTH; x+=SKY_TILE_W,++i)
        plat_image(x,TOP+sky_drop,&ridge_images[i&(SKY_TILES-1)],1,0,0);
#endif
    /* Three cumulus puffs at different heights slide past at their own
     * parallax as the walker moves. A still view is redrawn identically. */
    unsigned drift=(unsigned)camera_y/8u;
    for (int i=0; i<3; ++i) {
        int w=22+i*9, cx=(int)((i*131+drift/6u+(unsigned)(camera_x*(i+1))/64u)%330u)-45;
        int cy=TOP+2+((i*5)&7);
        uint8_t body=dusk ? COL(PASTEL_PINK,5) : COL(BONE,7);
        uint8_t belly=dusk ? COL(VAPE,4) : COL(SKY,7);
        plat_rect(cx+w/4,cy-2,w/3,2,body);
        plat_rect(cx+w/2,cy-3,w/4,1,body);
        plat_rect(cx,cy,w,2,body);
        plat_rect(cx+2,cy+2,w-4,1,belly);
    }
    life_sky(dusk);
    skyline_cards(dusk);
}

/* Cross sections sit inside the three blocked water footprints. Their end
 * points trace the banks around the curved inlets, including the narrow
 * southern arm of the west pond. Adjacent rows share the same end section. */
typedef struct { int16_t y, left, right; } PondSection;
typedef struct {
    int x,y,width,tree_x;
    const PondSection *sections;
    unsigned count;
} Pond;
static const PondSection west_water[] = {
    {2,94,154},{12,43,211},{32,17,239},{64,7,250},{94,5,237},
    {118,7,194},{128,9,126},{153,12,119},{192,16,112},
    {221,27,102},{243,46,86},{251,58,72}
};
static const PondSection eastern_water[] = {
    {3,56,116},{13,29,152},{39,12,177},{64,8,186},{90,18,172},
    {110,38,149},{122,72,103}
};
static const PondSection south_water[] = {
    {2,86,159},{15,49,202},{36,17,233},{64,7,247},
    {91,23,225},{115,54,190},{125,96,139}
};
#define POND_SECTIONS(s) s, (unsigned)(sizeof(s)/sizeof((s)[0]))
static const Pond ponds[] = {
    {64,128,256,121,POND_SECTIONS(west_water)},
    {1280,64,192,90,POND_SECTIONS(eastern_water)},
    {448,960,256,118,POND_SECTIONS(south_water)}
};
/* A shoreline section belongs to the one tile row containing its north
 * vertex. Sorted controls allow a two-byte interval per pond/row. The
 * frame never revisits the other sections even when the lens turns. */
static struct { uint8_t first, end; } pond_bands[sizeof ponds/sizeof ponds[0]][HOOF_SLICE_H];
static void prepare_pond_bands(void)
{
    for (unsigned p=0;p<sizeof ponds/sizeof ponds[0];++p) {
        const Pond *pond=&ponds[p];
        unsigned i=0;
        for (unsigned row=0;row<HOOF_SLICE_H;++row) {
            int first=(int)row*CELL-pond->y;
            while (i+1<pond->count && pond->sections[i].y<first) ++i;
            pond_bands[p][row].first=(uint8_t)i;
            while (i+1<pond->count && pond->sections[i].y<first+CELL) ++i;
            pond_bands[p][row].end=(uint8_t)i;
        }
    }
}

/* Mirror the north-bank tree through the water plane at z=-4. Restrict
 * its silhouette to the current strip, including the bend in the inlet.
 * Only the screen rows occupied by the reflected crown are visited. */
static void pond_reflection(const Pond *p, World l0, World r0, World l1, World r1)
{
    int x=p->x+p->tree_x, y=p->y+10, depth=camera_y-y;
    if (depth<NEAR_Z || depth>520) return;
    Point root=project(x,y,-8), tip=project(x-3,y,-82);
    int radius=max(2,(27*scale[depth])>>12);
    if (root.x+radius<0 || root.x-radius>=WIDTH) return;
    Point a=project(l0.x,l0.y,-4), b=project(r0.x,r0.y,-4);
    Point c=project(l1.x,l1.y,-4), d=project(r1.x,r1.y,-4);
    int start=max(TOP,max(root.y,a.y)), end=min(BOTTOM,min(tip.y,c.y));
    if (start>=end) return;
    int inv=reciprocal[c.y-a.y], tree_inv=reciprocal[tip.y-root.y];
    int dl=((c.x-a.x)*inv)>>7, dr=((d.x-b.x)*inv)>>7;
    int left=a.x*256+(start-a.y)*dl, right=b.x*256+(start-a.y)*dr;
    for (int py=start;py<end;++py,left+=dl,right+=dr) {
        int t=((py-root.y)*tree_inv)>>7;
        int w=t<42 ? max(1,radius/7) : t<98 ? radius*(t-30)/68 :
              t<181 ? radius : radius*(255-t)/74;
        int cx=root.x+((t>>4)&1);
        int lo=max(0,max(left>>8,cx-w)), hi=min(WIDTH,min(right>>8,cx+w));
        if (hi<=lo || (t>55 && ((t+8)%55)<8)) continue;
        uint8_t ink=park_surface_ink(t<42 ? COL(SKY,3) : PAL_PAINT(PAINT_TEAL,0),depth);
        plat_rect(lo,py,hi-lo,1,ink);
    }
}

static void pond_strip(int col, int row)
{
    unsigned pond=row>=15 ? 2u : col>=20 ? 1u : 0u;
    const Pond *p=&ponds[pond];
    int depth=camera_y-row*CELL;
    if (p->x+p->width < camera_x-depth || p->x > camera_x+depth) return;
    /* A far pond projects to a few rows. Submit the entire shoreline once,
     * even when the first row lies just beyond the far clipping distance. */
    if (camera_y-(p->y+p->sections[p->count-1].y)>400) {
        if (row!=max(p->y/CELL,(camera_y-FAR_Z)/CELL)) return;
        Point outline[2*sizeof west_water/sizeof west_water[0]];
        for (unsigned i=0;i<p->count;++i) {
            const PondSection *s=&p->sections[i];
            outline[i]=project(p->x+s->left,p->y+s->y,-4);
            outline[2*p->count-1-i]=project(p->x+s->right,p->y+s->y,-4);
        }
        polygon(outline,(int)p->count*2,park_surface_ink(COL(SKY,4),depth));
        return;
    }
#ifdef HOOF_POND_REFERENCE
    int first=row*CELL-p->y;
    for (unsigned i=0;i+1<p->count;++i) {
        PondSection a=p->sections[i], b=p->sections[i+1];
        if (a.y<first || a.y>=first+CELL) continue;
#else
    for (unsigned i=pond_bands[pond][row].first;i<pond_bands[pond][row].end;++i) {
        PondSection a=p->sections[i], b=p->sections[i+1];
#endif
        int y0=p->y+a.y,y1=p->y+b.y;
        if (y0>=camera_y-NEAR_Z) break;
        int l0=p->x+a.left,r0=p->x+a.right,l1=p->x+b.left,r1=p->x+b.right;
        World left0={l0+5,y0,-4},left1={l1+5,y1,-4};
        World right0={r0-5,y0,-4},right1={r1-5,y1,-4};
        face(left0,right0,right1,left1,COL(SKY,4));
        if (depth>470) continue;
        /* Open water reflects the sky; the two shallow shelves take their
         * color from the reeds and the sandy bottom. */
        int w0=(r0-l0)/6,w1=(r1-l1)/6;
        face(left0,(World){l0+w0,y0,-4},(World){l1+w1,y1,-4},left1,COL(MINT,4));
        face((World){r0-w0/2,y0,-4},right0,right1,(World){r1-w1/2,y1,-4},
             PAL_PAINT(PAINT_TEAL,1));
        pond_reflection(p,left0,right0,left1,right1);
        int span=(r0-l0+r1-l1)/2;
        if (span>65 && y1-y0>12) {
            int my=(y0+y1)/2, mid=(l0+r0+l1+r1)/4;
            int shimmer=((int)(park_phase>>3)+(int)i)&3;
            int ax=mid+span/7+(shimmer==1 ? 2 : 0);
            horizontal(ax,my,ax+span/8,my+4,-4,COL(SKY,6));
            horizontal(mid-span/4,my+6,mid-span/4+span/10,my+9,-4,COL(SKY,5));
        }
        face((World){l0,y0,0},left0,left1,(World){l1,y1,0},COL(WOOD,4));
        face(right0,(World){r0,y0,0},(World){r1,y1,0},right1,COL(BONE,5));
    }
}

static PARK_COLD void terrain_mark(int x, int y)
{
    WINDOW_ORIGIN;
    int wx = x*CELL, wy = y*CELL;
    char t = TILE(y,x);
    int z = NEXT(y,x).mark_height;
    if ((t == '=' && (x >= (int)HOOF_SLICE_W || y >= (int)HOOF_SLICE_H)) || t == 'B') {
        /* Town pavements: plain slabs; the kerbs carry the detail. */
    } else if (t == '=' || t == 'L' || t == 'H' || t == 'M') {
        /* The avenue has staggered stone joints, the narrower survey paths
         * have individual markers. All marks follow the walking surface. */
        if (y == 13) {
            horizontal(wx+8,wy+10,wx+10,wy+31,z,COL(PEACH,5));
            horizontal(wx+37,wy+34,wx+39,wy+54,z,COL(PEACH,5));
        } else {
            horizontal(wx+10,wy+37,wx+28,wy+40,z,COL(PEACH,5));
        }
    } else if (t == ':' || t == ',') {
        int offset = ((x * 13 + y * 9) & 15);
        horizontal(wx+9+offset,wy+25,wx+26+offset,wy+28,z,
                   t == ':' ? COL(STONE,6) : COL(CANDY,6));
    } else if (t == 'r' && camera_y-wy < 400) {
        /* The high street's centre line. */
        horizontal(wx+8,wy+30,wx+40,wy+34,0,COL(BONE,7));
    } else if (t == 'w') {
        /* Deck planks run across the boardwalk. */
        horizontal(wx+4,wy+20,wx+60,wy+22,1,COL(WOOD,2));
        horizontal(wx+4,wy+42,wx+60,wy+44,1,COL(WOOD,2));
    }
}

/* Open water outside the park: the Mere lies a little under the banks. */
static void lake_strip(int x, int end, int y, int near_y)
{
    int wx = x*CELL, wy = y*CELL, wx1 = (end+1)*CELL, n = min(wy+CELL, near_y);
    horizontal(wx,wy,wx1,n,-4,COL(SKY,4));
    int depth = camera_y-wy;
    if (depth > 470 || n < wy+40) return;
    for (int i = x; i <= end; ++i) {
        int shimmer = ((int)(park_phase>>3) + (int)(hoof_life_tick>>3) + i + y) & 3;
        int ax = i*CELL + 12 + shimmer*6;
        horizontal(ax,wy+20,ax+16,wy+23,-4,COL(SKY,6));
        if ((i + y) & 1) horizontal(ax+20,wy+44,ax+30,wy+46,-4,COL(SKY,5));
    }
}

/* Water in the park's ponds and in the Mere. */
static PARK_COLD void terrain_water(int x, int end, int y, int near_y)
{
    if (y < (int)HOOF_SLICE_H && x < (int)HOOF_SLICE_W) pond_strip(x,y);
    else lake_strip(x,end,y,near_y);
}

/* The near plane cuts a sloping cell: the ground heights along the cut. */
static PARK_COLD void terrain_cut(int wx, int n, int *c, int *d)
{
    *c = hoof_slice_ground(wx+CELL,n);
    *d = hoof_slice_ground(wx,n);
}

static PARK_COLD void terrain_tuft(int x, int y, int z)
{
    int wx = x*CELL, wy = y*CELL, depth = camera_y-wy;
    Point p=project(wx+28,wy+12,z);
    int w=max(2,(9*scale[depth])>>12);
    if (p.y<TOP+2 || p.y>=BOTTOM) return;
    uint8_t dark=park_surface_ink(COL(GRASS,3),depth);
    uint8_t light=park_surface_ink(COL(GRASS,5),depth);
    plat_rect(p.x-w,p.y,w+2,1,dark);
    if (depth<330) {
        Point blade[]={{p.x-w,p.y},{p.x-w-2,p.y-3},
            {p.x,p.y-1},{p.x+w/2,p.y-5},{p.x+1,p.y+1}};
        polygon(blade,5,light);
        if ((x+3*y)%4==1) plat_rect(p.x+w/2-1,p.y-6,3,2,
            park_surface_ink(COL(CANDY,6),depth));
    }
}

/* Kerb stones where the carriageway meets the pavements. */
static PARK_COLD void terrain_kerbs(int wx, int wx1, int wy, int n)
{
    horizontal(wx,wy,wx1,wy+5,2,COL(STONE,6));
    horizontal(wx,wy+59,wx1,n,2,COL(STONE,6));
    if (wy+59 < n) facade(wx,wx1,wy+59,0,2,COL(STONE,2));
}

/* The avenue's borders, broken where a path joins it from the north. */
static PARK_COLD void terrain_avenue(int x, int end, int y, int a)
{
    WINDOW_ORIGIN;
    int wx = x*CELL, wx1 = (end+1)*CELL, wy = y*CELL, start = wx;
    for (int i=x; i<=end; ++i) {
        char approach = y-1 >= wr ? TILE(y-1,i) : '#';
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

static PARK_HOT void terrain(int x, int end, int y, int near_y)
{
    WINDOW_ORIGIN;
    int wx = x*CELL, wy = y*CELL, n = wy + CELL, depth = camera_y-wy;
    char t = TILE(y,x);
    if (t == '~') { terrain_water(x,end,y,near_y); return; }
    n = min(n,near_y);
    int a = HEIGHT(y,x), b = HEIGHT(y,x+1);
    int c = HEIGHT(y+1,x+1), d = HEIGHT(y+1,x);
    if (n != wy + CELL && (a != d || b != c)) terrain_cut(wx,n,&c,&d);
    uint8_t color = NEXT(y,x).paint;
    if (!color) {
        if (a == b && a == c && a == d) {
            if (t == '.' && depth < 460 && grass_tuft(x, y)) terrain_tuft(x,y,a);
            return;
        }
        color = b < a || d < a ? COL(GRASS,3) : COL(GRASS,5);
    }
    int wx1 = (end+1)*CELL;
#ifdef HOOF_PS1_FIELD_NATIVE
    /* The avenue can run across an entire district in one strip. A single
     * affine quad stretches the paving blocks past the walker. Use tile
     * seams near the camera, keeping the distant strip cheap. */
    if (y==13 && color==COL(PEACH,6) && depth<400 &&
        a==b && a==c && a==d && end>x) {
        for (int i=x;i<=end;++i)
            horizontal(i*CELL,wy,(i+1)*CELL,n,a,color);
    } else
#endif
    {
#ifdef DOOMO_PLATFORM_GBA
        ground_strip(wy,n);
#endif
        ground_quad(wx,wx1,wy,n,a,b,c,d,color);
    }
    /* The gravel loop and the narrow lanes are edged with stone setts.
     * Their side edges follow the four sampled elevations into the basin. */
    if (y!=13 && (t==':' || t=='=') && depth<335) {
        uint8_t edge=t==':' ? COL(STONE,3) : COL(PEACH,4);
        if (x>wc && TILE(y,x-1)!=t)
            ground_quad(wx,wx+5,wy,n,a,a+1,d+1,d,edge);
        if (end+1<wc+WIN_W && TILE(y,end+1)!=t)
            ground_quad(wx1-5,wx1,wy,n,b+1,b,c,c+1,edge);
        if (y==8 && t==':')
            horizontal(wx,wy+56,wx1,wy+63,a,COL(STONE,4));
    }
    if (t == 'r' && depth < 470) terrain_kerbs(wx,wx1,wy,n);
    if (y == 13 && color == COL(PEACH,6)) terrain_avenue(x,end,y,a);
    /* Insets stay inside their tiles, so draw them over the complete strip. */
    if (depth > 540 || n < wy+39) return;
    int k0 = 0, k1 = 1;
    if ((color == COL(PEACH,6) && y != 13) || color == COL(STONE,5) || color == COL(WOOD,6)) {
        /* A path cell's one mark is three units deep: far off, both of its
         * edges fall on one screen row and there is nothing to draw. */
        int north = depth - (color == COL(PEACH,6) ? 37 : 25);
        k0 = scale[max(NEAR_Z,north)];
        k1 = scale[max(NEAR_Z,north-3)];
    }
    for (int i = x; i <= end; ++i) {
        int z = camera_z - NEXT(y,i).mark_height;
        if (k0 && (z*k0) >> 12 == (z*k1) >> 12) continue;
        terrain_mark(i, y);
    }
}

#include "park_shadow.inc"
#include "park_fixtures.inc"

static void window(int x, int y, int z, int w)
{
    facade(x-3,x+w+3,y,z-3,z+25,COL(WOOD,3));
    facade(x,x+w,y,z,z+22,park_glass_ink(COL(SKY,4)));
    facade(x+2,x+w-2,y,z+13,z+20,park_glass_ink(COL(SKY,6)));
    /* Inset panes catch a narrow diagonal reflection. Keep distant
     * windows simple and leave the warm night lighting unobstructed. */
    if (camera_y-y < 335 && !park_is_evening()) {
        facade(x+3,x+7,y,z+3,z+7,COL(SKY,6));
        facade(x+7,x+10,y,z+7,z+11,COL(SKY,6));
        facade(x+w-9,x+w-5,y,z+15,z+19,COL(SKY,7));
    }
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
        !(walker_y < back && walker_x >= left && walker_x <= right);
}

#ifdef HOOF_PS2_FIELD
#include "park_ps2.inc"
#endif

static void signboard(int x, int y, int z, int half, int reach, const char *name)
{
    if (camera_y-y < NEAR_Z || camera_y-y >= reach) return;
    Point sign = project(x,y,z);
    if (sign.x < half || sign.x+half > WIDTH || sign.y < TOP || sign.y+9 > BOTTOM) return;
    int dusk = park_is_evening();
    plat_rect(sign.x-half,sign.y,2*half,9,dusk ? COL(WOOD,1) : COL(MINT,1));
    plat_text(sign.x-half+2,sign.y,name,dusk ? COL(CANDY,6) : PAL_UI_CREAM);
}

#ifdef PARK_STATION_DETAIL
/* A small, forward-facing dormer grows out of the pitched station roof.
 * Build it in the same world coordinates as the eaves so the cheek and
 * the glass stay attached when passing along either side of the house. */
static void station_dormer(int x, int y, int z)
{
    if (camera_y-y<NEAR_Z || camera_y-y>375) return;
    int cheek = camera_x<x ? -1 : 1;
    int side = x+cheek*15;
    wall_side(side,y-22,y,z,z+13,COL(PEACH,4));
    facade(x-15,x+15,y,z,z+13,COL(BONE,6));
    World apex={x,y,z+24}, rim={x+cheek*19,y,z+12};
    face((World){x,y-28,z+24},(World){rim.x,y-28,rim.z},rim,apex,COL(PASTEL_PINK,2));
    triangle((World){x-19,y,z+12},apex,(World){x+19,y,z+12},COL(WOOD,2));
    triangle((World){x-12,y,z+12},(World){x,y,z+20},(World){x+12,y,z+12},COL(BONE,7));
    facade(x-10,x+10,y,z+1,z+13,COL(WOOD,2));
    facade(x-8,x+8,y,z+3,z+11,park_glass_ink(COL(SKY,4)));
    facade(x-7,x+8,y,z+8,z+11,park_glass_ink(COL(SKY,6)));
    facade(x-1,x+1,y,z+3,z+11,COL(BONE,7));
    facade(x-17,x+17,y,z-2,z+1,COL(WOOD,3));
}
#endif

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
#ifdef PARK_STATION_DETAIL
    if (camera_y-y < 320) {
        /* Recessed attic vent, fluted posts and projecting stone bases. */
        facade(door-6,door+6,y,z+62,z+66,COL(WOOD,3));
        facade(door-4,door+4,y,z+64,z+65,COL(WOOD,5));
        for (int i=-1;i<=1;i+=2) {
            int px=door+i*22;
            facade(px+1,px+3,y,z+4,z+47,COL(PEACH,4));
            facade(px-4,px+4,y,z+4,z+11,COL(WOOD,4));
            facade(px-4,px+4,y,z+10,z+13,COL(BONE,7));
        }
    }
#endif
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
            wall_side(side,wy+3,wy+24,z+24,z+44,park_glass_ink(COL(SKY,4)));
            wall_side(side,wy+4,wy+23,z+35,z+43,park_glass_ink(COL(SKY,6)));
        }
    }
    /* Eaves cast a two-tone shadow. Sill depth and the door panels
     * fall away once their width approaches a single pixel. */
    if (camera_y-front < 410) {
        facade(left,right,front,z+55,z+63,COL(PEACH,5));
        facade(left,right,front,z+59,z+63,COL(WOOD,4));
        facade(left,left+5,front,z+9,z+59,COL(BONE,7));
        facade(right-5,right,front,z+9,z+59,COL(PEACH,4));
    }
    facade(left,right,front,z,z+9,COL(WOOD,4));
    wall_foot(left,right,front,z,COL(WOOD,4));
    for (int i = 0; i < 2; ++i) {
        int wx = i ? right-43 : left+20;
        facade(wx-10,wx-4,front,z+19,z+47,COL(MINT,3));
        facade(wx+29,wx+35,front,z+19,z+47,COL(MINT,3));
        if (camera_y-front < 335) {
            facade(wx-4,wx+32,front,z+15,z+21,COL(PEACH,4));
            facade(wx-10,wx-8,front,z+19,z+47,COL(MINT,5));
        }
        window(wx,front,z+23,26);
#ifdef PARK_STATION_DETAIL
        if (camera_y-front<310) {
            // A projecting window box casts a lip shadow on the siding.
            box(wx-3,wx+29,front,front+5,z+12,z+18,COL(MINT,3),COL(WOOD,4),COL(WOOD,2));
            facade(wx-4,wx+30,front+5,z+16,z+18,COL(WOOD,6));
            facade(wx-1,wx+27,front+5,z+18,z+21,COL(GRASS,3));
            for (int j=0;j<3;j++) {
                int stem=wx+3+9*j;
                facade(stem,stem+4,front+5,z+19,z+23-j%2,
                       j==1 ? COL(CANDY,6) : COL(PASTEL_PINK,4));
            }
        }
#endif
    }
    facade(door-15,door+15,front,z,z+44,COL(WOOD,2));
    facade(door-11,door+11,front,z,z+40,COL(MINT,3));
    facade(door-7,door+7,front,z+22,z+35,park_glass_ink(COL(SKY,5)));
    if (camera_y-front < 300) {
        facade(door-8,door+8,front,z+5,z+19,COL(MINT,2));
        facade(door-6,door+6,front,z+6,z+16,COL(MINT,4));
    }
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
#ifdef HOOF_PS2_FIELD
    if (camera_y-front<480) {
        ps2_dormer(left+36,front-20,z+78);
        ps2_bay_window(right-30,front,z);
    }
#endif
#ifdef PARK_STATION_DETAIL
    station_dormer(right-42,front-17,z+76);
#endif
    porch(door,front,z);
}

/* The glass lantern on the lab roof has a hexagonal footprint. The two
 * front facets reflect the sky differently as the roof comes into view. */
static void lab_lantern(int x, int y, int z)
{
    World rim[] = {{x-31,y,z},{x-19,y+17,z},{x+16,y+17,z},{x+31,y,z}};
    World apex = {x,y-2,z+26};
    triangle(rim[0],apex,rim[1],park_glass_ink(COL(SKY,6)));
    triangle(rim[1],apex,rim[2],park_glass_ink(COL(SKY,5)));
    triangle(rim[2],apex,rim[3],park_glass_ink(COL(SKY,3)));
    facade(x-19,x+16,y+17,z-5,z,COL(STEEL,3));
    facade(x-2,x+2,y-2,z+26,z+39,COL(STEEL,2));
    facade(x-5,x+5,y-2,z+35,z+38,COL(CANDY,5));
}

static void laboratory(int left, int right, int back, int front, int door, int z)
{
    box(left,right,back,front,z,z+65,COL(BONE,6),COL(MINT,6),COL(MINT,4));
    facade(left,right,front,z,z+8,COL(STEEL,3));
    wall_foot(left,right,front,z,COL(STEEL,3));
    box(left-5,right+5,back-3,front+4,z+62,z+69,COL(STEEL,5),COL(MINT,2),COL(STEEL,3));
    lab_lantern(right-53,front-54,z+70);
    facade(door-16,door+16,front,z,z+44,COL(STEEL,2));
    facade(door-11,door+11,front,z,z+40,park_glass_ink(COL(SKY,4)));
    facade(door-8,door+8,front,z+21,z+36,park_glass_ink(COL(SKY,6)));
    facade(door+5,door+9,front,z+15,z+19,COL(CANDY,7));
    int a = door+37, b = right-12;
    facade(a-4,b+4,front,z+16,z+47,COL(MINT,2));
    facade(a,b,front,z+20,z+43,park_glass_ink(COL(SKY,4)));
    facade(a,b,front,z+32,z+41,park_glass_ink(COL(SKY,6)));
    for (int i = a+12; i < b; i += 18)
        facade(i,i+3,front,z+19,z+45,COL(BONE,7));
    facade(a-5,b+5,front,z+14,z+18,COL(STEEL,5));
#ifdef PARK_STATION_DETAIL
    if (camera_y-front<360) {
        box(a-8,b+8,front,front+10,z+46,z+50,COL(MINT,5),COL(MINT,3),COL(MINT,2));
        facade(a-8,b+8,front+10,z+49,z+51,COL(BONE,7));
        facade(a-8,b+8,front,z+44,z+46,COL(MINT,2));
    }
#endif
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

#include "town_view.inc"

/* Two shallow pools pick out the working counters on the Night Call route.
 * Both use pavement height and draw underneath the desks, steps and people. */
static void counter_light_pool(int x, int y)
{
    if (camera_y-y < NEAR_Z+22 || camera_y-y > 400) return;
    for (int inner=0; inner<2; ++inner) {
        int w = inner ? 21 : 34, d = inner ? 8 : 15;
        World ring[] = {{x-w,y,1}, {x-w/2,y-d,1}, {x+w/2,y-d,1},
                        {x+w,y,1}, {x+w/2,y+d,1}, {x-w/2,y+d,1}};
        world_polygon(ring,6,inner ? PARK_SPILL_CORE : PARK_SPILL_EDGE);
    }
}

/* Prismatic lamp glass, protective cap and bracket remain legible in the
 * amber window. The four rectangles share one depth and cannot cross. */
static void counter_lantern(int x, int y, int z)
{
    facade(x-5,x+6,y,z,z+14,COL(WOOD,2));
    facade(x-3,x+4,y,z+2,z+12,park_glass_ink(COL(SKY,5)));
    facade(x-2,x+1,y,z+3,z+10,park_glass_ink(COL(SKY,7)));
    facade(x-6,x+7,y,z+12,z+15,COL(STEEL,4));
}

/* Grocer's open counter, with a striped canvas awning pitched out over
 * the paving. The fascia and the crates stay legible at avenue distance. */
/* Matched signal posts on the two landings. Keep a clear opening below
 * the lip so the clapper and the new route pennants read from the road. */
static void signal_post(int x, int y, unsigned stage)
{
    int depth=camera_y-y;
    if (stage < HOOF_BELL_WAITING || depth < NEAR_Z || depth > 425 ||
        x+19 < camera_x-depth || x-19 > camera_x+depth) return;
    uint8_t enamel = stage == HOOF_BELL_CLEAR ? COL(MINT,4) : COL(PASTEL_PINK,3);
    int swing=0;
#ifdef HOOF_PS2_FIELD
    /* The clapper sweeps twice as far as the rim. */
    swing=wheel_sine[ps2_field_clock&63u]/23;
#endif
    for (int side=-1; side<=1; side+=2) {
        int px=x+side*13;
        box(px-2,px+2,y-6,y,0,53,COL(CANDY,5),COL(WOOD,3),COL(WOOD,2));
        facade(px-3,px+3,y,0,10,COL(MINT,2));
        for (int z=13;z<26;z+=8) facade(px-2,px+2,y,z,z+4,COL(BONE,7));
    }
    box(x-17,x+17,y-10,y+2,50,54,COL(MINT,6),enamel,COL(MINT,1));
    World peak={x,y-4,67}, l={x-19,y+3,54}, r={x+19,y+3,54};
    triangle((World){x-19,y-11,54},peak,l,COL(MINT,3));
    triangle(r,peak,(World){x+19,y-11,54},COL(MINT,1));
    triangle(l,peak,r,COL(MINT,2));
    facade(x-2,x+2,y-3,64,70,COL(CANDY,6));
    /* Recessed dark enamel separates brass from the organ pipes. */
    facade(x-11,x+11,y-5,24,50,COL(MINT,1));
    facade(x-1,x+1,y,44,50,COL(WOOD,2));
    int lip=x+swing;
    facade(lip+swing-2,lip+swing+2,y,25,32,COL(WOOD,2));
    face((World){x-4,y,45},(World){x+4,y,45},
         (World){lip+8,y,31},(World){lip-8,y,31},COL(CANDY,5));
    facade(lip-5,lip-2,y+1,32,41,COL(BONE,7));
    facade(lip+4,lip+7,y+1,31,37,COL(CANDY,3));
    box(lip-9,lip+9,y-7,y+2,29,33,COL(CANDY,7),COL(CANDY,4),COL(WOOD,3));
    for (int i=0;i<(stage==HOOF_BELL_CLEAR ? 2 : 1);++i) {
        int px=x-5+i*10;
        facade(px-3,px+3,y,10,20,enamel);
        triangle((World){px-3,y,10},(World){px+3,y,10},(World){px,y,6},enamel);
    }
}

static void market(unsigned call_stage)
{
    int door = anchor[HOOF_PLACE_MARKET][0], front = anchor[HOOF_PLACE_MARKET][1]-CELL/2;
    int left = 9*CELL+5, right = 11*CELL-5, back = 9*CELL+5;
    if (!visible_building(left-5,right+5,back-3,front+21)) return;
    int evening = park_is_evening();
    if (evening) counter_light_pool(door,front+35);
    box(left,right,back,front,0,62,COL(BONE,6),COL(PEACH,5),COL(WOOD,4));
    wall_foot(left,right,front,0,COL(PEACH,5));
    box(left-3,right+3,back-3,front+2,59,65,COL(MINT,4),COL(MINT,2),COL(MINT,2));
#ifdef HOOF_PS2_FIELD
    ps2_market_roof(door,front);
#endif
    facade(left+8,right-8,front,10,46,COL(WOOD,2));
    facade(left+12,right-12,front,20,40,COL(WOOD,1));
    if (evening) {
        /* Warm back wall behind the produce; its roof and posts stay cool. */
        facade(door-24,door+24,front,20,40,COL(WOOD,6));
        counter_lantern(door,front+2,25);
    }
    int outer = front+21;
    facade(left+1,left+5,outer,0,43,COL(MINT,2));
    facade(right-5,right-1,outer,0,43,COL(MINT,2));
    box(left+8,right-8,front+1,outer-3,0,18,COL(WOOD,5),COL(WOOD,4),COL(WOOD,2));
    facade(left+8,right-8,outer-3,14,18,COL(WOOD,3));
#ifdef HOOF_PS2_FIELD
    ps2_market_counter(left,right,outer-3);
#endif
    static const uint8_t produce[] = {COL(PASTEL_PINK,3),COL(CANDY,4),COL(GRASS,3)};
    for (int i=0; i<3; ++i) {
        int x = left+15+i*31;
        box(x,x+22,front+5,outer-5,18,24,produce[i]+1,produce[i],COL(WOOD,3));
        facade(x-1,x+23,outer-5,18,21,COL(WOOD,5));
        facade(x+3,x+8,outer-7,24,28,produce[i]);
        facade(x+12,x+17,outer-8,24,27,produce[i]+1);
#ifdef HOOF_PS2_FIELD
        facade(x+6,x+9,outer-7,27,30,COL(GRASS,4));
        facade(x+1,x+5,outer-5,19,21,COL(WOOD,2));
        facade(x+17,x+21,outer-5,19,21,COL(WOOD,2));
        facade(x+7,x+15,outer-4,18,22,COL(BONE,7));
#endif
    }
    for (int i=0; i<7; ++i) {
        int x0=left-5+i*18, x1=x0+18;
        uint8_t canvas = (i&1) ? COL(BONE,7) : COL(PEACH,3);
        face((World){x0,front-1,59},(World){x1,front-1,59},
             (World){x1,outer,44},(World){x0,outer,44},canvas);
        facade(x0,x1,outer,39,44,(i&1) ? COL(BONE,6) : COL(PEACH,2));
#ifdef HOOF_PS2_FIELD
        facade(x0+3,x1-3,outer,36,39,(i&1) ? COL(BONE,6) : COL(PEACH,2));
        facade(x0,x1,outer,43,45,canvas);
#endif
    }
#ifdef HOOF_PS2_FIELD
    ps2_market_lamp(left+3,outer+1);
    ps2_market_lamp(right-3,outer+1);
#endif
    facade(door-29,door+29,front,61,75,COL(MINT,1));
    signboard(door,front,74,20,355,"MARKET");
    signal_post(right-10,outer+4,call_stage);
}

/* A raised canopy faces the avenue between the field station and lab. */
static void bandstand(int supplied, unsigned route_stage, unsigned call_stage)
{
    int x = HOOF_BANDSTAND_X, front = HOOF_BANDSTAND_Y - 30, back = front - 34;
    if (!visible_building(x-55,x+55,back-6,front+10)) return;
    if (park_is_evening()) counter_light_pool(x+29,front+20);
#ifdef HOOF_PS2_FIELD
    ps2_organ_wing(x,back+12,-1);
    ps2_organ_wing(x,back+12,1);
#endif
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
            polygon(arrow,7,park_surface_ink(PAL_UI_CREAM,camera_y-ay));
        }
    }
    if (call_stage >= HOOF_CALL_EN_ROUTE) {
        facade(x+34,x+41,front+1,26,35,COL(WOOD,2));
        facade(x+35,x+40,front+2,28,33,COL(CANDY,7));
        if (call_stage >= HOOF_CALL_ANSWERED) {
            box(x-9,x+7,front-7,front-1,6,16,COL(BONE,6),COL(SKY,3),COL(SKY,2));
            facade(x-4,x+2,front-1,16,18,COL(WOOD,3));
        }
    }
    if (park_is_evening()) counter_lantern(x+29,front,30);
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
#ifdef HOOF_PS2_FIELD
    /* Folded copper seams, brass edge and scalloped valance. */
    if (camera_y-lip < 430) {
        for (int k=-30;k<=30;k+=15) {
            triangle((World){x+k-2,lip,47},ridge,(World){x+k+1,lip,47},COL(MINT,5));
        }
        facade(x-42,x+42,lip+1,45,47,COL(CANDY,6));
        for (int k=-35;k<=35;k+=10) {
            int z=38+(k/10 & 1)*2;
            triangle((World){x+k-5,lip,43},(World){x+k+5,lip,43},
                     (World){x+k,lip,z},COL(PASTEL_PINK,4));
            facade(x+k-1,x+k+1,lip+1,z-2,z+1,COL(CANDY,7));
        }
    }
#endif
    signboard(x,lip,55,17,300,"MUSIC");
    signal_post(x-55,lip+2,call_stage);
}

/* Six vertices around the equator give each near crown real depth. The
 * viewer sees different facets as the camera passes a branch. Reuse the
 * projected ring for both the sunlit crown and its darker underside. */
static void crown_facet(Point a, Point b, Point c, uint8_t color)
{
    if ((b.x-a.x)*(c.y-a.y) <= (b.y-a.y)*(c.x-a.x)) return;
    Point tri[]={a,b,c};
#ifdef HOOF_PS2_NATIVE
    ps2_hoof_terrain_ink(ps2_hoof_crown_triangle(tri,color,TOP,BOTTOM));
#endif
    polygon(tri,3,color);
#ifdef HOOF_PS2_NATIVE
    ps2_hoof_terrain_ink(0);
#endif
}

static void tree_crown(int x, int y, int z, int radius, int rise, int droop, int broadleaf)
{
    static const int8_t dx[]={-4,-2,2,4,2,-2};
    static const int8_t dy[]={0,-3,-3,0,3,3};
    static const uint8_t oak[]={COL(GRASS,5),COL(GRASS,4),COL(MINT,3),
                                COL(GRASS,3),COL(GRASS,4),COL(GRASS,5)};
    static const uint8_t fir[]={COL(MINT,4),COL(MINT,3),COL(MINT,2),
                                COL(MINT,2),COL(MINT,3),COL(MINT,4)};
    int depth=camera_y-y;
    Point top=project(x-radius/6,y-2,z+rise), low=project(x+2,y+1,z-droop);
    Point ring[6];
    for (int j=0;j<6;++j)
        ring[j]=project(x+radius*dx[j]/4,y+radius*dy[j]/4,z+(broadleaf && (j&1) ? 2 : 0));
    uint8_t under=park_surface_ink(broadleaf ? COL(GRASS,2) : COL(MINT,2),depth);
    for (int j=0;j<6;++j) {
        int next = j==5 ? 0 : j+1;
        if (droop) crown_facet(ring[j],low,ring[next],under);
        uint8_t lid=park_surface_ink(broadleaf ? oak[j] : fir[j],depth);
        crown_facet(ring[next],top,ring[j],lid);
    }
}

static void tree(int x, int y, int z, int variation)
{
    int depth=camera_y-y;
    if (depth<=NEAR_Z+20 || depth>=RECIP_SIZE ||
        (y>walker_y+7 && x>walker_x-42 && x<walker_x+42)) return;
    int h=58+variation*6, r=(27*scale[depth])>>12;
    Point base=project(x,y,z), peak=project(x-2,y,z+h);
    if (base.x+r<0 || base.x-r>=WIDTH || peak.y>=BOTTOM || base.y<=TOP) return;
    int oak=variation&1;
    if (depth>=320) {
        /* Distant crowns span fewer than twenty pixels. One opaque outline
         * replaces the ring geometry and shades into the far tree line. */
        int cx=base.x, t=peak.y, b=project(x,y,z+15).y, m=(t+b)/2;
        if (oak) {
            Point p[]={{cx-r,m},{cx-r/2,t+1},{cx+r/4,t},{cx+r,m-1},
                       {cx+r-1,b-2},{cx,b},{cx-r+1,b-1}};
            polygon(p,7,park_surface_ink(COL(GRASS,3),depth));
        } else {
            Point p[]={{cx,t},{cx+r*2/3,m},{cx+r/3,m},{cx+r,b},
                       {cx-r,b},{cx-r/3,m},{cx-r*2/3,m}};
            polygon(p,7,park_surface_ink(COL(MINT,3),depth));
        }
        /* A west-facing cluster and a shaded trunk break up flat
         * silhouettes without tessellating the distant canopy. */
        if (depth<560 && r>=6 && t>=TOP && m+2<BOTTOM) {
            int left=cx-r/2;
            uint8_t sun=park_surface_ink(oak ? COL(GRASS,5) : COL(MINT,5),depth);
            plat_rect(oak ? left : cx-r/4,t+(m-t)/2,oak ? r/2 : r/4,2,sun);
            plat_rect(left,m,r/2,1,sun);
        }
        if (b<base.y) facade(x-3,x+4,y,z,z+16,COL(WOOD,3));
        return;
    }
    facade(x-4,x+5,y,z,z+37,variation==3 ? COL(BONE,5) : COL(WOOD,2));
    facade(x-4,x-1,y,z+1,z+31,variation==3 ? COL(BONE,6) : COL(WOOD,4));
    if (oak) {
        triangle((World){x,y,z+18},(World){x-18,y-4,z+39},(World){x,y,z+27},COL(WOOD,3));
        tree_crown(x-11,y-6,z+43,18,h-43,14,1);
        tree_crown(x+10,y+3,z+39,22,h-43,16,1);
    } else {
        tree_crown(x,y,z+19,25,35,4,0);
        tree_crown(x-1,y-3,z+38,18,h-38,3,0);
    }
}

static void hedge_bank(int left, int right, int back, int front, int z)
{
    /* A low hedgerow has a beveled crown and a clipped face. South-facing
     * facets catch more light than the vertical earth under the leaves. */
    if (right<=left || front<=back) return;
    int bevel=min(5,(front-back)/2);
    if (camera_x<left) wall_side(left,back,front,z,z+8,COL(GRASS,2));
    if (camera_x>right) wall_side(right,back,front,z,z+8,COL(GRASS,2));
    facade(left,right,front,z,z+6,COL(WOOD,3));
    facade(left,right,front,z+4,z+10,COL(MINT,2));
    horizontal(left,back,right,front-bevel,z+13,COL(GRASS,3));
    face((World){left,front-bevel,z+13},(World){right,front-bevel,z+13},
         (World){right,front,z+9},(World){left,front,z+9},COL(GRASS,4));
}

static void hedge(int west, int east, int row, int player_y)
{
    WINDOW_ORIGIN;
    int back=row*CELL+3, front=min(back+CELL-6,camera_y-NEAR_Z);
    int l=west*CELL+2, r=(east+1)*CELL-2;
    int z=HEIGHT(row,west);
    if (front<=back) return;
    if (camera_y-front>400) {
        box(l,r,back,front,z,z+11,COL(GRASS,3),COL(MINT,2),COL(MINT,3));
        return;
    }
    /* The low western sun throws each hedge's shadow south-east onto the
     * lawn, so the woodland sits on the ground instead of floating. */
    if (camera_y-front<400 && front+12<camera_y-NEAR_Z) {
        horizontal(l+10,front,r+12,front+12,z,COL(GRASS,3));
        if (r+12<camera_x+(camera_y-back)) horizontal(r,back+10,r+12,front,z,COL(GRASS,3));
    }
    if (back>player_y && l<walker_x+32 && r>walker_x-32) {
        hedge_bank(l,walker_x-32,back,front,z);
        l=walker_x+32;
    }
    hedge_bank(l,r,back,front,z);
}

/* The dark inverted crown breaks into short bands at the surface. Its
 * width is tied to the same world-space tree that stands on the north lip.
 * Cattail stalks and folded lily pads remain rooted as the walker moves. */
static void pond_reeds(int x, int y)
{
    for (int i=0;i<3;++i) {
        int bx=x+5*i, by=y+(i&1)*3, h=11+i*3;
        facade(bx,bx+2,by,-3,h,COL(GRASS,2));
        facade(bx-1,bx+3,by,h-2,h+5,COL(WOOD,3));
        triangle((World){bx,by,-2},(World){bx-6+i,by-2,h-1},
                 (World){bx+2,by,-2},COL(GRASS,5));
    }
}

static void pond_scenery(void)
{
    for (unsigned i=0;i<sizeof ponds/sizeof ponds[0];++i) {
        const Pond *p=&ponds[i];
        int y=p->y+10,x=p->x+p->tree_x, depth=camera_y-y;
        if (depth<NEAR_Z || depth>FAR_Z || x+104<camera_x-depth || x-104>camera_x+depth) continue;
        if (depth<350) {
            for (int j=0;j<3;++j) {
                int ax=x+29+10*j, ay=y+36+(j&1)*12;
                World a={ax-6,ay,-3},b={ax-2,ay-6,-3},c={ax+7,ay-1,-3};
                face(a,b,c,(World){ax+3,ay+5,-3},COL(GRASS,3));
                triangle(b,c,(World){ax+1,ay,-3},COL(GRASS,5));
            }
        }
        if (depth<470) contact_shadow(x+12,y+4,22,10);
        tree(x,y,0,3);
        if (depth<470) pond_reeds(x-30,y+14);
    }
}

static void peg(int place)
{
    int x = anchor[place][0], y = anchor[place][1], z = hoof_slice_ground(x,y);
    if (y >= camera_y-NEAR_Z || y < camera_y-FAR_Z) return;
    facade(x-2,x+2,y,z,z+30,COL(WOOD,2));
    Point flag[] = {project(x+1,y,z+31),project(x+21,y,z+26),project(x+1,y,z+20)};
    polygon(flag,3,park_surface_ink(place == HOOF_PLACE_SAMPLE ? COL(MINT,2) : COL(PASTEL_PINK,3),camera_y-y));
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
    /* The rim's ground heights, read once: no landform touches the park. */
    static int8_t rim_z[sizeof rim/sizeof rim[0]], rim_ready;
    if (!rim_ready) {
        rim_ready = 1;
        for (unsigned i=0; i < sizeof rim/sizeof rim[0]; ++i)
            rim_z[i] = (int8_t)hoof_slice_ground(x+rim[i][0],y+rim[i][1]);
    }
    for (unsigned i=0; i+1 < sizeof rim/sizeof rim[0]; ++i) {
        if (i == 4 || i == 8) continue;
        int ax = x+rim[i][0], ay = y+rim[i][1];
        int bx = x+rim[i+1][0], by = y+rim[i+1][1];
        int az = rim_z[i], bz = rim_z[i+1];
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
    polygon(bed,7,park_surface_ink(COL(PEACH,5),camera_y-y));
    for (int side = -1; side <= 1; side += 2) {
        Point outer[] = {project(x+side*13,y-27,z),project(x+side*26,y-17,z),
                         project(x+side*36,y+12,z),project(x+side*32,y+25,z),
                         project(x+side*13,y+18,z),project(x+side*5,y-5,z)};
        polygon(outer,6,park_surface_ink(COL(WOOD,2),camera_y-y));
        Point inner[] = {project(x+side*14,y-16,z),project(x+side*24,y-10,z),
                         project(x+side*32,y+12,z),project(x+side*28,y+18,z),
                         project(x+side*15,y+11,z)};
        polygon(inner,5,park_surface_ink(COL(PEACH,4),camera_y-y));
    }
}

const DoomoImage *hoof_park_evening_pose(const DoomoImage *source)
{
    /* Four walking poses plus the other resident on the porch. Each
     * derived image gets its own upload identity for the console caches. */
    enum { SLOTS=5, W=16, H=24 };
    static struct LitPose { uint32_t source_uid; DoomoImage image; uint8_t pixels[W*H]; } poses[SLOTS];
    static unsigned next;
    if (!source || source->w!=W || source->h!=H) return source;
    for (unsigned i=0; i<SLOTS; ++i)
        if (source->uid && poses[i].source_uid==source->uid) return &poses[i].image;
    struct LitPose *p = &poses[next];
    next = (next+1) % SLOTS;
    for (int i=0; i<W*H; ++i) p->pixels[i] = park_evening_ink(source->pix[i]);
    p->source_uid = source->uid;
    p->image = (DoomoImage){W,H,p->pixels,doomo_image_new_uid()};
    return &p->image;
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
    contact_shadow(x,y,8,4);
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

/* In the lower view the walker is nearer the lens: scale the 16x24 pose
 * by the arm ratio, once per change of pose. */
static const DoomoImage *walker_pose(const DoomoImage *src)
{
    enum { MAX_W = (16*ARM+LOW_ARM-1)/LOW_ARM, MAX_H = (24*ARM+LOW_ARM-1)/LOW_ARM };
    static uint8_t pixels[MAX_W*MAX_H];
    static DoomoImage pose;
    static uint32_t source_uid;
    if (!src || cam_arm == ARM) return src;
    int w = (src->w*ARM+cam_arm/2)/cam_arm, h = (src->h*ARM+cam_arm/2)/cam_arm;
    if (w > MAX_W || h > MAX_H) return src;
    if (pose.w != w || pose.h != h || source_uid != src->uid || !src->uid) {
        uint8_t column[MAX_W];
        for (int i=0;i<w;++i) column[i]=(uint8_t)(((2*i+1)*src->w)/(2*w));
        for (int j=0;j<h;++j) {
            const uint8_t *row = src->pix + ((2*j+1)*src->h/(2*h))*src->w;
            for (int i=0;i<w;++i) pixels[j*w+i] = row[column[i]];
        }
        pose = (DoomoImage){w,h,pixels,doomo_image_new_uid()};
        source_uid = src->uid;
    }
    return &pose;
}

/* A resident on the street (town.h's crowd): the game's 16x24 chibi,
 * shrunk with distance into a buffer of its own (kept while the pose and
 * size hold, so ports that cache images by uid do not re-upload). Never
 * nearer the lens than the walker, so it never grows past its art. */
#ifdef DOOMO_PLATFORM_GBA
enum { CROWD_BUFFERS = 1 };   /* EWRAM is full: one scratch, rescaled each draw (the GBA draws at once) */
#else
enum { CROWD_BUFFERS = HOOF_CROWD_DRAWN };
#endif
static void crowd_figure(unsigned figure)
{
#ifdef DOOMO_PLATFORM_GBA
    /* The GBA shrinks into the crowd's scene scratch (town.h): no EWRAM of its own. */
    static struct { uint32_t source; DoomoImage image; } fit[CROWD_BUFFERS];
    uint8_t *pixels = hoof_crowd_fit;
    if (!pixels) return;
#define FIT_PIXELS(k) pixels
#else
    static struct { uint32_t source; DoomoImage image; uint8_t pixels[16*24]; } fit[CROWD_BUFFERS];
#define FIT_PIXELS(k) fit[k].pixels
#endif
    const HoofCrowdFigure *c = &hoof_crowd[figure];
    unsigned k = c->walker % CROWD_BUFFERS;   /* a walker keeps its buffer from frame to frame */
    const DoomoImage *src = c->pose;
    int depth = camera_y-c->y;
    if (figure >= HOOF_CROWD_DRAWN || !src || src->w != 16 || src->h != 24 || depth < ARM || depth > FAR_Z) return;
    int w = (16*ARM+depth/2)/depth, h = (24*ARM+depth/2)/depth;
    if (c->kid) { w = w*4/5; h = h*4/5; }
    if (w < 2 || h < 3) return;
    Point feet = project(c->x,c->y,hoof_slice_ground(c->x,c->y));
    if (feet.x+w/2 < 0 || feet.x-w/2 >= WIDTH || feet.y <= TOP || feet.y-h >= BOTTOM) return;
#ifndef DOOMO_PLATFORM_GBA
    if (depth < 330) contact_shadow(c->x,c->y,7,3);
#endif
    if (w == 16 && h == 24) { plat_image(feet.x-8,feet.y-24,src,1,c->flip ? IMG_FLIPX : 0,0); return; }
    if (CROWD_BUFFERS == 1 || fit[k].image.w != w || fit[k].image.h != h || fit[k].source != src->uid) {
        uint8_t column[16];
        for (int i = 0; i < w; ++i) column[i] = (uint8_t)(((2*i+1)*16)/(2*w));
        for (int j = 0; j < h; ++j) {
            const uint8_t *row = src->pix + ((2*j+1)*24/(2*h))*16;
            for (int i = 0; i < w; ++i) FIT_PIXELS(k)[j*w+i] = row[column[i]];
        }
        fit[k].image = (DoomoImage){w,h,FIT_PIXELS(k),doomo_image_new_uid()};
        fit[k].source = src->uid;
    }
    plat_image(feet.x-w/2,feet.y-h,&fit[k].image,1,c->flip ? IMG_FLIPX : 0,0);
}
#undef FIT_PIXELS

/* Put the axles, pot, lid and handle in world space. Long axis follows
 * travel; the cart and its escort can pass in front of each other. */
static void broth_cart(int x, int y, int facing)
{
    int along_x = facing==1 || facing==2;
    int w = along_x ? 13 : 8, l = along_x ? 8 : 13, z = hoof_slice_ground(x,y);
    int side = facing==0 || facing==2 ? 1 : -1;
    contact_shadow(x,y,w+2,l+2);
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

#include "park_targets.inc"

/* The save's hills on grass, two cells by two (rows row-1 and row, even
 * columns): one face from the four outer corners, lit by its slope. A pair
 * with a cell that is not hill grass falls back to a face a hill cell. */
#ifdef DOOMO_PLATFORM_GBA
/* The GBA's town frames are full: sunlit slopes past 250, faces of four
 * cells by two past 400, none past 640 (the lawn's far haze). */
enum { HILL_LIT = 250, HILL_MID = 400, HILL_FAR = 640, HEDGEROW_GAP = 3 };
#else
enum { HILL_LIT = 430, HILL_MID = 1 << 20, HILL_FAR = 1 << 20, HEDGEROW_GAP = 1 };
#endif
static void hill_face(int c0, int c1, int r0, int r1, int near_y)
{
    WINDOW_ORIGIN;
    int wx0 = c0*CELL, wx1 = (c1+1)*CELL, wy0 = r0*CELL, wy1 = min((r1+1)*CELL, near_y);
    if (wy1 <= wy0) return;
    int a = HEIGHT(r0,c0), b = HEIGHT(r0,c1+1), c = HEIGHT(r1+1,c1+1), d = HEIGHT(r1+1,c0);
    if (wy1 != (r1+1)*CELL) { c = hoof_slice_ground(wx1,wy1); d = hoof_slice_ground(wx0,wy1); }
    int depth = camera_y-wy0;
    /* Slopes facing the lens and the low western sun are lighter. */
    uint8_t color = (b < a || d < a) ? COL(GRASS,3) : (c > a + 8 || depth > 470) ? COL(GRASS,4) : COL(GRASS,5);
    /* Far off, sunlit slopes read as the lawn behind them: only the
     * shaded sides are drawn. */
    if (depth > HILL_LIT && color != COL(GRASS,3)) return;
    face((World){wx0,wy0,a},(World){wx1,wy0,b},(World){wx1,wy1,c},(World){wx0,wy1,d},color);
}
static void hill_blocks(int row, int west, int east, int near_y)
{
    WINDOW_ORIGIN;
    if (!hill_row[row - 1 - wr] && !hill_row[row - wr]) return;
    /* Far off the lawn's haze stands for the hills; in the middle distance
     * a face covers four cells by two where all eight rise. */
    int depth = camera_y - (row - 1) * CELL;
    if (depth > HILL_FAR) return;
    if (depth > HILL_MID) {
        for (int col = west & ~3; col <= east; col += 4) {
            if (col < wc || col + 3 >= wc + WIN_W) continue;
            int lr0 = row - 1 - wr, lr1 = row - wr, lc = col - wc, n = 0;
            for (int k = 0; k < 4; ++k) n += hill[lr0][lc + k] + hill[lr1][lc + k];
            if (n == 8) hill_face(col, col + 3, row - 1, row, near_y);
            else if (n) {
                for (int h = 0; h < 4; h += 2) {
                    int m = hill[lr0][lc+h] + hill[lr0][lc+h+1] + hill[lr1][lc+h] + hill[lr1][lc+h+1];
                    if (m == 4) hill_face(col + h, col + h + 1, row - 1, row, near_y);
                    else if (m) for (int k = 0; k < 4; ++k) {
                        int rr = row - 1 + (k >> 1), cc = col + h + (k & 1);
                        if (hill[rr-wr][cc-wc]) hill_face(cc, cc, rr, rr, near_y);
                    }
                }
            }
        }
        return;
    }
    for (int col = west; col <= east; col += 2) {
        if (col < wc || col + 1 >= wc + WIN_W) continue;
        int lr0 = row - 1 - wr, lr1 = row - wr, lc0 = col - wc, lc1 = lc0 + 1;
        int n = hill[lr0][lc0] + hill[lr0][lc1] + hill[lr1][lc0] + hill[lr1][lc1];
        if (!n) continue;
        if (n == 4) { hill_face(col, col+1, row-1, row, near_y); continue; }
        for (int k = 0; k < 4; ++k) {
            int rr = row - 1 + (k >> 1), cc = col + (k & 1);
            if (hill[rr-wr][cc-wc]) hill_face(cc, cc, rr, rr, near_y);
        }
    }
}

void hoof_park_view(int x, int y, const DoomoImage *resident, int shelter_supplied, unsigned route_stage, unsigned call_stage, int escorting, int facing, const DoomoImage *housemate, const ParkPlay *play, int lift)
{
#ifdef DOOMO_PLATFORM_GBA
    iwram_ovl_use(OVL_UI);
#endif
    /* The chase camera eases after the walker: it closes a quarter of the
     * gap a frame plus one unit, so it always lands exactly on the target
     * and a still view redraws identically. Jumps (a new scene, a game
     * start, a resident switch) snap. */
    static int eased, ease_x, ease_y;
    int lower = hoof_camera.lower != 0;
    cam_arm = lower ? LOW_ARM : ARM;
    cam_height = lower ? LOW_HEIGHT : CAMERA_HEIGHT;
    horizon = lower ? HORIZON + LOW_SKY : HORIZON;
    sky_drop = lower ? LOW_RIDGE : 0;
    int target_x = x + SHOULDER, target_y = y + cam_arm;
    int gap_x = target_x - ease_x, gap_y = target_y - ease_y;
    if (!eased || gap_x > 96 || gap_x < -96 || gap_y > 96 || gap_y < -96) {
        ease_x = target_x; ease_y = target_y; eased = 1;
    } else {
        ease_x += gap_x > 0 ? min(gap_x, gap_x/4+1) : gap_x < 0 ? max(gap_x, gap_x/4-1) : 0;
        ease_y += gap_y > 0 ? min(gap_y, gap_y/4+1) : gap_y < 0 ? max(gap_y, gap_y/4-1) : 0;
    }
    camera_x = ease_x;
    camera_y = ease_y;
    walker_x = x;
    walker_y = y;
    int ground = hoof_slice_ground(x,y);
    camera_z = ((camera_x == target_x && camera_y == target_y) ? ground :
                hoof_slice_ground(camera_x-SHOULDER,camera_y-cam_arm)) + cam_height;
    int dusk = call_stage == HOOF_CALL_EN_ROUTE || (play && play->mode==FIREFLIES)
        || ((!play || play->mode == FREE_WALK) && hoof_life_light() >= HOOF_LIGHT_DUSK);
    park_light_begin(dusk);
    if (dusk) {
        resident = hoof_park_evening_pose(resident);
        housemate = hoof_park_evening_pose(housemate);
    }
    skyline(dusk);
#ifdef HOOF_PS1_FIELD_NATIVE
    hoof_ps1_field_begin();
#endif
#ifdef HOOF_PS2_NATIVE
    ps2_hoof_terrain_begin();
#endif
    int near_y = camera_y-NEAR_Z;
    town_life_frame();
    follow_window(x,y);
    WINDOW_ORIGIN;
#if defined(DOOMO_PLATFORM_GBA)
    town_drawn_far = (wc || wr) ? 660 : FAR_Z;
#elif defined(HOOF_PS1_SOFT_FILL)
    town_drawn_far = (wc || wr) ? 730 : FAR_Z;   /* the PS1's software field, by the Mere */
#endif
    int first = max(wr,(camera_y-town_draw_z())/CELL);
    int last = min(wr+WIN_H-1,(near_y-1)/CELL);
    enum { PORCH, CART, WALKER, TARGET, CROWD = TARGET+PLAY_TARGETS };
    struct Figure { int x, y, kind; } figures[3+PLAY_TARGETS+HOOF_CROWD_DRAWN];
    int count=0;
    if (housemate) figures[count++] = (struct Figure){anchor[HOOF_PLACE_HOME][0]+37,
                                                       anchor[HOOF_PLACE_HOME][1]-22,PORCH};
    if (escorting) figures[count++] = (struct Figure){x+(facing==1 ? 26 : facing==2 ? -26 : 0),
                                                      y+(facing==0 ? -26 : facing==3 ? 26 : 0),CART};
    if (play && play->mode!=FREE_WALK) for (int i=0;i<PLAY_TARGETS;++i) {
        const ParkTarget *t=&play->targets[i];
        if (t->live) figures[count++]=(struct Figure){t->x,t->y,TARGET+i};
    }
    for (unsigned i=0;i<hoof_crowd_count && i<HOOF_CROWD_DRAWN;++i)
        figures[count++] = (struct Figure){hoof_crowd[i].x,hoof_crowd[i].y,CROWD+(int)i};
    figures[count++] = (struct Figure){x,y,WALKER};
    for (int i=1;i<count;++i) {
        struct Figure f=figures[i];
        int j=i;
        while (j && figures[j-1].y>f.y) { figures[j]=figures[j-1]; --j; }
        figures[j]=f;
    }
    for (int row = first; row <= last; ++row) {
#ifdef DOOMO_PLATFORM_GBA
        /* The lens sees 120/136 of the depth either side (115/128 is a pixel
         * wider): a cell of ground outside it draws nothing. */
        int reach = ((camera_y-row*CELL)*115 >> 7) + 2;
        int west = max(wc,(camera_x-reach) >> 6);
        int east = min(wc+WIN_W-1,(camera_x+reach) >> 6);
#else
        int spread = (camera_y-row*CELL)+CELL;
        int west = max(wc,(x-spread)/CELL);
        int east = min(wc+WIN_W-1,(x+spread)/CELL);
#endif
        if (west > east) continue;
        for (int col = NEXT(row,west).surface+wc; col <= east;) {
            int end = min(east, NEXT(row,col).last_surface+wc);
            terrain(col, end, row, near_y);
            col = NEXT(row,end+1).surface+wc;
        }
        if (town_hills && (row & 1) && row > wr) {
#ifdef DOOMO_PLATFORM_GBA
            /* A hill face starts a row farther off, where the lens sees more. */
            west = max(wc,(camera_x-reach-CELL) >> 6);
            east = min(wc+WIN_W-1,(camera_x+reach+CELL) >> 6);
#endif
            hill_blocks(row, west & ~1, east, near_y);
        }
    }
#ifdef HOOF_PS2_NATIVE
    ps2_hoof_terrain_seal();
#endif
    draw_cast_shadows();
    park_avenue_ground();
    pond_scenery();
    survey_basin();
    int next_figure = 0;
    for (int row = first; row <= last; ++row) {
        int wy = row*CELL+CELL/2;
        int spread = (camera_y-row*CELL)+CELL;
        int west = max(wc,(x-spread)/CELL);
        int east = min(wc+WIN_W-1,(x+spread)/CELL);
        for (int col = west; col <= east;) {
            col = NEXT(row,col).shrub+wc;
            if (col > east) break;
            if (TILE(row,col) == 'T') {
                int wx = col*CELL+CELL/2;
                if (camera_y-wy < 470) contact_shadow(wx+6,wy+4,20,9);
                /* The town's street trees vary by place (the park keeps its pattern). */
                tree(wx,wy,hoof_slice_ground(wx,wy),col < (int)HOOF_SLICE_W && row < (int)HOOF_SLICE_H ? (col+row*3)&3 : (int)(hoof_town_hash(col,row)&3u));
                ++col;
                continue;
            }
            int end = col;
            /* A hedge run keeps one height: hills split it. */
            while (end < east && NEXT(row,end+1).shrub+wc == end+1 && TILE(row,end+1) != 'T' &&
                   HEIGHT(row,end+1) == HEIGHT(row,col) && HEIGHT(row+1,end+1) == HEIGHT(row+1,col)) ++end;
            hedge(col,end,row,y);
            for (int t = col; t <= end; ++t) {
                int wx = t*CELL+CELL/2;
                /* The park's hedges toward the town keep a tree every
                 * other cell, so the high street and the Mere show through. */
                if (((t == (int)HOOF_SLICE_W-1 && row < (int)HOOF_SLICE_H) ||
                     (row == (int)HOOF_SLICE_H-1 && t < (int)HOOF_SLICE_W)) && ((t + row) & 1)) continue;
                /* Town hedgerows: a tree every other cell (the GBA every
                 * fourth: its town frames are full). */
                if ((t >= (int)HOOF_SLICE_W || row >= (int)HOOF_SLICE_H) && ((t + row) & HEDGEROW_GAP)) continue;
                tree(wx,wy,hoof_slice_ground(wx,wy),(t+row*3)&3);
            }
            col = end + 1;
        }
#ifdef HOOF_PS2_FIELD
        if (row == 310/CELL) ps2_waterwheel();
#endif
        if (row == min(10,last)) market(call_stage);
        if (row == min(12,last)) { building(0); bandstand(shelter_supplied,route_stage,call_stage); building(1); }
        if (town_count) town_row(row,last,west,east);
        for (int i = HOOF_PLACE_EDGE; i <= HOOF_PLACE_SAMPLE; ++i)
            if (anchor[i][1]/CELL == row) peg(i);
        int verge_y = park_fixture_row_y(row);
        /* Sorted by world y with stable ties. Retire each field figure
         * once, leaving the same painter order around verge fixtures. */
        while (next_figure < count && figures[next_figure].y/CELL < row) ++next_figure;
        while (next_figure < count && figures[next_figure].y/CELL == row) {
            struct Figure f=figures[next_figure++];
            if (verge_y >= 0 && verge_y <= f.y) {
                park_avenue_fixtures(row);
                verge_y = -1;
            }
            if (f.kind == PORCH) porch_resident(housemate,f.x,f.y);
            else if (f.kind >= CROWD) crowd_figure((unsigned)(f.kind-CROWD));
            else if (f.kind >= TARGET) target_art(&play->targets[f.kind-TARGET],play,f.kind-TARGET);
            else if (f.kind == CART) broth_cart(f.x,f.y,facing);
            else {
                Point feet = project(x,y,ground+lift);
                contact_shadow(x,y,8-lift/10,4-lift/16);
                if (play && (play->dash || play->trail) && (play->dx || play->dy))
                    trail_art(feet,play);
                const DoomoImage *pose = walker_pose(resident);
                plat_image(feet.x-pose->w/2,feet.y-pose->h,pose,1,0,0);
            }
        }
        if (verge_y >= 0) park_avenue_fixtures(row);
    }
    life_rain();
#ifdef HOOF_PS1_FIELD_NATIVE
    hoof_ps1_field_end();
#endif
}

/* Read-only accessors for ports with their own geometry (park_scene.h). */
#include "park_scene.h"
unsigned hoof_park_pond_count(void) { return sizeof ponds/sizeof ponds[0]; }
int hoof_park_pond(unsigned i, int *tree_x, int *tree_y, unsigned *sections)
{
    if (i >= hoof_park_pond_count()) return 0;
    *tree_x = ponds[i].x+ponds[i].tree_x; *tree_y = ponds[i].y+10;
    *sections = ponds[i].count;
    return 1;
}
int hoof_park_pond_section(unsigned i, unsigned s, int *y, int *left, int *right)
{
    if (i >= hoof_park_pond_count() || s >= ponds[i].count) return 0;
    *y = ponds[i].y+ponds[i].sections[s].y;
    *left = ponds[i].x+ponds[i].sections[s].left;
    *right = ponds[i].x+ponds[i].sections[s].right;
    return 1;
}
unsigned hoof_park_lamp_count(int south)
{
    return south ? sizeof south_lamps/sizeof *south_lamps : sizeof north_lamps/sizeof *north_lamps;
}
int hoof_park_lamp(int south, unsigned i, int *x, int *y, int *bench_x)
{
    const AvenueLamp *l = south ? south_lamps : north_lamps;
    if (i >= hoof_park_lamp_count(south)) return 0;
    *x = l[i].x; *y = south ? SOUTH_VERGE : NORTH_VERGE;
    *bench_x = l[i].bench_side ? l[i].x+l[i].bench_side : 0;
    return 1;
}
int hoof_park_site(unsigned site, HoofParkSite *out)
{
    if (site >= HOOF_SITES || !out) return 0;
    if (site == HOOF_SITE_BANDSTAND) {
        int front = HOOF_BANDSTAND_Y - 30;
        *out = (HoofParkSite){HOOF_BANDSTAND_X-48, HOOF_BANDSTAND_X+48, front-34, front, HOOF_BANDSTAND_X, 0};
        return 1;
    }
    int ax, ay;
    if (site == HOOF_SITE_MARKET) {
        hoof_slice_anchor(HOOF_PLACE_MARKET, &ax, &ay);
        *out = (HoofParkSite){9*CELL+5, 11*CELL-5, 9*CELL+5, ay-CELL/2, ax, 0};
        return 1;
    }
    /* building(): the same footprint for the field station and the lab. */
    int lab = site == HOOF_SITE_LAB;
    hoof_slice_anchor(lab ? HOOF_PLACE_LAB : HOOF_PLACE_HOME, &ax, &ay);
    int door = ax, front = ay-CELL/2;
    int left = (lab ? 19 : 2)*CELL+5;
    *out = (HoofParkSite){left, left+3*CELL-10, front-2*CELL+5, front, door, hoof_slice_ground(door,front)};
    return 1;
}

/* Town life: the clock, light, weather and the residents' errands
 * (town.h, docs/sequel/OPEN_WORLD.md 7.2). Included by slice.c after
 * town.inc. Pure functions of the life clock, the day and a position. */

uint32_t hoof_life_tick, hoof_life_day;
uint8_t hoof_life_awake;
uint16_t hoof_life_cast[HOOF_LIFE_WALKERS];
HoofCrowdFigure hoof_crowd[HOOF_CROWD_DRAWN];
unsigned hoof_crowd_count;
uint8_t *hoof_crowd_fit;

/* Capture builds can pin the hour and the weather (a header found on the
 * include path; never in the repository). */
#if defined(__has_include)
#if __has_include("hoof_life_capture.h")
#include "hoof_life_capture.h"
#endif
#endif

void hoof_life_advance(void) { if (hoof_life_awake) ++hoof_life_tick; }

int hoof_life_minute(void)
{
#ifdef HOOF_LIFE_CAPTURE_MIN
    return HOOF_LIFE_CAPTURE_MIN;
#else
    static uint32_t tick = ~0u;
    static int minute;
    if (tick != hoof_life_tick) {   /* one division a tick, however many ask */
        tick = hoof_life_tick;
        minute = (int)((HOOF_LIFE_START_MIN + tick / HOOF_LIFE_TICKS_PER_MIN) % 1440u);
    }
    return minute;
#endif
}

int hoof_life_light(void)
{
    int m = hoof_life_minute();
    if (m < 5 * 60 || m >= 20 * 60) return HOOF_LIGHT_NIGHT;
    if (m < 6 * 60 + 30 || m >= 18 * 60 + 45) return HOOF_LIGHT_DUSK;
    if (m < 9 * 60 || m >= 16 * 60 + 30) return HOOF_LIGHT_LOW_SUN;
    return HOOF_LIGHT_DAY;
}

/* The sun rises in the east (shadows fall west), stands south at noon
 * (short shadows toward the lens, north) and sets in the west. */
void hoof_life_shadow(int *dx, int *dy)
{
    int m = hoof_life_minute(), light = hoof_life_light();
    if (light >= HOOF_LIGHT_DUSK) { *dx = 0; *dy = 0; return; }
    int t = m - 13 * 60;                       /* minutes from the sun's height */
    int len = 10 + (t < 0 ? -t : t) / 9;       /* 10 at 13:00, ~60 at 6:30 and 20:00 */
    if (len > 60) len = 60;
    *dx = t < 0 ? -len * (-t) / 420 : len * t / 420;
    *dx = -*dx;                                /* away from the sun */
    *dy = -len / 4;
}

uint32_t hoof_town_hash(int x, int y)
{
    uint32_t h = (uint32_t)x * 0x9E3779B1u ^ (uint32_t)y * 0x85EBCA77u;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
    return h;
}

int hoof_life_weather(void)
{
#ifdef HOOF_LIFE_CAPTURE_WEATHER
    return HOOF_LIFE_CAPTURE_WEATHER;
#else
    /* The first days are fine; then about one day in eight is wet, one
     * misty and one windy. */
    static uint32_t day = ~0u;
    static int weather;
    if (day != hoof_life_day) {   /* one hash a day */
        day = hoof_life_day;
        uint32_t h = hoof_town_hash((int)day, 77) & 15u;
        weather = day < 2 || h < 10 ? HOOF_WEATHER_CLEAR : h < 12 ? HOOF_WEATHER_RAIN : h < 14 ? HOOF_WEATHER_FOG : HOOF_WEATHER_WIND;
    }
    return weather;
#endif
}

/* A smooth triangle wave a thing sways on: phase from its place. */
int hoof_life_sway(int x, int y)
{
    int amp = hoof_life_weather() == HOOF_WEATHER_WIND ? 4 : 1;
    unsigned p = (hoof_life_tick * (amp > 1 ? 3u : 1u) + (hoof_town_hash(x >> 4, y >> 4) & 255u)) & 63u;
    int tri = p < 32 ? (int)p - 16 : 48 - (int)p;      /* -16..16 */
    return tri * amp / 16;
}

/* ---- Errand routes ------------------------------------------------------
 * Waypoints in town cells, joined by straight runs along a row or a
 * column over walkable ground (the tests check). A walker paces its route
 * there and back, pausing at each end (a door, a stall, a jetty). */
enum { LIFE_ROUTE_POINTS = 6 };
typedef struct { uint8_t n, pts[LIFE_ROUTE_POINTS][2]; } LifeRoute;
static const LifeRoute life_routes[] = {
    /* United Park */
    {2, {{5,13}, {20,13}}},                                   /*  0 the avenue */
    {4, {{7,8}, {15,8}, {16,8}, {16,13}}},                    /*  1 the market path */
    {4, {{13,13}, {13,17}, {13,21}, {13,31}}},                /*  2 south gate over the footbridge */
    /* Market Row */
    {3, {{26,12}, {36,12}, {36,4}}},                          /*  3 bakery to the town hall */
    {2, {{30,12}, {44,12}}},                                  /*  4 clinic to the stores */
    {2, {{27,14}, {44,14}}},                                  /*  5 terraces to the tea room */
    {4, {{35,14}, {35,13}, {35,12}, {39,12}}},                /*  6 across to the Parks office */
    {4, {{29,7}, {42,7}, {42,4}, {29,4}}},                    /*  7 round Clock Square */
    {4, {{10,13}, {24,13}, {24,12}, {44,12}}},                /*  8 park to the high street */
    {5, {{32,14}, {32,29}, {32,30}, {40,30}, {40,24}}},       /*  9 down the lane to St. Cuddles */
    /* The Mere */
    {2, {{4,31}, {18,31}}},                                   /* 10 laundry to the ferry office */
    {3, {{4,31}, {4,30}, {4,27}}},                            /* 11 out along the laundry slip */
    {3, {{5,21}, {13,21}, {13,18}}},                          /* 12 boathouse up to the park gate */
    {3, {{18,31}, {18,30}, {18,27}}},                         /* 13 the ferry landing */
    {4, {{10,31}, {23,31}, {24,31}, {24,30}}},                /* 14 cafe to Ferry Lane */
    /* Ferry Lane */
    {2, {{26,30}, {43,30}}},                                  /* 15 north pavement */
    {2, {{27,32}, {43,32}}},                                  /* 16 south pavement */
    {3, {{40,24}, {40,30}, {35,30}}},                         /* 17 chapel to the houses */
    {2, {{31,22}, {26,22}}},                                  /* 18 the allotments */
    /* East Fields */
    {4, {{54,12}, {54,13}, {60,13}, {60,12}}},                /* 19 farm to barn */
    {2, {{48,13}, {66,13}}},                                  /* 20 the farm lane */
    {2, {{50,7}, {66,7}}},                                    /* 21 between the hedgerows */
    /* People who stop a while: a word at a door, the stalls, the benches. */
    {1, {{27,12}}},                                           /* 22 outside the bakery */
    {1, {{38,7}}},                                            /* 23 under the clock */
    {1, {{43,12}}},                                           /* 24 at the stores */
    {1, {{9,31}}},                                            /* 25 the cafe tables */
    {1, {{12,9}}},                                            /* 26 by the park market */
    {1, {{40,25}}},                                           /* 27 the chapel steps */
    {1, {{19,30}}},                                           /* 28 waiting for the ferry */
    {1, {{32,13}}},                                           /* 29 crossing to the lane */
    /* Survey Wood: the wood path, the way down from the fields, the hut. */
    {2, {{48,31}, {70,31}}},                                  /* 30 along the wood path */
    {6, {{59,18}, {59,21}, {58,21}, {58,26}, {59,26}, {59,30}}},/* 31 down from the East Fields gate, round the bend */
    {3, {{65,30}, {65,31}, {55,31}}},                         /* 32 the survey hut to the path */
    {1, {{62,31}}},                                           /* 33 a word outside the hut */
};
enum { LIFE_ROUTES = sizeof life_routes / sizeof life_routes[0] };

/* Walkers: route, start of the cycle (0..255 of it), pace (units per two
 * ticks), side of the path, hours out (whole hours, from..to), and kid
 * walkers follow the grown-up walker just before them. */
typedef struct { uint8_t route, start, pace, side, from, to, kid; } LifeWalker;
static const LifeWalker life_walkers[HOOF_LIFE_WALKERS] = {
    /* the park: a dog walker before breakfast, strollers all day */
    { 0,   0, 2,  10,  6, 21, 0}, { 0, 128, 2, 246,  9, 19, 0}, { 0, 128, 2,   4,  9, 17, 1},
    { 1,  40, 2,  12,  8, 18, 0}, { 1, 170, 3, 244, 10, 16, 0},
    { 2,  60, 2,   8,  7, 20, 0}, { 2, 200, 2, 248, 11, 18, 0},
    {26,   0, 1,  12,  8, 18, 0}, {26, 100, 1, 244, 10, 17, 0},
    /* Market Row is the busiest street */
    { 3,  20, 2,  10,  7, 18, 0}, { 3, 150, 2, 246, 10, 17, 0},
    { 4,  10, 2,  12,  8, 19, 0}, { 4,  90, 3, 244,  9, 18, 0}, { 4, 180, 2,   8, 11, 16, 0},
    { 5,  50, 2,  10,  8, 20, 0}, { 5, 140, 2, 246, 12, 18, 0}, { 5, 140, 2,   2, 12, 17, 1},
    { 6,  70, 2,   8,  9, 17, 0}, { 6, 210, 2, 248, 13, 18, 0},
    { 7,   0, 1,  12,  9, 21, 0}, { 7,  85, 1, 244, 10, 18, 0}, { 7, 170, 2,  10, 14, 22, 0},
    { 7, 170, 2,   0, 14, 17, 1},
    { 8,  30, 2,  10,  8, 19, 0}, { 8, 160, 3, 246, 10, 21, 0}, { 8,  95, 2,  12, 11, 17, 0},
    { 9,  40, 2,  10,  9, 20, 0}, { 9, 190, 2, 246, 17, 21, 0},
    {22,   0, 1,  20,  7, 17, 0}, {22, 128, 1, 236,  9, 15, 0},
    {23,  60, 1,  16, 10, 20, 0}, {23, 190, 1, 240, 12, 19, 0},
    {24,  30, 1,  16,  9, 18, 0}, {29,  80, 1,   0, 10, 16, 0},
    /* the Mere: laundry, the ferry crew, an evening stroll */
    {10,   0, 2,  10,  6, 22, 0}, {10, 110, 2, 246, 10, 19, 0}, {10, 110, 2,   2, 10, 16, 1},
    {11,  60, 1,   8,  7, 17, 0},
    {12,  30, 2,  10,  8, 20, 0},
    {13,  90, 1,   8,  5, 23, 0},
    {14,  20, 2,  10,  9, 22, 0}, {14, 150, 2, 246, 18, 23, 0},
    {25,  10, 1,  16,  8, 19, 0}, {25, 140, 1, 240, 11, 21, 0},
    {28,  50, 1,  14,  7, 21, 0},
    /* Ferry Lane: neighbours, chapel suppers, the allotments */
    {15,  40, 2,  10,  7, 20, 0}, {15, 170, 2, 246, 11, 18, 0},
    {16,  10, 2,  10,  8, 21, 0}, {16, 130, 2, 246, 12, 17, 0}, {16, 130, 2,   2, 12, 16, 1},
    {17,  60, 2,  10, 10, 21, 0}, {17, 200, 2, 246, 17, 21, 0},
    {18,  20, 1,   8,  7, 18, 0}, {18, 150, 1, 248,  9, 13, 0},
    {27,  70, 1,  16, 10, 20, 0}, {27, 200, 1, 240, 17, 21, 0},
    /* East Fields: the farmer and the field hands */
    {19,   0, 2,  10,  5, 20, 0}, {19, 128, 2, 246,  6, 17, 0},
    {20,  50, 3,  10,  7, 19, 0}, {20, 180, 2, 246,  9, 16, 0},
    {21,  80, 1,   8,  6, 18, 0}, {21, 200, 1, 248,  8, 15, 0},
    /* Survey Wood: a woodsman, a forager, the surveyors at their hut */
    {30,  40, 2,  10,  6, 18, 0}, {30, 170, 2, 246, 10, 16, 0},
    {31,  90, 1,   8,  8, 17, 0},
    {32,  20, 1,  10,  8, 16, 0}, {32, 150, 1, 246,  9, 15, 0},
    {33,  60, 1,  18, 10, 17, 0},
};

unsigned hoof_life_route_count(void) { return LIFE_ROUTES; }
int hoof_life_route_point(unsigned r, unsigned k, int *col, int *row)
{
    if (r >= LIFE_ROUTES || k >= life_routes[r].n) return 0;
    *col = life_routes[r].pts[k][0];
    *row = life_routes[r].pts[k][1];
    return 1;
}
int hoof_life_walker_is_kid(unsigned i) { return i < HOOF_LIFE_WALKERS && life_walkers[i].kid; }

/* Per route: its length and bounds in units, worked out once. */
static struct { uint16_t len; uint8_t c0, r0, c1, r1; } life_route_box[LIFE_ROUTES];   /* cells */
static void life_route_boxes(void)
{
    if (life_route_box[0].len) return;
    for (unsigned r = 0; r < LIFE_ROUTES; ++r) {
        const LifeRoute *t = &life_routes[r];
        int x0 = 9999, y0 = 9999, x1 = 0, y1 = 0, len = 0;
        for (int k = 0; k < t->n; ++k) {
            int x = t->pts[k][0] * HOOF_TOWN_CELL, y = t->pts[k][1] * HOOF_TOWN_CELL;
            if (x < x0) x0 = x;
            if (y < y0) y0 = y;
            if (x + HOOF_TOWN_CELL > x1) x1 = x + HOOF_TOWN_CELL;
            if (y + HOOF_TOWN_CELL > y1) y1 = y + HOOF_TOWN_CELL;
            if (k) {
                int dc = t->pts[k][0] - t->pts[k-1][0], dr = t->pts[k][1] - t->pts[k-1][1];
                len += ((dc < 0 ? -dc : dc) + (dr < 0 ? -dr : dr)) * HOOF_TOWN_CELL;
            }
        }
        life_route_box[r].len = (uint16_t)len;
        life_route_box[r].c0 = (uint8_t)(x0 / HOOF_TOWN_CELL); life_route_box[r].r0 = (uint8_t)(y0 / HOOF_TOWN_CELL);
        life_route_box[r].c1 = (uint8_t)(x1 / HOOF_TOWN_CELL); life_route_box[r].r1 = (uint8_t)(y1 / HOOF_TOWN_CELL);
    }
}

unsigned hoof_life_walker_route(unsigned i)
{
    return i < HOOF_LIFE_WALKERS ? life_walkers[life_walkers[i].kid ? i - 1 : i].route : 0;
}

int hoof_life_route_meets(unsigned r, int x0, int y0, int x1, int y1)
{
    if (r >= LIFE_ROUTES) return 0;
    life_route_boxes();
    return x1 > life_route_box[r].c0 * HOOF_TOWN_CELL && x0 < life_route_box[r].c1 * HOOF_TOWN_CELL &&
           y1 > life_route_box[r].r0 * HOOF_TOWN_CELL && y0 < life_route_box[r].r1 * HOOF_TOWN_CELL;
}

/* Out now? Hours, the weather (rain and mist keep a third of them in),
 * and a child only by day, while their grown-up is out. */
static int life_out(unsigned i)
{
    const LifeWalker *w = &life_walkers[i];
    if (w->kid) {
        int m = hoof_life_minute();
        if (!i || m < 9 * 60 || m >= 17 * 60 || hoof_life_weather() == HOOF_WEATHER_RAIN) return 0;
        return life_out(i - 1);
    }
    int h = hoof_life_minute() / 60;
    if (h < w->from || h >= w->to) return 0;
    int weather = hoof_life_weather();
    if ((weather == HOOF_WEATHER_RAIN || weather == HOOF_WEATHER_FOG) && i % 3 == 1) return 0;
    return 1;
}

/* Who is out, worked out again only when the minute, the day or the
 * weather changes (a renderer asks every frame). */
static uint32_t life_out_bits[HOOF_LIFE_MASK_WORDS], life_out_key = ~0u;
static void life_out_refresh(void)
{
    uint32_t key = (uint32_t)hoof_life_minute() | (uint32_t)hoof_life_weather() << 11 | hoof_life_day << 13;
    if (key == life_out_key) return;
    life_out_key = key;
    memset(life_out_bits, 0, sizeof life_out_bits);
    for (unsigned i = 0; i < HOOF_LIFE_WALKERS; ++i)
        if (life_out(i)) life_out_bits[i >> 5] |= 1u << (i & 31);
}
void hoof_life_out_mask(uint32_t mask[HOOF_LIFE_MASK_WORDS])
{
    life_out_refresh();
    memcpy(mask, life_out_bits, sizeof life_out_bits);
}

static int life_walker_at(unsigned i, HoofWalker *out);
int hoof_life_walker(unsigned i, HoofWalker *out)
{
    if (i >= HOOF_LIFE_WALKERS) return 0;
    life_out_refresh();
    if (!(life_out_bits[i >> 5] >> (i & 31) & 1u)) return 0;
    return life_walker_at(i, out);
}
int hoof_life_walker_out(unsigned i, HoofWalker *out) { return life_walker_at(i, out); }

static int life_walker_at(unsigned i, HoofWalker *out)
{
    const LifeWalker *w = &life_walkers[i];
    unsigned lead = w->kid ? i - 1 : i;
    const LifeWalker *g = &life_walkers[lead];
    const LifeRoute *r = &life_routes[g->route];
    enum { DWELL = 360 };                       /* units of pace: a pause at each end */
    life_route_boxes();
    int len = life_route_box[lead == i ? w->route : g->route].len, cycle = 2 * len + 2 * DWELL;
    unsigned travelled = hoof_life_tick * g->pace / 2u + (unsigned)g->start * (unsigned)cycle / 256u;
    /* travelled % cycle, remembered per walker: the next tick's answer is a
     * step on from the last (no division a frame on the GBA). */
    static uint16_t memo_t[HOOF_LIFE_WALKERS], memo_s[HOOF_LIFE_WALKERS];   /* low 16 bits are enough */
    static uint8_t memo_ok[(HOOF_LIFE_WALKERS + 7) / 8];
    uint32_t step = (uint16_t)(travelled - memo_t[i]);
    unsigned phase;
    if ((memo_ok[i >> 3] >> (i & 7) & 1u) && step < (unsigned)cycle && step < 4096u) {
        phase = memo_s[i] + step;
        if (phase >= (unsigned)cycle) phase -= (unsigned)cycle;
    } else phase = travelled % (unsigned)cycle;
    memo_t[i] = (uint16_t)travelled;
    memo_s[i] = (uint16_t)phase;
    memo_ok[i >> 3] |= (uint8_t)(1u << (i & 7));
    int s = (int)phase, back = 0, moving = 1;
    if (s < DWELL) { s = 0; moving = 0; }
    else if (s < DWELL + len) s -= DWELL;
    else if (s < 2 * DWELL + len) { s = len; moving = 0; back = 1; }
    else { s = 2 * len + 2 * DWELL - s; back = 1; }
    /* Walk the polyline to distance s. */
    int x = r->pts[0][0] * HOOF_TOWN_CELL + HOOF_TOWN_CELL / 2, y = r->pts[0][1] * HOOF_TOWN_CELL + HOOF_TOWN_CELL / 2;
    int dx = 0, dy = 0;
    for (int k = 1; k < r->n; ++k) {
        int nx = r->pts[k][0] * HOOF_TOWN_CELL + HOOF_TOWN_CELL / 2, ny = r->pts[k][1] * HOOF_TOWN_CELL + HOOF_TOWN_CELL / 2;
        int seg = (nx > x ? nx - x : x - nx) + (ny > y ? ny - y : y - ny);
        dx = nx > x ? 1 : nx < x ? -1 : 0;
        dy = ny > y ? 1 : ny < y ? -1 : 0;
        if (s <= seg) { x += dx * s; y += dy * s; break; }
        s -= seg; x = nx; y = ny;
    }
    if (back) { dx = -dx; dy = -dy; }
    /* Keep to one side of the path; walkers going opposite ways pass. */
    int side = (int8_t)g->side;
    if (!len) x += side;                       /* standing about: side by side */
    else {
        if (back) side = -side;
        x += -dy * side;
        y += dx * side;
    }
    if (w->kid) {                               /* beside and a little behind */
        x += -dy * 14 - dx * 10;
        y += dx * 14 - dy * 10;
    }
    out->x = (int16_t)x;
    out->y = (int16_t)y;
    out->dir = (uint8_t)(dx > 0 ? 2 : dx < 0 ? 1 : dy < 0 ? 3 : 0);
    if (!moving) out->dir = 0;                 /* a pause faces the street */
    static const uint8_t steps[4] = {1, 0, 3, 0};   /* the chibi walk frames */
    out->phase = moving ? steps[((travelled + i * 7u) >> 4) & 3u] : 0;
    out->kid = w->kid;
    out->slot = (uint8_t)i;
    return 1;
}

unsigned hoof_life_out_count(void)
{
    unsigned n = 0;
    life_out_refresh();
    for (unsigned i = 0; i < HOOF_LIFE_WALKERS; ++i) n += (life_out_bits[i >> 5] >> (i & 31)) & 1u;
    return n;
}

/* ---- Rounded corners (town.h) ------------------------------------------ */
static int corner_path(char t) { return t == '=' || t == ':' || t == ','; }
unsigned hoof_town_corners(int col, int row, char *fill)
{
    if (hoof_town_district(col * HOOF_TOWN_CELL, row * HOOF_TOWN_CELL) <= HOOF_DISTRICT_PARK) return 0;
    char t = hoof_town_tile(col, row);
    static const int8_t dc[4] = {-1, 1, 1, -1}, dr[4] = {-1, -1, 1, 1};
    unsigned mask = 0;
    if (corner_path(t)) {
        for (int k = 0; k < 4; ++k)
            if (hoof_town_tile(col + dc[k], row) == '.' && hoof_town_tile(col, row + dr[k]) == '.' &&
                hoof_town_tile(col + dc[k], row + dr[k]) == '.') mask |= 1u << k;
        if (mask) *fill = '.';
        return mask;
    }
    if (t != '.') return 0;
    char p = 0;
    for (int k = 0; k < 4; ++k) {
        char a = hoof_town_tile(col + dc[k], row), b = hoof_town_tile(col, row + dr[k]);
        if (corner_path(a) && a == b && hoof_town_tile(col + dc[k], row + dr[k]) == a && (!p || p == a)) {
            p = a;
            mask |= 1u << k;
        }
    }
    if (mask) *fill = p;
    return mask;
}

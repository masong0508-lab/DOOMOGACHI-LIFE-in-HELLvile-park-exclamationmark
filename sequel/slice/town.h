/* The town around United Park (docs/sequel/OPEN_WORLD.md).
 *
 * The world is a grid of chunks, each the size of the park (24x18 cells
 * of 64 units). The park is chunk (0,0), so park coordinates are town
 * coordinates. Chunk maps, the building kit and the props are constant
 * tables (ROM on the GBA); nothing here allocates. */
#ifndef HOOF_TOWN_MODEL_H
#define HOOF_TOWN_MODEL_H
#include <stdint.h>

enum { HOOF_CHUNK_W = 24, HOOF_CHUNK_H = 18, HOOF_TOWN_COLS = 3, HOOF_TOWN_ROWS = 3,
       HOOF_TOWN_W = HOOF_CHUNK_W * HOOF_TOWN_COLS, HOOF_TOWN_H = HOOF_CHUNK_H * HOOF_TOWN_ROWS,
       HOOF_TOWN_CELL = 64 };

/* Districts in grid order (row by row). Unbuilt ones read as void. */
enum { HOOF_DISTRICT_PARK, HOOF_DISTRICT_MARKET_ROW, HOOF_DISTRICT_EAST_FIELDS,
       HOOF_DISTRICT_MERE, HOOF_DISTRICT_FERRY_LANE, HOOF_DISTRICT_SURVEY_WOOD,
       HOOF_DISTRICT_RIVER, HOOF_DISTRICT_MILL_BRIDGE, HOOF_DISTRICT_FAR_BANK,
       HOOF_DISTRICTS };

/* Tiles. The park's own: '#' hedge, '.' grass, '~' water, '=' paving,
 * ':' cobbles or gravel, ',' sand or soil, and its station letters. The
 * town adds 'r' road, 'B' a kit building's footprint, 'w' a boardwalk or
 * footbridge deck, 'T' a street tree, and ' ' void (no chunk built). */
char hoof_town_tile(int col, int row);
/* n tiles of one row from col eastwards (fast: one division a chunk). */
void hoof_town_row(int col, int row, int n, char *out);
int hoof_town_district(int x, int y);           /* -1 off the grid */
int hoof_town_built(int district);
const char *hoof_town_district_name(int district);
/* The kit place, street or district at a position outside the park, or
 * NULL inside it (the game names its own stations). */
const char *hoof_town_place(int x, int y);
/* Town desks that take a household errand (docs/sequel/OPEN_WORLD.md):
 * the grocer sells the market's provisions, the Two-Door Clinic hosts a
 * personal care day, the Parks Office takes the filed relief receipt and
 * keeps the help-wanted board. From HOOF_DESK_CHAPEL on, one desk in each
 * outer district offers its own day's work (hoof_desk_action, slice.h). */
enum { HOOF_DESK_NONE, HOOF_DESK_GROCER, HOOF_DESK_CLINIC, HOOF_DESK_PARKS,
       HOOF_DESK_CHAPEL, HOOF_DESK_FERRY, HOOF_DESK_FARM, HOOF_DESK_SURVEY,
       HOOF_DESK_WASH, HOOF_DESK_MILL, HOOF_DESK_BOATS, HOOF_DESKS,
       HOOF_DESK_TOWN_FIRST = HOOF_DESK_CHAPEL,
       HOOF_DESK_TOWN = HOOF_DESKS - HOOF_DESK_TOWN_FIRST };
int hoof_town_desk(int x, int y);
/* The spot to stand at a desk: in front of its door. */
int hoof_town_desk_spot(int desk, int *x, int *y);

/* The building kit. A footprint in whole cells, inset 5 units from its
 * cell edges. Storeys are 60 units. The roof follows docs/ROOFS.md: a
 * gable along the longer side, rise 0.75 of the half span (at most 96),
 * eaves 5 units out; towers take a pyramid cap. */
enum { HOOF_KIT_INSET = 5, HOOF_KIT_STOREY = 60, HOOF_KIT_EAVE = 5, HOOF_KIT_RISE_MAX = 96,
       HOOF_KIT_DOOR_W = 28, HOOF_KIT_DOOR_H = 44 };
enum { HOOF_WALL_PLASTER, HOOF_WALL_BRICK, HOOF_WALL_STONE, HOOF_WALL_TIMBER, HOOF_WALL_MINT };
enum { HOOF_ROOF_TILE, HOOF_ROOF_SLATE, HOOF_ROOF_GREEN };
enum { HOOF_KIT_HOUSE, HOOF_KIT_SHOP, HOOF_KIT_TERRACE, HOOF_KIT_TOWER, HOOF_KIT_HALL };
typedef struct {
    uint8_t col, row, w, d;   /* town cells, w east-west, d north-south */
    uint8_t storeys, wall, roof, style;
    uint8_t north;            /* the street (door) side faces north */
    uint8_t door;             /* door x in half cells from the west wall's cell */
    uint8_t doors;            /* 1, or 2 (the Two-Door Clinic, terraces) */
    const char *sign;         /* NULL: no sign */
} HoofKit;
unsigned hoof_town_kit_count(void);
const HoofKit *hoof_town_kit(unsigned i);
/* Footprint in units (inset), the wall height and the roof rise. */
void hoof_kit_box(const HoofKit *k, int *x0, int *x1, int *y0, int *y1);
int hoof_kit_eave(const HoofKit *k);
int hoof_kit_rise(const HoofKit *k);
/* The ridge runs east-west (1) or north-south (0). */
int hoof_kit_ridge_x(const HoofKit *k);

/* Street furniture in town units, standing on flat ground (z 0). */
enum { HOOF_PROP_LAMP, HOOF_PROP_BENCH, HOOF_PROP_GATEPOST, HOOF_PROP_BOLLARD };
typedef struct { uint16_t x, y; uint8_t kind, facing; } HoofProp;
unsigned hoof_town_prop_count(void);
const HoofProp *hoof_town_prop(unsigned i);

/* Water outside the park: the bank's depth at a point (0 on dry land,
 * down to HOOF_LAKE_BED in open water) and the water surface. */
enum { HOOF_LAKE_SURFACE = -6, HOOF_LAKE_BED = -18 };

/* Per-save terrain (docs/sequel/OPEN_WORLD.md 7.1). The seed lives in the
 * save; 0 keeps the authored ground. Setting it rebuilds a small cache and
 * bumps the generation, so renderers know to rebuild their ground.
 * hoof_slice_ground includes the relief. */
void hoof_town_set_seed(uint32_t seed);
/* The same, built a few rows a call (the relief reads flat until done,
 * then the generation bumps). Returns 1 once the landform is ready. */
void hoof_town_begin_seed(uint32_t seed);
int hoof_town_terrain_step(int rows);
/* The seed-independent part of every landform (once; at boot). */
void hoof_town_prepare(void);
int hoof_town_corner_relief(int c, int r);
uint32_t hoof_town_seed(void);
unsigned hoof_town_terrain_generation(void);
int hoof_town_relief(int x, int y);       /* units above the authored ground */
uint32_t hoof_town_height_hash(void);     /* the same on every port for a seed */
/* The same hash a few rows at a time: start with *row = 0; returns 1 once
 * *hash is the whole hash (rows = 0 only asks). */
int hoof_town_height_hash_step(uint32_t *hash, int *row, int rows);
int hoof_town_lake_depth(int x, int y);

/* ---- Town life (docs/sequel/OPEN_WORLD.md 7.2; town_life.inc) ----------
 * Everything here is a pure function of the life clock, the day counter
 * and a position: no allocation, no per-frame state, so every port shows
 * the same town at the same moment.
 *
 * The life clock counts field ticks (30 a second). It stands still until
 * the walker first moves, so a fresh still view redraws identically; the
 * game advances it each field tick after that. A game minute is one
 * second: the outdoor day starts at 08:00 and dusk falls after ten
 * minutes of walking. The day counter (the household's home day) picks
 * the weather. */
extern uint32_t hoof_life_tick;
extern uint32_t hoof_life_day;
extern uint8_t hoof_life_awake;
enum { HOOF_LIFE_TICKS_PER_MIN = 30, HOOF_LIFE_START_MIN = 8 * 60 };
void hoof_life_advance(void);                   /* one field tick */
int hoof_life_minute(void);                     /* minute of the day, 0..1439 */
/* Light: day, the warm low sun (morning and evening), dusk, night. */
enum { HOOF_LIGHT_DAY, HOOF_LIGHT_LOW_SUN, HOOF_LIGHT_DUSK, HOOF_LIGHT_NIGHT };
int hoof_life_light(void);
/* The sun's ground shadow offset for a 64-unit object (long at low sun,
 * none at night): dx east, dy south, in units. */
void hoof_life_shadow(int *dx, int *dy);
enum { HOOF_WEATHER_CLEAR, HOOF_WEATHER_RAIN, HOOF_WEATHER_FOG, HOOF_WEATHER_WIND };
int hoof_life_weather(void);
/* Wind sway, -4..4 units, for a thing at (x, y) (stronger on wind days). */
int hoof_life_sway(int x, int y);
/* Rounded ground corners (docs/sequel/OPEN_WORLD.md 7.2): where a path of
 * paving, gravel or soil turns or meets grass at a corner, the renderers
 * draw a quarter-round fillet so materials do not meet in a right angle.
 * For a town cell: the corners to round (bit 0 north-west, 1 north-east,
 * 2 south-east, 3 south-west, 0 for none), each filled with *fill (grass
 * '.' over a path's outer corner, or the path's tile into grass at an inner
 * corner). Looks only: walking still goes by tiles. */
enum { HOOF_CORNER_R = 24 };
unsigned hoof_town_corners(int col, int row, char *fill);
/* A stable hash of a position (variation in the kit and the trees). */
uint32_t hoof_town_hash(int x, int y);

/* Residents on the streets. A walker keeps an errand route between two
 * places (a home and a shop, the clinic, the ferry, the chapel, the park)
 * and keeps its own hours. Busy streets have more walkers, busy hours
 * more out, the night few. A kid walker only goes out by day, at the side
 * of a grown-up walker (the cute filter: docs/sequel/OPEN_WORLD.md 7.2). */
enum { HOOF_LIFE_WALKERS = 68, HOOF_LIFE_MASK_WORDS = (HOOF_LIFE_WALKERS + 31) / 32 };
typedef struct {
    int16_t x, y;      /* town units, feet */
    uint8_t dir;       /* 0 south, 1 west, 2 east, 3 north (pose rows) */
    uint8_t phase;     /* chibi walk frame: 0 standing, 1 and 3 steps */
    uint8_t kid;       /* a child walking beside a grown-up */
    uint8_t slot;      /* the walker's index */
} HoofWalker;
/* The resident each walker is: roster ids (0..999) the game picks once
 * (grown-ups for grown-up slots, children for kid slots). */
extern uint16_t hoof_life_cast[HOOF_LIFE_WALKERS];
int hoof_life_walker_is_kid(unsigned i);
/* Where walker i is now; 0 when indoors (out of hours or bad weather). */
int hoof_life_walker(unsigned i, HoofWalker *out);
unsigned hoof_life_out_count(void);             /* walkers out now */
/* The walkers out now as bits (cached per minute), and a walker's place
 * once the mask says it is out (no second check). */
void hoof_life_out_mask(uint32_t mask[HOOF_LIFE_MASK_WORDS]);
int hoof_life_walker_out(unsigned i, HoofWalker *out);
/* Walkers are listed route by route. Does route r meet the box x0..x1,
 * y0..y1? (its bounds: cheap, so a renderer skips far routes whole) */
unsigned hoof_life_walker_route(unsigned i);
int hoof_life_route_meets(unsigned r, int x0, int y0, int x1, int y1);
/* Route checks for the tests: segment s of route r (0 past the end). */
unsigned hoof_life_route_count(void);
int hoof_life_route_point(unsigned r, unsigned k, int *col, int *row);

/* The walkers a renderer draws this frame (the game fills it before each
 * field view: capped per port, nearest kept, in walker order). */
struct DoomoImage;
#if defined(DOOMO_PLATFORM_GBA)
enum { HOOF_CROWD_DRAWN = 6 };    /* crowd_pick.h's HOOF_CROWD_CAP on the GBA */
#else
enum { HOOF_CROWD_DRAWN = 16 };   /* at most crowd_pick.h's HOOF_CROWD_CAP on any port */
#endif
typedef struct {
    int16_t x, y;
    const struct DoomoImage *pose;   /* a 16x24 chibi, the game's own art */
    uint8_t flip, kid, walker;
} HoofCrowdFigure;
extern HoofCrowdFigure hoof_crowd[HOOF_CROWD_DRAWN];
extern unsigned hoof_crowd_count;
/* GBA: a 16x24 scratch the field may shrink a figure into (in the scene
 * scratch with the crowd's poses; NULL when the field has its own). */
extern uint8_t *hoof_crowd_fit;
#endif

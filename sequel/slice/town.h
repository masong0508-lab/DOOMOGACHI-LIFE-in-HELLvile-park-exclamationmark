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
 * personal care day, the Parks Office takes the filed relief receipt. */
enum { HOOF_DESK_NONE, HOOF_DESK_GROCER, HOOF_DESK_CLINIC, HOOF_DESK_PARKS };
int hoof_town_desk(int x, int y);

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
uint32_t hoof_town_seed(void);
unsigned hoof_town_terrain_generation(void);
int hoof_town_relief(int x, int y);       /* units above the authored ground */
uint32_t hoof_town_height_hash(void);     /* the same on every port for a seed */
int hoof_town_lake_depth(int x, int y);
#endif

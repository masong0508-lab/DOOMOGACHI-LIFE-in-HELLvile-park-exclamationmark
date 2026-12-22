/* The town around United Park: chunk maps, the building kit and street
 * furniture (town.h). Included by slice.c, which owns the park's map. */

/* (1,0) Market Row: the avenue leaves the park's east gate as the high
 * street. Shops face it from the north; a lane goes up to Clock Square
 * and the town hall; terraces back onto the south pavement. */
static const char market_row[HOOF_CHUNK_H][HOOF_CHUNK_W + 1] = {
    "########################",
    "..T.....BBBBBBBB.....T.#",
    "........BBBBBBBB.......#",
    "........BBBBBBBB.......#",
    "...T::::::::::::::::T..#",
    "....::::::BB::::::::...#",
    "....::::::BB::::::::...#",
    "....::::::::::::::::...#",
    "...T...T...==...T...T..#",
    ".BBBBBBBBBB==BBBBBBBBBB#",
    ".BBBBBBBBBB==BBBBBBBBBB#",
    ".BBBBBBBBBB==BBBBBBBBBB#",
    ".======================#",
    "=rrrrrrrrrrrrrrrrrrrrrr=",
    ".======================#",
    "..BBBBBB..BBBBBB..BBBB.#",
    "..BBBBBB..BBBBBB..BBBB.#",
    "########=###############"
};

/* (0,1) The Mere: the park's south gate leads to a footbridge over the
 * lake. The boathouse looks across the water from the north shore; the
 * laundry slip and the ferry landing jut out from the promenade. */
static const char mere[HOOF_CHUNK_H][HOOF_CHUNK_W + 1] = {
    "#............=.........#",
    "#..BBBB..T...=..T....T.#",
    "#..BBBB......=.........#",
    "#,,,,,,,,,,,,w,,,,,,,,,#",
    "#,,~~~~~~~~~~w~~~~~~~,,#",
    "#,~~~~~~~~~~~w~~~~~~~~,#",
    "#,~~~~~~~~~~~w~~~~~~~~,#",
    "#,~~~~~~~~~~~w~~~~~~~~,#",
    "#,~~~~~~~~~~~w~~~~~~~~,#",
    "#,~~w~~~~~~~~w~~~~w~~~,#",
    "#,,~w~~~~~~~~w~~~~w~~,,#",
    "#,,,w~~~~~~~~w~~~~w~,,,#",
    "#,,,=,,,,,,,,=,,,,=,,,,#",
    "#=======================",
    "#.BBBBB..BBB..T..BBBB..#",
    "#.BBBBB..BBB.....BBBB..#",
    "#.BBBBB.....T..........#",
    "########################"
};

/* (1,1) Ferry Lane and (2,0) East Fields (phase 2): the promenade runs on
 * east as Ferry Lane's street, a lane drops from Market Row past the
 * allotments, St. Cuddles stands on its green; the high street leaves the
 * town as a farm lane past the farm, the barn and the survey line. */
static const char ferry_lane[HOOF_CHUNK_H][HOOF_CHUNK_W + 1] = {
    "........=..............#",
    "........=............T.#",
    "..,,,,,.=.....BBBBBB...#",
    "........=.....BBBBBB...#",
    "..,,,,,.=.....BBBBBB...#",
    "........=.....BBBBBB...#",
    "..,,,,,.=.......=......#",
    "........=...T...=....T.#",
    "........=.......=......#",
    ".BBB....=.BBB...=.BBB..#",
    ".BBB....=.BBB...=.BBB..#",
    ".BBB....=.BBB...=.BBB..#",
    ".======================#",
    "=rrrrrrrrrrrrrrrrrrrrrr#",
    ".======================#",
    "..BBB..BBB...BBB..BBB..#",
    "..BBB..BBB.T.BBB..BBB..#",
    "########################"
};
static const char east_fields[HOOF_CHUNK_H][HOOF_CHUNK_W + 1] = {
    "########################",
    "............T..........#",
    "...T............,~~~~,.#",
    ".........T......,~~~~,.#",
    "......T.........,,,,,,.#",
    ".......................#",
    ".#####.########.########",
    ".......................#",
    "..........BBBBB.....T..#",
    "....BBBB..BBBBB........#",
    "....BBBB..BBBBB..T.....#",
    "....BBBB..BBBBB........#",
    "....====..=====........#",
    ":::::::::::::::::::::::#",
    ".........T.............#",
    "....T..................#",
    ".##########.############",
    "########################"
};

static const char (*const chunks[HOOF_DISTRICTS])[HOOF_CHUNK_W + 1] = {
    district, market_row, east_fields, mere, ferry_lane, NULL, NULL, NULL, NULL
};
static const char *const district_names[HOOF_DISTRICTS] = {
    "UNITED PARK", "MARKET ROW", "EAST FIELDS", "THE MERE", "FERRY LANE",
    "SURVEY WOOD", "THE RIVER", "MILL BRIDGE", "FAR BANK"
};

/* Kit buildings, in town cells (Market Row starts at column 24, the Mere
 * at row 18). Doors are in half cells from the west wall's cell. */
static const HoofKit kit[] = {
    {32,  1, 8, 3, 2, HOOF_WALL_STONE,   HOOF_ROOF_SLATE, HOOF_KIT_HALL,    0,  8, 1, "TOWN HALL"},
    {34,  5, 2, 2, 6, HOOF_WALL_STONE,   HOOF_ROOF_SLATE, HOOF_KIT_TOWER,   0,  2, 1, NULL},
    {25,  9, 4, 3, 1, HOOF_WALL_BRICK,   HOOF_ROOF_TILE,  HOOF_KIT_SHOP,    0,  3, 1, "BAKERY"},
    {29,  9, 6, 3, 2, HOOF_WALL_PLASTER, HOOF_ROOF_TILE,  HOOF_KIT_SHOP,    0,  3, 2, "CLINIC"},
    {37,  9, 4, 3, 2, HOOF_WALL_MINT,    HOOF_ROOF_SLATE, HOOF_KIT_SHOP,    0,  4, 1, "PARKS"},
    {41,  9, 6, 3, 1, HOOF_WALL_TIMBER,  HOOF_ROOF_TILE,  HOOF_KIT_SHOP,    0,  6, 1, "STORES"},
    {26, 15, 6, 2, 2, HOOF_WALL_BRICK,   HOOF_ROOF_TILE,  HOOF_KIT_TERRACE, 1,  3, 2, NULL},
    {34, 15, 6, 2, 2, HOOF_WALL_PLASTER, HOOF_ROOF_SLATE, HOOF_KIT_TERRACE, 1,  3, 2, NULL},
    {42, 15, 4, 2, 1, HOOF_WALL_TIMBER,  HOOF_ROOF_GREEN, HOOF_KIT_SHOP,    1,  4, 1, "TEA ROOM"},
    { 3, 19, 4, 2, 1, HOOF_WALL_TIMBER,  HOOF_ROOF_GREEN, HOOF_KIT_HOUSE,   0,  4, 1, "BOATHOUSE"},
    { 2, 32, 5, 3, 2, HOOF_WALL_PLASTER, HOOF_ROOF_SLATE, HOOF_KIT_SHOP,    1,  5, 1, "LAUNDRY"},
    { 9, 32, 3, 2, 1, HOOF_WALL_BRICK,   HOOF_ROOF_TILE,  HOOF_KIT_SHOP,    1,  3, 1, "CAFE"},
    {17, 32, 4, 2, 1, HOOF_WALL_MINT,    HOOF_ROOF_GREEN, HOOF_KIT_SHOP,    1,  3, 1, "FERRY"},
    /* Ferry Lane: St. Cuddles on its green, houses both sides. */
    {38, 20, 6, 4, 2, HOOF_WALL_STONE,   HOOF_ROOF_SLATE, HOOF_KIT_HALL,    0,  5, 1, "ST CUDDLES"},
    {25, 27, 3, 3, 2, HOOF_WALL_BRICK,   HOOF_ROOF_TILE,  HOOF_KIT_HOUSE,   0,  3, 1, NULL},
    {34, 27, 3, 3, 2, HOOF_WALL_PLASTER, HOOF_ROOF_SLATE, HOOF_KIT_HOUSE,   0,  3, 1, NULL},
    {42, 27, 3, 3, 2, HOOF_WALL_TIMBER,  HOOF_ROOF_TILE,  HOOF_KIT_HOUSE,   0,  3, 1, NULL},
    {26, 33, 3, 2, 2, HOOF_WALL_PLASTER, HOOF_ROOF_TILE,  HOOF_KIT_HOUSE,   1,  3, 1, NULL},
    {31, 33, 3, 2, 2, HOOF_WALL_BRICK,   HOOF_ROOF_SLATE, HOOF_KIT_HOUSE,   1,  3, 1, NULL},
    {37, 33, 3, 2, 2, HOOF_WALL_MINT,    HOOF_ROOF_GREEN, HOOF_KIT_HOUSE,   1,  3, 1, NULL},
    {42, 33, 3, 2, 2, HOOF_WALL_TIMBER,  HOOF_ROOF_TILE,  HOOF_KIT_HOUSE,   1,  3, 1, NULL},
    /* East Fields: the farm and its barn on the farm lane. */
    {52,  9, 4, 3, 2, HOOF_WALL_PLASTER, HOOF_ROOF_TILE,  HOOF_KIT_HOUSE,   0,  4, 1, "FARM"},
    {58,  8, 5, 4, 1, HOOF_WALL_TIMBER,  HOOF_ROOF_GREEN, HOOF_KIT_HOUSE,   0,  5, 1, NULL},
};

#define P(x, y, k, f) {(uint16_t)(x), (uint16_t)(y), (uint8_t)(k), (uint8_t)(f)}
static const HoofProp props[] = {
    /* The two park gates. */
    P(23*64+32, 13*64-4, HOOF_PROP_GATEPOST, 0), P(23*64+32, 14*64+4, HOOF_PROP_GATEPOST, 0),
    P(13*64-4, 17*64+32, HOOF_PROP_GATEPOST, 0), P(14*64+4, 17*64+32, HOOF_PROP_GATEPOST, 0),
    /* Market Row: lamps on both kerbs, benches in Clock Square. */
    P(27*64, 13*64-6, HOOF_PROP_LAMP, 0), P(33*64, 13*64-6, HOOF_PROP_LAMP, 0),
    P(39*64, 13*64-6, HOOF_PROP_LAMP, 0), P(45*64, 13*64-6, HOOF_PROP_LAMP, 0),
    P(30*64, 14*64+6, HOOF_PROP_LAMP, 1), P(36*64, 14*64+6, HOOF_PROP_LAMP, 1),
    P(42*64, 14*64+6, HOOF_PROP_LAMP, 1),
    P(30*64, 7*64+40, HOOF_PROP_BENCH, 0), P(40*64, 7*64+40, HOOF_PROP_BENCH, 0),
    P(31*64, 4*64+24, HOOF_PROP_BENCH, 1), P(39*64, 4*64+24, HOOF_PROP_BENCH, 1),
    /* The Mere: promenade lamps on the water side, benches facing it. */
    P( 3*64, 31*64+6, HOOF_PROP_LAMP, 0), P( 8*64, 31*64+6, HOOF_PROP_LAMP, 0),
    P(16*64, 31*64+6, HOOF_PROP_LAMP, 0), P(21*64, 31*64+6, HOOF_PROP_LAMP, 0),
    P(10*64+32, 31*64+20, HOOF_PROP_BENCH, 0), P(20*64, 31*64+20, HOOF_PROP_BENCH, 0),
    P(13*64-6, 21*64+8, HOOF_PROP_BOLLARD, 0), P(14*64+6, 21*64+8, HOOF_PROP_BOLLARD, 0),
    /* Phase 2 gates: Market Row east and south, the promenade east. */
    P(47*64+32, 13*64-4, HOOF_PROP_GATEPOST, 0), P(47*64+32, 14*64+4, HOOF_PROP_GATEPOST, 0),
    P(32*64-4, 17*64+32, HOOF_PROP_GATEPOST, 0), P(33*64+4, 17*64+32, HOOF_PROP_GATEPOST, 0),
    P(23*64+32, 31*64-4, HOOF_PROP_GATEPOST, 0), P(23*64+32, 32*64+4, HOOF_PROP_GATEPOST, 0),
    /* Ferry Lane: lamps on the north kerb, benches on the chapel green. */
    P(28*64, 31*64-6, HOOF_PROP_LAMP, 0), P(34*64, 31*64-6, HOOF_PROP_LAMP, 0),
    P(40*64, 31*64-6, HOOF_PROP_LAMP, 0), P(46*64, 31*64-6, HOOF_PROP_LAMP, 0),
    P(38*64, 25*64+40, HOOF_PROP_BENCH, 0), P(43*64, 25*64+40, HOOF_PROP_BENCH, 0),
    /* East Fields: the survey line, staked east toward the long ridge. */
    P(62*64+32, 15*64+32, HOOF_PROP_BOLLARD, 0), P(64*64+32, 15*64+32, HOOF_PROP_BOLLARD, 0),
    P(66*64+32, 15*64+32, HOOF_PROP_BOLLARD, 0), P(68*64+32, 15*64+32, HOOF_PROP_BOLLARD, 0),
    P(70*64+32, 15*64+32, HOOF_PROP_BOLLARD, 0),
};
#undef P

char hoof_town_tile(int col, int row)
{
    if (col < 0 || row < 0 || col >= HOOF_TOWN_W || row >= HOOF_TOWN_H) return ' ';
    const char (*map)[HOOF_CHUNK_W + 1] =
        chunks[(row / HOOF_CHUNK_H) * HOOF_TOWN_COLS + col / HOOF_CHUNK_W];
    return map ? map[row % HOOF_CHUNK_H][col % HOOF_CHUNK_W] : ' ';
}

void hoof_town_row(int col, int row, int n, char *out)
{
    if (row < 0 || row >= HOOF_TOWN_H) { memset(out, ' ', (size_t)n); return; }
    int band = row / HOOF_CHUNK_H * HOOF_TOWN_COLS, local = row - row / HOOF_CHUNK_H * HOOF_CHUNK_H;
    int chunk = -1, start = 0;
    const char *line = NULL;
    for (int i = 0; i < n; ++i, ++col) {
        if (col < 0 || col >= HOOF_TOWN_W) { out[i] = ' '; continue; }
        if (chunk < 0 || col - start >= HOOF_CHUNK_W) {
            chunk = col / HOOF_CHUNK_W;
            start = chunk * HOOF_CHUNK_W;
            line = chunks[band + chunk] ? chunks[band + chunk][local] : NULL;
        }
        out[i] = line ? line[col - start] : ' ';
    }
}

int hoof_town_district(int x, int y)
{
    if (x < 0 || y < 0 || x >= HOOF_TOWN_W * HOOF_TOWN_CELL || y >= HOOF_TOWN_H * HOOF_TOWN_CELL)
        return -1;
    return (y / (HOOF_CHUNK_H * HOOF_TOWN_CELL)) * HOOF_TOWN_COLS + x / (HOOF_CHUNK_W * HOOF_TOWN_CELL);
}

int hoof_town_built(int d) { return d >= 0 && d < HOOF_DISTRICTS && chunks[d] != NULL; }
const char *hoof_town_district_name(int d)
{
    return d >= 0 && d < HOOF_DISTRICTS ? district_names[d] : "";
}

unsigned hoof_town_kit_count(void) { return sizeof kit / sizeof kit[0]; }
const HoofKit *hoof_town_kit(unsigned i) { return i < hoof_town_kit_count() ? &kit[i] : NULL; }
unsigned hoof_town_prop_count(void) { return sizeof props / sizeof props[0]; }
const HoofProp *hoof_town_prop(unsigned i) { return i < hoof_town_prop_count() ? &props[i] : NULL; }

void hoof_kit_box(const HoofKit *k, int *x0, int *x1, int *y0, int *y1)
{
    *x0 = k->col * HOOF_TOWN_CELL + HOOF_KIT_INSET;
    *x1 = (k->col + k->w) * HOOF_TOWN_CELL - HOOF_KIT_INSET;
    *y0 = k->row * HOOF_TOWN_CELL + HOOF_KIT_INSET;
    *y1 = (k->row + k->d) * HOOF_TOWN_CELL - HOOF_KIT_INSET;
}
int hoof_kit_eave(const HoofKit *k) { return k->storeys * HOOF_KIT_STOREY + 6; }
int hoof_kit_ridge_x(const HoofKit *k) { return k->w >= k->d; }
int hoof_kit_rise(const HoofKit *k)
{
    int span = (hoof_kit_ridge_x(k) ? k->d : k->w) * HOOF_TOWN_CELL - 2 * HOOF_KIT_INSET;
    int rise = span * 3 / 8;   /* 0.75 of the half span */
    if (k->style == HOOF_KIT_TOWER) rise = span;
    return rise > HOOF_KIT_RISE_MAX ? HOOF_KIT_RISE_MAX : rise;
}

static int is_lake(int col, int row)
{
    char t = hoof_town_tile(col, row);
    return t == '~' || t == 'w';
}

/* The water fraction of the four nearest cell centres, eased: a bank one
 * cell wide around every outside-the-park lake cell. */
int hoof_town_lake_depth(int x, int y)
{
    if (x < 0 || y < 0 || hoof_town_district(x, y) <= HOOF_DISTRICT_PARK) return 0;
    int gx = x - HOOF_TOWN_CELL / 2, gy = y - HOOF_TOWN_CELL / 2;
    int c = gx >> 6, r = gy >> 6, fx = gx & 63, fy = gy & 63;
    int w = is_lake(c, r) * (64 - fx) * (64 - fy) + is_lake(c + 1, r) * fx * (64 - fy) +
            is_lake(c, r + 1) * (64 - fx) * fy + is_lake(c + 1, r + 1) * fx * fy;   /* 0..4096 */
    if (!w) return 0;
    /* smoothstep, then scale to the bed */
    int t = w * w / 4096 * (3 * 4096 - 2 * w) / 4096;
    return HOOF_LAKE_BED * t / 4096;
}

int hoof_town_desk(int x, int y)
{
    const char *p = hoof_town_place(x, y);
    if (!p) return HOOF_DESK_NONE;
    if (!strcmp(p, "STORES")) return HOOF_DESK_GROCER;
    if (!strcmp(p, "CLINIC")) return HOOF_DESK_CLINIC;
    if (!strcmp(p, "PARKS")) return HOOF_DESK_PARKS;
    return HOOF_DESK_NONE;
}

static const char *town_place_at(int x, int y);
/* The HUD, the desks and the model ask several times a frame for one
 * spot: remember the last answer. */
const char *hoof_town_place(int x, int y)
{
    static int last_x = -1, last_y = -1;
    static const char *last;
    if (x != last_x || y != last_y) { last = town_place_at(x, y); last_x = x; last_y = y; }
    return last;
}

static const char *town_place_at(int x, int y)
{
    int d = hoof_town_district(x, y);
    if (d <= HOOF_DISTRICT_PARK) return NULL;
    for (unsigned i = 0; i < hoof_town_kit_count(); ++i) {
        const HoofKit *k = &kit[i];
        int x0, x1, y0, y1;
        if (!k->sign) continue;
        hoof_kit_box(k, &x0, &x1, &y0, &y1);
        int front = k->north ? y0 : y1;
        int near = k->north ? front - y : y - front;
        if (x >= x0 - 16 && x <= x1 + 16 && near >= 0 && near <= 80) return k->sign;
    }
    char t = hoof_town_tile(x / HOOF_TOWN_CELL, y / HOOF_TOWN_CELL);
    if (d == HOOF_DISTRICT_MERE && t == 'w')
        return x / HOOF_TOWN_CELL == 13 ? "FOOTBRIDGE" : x / HOOF_TOWN_CELL == 4 ? "LAUNDRY SLIP" : "FERRY LANDING";
    if (d == HOOF_DISTRICT_MARKET_ROW && t == ':') return "CLOCK SQUARE";
    if (d == HOOF_DISTRICT_MARKET_ROW && t == 'r') return "HIGH STREET";
    if (d == HOOF_DISTRICT_MERE && y / HOOF_TOWN_CELL == 31) return "PROMENADE";
    if (d == HOOF_DISTRICT_FERRY_LANE && t == ',') return "ALLOTMENTS";
    if (d == HOOF_DISTRICT_EAST_FIELDS && t == ':') return "FARM LANE";
    if (d == HOOF_DISTRICT_EAST_FIELDS && y / HOOF_TOWN_CELL == 15 && x / HOOF_TOWN_CELL >= 61) return "SURVEY LINE";
    return district_names[d];
}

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
    "#.BBBBB..BBB.=T..BBBB..#",
    "#.BBBBB..BBB.=...BBBB..#",
    "#.BBBBB.....T=.........#",
    "#############=##########"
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
    "=rrrrrrrrrrrrrrrrrrrrrr=",
    ".======================#",
    "..BBB..BBB..=BBB..BBB..#",
    "..BBB..BBB.T=BBB..BBB..#",
    "############=###########"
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
    "###########=############"
};

/* (2,1) Survey Wood (phase 3): woods south of the fields and east of Ferry
 * Lane, a gravel path from each, the survey hut in a clearing and open
 * ground on the ridge (the save's landform rises most here). */
static const char survey_wood[HOOF_CHUNK_H][HOOF_CHUNK_W + 1] = {
    "...........:...........#",
    ".....T.....:...........#",
    "..T........:...........#",
    "........T.::...........#",
    "..........:............#",
    "...T......:............#",
    ".........T:............#",
    "......T...:............#",
    "..........::.T.........#",
    ".T.......T.:........T..#",
    ".......T...:...BBBB....#",
    "....T......:...BBBB...T#",
    "...........:...====....#",
    "=::::::::::::::::::::::#",
    ".....T.....:..T......T.#",
    "..T........:T....T.....#",
    "........T..:........T..#",
    "###########:############"
};

/* (0,2) The River (phase 4): the riverside road from a gate in the Mere's
 * south hedge, the wash house and its river steps, the ferry crossing (a
 * jetty each bank), the south bank path. The river runs the whole row. */
static const char river_row[HOOF_CHUNK_H][HOOF_CHUNK_W + 1] = {
    "#############=##########",
    "#..BBBBB.....=......T..#",
    "#..BBBBB.....=..T......#",
    "#..====......=.........#",
    "#=======================",
    "#,,,==,,,,,,,,,,,,,,,,,,",
    "#,,,==,,,,,,,,,,,w,,,,,,",
    "~~~~ww~~~~~~~~~~~w~~~~~~",
    "~~~~ww~~~~~~~~~~~~~~~~~~",
    "~~~~~~~~~~~~~~~~~~~~~~~~",
    "~~~~~~~~~~~~~~~~~w~~~~~~",
    "#,,,,,,,,,,,,,,,,w,,,,,,",
    "#,,,,,,,,,,,,,,,,:,,,,,,",
    "#................:......",
    "#..T....::::::::::::::::",
    "#.....T.......T......T.#",
    "#..T.......T.......T...#",
    "########################"
};
/* (1,2) Mill Bridge: the plank bridge (two cells wide) over the river from a gate in Ferry
 * Lane's south hedge, the mill and its race under the road. */
static const char mill_bridge[HOOF_CHUNK_H][HOOF_CHUNK_W + 1] = {
    "############=###########",
    "............=.BBBBB.~~.#",
    "..T.........=.BBBBB.~~.#",
    "............=.BBBBB.~~.#",
    "====================ww==",
    ",,,,,,,,,,,ww,,,,,,,~~,,",
    ",,,,,,,,,,,ww,,,,,,,~~,,",
    "~~~~~~~~~~~ww~~~~~~~~~~~",
    "~~~~~~~~~~~ww~~~~~~~~~~~",
    "~~~~~~~~~~~ww~~~~~~~~~~~",
    "~~~~~~~~~~~ww~~~~~~~~~~~",
    ",,,,,,,,,,,ww,,,,,,,,,,,",
    ",,,,,,,,,,,::,,,,,,,,,,,",
    "...........::...........",
    "::::::::::::::::::::::::",
    "..T......T.......T....T.",
    ".....T.......T......T...",
    "########################"
};
/* (2,2) Far Bank: the road ends at the town's east hedge; the boat shed and
 * the disused landing (broken planks); a path from Survey Wood's south
 * gate; open ground on the south bank, where the landform rises. */
static const char far_bank[HOOF_CHUNK_H][HOOF_CHUNK_W + 1] = {
    "###########:############",
    "...........:...........#",
    "..T........:.....T.....#",
    "...........:...........#",
    "=======================#",
    ",,,,,,,,,,,,,,,,,BBBB,,#",
    ",,,,,,,,,,,,,,,,,BBBB,,#",
    "~~~~~~~~~~~~~ww~~~~~~~~#",
    "~~~~~~~~~~~~~w~w~~~~~~~#",
    "~~~~~~~~~~~~~~~~~~~~~~~#",
    "~~~~~~~~~~~~~~~~~~~~~~~#",
    ",,,,,,,,,,,,,,,,,,,,,,,#",
    ",,,,,,,,,,,,,,,,,,,,,,,#",
    ".....................T.#",
    "::::::::::::.....T.....#",
    "...T.......T........T..#",
    "......T........T.......#",
    "########################"
};
static const char (*const chunks[HOOF_DISTRICTS])[HOOF_CHUNK_W + 1] = {
    district, market_row, east_fields, mere, ferry_lane, survey_wood, river_row, mill_bridge, far_bank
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
    /* Survey Wood: the survey hut in its clearing. */
    {63, 28, 4, 2, 1, HOOF_WALL_TIMBER,  HOOF_ROOF_GREEN, HOOF_KIT_HOUSE,   0,  4, 1, "SURVEY HUT"},
    /* The river row: the wash house, the mill, the boat shed. */
    { 3, 37, 5, 2, 1, HOOF_WALL_PLASTER, HOOF_ROOF_TILE,  HOOF_KIT_HOUSE,   0,  4, 1, "WASH HOUSE"},
    {38, 37, 5, 3, 2, HOOF_WALL_STONE,   HOOF_ROOF_SLATE, HOOF_KIT_HALL,    0,  4, 1, "MILL"},
    {65, 41, 4, 2, 1, HOOF_WALL_TIMBER,  HOOF_ROOF_GREEN, HOOF_KIT_HOUSE,   1,  4, 1, "BOAT SHED"},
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
    /* Phase 3 gates: East Fields south, Ferry Lane east, into Survey Wood. */
    P(59*64-4, 17*64+32, HOOF_PROP_GATEPOST, 0), P(60*64+4, 17*64+32, HOOF_PROP_GATEPOST, 0),
    P(47*64+32, 31*64-4, HOOF_PROP_GATEPOST, 0), P(47*64+32, 32*64+4, HOOF_PROP_GATEPOST, 0),
    /* Phase 4 gates into the river row: from the Mere, Ferry Lane and Survey Wood. */
    P(13*64-4, 35*64+32, HOOF_PROP_GATEPOST, 0), P(14*64+4, 35*64+32, HOOF_PROP_GATEPOST, 0),
    P(36*64-4, 35*64+32, HOOF_PROP_GATEPOST, 0), P(37*64+4, 35*64+32, HOOF_PROP_GATEPOST, 0),
    P(59*64-4, 35*64+32, HOOF_PROP_GATEPOST, 0), P(60*64+4, 35*64+32, HOOF_PROP_GATEPOST, 0),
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

static const char *const desk_signs[HOOF_DESKS] = {
    NULL, "STORES", "CLINIC", "PARKS", "ST CUDDLES", "FERRY", "FARM", "SURVEY HUT", "WASH HOUSE", "MILL", "BOAT SHED"
};

int hoof_town_desk(int x, int y)
{
    /* Asked several times a frame; a place keeps its one name string. */
    static const char *last;
    static int desk;
    const char *p = hoof_town_place(x, y);
    if (p != last) {
        last = p; desk = HOOF_DESK_NONE;
        if (p) for (int d = 1; d < HOOF_DESKS; ++d) if (!strcmp(p, desk_signs[d])) desk = d;
    }
    return desk;
}

int hoof_town_desk_spot(int desk, int *x, int *y)
{
    if (desk <= HOOF_DESK_NONE || desk >= HOOF_DESKS) return 0;
    for (unsigned i = 0; i < hoof_town_kit_count(); ++i) {
        const HoofKit *k = &kit[i];
        int x0, x1, y0, y1;
        if (!k->sign || strcmp(k->sign, desk_signs[desk])) continue;
        hoof_kit_box(k, &x0, &x1, &y0, &y1);
        *x = (x0 + x1) / 2;
        *y = k->north ? y0 - 32 : y1 + 32;
        return 1;
    }
    return 0;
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
    if (d == HOOF_DISTRICT_SURVEY_WOOD && t == ':') return "WOOD PATH";
    if (d >= HOOF_DISTRICT_RIVER && t == '=' && y / HOOF_TOWN_CELL == 40) return "RIVERSIDE";
    if (d == HOOF_DISTRICT_RIVER && t == 'w') return x / HOOF_TOWN_CELL < 10 ? "RIVER STEPS" : "FERRY CROSSING";
    if (d == HOOF_DISTRICT_MILL_BRIDGE && t == 'w') return x / HOOF_TOWN_CELL >= 44 ? "MILL RACE" : "MILL BRIDGE";
    if (d == HOOF_DISTRICT_FAR_BANK && t == 'w') return "OLD LANDING";
    if (d >= HOOF_DISTRICT_RIVER && t == ':' && y / HOOF_TOWN_CELL == 50) return "BANK PATH";
    if (d == HOOF_DISTRICT_EAST_FIELDS && y / HOOF_TOWN_CELL == 15 && x / HOOF_TOWN_CELL >= 61) return "SURVEY LINE";
    return district_names[d];
}

/* ---- Per-save terrain (docs/sequel/OPEN_WORLD.md 7.1) ---------------------
 * Each save carries a 32-bit terrain seed. Seed 0 (every save made before
 * it existed) keeps the authored ground exactly. Otherwise the town's grass
 * rises into hills from value noise on the seed and the corner's position;
 * the park, streets, paving, buildings, water and void stay at their
 * authored heights, and the hills ease out over three cells from them, so
 * slopes stay gentle and every pad is level. Hills grow toward the outer
 * districts. Heights are never saved: a cache of corner reliefs is rebuilt
 * from the seed (4 KB). */
enum { RELIEF_W = HOOF_TOWN_W + 1, RELIEF_H = HOOF_TOWN_H + 1, RELIEF_EASE = 6, RELIEF_LATTICE_SHIFT = 3 };
static int8_t relief[RELIEF_H][RELIEF_W];
static uint32_t terrain_seed;
static unsigned terrain_generation = 1;

static uint32_t terrain_hash(uint32_t seed, int ix, int iy)
{
    uint32_t h = seed ^ (uint32_t)ix * 0x9E3779B1u ^ (uint32_t)iy * 0x85EBCA77u;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
    return h;
}

/* The hills a district allows (units), the centre least, the fields most;
 * blended between district centres so no seam steps. */
static const uint8_t terrain_amplitude[HOOF_TOWN_ROWS][HOOF_TOWN_COLS] = {
    {0, 32, 120}, {88, 56, 110}, {96, 96, 110}
};
static int smooth_step(int f) { return f * f * (768 - 2 * f) / 65536; }

/* Per column and per row: lattice cells and smoothstep weights for both
 * octaves, and the district-blend cell and weight (filled by prepare). */
typedef struct { uint8_t i1, f1, i2, f2, ia, fa; } TerrainAxis;
static TerrainAxis axis_x[RELIEF_W], axis_y[RELIEF_H];

static void fill_axis(TerrainAxis *t, int n, int half, int span)
{
    for (int c = 0; c < n; ++c) {
        int s1 = RELIEF_LATTICE_SHIFT, s2 = RELIEF_LATTICE_SHIFT - 1;
        t[c].i1 = (uint8_t)(c >> s1);
        t[c].f1 = (uint8_t)smooth_step((c & ((1 << s1) - 1)) << (8 - s1));
        t[c].i2 = (uint8_t)(c >> s2);
        t[c].f2 = (uint8_t)smooth_step((c & ((1 << s2) - 1)) << (8 - s2));
        int g = (c - half) * 256 / span;
        if (g < 0) g = 0;
        if (g > 512) g = 512;
        t[c].ia = (uint8_t)(g >> 8);
        t[c].fa = (uint8_t)(g & 255);
    }
}

/* The landform's shape does not depend on the seed: the distance (in
 * corners, up to RELIEF_EASE) from each corner to ground that holds its
 * height, by a two-pass chamfer. It is built once (hoof_town_prepare, at
 * boot), so a seed costs only its noise. Ground that may rise: grass,
 * hedges, street trees and sand outside the park. */
static uint8_t terrain_shape[RELIEF_H][RELIEF_W];
static int shape_ready;

static int free_tile(char t) { return t == '.' || t == '#' || t == 'T' || t == ','; }

void hoof_town_prepare(void)
{
    if (shape_ready) return;
    static char above[HOOF_TOWN_W], below[HOOF_TOWN_W];
    for (int cy = 0; cy < RELIEF_H; ++cy) {
        if (cy) memcpy(above, below, sizeof above); else memset(above, ' ', sizeof above);
        hoof_town_row(0, cy, HOOF_TOWN_W, below);
        for (int c = 0; c < HOOF_TOWN_W && cy < HOOF_CHUNK_H; ++c)
            if (c < HOOF_CHUNK_W) below[c] = ' ';
        for (int cx = 0; cx < RELIEF_W; ++cx) {
            int ok = cx > 0 && cx < HOOF_TOWN_W && cy > 0;
            if (ok) ok = free_tile(above[cx - 1]) && free_tile(above[cx]) && free_tile(below[cx - 1]) && free_tile(below[cx]);
            terrain_shape[cy][cx] = (uint8_t)(ok ? RELIEF_EASE : 0);
        }
    }
    for (int cy = 0; cy < RELIEF_H; ++cy)
        for (int cx = 0; cx < RELIEF_W; ++cx) {
            int d = terrain_shape[cy][cx];
            if (cx && terrain_shape[cy][cx - 1] + 1 < d) d = terrain_shape[cy][cx - 1] + 1;
            if (cy) for (int k = -1; k <= 1; ++k)
                if (cx + k >= 0 && cx + k < RELIEF_W && terrain_shape[cy - 1][cx + k] + 1 < d) d = terrain_shape[cy - 1][cx + k] + 1;
            terrain_shape[cy][cx] = (uint8_t)d;
        }
    for (int cy = RELIEF_H - 1; cy >= 0; --cy)
        for (int cx = RELIEF_W - 1; cx >= 0; --cx) {
            int d = terrain_shape[cy][cx];
            if (cx + 1 < RELIEF_W && terrain_shape[cy][cx + 1] + 1 < d) d = terrain_shape[cy][cx + 1] + 1;
            if (cy + 1 < RELIEF_H) for (int k = -1; k <= 1; ++k)
                if (cx + k >= 0 && cx + k < RELIEF_W && terrain_shape[cy + 1][cx + k] + 1 < d) d = terrain_shape[cy + 1][cx + k] + 1;
            terrain_shape[cy][cx] = (uint8_t)d;
        }
    fill_axis(axis_x, RELIEF_W, HOOF_CHUNK_W / 2, HOOF_CHUNK_W);
    fill_axis(axis_y, RELIEF_H, HOOF_CHUNK_H / 2, HOOF_CHUNK_H);
    shape_ready = 1;
}

/* A seed's lattice values (the hash's top byte), cached per seed: an
 * 8-corner lattice and a 4-corner one. */
enum { LAT1_W = (RELIEF_W >> RELIEF_LATTICE_SHIFT) + 2, LAT1_H = (RELIEF_H >> RELIEF_LATTICE_SHIFT) + 2,
       LAT2_W = (RELIEF_W >> (RELIEF_LATTICE_SHIFT - 1)) + 2, LAT2_H = (RELIEF_H >> (RELIEF_LATTICE_SHIFT - 1)) + 2 };
static uint8_t lattice1[LAT1_H][LAT1_W], lattice2[LAT2_H][LAT2_W];

/* The build runs a few rows a call (hoof_town_terrain_step); until it is
 * done the relief reads as flat. */
static int build_row = RELIEF_H;
static uint32_t built_hash;   /* hoof_town_height_hash, folded in row by row */
static int terrain_ready = 1;

static void build_rows(int from, int to)
{
    /* Two octaves of noise, scaled by the district blend, eased in
     * linearly from held ground; whole steps of four units. The same
     * value noise (smoothstep between lattice points) and blend as
     * before, with x / 255 and x / 6 by multiplication (exact over these
     * ranges). */
    for (int cy = from; cy < to; ++cy) {
        const TerrainAxis *ay = &axis_y[cy];
        const uint8_t *l1 = lattice1[ay->i1], *l2 = lattice2[ay->i2];
        int fy1 = ay->f1, fy2 = ay->f2, fya = ay->fa;
        int iya = ay->ia, iya1 = iya < 2 ? iya + 1 : 2;
        const uint8_t *at = terrain_amplitude[iya], *ab = terrain_amplitude[iya1];
        const uint8_t *shape = terrain_shape[cy];
        int8_t *out = relief[cy];
        for (int cx = 0; cx < RELIEF_W; ++cx) {
            int d = shape[cx];
            if (!d) { out[cx] = 0; continue; }
            const TerrainAxis *ax = &axis_x[cx];
            const uint8_t *p = l1 + ax->i1;
            int fx = ax->f1;
            int top = p[0] * (256 - fx) + p[1] * fx, bottom = p[LAT1_W] * (256 - fx) + p[LAT1_W + 1] * fx;
            int n1 = (top * (256 - fy1) + bottom * fy1) >> 16;
            p = l2 + ax->i2; fx = ax->f2;
            top = p[0] * (256 - fx) + p[1] * fx; bottom = p[LAT2_W] * (256 - fx) + p[LAT2_W + 1] * fx;
            int n2 = (top * (256 - fy2) + bottom * fy2) >> 16;
            int n = (n1 * 3 + n2) >> 2;
            int ix = ax->ia, ix1 = ix < 2 ? ix + 1 : 2, fa = ax->fa;
            top = at[ix] * (256 - fa) + at[ix1] * fa; bottom = ab[ix] * (256 - fa) + ab[ix1] * fa;
            int amp = (top * (256 - fya) + bottom * fya) >> 16;
            int q = (int)(((uint32_t)amp * (uint32_t)n * 32897u) >> 23);
            int h = (int)(((uint32_t)(q * d) * 43691u) >> 18);
            out[cx] = (int8_t)(h & ~3);
        }
        uint32_t hash = built_hash;
        for (int cx = 0; cx < RELIEF_W; ++cx) hash = (hash ^ (uint8_t)out[cx]) * 16777619u;
        built_hash = hash;
    }
}

int hoof_town_terrain_step(int rows)
{
    if (build_row >= RELIEF_H) return 1;
    int end = build_row + rows < RELIEF_H ? build_row + rows : RELIEF_H;
    build_rows(build_row, end);
    build_row = end;
    if (build_row >= RELIEF_H) { terrain_ready = 1; ++terrain_generation; }
    return build_row >= RELIEF_H;
}

void hoof_town_begin_seed(uint32_t seed)
{
    if (seed == terrain_seed && terrain_generation > 1 && build_row >= RELIEF_H) return;
    terrain_seed = seed;
    if (!seed) {
        memset(relief, 0, sizeof relief);
        build_row = RELIEF_H; terrain_ready = 1; ++terrain_generation;
        return;
    }
    hoof_town_prepare();
    for (int y = 0; y < LAT1_H; ++y)
        for (int x = 0; x < LAT1_W; ++x) lattice1[y][x] = (uint8_t)(terrain_hash(seed, x, y) >> 24);
    for (int y = 0; y < LAT2_H; ++y)
        for (int x = 0; x < LAT2_W; ++x) lattice2[y][x] = (uint8_t)(terrain_hash(seed ^ 0x5bd1e995u, x, y) >> 24);
    terrain_ready = 0;
    build_row = 0;
    built_hash = 2166136261u ^ seed;
}

void hoof_town_set_seed(uint32_t seed)
{
    hoof_town_begin_seed(seed);
    hoof_town_terrain_step(RELIEF_H);
}
uint32_t hoof_town_seed(void) { return terrain_seed; }
unsigned hoof_town_terrain_generation(void) { return terrain_generation; }

int hoof_town_relief(int x, int y)
{
    if (!terrain_seed || !terrain_ready || x < 0 || y < 0 || x >= HOOF_TOWN_W * HOOF_TOWN_CELL || y >= HOOF_TOWN_H * HOOF_TOWN_CELL)
        return 0;
    int cx = x >> 6, cy = y >> 6, fx = x & 63, fy = y & 63;
    if (!(fx | fy)) return relief[cy][cx];   /* a cell corner (the window's heights): exact */
    int a = relief[cy][cx], b = relief[cy][cx + 1], c = relief[cy + 1][cx], d = relief[cy + 1][cx + 1];
    if (!(a | b | c | d)) return 0;
    return ((a * (64 - fx) + b * fx) * (64 - fy) + (c * (64 - fx) + d * fx) * fy) >> 12;   /* all >= 0 */
}

/* hoof_town_relief at a cell corner (the same value, without the blend). */
int hoof_town_corner_relief(int c, int r)
{
    if (!terrain_seed || !terrain_ready || c < 0 || r < 0 || c >= HOOF_TOWN_W || r >= HOOF_TOWN_H) return 0;
    return relief[r][c];
}

int hoof_town_height_hash_step(uint32_t *hash, int *row, int rows)
{
    if (*row <= 0) { *row = 0; *hash = 2166136261u ^ terrain_seed; }
    uint32_t h = *hash;
    for (int cy = *row; cy < RELIEF_H && cy < *row + rows; ++cy)
        for (int cx = 0; cx < RELIEF_W; ++cx) h = (h ^ (uint8_t)relief[cy][cx]) * 16777619u;
    *hash = h;
    *row = *row + rows < RELIEF_H ? *row + rows : RELIEF_H;
    return *row >= RELIEF_H;
}

uint32_t hoof_town_height_hash(void)
{
    if (terrain_seed && build_row >= RELIEF_H) return built_hash;   /* folded in as it was built */
    uint32_t h;
    int row = 0;
    hoof_town_height_hash_step(&h, &row, RELIEF_H);
    return h;
}

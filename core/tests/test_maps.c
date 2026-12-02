/* test_maps.c - every registered map validates (owner: action):
 * a player start, textures and heights in range, sane doors and lifts,
 * things inside the map and not in walls, and for dungeons an exit that a
 * player can actually reach from the start: an independent BFS over the
 * cells that respects step-up, ceilings (crouch height), lifts (both
 * heights), doors and the keys found along the way. Also the live map:
 * doors open and close, lifts travel and return, events open remote doors.
 * Preview renders of every map land in the test tmp dir. */
#include "test.h"
#include "doomo/lv_script.h"

#define CELLW DOOMO_CELL_UNITS

static int def_floor(const DoomoMapDef *d, int x, int y) { return d->cells[y * d->w + x].floor_h * DOOMO_HEIGHT_STEP; }

/* walkable floor range of a cell (lifts have two heights) */
static void frange(const DoomoMapDef *d, int x, int y, int *lo, int *hi)
{
    const DoomoCell *c = &d->cells[y * d->w + x];
    int a = c->floor_h * DOOMO_HEIGHT_STEP, b = a;
    if (c->flags & CELL_LIFT) b = (int8_t)c->tag * DOOMO_HEIGHT_STEP;
    *lo = DOOMO_MIN(a, b);
    *hi = DOOMO_MAX(a, b);
}

static int ceil_open(const DoomoMapDef *d, int x, int y)
{
    const DoomoCell *c = &d->cells[y * d->w + x];
    if (c->ceil_tex == DOOMO_TEX_SKY) return 30000;
    return c->ceil_h * DOOMO_HEIGHT_STEP;    /* doors: the open height */
}

static int can_step(const DoomoMapDef *d, int x, int y, int nx, int ny, int keys)
{
    const DoomoCell *n = &d->cells[ny * d->w + nx];
    int alo, ahi, blo, bhi;
    if (n->wall) return 0;
    if (n->flags & CELL_DOOR) {
        if (n->tag == DOOMO_DOOR_TAG_RED && !(keys & 1)) return 0;
        if (n->tag == DOOMO_DOOR_TAG_BLUE && !(keys & 2)) return 0;
        /* remote doors are opened by events (cleared groups, bosses,
         * triggers) - the combat test proves those fire */
    }
    frange(d, x, y, &alo, &ahi);
    frange(d, nx, ny, &blo, &bhi);
    if (blo - ahi > DOOMO_STEP_UP) return 0;
    if (ceil_open(d, nx, ny) - DOOMO_MAX(blo, alo) < DOOMO_CROUCH_HEIGHT) return 0;
    return 1;
}

/* BFS from the start with `keys`; marks reach[]; returns keys found. */
static int bfs(const DoomoMapDef *d, int sx, int sy, int keys, uint8_t *reach)
{
    static uint16_t q[DOOMO_MAP_MAX_W * DOOMO_MAP_MAX_H];
    int head = 0, tail = 0, found = 0, i;
    memset(reach, 0, (size_t)d->w * d->h);
    reach[sy * d->w + sx] = 1;
    q[tail++] = (uint16_t)(sy * d->w + sx);
    while (head < tail) {
        int c = q[head++], x = c % d->w, y = c / d->w, k;
        static const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
        for (k = 0; k < 4; k++) {
            int nx = x + dx[k], ny = y + dy[k], ni;
            if (nx < 0 || ny < 0 || nx >= d->w || ny >= d->h) continue;
            ni = ny * d->w + nx;
            if (reach[ni] || !can_step(d, x, y, nx, ny, keys)) continue;
            reach[ni] = 1;
            q[tail++] = (uint16_t)ni;
        }
    }
    for (i = 0; i < d->thing_count; i++) {
        const DoomoThing *t = &d->things[i];
        if (!reach[t->y * d->w + t->x]) continue;
        if (t->type == THING_KEY_RED) found |= 1;
        if (t->type == THING_KEY_BLUE) found |= 2;
    }
    return found;
}

static void check_map(int id, const DoomoMapDef *d)
{
    static uint8_t reach[DOOMO_MAP_MAX_W * DOOMO_MAP_MAX_H];
    int i, starts = 0, sx = -1, sy = -1, exits = 0, reached_exit = 0, keys = 0, prev = -1;
    CHECK_MSG(d->w > 2 && d->h > 2 && d->w <= DOOMO_MAP_MAX_W && d->h <= DOOMO_MAP_MAX_H,
              "map %d size %dx%d", id, d->w, d->h);
    CHECK_MSG(d->name && d->name[0], "map %d has no title", id);
    CHECK_MSG(d->sky < SKY_COUNT && d->music < SONG_COUNT && d->ambient <= 15, "map %d header", id);
    for (i = 0; i < d->w * d->h; i++) {
        const DoomoCell *c = &d->cells[i];
        int x = i % d->w, y = i / d->w;
        CHECK_MSG(c->wall < TEX_COUNT, "map %d (%d,%d) wall tex %d", id, x, y, c->wall);
        CHECK_MSG(c->floor_tex < TEX_COUNT, "map %d (%d,%d) floor tex %d", id, x, y, c->floor_tex);
        CHECK_MSG(c->ceil_tex < TEX_COUNT || c->ceil_tex == DOOMO_TEX_SKY, "map %d (%d,%d) ceil tex %d", id, x, y, c->ceil_tex);
        CHECK_MSG(c->light <= 15, "map %d (%d,%d) light", id, x, y);
        if (c->wall) continue;
        CHECK_MSG(c->floor_tex > 0, "map %d (%d,%d) open cell without floor", id, x, y);
        CHECK_MSG(c->ceil_tex > 0, "map %d (%d,%d) open cell without ceiling", id, x, y);
        if (c->ceil_tex != DOOMO_TEX_SKY)
            CHECK_MSG(c->ceil_h > c->floor_h, "map %d (%d,%d) ceiling %d <= floor %d", id, x, y, c->ceil_h, c->floor_h);
        if (c->flags & CELL_DOOR) {
            CHECK_MSG(c->ceil_tex != DOOMO_TEX_SKY, "map %d (%d,%d) door without texture", id, x, y);
            CHECK_MSG((c->ceil_h - c->floor_h) * DOOMO_HEIGHT_STEP >= DOOMO_CROUCH_HEIGHT,
                      "map %d (%d,%d) door too low when open", id, x, y);
        }
        if (c->flags & CELL_LIFT) CHECK_MSG((int8_t)c->tag != c->floor_h, "map %d (%d,%d) lift goes nowhere", id, x, y);
        if (c->flags & CELL_EXIT) exits++;
        /* the outer ring must be closed for dungeons and arenas */
        if (d->kind != MAP_OVERWORLD)
            CHECK_MSG(x > 0 && y > 0 && x < d->w - 1 && y < d->h - 1, "map %d (%d,%d) open cell on the border", id, x, y);
    }
    for (i = 0; i < d->thing_count; i++) {
        const DoomoThing *t = &d->things[i];
        CHECK_MSG(t->x < d->w && t->y < d->h, "map %d thing %d outside", id, i);
        CHECK_MSG(t->type > THING_NONE && t->type < THING_COUNT, "map %d thing %d type %d", id, i, t->type);
        CHECK_MSG(!d->cells[t->y * d->w + t->x].wall, "map %d thing %d (%d,%d) in a wall", id, i, t->x, t->y);
        if (t->type == THING_PLAYER_START) { starts++; sx = t->x; sy = t->y; }
    }
    if (d->kind == MAP_OVERWORLD) {
        CHECK_MSG(starts <= 1, "overworld map %d has %d starts", id, starts);
        return;
    }
    CHECK_MSG(starts == 1, "map %d has %d player starts", id, starts);
    /* Extended maps use the stateful reachability test below. */
    if (map_ext_of(d)) {
        CHECK_MSG(d->kind != MAP_DUNGEON || exits > 0, "dungeon %d has no exit", id);
        return;
    }
    /* reachability: iterate BFS until no new keys */
    while (keys != prev) {
        prev = keys;
        keys |= bfs(d, sx, sy, keys, reach);
    }
    for (i = 0; i < d->w * d->h; i++)
        if ((d->cells[i].flags & CELL_EXIT) && reach[i]) reached_exit = 1;
    if (d->kind == MAP_DUNGEON) {
        CHECK_MSG(exits > 0, "dungeon %d has no exit", id);
        CHECK_MSG(reached_exit, "dungeon %d: exit not reachable from the start", id);
    }
    /* every key / demon / pickup should be reachable or at least visible */
    {
        int unreachable = 0, first = 0;
        for (i = 0; i < d->thing_count; i++) {
            const DoomoThing *t = &d->things[i];
            if (t->type >= THING_HEALTH_SMALL && t->type <= THING_CANDY && !reach[t->y * d->w + t->x]) {
                if (!unreachable) first = i;
                unreachable++;
            }
        }
        CHECK_MSG(unreachable == 0, "map %d: %d pickups cannot be reached (first: type %d at %d,%d)", id, unreachable,
                  d->things[first].type, d->things[first].x, d->things[first].y);
    }
    (void)def_floor;
}

/* The loading gallery and split causeway are two-way routes for a standing
 * player. Check the higher floor against both ceilings at each seam. */
static void standing_seam(const DoomoMapDef *d, int x, int y, int nx, int ny)
{
    int a = def_floor(d, x, y), b = def_floor(d, nx, ny);
    CHECK_MSG(can_step(d, x, y, nx, ny, 0) && can_step(d, nx, ny, x, y, 0),
              "%s: disconnected step (%d,%d) to (%d,%d)", d->name, x, y, nx, ny);
    CHECK_MSG(DOOMO_MIN(ceil_open(d, x, y), ceil_open(d, nx, ny)) - DOOMO_MAX(a, b) >= DOOMO_PLAYER_HEIGHT,
              "%s: low standing clearance at (%d,%d) to (%d,%d)", d->name, x, y, nx, ny);
}

TEST(vape_cellar_loading_gallery_rejoins_the_ammo_balcony)
{
    const DoomoMapDef *d = doomo_maps[MAPID_VAPE_CELLAR];
    static uint8_t reach[DOOMO_MAP_MAX_W * DOOMO_MAP_MAX_H];
    int x, y;
    for (y = 2; y <= 3; y++)
        for (x = 11; x < 19; x++)
            standing_seam(d, x, y, x + 1, y);
    CHECK(def_floor(d, 14, 3) - def_floor(d, 11, 3) >= DOOMO_STEP_UP);
    CHECK(!d->cells[4 * d->w + 14].wall);
    CHECK(def_floor(d, 14, 3) - def_floor(d, 14, 4) > DOOMO_STEP_UP); /* open edge above the stairwell */
    standing_seam(d, 14, 4, 14, 5);
    CHECK(bfs(d, 4, 7, 0, reach) & 1);
    CHECK(!reach[24 * d->w + 36]); /* red door still guards the cavern */
    bfs(d, 4, 7, 1, reach);
    CHECK(reach[24 * d->w + 36]);
}

TEST(cloud_nine_causeway_has_a_dry_lower_west_crossing)
{
    const DoomoMapDef *d = doomo_maps[MAPID_CLOUD_NINE_SPIRE];
    int x, y;
    for (x = 27; x <= 29; x++)
        for (y = 46; y < 52; y++) {
            standing_seam(d, x, y, x, y + 1);
            CHECK(!(d->cells[y * d->w + x].flags & CELL_LAVA));
        }
    CHECK(def_floor(d, 28, 48) - def_floor(d, 28, 52) > DOOMO_STEP_UP);
    for (y = 48; y <= 49; y++)
        for (x = 21; x < 27; x++) {
            standing_seam(d, x, y, x + 1, y);
            CHECK(!(d->cells[y * d->w + x].flags & CELL_LAVA));
        }
    for (x = 21; x <= 22; x++)
        for (y = 46; y < 48; y++) {
            standing_seam(d, x, y, x, y + 1);
            CHECK(!(d->cells[y * d->w + x].flags & CELL_LAVA));
        }
    CHECK(def_floor(d, 21, 48) < def_floor(d, 28, 48));
}

/* A boss group opens its exit through a remote event. The live map also
 * catches a room whose walls allow the player to walk around the door. */
static void check_boss_exit(int id, int bx, int by, int dx, int dy, int ex, int ey)
{
    const DoomoMapDef *d = doomo_maps[id];
    static uint8_t reach[DOOMO_MAP_MAX_W * DOOMO_MAP_MAX_H];
    DoomoMapDef live = *d;
    int i, bosses = 0;
    for (i = 0; i < d->thing_count; i++) {
        const DoomoThing *t = &d->things[i];
        if (!(t->flags & THF_BOSS)) continue;
        CHECK(t->type == THING_BRUTE && t->x == bx && t->y == by);
        CHECK((t->flags & THF_KILL_EVENT) && t->arg == 20);
        bosses++;
    }
    CHECK_EQ(bosses, 1);
    CHECK(d->cells[ey * d->w + ex].flags & CELL_EXIT);
    map_load(id);
    CHECK_EQ(map_door_bump(&doomo_map, dx, dy, 3), 0);
    live.cells = doomo_map.cells;
    bfs(&live, bx, by, 0, reach);
    CHECK_MSG(!reach[ey * d->w + ex], "%s: player can bypass the boss door", d->name);
    CHECK(map_event(&doomo_map, 20) > 0);
    for (i = 0; i < 60; i++) map_tick(&doomo_map);
    CHECK_EQ(map_door_open(&doomo_map, dx, dy), 256);
    bfs(&live, bx, by, 0, reach);
    CHECK_MSG(reach[ey * d->w + ex], "%s: clearing the boss group leaves the exit blocked", d->name);
}

TEST(underbelly_bridges_join_both_banks_and_the_piston_aisle)
{
    const DoomoMapDef *d = doomo_maps[MAPID_HELLVILE_UNDERBELLY];
    const int lanes[] = {36, 37, 48, 49};
    int i, x, y;
    for (i = 0; i < 4; i++) {
        x = lanes[i];
        for (y = 25; y <= 30; y++) {
            CHECK(!(d->cells[y * d->w + x].flags & CELL_LAVA));
            standing_seam(d, x, y, x, y + 1);
        }
        CHECK(def_floor(d, x, 28) > def_floor(d, x, 25));
        CHECK(def_floor(d, x, 28) > def_floor(d, x, 31));
    }
    for (y = 27; y <= 29; y++) {
        CHECK(d->cells[y * d->w + 35].flags & CELL_LAVA);
        standing_seam(d, 36, y, 37, y);
    }
    CHECK(d->cells[28 * d->w + 38].flags & CELL_LAVA); /* opposite the deck's crown */
    for (x = 37; x < 51; x++) {
        CHECK(!(d->cells[31 * d->w + x].flags & CELL_LAVA));
        standing_seam(d, x, 31, x + 1, 31);
    }
    CHECK(d->cells[31 * d->w + 51].flags & CELL_LIFT);

    /* The two mouths in the retaining wall rejoin behind the south bank. */
    for (y = 31; y < 36; y++) {
        standing_seam(d, 36, y, 36, y + 1);
        standing_seam(d, 41, y, 41, y + 1);
    }
    for (x = 36; x < 41; x++) standing_seam(d, x, 36, x + 1, 36);
    CHECK(d->cells[36 * d->w + 43].wall); /* keep the switch room behind the pistons */

    standing_seam(d, 40, 26, 40, 27); /* optional spur from the north bank */
    standing_seam(d, 40, 27, 40, 28);
    standing_seam(d, 40, 28, 41, 28);
    CHECK(!(d->cells[27 * d->w + 40].flags & CELL_LAVA));
    CHECK(d->cells[28 * d->w + 40].flags & CELL_SECRET);
    CHECK(d->cells[29 * d->w + 40].flags & CELL_LAVA);
    check_boss_exit(MAPID_HELLVILE_UNDERBELLY, 10, 35, 10, 48, 10, 49);
}

TEST(buffet_bandstand_has_reversible_risers_and_usable_spotlights)
{
    const DoomoMapDef *d = doomo_maps[MAPID_BONEYARD_BUFFET];
    const DoomoMapExt *ext = map_ext_of(d);
    const int aisles[] = {6, 11, 16};
    LvVm vm;
    int i, x, y, lamps = 0;
    CHECK(ext != NULL);
    standing_seam(d, 10, 10, 10, 9); /* entry from the dining hall */
    for (x = 6; x < 16; x++) standing_seam(d, x, 9, x + 1, 9);
    for (i = 0; i < 3; i++) {
        x = aisles[i];
        for (y = 9; y > 3; y--) standing_seam(d, x, y, x, y - 1);
        CHECK(def_floor(d, x, 6) - def_floor(d, x, 9) >= 2 * DOOMO_STEP_UP);
    }
    for (x = 6; x < 16; x++) standing_seam(d, x, 5, x + 1, 5); /* across the band */
    CHECK(ceil_open(d, 10, 5) - def_floor(d, 10, 5) >= 96);
    for (x = 5; x < 17; x++) standing_seam(d, x, 3, x + 1, 3);
    for (x = 16; x < 19; x++) standing_seam(d, x, 6, x + 1, 6);
    standing_seam(d, 19, 6, 19, 5);
    for (x = 19; x < 24; x++) standing_seam(d, x, 5, x + 1, 5); /* backstage door */

    map_load(MAPID_BONEYARD_BUFFET);
    CHECK_EQ(map_door_bump(&doomo_map, 21, 5, 0), 1);
    CHECK_EQ(lv_vm_begin(&vm, &doomo_map, ext, NULL, NULL), LVERR_OK);
    lv_vm_tick(&vm, 10, 9);
    for (i = 0; i < d->thing_count; i++) {
        const DoomoThing *t = &d->things[i];
        if (t->type != THING_PROP_LAMP || t->arg < 11 || t->arg > 13) continue;
        CHECK(t->x == 5 + 6 * (t->arg - 11) && t->y == 3);
        CHECK(map_thing_flags2(ext, i) & THF2_USABLE);
        lv_vm_event(&vm, LVE_USE, i);
        lv_vm_tick(&vm, t->x, t->y);
        lamps |= 1 << (t->arg - 11);
    }
    CHECK_EQ(lamps, 7);
    CHECK_EQ(vm.var[0], 3); /* all three authored spotlight handlers incremented the counter */
    check_boss_exit(MAPID_BONEYARD_BUFFET, 10, 5, 4, 2, 2, 2);
}

TEST(bone_arches_keep_standing_clearance_under_a_stepped_crown)
{
    int x;

    map_load(MAPID_BONE_CATHEDRAL);
    CHECK_EQ(map_ceil_z(&doomo_map, 22, 45), 18 * DOOMO_HEIGHT_STEP);
    CHECK_EQ(map_ceil_z(&doomo_map, 21, 45), 12 * DOOMO_HEIGHT_STEP);
    CHECK_EQ(map_ceil_z(&doomo_map, 23, 45), 12 * DOOMO_HEIGHT_STEP);
    for (x = 21; x <= 23; x++) {
        const DoomoCell *c = map_cell(&doomo_map, x, 45);
        CHECK(c->wall == 0 && c->flags == 0 && c->floor_h == 0);
        CHECK(map_ceil_z(&doomo_map, x, 45) > DOOMO_PLAYER_HEIGHT);
    }

    map_load(MAPID_BONE_CAPITAL);
    CHECK_EQ(map_cell(&doomo_map, 6, 55)->wall, TEX_SKULL_MOSAIC);
    CHECK_EQ(map_cell(&doomo_map, 17, 55)->wall, TEX_SKULL_MOSAIC);
    CHECK_EQ(map_cell(&doomo_map, 6, 55)->ceil_h, 16);
    CHECK_EQ(map_cell(&doomo_map, 7, 51)->ceil_h, 20);
    for (x = 7; x <= 16; x++) {
        const DoomoCell *c = map_cell(&doomo_map, x, 55);
        CHECK(c->wall == 0 && c->flags == 0 && c->floor_h == 0);
        CHECK_EQ(c->ceil_tex, DOOMO_TEX_SKY);
    }
    CHECK_EQ(map_cell(&doomo_map, 10, 35)->wall, TEX_BLOOD_BRICK);
    CHECK_EQ(map_cell(&doomo_map, 12, 35)->wall, TEX_BLOOD_BRICK);
    CHECK_EQ(map_ceil_z(&doomo_map, 11, 35), 18 * DOOMO_HEIGHT_STEP);
    CHECK(map_cell(&doomo_map, 11, 35)->wall == 0);
}

/* Content expansion: every annex has a return route, not a jump-only trap. */
TEST(bone_annexes_have_reversible_standing_routes_and_relics)
{
    static uint8_t reach[DOOMO_MAP_MAX_W * DOOMO_MAP_MAX_H];
    static const int ids[] = { MAPID_BONE_CATHEDRAL, MAPID_BONE_CAPITAL };
    static const int points[][6] = { {13,31,12,31,3,37}, {15,33,14,33,6,24} };
    int j;
    for (j = 0; j < 2; j++) {
        const DoomoMapDef *d = doomo_maps[ids[j]];
        int ax = points[j][0], ay = points[j][1], dx = points[j][2], dy = points[j][3];
        int sx = points[j][4], sy = points[j][5], i, relic = 0;
        const DoomoCell *door, *secret;
        CHECK(d != NULL);
        door = &d->cells[dy * d->w + dx];
        secret = &d->cells[sy * d->w + sx];
        CHECK(!door->wall && (door->flags & CELL_DOOR) && door->tag == 0);
        CHECK(!secret->wall && (secret->flags & CELL_SECRET));
        CHECK(ceil_open(d, sx, sy) - def_floor(d, sx, sy) >= DOOMO_PLAYER_HEIGHT);
        bfs(d, ax, ay, 0, reach);
        CHECK(reach[sy * d->w + sx]);
        bfs(d, sx, sy, 0, reach);
        CHECK(reach[ay * d->w + ax]);
        for (i = 0; i < d->thing_count; i++)
            if (d->things[i].x == sx && d->things[i].y == sy &&
                d->things[i].type == THING_SOUL_ORB) relic++;
        CHECK_EQ(relic, 1);
    }
}

/* New wings are reversible standing routes, with optional guards and a relic. */
TEST(bone_cloister_and_reservoir_have_return_routes_and_treasures)
{
    static uint8_t reach[DOOMO_MAP_MAX_W * DOOMO_MAP_MAX_H];
    static const int ids[] = { MAPID_BONE_CATHEDRAL, MAPID_BONE_CAPITAL };
    static const int pts[][8] = { {10,17,10,16,10,15,5,2}, {37,37,37,38,37,39,52,52} };
    int i, x, y;
    for (i = 0; i < 2; ++i) {
        const DoomoMapDef *d = doomo_maps[ids[i]];
        const int *p = pts[i];
        const DoomoCell *door = &d->cells[p[3] * d->w + p[2]];
        const DoomoCell *trigger = &d->cells[p[5] * d->w + p[4]];
        const DoomoCell *secret = &d->cells[p[7] * d->w + p[6]];
        int j, orb = 0, guards = 0;
        CHECK(!door->wall && (door->flags & CELL_DOOR) && door->tag == 0);
        CHECK(!trigger->wall && (trigger->flags & CELL_TRIGGER) && trigger->tag == 34);
        CHECK(!secret->wall && (secret->flags & CELL_SECRET));
        standing_seam(d, p[0], p[1], p[2], p[3]);
        standing_seam(d, p[2], p[3], p[4], p[5]);
        bfs(d, p[0], p[1], 0, reach);
        CHECK(reach[p[7] * d->w + p[6]]);
        for (j = 0; j < d->thing_count; ++j) {
            const DoomoThing *t = &d->things[j];
            if (t->type == THING_SOUL_ORB && t->x == p[6] && t->y == p[7]) orb++;
            if (t->arg == 34 && (t->flags & THF_DORMANT)) {
                CHECK(reach[t->y * d->w + t->x]);
                guards++;
            }
        }
        CHECK_EQ(orb, 1);
        CHECK_EQ(guards, 2);
        bfs(d, p[6], p[7], 0, reach);
        CHECK(reach[p[1] * d->w + p[0]]);
    }
    {
        const DoomoMapDef *d = doomo_maps[MAPID_BONE_CATHEDRAL];
        for (x = 4; x <= 10; ++x) if (x == 4 || x == 5 || x == 9 || x == 10)
            for (y = 6; y < 10; ++y) standing_seam(d, x, y, x, y + 1);
        CHECK_EQ(def_floor(d, 4, 6) - def_floor(d, 4, 10), 6 * DOOMO_HEIGHT_STEP);
    }
    {
        const DoomoMapDef *d = doomo_maps[MAPID_BONE_CAPITAL];
        for (y = 45; y < 50; ++y) {
            standing_seam(d, 40, y, 40, y + 1);
            CHECK(!(d->cells[y * d->w + 40].flags & CELL_LAVA));
        }
        for (x = 38; x <= 42; ++x) if (x != 40)
            for (y = 46; y <= 48; ++y) CHECK(d->cells[y * d->w + x].flags & CELL_LAVA);
        standing_seam(d, 46, 47, 47, 47);
        standing_seam(d, 47, 47, 48, 47);
        for (y = 49; y < 52; ++y) standing_seam(d, 52, y, 52, y + 1);
    }
}

TEST(sewer_pumpworks_and_factory_lab_routes)
{
    static uint8_t reach[DOOMO_MAP_MAX_W * DOOMO_MAP_MAX_H];
    static const int ids[] = { MAPID_SUGAR_RUSH_SEWERS, MAPID_PLUSHIE_FACTORY };
    static const int pts[][12] = {
        {36,30,36,31,36,32,27,38,44,35,46,35},
        {15,28,14,28,13,28,4,27,7,38,7,42}
    };
    int i, j;
    for (i = 0; i < 2; ++i) {
        const DoomoMapDef *d = doomo_maps[ids[i]];
        const int *p = pts[i];
        const DoomoCell *entry = &d->cells[p[3] * d->w + p[2]];
        const DoomoCell *wake = &d->cells[p[5] * d->w + p[4]];
        const DoomoCell *sw = &d->cells[p[7] * d->w + p[6]];
        const DoomoCell *vault = &d->cells[p[9] * d->w + p[8]];
        const DoomoCell *relic = &d->cells[p[11] * d->w + p[10]];
        int orbs = 0, guards = 0;
        CHECK(!entry->wall && (entry->flags & CELL_DOOR) && entry->tag == 0);
        CHECK((wake->flags & CELL_TRIGGER) && wake->tag == 34);
        CHECK((sw->flags & CELL_TRIGGER) && sw->tag == 35);
        CHECK((vault->flags & CELL_DOOR) && vault->tag == 35);
        CHECK(relic->flags & CELL_SECRET);
        standing_seam(d, p[0], p[1], p[2], p[3]);
        standing_seam(d, p[2], p[3], p[4], p[5]);
        bfs(d, p[0], p[1], 0, reach);
        CHECK(reach[p[7] * d->w + p[6]]);
        CHECK(reach[p[11] * d->w + p[10]]);
        for (j = 0; j < d->thing_count; ++j) {
            const DoomoThing *t = &d->things[j];
            if (t->arg == 34 && (t->flags & THF_DORMANT)) {
                CHECK(reach[t->y * d->w + t->x]);
                guards++;
            }
            if (t->type == THING_SOUL_ORB && t->x == p[10] && t->y == p[11]) orbs++;
        }
        CHECK_EQ(guards, 2);
        CHECK_EQ(orbs, 1);
        bfs(d, p[10], p[11], 0, reach);
        CHECK(reach[p[1] * d->w + p[0]]);
    }
    {
        const DoomoMapDef *d = doomo_maps[MAPID_SUGAR_RUSH_SEWERS];
        int x, y;
        for (y = 36; y <= 40; ++y)
            for (x = 34; x <= 38; ++x) {
                CHECK(!(d->cells[y*d->w+x].flags & CELL_WATER));
                if (y < 40) standing_seam(d, x, y, x, y+1);
            }
        CHECK(d->cells[38*d->w+30].flags & CELL_WATER);
        CHECK(d->cells[38*d->w+40].flags & CELL_WATER);
    }
    {
        const DoomoMapDef *d = doomo_maps[MAPID_PLUSHIE_FACTORY];
        int y;
        for (y = 23; y < 26; ++y) {
            standing_seam(d, 4, y, 4, y+1);
            standing_seam(d, 10, y, 10, y+1);
        }
        for (y = 32; y < 37; ++y) {
            standing_seam(d, 4, y, 4, y+1);
            standing_seam(d, 10, y, 10, y+1);
        }
        CHECK(d->cells[35*d->w+7].flags & CELL_LAVA);
    }
}

TEST(maps_registered_and_valid)
{
    int id, n = 0;
    for (id = 0; id < MAPID_COUNT; id++) {
        const DoomoMapDef *d = doomo_maps[id];
        if (!d) continue;
        n++;
        check_map(id, d);
        if (test_failed_now()) return;
    }
    CHECK(doomo_maps[MAPID_VAPE_CELLAR] != NULL);
    CHECK(doomo_maps[MAPID_CLOUD_NINE_SPIRE] != NULL);
    CHECK(doomo_maps[MAPID_ARENA] != NULL);
    CHECK(n >= 3);
}

TEST(maps_use_lots_of_heights)
{
    /* the action maps are the showcase for the 3D engines: many distinct
     * floor and ceiling heights, lifts, doors, sky, low ceilings */
    static const int ids[3] = { MAPID_VAPE_CELLAR, MAPID_CLOUD_NINE_SPIRE, MAPID_ARENA };
    int m;
    for (m = 0; m < 3; m++) {
        const DoomoMapDef *d = doomo_maps[ids[m]];
        uint8_t seen_f[256], seen_c[256];
        int i, nf = 0, nc = 0, lifts = 0, doors = 0;
        memset(seen_f, 0, sizeof(seen_f));
        memset(seen_c, 0, sizeof(seen_c));
        for (i = 0; i < d->w * d->h; i++) {
            const DoomoCell *c = &d->cells[i];
            if (c->wall) continue;
            if (!seen_f[(uint8_t)c->floor_h]) { seen_f[(uint8_t)c->floor_h] = 1; nf++; }
            if (c->ceil_tex != DOOMO_TEX_SKY && !seen_c[(uint8_t)c->ceil_h]) { seen_c[(uint8_t)c->ceil_h] = 1; nc++; }
            if (c->flags & CELL_LIFT) lifts++;
            if (c->flags & CELL_DOOR) doors++;
        }
        CHECK_MSG(nf >= 6, "map %d only %d floor heights", ids[m], nf);
        if (ids[m] != MAPID_ARENA) {
            CHECK_MSG(lifts >= 1, "map %d has no lift", ids[m]);
            CHECK_MSG(doors >= 1, "map %d has no door", ids[m]);
        }
        if (ids[m] == MAPID_VAPE_CELLAR) CHECK_MSG(nc >= 6, "vape cellar only %d ceiling heights", nc);
    }
}

TEST(map_load_doors_lifts_events)
{
    int i, door = -1, lift = -1, remote = -1, f0, z;
    map_load(MAPID_VAPE_CELLAR);
    CHECK_EQ(map_current_id(), MAPID_VAPE_CELLAR);
    CHECK(map_mover_count() > 0);
    CHECK_STR(map_title(MAPID_VAPE_CELLAR), "The Vape Cellar");
    for (i = 0; i < doomo_map.w * doomo_map.h; i++) {
        const DoomoCell *c = &doomo_map.cells[i];
        if ((c->flags & CELL_DOOR) && c->tag == 0 && door < 0) door = i;
        if ((c->flags & CELL_DOOR) && c->tag >= DOOMO_DOOR_TAG_REMOTE && remote < 0) remote = i;
        if ((c->flags & CELL_LIFT) && lift < 0) lift = i;
    }
    CHECK(door >= 0 && lift >= 0 && remote >= 0);
    {
        int dx = door % doomo_map.w, dy = door / doomo_map.w;
        /* doors start closed */
        CHECK_EQ(map_ceil_z(&doomo_map, dx, dy), map_floor_z(&doomo_map, dx, dy));
        CHECK_EQ(map_door_open(&doomo_map, dx, dy), 0);
        CHECK_EQ(map_door_bump(&doomo_map, dx, dy, 0), 1);
        for (i = 0; i < 60; i++) map_tick(&doomo_map);
        CHECK_EQ(map_door_open(&doomo_map, dx, dy), 256);
        CHECK(map_ceil_z(&doomo_map, dx, dy) - map_floor_z(&doomo_map, dx, dy) >= DOOMO_PLAYER_HEIGHT);
        /* the live cell follows (renderers that read cells directly) */
        CHECK(doomo_map.cells[door].ceil_h > doomo_map.cells[door].floor_h);
    }
    {
        int rx = remote % doomo_map.w, ry = remote / doomo_map.w;
        CHECK_EQ(map_door_bump(&doomo_map, rx, ry, 3), 0);           /* remote: bumping does nothing */
        CHECK(map_event(&doomo_map, doomo_map.cells[remote].tag) >= 1);
        for (i = 0; i < 60; i++) map_tick(&doomo_map);
        CHECK_EQ(map_door_open(&doomo_map, rx, ry), 256);
    }
    {
        int lx = lift % doomo_map.w, ly = lift / doomo_map.w, lo, hi;
        CHECK(map_lift_range(&doomo_map, lx, ly, &lo, &hi));
        f0 = map_floor_z(&doomo_map, lx, ly);
        CHECK(!map_lift_busy(&doomo_map, lx, ly));
        map_use(&doomo_map, lx, ly);
        for (i = 0; i < 40; i++) map_tick(&doomo_map);
        z = map_floor_z(&doomo_map, lx, ly);
        CHECK(z != f0);
        CHECK(z >= lo && z <= hi);
        CHECK(map_lift_busy(&doomo_map, lx, ly));
        for (i = 0; i < 400; i++) map_tick(&doomo_map);
        CHECK_EQ(map_floor_z(&doomo_map, lx, ly), f0);              /* came back down */
        CHECK(!map_lift_busy(&doomo_map, lx, ly));
    }
    /* locked doors need their key */
    for (i = 0; i < doomo_map.w * doomo_map.h; i++) {
        const DoomoCell *c = &doomo_map.cells[i];
        if ((c->flags & CELL_DOOR) && c->tag == DOOMO_DOOR_TAG_RED) {
            CHECK_EQ(map_door_bump(&doomo_map, i % doomo_map.w, i / doomo_map.w, 0), 0);
            CHECK_EQ(map_door_bump(&doomo_map, i % doomo_map.w, i / doomo_map.w, 1), 1);
            break;
        }
    }
    /* out of range is solid */
    CHECK(map_cell_safe(&doomo_map, -1, 5)->wall != 0);
    CHECK(map_cell_safe(&doomo_map, 5, 999)->wall != 0);
}

TEST(map_dense_mover_lookup_and_reload)
{
    /* Interleaved doors, lifts and ordinary cells exercise both cache
     * hits and cold ordered lookups, including the last mover slot. */
    static DoomoCell cells[8 * 8];
    static const DoomoMapDef def = {
        "Mover lookup test", 8, 8, MAP_DUNGEON, SKY_PASTEL_DAY,
        SONG_HAHALAND_DAY, 12, cells, NULL, 0
    };
    int i, step;
    memset(cells, 0, sizeof cells);
    for (i = 0; i < 64; i++) {
        cells[i].floor_tex = TEX_WOOD_FLOOR;
        cells[i].ceil_tex = TEX_CLOUD_PUFF;
        cells[i].ceil_h = 14;
        if (i < 48 && !(i & 1)) {
            cells[i].flags = (i & 2) ? CELL_DOOR : CELL_LIFT;
            cells[i].tag = (i & 2) ? 0 : 8;
        }
    }
    map_load_def(&def);
    CHECK_EQ(map_mover_count(), 24);
    for (i = 46; i >= 0; i -= 2) map_use(&doomo_map, i % 8, i / 8);
    for (step = 0; step < 12; step++) map_tick(&doomo_map);
    for (i = 63; i >= 0; i--) {
        int x=i%8, y=i/8;
        CHECK_EQ(map_floor_z(&doomo_map,x,y), (i<48 && !(i&3)) ? 48 : 0);
        CHECK_EQ(map_ceil_z(&doomo_map,x,y), (i<48 && (i&3)==2) ? 60 : 112);
        CHECK_EQ(map_floor_z(&doomo_map,x,y), (i<48 && !(i&3)) ? 48 : 0);
    }
    map_load_def(&def);
    for (i = 0; i < 48; i += 2) {
        CHECK_EQ(map_floor_z(&doomo_map,i%8,i/8), 0);
        CHECK_EQ(map_ceil_z(&doomo_map,i%8,i/8), (i&2) ? 0 : 112);
    }
    map_load(-1);
    CHECK_EQ(map_mover_count(), 0);
}

TEST(map_fallback_room)
{
    /* an id with no map (story maps may not exist yet) still loads */
    map_load(MAPID_COUNT + 3);
    CHECK(doomo_map.w > 0 && doomo_map.h > 0);
    CHECK(map_cell_safe(&doomo_map, 0, 0)->wall != 0);
}

TEST(map_previews_render)
{
    static const int ids[3] = { MAPID_VAPE_CELLAR, MAPID_CLOUD_NINE_SPIRE, MAPID_ARENA };
    int m;
    for (m = 0; m < 3; m++) {
        DoomoView3D v;
        char path[600];
        int k, solid = 0;
        combat_start(ids[m]);
        combat_tick();
        for (k = 0; k < 2; k++) {
            int i, holes = 0;
            doomo_player.camera = (uint8_t)k;
            combat_build_view(&v);
            plat_clear(PAL_UI_RED);
            plat_view3d(&v);
            for (i = 0; i < nat_w * nat_h; i++) holes += nat_fb[i] == PAL_UI_RED;
            CHECK_MSG(holes < nat_w, "map %d %s view left %d pixels unpainted", ids[m], k ? "tp" : "fp", holes);
            combat_draw_hud();
            snprintf(path, sizeof(path), "%s/map_%d_%s.png", test_tmp_dir, ids[m], k ? "tp" : "fp");
            nat_png_write(path, nat_fb, nat_w, nat_h, 2);
        }
        for (k = 0; k < nat_w * nat_h; k++) solid += nat_fb[k] != 0;
        CHECK(solid > nat_w * nat_h / 2);
    }
}

/* ---- LV1: map format v2 (core/tests/maps/t2_*.txt, compiled by mapc into the
 * test binary only) and the reachability search of core/tools/map_bfs.h, the
 * same search tools/levelcheck.py runs through core/tools/mapreach.c. ---- */
#include "../tools/map_bfs.h"

extern const DoomoMapDef map_def_t2_arc, map_def_t2_bounce, map_def_t2_gravity, map_def_t2_hook,
    map_def_t2_raft, map_def_t2_ride, map_def_t2_swap_once, map_def_t2_swap_stuck, map_def_t2_swap_toggle,
    map_def_t2_tables, map_def_t2_tube, map_def_t2_zip;
extern const DoomoMapExt map_ext_t2_arc, map_ext_t2_bounce, map_ext_t2_gravity, map_ext_t2_raft, map_ext_t2_ride,
    map_ext_t2_swap_once, map_ext_t2_swap_stuck, map_ext_t2_swap_toggle, map_ext_t2_tables, map_ext_t2_tube,
    map_ext_t2_zip;

static MapBfs t2_work;
static MapBfsResult t2_res;

static void t2_start(const DoomoMapDef *d, int *sx, int *sy)
{
    int i;
    *sx = *sy = -1;
    for (i = 0; i < d->thing_count; i++)
        if (d->things[i].type == THING_PLAYER_START) { *sx = d->things[i].x; *sy = d->things[i].y; }
}

static const MapBfsResult *t2_run(const DoomoMapDef *d, const DoomoMapExt *x, const MapBfsHooks *hk)
{
    int sx, sy;
    t2_start(d, &sx, &sy);
    map_bfs_run(&t2_work, d, x, hk, sx, sy, &t2_res);
    return &t2_res;
}

/* An edge kind: the exit is reached with the map's tables and is not reached
 * on the bare cells (so the edge is what the search used). */
#define T2_EDGE(name)                                                                       \
    TEST(bfs_edge_##name)                                                                   \
    {                                                                                       \
        CHECK(t2_run(&map_def_t2_##name, &map_ext_t2_##name, NULL)->exit_reached == 1);     \
        CHECK(t2_res.stuck == 0);                                                           \
        CHECK(t2_run(&map_def_t2_##name, NULL, NULL)->exit_reached == 0);                   \
    }

T2_EDGE(zip)
T2_EDGE(arc)
T2_EDGE(tube)
T2_EDGE(ride)
T2_EDGE(raft)
T2_EDGE(bounce)
T2_EDGE(gravity)
T2_EDGE(swap_once)
T2_EDGE(swap_toggle)

TEST(bfs_one_way_edges)
{
    /* a zipline and a raft current do not run backwards: from the exit side the start is not reached
     * (an arc is not on the list: dropping back down is a plain walk) */
    static const DoomoMapDef *const defs[2] = { &map_def_t2_zip, &map_def_t2_raft };
    static const DoomoMapExt *const exts[2] = { &map_ext_t2_zip, &map_ext_t2_raft };
    int i, k;
    for (i = 0; i < 2; i++) {
        const DoomoMapDef *d = defs[i];
        int sx, sy, ex = -1, ey = -1;
        t2_start(d, &sx, &sy);
        for (k = 0; k < d->w * d->h; k++)
            if (!d->cells[k].wall && (d->cells[k].flags & CELL_EXIT)) { ex = k % d->w; ey = k / d->w; }
        CHECK(ex >= 0);
        CHECK(t2_run(d, exts[i], NULL)->reach[ey * d->w + ex] == 1);
        map_bfs_run(&t2_work, d, exts[i], NULL, ex, ey, &t2_res);
        CHECK_MSG(t2_res.reach[sy * d->w + sx] == 0, "map %d: the start is reached backwards", i);
    }
}

TEST(bfs_swap_stuck_is_found)
{
    const MapBfsResult *r = t2_run(&map_def_t2_swap_stuck, &map_ext_t2_swap_stuck, NULL);
    CHECK(r->exit_reached == 1);    /* walking past the trigger is fine ... */
    CHECK(r->stuck > 0);            /* ... stepping on it is a soft lock */
    CHECK_EQ(r->stuck_bits, 1u);   /* in the state with the collapse set applied */
}

/* The hooks: a stamp door (4,1) opens with the stamp from (2,3). */
static int t2_hook_step(void *user, const MapBfs *b, int from, int to, uint32_t bits, int allowed)
{
    (void)user; (void)from;
    if (to == 1 * b->d->w + 4) return (bits & 0x10000u) ? allowed : 0;
    return -1;
}
static int t2_hook_extra(void *user, const MapBfs *b, int cell, uint32_t bits, int *tc, uint32_t *tb, int max)
{
    (void)user;
    if (max < 1 || cell != 3 * b->d->w + 2) return 0;
    tc[0] = cell;
    tb[0] = bits | 0x10000u;
    return 1;
}

TEST(bfs_hooks)
{
    static const MapBfsHooks door_only = { NULL, t2_hook_step, NULL };
    static const MapBfsHooks stamp = { NULL, t2_hook_step, t2_hook_extra };
    CHECK(t2_run(&map_def_t2_hook, NULL, NULL)->exit_reached == 1);
    CHECK(t2_run(&map_def_t2_hook, NULL, &door_only)->exit_reached == 0);
    CHECK(t2_run(&map_def_t2_hook, NULL, &stamp)->exit_reached == 1);
    CHECK(t2_res.stuck == 0);
}

TEST(bfs_v1_maps_unchanged)
{
    /* every registered v1 map: no ext, so the search is the old one: a dungeon's exit is reached */
    int id;
    for (id = 0; id < MAPID_COUNT; id++) {
        const DoomoMapDef *d = doomo_maps[id];
        if (!d || d->kind != MAP_DUNGEON) continue;
        if (map_ext_of(d)) continue;
        CHECK_MSG(t2_run(d, NULL, NULL)->exit_reached == 1, "map %d: exit not reached", id);
        CHECK_MSG(t2_res.overflow == 0, "map %d: search overflow", id);
    }
}

TEST(bfs_registered_v2_exits)
{
    int id, count = 0;
    for (id = 0; id < MAPID_COUNT; id++) {
        const DoomoMapDef *d = doomo_maps[id];
        const DoomoMapExt *x;
        const MapBfsResult *r;
        if (!d || d->kind != MAP_DUNGEON) continue;
        x = map_ext_of(d);
        if (!x) continue;
        count++;
        r = t2_run(d, x, NULL);
        CHECK_MSG(!r->overflow, "map %d: search overflow", id);
        CHECK_MSG(r->exit_reached, "map %d: exit not reached with map mechanics", id);
        CHECK_MSG(!r->stuck, "map %d: reachable state cannot reach the exit", id);
    }
    CHECK(count > 0);
}

TEST(mapx_tables_read_back)
{
    const DoomoMapExt *x = &map_ext_t2_tables;
    int cx, cy, z;
    CHECK(x->def == &map_def_t2_tables);
    CHECK_EQ(x->flags, MAPX_DARK | MAPX_GBA | MAPX_HERO);
    CHECK_EQ(x->fog, 9);
    CHECK_EQ(x->view, 14);
    CHECK_EQ(x->gravity, 80);
    CHECK_EQ(x->note, 7);
    CHECK_EQ(x->detail[0], MDET_FAR);
    CHECK_EQ(x->detail[1], MDET_FX);
    CHECK_EQ(x->detail[2], MDET_PROPS);
    CHECK_EQ(x->hero_look, 2);
    CHECK_EQ(x->hero_loadout, 5);
    CHECK_EQ(x->zone_count, 3);
    CHECK_EQ(x->path_count, 2);
    CHECK_EQ(x->swap_count, 1);
    CHECK_EQ(x->texbank_count, 4);                 /* slots 0 and 3 named: the table runs to slot 3 */
    CHECK(!strcmp(x->texbank[0], "lv_brick"));
    CHECK(!strcmp(x->texbank[3], "lv_floor"));
    CHECK_EQ(x->texbank[1][0], 0);
    /* zones: first of a kind at a cell, and walking on */
    CHECK_EQ(map_zone_at(x, 2, 2, ZONE_FOG, 0), 0);
    CHECK_EQ(map_zone_at(x, 2, 2, ZONE_NOISE, 0), 2);
    CHECK_EQ(map_zone_at(x, 2, 2, ZONE_NONE, 0), 0);
    CHECK_EQ(map_zone_at(x, 2, 2, ZONE_NONE, 1), 2);
    CHECK_EQ(map_zone_at(x, 2, 2, ZONE_NONE, 3), -1);
    CHECK_EQ(map_zone_at(x, 9, 3, ZONE_NONE, 0), -1);
    CHECK_EQ(map_zone_at(NULL, 2, 2, ZONE_NONE, 0), -1);
    CHECK_EQ(map_zone_next(x, ZONE_DARK, 0), 1);
    CHECK_EQ(map_zone_next(x, ZONE_DARK, 2), -1);
    CHECK_EQ(x->zones[0].arg, 6);
    CHECK_EQ(x->zones[0].tag, 30);
    /* paths */
    CHECK(map_path_by_id(x, 7) && map_path_by_id(x, 7)->kind == MPATH_ROUTE);
    CHECK(map_path_by_id(x, 9) && map_path_by_id(x, 9)->kind == MPATH_TUBE);
    CHECK(map_path_by_id(x, 8) == NULL);
    CHECK(map_path_point(x, map_path_by_id(x, 7), 2, &cx, &cy) && cx == 3 && cy == 3);
    CHECK(!map_path_point(x, map_path_by_id(x, 7), 3, &cx, &cy));
    CHECK(!map_path_point(x, map_path_by_id(x, 7), -1, &cx, &cy));
    /* tflags2 */
    z = x->def->thing_count;
    CHECK_EQ(map_thing_flags2(x, 1), THF2_COLLECT);
    CHECK_EQ(map_thing_flags2(x, 2), THF2_SLEEPER | THF2_SPLITTER);
    CHECK_EQ(map_thing_flags2(x, 3), THF2_USABLE | THF2_FROZEN);
    CHECK_EQ(map_thing_flags2(x, 0), 0);
    CHECK_EQ(map_thing_flags2(x, z), 0);
    CHECK_EQ(map_thing_flags2(x, -1), 0);
    CHECK_EQ(map_thing_flags2(NULL, 1), 0);
}

TEST(mapx_swap_apply_revert_exact)
{
    const DoomoMapExt *x = &map_ext_t2_tables;
    static DoomoMap m;
    uint16_t applied = 0;
    int n = x->def->w * x->def->h, i, changed;
    memset(&m, 0, sizeof(m));
    m.w = x->def->w;
    m.h = x->def->h;
    memcpy(m.cells, x->def->cells, (size_t)n * sizeof(DoomoCell));
    changed = map_swap_apply(&m, x, 0, &applied);
    CHECK_EQ(changed, x->swaps[0].count);
    CHECK_EQ(applied, 1);
    CHECK(memcmp(m.cells, x->def->cells, (size_t)n * sizeof(DoomoCell)) != 0);
    CHECK_EQ(map_swap_apply(&m, x, 0, &applied), 0);       /* already applied: nothing */
    /* something else changes a cell the set does not touch: revert leaves it alone */
    for (i = 0; i < n; i++) {
        int in_set = 0, k;
        for (k = 0; k < x->swaps[0].count; k++) in_set |= x->swap_cells[x->swaps[0].first + k].cell == i;
        if (!in_set && !m.cells[i].wall) { m.cells[i].light = (uint8_t)(m.cells[i].light ^ 3); break; }
    }
    CHECK_EQ(map_swap_revert(&m, x, 0, &applied), x->swaps[0].count);
    CHECK_EQ(applied, 0);
    CHECK_EQ(map_swap_revert(&m, x, 0, &applied), 0);
    {
        int diff = 0;
        for (i = 0; i < n; i++) diff += memcmp(&m.cells[i], &x->def->cells[i], sizeof(DoomoCell)) != 0;
        CHECK_EQ(diff, 1);                                  /* only the cell touched meanwhile differs */
    }
    CHECK_EQ(map_swap_apply(&m, x, 5, &applied), 0);        /* no such set */
    CHECK_EQ(map_swap_apply(&m, x, -1, &applied), 0);
}

TEST(mapx_swap_events)
{
    const DoomoMapExt *x = &map_ext_t2_swap_toggle;
    static DoomoMap m;
    uint16_t applied = 0;
    int n = x->def->w * x->def->h;
    memset(&m, 0, sizeof(m));
    m.w = x->def->w;
    m.h = x->def->h;
    memcpy(m.cells, x->def->cells, (size_t)n * sizeof(DoomoCell));
    CHECK_EQ(map_swap_event(&m, x, 99, &applied), 0);       /* nobody listens */
    CHECK_EQ(applied, 0);
    CHECK_EQ(map_swap_event(&m, x, 21, &applied), 1);       /* lever: flip */
    CHECK_EQ(applied, 1);
    CHECK_EQ(map_swap_event(&m, x, 21, &applied), 1);       /* flip back */
    CHECK_EQ(applied, 0);
    CHECK(memcmp(m.cells, x->def->cells, (size_t)n * sizeof(DoomoCell)) == 0);
    /* a once set stays applied */
    x = &map_ext_t2_swap_once;
    n = x->def->w * x->def->h;
    memcpy(m.cells, x->def->cells, (size_t)n * sizeof(DoomoCell));
    CHECK_EQ(map_swap_event(&m, x, 20, &applied), 1);
    CHECK_EQ(applied, 1);
    CHECK_EQ(map_swap_event(&m, x, 20, &applied), 0);
    CHECK_EQ(applied, 1);
}

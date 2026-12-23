/* The town's buildings and street furniture in the software field
 * (park_view.c). Kit buildings follow town.h's proportions and the shared
 * roof rule (docs/ROOFS.md): walls, a wall foot, a shopfront or windows on
 * each storey, the door on the street side, a gable roof with eaves 5
 * units out, gable walls on the ends the camera sees, and a sign. */
static const uint8_t kit_walls[][3] = {          /* front, side, trim */
    {COL(BONE,6),  COL(PEACH,4), COL(WOOD,3)},
    {COL(FLESH,4), COL(FLESH,3), COL(BONE,7)},
    {COL(STONE,5), COL(STONE,4), COL(BONE,6)},
    {COL(WOOD,5),  COL(WOOD,4),  COL(BONE,7)},
    {COL(MINT,6),  COL(MINT,4),  COL(BONE,7)},
};
static const uint8_t kit_roofs[][2] = {
    {COL(PASTEL_PINK,3), COL(PASTEL_PINK,2)}, {COL(STEEL,3), COL(STEEL,2)}, {COL(MINT,2), COL(MINT,1)}
};

/* Kit buildings and props in this window, in painter (row) order. */
enum { TOWN_ITEMS = 40 };
static uint8_t town_items[TOWN_ITEMS], town_rows[TOWN_ITEMS], town_count, town_decks;
/* town_first[r]: the first sorted item on window row r or below, so a row
 * visits only its own items; deck_row[r]: the row has deck cells. */
static uint8_t town_first[WIN_H + 1], deck_row[WIN_H];
/* hill_row[r]: window row r has a hill cell (hill_blocks skips row pairs
 * with none). */
static uint8_t hill_row[WIN_H];

static int kit_last_row(const HoofKit *k) { return k->row + k->d - 1; }

static void town_window_items(void)
{
    WINDOW_ORIGIN;
    town_count = 0;
    town_decks = 0;
    for (int r = 0; r < WIN_H; ++r) {
        deck_row[r] = hill_row[r] = 0;
        for (int c = 0; c < WIN_W; ++c) {
            if (tile[r][c] == 'w') deck_row[r] = town_decks = 1;
            if (hill[r][c]) hill_row[r] = 1;
        }
    }
    for (unsigned i = 0; i < hoof_town_kit_count(); ++i) {
        const HoofKit *k = hoof_town_kit(i);
        if (k->col + k->w <= wc || k->col >= wc + WIN_W ||
            k->row + k->d <= wr || k->row >= wr + WIN_H || town_count >= TOWN_ITEMS) continue;
        town_items[town_count] = (uint8_t)i;
        town_rows[town_count++] = (uint8_t)kit_last_row(k);
    }
    for (unsigned i = 0; i < hoof_town_prop_count(); ++i) {
        const HoofProp *p = hoof_town_prop(i);
        int c = p->x / CELL, r = p->y / CELL;
        if (c < wc || c >= wc + WIN_W || r < wr || r >= wr + WIN_H ||
            town_count >= TOWN_ITEMS) continue;
        town_items[town_count] = (uint8_t)(128u + i);
        town_rows[town_count++] = (uint8_t)r;
    }
    /* Insertion sort by row keeps ties in table order. */
    for (unsigned i = 1; i < town_count; ++i) {
        uint8_t it = town_items[i], rw = town_rows[i];
        unsigned j = i;
        while (j && town_rows[j-1] > rw) { town_items[j] = town_items[j-1]; town_rows[j] = town_rows[j-1]; --j; }
        town_items[j] = it; town_rows[j] = rw;
    }
    for (unsigned r = 0, i = 0; r <= WIN_H; ++r) {
        while (i < town_count && town_rows[i] < wr + (int)r) ++i;
        town_first[r] = (uint8_t)i;
    }
}

static void counter_light_pool(int x, int y);
static void kit_window(int x, int y, int z, uint8_t trim, int depth)
{
    if (depth >= 250) { facade(x-12,x+12,y,z-1,z+23,park_glass_ink(COL(SKY,4))); return; }
    facade(x-14,x+14,y,z-3,z+25,trim);
    facade(x-11,x+11,y,z,z+22,park_glass_ink(COL(SKY,4)));
    if (depth < 330) {
        facade(x-11,x+11,y,z+11,z+13,trim);
        if (!park_is_evening()) facade(x-8,x-2,y,z+14,z+20,COL(SKY,6));
    }
}

/* Each plot paints its own front door (town.h's position hash). */
static const uint8_t kit_door_paint[] = {
    COL(WOOD,2), COL(CANDY,3), COL(MINT,3), COL(SKY,3), COL(PASTEL_PINK,3), COL(STEEL,2), COL(GRASS,3), COL(WOOD,4)
};
static void kit_door(int x, int y, uint8_t trim, int shop, int depth)
{
    uint8_t paint = shop ? COL(MINT,3) : kit_door_paint[hoof_town_hash(x >> 5, y >> 5) & 7u];
    if (depth >= 300) { facade(x-15,x+15,y,0,HOOF_KIT_DOOR_H+2,paint); return; }
    facade(x-17,x+17,y,0,HOOF_KIT_DOOR_H+4,trim);
    facade(x-14,x+14,y,0,HOOF_KIT_DOOR_H,paint);
    facade(x-9,x+9,y,24,38,park_glass_ink(COL(SKY,5)));
    if (depth < 300) {
        facade(x+7,x+10,y,16,20,COL(CANDY,7));
        box(x-19,x+19,y,y+6,0,3,COL(STONE,6),COL(STONE,4),COL(STONE,3));
    }
}

static int kit_door_x(const HoofKit *k, int i)
{
    int x0, x1, y0, y1, d = k->col*CELL + k->door*CELL/2;
    hoof_kit_box(k,&x0,&x1,&y0,&y1);
    return i ? x0 + x1 - d : d;
}

static void kit_roof(const HoofKit *k, int x0, int x1, int y0, int y1, int eave, int rise)
{
    const uint8_t *rf = kit_roofs[k->roof];
    uint8_t side = kit_walls[k->wall][1];
    int top = eave + rise, e = HOOF_KIT_EAVE;
    if (k->style == HOOF_KIT_TOWER) {
        World apex = {(x0+x1)/2,(y0+y1)/2,top};
        if (camera_x < x0) triangle((World){x0-e,y0-e,eave},apex,(World){x0-e,y1+e,eave},rf[1]);
        if (camera_x > x1) triangle((World){x1+e,y1+e,eave},apex,(World){x1+e,y0-e,eave},rf[1]);
        if (project(apex.x,apex.y,top).y < project(apex.x,y1+e,eave).y)
            triangle((World){x0-e,y1+e,eave},apex,(World){x1+e,y1+e,eave},rf[0]);
        facade(apex.x-2,apex.x+2,apex.y,top,top+22,COL(STEEL,2));
        facade(apex.x-7,apex.x+7,apex.y,top+16,top+19,COL(CANDY,6));
        return;
    }
    int ym = (y0+y1)/2;
    int lip = eave - rise*e/(ym-y0+e);
    /* Gable walls on the ends the camera sees, then the street slope when
     * it faces the camera (from below the eaves it does not). */
    if (camera_x < x0) {
        triangle((World){x0,y0,eave},(World){x0,ym,top},(World){x0,y1,eave},side);
        face((World){x0-e,y0-e,lip},(World){x0-e,ym,top+1},(World){x0-e,ym,top-3},(World){x0-e,y0-e,lip-4},COL(WOOD,3));
    }
    if (camera_x > x1) {
        triangle((World){x1,y1,eave},(World){x1,ym,top},(World){x1,y0,eave},side);
    }
    Point ridge = project(x0,ym,top), lower = project(x0,y1+e,lip);
    if (ridge.y < lower.y) {
        face((World){x0-e,ym,top},(World){x1+e,ym,top},(World){x1+e,y1+e,lip},(World){x0-e,y1+e,lip},rf[0]);
        if (camera_y-y1 < 300) {
            int my = ym+(y1+e-ym)/2, mz = top-(top-lip)/2;
            face((World){x0-e,my,mz},(World){x1+e,my,mz},(World){x1+e,my+3,mz-2},(World){x0-e,my+3,mz-2},rf[1]);
        }
        face((World){x0-e,ym-2,top+2},(World){x1+e,ym-2,top+2},(World){x1+e,ym+3,top},(World){x0-e,ym+3,top},rf[1]);
    } else {
        /* From below the eaves: the overhang's shadowed soffit. */
        face((World){x0-e,y1,eave},(World){x1+e,y1,eave},(World){x1+e,y1+e,lip},(World){x0-e,y1+e,lip},COL(WOOD,1));
        if (k->style == HOOF_KIT_TERRACE || k->style == HOOF_KIT_HALL)
            for (int c = k->col + 1; c < k->col + k->w; c += 2) {
                int cx = c*CELL;
                box(cx-6,cx+6,ym-6,ym+6,top-8,top+14,COL(STONE,5),COL(CANDY,3),COL(CANDY,2));
            }
    }
    facade(x0-e,x1+e,y1+e,lip-4,lip+1,COL(WOOD,3));
}

static void kit_clock(int x, int y, int z, int depth)
{
    facade(x-17,x+17,y,z-17,z+17,COL(STONE,6));
    facade(x-14,x+14,y,z-14,z+14,COL(BONE,7));
    if (depth < 520) {
        facade(x-1,x+1,y,z,z+11,COL(STONE,1));
        facade(x,x+9,y,z-1,z+1,COL(STONE,1));
    }
    facade(x-12,x+12,y,z-40,z-24,COL(STONE,2));   /* the belfry */
}

/* A chimney on homes and terraces (shops, the tower and halls have none), on the ridge
 * at the end the plot's hash picks. Smoke rises from lived-in homes in the
 * cool of the morning and the evening, and leans with the wind. */
static void life_smoke(int x, int y, int z, int depth, int seed)
{
    int wind = hoof_life_weather() == HOOF_WEATHER_WIND ? 3 : 1;
    for (int i = 0; i < 3; ++i) {
        unsigned t = (hoof_life_tick + (unsigned)(seed + i * 24)) % 72u;
        int rise = (int)t / 2, r = 3 + (int)t / 12;
        int px = x + rise * wind / 3 + hoof_life_sway(x + i, y), pz = z + 6 + rise;
        if (r < 2) continue;
        uint8_t ink = park_is_evening() ? COL(STONE,4) : (t < 36 ? COL(BONE,6) : COL(STONE,6));
        facade(px-r,px+r,y,pz-r/2,pz+r/2,ink);
        if (depth < 300) facade(px-r/2,px+r/2,y,pz+r/2,pz+r,ink);
    }
}

static void kit_chimney(const HoofKit *k, int x0, int x1, int y0, int y1, int top, int depth)
{
    if (k->style == HOOF_KIT_TOWER || k->style == HOOF_KIT_HALL || k->style == HOOF_KIT_SHOP || depth > 470) return;
    uint32_t h = hoof_town_hash(k->col, k->row);
    int ym = (y0+y1)/2, span = x1-x0;
    int cx = (h & 1) ? x0 + span/5 : x1 - span/5;
    box(cx-6,cx+6,ym-6,ym+6,top-14,top+12,COL(STONE,5),COL(CANDY,3),COL(CANDY,2));
    facade(cx-7,cx+7,ym+6,top+10,top+14,COL(STONE,3));
    int m = hoof_life_minute(), cool = m < 10 * 60 || m >= 17 * 60;
    if (depth < 400 && (cool || (h & 6u) == 0) && (h & 8u))
        life_smoke(cx,ym+6,top+14,depth,(int)(h & 63u));
}

static void kit_building(const HoofKit *k)
{
    int x0, x1, y0, y1;
    hoof_kit_box(k,&x0,&x1,&y0,&y1);
    int eave = hoof_kit_eave(k), rise = hoof_kit_rise(k);
    if (!visible_building(x0-HOOF_KIT_EAVE,x1+HOOF_KIT_EAVE,y0-HOOF_KIT_EAVE,y1+HOOF_KIT_EAVE)) return;
    /* A building wholly behind the walker only shows the lens a wall
     * edge-on at the side of the screen: leave it out (the walker's own
     * side of the street stays in view). */
    if (y0 - HOOF_KIT_EAVE > walker_y) return;
    const uint8_t *w = kit_walls[k->wall];
    int depth = camera_y-y1, street = !k->north;
    if (camera_x < x0) wall_side(x0,y0,y1,0,eave,w[1]);
    if (camera_x > x1) wall_side(x1,y0,y1,0,eave,w[1]);
    int shopfront = street && k->style == HOOF_KIT_SHOP && depth < 300;
    /* Terraced neighbours share a party wall: close the inset gap. */
    if (hoof_town_tile(k->col-1, k->row+k->d-1) == 'B') x0 -= HOOF_KIT_INSET;
    if (hoof_town_tile(k->col+k->w, k->row+k->d-1) == 'B') x1 += HOOF_KIT_INSET;
    if (shopfront) {
        facade(x0,x1,y1,56,eave,w[0]);
        facade(x0,x0+9,y1,0,44,w[0]);
        facade(x1-9,x1,y1,0,44,w[0]);
        facade(x0+9,x1-9,y1,0,10,w[1]);
    } else facade(x0,x1,y1,0,eave,w[0]);
    if (depth < 300) wall_foot(x0,x1,y1,0,w[1]);
    if (depth >= 300) {
        /* Far: one band of glass a storey, the roof does the rest. */
        if (k->style == HOOF_KIT_TOWER) kit_clock((x0+x1)/2,y1,(k->storeys-1)*HOOF_KIT_STOREY+30,depth);
        else if (depth < 560) {
            for (int s = 0; s < k->storeys; ++s)
                facade(x0+12,x1-12,y1,s*HOOF_KIT_STOREY+22,s*HOOF_KIT_STOREY+42,park_glass_ink(COL(SKY,4)));
            if (street && k->style == HOOF_KIT_SHOP) facade(x0+4,x1-4,y1,44,56,COL(WOOD,2));
            if (street) for (int i = 0; i < k->doors; ++i) kit_door(kit_door_x(k,i),y1,w[2],k->style==HOOF_KIT_SHOP,depth);
        }
    } else {
        for (int s = 0; s < k->storeys; ++s) {
            int z = s*HOOF_KIT_STOREY;
            if (s) facade(x0,x1,y1,z-2,z+2,w[2]);
            if (k->style == HOOF_KIT_TOWER) {
                if (s == k->storeys-1) kit_clock((x0+x1)/2,y1,z+30,depth);
                else if (s) kit_window((x0+x1)/2,y1,z+20,w[2],depth);
                continue;
            }
            if (s == 0 && shopfront) {
                /* Display glass either side of the door, a fascia above. */
                facade(x0+9,x1-9,y1,10,13,w[2]);
                facade(x0+9,x1-9,y1,13,40,park_glass_ink(COL(SKY,4)));
                facade(x0+9,x1-9,y1,40,44,w[2]);
                facade(x0+4,x1-4,y1,44,56,COL(WOOD,2));
                if (depth < 380) {
                    face((World){x0+6,y1,58},(World){x1-6,y1,58},(World){x1-6,y1+14,46},(World){x0+6,y1+14,46},COL(CANDY,6));
                    facade(x0+6,x1-6,y1+14,42,46,COL(BONE,7));
                }
                continue;
            }
            for (int c = k->col; c < k->col + k->w; ++c) {
                int cx = c*CELL+CELL/2, skip = 0;
                for (int i = 0; s == 0 && street && i < k->doors; ++i) {
                    int d = kit_door_x(k,i) - cx;
                    if (d > -40 && d < 40) skip = 1;
                }
                if (!skip) kit_window(cx,y1,z+23,w[2],depth);
                /* Window boxes on some homes' ground floors, each its own flowers. */
                if (!skip && s == 0 && street && depth < 300 && k->style != HOOF_KIT_SHOP &&
                    (hoof_town_hash(c, k->row) & 3u) != 0) {
                    uint32_t h = hoof_town_hash(c * 3, k->row + 7);
                    box(cx-13,cx+13,y1,y1+5,z+17,z+22,COL(WOOD,4),COL(WOOD,3),COL(WOOD,2));
                    facade(cx-12,cx+12,y1+5,z+22,z+26,(h & 1) ? COL(GRASS,4) : COL(MINT,4));
                    facade(cx-9,cx-5,y1+5,z+24,z+28,kit_door_paint[1 + (h >> 3) % 4u]);
                    facade(cx+3,cx+7,y1+5,z+24,z+28,kit_door_paint[1 + (h >> 5) % 4u]);
                }
            }
        }
        if (street || k->style == HOOF_KIT_TOWER)
            for (int i = 0; i < k->doors; ++i) kit_door(kit_door_x(k,i),y1,w[2],k->style==HOOF_KIT_SHOP,depth);
    }
    kit_roof(k,x0,x1,y0,y1,eave,rise);
    kit_chimney(k,x0,x1,y0,y1,eave+rise,depth);
    if (k->sign && street) {
        int half = 3;
        for (const char *c = k->sign; *c; ++c) half += 3;
        signboard((x0+x1)/2,y1,k->style == HOOF_KIT_SHOP ? 46 : eave-16,half,400,k->sign);
    }
}

static void town_prop(const HoofProp *p)
{
    int x = p->x, y = p->y, depth = camera_y-y;
    if (depth < NEAR_Z || depth > 520 || x+20 < camera_x-depth || x-20 > camera_x+depth) return;
    int arm = camera_y-walker_y;
    if (depth < arm && x > walker_x-24 && x < walker_x+24) return;   /* keep the walker in sight */
    /* Props on a hill: lift the whole prop by lowering the lens. */
    int lift = hoof_slice_ground(x, y);
    camera_z -= lift;
    switch (p->kind) {
    case HOOF_PROP_LAMP:
        if (park_is_evening()) counter_light_pool(x,y+10);
        if (depth < 300) avenue_lantern(x,y,depth);
        else {
            facade(x-2,x+2,y,1,40,COL(MINT,1));
            facade(x-5,x+5,y,40,52,park_is_evening() ? PARK_GLASS+6 : COL(SKY,6));
        }
        break;
    case HOOF_PROP_BENCH: if (depth < 370) avenue_bench(x,y,depth); break;
    case HOOF_PROP_GATEPOST:
        box(x-7,x+7,y-7,y+7,0,36,COL(STONE,6),COL(STONE,5),COL(STONE,4));
        facade(x-9,x+9,y+9,36,41,COL(BONE,7));
        break;
    default: box(x-3,x+3,y-3,y+3,0,12,COL(WOOD,4),COL(WOOD,3),COL(WOOD,2)); break;
    }
    camera_z += lift;
}

/* Footbridge and jetty rails where a deck meets open water. */
static void deck_rails(int row, int west, int east)
{
    WINDOW_ORIGIN;
    if (!town_decks) return;
    int wy = row*CELL;
    if (camera_y-wy > 470 || row < wr || row >= wr+WIN_H || !deck_row[row-wr]) return;
    for (int col = west; col <= east; ++col) {
        if (TILE(row,col) != 'w') continue;
        int wx = col*CELL, front = min(wy+CELL, camera_y-NEAR_Z);
        if (front <= wy) continue;
        for (int side = 0; side < 2; ++side) {
            int c = side ? col+1 : col-1;
            if (c < wc || c >= wc+WIN_W || TILE(row,c) != '~') continue;
            int rx = side ? wx+CELL-4 : wx+4;
            wall_side(rx,wy,front,16,20,COL(WOOD,3));
            if (wy+60 < camera_y-NEAR_Z) facade(rx-2,rx+2,wy+60,-6,22,COL(WOOD,2));
        }
    }
}

/* Stand a live thing on the ground under it (the terrain's hills): lift
 * it by lowering the lens, as town_prop does. */
#define ON_GROUND(x, y, draw) do { int lift_ = hoof_slice_ground((x), (y)); camera_z -= lift_; draw; camera_z += lift_; } while (0)

#ifdef DOOMO_PLATFORM_GBA
enum { LIFE_CORNER_FAR = 0 };   /* off: even cached, at 300 units most town legs lost 0.5-2 fps (measured) */
#elif defined(DOOMO_PLATFORM_PS1) || defined(HOOF_PS1_SOFT_FILL)   /* the Hoof PS1 disc defines only the latter */
enum { LIFE_CORNER_FAR = 380 };   /* the PS1's frame: near corners only */
#else
enum { LIFE_CORNER_FAR = 520 };
#endif
/* Things that move in the wind and on the water, row by row. */
static void life_boat(int x, int y, int depth)
{
    if (depth < NEAR_Z+10 || depth > 600) return;
    int bob = hoof_life_sway(x, y) / 2;
    int z = HOOF_LAKE_SURFACE + bob;
    box(x-22,x+22,y-9,y+9,z-2,z+6,COL(WOOD,4),COL(WOOD,3),COL(WOOD,2));
    horizontal(x-18,y-6,x+18,y+6,z+5,COL(WOOD,5));
    if (depth < 420) facade(x-3,x+3,y,z+6,z+9,COL(STONE,6));
}

static void life_flag(int x, int y, int depth)
{
    if (depth < NEAR_Z+10 || depth > 640) return;
    int sway = hoof_life_sway(x, y);
    facade(x-1,x+1,y,0,96,COL(STEEL,2));
    face((World){x+1,y,94},(World){x+24+sway,y,92+sway/2},(World){x+24+sway,y,80+sway/2},(World){x+1,y,80},COL(CANDY,5));
    if (depth < 400) face((World){x+1,y,88},(World){x+24+sway,y,87+sway/2},(World){x+24+sway,y,84+sway/2},(World){x+1,y,85},COL(BONE,7));
}

static void life_laundry(int x0, int x1, int y, int depth)
{
    if (depth < NEAR_Z+10 || depth > 520) return;
    facade(x0-1,x0+1,y,0,40,COL(WOOD,2));
    facade(x1-1,x1+1,y,0,40,COL(WOOD,2));
    facade(x0,x1,y,38,39,COL(STONE,6));
    static const uint8_t cloth[] = {COL(BONE,7), COL(SKY,5), COL(PASTEL_PINK,5), COL(MINT,5), COL(CANDY,6)};
    int rain = hoof_life_weather() == HOOF_WEATHER_RAIN;   /* taken in when it rains */
    for (int i = 0; !rain && i < 5; ++i) {
        int cx = x0 + 10 + i * (x1 - x0 - 20) / 4, sway = hoof_life_sway(cx, y + i * 16);
        face((World){cx-6,y,38},(World){cx+6,y,38},(World){cx+6+sway,y,24+(i&1)*4},(World){cx-6+sway,y,24+(i&1)*4},cloth[i]);
    }
}

/* Rain leaves puddles on the paving and the road (cells picked by the
 * town's hash), and they shimmer. */
static void life_puddles(int row, int west, int east)
{
    WINDOW_ORIGIN;
    int wy = row*CELL, depth = camera_y-wy-CELL/2;
#ifdef DOOMO_PLATFORM_GBA
    enum { PUDDLE_FAR = 320 };
#else
    enum { PUDDLE_FAR = 420 };
#endif
    if (depth < NEAR_Z+20 || depth > PUDDLE_FAR || row < wr || row >= wr+WIN_H) return;
    for (int col = max(west,wc); col <= east && col < wc+WIN_W; ++col) {
        /* A cheap pick first (one cell in eight, no division), then the paving check. */
        if ((col * 3 + row * 5) & 7) continue;
        char t = TILE(row,col);
        if (t != '=' && t != 'r' && t != ':') continue;
        uint32_t h = hoof_town_hash(row, col);
        int px = col*CELL + 14 + (int)(h & 31u), py = wy + 18 + (int)((h >> 5) & 15u), w = 12 + (int)((h >> 9) & 7u);
        World pool[] = {{px-w,py,1},{px-w/2,py-5,1},{px+w/2,py-6,1},{px+w,py,1},{px+w/2,py+5,1},{px-w/2,py+4,1}};
        ON_GROUND(px, py, world_polygon(pool,6,park_glass_ink(COL(SKY,4))));
        if (depth < 260 && ((hoof_life_tick >> 2) + (unsigned)col) & 1) horizontal(px-w/2,py-1,px,py+1,1,COL(SKY,6));
    }
}

/* Worn verges: where the town's grass meets paving, a ragged strip of
 * trodden earth and paler grass crosses the cell edge, so the materials do
 * not meet in a ruled line. Near cells only; the town's hash picks them. */
static void life_verges(int row, int west, int east)
{
    WINDOW_ORIGIN;
    int wy = row*CELL, depth = camera_y-wy-CELL;
    if (depth < NEAR_Z+10 || depth > 300 || row <= wr || row >= wr+WIN_H-1) return;
    for (int col = max(west,wc+1); col <= east && col < wc+WIN_W-1; ++col) {
        if (TILE(row,col) != '.') continue;
        char n = TILE(row-1,col), s = TILE(row+1,col);
        int up = n == '=' || n == ':', down = s == '=' || s == ':';
        if (!up && !down) continue;
        uint32_t h = hoof_town_hash(col*5+1, row);
        if (h & 1u) continue;
        int x = col*CELL + 8 + (int)(h >> 3 & 15u), len = 22 + (int)(h >> 8 & 15u);
        int y = up ? wy : wy + CELL, bite = 4 + (int)(h >> 12 & 3u);
        World v[] = {{x,y-2,0},{x+len/3,y-bite,0},{x+len,y-3,0},{x+len+4,y+2,0},{x+len/2,y+bite+2,0},{x+2,y+3,0}};
        ON_GROUND(x+len/2, y, world_polygon(v,6,(h >> 14 & 1u) ? COL(PEACH,4) : COL(GRASS,5)));
    }
}

/* Per frame: the weather and whether the lens looks over the town. */
static struct { uint8_t rain, town; } life_view;
static void town_life_frame(void)
{
    life_view.rain = hoof_life_weather() == HOOF_WEATHER_RAIN;
    life_view.town = hoof_town_district(camera_x, camera_y - CELL) > HOOF_DISTRICT_PARK;
}

/* Rounded corners (town.h's hoof_town_corners): a quarter-round fillet
 * of grass over a path's outer corner, or of the path into grass at an
 * inner corner, so paths bend instead of turning on the cell grid. Three
 * triangles fanned from the cell corner; near cells only. */
static void life_corner(int cx, int cy, int sx, int sy, uint8_t ink)
{
    enum { R = HOOF_CORNER_R };
    World c = {cx, cy, 0}, a = {cx + sx*R, cy, 0}, b = {cx, cy + sy*R, 0};
    World m1 = {cx + sx*R - sx*R/2, cy + sy*R - sy*(R*111/128), 0};   /* 30 degrees round */
    World m2 = {cx + sx*R - sx*(R*111/128), cy + sy*R - sy*R/2, 0};   /* 60 degrees */
    triangle(c,a,m1,ink);
    triangle(c,m1,m2,ink);
    triangle(c,m2,b,ink);
}

static void life_corners(int row, int west, int east)
{
    WINDOW_ORIGIN;
    int wy = row*CELL, depth = camera_y-wy-CELL;
    if (depth < NEAR_Z || depth > LIFE_CORNER_FAR || row < wr || row >= wr+WIN_H) return;
    /* The window's corners, worked out once per window (the tile reads
     * are the cost, not the fillets). */
    static uint8_t corner_mask[WIN_H][WIN_W];
    static char corner_fill[WIN_H][WIN_W];
    static int corner_c = -1, corner_r = -1;
    if (corner_c != wc || corner_r != wr) {
        corner_c = wc; corner_r = wr;
        for (int r = 0; r < WIN_H; ++r) for (int c = 0; c < WIN_W; ++c)
            corner_mask[r][c] = (uint8_t)hoof_town_corners(wc + c, wr + r, &corner_fill[r][c]);
    }
    for (int col = max(west,wc); col <= east && col < wc+WIN_W; ++col) {
        unsigned mask = corner_mask[row-wr][col-wc];
        char fill = corner_fill[row-wr][col-wc];
        if (!mask) continue;
        uint8_t ink = fill == '.' ? (((wy >> 5) & 1) ? COL(GRASS,5) : COL(GRASS,4)) : terrain_paint(fill);
        for (int k = 0; k < 4; ++k) {
            if (!(mask >> k & 1u)) continue;
            int cx = col*CELL + (k == 1 || k == 2 ? CELL : 0), cy = wy + (k >= 2 ? CELL : 0);
            int sx = k == 1 || k == 2 ? -1 : 1, sy = k >= 2 ? -1 : 1;
            ON_GROUND(cx, cy, life_corner(cx, cy, sx, sy, ink));
        }
    }
}

static void town_life_row(int row, int west, int east)
{
    WINDOW_ORIGIN;
    if (LIFE_CORNER_FAR && life_view.town) life_corners(row,west,east);
#ifndef DOOMO_PLATFORM_GBA
    /* The GBA's town frames have no room left with the terrain's hills. */
    if (life_view.town) life_verges(row,west,east);
#else
    (void)life_verges;
#endif
    if (life_view.rain) life_puddles(row,west,east);
    if (row == 28 && wr <= 28 && wr + WIN_H > 28 && wc < 24) {      /* moored at the ferry landing and the slip */
        life_boat(17*CELL+16, 28*CELL+30, camera_y-28*CELL-30);
        life_boat(19*CELL+48, 27*CELL+40, camera_y-27*CELL-40);
        life_boat(5*CELL+44, 28*CELL+20, camera_y-28*CELL-20);
    }
    if (row == 5 && wc <= 30 && wc + WIN_W > 30 && wr <= 5)        /* the town flag in Clock Square */
        ON_GROUND(30*CELL+20, 5*CELL+30, life_flag(30*CELL+20, 5*CELL+30, camera_y-5*CELL-30));
    if (row == 30 && wc < 8 && wr <= 30 && wr + WIN_H > 30)        /* the laundry line by the slip */
        ON_GROUND(2*CELL+40, 30*CELL+40, life_laundry(1*CELL+40, 3*CELL+40, 30*CELL+40, camera_y-30*CELL-40));
}

static void town_row(int row, int last, int west, int east)
{
    deck_rails(row,west,east);
    town_life_row(row,west,east);
    /* Sorted by row: this row's items, and on the last row every kit
     * behind it too (min(row of the kit, last)). */
    int r = row - win_r;
    unsigned i = town_first[r < 0 ? 0 : r > WIN_H ? WIN_H : r];
    while (i < town_count && town_rows[i] < row) ++i;
    for (; i < town_count && (row == last || town_rows[i] == row); ++i) {
        if (town_items[i] < 128) {
            if (min(town_rows[i],last) == row) kit_building(hoof_town_kit(town_items[i]));
        } else if (town_rows[i] == row) town_prop(hoof_town_prop(town_items[i]-128));
    }
}

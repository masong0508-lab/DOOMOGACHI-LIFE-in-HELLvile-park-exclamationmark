/* Cast-iron lanterns and oak seats along the two verges of the main avenue.
 * Each verge shares one depth, so its fixtures can be merged with the moving
 * figures in the object pass. The ground pass paints only the paving. */
typedef struct {
    int16_t x;
    int8_t bench_side; /* adjacent bench centre, in world units; 0 = lamp only */
} AvenueLamp;

static const AvenueLamp north_lamps[] = {{323,43}, {559,0}, {687,-43}, {877,43}, {1160,-43}, {1342,0}};
static const AvenueLamp south_lamps[] = {{424,0}, {798,0}, {1036,0}};
enum { NORTH_VERGE = 13 * CELL - 4, SOUTH_VERGE = 14 * CELL + 4 };

static int park_fixture_row_y(int row)
{
    if (row == NORTH_VERGE / CELL) return NORTH_VERGE;
    if (row == SOUTH_VERGE / CELL) return SOUTH_VERGE;
    return -1;
}

/* On the flat avenue a chamfered patch of lamplight projects as three
 * trapezoids. Clip the last section at the camera plane in world space
 * before projection, so the light stays fixed as a pedestrian passes. */
static void lamp_pool(int x, int y, int width, int length, uint8_t color)
{
    int limit = camera_y - NEAR_Z;
    int ys[] = {y-length, y-length/2, y+length/2, y+length};
    int widths[] = {width/2, width, width, width/2};
    Point p[8];
    int count = 0;
    for (int i = 0; i < 4; ++i) {
        int wy = ys[i], w = widths[i];
        if (wy >= limit) {
            if (i == 0) return;
            w = widths[i-1] + (w-widths[i-1]) * (limit-ys[i-1]) / (wy-ys[i-1]);
            wy = limit;
        }
        p[count++] = project(x-w,wy,1);
        p[8-count] = project(x+w,wy,1);
        if (wy == limit) break;
    }
    for (int i = 0; i < count; ++i) p[count+i] = p[8-count+i];
    polygon(p,2*count,color);
}

static void park_avenue_ground(void)
{
    if (!park_is_evening()) return;
    for (int side = 0; side < 2; ++side) {
        int y = side ? SOUTH_VERGE-19 : NORTH_VERGE+19;
        int depth = camera_y-y;
        if (depth+15 < NEAR_Z || depth > 460) continue;
        const AvenueLamp *lamps = side ? south_lamps : north_lamps;
        int count = side ? (int)(sizeof south_lamps/sizeof *lamps) : (int)(sizeof north_lamps/sizeof *lamps);
        for (int i = 0; i < count; ++i) {
            int x = lamps[i].x;
            if (x+32 < camera_x-depth || x-32 > camera_x+depth) continue;
            lamp_pool(x,y,28,14,COL(BONE,4));
            if (depth < 300) lamp_pool(x,y,15,8,COL(BONE,5));
        }
    }
}

static void avenue_bench(int x, int y, int depth)
{
    /* Slim iron frames leave daylight between the back and the seat. */
    for (int foot = -14; foot <= 14; foot += 28) {
        facade(x+foot-2,x+foot+2,y+2,0,10,COL(MINT,1));
        facade(x+foot-1,x+foot+1,y-4,7,21,COL(MINT,2));
    }
    facade(x-20,x+20,y-4,13,20,COL(WOOD,4));
    horizontal(x-20,y-6,x+20,y-4,20,COL(WOOD,6));
    horizontal(x-21,y-4,x+21,y+5,9,COL(WOOD,5));
    facade(x-21,x+21,y+5,7,9,COL(WOOD,3));
    if (depth < 230) facade(x-20,x+20,y-4,16,17,COL(WOOD,2));
}

static void avenue_lantern(int x, int y, int depth)
{
    int dusk = park_is_evening();
    /* The GBA can resolve the glass housing farther away than its frame.
     * Keep the two-tone glass and silhouette together at every distance. */
    facade(x-2,x+2,y,1,38,COL(MINT,1));
    if (depth < 320) {
        box(x-4,x+4,y-3,y+3,0,5,COL(MINT,4),COL(MINT,2),COL(MINT,1));
        facade(x-3,x+3,y,31,34,COL(MINT,3));
    }
    World left = {x-7,y,51}, bottom_left = {x-4,y,38};
    World peak = {x,y+4,51}, foot = {x,y+2,38};
    World right = {x+7,y,51}, bottom_right = {x+4,y,38};
    face(left,peak,foot,bottom_left,dusk ? PARK_GLASS+6 : COL(SKY,7));
    face(peak,right,bottom_right,foot,dusk ? PARK_GLASS+4 : COL(SKY,5));
    triangle((World){x-9,y,52},(World){x,y,59},(World){x+9,y,52},COL(MINT,1));
    facade(x-9,x+9,y+4,50,52,COL(MINT,2));
    if (depth < 300) {
        facade(x-1,x+1,y+4,38,51,COL(MINT,2));
        facade(x-4,x+4,y+2,36,38,COL(MINT,2));
    }
}

static void park_avenue_fixtures(int row)
{
    int y = park_fixture_row_y(row);
    if (y < 0) return;
    int south = y == SOUTH_VERGE, depth = camera_y-y;
    if (depth+6 < NEAR_Z || depth > 520) return;
    /* Project the player back onto this verge. Skip only foreground
     * fixtures that would cover the resident, including an offset lens.
     * Keep this in world units scaled by the arm to avoid per-prop division. */
    int arm = camera_y-walker_y, shoulder = camera_x-walker_x;
    int sight = camera_x*arm - shoulder*depth;
    int margin = depth*arm*10/FOCAL;
    const AvenueLamp *lamps = south ? south_lamps : north_lamps;
    int count = south ? (int)(sizeof south_lamps/sizeof *lamps) : (int)(sizeof north_lamps/sizeof *lamps);
    for (int i = 0; i < count; ++i) {
        int x = lamps[i].x, seat = x+lamps[i].bench_side;
        int across = x*arm-sight;
        if (x+10 >= camera_x-depth && x-10 <= camera_x+depth &&
            (depth >= arm || across < -9*arm-margin || across > 9*arm+margin))
            avenue_lantern(x,y,depth);
        across = seat*arm-sight;
        if (depth < arm && across >= -21*arm-margin && across <= 21*arm+margin) continue;
        if (lamps[i].bench_side && depth < 370 && seat+21 >= camera_x-depth && seat-21 <= camera_x+depth)
            avenue_bench(seat,y,depth);
    }
}

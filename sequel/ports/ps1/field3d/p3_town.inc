/* The town around the park (docs/sequel/OPEN_WORLD.md): included by
 * p3_world.c after its helpers.
 *
 * Far ground: every town district as 4x3-cell blocks, one quad each,
 * built with the park (static) and moved onto a new landform in place.
 * Near ground, water, decks, hedges, trees, the kit and the props live in
 * district slots: P3_TOWN_SLOTS regions after the park's tables, each
 * rebuilt for the district it holds a step a frame. A slot that is still
 * building is hidden; its district shows the far ground. A full slot sets
 * p3_town_full (the host test fails on it) and keeps what fitted. */

enum { TB_W = 4, TB_H = 3, TBX = HOOF_CHUNK_W / TB_W, TBY = HOOF_CHUNK_H / TB_H,
       TOWN_LOD = 480, TOWN_NEAR = 1600 };
DOOMO_STATIC_ASSERT(HOOF_CHUNK_W % TB_W == 0 && HOOF_CHUNK_H % TB_H == 0, town_blocks_tile_a_district);

typedef struct {
    int8_t district;            /* -1: empty */
    uint8_t live, step;         /* live: built and shown; step: the next build step */
    uint16_t sub;               /* progress inside a step */
} TownSlot;
static TownSlot town_slot[P3_TOWN_SLOTS];
static int town_warm = 1;   /* the next frame builds the nearest slots whole */
static unsigned town_block_obj0[HOOF_DISTRICTS], town_block_obj1[HOOF_DISTRICTS];   /* the distant town's blocks */
static unsigned town_far_obj0, town_far_v0;   /* the far ground: 36 objects a district (park skipped) */
static unsigned town_gen;                    /* the landform the town was built for */
int p3_town_full;

static char ttile(int c, int r) { return hoof_town_tile(c, r); }
/* Far blocks are built district by district (park skipped), rows then columns. */
static int town_far_index(int bx, int by)
{
    int dc = bx / TBX, dr = by / TBY, d = dr * HOOF_TOWN_COLS + dc;
    return (d - 1) * TBX * TBY + (by - dr * TBY) * TBX + (bx - dc * TBX);
}
static int town_ground(int x, int y) { return hoof_slice_ground(x, y) + hoof_town_lake_depth(x, y); }
static int is_town_lake(char t) { return t == '~'; }

static uint8_t town_tile_paint(char t)
{
    switch (t) {
    case 'r': return RAMP(STONE,3);
    case '=': case 'B': return RAMP(PEACH,6);
    case ':': return RAMP(STONE,5);
    case ',': case '~': return RAMP(PEACH,5);
    case 'w': return RAMP(WOOD,5);
    case '#': return RAMP(GRASS,4);
    default: return RAMP(BONE,7);
    }
}
static int town_tile_tex(char t)
{
    switch (t) {
    case 'r': return P3T_GRAVEL;
    case '=': case 'B': return P3T_PAVE;
    case ':': return P3T_GRAVEL;
    case ',': case '~': return P3T_SAND;
    case 'w': return P3T_WOOD;
    default: return P3T_GRASS;
    }
}

/* The ground's normal on the town's slopes, quantised (with the colour
 * pairs, town_quantise) so a landform adds few pairs. */
static void town_normal(int x, int y, int n[3])
{
    n[0] = (town_ground(x - 8, y) - town_ground(x + 8, y)) * 256;
    n[1] = -(town_ground(x, y - 8) - town_ground(x, y + 8)) * 256;
    n[2] = 16 * 256;
    normalize(n);
    for (int k = 0; k < 3; ++k) n[k] = (n[k] + 32) & ~63;
}

/* ---- Far ground ------------------------------------------------------------ */
static void town_far_block(int bx, int by, int build)
{
    int x0 = bx * TB_W * CELL, y0 = by * TB_H * CELL, x1 = x0 + TB_W * CELL, y1 = y0 + TB_H * CELL;
    int c0 = bx * TB_W, r0 = by * TB_H;
    /* The block's main paint: its most common tile. */
    int count[8] = {0};
    static const char kinds[8] = {'.', '=', ':', ',', '~', 'r', 'w', '#'};
    for (int r = r0; r < r0 + TB_H; ++r) for (int c = c0; c < c0 + TB_W; ++c) {
        char t = ttile(c, r);
        if (t == 'T') t = '.';
        if (t == 'B') t = '=';
        for (int k = 0; k < 8; ++k) if (kinds[k] == t) { ++count[k]; break; }
    }
    int best = 0;
    for (int k = 1; k < 8; ++k) if (count[k] > count[best]) best = k;
    char t = kinds[best];
    int z[4], xs[4] = {x0, x1, x1, x0}, ys[4] = {y0, y0, y1, y1};
    for (int k = 0; k < 4; ++k) z[k] = t == '~' ? HOOF_LAKE_SURFACE : town_ground(xs[k], ys[k]);
    int up[3] = {0, 0, 4096};
    town_quantise = 1;
    if (build) {
        begin_object(O_CELL, L_GROUND);
        material(town_tile_tex(t), t == '~' ? RAMP(SKY,4) : town_tile_paint(t), 64);
        int idx[4];
        for (int k = 0; k < 4; ++k) {
            int n[3];
            town_normal(xs[k], ys[k], n);
            idx[k] = vtx(xs[k], ys[k], z[k], t == '~' ? up : n, 230);
        }
        int uv[4][2] = {{0, 0}, {255, 0}, {255, 191}, {0, 191}};
        emit(idx, 4, uv, P3F_TWO);
        end_object();
    } else {
        /* A new landform: the same vertices move and relight (the box too). */
        unsigned i = town_far_obj0 + (unsigned)(town_far_index(bx, by));
        P3Object *o = &p3_obj[i];
        material(town_tile_tex(t), t == '~' ? RAMP(SKY,4) : town_tile_paint(t), 64);
        o->z1 = -32768;
        for (int k = 0; k < 4; ++k) {
            P3Vtx *v = &p3_vtx[o->v0 + k];
            int n[3];
            uint8_t c[2][3];
            town_normal(xs[k], ys[k], n);
            light(t == '~' ? up : n, 230, c);
            v->z = (int16_t)z[k];
            v->col = (uint16_t)colour_pair(c);
            if (v->z > o->z1) o->z1 = v->z;
        }
    }
    town_quantise = 0;
}

/* ---- Slots ----------------------------------------------------------------- */
static unsigned slot_v0(int s) { return town_park_v + (unsigned)s * P3_SLOT_V; }
static unsigned slot_p0(int s) { return town_park_p + (unsigned)s * P3_SLOT_P; }
static unsigned slot_o0(int s) { return town_park_o + (unsigned)s * P3_SLOT_O; }

/* The light left on a cell corner: the lawn's slow tint, darker beside
 * walls, under hedges and round trees (a quarter-step scale keeps the
 * colour pairs few). */
static int town_ground_ao(int c, int r)
{
    int ao = 244 * tint_noise(c * CELL, r * CELL) >> 8;
    for (int k = 0; k < 4; ++k) {
        char t = ttile(c - (k & 1), r - (k >> 1));
        ao -= t == 'B' ? 30 : t == '#' ? 20 : t == 'T' ? 12 : 0;
    }
    return ao < 150 ? 150 : ao & ~3;
}
/* A building's shadow on its street and side, swept from the sun, with a
 * soft far edge: five polygons. */
static void town_shadow(int x0, int x1, int y0, int y1, int h)
{
    begin_object(O_GROUND, L_SHADOW);
    p3_obj[cur_obj].near_max8 = TOWN_LOD / 8;
    raw_mode = 2; cur_skin = skin_for(P3T_NONE, 0); textured = 0;
    int dx = h * 46 / 100, dy = -h * 40 / 100, up[3] = {0, 0, 4096};
    enum { S = 14 };
    /* 0..3 the dark part (front left, front right, swept right corners),
     * 4..8 its clear rim along the open sides. */
    const int at[9][2] = {{x0, y1 + 5}, {x1 + 3, y1 + 5}, {x1 + dx, y1 + dy}, {x1 + dx, y0 + dy},
                          {x0 - 5, y1 + 5 + S}, {x1 + 8, y1 + 5 + S}, {x1 + dx + S, y1 + dy + 6}, {x1 + dx + S, y0 + dy},
                          {x1, y0 + dy}};
    int v[9], uv[4][2] = {{0}};
    for (int k = 0; k < 9; ++k) {
        int dark = k < 4 || k == 8;
        raw_c[0] = dark ? 66 : 0; raw_c[1] = dark ? 62 : 0; raw_c[2] = dark ? 46 : 0;
        v[k] = vtx(at[k][0], at[k][1], town_ground(at[k][0], at[k][1]), up, 256);
    }
    int side[4] = {v[1], v[2], v[3], v[8]}, front[4] = {v[0], v[4], v[5], v[1]};
    int corner[4] = {v[1], v[5], v[6], v[2]}, edge[4] = {v[2], v[6], v[7], v[3]};
    emit(side, 4, uv, P3F_TWO); emit(front, 4, uv, P3F_TWO);
    emit(corner, 4, uv, P3F_TWO); emit(edge, 4, uv, P3F_TWO);
    raw_mode = 0;
    end_object();
}

static void town_block_ground(int bx, int by)
{
    int c0 = bx * TB_W, r0 = by * TB_H;
    begin_object(O_CELL, L_GROUND);
    p3_obj[cur_obj].near_max8 = TOWN_LOD / 8;
    material(P3T_GRASS, RAMP(BONE,7), 64);
    int grid[TB_H + 1][TB_W + 1];
    for (int j = 0; j <= TB_H; ++j) for (int i = 0; i <= TB_W; ++i) {
        int x = (c0 + i) * CELL, y = (r0 + j) * CELL, n[3];
        town_normal(x, y, n);
        grid[j][i] = vtx(x, y, town_ground(x, y), n, town_ground_ao(c0 + i, r0 + j));
    }
    int count[8] = {0}, best = 0, gaps = 0;
    static const char kinds[8] = {'.', '=', ':', ',', '~', 'r', 'w', '#'};
    for (int j = 0; j < TB_H; ++j) for (int i = 0; i < TB_W; ++i) {
        char t = ttile(c0 + i, r0 + j);
        if (t == 'w' || t == ' ') { ++gaps; continue; }   /* decks are drawn on their posts */
        cur_skin = skin_for(town_tile_tex(t), town_tile_paint(t));
        int idx[4] = {grid[j][i], grid[j][i+1], grid[j+1][i+1], grid[j+1][i]};
        int uv[4][2] = {{0, 0}, {64, 0}, {64, 64}, {0, 64}};
        emit(idx, 4, uv, 0);
        char k = t == 'T' ? '.' : t == 'B' ? '=' : t;
        for (int q = 0; q < 8; ++q) if (kinds[q] == k) { ++count[q]; break; }
    }
    /* Past 300 units one quad in the block's main paint (as the park's
     * cells); it owns the last four vertices. */
    if (!gaps) {
        for (int q = 1; q < 8; ++q) if (count[q] > count[best]) best = q;
        cur_skin = skin_for(town_tile_tex(kinds[best]), town_tile_paint(kinds[best]));
        int idx[4];
        const int corner[4][2] = {{0, 0}, {0, TB_W}, {TB_H, TB_W}, {TB_H, 0}};
        for (int k = 0; k < 4; ++k) {
            idx[k] = (int)p3_vtx_n;
            if (p3_vtx_n < lim_v) p3_vtx[p3_vtx_n++] = p3_vtx[grid[corner[k][0]][corner[k][1]]];
        }
        int uv[4][2] = {{0, 0}, {255, 0}, {255, 191}, {0, 191}};
        emit(idx, 4, uv, 0);
        p3_obj[cur_obj].coarse = 300 / 8;
    }
    end_object();
    /* Rounded corners (town.h's hoof_town_corners): a quarter-round of
     * the neighbouring ground over each turning cell corner, two
     * triangles to a corner, shown nearer than 400 units. */
    {
        int made = 0, up[3] = {0, 0, 4096};
        for (int j = 0; j < TB_H; ++j) for (int i = 0; i < TB_W; ++i) {
            char fill;
            int c = c0 + i, r = r0 + j;
            unsigned mask = hoof_town_corners(c, r, &fill);
            if (!mask) continue;
            if (!made) {
                begin_object(O_GROUND, L_FLAT);
                p3_obj[cur_obj].near_max8 = 400 / 8;
                made = 1;
            }
            material(town_tile_tex(fill), town_tile_paint(fill), 64);
            for (int k = 0; k < 4; ++k) {
                if (!(mask >> k & 1u)) continue;
                int cx = c * CELL + (k == 1 || k == 2 ? CELL : 0), cy = r * CELL + (k >= 2 ? CELL : 0);
                int sx = k == 1 || k == 2 ? -1 : 1, sy = k >= 2 ? -1 : 1, R = HOOF_CORNER_R;
                int ax = cx + sx * R, by = cy + sy * R, mx = cx + sx * 7, my = cy + sy * 7;
                P3 corner = {cx, cy, town_ground(cx, cy) + 1}, a = {ax, cy, town_ground(ax, cy) + 1};
                P3 m = {mx, my, town_ground(mx, my) + 1}, b = {cx, by, town_ground(cx, by) + 1};
                int idx[4] = {vtx(corner.x, corner.y, corner.z, up, 236), vtx(a.x, a.y, a.z, up, 236),
                              vtx(m.x, m.y, m.z, up, 236), vtx(b.x, b.y, b.z, up, 236)};
                int t1[3] = {idx[0], idx[1], idx[2]}, t2[3] = {idx[0], idx[2], idx[3]};
                int uv[3][2] = {{0, 0}, {24, 0}, {7, 7}}, uv2[3][2] = {{0, 0}, {7, 7}, {0, 24}};
                emit(t1, 3, uv, P3F_TWO);
                emit(t2, 3, uv2, P3F_TWO);
            }
        }
        if (made) end_object();
    }
    /* Water over the block's lake cells: one quad per run in a row. */
    int any = 0;
    for (int j = 0; j < TB_H && !any; ++j) for (int i = 0; i < TB_W; ++i) if (is_town_lake(ttile(c0 + i, r0 + j))) any = 1;
    if (!any) return;
    begin_object(O_GROUND, L_WATER);
    p3_obj[cur_obj].near_max8 = TOWN_LOD / 8;
    material(P3T_NONE, RAMP(SKY,4), 48);
    raw_mode = 1;
    raw_c[0] = 34; raw_c[1] = 86; raw_c[2] = 128;
    int up[3] = {0, 0, 4096};
    for (int j = 0; j < TB_H; ++j) for (int i = 0; i < TB_W;) {
        if (!is_town_lake(ttile(c0 + i, r0 + j)) && ttile(c0 + i, r0 + j) != 'w') { ++i; continue; }
        int e = i;
        while (e + 1 < TB_W && (is_town_lake(ttile(c0 + e + 1, r0 + j)) || ttile(c0 + e + 1, r0 + j) == 'w')) ++e;
        int x0 = (c0 + i) * CELL, x1 = (c0 + e + 1) * CELL, y0 = (r0 + j) * CELL, y1 = y0 + CELL;
        int idx[4] = {vtx(x0, y0, HOOF_LAKE_SURFACE + 2, up, 256), vtx(x1, y0, HOOF_LAKE_SURFACE + 2, up, 256),
                      vtx(x1, y1, HOOF_LAKE_SURFACE + 2, up, 256), vtx(x0, y1, HOOF_LAKE_SURFACE + 2, up, 256)};
        int uv[4][2] = {{0}};
        emit(idx, 4, uv, P3F_TWO);
        i = e + 1;
    }
    raw_mode = 0;
    end_object();
}

/* Decks: planks a little above the water, rails on open sides. */
static void town_decks(int c0, int r0, int c1, int r1)
{
    for (int r = r0; r < r1; ++r) for (int c = c0; c < c1;) {
        if (ttile(c, r) != 'w') { ++c; continue; }
        int e = c;
        while (e + 1 < c1 && ttile(e + 1, r) == 'w') ++e;
        int x0 = c * CELL, x1 = (e + 1) * CELL, y0 = r * CELL, y1 = y0 + CELL;
        begin_object(O_GROUND, L_FLAT);
        material(P3T_WOOD, RAMP(WOOD,5), 32);
        int up[3] = {0, 0, 4096};
        P3 p[4] = {{x0, y0, 2}, {x1, y0, 2}, {x1, y1, 2}, {x0, y1, 2}};
        poly(p, 4, up, 256, P3F_TWO);
        material(P3T_WOOD, RAMP(WOOD,3), 24);
        if (is_town_lake(ttile(c - 1, r))) box(x0, x0 + 3, y0, y1, 2, 14);
        if (is_town_lake(ttile(e + 1, r))) box(x1 - 3, x1, y0, y1, 2, 14);
        end_object();
        c = e + 1;
    }
}

/* Hedges round the districts (runs within one four-unit step of ground,
 * standing on the lowest), a tree every fourth cell; tree cells. */
static void town_hedge(int west, int east, int row, int z)
{
    int l = west*CELL + 2, r = (east+1)*CELL - 2, back = row*CELL + 3, front = back + CELL - 6;
    begin_object(O_TREE, L_OBJ);
    MAXE = 150;
    material(P3T_LEAF, RAMP(GRASS,3), 32);
    base_z = z;
    quad_n((P3){l,front-3,z}, (P3){r,front-3,z}, (P3){r,front-3,z+9}, (P3){l,front-3,z+9}, 0, 1, 0);
    quad_n((P3){l,back+3,z}, (P3){l,front-3,z}, (P3){l,front-3,z+9}, (P3){l,back+3,z+9}, -1, 0, 0);
    quad_n((P3){r,back+3,z}, (P3){r,front-3,z}, (P3){r,front-3,z+9}, (P3){r,back+3,z+9}, 1, 0, 0);
    base_z = -1000;
    material(P3T_LEAF, RAMP(GRASS,4), 32);
    quad_n((P3){l,front-3,z+9}, (P3){r,front-3,z+9}, (P3){r,front-9,z+15}, (P3){l,front-9,z+15}, 0, 2896, 2896);
    quad_n((P3){l,back+9,z+15}, (P3){r,back+9,z+15}, (P3){r,front-9,z+15}, (P3){l,front-9,z+15}, 0, 0, 1);
    MAXE = 96;
    end_object();
}
static void town_greenery(int c0, int r0, int c1, int r1)
{
    for (int r = r0; r < r1; ++r) for (int c = c0; c < c1;) {
        char t = ttile(c, r);
        if (t == 'T') {
            int x = c*CELL + CELL/2, y = r*CELL + CELL/2;
            tree(x, y, town_ground(x, y), (c + r*3) & 3);
            ++c;
            continue;
        }
        if (t != '#') { ++c; continue; }
        int e = c, lo = hoof_slice_ground(c*CELL, r*CELL), hi = lo;
        int g = hoof_slice_ground((c+1)*CELL - 1, (r+1)*CELL - 1);
        if (g < lo) lo = g;
        if (g > hi) hi = g;
        while (e + 1 < c1 && ttile(e + 1, r) == '#') {
            int g0 = hoof_slice_ground((e+1)*CELL, r*CELL), g1 = hoof_slice_ground((e+2)*CELL - 1, (r+1)*CELL - 1);
            int nlo = lo < g0 ? lo : g0, nhi = hi > g0 ? hi : g0;
            if (g1 < nlo) nlo = g1;
            if (g1 > nhi) nhi = g1;
            if (nhi - nlo > 4) break;
            lo = nlo; hi = nhi; ++e;
        }
        town_hedge(c, e, r, lo);
        for (int k = c; k <= e; ++k)
            if ((k + r) % 4 == 0) {
                int x = k*CELL + CELL/2, y = r*CELL + CELL/2;
                instance(tree_farm[(k + r*3) & 3], x, y, hoof_slice_ground(x, y), O_TREE_FAR, L_OBJ);
            }
        c = e + 1;
    }
}

/* ---- The building kit (town.h, docs/ROOFS.md) -------------------------------- */
static const struct { int tex; uint8_t front, trim; } town_walls[5] = {
    {P3T_PLASTER, RAMP(BONE,6),  RAMP(WOOD,3)},
    {P3T_STONE,   RAMP(FLESH,4), RAMP(BONE,7)},
    {P3T_STONE,   RAMP(STONE,5), RAMP(BONE,6)},
    {P3T_WOOD,    RAMP(WOOD,5),  RAMP(BONE,7)},
    {P3T_PLASTER, RAMP(MINT,6),  RAMP(BONE,7)},
};
static const uint8_t town_roofs[3] = {RAMP(PASTEL_PINK,3), RAMP(STEEL,3), RAMP(MINT,2)};

/* A ridge running north-south: slopes east and west, gables north and south. */
static void gable_y(int x0, int x1, int y0, int y1, int eave, int ridge, int over)
{
    int xm = (x0 + x1) / 2, rise = ridge - eave, run = (x1 - x0) / 2 + over;
    int k = isqrt(rise*rise + run*run);
    int ze = eave - rise * over * 2 / (x1 - x0);
    quad_n((P3){xm,y0-over,ridge}, (P3){xm,y1+over,ridge}, (P3){x1+over,y1+over,ze}, (P3){x1+over,y0-over,ze},
           rise * 4096 / k, 0, run * 4096 / k);
    quad_n((P3){xm,y0-over,ridge}, (P3){xm,y1+over,ridge}, (P3){x0-over,y1+over,ze}, (P3){x0-over,y0-over,ze},
           -rise * 4096 / k, 0, run * 4096 / k);
}
static void gable_ends_y(int x0, int x1, int y0, int y1, int eave, int ridge)
{
    int xm = (x0 + x1) / 2;
    int s[3] = {0, 4096, 0}, nn[3] = {0, -4096, 0};
    P3 a[3] = {{x0,y1,eave}, {x1,y1,eave}, {xm,y1,ridge}}, b[3] = {{x0,y0,eave}, {x1,y0,eave}, {xm,y0,ridge}};
    poly(a, 3, s, 256, 0); poly(b, 3, nn, 256, 0);
}
/* A window on a face of normal (0, dir, 0): a pane in its frame's paint
 * round lit glass, one quad (the slots' budget). */
static void town_window(int x0, int x1, int y, int z0, int z1, int dir, uint8_t trim)
{
    (void)trim;
    int n[3] = {0, dir * 4096, 0};
    material(P3T_GLASS, RAMP(BONE,7), 32);
    cur_emit = 256;
    near_bias = P3F_NEAR;
    int l = dir > 0 ? x0 : x1, r = dir > 0 ? x1 : x0;   /* one whole sash */
    int idx[4] = {vtx(l, y+2*dir, z0, n, 256), vtx(r, y+2*dir, z0, n, 256), vtx(r, y+2*dir, z1, n, 256), vtx(l, y+2*dir, z1, n, 256)};
    int uv[4][2] = {{0, 63}, {63, 63}, {63, 0}, {0, 0}};
    set_normal(n);
    emit(idx, 4, uv, 0);
    have_n = 0;
    cur_emit = 0;
    near_bias = 0;
}
static void town_kit(const HoofKit *k)
{
    int x0, x1, y0, y1;
    hoof_kit_box(k, &x0, &x1, &y0, &y1);
    int eave = hoof_kit_eave(k), rise = hoof_kit_rise(k), top = eave + rise, e = HOOF_KIT_EAVE;
    int dir = k->north ? -1 : 1, street = k->north ? y0 : y1;
    int tower = k->style == HOOF_KIT_TOWER, wall = k->wall < 5 ? k->wall : 0;
    if (ttile(k->col - 1, k->row + k->d - 1) == 'B') x0 -= HOOF_KIT_INSET;
    if (ttile(k->col + k->w, k->row + k->d - 1) == 'B') x1 += HOOF_KIT_INSET;
    town_shadow(x0, x1, y0, y1, eave + rise / 2);
    begin_object(O_MARKET, L_OBJ);   /* hidden between the lens and the walker, like the park's */
    MAXE = 192;
    material(P3T_STONE, RAMP(STONE,4), 64);
    box(x0 - 2, x1 + 2, y0 - 2, y1 + 2, 0, 8);
    material(town_walls[wall].tex, town_walls[wall].front, 64);
    base_z = 0;
    box(x0, x1, y0, y1, 8, eave);
    if (k->north) quad_n((P3){x0,y0,8}, (P3){x1,y0,8}, (P3){x1,y0,eave}, (P3){x0,y0,eave}, 0, -1, 0);
    base_z = -1000;
    material(P3T_WOOD, town_walls[wall].trim, 64);
    box(x0 - 1, x1 + 1, y0 - 1, y1 + 1, eave - 5, eave);
    int xm = (x0 + x1) / 2, ym = (y0 + y1) / 2;
    if (tower) {
        material(P3T_ROOF, town_roofs[k->roof % 3], 64);
        P3 apex = {xm, ym, top};
        tri_auto((P3){x0-e,y1+e,eave}, apex, (P3){x1+e,y1+e,eave}, 1, 0);
        tri_auto((P3){x1+e,y1+e,eave}, apex, (P3){x1+e,y0-e,eave}, 1, 0);
        tri_auto((P3){x1+e,y0-e,eave}, apex, (P3){x0-e,y0-e,eave}, 1, 0);
        tri_auto((P3){x0-e,y0-e,eave}, apex, (P3){x0-e,y1+e,eave}, 1, 0);
        /* The clock on the street face. */
        material(P3T_SOLID, RAMP(BONE,7), 24);
        int cz = (k->storeys - 1) * HOOF_KIT_STOREY + 30;
        flat_quad(xm - 14, xm + 14, y1 + 1, cz - 14, cz + 14);
    } else {
        material(town_walls[wall].tex, town_walls[wall].front, 64);
        material(P3T_ROOF, town_roofs[k->roof % 3], 64);
        if (hoof_kit_ridge_x(k)) {
            material(town_walls[wall].tex, town_walls[wall].front, 64);
            gable_ends_x(x0, x1, y0, y1, eave, top);
            material(P3T_ROOF, town_roofs[k->roof % 3], 64);
            gable_x(x0, x1, y0, y1, eave, top, e);
        } else {
            material(town_walls[wall].tex, town_walls[wall].front, 64);
            gable_ends_y(x0, x1, y0, y1, eave, top);
            material(P3T_ROOF, town_roofs[k->roof % 3], 64);
            gable_y(x0, x1, y0, y1, eave, top, e);
        }
        if (k->style == HOOF_KIT_HOUSE && hoof_kit_ridge_x(k)) {
            uint32_t h = hoof_town_hash(k->col, k->row);
            int span = x1 - x0, cx = (h & 1) ? x0 + span / 5 : x1 - span / 5;
            material(P3T_STONE, RAMP(FLESH,3), 20);
            box(cx - 6, cx + 6, ym - 6, ym + 6, top - 14, top + 12);
        }
    }
    end_object();
    /* Windows on the street face, a storey at a time; the door(s) and,
     * for a shop, a glazed front on the ground floor: their own object,
     * shown nearer than 330 units (the park's building LOD). */
    begin_object(O_MARKET, L_OBJ);
    p3_obj[cur_obj].near_max8 = 330 / 8;
    uint8_t trim = town_walls[wall].trim;
    int shop = k->style == HOOF_KIT_SHOP;
    for (int s = 0; s < k->storeys; ++s) {
        int z = s * HOOF_KIT_STOREY;
        if (tower) { if (s && s < k->storeys - 1) town_window(xm - 10, xm + 10, street, z + 18, z + 42, dir, trim); continue; }
        for (int c = k->col; c < k->col + k->w; ++c) {
            int cx = c*CELL + CELL/2, by_door = 0;
            for (int i = 0; i < k->doors; ++i) {
                int d = k->col*CELL + k->door*CELL/2;
                if (i) d = x0 + x1 - d;
                if (iabs(d - cx) < 40) by_door = 1;
            }
            if (!(s == 0 && (shop || by_door))) town_window(cx - 11, cx + 11, street, z + 23, z + 45, dir, trim);
        }
    }
    int nf[3] = {0, dir * 4096, 0};
    if (shop) {
        material(P3T_GLASS, RAMP(BONE,7), 32);
        cur_emit = 256;
        near_bias = P3F_NEAR;
        /* Display windows, a sash of the glass texture each, with the
         * wall's piers between them. */
        int bays = clamp((x1 - x0) / 84, 2, 4), pitch = (x1 - x0 - 12) / bays;
        for (int b = 0; b < bays; ++b) {
            int l = x0 + 6 + b * pitch + 5, r = l + pitch - 10;
            if (dir < 0) { int t = l; l = r; r = t; }
            int idx[4] = {vtx(l, street + 2*dir, 12, nf, 240), vtx(r, street + 2*dir, 12, nf, 240),
                          vtx(r, street + 2*dir, 42, nf, 256), vtx(l, street + 2*dir, 42, nf, 256)};
            int uv[4][2] = {{0, 63}, {63, 63}, {63, 0}, {0, 0}};
            set_normal(nf);
            emit(idx, 4, uv, 0);
            have_n = 0;
        }
        cur_emit = 0;
        material(P3T_SOLID, RAMP(CANDY,5), 32);
        P3 a[4] = {{x0+6,street,58}, {x1-6,street,58}, {x1-6,street+dir*16,46}, {x0+6,street+dir*16,46}};
        quad_auto(a[0], a[1], a[2], a[3], P3F_TWO);
        near_bias = 0;
    }
    if (k->sign) {
        /* The building's sign on its street face: over a shop's window,
         * else high on the wall (the other ports' places). */
        int tex, row = p3_sign_word(k->sign, &tex);
        if (row >= 0) {
            int len = (int)strlen(k->sign), tw = len * 6 + 4, half = tw + 4, h = 16;
            int zs = shop ? 62 : eave - 24, sx = (x0 + x1) / 2;   /* a shop's above its awning */
            near_bias = P3F_NEAR;
            material(P3T_WOOD, RAMP(WOOD,2), 32);
            P3 b[4] = {{sx-half-3,street+2*dir,zs-3}, {sx+half+3,street+2*dir,zs-3}, {sx+half+3,street+2*dir,zs+h+3}, {sx-half-3,street+2*dir,zs+h+3}};
            poly(b, 4, nf, 256, 0);
            material(tex, RAMP(BONE,7), 64);
            int u0 = (64 - tw) / 2, u1 = u0 + tw, v0 = row * 8, v1 = v0 + 7;
            int l = dir > 0 ? sx - half : sx + half, r = dir > 0 ? sx + half : sx - half;
            /* The words stand 6 units off the board: inside one ordering
             * bucket the board would cover them. */
            int idx[4] = {vtx(l, street + 8*dir, zs, nf, 256), vtx(r, street + 8*dir, zs, nf, 256),
                          vtx(r, street + 8*dir, zs + h, nf, 256), vtx(l, street + 8*dir, zs + h, nf, 256)};
            int uv[4][2] = {{u0, v1}, {u1, v1}, {u1, v0}, {u0, v0}};
            set_normal(nf);
            emit(idx, 4, uv, 0);
            have_n = 0;
            near_bias = 0;
        }
    }
    for (int i = 0; i < k->doors; ++i) {
        int d = k->col*CELL + k->door*CELL/2;
        if (i) d = x0 + x1 - d;
        static const uint8_t door_paint[8] = {
            RAMP(WOOD,2), RAMP(CANDY,3), RAMP(MINT,3), RAMP(SKY,3), RAMP(PASTEL_PINK,3), RAMP(STEEL,2), RAMP(GRASS,3), RAMP(WOOD,4)
        };
        near_bias = P3F_NEAR;
        material(P3T_WOOD, trim, 24);
        P3 f[4] = {{d-17,street+dir,8}, {d+17,street+dir,8}, {d+17,street+dir,HOOF_KIT_DOOR_H+4}, {d-17,street+dir,HOOF_KIT_DOOR_H+4}};
        poly(f, 4, nf, 256, 0);
        material(P3T_WOOD, shop ? RAMP(MINT,3) : door_paint[hoof_town_hash(d >> 5, street >> 5) & 7u], 24);
        P3 g[4] = {{d-14,street+2*dir,8}, {d+14,street+2*dir,8}, {d+14,street+2*dir,HOOF_KIT_DOOR_H}, {d-14,street+2*dir,HOOF_KIT_DOOR_H}};
        poly(g, 4, nf, 256, 0);
        near_bias = 0;
    }
    MAXE = 96;
    end_object();
}

static void town_props(int d, unsigned first, unsigned end)
{
    for (unsigned i = first; i < end && i < hoof_town_prop_count(); ++i) {
        const HoofProp *p = hoof_town_prop(i);
        if (hoof_town_district(p->x, p->y) != d) continue;
        int x = p->x, y = p->y, z = town_ground(x, y);
        switch (p->kind) {
        case HOOF_PROP_LAMP:
            begin_object(O_LAMP, L_OBJ);
            lantern(x, y, z);
            end_object();
            instance(lamp_pool, x, y, z, O_GROUND, L_POOL);
            instance(lamp_halo, x, y, z, O_GROUND, L_GLOW);
            break;
        case HOOF_PROP_BENCH:
            begin_object(O_BENCH, L_OBJ);
            material(P3T_WOOD, RAMP(WOOD,5), 24);
            box(x - 21, x + 21, y - 6, y + 5, z + 9, z + 12);
            box(x - 20, x + 20, y - 7, y - 4, z + 12, z + 21);
            material(P3T_STONE, RAMP(MINT,1), 16);
            box(x - 16, x - 12, y - 5, y + 4, z, z + 9);
            box(x + 12, x + 16, y - 5, y + 4, z, z + 9);
            end_object();
            break;
        case HOOF_PROP_GATEPOST:
            begin_object(O_LAMP, L_OBJ);
            material(P3T_STONE, RAMP(STONE,5), 24);
            box(x - 7, x + 7, y - 7, y + 7, z, z + 36);
            material(P3T_STONE, RAMP(BONE,7), 24);
            box(x - 9, x + 9, y - 9, y + 9, z + 36, z + 41);
            end_object();
            break;
        default:
            begin_object(O_GROUND, L_OBJ);
            material(P3T_WOOD, RAMP(WOOD,3), 24);
            cylinder(x, y, z, z + 12, 56, 48, 4, 1);
            end_object();
            break;
        }
    }
}

/* What the townsfolk leave out (the other fields' places): boats at the
 * ferry landing and the slip, the flag in Clock Square, the washing. */
static void town_extras(int d)
{
    static const int16_t boats[3][2] = {{17*CELL+16, 28*CELL+30}, {19*CELL+48, 27*CELL+40}, {5*CELL+44, 28*CELL+20}};
    for (int b = 0; b < 3; ++b) {
        int x = boats[b][0], y = boats[b][1], z = HOOF_LAKE_SURFACE;
        if (hoof_town_district(x, y) != d) continue;
        begin_object(O_GROUND, L_OBJ);
        material(P3T_WOOD, RAMP(WOOD,4), 32);
        box(x - 22, x + 22, y - 9, y + 9, z - 2, z + 6);
        material(P3T_WOOD, RAMP(BONE,6), 24);
        flat_quad(x - 22, x + 22, y + 9, z + 5, z + 8);
        box(x - 4, x + 4, y - 8, y + 8, z + 6, z + 9);
        end_object();
    }
    int fx = 30*CELL + 20, fy = 5*CELL + 30;
    if (hoof_town_district(fx, fy) == d) {
        int g = town_ground(fx, fy), n[3] = {0, 4096, 0};
        begin_object(O_GROUND, L_OBJ);
        material(P3T_SOLID, RAMP(STONE,4), 64);
        cylinder(fx, fy, g, g + 96, 20, 16, 3, 0);
        material(P3T_SOLID, RAMP(PASTEL_PINK,3), 64);
        P3 f[4] = {{fx + 1, fy, g + 80}, {fx + 26, fy + 4, g + 77}, {fx + 26, fy + 4, g + 91}, {fx + 1, fy, g + 95}};
        poly(f, 4, n, 256, P3F_TWO);
        end_object();
    }
    int wx = 1*CELL + 40, wy = 30*CELL + 40;
    if (hoof_town_district(wx, wy) == d) {
        static const uint8_t cloth[5] = {RAMP(BONE,7), RAMP(SKY,6), RAMP(PASTEL_PINK,3), RAMP(MINT,6), RAMP(CANDY,6)};
        int g = town_ground(wx + CELL, wy), n[3] = {0, 4096, 0};
        begin_object(O_GROUND, L_OBJ);
        material(P3T_WOOD, RAMP(WOOD,3), 24);
        cylinder(wx, wy, g, g + 42, 24, 20, 3, 0);
        cylinder(wx + 2*CELL, wy, g, g + 42, 24, 20, 3, 0);
        for (int i = 0; i < 5; ++i) {
            int cx = wx + 14 + i * 25, low = g + 14 + (i & 1) * 5;
            material(P3T_SOLID, cloth[i], 64);
            P3 c[4] = {{cx - 8, wy + 2, low}, {cx + 8, wy + 4, low}, {cx + 8, wy, g + 38}, {cx - 8, wy, g + 38}};
            poly(c, 4, n, 256, P3F_TWO);
        }
        end_object();
    }
}
/* Chimney smoke (the software field's houses and hours): the two nearest
 * chimneys in view, three thin puffs each, blown by the day's wind. */
static __attribute__((noinline)) void town_smoke(void)
{
    if (p3_last_view.plain) return;
    int m = hoof_life_minute(), cool = m < 10 * 60 || m >= 17 * 60, done = 0;
    int wind = hoof_life_weather() == HOOF_WEATHER_WIND ? 22 : 7;
    const P3Cam *c = &p3_cam;
    for (unsigned i = 0; i < hoof_town_kit_count() && done < 2; ++i) {
        const HoofKit *k = hoof_town_kit(i);
        if (k->style != HOOF_KIT_HOUSE) continue;
        int dx = k->col * CELL - c->x, dy = k->row * CELL - c->y;
        if (dx > 700 || dx < -700 || dy > 700 || dy < -900) continue;
        int depth = (dx * c->fx + dy * c->fy) >> 12;
        if (depth < 120 || depth > 640) continue;
        uint32_t h = hoof_town_hash(k->col, k->row);
        if (!((cool || (h & 6u) == 0) && (h & 8u))) continue;
        int x0, x1, y0, y1;
        hoof_kit_box(k, &x0, &x1, &y0, &y1);
        int cx = (h & 1) ? x0 + (x1 - x0) / 5 : x1 - (x1 - x0) / 5, cy = (y0 + y1) / 2;
        int top = hoof_kit_eave(k) + hoof_kit_rise(k) + 14;
        ++done;
        begin_object(O_DYN, L_GLOW);
        for (unsigned p = 0; p < 3; ++p) {
            unsigned t = (hoof_life_tick + h % 64u + p * 24u) % 72u;
            int g = 54 - (int)t * 3 / 4;
            glow_fan(cx + (int)t * wind / 16, cy, top + (int)t * 3 / 4, 6 + (int)t / 5, 1, g, g, g, 6);
        }
        end_object();
    }
}

/* ---- Building a slot -------------------------------------------------------- */
/* Steps: the ground a block row at a time (TBY), decks and greenery a
 * third of the district each, the kit two buildings a step, the props. */
/* Dec 24: small steps (one block, one row, one building, eight props),
 * so a frame that builds stays near its budget (a block row or two
 * buildings were 66-83 ms frames). */
enum { STEP_GROUND = 0, STEP_GREEN = TBX * TBY, STEP_KIT = STEP_GREEN + HOOF_CHUNK_H, STEP_PROPS = STEP_KIT + 1,
       KIT_PER_STEP = 1, PROPS_PER_STEP = 8 };

static void slot_begin(int s)
{
    lim_v = slot_v0(s) + P3_SLOT_V; lim_p = slot_p0(s) + P3_SLOT_P; lim_o = slot_o0(s) + P3_SLOT_O;
    town_quantise = 1;
}
static void slot_end(void)
{
    lim_v = lim_p = lim_o = 0;
    town_quantise = 0;
}
static unsigned park_col_n;

/* One step of slot s's build; returns 1 once the slot is complete. */
static int slot_step(int s)
{
    TownSlot *t = &town_slot[s];
    int d = t->district, dc = d % HOOF_TOWN_COLS, dr = d / HOOF_TOWN_COLS;
    int c0 = dc * HOOF_CHUNK_W, r0 = dr * HOOF_CHUNK_H;
    unsigned save_v = p3_vtx_n, save_p = p3_poly_n, save_o = p3_obj_n;
    if (t->step == 0 && t->sub == 0) {
        /* Start: empty the slot's objects (hidden until it is live). */
        for (unsigned i = slot_o0(s); i < slot_o0(s) + P3_SLOT_O; ++i) {
            memset(&p3_obj[i], 0, sizeof p3_obj[i]);
            p3_obj[i].kind = O_MODEL;
        }
        town_cursor[s][0] = slot_v0(s); town_cursor[s][1] = slot_p0(s); town_cursor[s][2] = slot_o0(s);
    }
    p3_vtx_n = town_cursor[s][0]; p3_poly_n = town_cursor[s][1]; p3_obj_n = town_cursor[s][2];
    col_dynamic = 0;
    slot_begin(s);
    int done = 0;
    if (t->step < STEP_GREEN) {
        int b = t->step;
        town_block_ground(dc * TBX + b % TBX, dr * TBY + b / TBX);
        ++t->step;
    } else if (t->step < STEP_KIT) {
        int r = r0 + (t->step - STEP_GREEN);
        town_decks(c0, r, c0 + HOOF_CHUNK_W, r + 1);
        town_greenery(c0, r, c0 + HOOF_CHUNK_W, r + 1);
        ++t->step;
    } else if (t->step == STEP_KIT) {
        unsigned n = 0, i = t->sub;
        for (; i < hoof_town_kit_count() && n < KIT_PER_STEP; ++i) {
            const HoofKit *k = hoof_town_kit(i);
            if (hoof_town_district(k->col * CELL, k->row * CELL) != d) continue;
            town_kit(k);
            ++n;
        }
        t->sub = (uint16_t)i;
        if (i >= hoof_town_kit_count()) { t->step = STEP_PROPS; t->sub = 0; }
    } else {
        unsigned end = t->sub + PROPS_PER_STEP;
        town_props(d, t->sub, end);
        t->sub = (uint16_t)end;
        if (end >= hoof_town_prop_count()) { town_extras(d); done = 1; }
    }
    slot_end();
    col_dynamic = 1;
    static_col_n = p3_col_n;
    town_cursor[s][0] = p3_vtx_n; town_cursor[s][1] = p3_poly_n; town_cursor[s][2] = p3_obj_n;
    if (p3_vtx_n >= slot_v0(s) + P3_SLOT_V || p3_poly_n >= slot_p0(s) + P3_SLOT_P ||
        p3_obj_n >= slot_o0(s) + P3_SLOT_O) p3_town_full = 1;
    unsigned objs = p3_obj_n - slot_o0(s);
    if (objs > town_peak[2]) town_peak[2] = objs;
    if (p3_vtx_n - slot_v0(s) > town_peak[0]) town_peak[0] = p3_vtx_n - slot_v0(s);
    if (p3_poly_n - slot_p0(s) > town_peak[1]) town_peak[1] = p3_poly_n - slot_p0(s);
    for (unsigned i = slot_o0(s); i < p3_obj_n; ++i) p3_obj[i].dusk_only |= 2;   /* hidden while building */
    p3_vtx_n = save_v; p3_poly_n = save_p; p3_obj_n = save_o;
    return done;
}

void p3_cull_reset(void);
static void slot_show(int s, int on)
{
    p3_cull_reset();   /* the shown set changes */
    for (unsigned i = slot_o0(s); i < slot_o0(s) + P3_SLOT_O; ++i)
        if (on) p3_obj[i].dusk_only &= 1; else p3_obj[i].dusk_only |= 2;
    town_slot[s].live = (uint8_t)on;
    /* The far ground of a live district gives way to its near blocks. */
    int d = town_slot[s].district;
    if (d <= HOOF_DISTRICT_PARK) return;
    unsigned first = town_far_obj0 + (unsigned)(d - 1) * (TBX * TBY);
    for (unsigned i = first; i < first + TBX * TBY; ++i) p3_obj[i].far_min8 = on ? TOWN_LOD / 8 : 0;
    for (unsigned i = town_block_obj0[d]; i < town_block_obj1[d]; ++i)
        if (on) p3_obj[i].dusk_only |= 2; else p3_obj[i].dusk_only &= 1;
}

/* The districts that should be in slots: the nearest built ones within
 * TOWN_NEAR of the walker (the park is static). */
static void town_stream(int wx, int wy)
{
    int want[P3_TOWN_SLOTS], nwant = 0, dist[P3_TOWN_SLOTS];
    for (int d = 1; d < HOOF_DISTRICTS; ++d) {
        if (!hoof_town_built(d)) continue;
        int x0 = (d % HOOF_TOWN_COLS) * HOOF_CHUNK_W * CELL, y0 = (d / HOOF_TOWN_COLS) * HOOF_CHUNK_H * CELL;
        int dx = wx < x0 ? x0 - wx : wx > x0 + HOOF_CHUNK_W * CELL ? wx - x0 - HOOF_CHUNK_W * CELL : 0;
        int dy = wy < y0 ? y0 - wy : wy > y0 + HOOF_CHUNK_H * CELL ? wy - y0 - HOOF_CHUNK_H * CELL : 0;
        int dd = dx > dy ? dx : dy;
        if (dd > TOWN_NEAR) continue;
        int at = nwant;
        while (at > 0 && dist[at - 1] > dd) --at;
        if (at >= P3_TOWN_SLOTS) continue;
        for (int k = (nwant < P3_TOWN_SLOTS ? nwant : P3_TOWN_SLOTS - 1); k > at; --k) { want[k] = want[k - 1]; dist[k] = dist[k - 1]; }
        want[at] = d; dist[at] = dd;
        if (nwant < P3_TOWN_SLOTS) ++nwant;
    }
    /* A slot still building goes on (after a slow frame it waits, up to
     * three frames, so building does not pile onto a full frame); else the
     * nearest wanted district missing from the slots takes a slot nobody
     * wants. */
    static unsigned waited;
    if (town_warm) {
        /* The field's first frame (a new game, a load, a new landform):
         * the nearest districts are built now, whole, in that one frame. */
        town_warm = 0;
        for (int k = 0; k < nwant; ++k) {
            int s = k;
            slot_show(s, 0);
            town_slot[s] = (TownSlot){(int8_t)want[k], 0, 0, 0};
            while (!slot_step(s)) { }
            slot_show(s, 1);
        }
        return;
    }
    if (p3_last_slow && waited < 3) { ++waited; return; }
    waited = 0;
    for (int s = 0; s < P3_TOWN_SLOTS; ++s)
        if (town_slot[s].district >= 0 && !town_slot[s].live) {
            if (slot_step(s)) slot_show(s, 1);
            return;
        }
    for (int k = 0; k < nwant; ++k) {
        int have = 0;
        for (int s = 0; s < P3_TOWN_SLOTS; ++s) if (town_slot[s].district == want[k]) have = 1;
        if (have) continue;
        int pick = -1;
        for (int s = 0; s < P3_TOWN_SLOTS && pick < 0; ++s) if (town_slot[s].district < 0) pick = s;
        for (int s = 0; s < P3_TOWN_SLOTS && pick < 0; ++s) {
            int wanted = 0;
            for (int j = 0; j < nwant; ++j) if (want[j] == town_slot[s].district) wanted = 1;
            if (!wanted) pick = s;
        }
        if (pick < 0) return;
        slot_show(pick, 0);
        town_slot[pick] = (TownSlot){(int8_t)want[k], 0, 0, 0};
        if (slot_step(pick)) slot_show(pick, 1);
        return;
    }
}

/* Called each frame: a new landform moves the far ground and rebuilds
 * the slots; then one build step. */
static __attribute__((noinline)) void town_frame(int wx, int wy)
{
    if (town_gen != hoof_town_terrain_generation()) {
        town_gen = hoof_town_terrain_generation();
        colour_reset(park_col_n);
        col_dynamic = 0;
        for (int by = 0; by < TBY * HOOF_TOWN_ROWS; ++by)
            for (int bx = 0; bx < TBX * HOOF_TOWN_COLS; ++bx)
                if (bx >= TBX || by >= TBY) town_far_block(bx, by, 0);
        col_dynamic = 1;
        static_col_n = p3_col_n;
        for (int s = 0; s < P3_TOWN_SLOTS; ++s) {
            slot_show(s, 0);
            town_slot[s].district = -1;
        }
        town_warm = 1;
    }
    town_stream(wx, wy);
}

/* The distant town (as the other 3D fields): each kit building of a
 * district no live slot holds stands as a plain block with its walls'
 * and roof's paint, ten shared vertices and eight polygons. */
static void town_kit_block(const HoofKit *k)
{
    int x0, x1, y0, y1;
    hoof_kit_box(k, &x0, &x1, &y0, &y1);
    int eave = hoof_kit_eave(k), top = eave + hoof_kit_rise(k), wall = k->wall < 5 ? k->wall : 0;
    int ridge_x = k->style != HOOF_KIT_TOWER && hoof_kit_ridge_x(k), tower = k->style == HOOF_KIT_TOWER;
    begin_object(O_BUILDING, L_OBJ);
    int nw[3] = {0, 2896, 2896}, v[10];
    material(P3T_SOLID, town_walls[wall].front, 64);
    int xs[4] = {x0, x1, x1, x0}, ys[4] = {y1, y1, y0, y0};
    for (int i = 0; i < 4; ++i) { v[i] = vtx(xs[i], ys[i], 0, nw, 230); v[4 + i] = vtx(xs[i], ys[i], eave, nw, 256); }
    int xm = (x0 + x1) / 2, ym = (y0 + y1) / 2;
    if (tower) { v[8] = vtx(xm, ym, top, nw, 256); v[9] = v[8]; }
    else if (ridge_x) { v[8] = vtx(x0, ym, top, nw, 256); v[9] = vtx(x1, ym, top, nw, 256); }
    else { v[8] = vtx(xm, y1, top, nw, 256); v[9] = vtx(xm, y0, top, nw, 256); }
    int uv[4][2] = {{0, 63}, {63, 63}, {63, 0}, {0, 0}};
    for (int f = 0; f < 4; ++f) {   /* the four walls (an orbiting lens sees any) */
        int a = f, b = (f + 1) & 3, q[4] = {v[a], v[b], v[4 + b], v[4 + a]};
        emit(q, 4, uv, P3F_TWO);
    }
    cur_skin = skin_for(P3T_SOLID, town_roofs[k->roof % 3]);
    if (tower) {
        for (int f = 0; f < 4; ++f) { int t[3] = {v[4 + f], v[4 + ((f + 1) & 3)], v[8]}; emit(t, 3, uv, P3F_TWO); }
    } else if (ridge_x) {
        int s1[4] = {v[4], v[5], v[9], v[8]}, s2[4] = {v[7], v[6], v[9], v[8]};
        int e1[3] = {v[4], v[7], v[8]}, e2[3] = {v[5], v[6], v[9]};
        emit(s1, 4, uv, P3F_TWO); emit(s2, 4, uv, P3F_TWO);
        cur_skin = skin_for(P3T_SOLID, town_walls[wall].front);
        emit(e1, 3, uv, P3F_TWO); emit(e2, 3, uv, P3F_TWO);
    } else {
        int s1[4] = {v[5], v[6], v[9], v[8]}, s2[4] = {v[4], v[7], v[9], v[8]};
        int e1[3] = {v[4], v[5], v[8]}, e2[3] = {v[7], v[6], v[9]};
        emit(s1, 4, uv, P3F_TWO); emit(s2, 4, uv, P3F_TWO);
        cur_skin = skin_for(P3T_SOLID, town_walls[wall].front);
        emit(e1, 3, uv, P3F_TWO); emit(e2, 3, uv, P3F_TWO);
    }
    end_object();
}
static void town_build_blocks(void)
{
    for (int d = 1; d < HOOF_DISTRICTS; ++d) {
        town_block_obj0[d] = p3_obj_n;
        for (unsigned i = 0; i < hoof_town_kit_count(); ++i) {
            const HoofKit *k = hoof_town_kit(i);
            if (hoof_town_district(k->col * CELL, k->row * CELL) == d) town_kit_block(k);
        }
        town_block_obj1[d] = p3_obj_n;
    }
}

/* At boot: the far ground (static), empty slots. */
static void town_build_far(void)
{
    town_far_obj0 = p3_obj_n;
    town_far_v0 = p3_vtx_n;
    col_dynamic = 0;
    for (int d = 1; d < HOOF_DISTRICTS; ++d) {
        int dc = d % HOOF_TOWN_COLS, dr = d / HOOF_TOWN_COLS;
        for (int by = dr * TBY; by < dr * TBY + TBY; ++by)
            for (int bx = dc * TBX; bx < dc * TBX + TBX; ++bx) town_far_block(bx, by, 1);
    }
    town_build_blocks();
    town_gen = hoof_town_terrain_generation();
}
static void town_reset_slots(void)
{
    for (int s = 0; s < P3_TOWN_SLOTS; ++s) {
        town_slot[s].district = -1; town_slot[s].live = 0;
        for (unsigned i = slot_o0(s); i < slot_o0(s) + P3_SLOT_O; ++i) {
            memset(&p3_obj[i], 0, sizeof p3_obj[i]);
            p3_obj[i].kind = O_MODEL;
        }
    }
}

/* Every district once into slot 0 (its skins and CLUTs made at boot, its
 * tables checked by the host test), then the slots empty. */
void p3_town_build_now(int d)
{
    town_slot[0] = (TownSlot){(int8_t)d, 0, 0, 0};
    while (!slot_step(0)) { }
}
static void town_build_all(void)
{
    for (int d = 1; d < HOOF_DISTRICTS; ++d) if (hoof_town_built(d)) p3_town_build_now(d);
    town_reset_slots();
    town_warm = 1;
}

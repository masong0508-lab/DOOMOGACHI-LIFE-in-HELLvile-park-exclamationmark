/* The town around the park (town.h) in the 3D field, built once with the
 * park (included by f3_field.c). Town ground is lean: runs of up to four
 * flat cells share one quad; banks and lake cells take two by two. Kit
 * buildings follow town.h's proportions and docs/ROOFS.md: a plinth,
 * walls, storey bands, windows on every face, the door and a sign on the
 * street side, a gable roof (rise 0.75 of the half span, eaves 5 out)
 * with gable walls, chimneys on terraces and the hall, a pyramid and a
 * clock on the tower. */

/* The cells a build step covers (a slot builds one district a few rows at
 * a time; see the slots at the end of this file). */
static int span_c0, span_c1 = TW, span_r0, span_r1 = TH;
static int town_cell(int col, int row)
{
    return (col >= MW || row >= MH) && col >= span_c0 && col < span_c1 && row >= span_r0 && row < span_r1;
}
static int lakeish(char t) { return t == '~' || t == 'w'; }
static char tile_at(int col, int row)
{
    return col < 0 || row < 0 || col >= TW || row >= TH ? ' ' : tile[row][col];
}

/* Inside a slot build, ground pieces of one step (half a row) and the
 * woodland cards of one side share an object each: objects are 32 bytes
 * and every district has a fixed range of them. */
enum { STEP_KINDS = 16 };
static int step_object[STEP_KINDS];
static void step_objects_reset(void) { for (int k = 0; k < STEP_KINDS; ++k) step_object[k] = -1; }
static void town_object(int kind, float x0, float y0, float x1, float y1, float z1)
{
    if (slot_building && kind < STEP_KINDS && step_object[kind] >= 0) {
        Object *o = &objects[step_object[kind]];
        if (x0 < o->x0) o->x0 = x0;
        if (y0 < o->y0) o->y0 = y0;
        if (x1 > o->x1) o->x1 = x1;
        if (y1 > o->y1) o->y1 = y1;
        if (z1 > o->z1) o->z1 = z1;
        cur_obj = (unsigned)step_object[kind];
        return;
    }
    begin_object(kind, x0, y0, x1, y1, z1);
    if (slot_building && kind < STEP_KINDS) step_object[kind] = (int)cur_obj;
}

static uint8_t town_paint(char t)
{
    switch (t) {
    case 'r': return RAMP(STONE,3);
    case '=': case 'B': return RAMP(BONE,6);
    case ':': return RAMP(STONE,5);
    case ',': return RAMP(BONE,6);
    case '~': case 'w': return RAMP(PEACH,3);
    default: return RAMP(GRASS,5);
    }
}
static int town_tex(char t)
{
    switch (t) {
    case 'r': return F3T_GRAVEL;
    case '=': case 'B': return F3T_PAVE;
    case ':': return F3T_STONE;
    case ',': case '~': case 'w': return F3T_SAND;
    default: return F3T_GRASS;
    }
}

/* One quad over cells col..end of a row (flat ground). */
static void town_flat(int col, int end, int row, int z)
{
    char t = tile[row][col];
    float x0 = col*CELL, x1 = (end+1)*CELL, y0 = row*CELL, y1 = y0 + CELL;
    town_object(O_GROUND, x0, y0, x1, y1, (float)z);
    CULL_UP();
    int tex = town_tex(t);
    material(tex, M_OPAQUE, tex == F3T_GRASS ? RAMP(BONE,7) : town_paint(t), tex == F3T_GRASS ? 56 : 64);
    float up[3] = {0, 0, 1};
    WV v[4];
    for (int k = 0; k < 4; ++k) {
        float x = (k == 1 || k == 2) ? x1 : x0, y = k >= 2 ? y1 : y0;
        v[k] = vert(x, y, (float)z, x / uv_scale, y / uv_scale, up, ground_ao(x, y) * tint_noise(x, y));
    }
    emit_tri(&v[0], &v[1], &v[2]);
    emit_tri(&v[0], &v[2], &v[3]);
    CULL_OFF();
}

/* Banks and the lake bed follow ground() (town.h's lake depth). */
static void town_shaped(int col, int row, int sub)
{
    char t = tile[row][col];
    float step = (float)CELL / sub;
    town_object(O_GROUND, col*CELL, row*CELL, (col+1)*CELL, (row+1)*CELL, 0);
    CULL_UP();
    int tex = town_tex(t);
    for (int j = 0; j < sub; ++j) for (int i = 0; i < sub; ++i) {
        WV v[4];
        for (int k = 0; k < 4; ++k) {
            float x = col*CELL + (i + (k == 1 || k == 2)) * step, y = row*CELL + (j + (k >= 2)) * step;
            float h = ground(x, y), e = 4;
            float n[3] = {ground(x - e, y) - ground(x + e, y), ground(x, y - e) - ground(x, y + e), 2*e};
            float l = sqrtf(n[0]*n[0] + n[1]*n[1] + n[2]*n[2]);
            n[0] /= l; n[1] = -n[1] / l; n[2] /= l;
            /* Wet sand darkens down the bank. */
            float ao = tint_noise(x, y) * (h < -1 ? 0.7f + 0.3f * (h - HOOF_LAKE_BED) / -HOOF_LAKE_BED : 1);
            int wet = h < -2, deep = h < HOOF_LAKE_BED + 4;
            /* Deep water shows the sky's colour through the surface, as
             * the park's ponds do; the shallows show wet sand. */
            if (k == 0) material(deep ? F3T_NONE : wet ? F3T_SAND : tex, M_OPAQUE,
                                 deep ? RAMP(SKY,3) : wet ? RAMP(PEACH,4) : (tex == F3T_GRASS ? RAMP(BONE,7) : town_paint(t)),
                                 tex == F3T_GRASS && !wet ? 56 : 64);
            v[k] = vert(x, y, h, x / uv_scale, y / uv_scale, n, ao);
        }
        emit_tri(&v[0], &v[1], &v[2]);
        emit_tri(&v[0], &v[2], &v[3]);
    }
    CULL_OFF();
}

#ifdef F3_LOD
/* Two cells by two of hill ground as one quad (the Dreamcast). */
static void town_block(int col, int row, char t)
{
    float x0 = col*CELL, y0 = row*CELL, x1 = x0 + 2*CELL, y1 = y0 + 2*CELL;
    town_object(O_GROUND, x0, y0, x1, y1, 0);
    CULL_UP();
    int tex = town_tex(t);
    material(tex, M_OPAQUE, tex == F3T_GRASS ? RAMP(BONE,7) : town_paint(t), tex == F3T_GRASS ? 56 : 64);
    WV v[4];
    for (int k = 0; k < 4; ++k) {
        float x = (k == 1 || k == 2) ? x1 : x0, y = k >= 2 ? y1 : y0, e = 8;
        float n[3] = {ground(x - e, y) - ground(x + e, y), ground(x, y - e) - ground(x, y + e), 2*e};
        float l = sqrtf(n[0]*n[0] + n[1]*n[1] + n[2]*n[2]);
        n[0] /= l; n[1] = -n[1] / l; n[2] /= l;
        v[k] = vert(x, y, ground(x, y), x / uv_scale, y / uv_scale, n, tint_noise(x, y));
    }
    emit_tri(&v[0], &v[1], &v[2]);
    emit_tri(&v[0], &v[2], &v[3]);
    CULL_OFF();
}

#endif

/* A cell the save's landform raises at any corner (town.h terrain). */
/* A town cell on the save's hills: sloped (its corners differ), or a level
 * plateau (all four at one height, drawn flat at that height in runs). */
static int plateau_z(int col, int row)
{
    return hoof_town_corner_relief(col, row);
}
static int hilly(int col, int row)
{
    int a = hoof_town_corner_relief(col, row);
    return a != hoof_town_corner_relief(col + 1, row) || a != hoof_town_corner_relief(col, row + 1) ||
           a != hoof_town_corner_relief(col + 1, row + 1);
}

static void town_terrain(void)
{
    for (int row = span_r0; row < span_r1; ++row)
        for (int col = span_c0; col < span_c1;) {
            char t = tile[row][col];
            if (!town_cell(col, row) || t == ' ') { ++col; continue; }
            if (hilly(col, row)) {
#ifdef F3_LOD
                /* The Dreamcast's mesh RAM: hill grass two cells by two
                 * where a whole block is hill grass of one kind. */
                int bc = col & ~1, br = row & ~1, whole = 1;
                for (int k = 0; k < 4; ++k) {
                    int cc = bc + (k & 1), rr = br + (k >> 1);
                    if (!town_cell(cc, rr) && !(rr != row && cc >= span_c0 && cc < span_c1)) whole = 0;
                    if (tile_at(cc, rr) != t || !hilly(cc, rr)) whole = 0;
                    for (int dr = -1; dr <= 1; ++dr) for (int dc = -1; dc <= 1; ++dc)
                        if (lakeish(tile_at(cc + dc, rr + dr))) whole = 0;
                }
                if (whole) {
                    if (col == bc && row == br) town_block(bc, br, t);
                    ++col;
                    continue;
                }
                town_shaped(col, row, 1);
#else
                town_shaped(col, row, 2);
#endif
                ++col;
                continue;
            }
            int near_water = 0;
            for (int dr = -1; dr <= 1; ++dr) for (int dc = -1; dc <= 1; ++dc)
                if (lakeish(tile_at(col + dc, row + dr))) near_water = 1;
            if (near_water) {
                int open = 1;
                for (int dr = -1; dr <= 1; ++dr) for (int dc = -1; dc <= 1; ++dc)
                    if (!lakeish(tile_at(col + dc, row + dr))) open = 0;
                if (open) {
                    /* Open water: the bed is flat, so runs share a quad. */
                    int end = col;
                    while (end + 1 < span_c1 && end - col < 3 && town_cell(end + 1, row)) {
                        int all = 1;
                        for (int dr = -1; dr <= 1; ++dr) for (int dc = -1; dc <= 1; ++dc)
                            if (!lakeish(tile_at(end + 1 + dc, row + dr))) all = 0;
                        if (!all) break;
                        ++end;
                    }
                    float x0 = col*CELL, x1 = (end+1)*CELL, y0 = row*CELL, y1 = y0 + CELL;
                    town_object(O_GROUND, x0, y0, x1, y1, HOOF_LAKE_BED);
                    CULL_UP();
                    material(F3T_NONE, M_OPAQUE, RAMP(SKY,3), 64);
                    float up[3] = {0, 0, 1};
                    P3 bed[4] = {{x0,y0,HOOF_LAKE_BED}, {x1,y0,HOOF_LAKE_BED}, {x1,y1,HOOF_LAKE_BED}, {x0,y1,HOOF_LAKE_BED}};
                    poly(bed, 4, up, 1);
                    CULL_OFF();
                    col = end + 1;
                    continue;
                }
#ifdef F3_LOD
                (void)open;
                town_shaped(col, row, 1);   /* the Dreamcast's mesh RAM */
#else
                town_shaped(col, row, open ? 1 : 2);
#endif
                ++col;
                continue;
            }
            int end = col, z = plateau_z(col, row);
            while (end + 1 < span_c1 && end - col < 3 && tile[row][end+1] == t && town_cell(end+1, row) &&
                   !hilly(end + 1, row) && plateau_z(end + 1, row) == z) {
                int wet = 0;
                for (int dr = -1; dr <= 1; ++dr) for (int dc = -1; dc <= 1; ++dc)
                    if (lakeish(tile_at(end + 1 + dc, row + dr))) wet = 1;
                if (wet) break;
                ++end;
            }
            town_flat(col, end, row, z);
            col = end + 1;
        }
    /* The Mere's surface over runs of open water and decks. */
    for (int row = span_r0; row < span_r1; ++row)
        for (int col = span_c0; col < span_c1;) {
            if (!town_cell(col, row) || !lakeish(tile[row][col])) { ++col; continue; }
            int end = col;
            while (end + 1 < span_c1 && end - col < 3 && lakeish(tile[row][end+1])) ++end;
            float x0 = col*CELL, x1 = (end+1)*CELL, y0 = row*CELL, y1 = (row+1)*CELL;
            town_object(O_GROUND, x0, y0, x1, y1, HOOF_LAKE_SURFACE);
            material(F3T_WATER, M_WATER, RAMP(SKY,5), 64);
            float up[3] = {0, 0, 1};
            P3 w[4] = {{x0,y0,HOOF_LAKE_SURFACE}, {x1,y0,HOOF_LAKE_SURFACE}, {x1,y1,HOOF_LAKE_SURFACE}, {x0,y1,HOOF_LAKE_SURFACE}};
            poly(w, 4, up, 1);
            col = end + 1;
        }
}

/* Kerb stones where the high street meets its pavements. */
static void town_kerbs(void)
{
    for (int row = span_r0; row < span_r1; ++row) for (int col = span_c0; col < span_c1; ++col) {
        if (!town_cell(col, row) || tile[row][col] != 'r') continue;
        float x0 = col*CELL, x1 = x0 + CELL, y0 = row*CELL, y1 = y0 + CELL;
#ifdef F3_LOD
        town_object(O_KERB, x0, y0, x1, y1, 4);
#else
        town_object(O_GROUND, x0, y0, x1, y1, 4);
#endif
        material(F3T_STONE, M_OPAQUE, RAMP(STONE,6), 16);
        if (tile_at(col, row - 1) != 'r') box(x0, x1, y0, y0 + 5, 0, 3);
        if (tile_at(col, row + 1) != 'r') box(x0, x1, y1 - 5, y1, 0, 3);
        /* A dashed centre line. */
        material(F3T_NONE, M_DECAL, RAMP(BONE,7), 64);
        float up[3] = {0, 0, 1}, ym = (y0 + y1) / 2;
        P3 d[4] = {{x0+10,ym-2,0.4f}, {x0+40,ym-2,0.4f}, {x0+40,ym+2,0.4f}, {x0+10,ym+2,0.4f}};
        poly(d, 4, up, 1);
    }
}

/* Hedges round the town's districts carry a tree every fourth cell. */
static void town_hedges(void)
{
    for (int row = span_r0; row < span_r1; ++row)
        for (int col = span_c0; col < span_c1;) {
            if (!town_cell(col, row) || tile[row][col] != '#') {
                if (town_cell(col, row) && tile[row][col] == 'T') {
                    float wx = col*CELL + CELL/2, wy = row*CELL + CELL/2;
                    tree(wx, wy, ground(wx, wy), (col + row*3) & 3);
                }
                ++col;
                continue;
            }
            /* A hedge run on the hills goes on while its ground stays
             * within one four-unit step; it stands on the lowest (the
             * ground hides the rest of its foot). */
            int end = col;
            int lo = hoof_slice_ground(col * CELL, row * CELL), hi = lo;
            {
                int g = hoof_slice_ground((col + 1) * CELL - 1, (row + 1) * CELL - 1);
                if (g < lo) lo = g;
                if (g > hi) hi = g;
            }
            while (end + 1 < span_c1 && town_cell(end + 1, row) && tile[row][end+1] == '#') {
                int g0 = hoof_slice_ground((end + 1) * CELL, row * CELL);
                int g1 = hoof_slice_ground((end + 2) * CELL - 1, (row + 1) * CELL - 1);
                int nlo = lo < g0 ? lo : g0, nhi = hi > g0 ? hi : g0;
                if (g1 < nlo) nlo = g1;
                if (g1 > nhi) nhi = g1;
                if (nhi - nlo > 4) break;
                lo = nlo; hi = nhi; ++end;
            }
            hedge_at(col, end, row, (float)lo);
            for (int t = col; t <= end; ++t)
                if ((t + row) % 4 == 0) {
#ifdef F3_LOD
                    /* The Dreamcast's mesh RAM (dc/tests/hoof_pvr): border
                     * trees keep the faceted far model at every distance. */
                    tree_far(t*CELL + CELL/2, row*CELL + CELL/2, 0, (t + row*3) & 3);
                    objects[cur_obj].kind = O_LAMP;
#else
                    tree(t*CELL + CELL/2, row*CELL + CELL/2, 0, (t + row*3) & 3);
#endif
                }
            col = end + 1;
        }
}

static const struct { int tex; uint8_t front, trim; } kit3d_walls[] = {
    {F3T_PLASTER, RAMP(BONE,6),  RAMP(WOOD,3)},
    {F3T_STONE,   RAMP(FLESH,4), RAMP(BONE,7)},
    {F3T_STONE,   RAMP(STONE,5), RAMP(BONE,6)},
    {F3T_WOOD,    RAMP(WOOD,5),  RAMP(BONE,7)},
    {F3T_PLASTER, RAMP(MINT,6),  RAMP(BONE,7)},
};
static const uint8_t kit3d_roofs[] = {RAMP(PASTEL_PINK,3), RAMP(STEEL,3), RAMP(MINT,2)};

/* A lean window on a face of normal (0, dir, 0): frame, sill, glass. */
#ifdef F3_LOD
/* A box against a wall (window boxes, door frames, doors, steps, a shop's
 * fascia): its street face (dir picks +y or -y), its top and, with ends,
 * its two short sides; box()'s face toward the wall is never seen. */
static void window_box(float x0, float x1, float y0, float y1, float z0, float z1, int dir, int ends)
{
    CULL_SOLID((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2);
    if (dir > 0) quad_n((P3){x0,y1,z0}, (P3){x1,y1,z0}, (P3){x1,y1,z1}, (P3){x0,y1,z1}, 0, 1, 0);
    else quad_n((P3){x0,y0,z0}, (P3){x1,y0,z0}, (P3){x1,y0,z1}, (P3){x0,y0,z1}, 0, -1, 0);
    if (ends) {
        quad_n((P3){x0,y0,z0}, (P3){x0,y1,z0}, (P3){x0,y1,z1}, (P3){x0,y0,z1}, -1, 0, 0);
        quad_n((P3){x1,y0,z0}, (P3){x1,y1,z0}, (P3){x1,y1,z1}, (P3){x1,y0,z1}, 1, 0, 0);
    }
    quad_n((P3){x0,y0,z1}, (P3){x1,y0,z1}, (P3){x1,y1,z1}, (P3){x0,y1,z1}, 0, 0, 1);
    CULL_OFF();
}
#define WALL_BOX(x0, x1, y0, y1, z0, z1, dir) window_box(x0, x1, y0, y1, z0, z1, dir, 1)
#else
#define WALL_BOX(x0, x1, y0, y1, z0, z1, dir) box(x0, x1, y0, y1, z0, z1)
#endif

/* Glass with whole sashes across it (the texture's u runs 0 to `across`). */
static void sash(P3 a, P3 b, P3 c, P3 d, int across, const float n[3])
{
    WV p = vert(a.x, a.y, a.z, 0, 1, n, 1), q = vert(b.x, b.y, b.z, (float)across, 1, n, 1);
    WV r = vert(c.x, c.y, c.z, (float)across, 0, n, 1), s = vert(d.x, d.y, d.z, 0, 0, n, 1);
    emit_tri(&p, &q, &r); emit_tri(&p, &r, &s);
}
static void kit_pane(float x0, float x1, float y, float z0, float z1, float dir, uint8_t trim)
{
    float n[3] = {0, dir, 0}, fy = y + dir * 1.0f, gy = y + dir * 1.5f;
    material(F3T_WOOD, M_OPAQUE, trim, 32);
    P3 f[4] = {{x0-3,fy,z0-3}, {x1+3,fy,z0-3}, {x1+3,fy,z1+3}, {x0-3,fy,z1+3}};
    if (dir < 0) { P3 s = f[1]; f[1] = f[3]; f[3] = s; }
    poly(f, 4, n, 1);
    material(F3T_GLASS, M_OPAQUE, RAMP(BONE,7), 32);
    cur_emit = 1;
    sash((P3){x0,gy,z0}, (P3){x1,gy,z0}, (P3){x1,gy,z1}, (P3){x0,gy,z1}, 1, n);
    cur_emit = 0;
    remember_glow((x0 + x1) / 2, y + 4 * dir, (z0 + z1) / 2, (x1 - x0) * 2.2f);
}
static void kit_side_pane(float x, float y0, float y1, float z0, float z1, float out)
{
    material(F3T_GLASS, M_OPAQUE, RAMP(BONE,7), 32);
    cur_emit = 1;
    float n[3] = {out, 0, 0}, xx = x + out * 1.5f;
    sash((P3){xx,y0,z0}, (P3){xx,y1,z0}, (P3){xx,y1,z1}, (P3){xx,y0,z1}, 1, n);
    cur_emit = 0;
}

static void kit3d(const HoofKit *k)
{
    int ix0, ix1, iy0, iy1;
    hoof_kit_box(k, &ix0, &ix1, &iy0, &iy1);
    float x0 = ix0, x1 = ix1, y0 = iy0, y1 = iy1;
    float eave = hoof_kit_eave(k), rise = hoof_kit_rise(k), top = eave + rise, e = HOOF_KIT_EAVE;
    float dir = k->north ? -1 : 1, street = k->north ? y0 : y1;
    const int tower = k->style == HOOF_KIT_TOWER;
    /* Terraced neighbours share a party wall. */
    if (tile_at(k->col - 1, k->row + k->d - 1) == 'B') x0 -= HOOF_KIT_INSET;
    if (tile_at(k->col + k->w, k->row + k->d - 1) == 'B') x1 += HOOF_KIT_INSET;
    cast_shadow(x0 - e, x1 + e, y0, y1 + e, eave + rise * 0.5f);
    begin_object(O_MARKET, x0 - 12, y0 - 12, x1 + 12, y1 + 24, top + 30);
    const int wall = k->wall < sizeof kit3d_walls / sizeof kit3d_walls[0] ? k->wall : 0;
    material(F3T_STONE, M_OPAQUE, RAMP(STONE,4), 24);
    box(x0 - 2, x1 + 2, y0 - 2, y1 + 2, 0, 8);
    material(kit3d_walls[wall].tex, M_OPAQUE, kit3d_walls[wall].front, 32);
    base_z = 0;
    box(x0, x1, y0, y1, 8, eave);
    base_z = -1000;
    material(F3T_WOOD, M_OPAQUE, kit3d_walls[wall].trim, 32);
    for (int s = 1; s < k->storeys; ++s) box(x0 - 1, x1 + 1, y0 - 1, y1 + 1, s*HOOF_KIT_STOREY - 2, s*HOOF_KIT_STOREY + 2);
    box(x0 - 1, x1 + 1, y0 - 1, y1 + 1, eave - 5, eave);
    /* Roof. */
    float ym = (y0 + y1) / 2, xm = (x0 + x1) / 2;
    if (tower) {
        material(F3T_ROOF, M_OPAQUE, kit3d_roofs[k->roof], 24);
        P3 apex = {xm, ym, top};
        tri_auto((P3){x0-e,y1+e,eave}, apex, (P3){x1+e,y1+e,eave}, 1);
        tri_auto((P3){x1+e,y1+e,eave}, apex, (P3){x1+e,y0-e,eave}, 1);
        tri_auto((P3){x1+e,y0-e,eave}, apex, (P3){x0-e,y0-e,eave}, 1);
        tri_auto((P3){x0-e,y0-e,eave}, apex, (P3){x0-e,y1+e,eave}, 1);
        material(F3T_STONE, M_OPAQUE, RAMP(STEEL,2), 24);
        cylinder(xm, ym, top - 4, top + 24, 1.6f, 1.2f, 4, 0);
        material(F3T_NONE, M_OPAQUE, RAMP(CANDY,6), 24);
        box(xm - 7, xm + 7, ym - 1, ym + 1, top + 16, top + 19);
        /* A clock on all four faces near the top, a belfry below. */
        float cz = (k->storeys - 1) * HOOF_KIT_STOREY + 30;
        for (int f = 0; f < 4; ++f) {
            float nx = f == 2 ? -1 : f == 3 ? 1 : 0, ny = f == 0 ? 1 : f == 1 ? -1 : 0;
            float cx = nx ? (nx > 0 ? x1 : x0) : xm, cy = ny ? (ny > 0 ? y1 : y0) : ym;
            material(F3T_NONE, M_OPAQUE, RAMP(BONE,7), 24);
            float n[3] = {nx, ny, 0};
            P3 face[4];
            for (int c = 0; c < 4; ++c) {
                float a = (c == 1 || c == 2) ? 14 : -14, b = c >= 2 ? 14 : -14;
                face[c] = (P3){cx + nx * 1.5f + (ny ? a * ny : 0), cy + ny * 1.5f - (nx ? a * nx : 0), cz + b};
            }
            poly(face, 4, n, 1);
            material(F3T_NONE, M_OPAQUE, RAMP(STONE,1), 24);
            box(cx + nx * 2 - (ny ? 1 : 1), cx + nx * 2 + 1, cy + ny * 2 - 1, cy + ny * 2 + 1, cz, cz + 11);
        }
    } else {
        material(kit3d_walls[wall].tex, M_OPAQUE, kit3d_walls[wall].front, 32);
        gable_ends_x(x0, x1, y0, y1, eave, top);
        material(F3T_ROOF, M_OPAQUE, kit3d_roofs[k->roof], 28);
        gable_x(x0, x1, y0, y1, eave, top, e);
        material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,2), 32);
        box(x0 - e - 2, x1 + e + 2, ym - 2, ym + 2, top - 1, top + 3);
        if (k->style == HOOF_KIT_HOUSE) {
            /* A house's chimney on the ridge, at the end its plot picks
             * (the software field's; the smoke is drawn live). */
            uint32_t h = hoof_town_hash(k->col, k->row);
            float span = x1 - x0, cx = (h & 1) ? x0 + span / 5 : x1 - span / 5;
            material(F3T_STONE, M_OPAQUE, RAMP(FLESH,3), 20);
            box(cx - 6, cx + 6, ym - 6, ym + 6, top - 14, top + 12);
            material(F3T_STONE, M_OPAQUE, RAMP(STONE,6), 20);
            box(cx - 8, cx + 8, ym - 8, ym + 8, top + 10, top + 14);
        }
        if (k->style == HOOF_KIT_TERRACE || k->style == HOOF_KIT_HALL)
            for (int c = k->col + 1; c < k->col + k->w; c += 2) {
                material(F3T_STONE, M_OPAQUE, RAMP(FLESH,3), 20);
                box(c*CELL - 7, c*CELL + 7, ym - 7, ym + 7, top - 12, top + 14);
                material(F3T_STONE, M_OPAQUE, RAMP(STONE,6), 20);
                box(c*CELL - 9, c*CELL + 9, ym - 9, ym + 9, top + 12, top + 16);
            }
    }
    /* Windows on every storey of the street face and the back; side
     * windows on the gable walls. The street's ground floor carries the
     * door(s) and, for a shop, a glazed shopfront under a fascia. */
    uint8_t trim = kit3d_walls[wall].trim;
    int shop = k->style == HOOF_KIT_SHOP;
    float back = k->north ? y1 : y0;
    for (int s = 0; s < k->storeys; ++s) {
        float z = s * HOOF_KIT_STOREY;
        if (tower) {
            if (s && s < k->storeys - 1) kit_pane(xm - 10, xm + 10, y1, z + 18, z + 42, 1, trim);
            continue;
        }
        for (int c = k->col; c < k->col + k->w; ++c) {
            float cx = c*CELL + CELL/2;
            int by_door = 0;
            for (int i = 0; i < k->doors; ++i) {
                float d = k->col*CELL + k->door*CELL/2.0f;
                if (i) d = ix0 + ix1 - d;
                if (fabsf(d - cx) < 40) by_door = 1;
            }
            if (!(s == 0 && (shop || by_door))) {
                kit_pane(cx - 11, cx + 11, street, z + 23, z + 45, dir, trim);
                /* Window boxes under some homes' ground-floor windows. */
                if (s == 0 && k->style != HOOF_KIT_SHOP && (hoof_town_hash(c, k->row) & 3u) != 0) {
                    uint32_t h = hoof_town_hash(c * 3, k->row + 7);
                    static const uint8_t bloom[4] = {RAMP(CANDY,3), RAMP(MINT,3), RAMP(SKY,3), RAMP(PASTEL_PINK,3)};
                    float b0 = dir > 0 ? street : street - 6, b1 = dir > 0 ? street + 6 : street;
                    material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,3), 20);
#ifdef F3_LOD
                    /* The Dreamcast's slots: no face against the wall, and the
                     * bed's short ends left off (12 triangles, not 20). */
                    window_box(cx - 13, cx + 13, b0, b1, z + 16, z + 22, dir, 1);
                    material(F3T_LEAF, M_OPAQUE, bloom[(h >> 3) & 3u], 20);
                    window_box(cx - 11, cx + 11, b0 + 1, b1 - 1, z + 22, z + 27, dir, 0);
#else
                    box(cx - 13, cx + 13, b0, b1, z + 16, z + 22);
                    material(F3T_LEAF, M_OPAQUE, bloom[(h >> 3) & 3u], 20);   /* the flowers, one bed */
                    box(cx - 11, cx + 11, b0 + 1, b1 - 1, z + 22, z + 27);
#endif
                }
            }
#ifdef F3_LOD
            /* The Dreamcast's mesh RAM: the back walls keep their upper windows only. */
            if (s) kit_pane(cx - 11, cx + 11, back, z + 23, z + 45, -dir, trim);
#else
            kit_pane(cx - 11, cx + 11, back, z + 23, z + 45, -dir, trim);
#endif
        }
        if (k->d >= 2) for (int r = k->row; r < k->row + k->d; ++r) {
            float cy = r*CELL + CELL/2;
            if (tile_at(k->col - 1, r) != 'B') kit_side_pane(x0, cy - 10, cy + 10, z + 23, z + 43, -1);
            if (tile_at(k->col + k->w, r) != 'B') kit_side_pane(x1, cy - 10, cy + 10, z + 23, z + 43, 1);
        }
    }
    if (shop) {
        /* Shopfront glass, a fascia board and a striped awning. */
        float n[3] = {0, dir, 0}, gy = street + dir * 1.5f;
        material(F3T_GLASS, M_OPAQUE, RAMP(BONE,7), 32);
        cur_emit = 1;
        /* Whole bays, each a sash about as wide as it is high. */
        int bays = (int)((x1 - x0 - 20) / 34.0f + 0.5f);
        sash((P3){x0+10,gy,12}, (P3){x1-10,gy,12}, (P3){x1-10,gy,40}, (P3){x0+10,gy,40}, bays < 1 ? 1 : bays, n);
        cur_emit = 0;
        material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,2), 32);
        WALL_BOX(x0 + 4, x1 - 4, dir > 0 ? street : street - 3, dir > 0 ? street + 3 : street, 44, 56, dir);
        float out = street + dir * 16;
        for (float ax = x0 + 6; ax < x1 - 6; ax += 18) {
            float bx = ax + 18 > x1 - 6 ? x1 - 6 : ax + 18;
            material(F3T_PLASTER, M_OPAQUE, ((int)((ax - x0) / 18) & 1) ? RAMP(BONE,7) : RAMP(CANDY,5), 32);
            quad_auto((P3){ax,street,58}, (P3){bx,street,58}, (P3){bx,out,46}, (P3){ax,out,46});
        }
    }
    for (int i = 0; i < k->doors; ++i) {
        float d = k->col*CELL + k->door*CELL/2.0f;
        if (i) d = ix0 + ix1 - d;
        float fy0 = dir > 0 ? street - 1 : street - 2, fy1 = dir > 0 ? street + 2 : street + 1;
        material(F3T_WOOD, M_OPAQUE, trim, 24);
        WALL_BOX(d - 17, d + 17, fy0, fy1, 8, HOOF_KIT_DOOR_H + 4, dir);
        /* Each plot paints its own front door (as the software field). */
        static const uint8_t door_paint[8] = {
            RAMP(WOOD,2), RAMP(CANDY,3), RAMP(MINT,3), RAMP(SKY,3), RAMP(PASTEL_PINK,3), RAMP(STEEL,2), RAMP(GRASS,3), RAMP(WOOD,4)
        };
        material(F3T_WOOD, M_OPAQUE, shop ? RAMP(MINT,3) : door_paint[hoof_town_hash((int)d >> 5, (int)street >> 5) & 7u], 24);
        WALL_BOX(d - 14, d + 14, fy0 + dir * 0.5f, fy1 + dir * 0.5f, 8, HOOF_KIT_DOOR_H, dir);
        kit_pane(d - 8, d + 8, street + dir * 0.5f, 26, 38, dir, trim);
        material(F3T_STONE, M_OPAQUE, RAMP(STONE,6), 24);
        WALL_BOX(d - 19, d + 19, dir > 0 ? street : street - 8, dir > 0 ? street + 8 : street, 0, 4, dir);
    }
    int word = f3_sign_word(k->sign);
    if (word >= 0) {
        int sb[4];
        f3_sign_box(word, sb);
        float half = (sb[2] - sb[0]) * 0.4f + 6;
        if (shop) sign_dir(xm, street + dir * 3, 45, half, word, dir);
        else sign_dir(xm, street + dir * 2, eave - 22, half, word, dir);
    }
}

static void town_props(int d)
{
    for (unsigned i = 0; i < hoof_town_prop_count(); ++i) {
        const HoofProp *p = hoof_town_prop(i);
        if (hoof_town_district(p->x, p->y) != d) continue;
        float x = p->x, y = p->y, z = ground(x, y);   /* props on a hill stand on it */
        switch (p->kind) {
        case HOOF_PROP_LAMP:
            begin_object(O_LAMP, x - 10, y - 10, x + 10, y + 10, z + 62);
            lantern(x, y, z, 1);
            break;
        case HOOF_PROP_BENCH:
            begin_object(O_BENCH, x - 24, y - 8, x + 24, y + 8, z + 24);
            material(F3T_STONE, M_OPAQUE, RAMP(MINT,1), 16);
            for (int f = -14; f <= 14; f += 28) {
                box(x + f - 2, x + f + 2, y - 5, y + 4, z, z + 10);
                box(x + f - 1, x + f + 1, y - 6, y - 3, z + 7, z + 22);
            }
            material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,5), 24);
            box(x - 21, x + 21, y - 4, y + 5, z + 9, z + 11);
            box(x - 20, x + 20, y - 7, y - 4, z + 13, z + 21);
            break;
        case HOOF_PROP_GATEPOST:
            begin_object(O_LAMP, x - 10, y - 10, x + 10, y + 10, z + 44);
            material(F3T_STONE, M_OPAQUE, RAMP(STONE,5), 24);
            box(x - 7, x + 7, y - 7, y + 7, z, z + 36);
            material(F3T_STONE, M_OPAQUE, RAMP(BONE,7), 24);
            box(x - 9, x + 9, y - 9, y + 9, z + 36, z + 41);
            cylinder(x, y, z + 41, z + 46, 5, 0.5f, 6, 0);
            break;
        default:
            begin_object(O_GROUND, x - 6, y - 6, x + 6, y + 6, z + 14);
            material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,3), 24);
            cylinder(x, y, z - 6, z + 12, 3.5f, 3, 6, 1);
            break;
        }
    }
}

/* Footbridge and jetty decks: boards on posts, rails over open water. */
static void town_decks(void)
{
    for (int row = span_r0; row < span_r1; ++row) for (int col = span_c0; col < span_c1; ++col) {
        if (!town_cell(col, row) || tile[row][col] != 'w') continue;
        float x0 = col*CELL, x1 = x0 + CELL, y0 = row*CELL, y1 = y0 + CELL;
        int wet_w = tile_at(col - 1, row) == '~', wet_e = tile_at(col + 1, row) == '~';
        float l = wet_w ? x0 + 8 : x0, r = wet_e ? x1 - 8 : x1;
        town_object(O_GROUND, l - 4, y0, r + 4, y1, 22);
        material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,5), 32);
        box(l, r, y0, y1, -2, 1);
        material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,3), 24);
        for (int side = 0; side < 2; ++side) {
            if (!(side ? wet_e : wet_w)) continue;
            float px = side ? r - 3 : l + 3;
            cylinder(px, y0 + 4, HOOF_LAKE_BED, 20, 3, 3, 5, 0);
            box(px - 1.5f, px + 1.5f, y0, y1, 16, 19);
            box(px - 1, px + 1, y0, y1, 8, 10);
        }
    }
}

static void town_buildings(int d, unsigned from, unsigned to)
{
    for (unsigned i = from; i < to && i < hoof_town_kit_count(); ++i) {
        const HoofKit *k = hoof_town_kit(i);
        if (hoof_town_district(k->col * CELL, k->row * CELL) == d) kit3d(k);
    }
}

/* Woodland cards past every district side that faces no built district,
 * so the town sits in woods that fade into the fog. */
static void town_woodland(int only)
{
    material(F3T_LEAF, M_CUTOUT, RAMP(MINT,3), 64);
    for (int d = 0; d < HOOF_DISTRICTS; ++d) {
        if (!hoof_town_built(d) || d != only) continue;
        int cc = d % HOOF_TOWN_COLS, cr = d / HOOF_TOWN_COLS;
        float x0 = cc * MW * CELL, y0 = cr * MH * CELL, x1 = x0 + MW * CELL, y1 = y0 + MH * CELL;
        for (int side = 0; side < 4; ++side) {
            int nc = cc + (side == 1) - (side == 3), nr = cr + (side == 2) - (side == 0);
            if (nc >= 0 && nr >= 0 && nc < HOOF_TOWN_COLS && nr < HOOF_TOWN_ROWS &&
                hoof_town_built(nr * HOOF_TOWN_COLS + nc)) continue;
            if (d == HOOF_DISTRICT_PARK) continue;   /* woodland() rings the park */
            int along_x = side == 0 || side == 2, n = along_x ? 34 : 26;
            step_objects_reset();
#ifdef F3_LOD
            n /= 2;
#endif
            for (int i = 0; i < n; ++i) {
                float t = (i + 0.5f) / n, s = 80 + (i * 29 % 50), off = 130 + (i * 53 % 90);
                float x = along_x ? x0 + (x1 - x0) * t : (side == 1 ? x1 + off : x0 - off);
                float y = along_x ? (side == 0 ? y0 - off : y1 + off) : y0 + (y1 - y0) * t;
                town_object(O_TREE, x - s, y - s, x + s, y + s, s);
                card(x, y, -2, s, s * 1.1f, 0, 0, 1, 1);
                if (!along_x) card_x(x, y, -2, s, s * 1.1f);
            }
        }
    }
}

/* ---- Town slots ----------------------------------------------------------
 * The park is built once into the static pool. Each town district is built
 * into a slot of its own (a small pool, its own back-face planes and a
 * fixed range of objects) when it is one of the districts nearest the
 * walker, a few build steps a frame, then sorted and shown. A slot whose
 * district fell out of the nearest set is reused. The Dreamcast keeps
 * three slots (two shown, one building); the PS2 four. */
#ifndef F3_TOWN_SLOTS
#ifdef F3_LOD
#define F3_TOWN_SLOTS 3
#else
#define F3_TOWN_SLOTS 4
#endif
#endif
/* Ground: two steps a row; the kit in KIT_STEPS; props; woods; the sort. */
enum { KIT_STEPS = 8, SLOTS = F3_TOWN_SLOTS, SLOT_STEPS = 2 * HOOF_CHUNK_H + KIT_STEPS + 3 };
enum { SLOT_FREE, SLOT_BUILDING, SLOT_SHOWN };
typedef struct { Pool p; int district, state, step; unsigned obj0, obj_n; } Slot;
static WV slot_v[SLOTS][SLOT_TRIS * 3];
static uint8_t slot_b[SLOTS][SLOT_TRIS];
static uint16_t slot_o[SLOTS][SLOT_TRIS];
#ifdef F3_CULL_BACK
#define SLOT_PLANES 1
static PlaneT slot_pl[SLOTS][SLOT_TRIS];
#endif
static Slot slots[SLOTS];
enum { SLOT_RUNS = 1600 };
static uint16_t slot_run_obj[SLOTS][SLOT_RUNS];
static uint32_t slot_run_end[SLOTS][SLOT_RUNS];
static Runs slot_runs[SLOTS];
static unsigned base_objects;     /* the park's objects; the slots' ranges follow */
static unsigned slot_peak_tris;   /* the largest district built (for the tests) */
static unsigned slot_peak_objs;   /* and its most objects (a full range merges objects) */

static void slot_clear_objects(Slot *s)
{
    for (unsigned i = 0; i < SLOT_OBJS; ++i)
        objects[s->obj0 + i] = (Object){-1e7f, -1e7f, -1e7f + 1, -1e7f + 1, -1e9f, -1e9f, O_GROUND, 1, 0};
}

/* One build step of a district: half a row of ground (with its water, kerbs,
 * hedges and decks), a third of the kit, the props and woods, then sort. */
static void slot_step(Slot *s)
{
    int d = s->district, c0 = d % HOOF_TOWN_COLS * MW, r0 = d / HOOF_TOWN_COLS * MH;
    Pool *keep_pool = pool;
    unsigned keep_count = object_count, keep_limit = object_limit;
    pool = &s->p;
    object_count = s->obj0 + s->obj_n;
    object_limit = s->obj0 + SLOT_OBJS;
    slot_building = 1;
    step_objects_reset();
    span_c0 = c0; span_c1 = c0 + MW;
    if (s->step < 2 * MH) {
        /* Half a row of ground a step. */
        span_r0 = r0 + s->step / 2; span_r1 = span_r0 + 1;
        span_c0 = c0 + (s->step & 1) * (MW / 2); span_c1 = span_c0 + MW / 2;
        town_terrain(); town_kerbs(); town_hedges(); town_decks();
    } else if (s->step < 2 * MH + KIT_STEPS) {
        /* An eighth of the kit a step: homes carry window boxes and chimneys
         * (docs/sequel/OPEN_WORLD.md 7.2), so a step stays short on the SH4. */
        unsigned n = hoof_town_kit_count(), part = (n + KIT_STEPS - 1) / KIT_STEPS, k = (unsigned)(s->step - 2 * MH);
        span_r0 = r0; span_r1 = r0 + MH;
        town_buildings(d, k * part, (k + 1) * part);
    } else if (s->step == 2 * MH + KIT_STEPS) {
        span_r0 = r0; span_r1 = r0 + MH;
        town_props(d);
    } else if (s->step == 2 * MH + KIT_STEPS + 1) {
        span_r0 = r0; span_r1 = r0 + MH;
        town_woodland(d);
    } else {
        sort_pool(&s->p, s->p.v, s->p.bucket, s->p.obj);
        {
            int i = (int)(s - slots);
            slot_runs[i] = (Runs){slot_run_obj[i], slot_run_end[i], SLOT_RUNS, 0, {0}};
            build_runs_of(&s->p, &slot_runs[i]);
        }
        if (s->p.n > slot_peak_tris) slot_peak_tris = s->p.n;
        if (getenv("F3_SLOT_DEBUG")) fprintf(stderr, "district %d: %u tris %u objects\n", d, s->p.n, object_count - s->obj0);
        s->state = SLOT_SHOWN;
    }
    span_c0 = 0; span_c1 = TW; span_r0 = 0; span_r1 = TH;
    slot_building = 0;
    s->obj_n = object_count - s->obj0;
    if (s->obj_n > slot_peak_objs) slot_peak_objs = s->obj_n;
    pool = keep_pool; object_count = keep_count; object_limit = keep_limit;
    ++s->step;
}

static void slot_begin(Slot *s, int d)
{
    s->district = d; s->state = SLOT_BUILDING; s->step = 0; s->obj_n = 0; s->p.n = 0; s->p.runs = NULL;
    slot_clear_objects(s);
}

/* Distance from a point to a district's rectangle. */
static int district_gap(int d, int x, int y)
{
    int x0 = d % HOOF_TOWN_COLS * MW * CELL, y0 = d / HOOF_TOWN_COLS * MH * CELL;
    int dx = x < x0 ? x0 - x : x > x0 + MW*CELL ? x - x0 - MW*CELL : 0;
    int dy = y < y0 ? y0 - y : y > y0 + MH*CELL ? y - y0 - MH*CELL : 0;
    return dx > dy ? dx : dy;
}

/* Keep the town districts nearest (x, y) built: SLOTS - 1 of them, one
 * slot spare to build the next. steps < 0 finishes every build now. */
void f3_field_stream(int x, int y, int steps)
{
    /* A new landform (a load, a new story): every district rebuilds. */
    static unsigned terrain_seen;
    if (terrain_seen != hoof_town_terrain_generation()) {
        terrain_seen = hoof_town_terrain_generation();
        for (int s = 0; s < SLOTS; ++s) {
            slots[s].state = SLOT_FREE;
            slots[s].district = -1;
            slot_clear_objects(&slots[s]);
        }
    }
    int want[HOOF_DISTRICTS], n = 0;
    for (int d = 1; d < HOOF_DISTRICTS; ++d) {
        if (!hoof_town_built(d)) continue;
        int gap = district_gap(d, x, y), at = n++;
        while (at && district_gap(want[at - 1], x, y) > gap) { want[at] = want[at - 1]; --at; }
        want[at] = d;
    }
    if (n > SLOTS - 1) n = SLOTS - 1;
    for (int i = 0; i < n; ++i) {
        int d = want[i], have = -1, free = -1;
        for (int s = 0; s < SLOTS; ++s) if (slots[s].state != SLOT_FREE && slots[s].district == d) have = s;
        if (have < 0) {
            for (int s = 0; s < SLOTS && free < 0; ++s) {
                int wanted = 0;
                for (int j = 0; j < n; ++j) if (slots[s].state != SLOT_FREE && slots[s].district == want[j]) wanted = 1;
                if (!wanted && slots[s].state != SLOT_BUILDING) free = s;
            }
            if (free < 0) for (int s = 0; s < SLOTS && free < 0; ++s) {
                int wanted = 0;
                for (int j = 0; j < n; ++j) if (slots[s].district == want[j]) wanted = 1;
                if (!wanted) free = s;   /* abandon a build nobody wants now */
            }
            if (free < 0) continue;
            slot_begin(&slots[free], d);
            have = free;
        }
        /* The district underfoot is built at once; the others a few steps
         * a frame. */
        Slot *s = &slots[have];
        int now = steps < 0 || district_gap(d, x, y) == 0 ? SLOT_STEPS : steps;
        while (s->state == SLOT_BUILDING && now-- > 0) slot_step(s);
        if (steps >= 0 && s->state == SLOT_BUILDING) break;   /* one build at a time */
    }
}

static void slots_init(void)
{
    base_objects = object_count;
    for (int s = 0; s < SLOTS; ++s) {
        slots[s] = (Slot){{slot_v[s], slot_b[s], slot_o[s], 0, SLOT_TRIS, {0},
#ifdef SLOT_PLANES
                           slot_pl[s]
#else
                           NULL
#endif
                           , NULL}, -1, SLOT_FREE, 0, base_objects + (unsigned)s * SLOT_OBJS, 0};
        slot_clear_objects(&slots[s]);
    }
    object_count = base_objects + SLOTS * SLOT_OBJS;
    /* The park's neighbours, as seen from its middle. */
    f3_field_stream(MW * CELL / 2, MH * CELL / 2, -1);
}

/* Does a slot hold district d (drawn, or being built)? */
static int town_district_shown(int d)
{
    for (int s = 0; s < SLOTS; ++s)
        if (slots[s].state != SLOT_FREE && slots[s].district == d) return 1;   /* shown or building */
    return 0;
}


static void draw_slots(int mode_from, int mode_to)
{
    for (int s = 0; s < SLOTS; ++s)
        if (slots[s].state == SLOT_SHOWN) draw_pool(&slots[s].p, mode_from, mode_to);
}
unsigned f3_field_slot_peak(void) { return slot_peak_tris; }
unsigned f3_field_base_triangles(void) { return world.n; }
unsigned f3_field_slot_cap(void) { return SLOT_TRIS; }
unsigned f3_field_slot_peak_objects(void) { return slot_peak_objs; }
unsigned f3_field_slot_object_cap(void) { return SLOT_OBJS; }
unsigned f3_field_base_cap(void) { return STATIC_TRIS; }

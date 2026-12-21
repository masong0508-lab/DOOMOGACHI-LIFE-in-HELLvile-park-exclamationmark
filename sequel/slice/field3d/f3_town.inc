/* The town around the park (town.h) in the 3D field, built once with the
 * park (included by f3_field.c). Town ground is lean: runs of up to four
 * flat cells share one quad; banks and lake cells take two by two. Kit
 * buildings follow town.h's proportions and docs/ROOFS.md: a plinth,
 * walls, storey bands, windows on every face, the door and a sign on the
 * street side, a gable roof (rise 0.75 of the half span, eaves 5 out)
 * with gable walls, chimneys on terraces and the hall, a pyramid and a
 * clock on the tower. */

static int town_cell(int col, int row) { return col >= MW || row >= MH; }
static int lakeish(char t) { return t == '~' || t == 'w'; }
static char tile_at(int col, int row)
{
    return col < 0 || row < 0 || col >= TW || row >= TH ? ' ' : tile[row][col];
}

static uint8_t town_paint(char t)
{
    switch (t) {
    case 'r': return RAMP(STONE,3);
    case '=': case 'B': return RAMP(PEACH,6);
    case ':': return RAMP(STONE,5);
    case ',': return RAMP(PEACH,5);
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
static void town_flat(int col, int end, int row)
{
    char t = tile[row][col];
    float x0 = col*CELL, x1 = (end+1)*CELL, y0 = row*CELL, y1 = y0 + CELL;
    begin_object(O_GROUND, x0, y0, x1, y1, 0);
    CULL_UP();
    int tex = town_tex(t);
    material(tex, M_OPAQUE, tex == F3T_GRASS ? RAMP(BONE,7) : town_paint(t), tex == F3T_GRASS ? 56 : 64);
    float up[3] = {0, 0, 1};
    WV v[4];
    for (int k = 0; k < 4; ++k) {
        float x = (k == 1 || k == 2) ? x1 : x0, y = k >= 2 ? y1 : y0;
        v[k] = vert(x, y, 0, x / uv_scale, y / uv_scale, up, ground_ao(x, y) * tint_noise(x, y));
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
    begin_object(O_GROUND, col*CELL, row*CELL, (col+1)*CELL, (row+1)*CELL, 0);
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

static void town_terrain(void)
{
    for (int row = 0; row < TH; ++row)
        for (int col = 0; col < TW;) {
            char t = tile[row][col];
            if (!town_cell(col, row) || t == ' ') { ++col; continue; }
            int near_water = 0;
            for (int dr = -1; dr <= 1; ++dr) for (int dc = -1; dc <= 1; ++dc)
                if (lakeish(tile_at(col + dc, row + dr))) near_water = 1;
            if (near_water) {
                int open = 1;
                for (int dr = -1; dr <= 1; ++dr) for (int dc = -1; dc <= 1; ++dc)
                    if (!lakeish(tile_at(col + dc, row + dr))) open = 0;
#ifdef F3_LOD
                (void)open;
                town_shaped(col, row, 1);   /* the Dreamcast's mesh RAM */
#else
                town_shaped(col, row, open ? 1 : 2);
#endif
                ++col;
                continue;
            }
            int end = col;
            while (end + 1 < TW && end - col < 3 && tile[row][end+1] == t && town_cell(end+1, row)) {
                int wet = 0;
                for (int dr = -1; dr <= 1; ++dr) for (int dc = -1; dc <= 1; ++dc)
                    if (lakeish(tile_at(end + 1 + dc, row + dr))) wet = 1;
                if (wet) break;
                ++end;
            }
            town_flat(col, end, row);
            col = end + 1;
        }
    /* The Mere's surface over runs of open water and decks. */
    for (int row = 0; row < TH; ++row)
        for (int col = 0; col < TW;) {
            if (!town_cell(col, row) || !lakeish(tile[row][col])) { ++col; continue; }
            int end = col;
            while (end + 1 < TW && end - col < 3 && lakeish(tile[row][end+1])) ++end;
            float x0 = col*CELL, x1 = (end+1)*CELL, y0 = row*CELL, y1 = (row+1)*CELL;
            begin_object(O_GROUND, x0, y0, x1, y1, HOOF_LAKE_SURFACE);
            material(F3T_WATER, M_WATER, RAMP(SKY,4), 48);
            float up[3] = {0, 0, 1};
            P3 w[4] = {{x0,y0,HOOF_LAKE_SURFACE}, {x1,y0,HOOF_LAKE_SURFACE}, {x1,y1,HOOF_LAKE_SURFACE}, {x0,y1,HOOF_LAKE_SURFACE}};
            poly(w, 4, up, 1);
            col = end + 1;
        }
}

/* Kerb stones where the high street meets its pavements. */
static void town_kerbs(void)
{
    for (int row = 0; row < TH; ++row) for (int col = 0; col < TW; ++col) {
        if (!town_cell(col, row) || tile[row][col] != 'r') continue;
        float x0 = col*CELL, x1 = x0 + CELL, y0 = row*CELL, y1 = y0 + CELL;
#ifdef F3_LOD
        begin_object(O_KERB, x0, y0, x1, y1, 4);
#else
        begin_object(O_GROUND, x0, y0, x1, y1, 4);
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
    for (int row = 0; row < TH; ++row)
        for (int col = 0; col < TW;) {
            if (!town_cell(col, row) || tile[row][col] != '#') {
                if (town_cell(col, row) && tile[row][col] == 'T') {
                    float wx = col*CELL + CELL/2, wy = row*CELL + CELL/2;
                    tree(wx, wy, 0, (col + row*3) & 3);
                }
                ++col;
                continue;
            }
            int end = col;
            while (end + 1 < TW && town_cell(end + 1, row) && tile[row][end+1] == '#') ++end;
            hedge(col, end, row);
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
static void kit_pane(float x0, float x1, float y, float z0, float z1, float dir, uint8_t trim)
{
    float n[3] = {0, dir, 0}, fy = y + dir * 1.0f, gy = y + dir * 1.5f;
    material(F3T_WOOD, M_OPAQUE, trim, 32);
    P3 f[4] = {{x0-3,fy,z0-3}, {x1+3,fy,z0-3}, {x1+3,fy,z1+3}, {x0-3,fy,z1+3}};
    if (dir < 0) { P3 s = f[1]; f[1] = f[3]; f[3] = s; }
    poly(f, 4, n, 1);
    material(F3T_GLASS, M_OPAQUE, RAMP(BONE,7), 32);
    cur_emit = 1;
    P3 g[4] = {{x0,gy,z0}, {x1,gy,z0}, {x1,gy,z1}, {x0,gy,z1}};
    if (dir < 0) { P3 s = g[1]; g[1] = g[3]; g[3] = s; }
    poly(g, 4, n, 1);
    cur_emit = 0;
    remember_glow((x0 + x1) / 2, y + 4 * dir, (z0 + z1) / 2, (x1 - x0) * 2.2f);
}
static void kit_side_pane(float x, float y0, float y1, float z0, float z1, float out)
{
    material(F3T_GLASS, M_OPAQUE, RAMP(BONE,7), 32);
    cur_emit = 1;
    float n[3] = {out, 0, 0}, xx = x + out * 1.5f;
    P3 g[4] = {{xx,y0,z0}, {xx,y1,z0}, {xx,y1,z1}, {xx,y0,z1}};
    if (out < 0) { P3 s = g[1]; g[1] = g[3]; g[3] = s; }
    poly(g, 4, n, 1);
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
            if (!(s == 0 && (shop || by_door)))
                kit_pane(cx - 11, cx + 11, street, z + 23, z + 45, dir, trim);
            if (!(s == 0 && by_door && 0)) kit_pane(cx - 11, cx + 11, back, z + 23, z + 45, -dir, trim);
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
        cur_emit = 0.6f;
        P3 g[4] = {{x0+10,gy,12}, {x1-10,gy,12}, {x1-10,gy,40}, {x0+10,gy,40}};
        if (dir < 0) { P3 s = g[1]; g[1] = g[3]; g[3] = s; }
        poly(g, 4, n, 1);
        cur_emit = 0;
        material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,2), 32);
        box(x0 + 4, x1 - 4, dir > 0 ? street : street - 3, dir > 0 ? street + 3 : street, 44, 56);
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
        box(d - 17, d + 17, fy0, fy1, 8, HOOF_KIT_DOOR_H + 4);
        material(F3T_WOOD, M_OPAQUE, shop ? RAMP(MINT,3) : RAMP(WOOD,2), 24);
        box(d - 14, d + 14, fy0 + dir * 0.5f, fy1 + dir * 0.5f, 8, HOOF_KIT_DOOR_H);
        kit_pane(d - 8, d + 8, street + dir * 0.5f, 26, 38, dir, trim);
        material(F3T_STONE, M_OPAQUE, RAMP(STONE,6), 24);
        box(d - 19, d + 19, dir > 0 ? street : street - 8, dir > 0 ? street + 8 : street, 0, 4);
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

static void town_props(void)
{
    for (unsigned i = 0; i < hoof_town_prop_count(); ++i) {
        const HoofProp *p = hoof_town_prop(i);
        float x = p->x, y = p->y;
        switch (p->kind) {
        case HOOF_PROP_LAMP:
            begin_object(O_LAMP, x - 10, y - 10, x + 10, y + 10, 62);
            lantern(x, y, 0, 1);
            break;
        case HOOF_PROP_BENCH:
            begin_object(O_BENCH, x - 24, y - 8, x + 24, y + 8, 24);
            material(F3T_STONE, M_OPAQUE, RAMP(MINT,1), 16);
            for (int f = -14; f <= 14; f += 28) {
                box(x + f - 2, x + f + 2, y - 5, y + 4, 0, 10);
                box(x + f - 1, x + f + 1, y - 6, y - 3, 7, 22);
            }
            material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,5), 24);
            box(x - 21, x + 21, y - 4, y + 5, 9, 11);
            box(x - 20, x + 20, y - 7, y - 4, 13, 21);
            break;
        case HOOF_PROP_GATEPOST:
            begin_object(O_LAMP, x - 10, y - 10, x + 10, y + 10, 44);
            material(F3T_STONE, M_OPAQUE, RAMP(STONE,5), 24);
            box(x - 7, x + 7, y - 7, y + 7, 0, 36);
            material(F3T_STONE, M_OPAQUE, RAMP(BONE,7), 24);
            box(x - 9, x + 9, y - 9, y + 9, 36, 41);
            cylinder(x, y, 41, 46, 5, 0.5f, 6, 0);
            break;
        default:
            begin_object(O_GROUND, x - 6, y - 6, x + 6, y + 6, 14);
            material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,3), 24);
            cylinder(x, y, -6, 12, 3.5f, 3, 6, 1);
            break;
        }
    }
}

/* Footbridge and jetty decks: boards on posts, rails over open water. */
static void town_decks(void)
{
    for (int row = 0; row < TH; ++row) for (int col = 0; col < TW; ++col) {
        if (!town_cell(col, row) || tile[row][col] != 'w') continue;
        float x0 = col*CELL, x1 = x0 + CELL, y0 = row*CELL, y1 = y0 + CELL;
        int wet_w = tile_at(col - 1, row) == '~', wet_e = tile_at(col + 1, row) == '~';
        float l = wet_w ? x0 + 8 : x0, r = wet_e ? x1 - 8 : x1;
        begin_object(O_GROUND, l - 4, y0, r + 4, y1, 22);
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

static void town_buildings(void)
{
    for (unsigned i = 0; i < hoof_town_kit_count(); ++i) kit3d(hoof_town_kit(i));
}

/* Woodland cards past every district side that faces no built district,
 * so the town sits in woods that fade into the fog. */
static void town_woodland(void)
{
    material(F3T_LEAF, M_CUTOUT, RAMP(MINT,3), 64);
    for (int d = 0; d < HOOF_DISTRICTS; ++d) {
        if (!hoof_town_built(d)) continue;
        int cc = d % HOOF_TOWN_COLS, cr = d / HOOF_TOWN_COLS;
        float x0 = cc * MW * CELL, y0 = cr * MH * CELL, x1 = x0 + MW * CELL, y1 = y0 + MH * CELL;
        for (int side = 0; side < 4; ++side) {
            int nc = cc + (side == 1) - (side == 3), nr = cr + (side == 2) - (side == 0);
            if (nc >= 0 && nr >= 0 && nc < HOOF_TOWN_COLS && nr < HOOF_TOWN_ROWS &&
                hoof_town_built(nr * HOOF_TOWN_COLS + nc)) continue;
            if (d == HOOF_DISTRICT_PARK) continue;   /* woodland() rings the park */
            int along_x = side == 0 || side == 2, n = along_x ? 34 : 26;
#ifdef F3_LOD
            n /= 2;
#endif
            for (int i = 0; i < n; ++i) {
                float t = (i + 0.5f) / n, s = 80 + (i * 29 % 50), off = 130 + (i * 53 % 90);
                float x = along_x ? x0 + (x1 - x0) * t : (side == 1 ? x1 + off : x0 - off);
                float y = along_x ? (side == 0 ? y0 - off : y1 + off) : y0 + (y1 - y0) * t;
                begin_object(O_TREE, x - s, y - s, x + s, y + s, s);
                card(x, y, -2, s, s * 1.1f, 0, 0, 1, 1);
                if (!along_x) card_x(x, y, -2, s, s * 1.1f);
            }
        }
    }
}

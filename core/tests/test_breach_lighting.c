/* Shared Breach art checks run against the live map and native viewport. */
#include "test.h"

TEST(breach_lamps_are_bound_to_the_map)
{
    int id, lit = 0, unchanged = 0;
    for (id = MAPID_VAPE_CELLAR; id < MAPID_COUNT; id++) {
        const DoomoMapDef *d = doomo_maps[id];
        int i;
        if (!d || d->kind == MAP_OVERWORLD) continue;
        map_load_def(d);
        /* Capture the usual exit marking and initial mover positions first. */
        static DoomoCell baseline[DOOMO_MAP_MAX_W * DOOMO_MAP_MAX_H];
        memcpy(baseline, doomo_map.cells, sizeof baseline);
        map_load(id);
        for (i = 0; i < d->w * d->h; i++) {
            DoomoCell c = doomo_map.cells[i];
            int a = baseline[i].light ? baseline[i].light : d->ambient;
            int b = c.light ? c.light : d->ambient;
            if (a != b) {
                CHECK(id <= MAPID_HELLVILE_UNDERBELLY || id == MAPID_BONE_CAPITAL);
                CHECK(!c.wall && !(c.flags & (CELL_SECRET | CELL_DOOR | CELL_LIFT)));
                CHECK(b > a && b <= 15);
                lit++;
            } else unchanged++;
            c.light = baseline[i].light;
            CHECK(memcmp(&c, &baseline[i], sizeof c) == 0);
        }
    }
    CHECK(lit > 0 && unchanged > lit);
    map_load(MAPID_GRAVEYARD_SHIFT);
    CHECK_EQ(map_cell(&doomo_map, 15, 45)->light, 15);
    CHECK_EQ(map_cell(&doomo_map, 16, 45)->light, 13);
    CHECK_EQ(map_cell(&doomo_map, 17, 45)->light, 11);
    /* The picket fence at (15,44) blocks the far grass and the
     * diagonal into the gate, preserving their authored levels. */
    CHECK_EQ(map_cell(&doomo_map, 15, 43)->light, 9);
    CHECK_EQ(map_cell(&doomo_map, 16, 44)->light, 10);
}

TEST(breach_tint_is_uniform_and_clipped)
{
    DoomoView3D v;
    uint8_t before[96 * 64];
    const uint8_t *tint = palette_tint_blend(TINT_RED, 8);
    int x, y, changed = 0;
    map_load(MAPID_GRAVEYARD_SHIFT);
    memset(&v, 0, sizeof v);
    v.map = &doomo_map;
    v.x = INT2FIX(17 * 64 + 32);
    v.y = INT2FIX(47 * 64 + 32);
    v.z = INT2FIX(DOOMO_EYE_HEIGHT);
    v.angle = 3072;
    v.vx = 8; v.vy = 4; v.vw = 96; v.vh = 64;
    v.player_sprite = -1;
    plat_clear(PAL_UI_MINT);
    plat_view3d(&v);
    for (y = 0; y < v.vh; y++)
        memcpy(before + y * v.vw, &nat_fb[(y + v.vy) * nat_w + v.vx], v.vw);
    v.tint = TINT_RED;
    v.tint_level = 8;
    plat_view3d(&v);
    for (y = 0; y < nat_h; y++) {
        for (x = 0; x < nat_w; x++) {
            if (x >= v.vx && x < v.vx + v.vw && y >= v.vy && y < v.vy + v.vh) {
                uint8_t c = before[(y - v.vy) * v.vw + x - v.vx];
                CHECK_EQ(nat_fb[y * nat_w + x], tint[c]);
                changed += c != tint[c];
            } else CHECK_EQ(nat_fb[y * nat_w + x], PAL_UI_MINT);
        }
    }
    CHECK(changed > 0);
}

TEST(breach_north_wall_casts_a_floor_shadow_but_not_on_water)
{
    static DoomoMap room;
    DoomoView3D v;
    uint8_t before[128 * 40];
    DoomoCell *caster;
    int x, y, i, dim = 0;
    memset(&room, 0, sizeof room);
    room.w = room.h = 10;
    room.ambient = 15;
    for (i = 0; i < 100; i++) {
        room.cells[i].ceil_h = 16;
        room.cells[i].floor_tex = TEX_COBBLE;
        room.cells[i].ceil_tex = DOOMO_TEX_SKY;
    }
    memset(&v, 0, sizeof v);
    v.map = &room;
    v.x = INT2FIX(2 * 64 + 32);
    v.y = INT2FIX(5 * 64 + 8);
    v.z = INT2FIX(DOOMO_EYE_HEIGHT);
    v.vw = 128;
    v.vh = 80;
    v.player_sprite = -1;
    plat_view3d(&v);
    for (y = 40; y < 80; y++)
        memcpy(before + (y - 40) * v.vw, nat_fb + y * nat_w, v.vw);
    caster = &room.cells[4 * room.w + 4];
    caster->wall = TEX_BONE_WALL;
    plat_view3d(&v);
    /* The right half looks south of the caster. Only illumination can
     * change there, not the geometry intersected by those rays. */
    for (y = 40; y < 80; y++)
        for (x = 64; x < 128; x++) {
            int a = palette_luma(before[(y - 40) * v.vw + x]);
            int b = palette_luma(nat_fb[y * nat_w + x]);
            CHECK(b <= a);
            dim += b < a;
        }
    CHECK(dim > 10);
    for (i = 0; i < 100; i++) room.cells[i].flags = CELL_WATER;
    plat_view3d(&v);
    for (y = 40; y < 80; y++)
        CHECK(memcmp(before + (y - 40) * v.vw + 64, nat_fb + y * nat_w + 64, 64) == 0);
}

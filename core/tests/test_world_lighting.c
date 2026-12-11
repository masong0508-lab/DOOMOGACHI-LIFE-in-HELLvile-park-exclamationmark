/* Read the renderer's chosen palette row independently of the material. */
#include "test.h"

static uint8_t levels[16][256];

static void show_light_levels(void)
{
    for (int i = 0; i < 16; ++i) memset(levels[i], i, sizeof(levels[i]));
    doomo_colormap = levels;
}

TEST(world_lighting_tracks_wall_normals_across_camera_turns)
{
    DoomoMap m = { .w = 3, .h = 3 };
    DoomoView3D view = { .map = &m, .x = 96 << 16, .y = 96 << 16,
                         .z = 32 << 16, .vx = 8, .vy = 8, .vw = 64, .vh = 64 };
    const uint8_t (*saved)[256] = doomo_colormap;
    static const int ambient[] = { 12, 6, 0 };
    static const int expect[3][4] = { {11,10,7,6}, {10,9,8,7}, {11,10,7,6} };
    int seen[3][4];
    for (int i = 0; i < 9; i++)
        m.cells[i] = (DoomoCell){ .wall = TEX_WOOD_WALL, .floor_tex = TEX_PATH,
                                 .ceil_tex = TEX_WOOD_FLOOR, .ceil_h = 8, .light = 9 };
    m.cells[4].wall = 0;
    show_light_levels();
    for (int a = 0; a < 3; ++a) {
        m.ambient = (uint8_t)ambient[a];
        for (int dir = 0; dir < 4; ++dir) {
            view.angle = (int16_t)(dir * 1024);
            plat_view3d(&view);
            seen[a][dir] = nat_fb[40 * nat_w + 40];
        }
    }
    doomo_colormap = saved;
    for (int a = 0; a < 3; ++a)
        for (int dir = 0; dir < 4; ++dir) CHECK_EQ(seen[a][dir], expect[a][dir]);
}

TEST(world_lighting_casts_short_shadows_onto_lower_ground)
{
    DoomoMap m = { .w = 4, .h = 4 };
    DoomoOverworldView view = { .map = &m, .cx = 128 << 16, .cy = 128 << 16,
                               .vx = 7, .vy = 9, .vw = 64, .vh = 64, .daylight = 15 };
    const uint8_t (*saved)[256] = doomo_colormap;
    /* A wall at (1,1). Sample its south edge, east edge, southeast
     * corner, and the first clear pixel beyond each projected extent. */
    static const int xy[][2] = {{24,35}, {24,36}, {33,24}, {34,24}, {33,35}, {34,35}};
    static const int expect[] = {11,15,11,15,11,15};
    int seen[6], portal;
    for (int i = 0; i < 16; i++) m.cells[i].floor_tex = TEX_GRASS;
    m.cells[5].wall = TEX_WOOD_WALL;
    show_light_levels();
    plat_overworld(&view);
    for (int i = 0; i < 6; ++i)
        seen[i] = nat_fb[(view.vy + xy[i][1]) * nat_w + view.vx + xy[i][0]];
    m.cells[9].flags = CELL_PORTAL;
    plat_overworld(&view);
    portal = nat_fb[(view.vy + 35) * nat_w + view.vx + 24];
    doomo_colormap = saved;
    for (int i = 0; i < 6; ++i) CHECK_EQ(seen[i], expect[i]);
    CHECK_EQ(portal, 15);
}

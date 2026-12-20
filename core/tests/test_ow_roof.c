/* test_ow_roof.c - the town's roofs (doomo/ow_roof.h, docs/ROOFS.md):
 * every building in the overworld maps is one roof (its door cells carry
 * the building's roof texture and height, so no odd patch sits over a
 * door), every gable roof is a clean rectangle that every one of its
 * cells agrees on, and the landmark buildings get the roof they should. */
#include "test.h"
#include "doomo/ow_roof.h"

static const int town_maps[] = { MAPID_HAHALAND, MAPID_HAHALAND_INVADED, MAPID_HELLVILE, MAPID_PARK_UNITED };

static const DoomoCell *at(const DoomoMap *m, int x, int y) { return &m->cells[y * m->w + x]; }

TEST(ow_roof_buildings_are_one_roof)
{
    unsigned i;
    for (i = 0; i < sizeof(town_maps) / sizeof(town_maps[0]); i++) {
        const DoomoMap *m = &doomo_map;
        int x, y;
        if (!doomo_maps[town_maps[i]]) continue;
        map_load(town_maps[i]);
        for (y = 0; y < m->h; y++)
            for (x = 0; x < m->w; x++) {
                const DoomoCell *c = at(m, x, y);
                static const int8_t dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
                int d;
                if (!doomo_roof_wall_ok(c->wall) || c->ceil_h <= c->floor_h) continue;
                /* a building cell beside one of the same height has its roof */
                for (d = 0; d < 4; d++) {
                    int nx = x + dx[d], ny = y + dy[d];
                    const DoomoCell *n;
                    if (nx < 0 || ny < 0 || nx >= m->w || ny >= m->h) continue;
                    n = at(m, nx, ny);
                    if (!doomo_roof_wall_ok(n->wall) || n->ceil_h != c->ceil_h || n->floor_h != c->floor_h) continue;
                    if (n->floor_tex != c->floor_tex)
                        printf("map %d: roof patch at (%d,%d) tex %d beside (%d,%d) tex %d",
                                  town_maps[i], x, y, c->floor_tex, nx, ny, n->floor_tex), printf("\n");
                    CHECK(n->floor_tex == c->floor_tex);
                    if (test_failed_now()) return;
                }
            }
    }
}

TEST(ow_roof_gables_are_clean_rectangles)
{
    unsigned i;
    int gables = 0;
    for (i = 0; i < sizeof(town_maps) / sizeof(town_maps[0]); i++) {
        const DoomoMap *m = &doomo_map;
        int x, y;
        if (!doomo_maps[town_maps[i]]) continue;
        map_load(town_maps[i]);
        for (y = 0; y < m->h; y++)
            for (x = 0; x < m->w; x++) {
                DoomoRoof r;
                if (doomo_roof_at(m, x, y, &r) < OWROOF_GABLE_X) continue;
                gables++;
                if (!doomo_roof_exact(m, &r))
                    printf("map %d: ragged roof at (%d,%d) span %d..%d x %d..%d",
                              town_maps[i], x, y, r.x0, r.x1, r.y0, r.y1), printf("\n");
                CHECK(doomo_roof_exact(m, &r));
                CHECK(r.rise > 0 && r.rise <= 96);
                /* the surface: the eaves at 0, the ridge at the rise */
                if (r.kind == OWROOF_GABLE_X) {
                    CHECK_EQ(doomo_roof_z(&r, x * 64, r.y0 * 64), 0);
                    CHECK_EQ(doomo_roof_z(&r, x * 64, (r.y0 + r.y1 + 1) * 32), r.rise);
                } else {
                    CHECK_EQ(doomo_roof_z(&r, r.x0 * 64, y * 64), 0);
                    CHECK_EQ(doomo_roof_z(&r, (r.x0 + r.x1 + 1) * 32, y * 64), r.rise);
                }
                if (test_failed_now()) return;
            }
    }
    CHECK(gables > 200);
}

static int kind_at(int map, int x, int y, DoomoRoof *r)
{
    map_load(map);
    return doomo_roof_at(&doomo_map, x, y, r);
}

TEST(ow_roof_landmarks)
{
    DoomoRoof r;
    /* HaHaland: your cottage (pink tiles), the Town Hall, the church
     * (its gable to the street), the fun fair tents (door included) */
    CHECK_EQ(kind_at(MAPID_HAHALAND, 4, 6, &r), OWROOF_GABLE_X);
    CHECK(r.x0 == 3 && r.x1 == 6 && r.y0 == 3 && r.y1 == 6);
    CHECK_EQ(kind_at(MAPID_HAHALAND, 28, 6, &r), OWROOF_GABLE_X);
    CHECK(r.x0 == 26 && r.x1 == 33);
    CHECK_EQ(kind_at(MAPID_HAHALAND, 6, 26, &r), OWROOF_GABLE_X);
    CHECK(r.x0 == 3 && r.x1 == 10 && r.y0 == 19 && r.y1 == 26);
    /* a fence is no building, though it is a wall (the invaded town's
     * bone fences) */
    CHECK_EQ(kind_at(MAPID_HAHALAND_INVADED, 2, 30, &r), OWROOF_FLAT);
    CHECK_EQ(kind_at(MAPID_HAHALAND, 10, 41, &r), OWROOF_GABLE_X);
    CHECK(r.x0 == 9 && r.x1 == 12 && r.y0 == 39 && r.y1 == 41);
    /* the Wall, trees and hedges are no roofs; the Wall stays flat */
    CHECK_EQ(kind_at(MAPID_HAHALAND, 56, 20, &r), OWROOF_FLAT);
    CHECK_EQ(kind_at(MAPID_HAHALAND, 0, 0, &r), OWROOF_NONE);
    CHECK_EQ(kind_at(MAPID_HAHALAND, 2, 16, &r), OWROOF_NONE);
    /* Hellvile: a shack is pitched, the factory and the arena flat */
    CHECK_EQ(kind_at(MAPID_HELLVILE, 3, 37, &r), OWROOF_GABLE_X);
    CHECK_EQ(kind_at(MAPID_HELLVILE, 45, 7, &r), OWROOF_FLAT);
    CHECK_EQ(kind_at(MAPID_HELLVILE, 55, 25, &r), OWROOF_FLAT);
    /* the invaded town: the cottage door cell is under the cottage's roof */
    CHECK_EQ(kind_at(MAPID_HAHALAND_INVADED, 4, 6, &r), OWROOF_GABLE_X);
    CHECK(r.x0 == 3 && r.x1 == 6);
}

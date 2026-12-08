/* Workload must not remove an in-frustum resident from the PS1 visibility
 * mask or move the far plane across it. Include the actual production distance
 * selector, DDA and sprite-light filter; GC discards unrelated GPU functions. */
#include <stdio.h>
#include <string.h>

#ifndef VIEW_DISTANCE_SOURCE
#define VIEW_DISTANCE_SOURCE "../src/view3d.c"
#endif
#include VIEW_DISTANCE_SOURCE

GfxPerf g_perf;
int16_t g_world_wtop[DOOMO_MAP_MAX_W * DOOMO_MAP_MAX_H];
static DoomoMap map;
static int option_far, failures, checks;

int opt_get(int option) { (void)option; return option_far; }
/* This fixture casts east. The actual fixed-point DDA still runs. */
int isin(int angle) { (void)angle; return 0; }
int icos(int angle) { (void)angle; return 4096; }
int core_floor_z(const DoomoMap *m, int x, int y) { (void)m; (void)x; (void)y; return 0; }
int core_ceil_z(const DoomoMap *m, int x, int y) { (void)m; (void)x; (void)y; return 128; }

static void require(int ok, const char *what, int tick)
{
    ++checks;
    if (!ok) {
        if (failures < 8) printf("FAIL %s tick=%d selected=%d\n", what, tick, s_view_dist);
        ++failures;
    }
}

static void route(int far_option, int distance, int body_cell)
{
    const int32_t eye = (CELL + CELL / 2) << 16;
    DoomoBillboard body;
    option_far = far_option;
    /* Settle the explicit setting before changing the synthetic workload. */
    for (int tick = 0; tick < 8; ++tick) {
        g_perf.cpu_us = 10000;
        adapt_view_dist();
    }
    memset(&body, 0, sizeof body);
    body.x = (body_cell * CELL + 1) << 16;
    body.y = eye;
    body.flags = BB_FULLBRIGHT;   /* fog cannot make this body disappear */
    for (int tick = 0; tick < 128; ++tick) {
        int visible;
        /* Sustained pressure, recovery, then alternating pressure. None is
         * player input or a level request to change the draw distance. */
        g_perf.cpu_us = tick < 64 || (tick >= 96 && (tick & 1)) ? 45000 : 10000;
        adapt_view_dist();
        ++s_stamp;
        if (!s_stamp) { memset(s_vis, 0, sizeof s_vis); ++s_stamp; }
        s_nvis = 0;
        cast(eye, eye, 0, s_view_dist);
        (void)sprite_light(&body, &visible);
        require(visible, "fullbright resident removed by workload", tick);
        require((body.x - eye) < ((s_view_dist * CELL) << 16), "far plane crossed resident", tick);
        require(s_view_dist == distance, "explicit draw distance changed", tick);
    }
}

int main(void)
{
    memset(&map, 0, sizeof map);
    map.w = 32; map.h = 4; map.ambient = 15;
    s_map = &map;
    route(1, 18, 19);  /* 17.5 cells ahead, inside the normal view */
    route(0, 12, 13);  /* 11.5 cells ahead, inside the explicit Near view */
    printf("PS1 view distance: %d checks, %d failures; normal/Near under hot, cool and alternating frames\n",
           checks, failures);
    return failures ? 1 : 0;
}

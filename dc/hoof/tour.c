/* tour.c - Hoof's field view tour (make -C dc hoof-tour; HOOF_DC_TOUR).
 *
 * Instead of the game, the disc shows the eighteen views of the PS2 GS
 * preview (ps2/tests/hoof3d_preview.c: same walker positions, dusk, park
 * games and HUD bars), each first with the 2x indexed field and then with
 * the PVR field, and logs the time each frame took:
 *   "TOUR ready old|new NAME"   the view is on screen (a harness shot)
 *   "TOUR time NAME ..."        the PVR field's frames: SH4 work per frame
 *                               (mean, max), the field's own prepare and
 *                               send time, triangles, the PVR's render time
 * dc/hoof/tour.txt drives it in Flycast; tools/tour_sheet.py pairs the shots. */
#ifdef HOOF_DC_TOUR
#include <kos.h>
#include <string.h>
#include "dc_plat.h"
#include "hoof_dc.h"
#include "f3_pvr.h"
#include "park_view.h"
#include "slice.h"
#include "doomo/palette.h"
#include "doomo/sprites.h"
#include "game.h"

/* minute: the town clock (0: 8:00); weather: town.h. */
typedef struct { const char *name; int x, y, dusk, mode, minute, weather; } View;
static const View views[] = {
    {"home", 224, 905, 0, FREE_WALK, 0, 0}, {"avenue", 470, 880, 0, FREE_WALK, 0, 0},
    {"bandstand", 768, 930, 0, FREE_WALK, 0, 0}, {"market", 640, 790, 0, FREE_WALK, 0, 0},
    {"lab", 1240, 905, 0, FREE_WALK, 0, 0}, {"basin", 1120, 470, 0, FREE_WALK, 0, 0},
    {"pond", 168, 404, 0, FREE_WALK, 0, 0}, {"dusk", 640, 900, 1, FREE_WALK, 0, 0},
    {"slalom", 1120, 920, 0, SLALOM, 0, 0}, {"fireflies", 610, 292, 1, FIREFLIES, 0, 0},
    {"starfall", 1120, 510, 0, STARFALL, 0, 0}, {"southpond", 520, 930, 0, FREE_WALK, 0, 0},
    /* The town and the hours: High Street at noon, while the sun goes
     * down (both light sets blend), at night and in the rain. */
    {"street", 2336, 864, 0, FREE_WALK, 12*60, 0}, {"sunset", 2336, 864, 0, FREE_WALK, 18*60+15, 0},
    {"night", 2336, 864, 0, FREE_WALK, 22*60, 0}, {"mere-night", 864, 2016, 0, FREE_WALK, 23*60, 0},
    {"home-night", 224, 905, 0, FREE_WALK, 21*60, 0}, {"rain", 2336, 864, 0, FREE_WALK, 13*60, HOOF_WEATHER_RAIN},
};

static void hud(const char *place)
{
    plat_rect(0, 0, 240, 15, PAL_RAMP(RAMP_SKY, 1));
    plat_text(6, 4, place, PAL_RAMP(RAMP_MINT, 6));
    plat_text(122, 4, "Riley", PAL_UI_CREAM);
    plat_rect(0, 124, 240, 36, PAL_RAMP(RAMP_SKY, 1));
    plat_rect(0, 124, 240, 1, PAL_RAMP(RAMP_MINT, 6));
    plat_text(5, 129, "NEXT", PAL_RAMP(RAMP_CANDY, 7));
    plat_text(35, 129, "Walk the park", PAL_UI_CREAM);
}

static void frame(const View *v, int pvr, unsigned tick, uint32_t *work)
{
    static ParkPlay game;
    const DoomoImage *body = &doomo_art_frames[173];
    memset(&game, 0, sizeof game);
    game.mode = v->mode; game.dash = 1; game.dx = 8; game.ticks = (int)tick;
    if (v->mode != FREE_WALK) for (int i = 0; i < 4; ++i) {
        int type = v->mode == SLALOM ? GATE : v->mode == FIREFLIES ? FLY : STAR;
        int h = v->mode == SLALOM ? 16 : v->mode == FIREFLIES ? 14 + 31*(i&1) : 80 - 15*i;
        game.targets[i] = (ParkTarget){v->x - 99 + 66*i, v->y - 85 - 60*i, h, type + (i&1), 1};
    }
    unsigned stage = v->dusk && v->mode == FREE_WALK ? HOOF_CALL_EN_ROUTE : 0;
    uint32_t n0 = dc_mailbox.work_n, s0 = dc_mailbox.work_sum;
    plat_begin_frame();
    f3_hook_tick(); f3_hook_tick();
    plat_clear(PAL_BLACK);
    f3_ready = pvr;
    hoof_park_phase(8);
    hoof_park_view(v->x, v->y, body, 0, 0, stage, 0, 0, v->x < 400 && v->y > 800 ? body : NULL,
                   v->mode == FREE_WALK ? NULL : &game, 0);
    hud(v->name);
    dc_hoof_present();
    plat_end_frame();
    /* The tick's work up to its submission (main.c submit_frame). */
    uint32_t dn = dc_mailbox.work_n - n0;
    if (work) *work = dn ? (dc_mailbox.work_sum - s0) / dn : 0;
}

void dc_hoof_tour(void)
{
    enum { OLD_TICKS = 24, NEW_TICKS = 60 };
    int ready = f3_ready;
    hoof_game_init();
    dc_pacing_reset();
    dc_log("TOUR start");
    for (unsigned n = 0; n < sizeof views / sizeof views[0]; ++n) {
        const View *v = &views[n];
        hoof_life_tick = v->minute ? (unsigned)(v->minute - HOOF_LIFE_START_MIN) * HOOF_LIFE_TICKS_PER_MIN : 0;
        hoof_life_day = 0;
        while (v->weather && hoof_life_weather() != v->weather) ++hoof_life_day;
        f3_field_stream(v->x, v->y, -1);
        for (unsigned t = 0; t < OLD_TICKS; ++t) {
            frame(v, 0, t, NULL);
            if (t == 8) dc_logf("TOUR ready old %s", v->name);
        }
        uint32_t sum = 0, max = 0, prep = 0, emit = 0, rnd = 0, tris = 0, count = 0;
        for (unsigned t = 0; t < NEW_TICKS; ++t) {
            uint32_t w;
            frame(v, ready, t, &w);
            if (t >= 8) {
                pvr_stats_t ps;
                pvr_get_stats(&ps);
                sum += w; if (w > max) max = w;
                prep += f3_pvr_stats.prepare_us; emit += f3_pvr_stats.emit_us;
                rnd += (uint32_t)(ps.rnd_last_time / 1000); tris += f3_pvr_stats.field.triangles;
                ++count;
            }
            if (t == 30) dc_logf("TOUR ready new %s", v->name);
        }
        dc_logf("TOUR time %s work mean %u us max %u us; field prepare %u us send %u us; %u triangles; "
                "PVR render %u us", v->name, (unsigned)(sum / count), (unsigned)max, (unsigned)(prep / count),
                (unsigned)(emit / count), (unsigned)(tris / count), (unsigned)(rnd / count));
    }
    dc_log("TOUR done");
    for (;;) frame(&views[0], ready, 0, NULL);
}
#endif

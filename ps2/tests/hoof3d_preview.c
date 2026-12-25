/* Host preview of the Hoof GS field. For each named view it renders the
 * current indexed field (park_view.c, presented 2x like the PS2 port) and
 * the GS field (the real GIF packet through the host software GS), with
 * the same HUD bars, and writes them side by side as a 1280x480 PPM.
 * Usage: hoof3d_preview OUTDIR [views to draw] [first view]
 * It also prints triangle, vertex, packet and GS fill counts per view and
 * checks that every packet parses and ends on its EOP tag. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game2d.h"
#include "h3_soft_gs.h"
#include "../src/hoof3d/h3_hook.h"
#include "../../sequel/slice/park_view.h"
#include "../../sequel/slice/field3d/f3.h"
#include "../../sequel/slice/slice.h"
#include "../../sequel/slice/park_camera.h"
#include "doomo/palette.h"
#include "doomo/portrait.h"
#include "doomo/doomo.h"

const DoomoImage *hoof_preview_pose(unsigned id, unsigned direction, unsigned stride);
void hoof_preview_crowd(int x, int y, unsigned tick, int evening);

void h3_upload(unsigned tbp, unsigned w, unsigned h, const uint32_t *rgba) { h3soft_upload(tbp, w, h, rgba); }

static H3Qword packet[200000];
static uint32_t old_rgb[H3_H*H3_W];
static uint8_t sheet[H3_H][2*H3_W][3];

static uint32_t pal(uint8_t i)
{
    uint16_t c = doomo_palette[i];
    unsigned r = (c & 31) << 3, g = ((c >> 5) & 31) << 3, b = ((c >> 10) & 31) << 3;
    return r | g << 8 | b << 16;
}

static void hud(const char *place)
{
    plat_rect(0, 0, 240, 15, PAL_BLACK);
    plat_text(6, 4, place, PAL_RAMP(RAMP_MINT, 6));
    plat_text(122, 4, "Riley", PAL_UI_CREAM);
    plat_rect(0, 124, 240, 36, PAL_BLACK);
    plat_rect(0, 124, 240, 1, PAL_RAMP(RAMP_MINT, 6));
    plat_text(5, 129, "NEXT", PAL_RAMP(RAMP_CANDY, 7));
    plat_text(35, 129, "Walk the park", PAL_UI_CREAM);
}

/* minute: the town clock (0 = 11:00, or 13:00 in the town); day: picks the
 * weather (town_life.inc). */
typedef struct { const char *name; int x, y, dusk, mode, yaw, tilt, zoom, minute, weather; } View;

int main(int argc, char **argv)
{
    static const View views[] = {
        {"home", 224, 905, 0, FREE_WALK, 0, 0, 0, 0, 0}, {"avenue", 470, 880, 0, FREE_WALK, 0, 0, 0, 0, 0},
        {"bandstand", 768, 930, 0, FREE_WALK, 0, 0, 0, 0, 0}, {"market", 640, 790, 0, FREE_WALK, 0, 0, 0, 0, 0},
        {"lab", 1240, 905, 0, FREE_WALK, 0, 0, 0, 0, 0}, {"basin", 1120, 470, 0, FREE_WALK, 0, 0, 0, 0, 0},
        {"pond", 168, 404, 0, FREE_WALK, 0, 0, 0, 0, 0}, {"dusk", 640, 900, 1, FREE_WALK, 0, 0, 0, 0, 0},
        {"slalom", 1120, 920, 0, SLALOM, 0, 0, 0, 0, 0}, {"fireflies", 610, 292, 1, FIREFLIES, 0, 0, 0, 0, 0},
        {"starfall", 1120, 510, 0, STARFALL, 0, 0, 0, 0, 0}, {"southpond", 520, 930, 0, FREE_WALK, 0, 0, 0, 0, 0},
        {"bell", 700, 900, 0, FREE_WALK, 0, 0, 0, 0, 0},
        /* The orbit camera (park_camera.h): turned, tilted and zoomed
         * views of the same places, and the park's edges seen from inside. */
        {"home-east", 224, 905, 0, FREE_WALK, 1024, 0, 0, 0, 0},
        {"home-low", 224, 905, 0, FREE_WALK, 0, -256, 0, 0, 0},
        {"home-high", 224, 905, 0, FREE_WALK, 0, 256, 0, 0, 0},
        {"avenue-south", 470, 880, 0, FREE_WALK, 2048, 0, 0, 0, 0},
        {"avenue-west-low", 470, 880, 0, FREE_WALK, 3072, -200, -120, 0, 0},
        {"bandstand-orbit", 768, 930, 0, FREE_WALK, 600, 80, 0, 0, 0},
        {"bandstand-near", 768, 930, 0, FREE_WALK, 3500, -100, -256, 0, 0},
        {"market-far", 640, 790, 0, FREE_WALK, 300, 160, 256, 0, 0},
        {"lab-west", 1240, 905, 0, FREE_WALK, 3072, 0, 0, 0, 0},
        {"basin-high", 1120, 470, 0, FREE_WALK, 1700, 256, 256, 0, 0},
        {"pond-low", 168, 404, 0, FREE_WALK, 3400, -256, 0, 0, 0},
        {"dusk-south", 640, 900, 1, FREE_WALK, 2048, -120, 0, 0, 0},
        {"edge-south", 700, 1100, 0, FREE_WALK, 2048, -256, 0, 0, 0},
        {"edge-east", 1480, 600, 0, FREE_WALK, 1024, -256, 0, 0, 0},
        {"edge-west", 60, 600, 0, FREE_WALK, 3072, -256, 0, 0, 0},
        {"edge-north", 700, 60, 0, FREE_WALK, 0, -256, 0, 0, 0},
        /* The town around the park (docs/sequel/OPEN_WORLD.md). */
        {"town-gate", 1440, 864, 0, FREE_WALK, 0, 0, 0, 0, 0},
        {"high-street", 2336, 864, 0, FREE_WALK, 0, 0, 0, 0, 0},
        {"high-street-east", 2000, 900, 0, FREE_WALK, 1024, -60, 0, 0, 0},
        {"clock-square", 2336, 520, 0, FREE_WALK, 0, 0, 0, 0, 0},
        {"footbridge", 864, 1600, 0, FREE_WALK, 0, 0, 0, 0, 0},
        {"promenade", 864, 2016, 0, FREE_WALK, 0, 0, 0, 0, 0},
        {"edge-mere-south", 1100, 2000, 0, FREE_WALK, 2048, -40, 0, 0, 0},
        {"mere-dusk", 864, 1800, 1, FREE_WALK, 300, 60, 120, 0, 0},
        /* Phase 2: Ferry Lane and East Fields. */
        {"ferry-lane", 2400, 2016, 0, FREE_WALK, 0, 0, 0, 0, 0},
        {"st-cuddles", 2592, 1720, 0, FREE_WALK, 0, 0, 0, 0, 0},
        {"ferry-lane-east", 2100, 1980, 0, FREE_WALK, 1024, -60, 0, 0, 0},
        {"farm-lane", 3400, 870, 0, FREE_WALK, 0, 0, 0, 0, 0},
        {"survey-line", 4100, 1000, 0, FREE_WALK, 0, -80, 0, 0, 0},
        /* Phase 3: Survey Wood. */
        {"survey-wood", 59*64+32, 25*64, 0, FREE_WALK, 0, 0, 0, 0, 0},
        {"survey-hut", 65*64, 31*64+32, 0, FREE_WALK, 0, 40, 0, 0, 0},
        /* Phase 4: the river row. */
        {"riverside", 13*64+32, 40*64+32, 0, FREE_WALK, 0, 0, 0, 0, 0},
        {"mill-bridge", 36*64+32, 44*64+32, 0, FREE_WALK, 0, 0, 0, 0, 0},
        {"far-bank", 62*64, 50*64+32, 0, FREE_WALK, 0, 0, 0, 0, 0},
        /* The hours and the weather (daylight(), f3_field.c). */
        {"hour-0600", 470, 880, 0, FREE_WALK, 0, 0, 0, 6*60, 0},
        {"hour-0740", 224, 905, 0, FREE_WALK, 0, 0, 0, 7*60+40, 0},
        {"hour-1745", 2336, 864, 0, FREE_WALK, 0, 0, 0, 17*60+45, 0},
        {"hour-1835", 224, 905, 0, FREE_WALK, 0, 0, 0, 18*60+35, 0},
        {"hour-1930", 2336, 864, 0, FREE_WALK, 0, 0, 0, 19*60+30, 0},
        {"hour-2010", 640, 790, 0, FREE_WALK, 0, 0, 0, 20*60+10, 0},
        {"night-home", 224, 905, 0, FREE_WALK, 0, 0, 0, 22*60, 0},
        {"night-street", 2336, 864, 0, FREE_WALK, 0, 0, 0, 22*60, 0},
        {"night-mere", 864, 2016, 0, FREE_WALK, 0, 0, 0, 23*60, 0},
        {"rain-street", 2336, 864, 0, FREE_WALK, 0, 0, 0, 13*60, HOOF_WEATHER_RAIN},
        {"mist-avenue", 470, 880, 0, FREE_WALK, 0, 0, 0, 10*60, HOOF_WEATHER_FOG},
        {"rain-night", 640, 900, 0, FREE_WALK, 0, 0, 0, 21*60, HOOF_WEATHER_RAIN},
    };
    const char *out = argc > 1 ? argv[1] : ".";
    /* HOOF_SEED (hex): preview a save's landform (OPEN_WORLD.md 7.1). */
    const char *seed_text = getenv("HOOF_SEED");
    if (seed_text) {
        hoof_town_set_seed((uint32_t)strtoul(seed_text, NULL, 16));
        printf("terrain seed=%08x hash=%08x\n", (unsigned)hoof_town_seed(), (unsigned)hoof_town_height_hash());
    }
    int only = argc > 2 ? atoi(argv[2]) : (int)(sizeof views / sizeof views[0]);
    if (only < 1 || (size_t)only > sizeof views / sizeof views[0]) return 2;
    int first = argc > 3 ? atoi(argv[3]) : 0;
    if (first < 0 || first >= only) return 2;
    palette_init();
    hoof_park_prepare();
    for (unsigned i = 0; i < 40; ++i) hoof_park_ps2_tick();
    h3soft_reset();
    unsigned end = h3_field_init(0x2800, (uint64_t)0x1c0 | (uint64_t)0x2 << 24);
    printf("static triangles %u, texture blocks %u (%u KiB)\n", h3_field_static_triangles(),
           end - 0x2800, (end - 0x2800) / 4);
#ifdef H3_DEBUG
    { extern void h3_debug(void); if (getenv("H3DBG")) { h3_debug(); return 0; } }
#endif
    int bad = 0;
    for (int n = first; n < only; ++n) {
        const View *v = &views[n];
        ParkPlay game = {.mode = v->mode, .dash = 1, .dx = 8, .ticks = 12};
        if (v->mode != FREE_WALK) for (int i = 0; i < 4; ++i) {
            int type = v->mode == SLALOM ? GATE : v->mode == FIREFLIES ? FLY : STAR;
            int h = v->mode == SLALOM ? 16 : v->mode == FIREFLIES ? 14 + 31*(i&1) : 80 - 15*i;
            game.targets[i] = (ParkTarget){v->x - 99 + 66*i, v->y - 85 - 60*i, h, type + (i&1), 1};
        }
        const ParkPlay *play = v->mode == FREE_WALK ? NULL : &game;
        int story = !strcmp(v->name, "bell");
        unsigned stage = story ? HOOF_BELL_CLEAR : v->dusk && v->mode == FREE_WALK ? HOOF_CALL_EN_ROUTE : 0;
        unsigned dir = play ? 2 : 0, stride = play ? 8 : 0;
        const DoomoImage *body = hoof_preview_pose(0, dir, stride);
        const DoomoImage *mate = !play && v->x < 400 && v->y > 800 ? hoof_preview_pose(1, 0, 0) : NULL;
        /* Pass identical inputs through the production indexed fallback
         * and GS path, including the latter's dusk recolouring. */
        hoof_park_phase(stride);
        hoof_camera = (HoofCamera){0, v->yaw, v->tilt, v->zoom};
        /* The town's residents at 11:00 (13:00 on the town views), none in the park games. */
        hoof_life_day = 0;
        while (v->weather && hoof_life_weather() != v->weather) ++hoof_life_day;
        unsigned tick = v->minute ? (unsigned)((v->minute + 1440 - HOOF_LIFE_START_MIN) % 1440 * HOOF_LIFE_TICKS_PER_MIN) :
                        v->x >= 1536 || v->y >= 1152 ? 9000u : 5400u;
        hoof_life_tick = tick;
        if (!play) hoof_preview_crowd(v->x, v->y, tick, v->dusk || hoof_life_light() >= HOOF_LIGHT_DUSK);
        else hoof_crowd_count = 0;
        for (int native = 0; native < 2; ++native) {
            h3_gs_ready = native;
            hoof_park_view(v->x, v->y, body, story, story ? HOOF_ROUTE_CHALK : 0,
                           stage, 0, dir, mate, play, 0);
            if (h3_view_pending != native) return 1;
        }
        H3View hv = h3_last_view;
        /* Evening comes from the view or from the town's clock (town.h). */
        int dusk = v->dusk || (!play && hoof_life_light() >= HOOF_LIGHT_DUSK);
        if (!hv.resident || !hv.resident->uid || hv.dusk != dusk ||
            hv.resident->w != BODYSPR_W || hv.resident->h != BODYSPR_H ||
            hv.resident != (dusk ? hoof_park_evening_pose(body) : body) ||
            hv.housemate != (dusk && mate ? hoof_park_evening_pose(mate) : mate) ||
            (mate && !memcmp(body->pix, mate->pix, BODYSPR_W * BODYSPR_H)) ||
            (dusk && !memcmp(body->pix, hv.resident->pix, BODYSPR_W * BODYSPR_H))) {
            fprintf(stderr, "%s: wrong field pose\n", v->name);
            return 1;
        }
        hud(v->name);
        /* Old: the indexed frame at 2x, integer fit with the matte. */
        for (int y = 0; y < H3_H; ++y) for (int x = 0; x < H3_W; ++x) {
            int sx = (x - 80) / 2, sy = (y - 80) / 2;
            old_rgb[y*H3_W+x] = (x >= 80 && x < 560 && y >= 80 && y < 400)
                ? pal(ps2_indexed_fb[sy*240+sx]) : (12u | 9u << 8 | 20u << 16);
        }
        /* New: the GS field, then the HUD bars at 2x over full-width ink. */
        H3Packet p;
        h3_packet_reset(&p, packet, sizeof packet / sizeof packet[0]);
        H3Stats st;
        f3_field_stream(v->x, v->y, -1);   /* the districts near this view, built now */
        h3_field_frame(&p, &hv, &st);
        h3_finish(&p);
        memset(h3soft_frame, 0, sizeof h3soft_frame);
        h3soft_reset();
        if (getenv("PICKX")) { h3soft_pick_x = atoi(getenv("PICKX")); h3soft_pick_y = atoi(getenv("PICKY")); }
        if (p.overflow || !h3soft_run(packet, p.used)) { fprintf(stderr, "%s: bad packet\n", v->name); bad = 1; }
        /* Edge views look out past the park: with back faces culled they draw
         * about 600-800 triangles, so they need fewer; coverage is still full. */
        if (h3soft_tris < (strncmp(v->name, "edge-", 5) ? 1000 : 400) || h3soft_pixels < H3_W * (H3_VIEW_BOTTOM - H3_VIEW_TOP)) {
            fprintf(stderr, "%s: missing native triangle field\n", v->name);
            bad = 1;
        }
        uint32_t ink = pal(PAL_BLACK);
        for (int y = 0; y < H3_H; ++y) for (int x = 0; x < H3_W; ++x) {
            int top = y < H3_VIEW_TOP, bottom = y >= H3_VIEW_BOTTOM;
            if (!top && !bottom) continue;
            uint32_t c = ink;
            int sx = (x - 80) / 2;
            if (x >= 80 && x < 560) {
                if (top && y >= 16) c = pal(ps2_indexed_fb[((y - 16) / 2) * 240 + sx]);
                if (bottom && y < H3_VIEW_BOTTOM + 72) c = pal(ps2_indexed_fb[(124 + (y - H3_VIEW_BOTTOM) / 2) * 240 + sx]);
            }
            h3soft_frame[y*H3_W+x] = c;
        }
#ifdef H3_DEBUG
        if (getenv("PICKX")) { extern int h3_dbg_tri; printf("pick tri %lu\n", h3soft_pick); h3_dbg_tri = (int)h3soft_pick - 1; h3_packet_reset(&p, packet, 200000); h3_field_frame(&p, &hv, &st); h3_dbg_tri = -1; }
#endif
        if (st.triangles > 12000 || p.used > 96 * 1024) { fprintf(stderr, "%s: over the field budget\n", v->name); bad = 1; }
        printf("%-10s tris %5u (clipped %3u) verts %6u qwords %6u fill %7lu px (%.2f screens)\n",
               v->name, st.triangles, st.clipped, st.vertices, p.used, h3soft_pixels,
               h3soft_pixels / (double)(H3_W * (H3_VIEW_BOTTOM - H3_VIEW_TOP)));
        for (int y = 0; y < H3_H; ++y) for (int x = 0; x < H3_W; ++x) {
            uint32_t a = old_rgb[y*H3_W+x], b = h3soft_frame[y*H3_W+x];
            for (int k = 0; k < 3; ++k) { sheet[y][x][k] = (uint8_t)(a >> (8*k)); sheet[y][H3_W+x][k] = (uint8_t)(b >> (8*k)); }
        }
        char path[512];
        snprintf(path, sizeof path, "%s/%s.ppm", out, v->name);
        FILE *f = fopen(path, "wb");
        if (!f) return 2;
        fprintf(f, "P6\n%d %d\n255\n", 2*H3_W, H3_H);
        fwrite(sheet, 1, sizeof sheet, f);
        fclose(f);
    }
    printf("park %u triangles (cap %u), largest town district %u (slot cap %u)\n", f3_field_base_triangles(),
           f3_field_base_cap(), f3_field_slot_peak(), f3_field_slot_cap());
    printf("district objects: most %u of %u\n", f3_field_slot_peak_objects(), f3_field_slot_object_cap());
    if (f3_field_base_triangles() >= f3_field_base_cap() || f3_field_slot_peak() >= f3_field_slot_cap() ||
        f3_field_slot_peak_objects() >= f3_field_slot_object_cap()) {
        fprintf(stderr, "a static pool is full\n"); bad = 1;
    }
    return bad;
}

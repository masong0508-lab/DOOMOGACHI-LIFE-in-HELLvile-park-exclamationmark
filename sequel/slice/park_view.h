#ifndef HOOF_PARK_VIEW_H
#define HOOF_PARK_VIEW_H

#include "doomo/types.h"
#include "park_play.h"

void hoof_park_prepare(void);
void hoof_park_phase(unsigned stride);
#if defined(DOOMO_PLATFORM_PS2) && defined(DOOMO_HOOF_SLICE)
void hoof_park_ps2_tick(void);
#ifdef HOOF_PS2_POLYGON_PREVIEW
/* Diagnostic only: projected convex world surfaces in painter order, with the field
 * scissor [0,240) x [top,bottom). Vertices may be outside the scissor and
 * are valid only during the callback. The indexed renderer still runs. */
typedef struct { int x, y; } HoofParkPoint;
typedef void (*HoofParkPolygonSink)(const HoofParkPoint *, int, uint8_t, int, int);
void hoof_park_polygon_preview(HoofParkPolygonSink sink);
#endif
#endif

/* Shared with the wardrobe so the fitting matches Night Call field art. */
const DoomoImage *hoof_park_evening_pose(const DoomoImage *source);

/* Draw the 240-wide walking viewport from the resident's world position. */
void hoof_park_view(int world_x, int world_y, const DoomoImage *resident, int shelter_supplied, unsigned route_stage, unsigned call_stage, int escorting, int facing, const DoomoImage *housemate, const ParkPlay *play, int lift);

/* The game kept this page's HUD bands from an identical earlier frame
 * (game.c, GBA): the field leaves the bands alone. */
extern int hoof_park_hud_kept;
#endif

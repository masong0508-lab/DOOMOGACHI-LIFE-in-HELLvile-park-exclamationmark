#ifndef HOOF_PARK_VIEW_H
#define HOOF_PARK_VIEW_H

#include "doomo/types.h"
#include "park_play.h"

void hoof_park_prepare(void);
void hoof_park_phase(unsigned stride);
#if defined(DOOMO_PLATFORM_PS2) && defined(DOOMO_HOOF_SLICE)
void hoof_park_ps2_tick(void);
#endif

/* Shared with the wardrobe so the fitting matches Night Call field art. */
const DoomoImage *hoof_park_evening_pose(const DoomoImage *source);

/* Draw the 240-wide walking viewport from the resident's world position. */
void hoof_park_view(int world_x, int world_y, const DoomoImage *resident, int shelter_supplied, unsigned route_stage, unsigned call_stage, int escorting, int facing, const DoomoImage *housemate, const ParkPlay *play, int lift);

#endif

/* The GTE field replaces park_view.c's software field on PS1 builds made
 * with HOOF_PS1_FIELD=gte3d (opt-in). park_view.c is compiled with its
 * entry points renamed *_soft (still used for its shared tables and
 * helpers); these wrappers record the view for p3_build. */
#include "p3.h"
#include "../../../slice/park_view.h"
#include "../../../slice/slice.h"
#include "../../../slice/park_camera.h"

extern volatile uint32_t g_loop_frames;

/* Dec 23: the 3D field draws the whole town (district slots,
 * p3_town.inc), so the software field is no longer linked into this
 * build: its code, window tables and strip cache are left out (about
 * 130 KB of RAM). */
void hoof_park_prepare(void) { }

void hoof_park_view(int x, int y, const DoomoImage *resident, int supplied, unsigned route_stage,
                    unsigned call_stage, int escorting, int facing, const DoomoImage *housemate,
                    const ParkPlay *play, int lift)
{
    (void)supplied;
    hoof_camera_free = p3_ready;   /* the GTE field's camera orbits everywhere */
    if (!p3_ready) { p3_view_pending = 0; return; }
    /* The town clock's evening and night too (Dec 24), as on the other
     * 3D fields; a call or a park game keeps its own light. */
    int plain = call_stage == HOOF_CALL_EN_ROUTE || (play && play->mode != FREE_WALK);
    int dusk = call_stage == HOOF_CALL_EN_ROUTE || (play && play->mode == FIREFLIES)
        || (!plain && hoof_life_light() >= HOOF_LIGHT_DUSK);
    if (dusk) {
        resident = hoof_park_evening_pose(resident);
        housemate = hoof_park_evening_pose(housemate);
    }
    p3_last_view = (P3View){x, y, lift, facing, dusk, escorting, supplied, route_stage, call_stage,
                            g_loop_frames, resident, housemate, play,
                            hoof_camera.yaw, hoof_camera.tilt, hoof_camera.zoom, plain};
    p3_view_pending = 1;
}

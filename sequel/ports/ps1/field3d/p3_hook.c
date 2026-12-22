/* The GPU field replaces park_view.c's software field on PS1 builds made
 * with HOOF_PS1_FIELD=gpu (the default). park_view.c is compiled with its
 * entry points renamed *_soft; these wrappers keep the shared calls
 * working and record the view for p3_build. Until the GPU field has its
 * VRAM they draw the old field. */
#include "p3.h"
#include "../../../slice/park_view.h"
#include "../../../slice/slice.h"
#include "../../../slice/park_camera.h"

void hoof_park_prepare_soft(void);
void hoof_park_view_soft(int, int, const DoomoImage *, int, unsigned, unsigned, int, int,
                         const DoomoImage *, const ParkPlay *, int);
extern volatile uint32_t g_loop_frames;

void hoof_park_prepare(void) { hoof_park_prepare_soft(); }

void hoof_park_view(int x, int y, const DoomoImage *resident, int supplied, unsigned route_stage,
                    unsigned call_stage, int escorting, int facing, const DoomoImage *housemate,
                    const ParkPlay *play, int lift)
{
    /* The GTE world holds the park only (its tables are nearly full); the
     * town around it (town.h) is drawn by the shared software field,
     * which streams a window of the town. docs/sequel/OPEN_WORLD.md. */
    int park = hoof_town_district(x, y) == HOOF_DISTRICT_PARK;
    hoof_camera_free = p3_ready && park;   /* the GTE field's camera orbits */
    if (!p3_ready || !park) {
        hoof_park_view_soft(x, y, resident, supplied, route_stage, call_stage, escorting, facing,
                            housemate, play, lift);
        p3_view_pending = 0;
        return;
    }
    int dusk = call_stage == HOOF_CALL_EN_ROUTE || (play && play->mode == FIREFLIES);
    if (dusk) {
        resident = hoof_park_evening_pose(resident);
        housemate = hoof_park_evening_pose(housemate);
    }
    p3_last_view = (P3View){x, y, lift, facing, dusk, escorting, supplied, route_stage, call_stage,
                            g_loop_frames, resident, housemate, play,
                            hoof_camera.yaw, hoof_camera.tilt, hoof_camera.zoom};
    p3_view_pending = 1;
}

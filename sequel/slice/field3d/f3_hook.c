/* The 3D field replaces park_view.c's indexed field on builds that link a
 * field3d backend. park_view.c is compiled with its entry points renamed
 * *_soft; these wrappers keep the shared calls working and record the view
 * for the backend. Until the backend is ready (f3_ready) they draw the
 * old field. */
#include <string.h>
#include "f3.h"
#include "../park_view.h"
#include "../park_camera.h"
#include "../slice.h"

void hoof_park_prepare_soft(void);
void hoof_park_view_soft(int, int, const DoomoImage *, int, unsigned, unsigned, int, int,
                         const DoomoImage *, const ParkPlay *, int);

int f3_ready, f3_view_pending;
F3View f3_last_view;
static unsigned clock;

void hoof_park_prepare(void) { hoof_park_prepare_soft(); }
void f3_hook_tick(void) { ++clock; }

#ifdef DOOMO_PLATFORM_PS2
void hoof_park_ps2_tick_soft(void);
void hoof_park_ps2_tick(void) { f3_hook_tick(); hoof_park_ps2_tick_soft(); }
#endif

void hoof_park_view(int x, int y, const DoomoImage *resident, int supplied, unsigned route_stage,
                    unsigned call_stage, int escorting, int facing, const DoomoImage *housemate,
                    const ParkPlay *play, int lift)
{
    hoof_camera_free = f3_ready;   /* the 3D field's camera orbits */
    if (!f3_ready) {
        hoof_park_view_soft(x, y, resident, supplied, route_stage, call_stage, escorting, facing,
                            housemate, play, lift);
        f3_view_pending = 0;
        return;
    }
    int dusk = call_stage == HOOF_CALL_EN_ROUTE || (play && play->mode == FIREFLIES)
        || ((!play || play->mode == FREE_WALK) && hoof_life_light() >= HOOF_LIGHT_DUSK);
    if (dusk) {
        resident = hoof_park_evening_pose(resident);
        housemate = hoof_park_evening_pose(housemate);
    }
    f3_last_view = (F3View){x, y, lift, facing, dusk, escorting, supplied, route_stage, call_stage,
                            clock, resident, housemate, play,
                            hoof_camera.yaw, hoof_camera.tilt, hoof_camera.zoom};
    f3_view_pending = 1;
}

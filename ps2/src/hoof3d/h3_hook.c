#include <string.h>
#include "h3_hook.h"
#include "../../../sequel/slice/park_view.h"
#include "../../../sequel/slice/slice.h"

void hoof_park_prepare_soft(void);
void hoof_park_ps2_tick_soft(void);
void hoof_park_view_soft(int, int, const DoomoImage *, int, unsigned, unsigned, int, int,
                         const DoomoImage *, const ParkPlay *, int);

int h3_gs_ready, h3_view_pending;
H3View h3_last_view;
static unsigned clock;

void hoof_park_prepare(void) { hoof_park_prepare_soft(); }
void hoof_park_ps2_tick(void) { ++clock; hoof_park_ps2_tick_soft(); }

void hoof_park_view(int x, int y, const DoomoImage *resident, int supplied, unsigned route_stage,
                    unsigned call_stage, int escorting, int facing, const DoomoImage *housemate,
                    const ParkPlay *play, int lift)
{
    if (!h3_gs_ready) {
        hoof_park_view_soft(x, y, resident, supplied, route_stage, call_stage, escorting, facing,
                            housemate, play, lift);
        h3_view_pending = 0;
        return;
    }
    int dusk = call_stage == HOOF_CALL_EN_ROUTE || (play && play->mode == FIREFLIES);
    if (dusk) {
        resident = hoof_park_evening_pose(resident);
        housemate = hoof_park_evening_pose(housemate);
    }
    h3_last_view = (H3View){x, y, lift, facing, dusk, escorting, supplied, route_stage, call_stage,
                            clock, resident, housemate, play};
    h3_view_pending = 1;
}

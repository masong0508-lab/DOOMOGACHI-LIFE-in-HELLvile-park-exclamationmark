/* Keep access to the game's private outfit and walk-cycle cache in the
 * test binary. The preview uses the actual new-game actors and painter. */
#include "../../sequel/slice/game.c"

const DoomoImage *hoof_preview_pose(unsigned id, unsigned direction, unsigned stride)
{
    prepare_resident((int)id, 0);
    return &bodies[(id * 4 + direction) * 4 + ((stride / 8) & 3)];
}

/* The town's residents for a preview: the walkers out at `tick` of the
 * life clock near (x, y), with their roster poses (crowd.inc), as the
 * game fills them before a field view. */
void hoof_preview_crowd(int x, int y, unsigned tick, int evening)
{
    hoof_life_awake = 1;
    hoof_life_tick = tick;
    for (int i = 0; i < 24; ++i) crowd_prepare(x, y, evening);
}

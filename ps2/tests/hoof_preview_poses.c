/* Keep access to the game's private outfit and walk-cycle cache in the
 * test binary. The preview uses the actual new-game actors and painter. */
#include "../../sequel/slice/game.c"

const DoomoImage *hoof_preview_pose(unsigned id, unsigned direction, unsigned stride)
{
    prepare_resident((int)id, 0);
    return &bodies[(id * 4 + direction) * 4 + ((stride / 8) & 3)];
}

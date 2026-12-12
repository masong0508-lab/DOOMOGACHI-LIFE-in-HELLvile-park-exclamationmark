/* combat_bot_grid.h - fast, exact static tile test for the demo planner.
 * The complete door/lift path stays in combat_bot.c. */
#ifndef DOOMO_COMBAT_BOT_GRID_H
#define DOOMO_COMBAT_BOT_GRID_H
#include "combat_int.h"

/* -1 requires the live mover path, 0 is blocked, 1 is passable.
 * Heights are in whole world units, just like passable(). */
static inline int bot_static_edge(const DoomoCell *cur, const DoomoCell *n,
                                  int allow_lava)
{
    int from, to, ceiling;
    if (n->wall || ((n->flags & CELL_LAVA) && !allow_lava)) return 0;
    if ((cur->flags & CELL_LIFT) || (n->flags & (CELL_DOOR | CELL_LIFT))) return -1;
    from = cur->floor_h * DOOMO_HEIGHT_STEP;
    to = n->floor_h * DOOMO_HEIGHT_STEP;
    if (to - from > DOOMO_STEP_UP) return 0;
    if (n->ceil_tex == DOOMO_TEX_SKY) return 1;
    ceiling = n->ceil_h * DOOMO_HEIGHT_STEP;
    return ceiling - DOOMO_MAX(from, to) >= DOOMO_CROUCH_HEIGHT;
}
#endif

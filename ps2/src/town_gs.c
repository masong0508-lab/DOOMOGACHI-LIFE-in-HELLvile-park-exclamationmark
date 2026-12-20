/* plat_overworld for the PS2 game when the GS town is built in
 * (PS2_TOWN=gs). The indexed town in ref_overworld.c is
 * linked as plat_overworld_soft and still draws when the GS town could
 * not start (no VRAM or no Z buffer). */
#include <string.h>
#include "doomo/doomo.h"
#include "game2d.h"
#include "town3d/t3_hook.h"

void plat_overworld_soft(const DoomoOverworldView *v);
int ps2_town_build(const DoomoOverworldView *v);

int ps2_town_ready, ps2_town_pending;

void plat_overworld(const DoomoOverworldView *v)
{
    /* Leave the indexed framebuffer intact until the town and all its
     * textures fit. The fallback sees the same live sprites this tick. */
    ps2_town_pending = 0;
    if (!ps2_town_ready || !v || !v->map || !v->map->w || !v->map->h ||
        (v->sprite_count > 0 && !v->sprites) || !ps2_town_build(v)) {
        plat_overworld_soft(v);
        return;
    }
    int w = v->vw > 0 ? DOOMO_MIN(v->vw, PS2_GAME_W) : PS2_GAME_W;
    int h = v->vh > 0 ? DOOMO_MIN(v->vh, PS2_GAME_H) : PS2_GAME_H;
    int x = v->vw > 0 ? v->vx : 0, y = v->vh > 0 ? v->vy : 0;
    /* Index 0 is "clear" in images and never drawn by the HUD as ink;
     * the composite shows the GS town through it. */
    plat_rect(x, y, w, h, 0);
    ps2_town_pending = 1;
}

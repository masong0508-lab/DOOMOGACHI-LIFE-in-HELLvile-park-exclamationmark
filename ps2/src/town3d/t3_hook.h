/* The seam between the shared game's plat_overworld and the GS town.
 * plat_overworld (town_gs.c) builds the town packet while the frame's
 * billboard images are alive and clears the town's rectangle of the
 * indexed surface to index 0, which the GS composite treats as clear.
 * game2d.c then draws the town, the recorded fades, and the indexed HUD
 * over it. */
#ifndef T3_HOOK_H
#define T3_HOOK_H
extern int ps2_town_ready;     /* the GS town owns plat_overworld */
extern int ps2_town_pending;   /* a town packet was built this tick */
/* Record a plat_shade_rect drawn over the town after it was built. */
void ps2_town_note_shade(int x, int y, int w, int h, int level);
#endif

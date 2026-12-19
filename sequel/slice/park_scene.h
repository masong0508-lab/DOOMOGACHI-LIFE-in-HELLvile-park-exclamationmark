/* Read-only scene data shared with port renderers that build their own
 * geometry (the PS2 GS field in ps2/src/hoof3d). Positions are in field
 * units, the same as park_view.c. Nothing here draws. */
#ifndef HOOF_PARK_SCENE_H
#define HOOF_PARK_SCENE_H

/* Three ponds. Each section is a north/south cross cut: absolute y and
 * the west and east bank x of the water at that y. */
unsigned hoof_park_pond_count(void);
int hoof_park_pond(unsigned pond, int *tree_x, int *tree_y, unsigned *sections);
int hoof_park_pond_section(unsigned pond, unsigned i, int *y, int *left, int *right);

/* Avenue lanterns on the north (south=0) and south verge, and the x of
 * the bench beside each one (0 = lamp only). */
unsigned hoof_park_lamp_count(int south);
int hoof_park_lamp(int south, unsigned i, int *x, int *y, int *bench_x);
#endif

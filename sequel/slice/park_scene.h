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

/* Building sites as park_view.c draws them: walls west/east, back (north)
 * and front (south) in field units, the door x and the floor height.
 * The bandstand's walls are its platform; its door is the stage centre. */
enum { HOOF_SITE_HOME, HOOF_SITE_LAB, HOOF_SITE_MARKET, HOOF_SITE_BANDSTAND, HOOF_SITES };
typedef struct { int left, right, back, front, door, z; } HoofParkSite;
int hoof_park_site(unsigned site, HoofParkSite *out);
#endif

/* The console-only field toys (field_toys.inc). */
#ifndef HOOF_FIELD_TOYS_H
#define HOOF_FIELD_TOYS_H
#include <stdint.h>

enum { HOOF_TOY_NONE, HOOF_TOY_LOUPE, HOOF_TOY_ECHO, HOOF_TOY_THUMB, HOOF_TOY_FINDER };
/* Host builds only: which toy the test plays. Consoles fix theirs. */
extern int hoof_toy_kind;
/* PS2: L1's pressure 0..255, and 1 once the pad has shown a graded one. */
extern int hoof_press_l, hoof_press_graded;
/* The software field: where a point on the ground is on the screen in the
 * last picture drawn. 0 when it is behind the lens or too far. */
int hoof_park_point(int x, int y, int *sx, int *sy);
#endif

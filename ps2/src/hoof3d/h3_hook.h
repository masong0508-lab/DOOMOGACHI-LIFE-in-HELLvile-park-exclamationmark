/* The GS field replaces park_view.c's indexed field on PS2 builds made
 * with PS2_FIELD=gs (the default). park_view.c is compiled with its entry
 * points renamed *_soft; these wrappers keep the shared calls working,
 * record the view for the GS and leave the HUD rows of the indexed frame
 * to the game. With the GS field unavailable they draw the old field. */
#ifndef H3_HOOK_H
#define H3_HOOK_H
#include "h3_field.h"
extern int h3_gs_ready;      /* set once the GS field has its VRAM */
extern int h3_view_pending;  /* the last draw was a field view */
extern H3View h3_last_view;
#endif

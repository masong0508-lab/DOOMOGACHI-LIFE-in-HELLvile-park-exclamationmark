/* The GS field replaces park_view.c's indexed field on PS2 builds made
 * with PS2_FIELD=gs (the default), through the shared view hook
 * (sequel/slice/field3d/f3_hook.c). With the GS field unavailable the
 * hook draws the old field. */
#ifndef H3_HOOK_H
#define H3_HOOK_H
#include "h3_field.h"
#define h3_gs_ready f3_ready          /* set once the GS field has its VRAM */
#define h3_view_pending f3_view_pending  /* the last draw was a field view */
#define h3_last_view f3_last_view
#endif

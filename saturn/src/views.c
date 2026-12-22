/* saturn/src/views.c - phase S2's 3D views: the native platform's reference software renderers, unchanged
 * (core/native/overworld.c: plat_overworld; raycast.c: plat_view3d), drawing into the same 320x240 frame.
 * The faster Saturn versions (VDP2 floor + VDP1 quads) come in S4 and S5 (docs/SATURN.md section 5). */
#include "sat.h"
#define NAT_PIX(p) sat_art_pix(p)               /* packed art: decoded on demand (artcache.c) */
#include "../../core/native/overworld.c"
#include "../../core/native/raycast.c"

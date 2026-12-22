/* saturn/src/views.c - the top-down town view: the native platform's reference software renderer, unchanged
 * (core/native/overworld.c: plat_overworld), drawing into the same 320x240 frame. The first-person view is the
 * Saturn's own (view3d_jo.c: Jo Engine's 3D on the VDP1); the town's faster Saturn version (VDP2 floor + VDP1
 * buildings) comes in S4 (docs/SATURN.md section 5). */
#include "sat.h"
#define NAT_PIX(p) sat_art_pix(p)               /* packed art: decoded on demand (artcache.c) */
#define NAT_OW_TILE_CACHE 1                    /* lit ground tiles kept between frames (17 KB, low work RAM) */
#define NAT_OW_TILE_CACHE_SECTION __attribute__((section(".sat_lwbss.ow_tiles")))
#define NAT_OW_PROF(k) ((k) < 0 ? SAT_PROF_END : SAT_PROF((k) ? PF_OWS : PF_OWG))
#define plat_overworld nat_overworld
#include "../../core/native/overworld.c"
#undef plat_overworld

void plat_overworld(const DoomoOverworldView *v)
{
    SAT_PROF(PF_OW);
    nat_overworld(v);
    SAT_PROF_END;
}

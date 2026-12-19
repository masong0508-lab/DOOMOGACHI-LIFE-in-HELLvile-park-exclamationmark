/* PS2-1 experimental shared-core software surface + GS upload. */
#ifndef DOOMO_PS2_GAME2D_H
#define DOOMO_PS2_GAME2D_H
#include <gsKit.h>
#include <stdint.h>
#ifdef DOOMO_HOOF_SLICE
enum { PS2_GAME_W=240, PS2_GAME_H=160 };
#else
enum { PS2_GAME_W=320, PS2_GAME_H=240 };
#endif
extern uint8_t ps2_indexed_fb[PS2_GAME_W*PS2_GAME_H];
int ps2_game2d_init(GSGLOBAL *gs);
void ps2_game2d_present(GSGLOBAL *gs, int upload_frame);
#ifdef HOOF_PS2_NATIVE
#include "../../sequel/slice/park_view.h"
void ps2_hoof_terrain_begin(void);
void ps2_hoof_terrain_seal(void);
int ps2_hoof_terrain_polygon(const HoofParkPoint *p,int n,uint8_t ink,int top,int bottom);
void ps2_hoof_terrain_ink(int on);
int ps2_hoof_crown_triangle(const HoofParkPoint *p,uint8_t ink,int top,int bottom);
enum { HOOF_NATIVE_NONE,HOOF_NATIVE_ACTIVE,HOOF_NATIVE_TERRAIN_LIMIT,HOOF_NATIVE_OVERLAY_LIMIT };
typedef struct {
    int status,triangles,crown_triangles,overlay_runs;
    unsigned long active_frames,terrain_fallbacks,overlay_fallbacks;
} HoofPs2NativeStats;
HoofPs2NativeStats ps2_hoof_native_stats(void);
void ps2_hoof_native_endpoint_begin(void);
void ps2_hoof_native_endpoint_end(void);
void ps2_hoof_index_span(int x,int y,int n);
#ifdef HOOF_PS2_NATIVE_TEST
void ps2_hoof_test_fit(GSGLOBAL *gs);
#endif
#endif
/* Debug telemetry: read-only, sampled sparingly; checksum is for
 * screenshot/boot diagnostics, not the exact upload-suppression gate. */
void ps2_game2d_probe(uint32_t *ticks,uint32_t *uploads,uint32_t *frame_hash);
#endif

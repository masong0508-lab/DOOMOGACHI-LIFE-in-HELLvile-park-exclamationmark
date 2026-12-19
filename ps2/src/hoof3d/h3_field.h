/* Hoof's PS2 field drawn by the GS: perspective, z-buffer, Gouraud light,
 * textures from the game palette, fog, shadows and dusk lamps. The world
 * comes from the shared scene (slice.c tiles and heights, station anchors,
 * park_scene.h ponds and lamps, score.h bandstand). */
#ifndef H3_FIELD_H
#define H3_FIELD_H
#include "h3_gif.h"
#include "doomo/types.h"
#include "../../../sequel/slice/park_play.h"

typedef struct {
    int x, y, lift, facing, dusk, escorting, supplied;
    unsigned route_stage, call_stage, clock;
    const DoomoImage *resident, *housemate;
    const ParkPlay *play;
} H3View;

typedef struct { unsigned triangles, clipped, vertices, qwords; } H3Stats;

/* Supplied by the backend: put a w x h RGBA8888 texture (alpha 0x80 = 1)
 * at GS block address tbp (units of 256 bytes) as PSMCT32. */
void h3_upload(unsigned tbp, unsigned w, unsigned h, const uint32_t *rgba);

/* Build textures (uploaded through h3_upload from tbp_base) and the static
 * world. Returns the first free block address after the textures. */
unsigned h3_field_init(unsigned tbp_base, uint64_t zbuf_reg);
/* Append one frame of field drawing for the view rectangle. */
void h3_field_frame(H3Packet *p, const H3View *view, H3Stats *stats);
/* The screen rectangle mapped from the 240x160 game band, and the world
 * size of the fixed scene, for reports. */
unsigned h3_field_static_triangles(void);
#endif

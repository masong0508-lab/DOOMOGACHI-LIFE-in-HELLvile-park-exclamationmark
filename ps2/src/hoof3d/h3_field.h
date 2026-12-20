/* Hoof's PS2 field drawn by the GS. The world, light, textures and the
 * per-frame culling and clipping are the shared field3d layer
 * (sequel/slice/field3d); h3_gif.c is its GS backend, which packs the
 * neutral triangle stream into GIF packets (h3_gif.h). */
#ifndef H3_FIELD_H
#define H3_FIELD_H
#include "h3_gif.h"
#include "../../../sequel/slice/field3d/f3.h"

typedef F3View H3View;
typedef F3Stats H3Stats;

/* Supplied by the program: put a w x h RGBA8888 texture (alpha 0x80 = 1)
 * at GS block address tbp (units of 256 bytes) as PSMCT32. */
void h3_upload(unsigned tbp, unsigned w, unsigned h, const uint32_t *rgba);

/* Build textures (uploaded through h3_upload from tbp_base) and the static
 * world. Returns the first free block address after the textures. */
unsigned h3_field_init(unsigned tbp_base, uint64_t zbuf_reg);
/* Append one frame of field drawing. */
void h3_field_frame(H3Packet *p, const H3View *view, H3Stats *stats);
unsigned h3_field_static_triangles(void);
#endif

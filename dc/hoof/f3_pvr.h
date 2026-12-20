/* The Dreamcast PVR backend of Hoof's shared 3D field (f3_pvr.c). */
#ifndef DC_F3_PVR_H
#define DC_F3_PVR_H
#include <stdint.h>
#include "field3d/f3.h"

/* What the field adds to each PVR vertex buffer (pvr2d.c, Hoof built with
 * the PVR field). A field frame's small HUD leaves the field most of the
 * 2D layer's share too: about 1.4 MB, some 14000 triangles. */
#define F3_PVR_VBUF (512u * 1024u)

typedef struct {
    F3Stats field;               /* triangles, clipped, vertices          */
    uint32_t strips, headers, bytes, dropped;
    uint32_t prepare_us, emit_us, tex_bytes;
} F3PvrStats;
extern F3PvrStats f3_pvr_stats;

int  dc_f3_init(void);           /* after the PVR is up; 1 when the field is ready */
void dc_f3_prepare(void);        /* cull and build this frame's view (f3_last_view) */
void dc_f3_list(int list);       /* send one list's part: 0 opaque, 1 punch-through, 2 translucent */
#endif

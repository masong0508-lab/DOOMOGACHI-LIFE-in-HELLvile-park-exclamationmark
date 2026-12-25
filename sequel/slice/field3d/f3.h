/* field3d: Hoof's park as a hardware 3D world, shared by the console
 * renderers (PS2 GS, Dreamcast PVR, later PS1 GPU).
 *
 * The shared part (this directory) builds the whole world once as lit,
 * textured triangles (f3_field.c) and the textures from the game palette
 * (f3_tex.c). Each frame it culls, clips and projects what the chase
 * camera sees and hands it to a BACKEND as a neutral stream:
 *
 *   f3b_frame_begin   the view band (scissor) for this frame
 *   f3b_state         a render state: primitive, texture, mode, flags
 *   f3b_tri           a projected triangle (the world)
 *   f3b_vert          projected vertices: 3 per triangle, 2 per sprite (sky)
 *   f3b_fog           the fog colour (after the sky)
 *   f3b_frame_end     restore the backend's own state
 *   f3b_upload        an RGBA texture (at init, and the residents' poses)
 *
 * One backend is linked per program: ps2/src/hoof3d/h3_gif.c packs GIF
 * packets; dc/hoof/f3_pvr.c sends PVR polygons. The backend owns video
 * memory and hardware registers; nothing here knows either.
 *
 * Conventions (they follow the GS, which the field was first made for):
 *  - Screen: a 640x480 frame, x right, y down, pixel centres at +0.5.
 *  - q = 1/depth (camera distance, field units); s = u*q, t = v*q.
 *    u, v are the plain texture coordinates (1.0 = one texture repeat).
 *  - z is a 16-bit depth, NEAR*60000*q, larger is nearer.
 *  - Colour on textured states: 128 = the texel as it is, 255 = twice as
 *    bright. Untextured states: the colour itself. Alpha: 128 = opaque.
 *  - fog: 255 = no fog, 0 = all fog colour.
 *  - Sky states draw first, behind everything, and ignore depth.
 *  - Passes: a frame can be emitted in one go (F3_PASS_ALL, the GS) or
 *    one pass at a time after f3_field_prepare (the PVR's opaque,
 *    punch-through and translucent lists). Each pass emits its part of
 *    the frame in the same order as the one-go stream.
 */
#ifndef FIELD3D_F3_H
#define FIELD3D_F3_H
#include <stdint.h>
#include "doomo/types.h"
#include "../park_play.h"

enum { F3_W = 640, F3_H = 480, F3_VIEW_TOP = 46, F3_VIEW_BOTTOM = 392 };
/* The crowd atlas: cells of 16x32 in rows of F3_CROWD_COLS. The Dreamcast
 * (F3_LITE_VERTS) keeps a 64x64 atlas, 8 cells; the PS2 128x64, 16. */
#ifndef F3_CROWD_CELLS
#ifdef F3_LITE_VERTS
#define F3_CROWD_CELLS 8
#else
#define F3_CROWD_CELLS 16
#endif
#endif
enum { F3_CROWD_COLS = F3_CROWD_CELLS / 2, F3_CROWD_W = 16 * F3_CROWD_COLS, F3_CROWD_H = 64 };

/* Textures. The backend learns their sizes from f3b_upload. */
enum {
    F3T_GRASS, F3T_PAVE, F3T_GRAVEL, F3T_SOIL, F3T_SAND, F3T_WATER,
    F3T_PLASTER, F3T_WOOD, F3T_ROOF, F3T_STONE, F3T_LEAF, F3T_BARK,
    F3T_GLASS, F3T_BLOB, F3T_GLOW, F3T_CLOUD, F3T_SIGN, F3T_RES0, F3T_RES1, F3T_TUFT,
    F3T_CROWD,      /* the town's residents: 16x32 cells (town.h's crowd) */
    F3T_COUNT, F3T_NONE = F3T_COUNT
};

/* Render modes. */
enum {
    F3M_OPAQUE,     /* depth test and write, no blend                     */
    F3M_CUTOUT,     /* as opaque, texels with alpha < 0x40 (of 0x80) drop */
    F3M_DECAL,      /* alpha blend, depth test, no depth write (shadows)  */
    F3M_WATER,      /* alpha blend, depth test, no depth write            */
    F3M_ADD,        /* additive (src*alpha + dst), depth test, no write   */
    F3M_SKY,        /* backdrop: no depth test, writes the farthest depth */
    F3M_SKY_ADD,    /* backdrop sprite, additive, no depth                */
    F3M_SKY_BLEND,  /* backdrop sprite, alpha blend, no depth             */
    F3M_COUNT
};
enum { F3_TRIS, F3_SPRITES };
enum { F3F_GOURAUD = 1, F3F_FOG = 2, F3F_CLAMP = 4, F3F_NEAREST = 8 };
enum { F3_PASS_OPAQUE = 1, F3_PASS_CUTOUT = 2, F3_PASS_BLEND = 4, F3_PASS_ALL = 7 };

typedef struct { uint8_t prim, tex, mode, flags; } F3State;
typedef struct {
    float x, y, s, t, q;
    uint32_t z;
    uint8_t r, g, b, a, fog;
    float u, v;
} F3Vert;

typedef struct {
    int x, y, lift, facing, dusk, escorting, supplied;
    unsigned route_stage, call_stage, clock;
    const DoomoImage *resident, *housemate;
    const ParkPlay *play;
    int yaw, tilt, zoom;   /* the orbit camera (park_camera.h); 0 = chase */
} F3View;
typedef struct { unsigned triangles, clipped, vertices, qwords; } F3Stats;

/* ---- the shared field --------------------------------------------------- */
/* Build the textures (through f3b_upload) and the static world. */
void f3_field_init(void);
unsigned f3_field_static_triangles(void);
unsigned f3_field_objects(void);      /* static objects (cull units) */
/* Keep the town districts nearest a walker built (f3_town.inc): a few
 * build steps a call, every remaining step when steps < 0. Each frame
 * calls it with the walker; previews may call it to finish at once. */
void f3_field_stream(int x, int y, int steps);
unsigned f3_field_slot_peak(void);    /* triangles of the largest district */
unsigned f3_field_base_triangles(void); /* the park and the ground round the town */
unsigned f3_field_slot_cap(void), f3_field_base_cap(void);
unsigned f3_field_slot_peak_objects(void), f3_field_slot_object_cap(void);
/* A whole frame in stream order (the GS). */
void f3_field_frame(const F3View *view, F3Stats *stats);
/* The same frame in passes: prepare once, then emit any passes in any
 * order; f3_field_finish ends the frame. */
void f3_field_prepare(const F3View *view, F3Stats *stats);
void f3_field_emit(unsigned passes);
void f3_field_finish(void);
/* The fog colour of a view (day or dusk) at the town clock's hour. */
const uint8_t *f3_fog_rgb(int dusk);
/* The fog's start and end distances for the day's weather (town.h): a
 * backend with a fog table (the PVR) rebuilds it when they change. */
void f3_fog_range(float *start, float *end);
/* The palette colour of an index, 8 bits a channel. */
void f3_rgb(uint8_t index, int out[3]);

/* The view hook (f3_hook.c): park_view.c's entry points are compiled as
 * *_soft; the wrappers record the view for the backend when f3_ready,
 * and draw the old field otherwise. */
extern int f3_ready;          /* set once the backend has its memory       */
extern int f3_view_pending;   /* the last park draw was a field view       */
extern F3View f3_last_view;
void f3_hook_tick(void);      /* advance the animation clock one tick      */

/* ---- the backend (one per program) ------------------------------------- */
void f3b_upload(int tex, unsigned w, unsigned h, const uint32_t *rgba);
void f3b_frame_begin(int view_top, int view_bottom);
void f3b_state(const F3State *s);
void f3b_tri(const F3Vert v[3]);
void f3b_vert(const F3Vert *v);
void f3b_fog(const uint8_t rgb[3]);
void f3b_frame_end(void);
#endif

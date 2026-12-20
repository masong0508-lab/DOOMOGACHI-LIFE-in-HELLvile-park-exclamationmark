/* The original game's PS2 town drawn by the GS (Story mode overworld:
 * Hellvile Park, HaHaland, the invaded town, the united park).
 *
 * It reads the same core world as every other port: the DoomoMap cells
 * (floors, walls, heights, light, flags), the core 64x64 textures, and
 * the billboards the story builds each frame (props, residents, the pet,
 * markers). Nothing is forked. The camera is the shared polygon-town
 * camera (town_camera.h: 832 units, pitch 660/4096 of a turn), projected
 * at the full 640x480 frame with a 16-bit Z buffer.
 *
 * The renderer writes real GIF packets through hoof3d/h3_gif.h. The PS2
 * backend (t3_ps2.c) sends them by DMA; the host software GS
 * (ps2/tests/h3_soft_gs.c) rasterizes the same bytes for previews. */
#ifndef T3_TOWN_H
#define T3_TOWN_H
#include <stdint.h>
#include "../hoof3d/h3_gif.h"
#include "doomo/doomo.h"

/* The GS frame is the 320x240 game surface at exactly 2x. */
enum { T3_SCALE = 2 };

typedef struct {
    unsigned triangles, clipped, vertices, transforms;
    unsigned sprites, shadows, particles, props3d, uploads, cells;
    unsigned qwords;
} T3Stats;

/* Supplied by the backend: write a w x h rectangle at (x, y) of the
 * texture at GS block tbp (256-byte units) whose row is width texels
 * wide. rgba is 0xAABBGGRR with alpha 0x80 = opaque. ct16 asks for
 * PSMCT16 storage (1-bit alpha: every texel fully opaque or fully clear),
 * otherwise PSMCT32. */
void t3_upload(unsigned tbp, unsigned width, unsigned x, unsigned y, unsigned w, unsigned h,
               const uint32_t *rgba, int ct16);

/* Build the textures (through t3_upload from tbp_base) and the tables.
 * zbuf_reg is the GS ZBUF value. Returns the first free block after the
 * town's textures and sprite cache. */
unsigned t3_init(unsigned tbp_base, uint64_t zbuf_reg);

/* Append one frame of town drawing for the view. clock counts game
 * ticks (30 Hz) and drives water, wind and ambient life. The viewport
 * of the view (vx, vy, vw, vh in game pixels) is drawn at 2x. */
void t3_frame(H3Packet *p, const DoomoOverworldView *v, unsigned clock, T3Stats *stats);

/* Darken a rectangle of the drawn town (game pixels) to colormap light
 * level 0..15, the way plat_shade_rect darkens the indexed surface. Fades
 * and the pause dim go through this. */
void t3_shade(H3Packet *p, int x, int y, int w, int h, int level);

/* Per-frame packet budget (quadwords) the backend reserves. */
enum { T3_PACKET_QW = 24 * 1024 };
/* GS VRAM the town needs after tbp_base, in 256-byte blocks. */
unsigned t3_vram_blocks(void);
#endif

/* Shared between the town's texture cache (t3_tex.c) and renderer
 * (t3_town.c). Not part of the backend interface. */
#ifndef T3_INT_H
#define T3_INT_H
#include "t3_town.h"

/* GS storage formats and the TEXA value that gives CT16 texels alpha
 * 0x80 (opaque) or 0 (clear). */
enum { T3_PSM32 = 0, T3_PSM16 = 2 };
#define T3_TEXA ((uint64_t)0x80 << 32)
#define T3_REG_TEXA 0x3b

/* A texture the renderer can bind: block address, row width in 64-texel
 * units, log2 size, format. */
typedef struct { unsigned tbp, tbw, tw, th, psm; } T3Tex;

/* Regions in the 128x128 effects atlas (texels). */
typedef struct { uint8_t x, y, w, h; } T3Rect;
enum { FX_BLOB, FX_GLOW, FX_SPARK, FX_SMOKE, FX_DROP, FX_LEAF, FX_FLY0, FX_FLY1,
       FX_BIRD0, FX_BIRD1, FX_FENCE, FX_FLAG, FX_PETAL, FX_RING, FX_COUNT };
extern const T3Rect t3_fx_rect[FX_COUNT];

void t3_rgb(uint8_t index, int out[3]);
unsigned t3_tex_init(unsigned tbp);
unsigned t3_tex_blocks(void);
/* Forget the world textures (a new map). */
void t3_tex_new_map(void);
/* The core texture tex_id at its current animation frame, uploaded on
 * first use; 0 if it has no slot. */
const T3Tex *t3_world_tex(int tex_id, uint16_t time);
/* The night glow of a facade texture (lit windows), or 0 if none. */
const T3Tex *t3_glow_tex(int tex_id, uint16_t time);
int t3_has_glow(int tex_id);
const T3Tex *t3_fx_tex(void);
const T3Tex *t3_cloud_tex(void);
/* A billboard image in the sprite atlas: its texel rectangle (atlas
 * texels) and how many atlas texels one source pixel spans. */
const T3Tex *t3_sprite_tex(const DoomoImage *img, float uv[4], float *texels_per_pixel);
unsigned t3_tex_uploads(void);
#endif

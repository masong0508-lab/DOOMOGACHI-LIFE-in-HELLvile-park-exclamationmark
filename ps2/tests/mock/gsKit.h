#ifndef TEST_GSKIT_H
#define TEST_GSKIT_H

#include <stdint.h>

typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

#ifdef PS2_TOWN_GS
typedef struct { int Width, Height, ZBuffering; u32 ZBuffer, PSMZ; } GSGLOBAL;
enum { GS_SETTING_ON=1 };
u64 *gsKit_heap_alloc_dma(GSGLOBAL *gs, int n, int bytes);
#else
typedef struct { int Width, Height; } GSGLOBAL;
#endif
typedef struct { int Width, Height, PSM, Filter, ClutPSM, ClutStorageMode; u32 *Mem, *Clut; u32 Vram, VramClut, TBW; } GSTEXTURE;

enum { GS_PSM_T8 = 19, GS_PSM_CT32 = 0, GS_PSM_CT16 = 2, GS_CLUT_STORAGE_CSM1 = 0, GS_CLUT_PALLETE = 1, GS_CLUT_NONE = 0, GS_FILTER_NEAREST = 0, GSKIT_ALLOC_USERBUFFER = 1, GS_CMODE_CLAMP = 1 };
#define GSKIT_ALLOC_ERROR UINT32_MAX
#define GS_SETREG_RGBAQ(r, g, b, a, q) ((u64)(r) | (u64)(g) << 8 | (u64)(b) << 16 | (u64)(a) << 24 | (u64)(q) << 32)

u32 gsKit_vram_alloc(GSGLOBAL *gs, u32 size, int type);
u32 gsKit_texture_size(int w, int h, int psm);
void gsKit_set_clamp(GSGLOBAL *gs, int mode);
void gsKit_setup_tbw(GSTEXTURE *texture);
void gsKit_texture_send(u32 *mem, int width, int height, u32 address, u32 psm, u32 tbw, uint8_t clut);
void gsKit_clear(GSGLOBAL *gs, u64 color);
void gsKit_prim_sprite(GSGLOBAL *gs, float x0, float y0, float x1, float y1, int z, u64 color);
void gsKit_prim_sprite_texture(GSGLOBAL *gs, GSTEXTURE *texture,
                              float x0, float y0, float u0, float v0,
                              float x1, float y1, float u1, float v1, int z, u64 color);

void gsKit_prim_triangle_gouraud_3d(GSGLOBAL *gs, float x0, float y0, int z0,
                                  float x1, float y1, int z1, float x2, float y2, int z2,
                                  u64 c0, u64 c1, u64 c2);
#endif

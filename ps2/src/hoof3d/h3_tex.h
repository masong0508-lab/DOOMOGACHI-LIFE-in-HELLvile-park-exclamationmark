#ifndef H3_TEX_H
#define H3_TEX_H
#include <stdint.h>
enum {
    H3T_GRASS, H3T_PAVE, H3T_GRAVEL, H3T_SOIL, H3T_SAND, H3T_WATER,
    H3T_PLASTER, H3T_WOOD, H3T_ROOF, H3T_STONE, H3T_LEAF, H3T_BARK,
    H3T_GLASS, H3T_BLOB, H3T_GLOW, H3T_CLOUD, H3T_SIGN, H3T_RES0, H3T_RES1, H3T_TUFT,
    H3T_COUNT, H3T_NONE = H3T_COUNT
};
typedef struct { uint16_t w, h; unsigned tbp; } H3Tex;
extern H3Tex h3_tex[H3T_COUNT];
unsigned h3_tex_init(unsigned tbp);
void h3_rgb(uint8_t index, int out[3]);
#endif

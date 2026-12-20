#ifndef HOOF_PS1_FIELD_GPU_H
#define HOOF_PS1_FIELD_GPU_H
#include <stdint.h>

enum {
    HOOF_GPU_W=240, HOOF_GPU_TOP=15, HOOF_GPU_END=124,
    HOOF_GPU_ATLAS_X=320, HOOF_GPU_ATLAS_W=80, HOOF_GPU_ATLAS_H=16,
    HOOF_GPU_STONE=0, HOOF_GPU_WOOD, HOOF_GPU_GRASS, HOOF_GPU_ROOF, HOOF_GPU_SIDING
};
typedef struct { int x,y,depth; } HoofPs1Vertex;
typedef struct {
    uint32_t *words, *last;
    unsigned used, cap, quads;
    int overflow;
} HoofPs1Gpu;

void hoof_ps1_gpu_begin(HoofPs1Gpu *g, uint32_t *words, unsigned cap);
void hoof_ps1_gpu_rect(HoofPs1Gpu *g, int x, int y, int w, int h, uint16_t rgb);
void hoof_ps1_gpu_blend(HoofPs1Gpu *g, int x, int y, int w, int h, uint16_t rgb);
void hoof_ps1_gpu_rect_mode(HoofPs1Gpu *g, int x, int y, int w, int h, uint16_t rgb, int blend);
int hoof_ps1_gpu_quad(HoofPs1Gpu *g, const HoofPs1Vertex *v, uint16_t rgb, unsigned material);
void hoof_ps1_gpu_atlas(uint16_t *out);

/* Defined by the disc host. The other ports don't use these entry points. */
void hoof_ps1_field_begin(void);
void hoof_ps1_field_end(void);
int hoof_ps1_field_blend(int x, int y, int w, int h, uint8_t a, uint8_t b);
int hoof_ps1_field_quad(const HoofPs1Vertex *v, uint8_t color, unsigned material);
#endif

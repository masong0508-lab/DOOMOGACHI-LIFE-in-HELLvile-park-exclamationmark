#include <assert.h>
#include <stdio.h>
#include "field_gpu.h"

static unsigned cmd(const uint32_t *p) { return p[1] >> 24; }

int main(void)
{
    const HoofPs1Vertex quad[] = {{-22,45,100},{100,45,100},{90,74,250},{-13,74,250}};
    HoofPs1Gpu gpu;
    uint32_t words[64];
    hoof_ps1_gpu_begin(&gpu, words, 64);
    hoof_ps1_gpu_rect(&gpu,-3,13,7,5,0x7fff);
    assert(cmd(words)==0x60 && (words[0] >> 24)==3);
    assert(words[2]==(15u << 16) && words[3]==((3u << 16) | 4));
    assert(hoof_ps1_gpu_quad(&gpu,quad,0x25ce,0));
    assert(cmd(words+4)==0x34 && cmd(words+14)==0x34);
    assert((words[4] >> 24)==9 && (words[13] >> 24)==0x00);
    assert((words[1+4]&0xffffff)!=(words[7+4]&0xffffff));
    assert(((words[6+4]>>16)&0x1ff)==0x105);
    assert((words[14]&0xffffff)==0xffffff);
    assert(gpu.used==24 && !gpu.overflow);
    hoof_ps1_gpu_begin(&gpu, words, 19);
    assert(hoof_ps1_gpu_quad(&gpu,quad,0x25ce,0));
    assert(gpu.used==0 && gpu.overflow);
    hoof_ps1_gpu_begin(&gpu, words, 64);
    HoofPs1Vertex huge[] = {{-900,40,100},{400,40,100},{400,90,100},{-900,90,100}};
    assert(!hoof_ps1_gpu_quad(&gpu,huge,0x25ce,0));
    assert(gpu.used==0 && !gpu.overflow);
    hoof_ps1_gpu_rect(&gpu,0,124,20,2,0);
    assert(gpu.used==0);
    hoof_ps1_gpu_rect(&gpu,239,123,20,20,0);
    assert(gpu.used==4 && words[3]==0x00010001);
    uint16_t atlas[HOOF_GPU_ATLAS_W*HOOF_GPU_ATLAS_H];
    hoof_ps1_gpu_atlas(atlas);
    for (unsigned i=0;i<sizeof atlas/sizeof *atlas;i++)
        assert(atlas[i] && !(atlas[i]&0x8000));
    const HoofPs1Vertex wall[]={{32,40,220},{90,40,220},{90,72,220},{32,72,220}};
    for (unsigned m=HOOF_GPU_ROOF;m<=HOOF_GPU_SIDING;m++) {
        hoof_ps1_gpu_begin(&gpu,words,64);
        assert(hoof_ps1_gpu_quad(&gpu,wall,0x4631,m));
        assert(gpu.used==20 && !gpu.overflow);
        assert((words[1]&255u)>(words[7]&255u));
        assert((words[1]&0xffffff)==(words[11]&0xffffff));
        assert((words[7]&0xffffff)==(words[14]&0xffffff));
        for (int tri=0;tri<20;tri+=10) for (int i=3;i<=9;i+=3) {
            unsigned uv=words[tri+i];
            assert((uv&255u)/16==m && (uv&255u)<HOOF_GPU_ATLAS_W);
            assert(((uv>>8)&255u)<HOOF_GPU_ATLAS_H);
        }
    }
    puts("Hoof PS1 field GP0: clipping, packet links, Gouraud texturing, guard and overflow");
}

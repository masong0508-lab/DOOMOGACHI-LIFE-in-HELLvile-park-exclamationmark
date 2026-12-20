/* Test shim: records KOS-facing semantics, not emulated PVR bitfields. */
#ifndef MOCK_HOOF_PVR_H
#define MOCK_HOOF_PVR_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
typedef void *pvr_ptr_t;
typedef enum {
    PVR_LIST_OP_POLY, PVR_LIST_OP_MOD, PVR_LIST_TR_POLY, PVR_LIST_TR_MOD, PVR_LIST_PT_POLY
} pvr_list_t;
enum {
    PVR_TXRFMT_ARGB4444 = 1, PVR_TXRFMT_TWIDDLED = 2, PVR_FILTER_BILINEAR = 1,
    PVR_FILTER_NONE = 0, PVR_TXRLOAD_16BPP = 1, PVR_DEPTHCMP_GEQUAL = 6,
    PVR_DEPTHWRITE_ENABLE = 0, PVR_DEPTHWRITE_DISABLE = 1,
    PVR_CULLING_NONE = 0, PVR_FOG_DISABLE = 2, PVR_TXRENV_MODULATE = 1,
    PVR_TXRENV_MODULATEALPHA = 3, PVR_UVCLAMP_UV = 3, PVR_UVCLAMP_NONE = 0,
    PVR_BLEND_ONE = 1, PVR_BLEND_SRCALPHA = 4, PVR_BLEND_INVSRCALPHA = 5, PVR_BLEND_ZERO = 0
};
#define PVR_CMD_VERTEX 0xe0000000u
#define PVR_CMD_VERTEX_EOL 0xf0000000u
typedef struct { uint32_t words[8]; } pvr_poly_hdr_t;
/* Match the KOS layout so the compiler also checks the UV union. */
typedef struct {
    uint32_t flags;
    float x, y, z;
    union {
        struct { float u, v; };
        struct { uint32_t argb0, argb1; };
    };
    uint32_t argb, oargb;
} pvr_vertex_t;
typedef struct {
    pvr_list_t list;
    struct { unsigned comparison; bool write; } depth;
    struct { unsigned culling, fog_type; bool shading, specular, alpha; } gen;
    struct { bool on, alpha; unsigned env, uv_clamp, filter; } txr;
    struct { unsigned src,dst; } blend;
} pvr_poly_cxt_t;
pvr_ptr_t pvr_mem_malloc(size_t);
void pvr_mem_free(pvr_ptr_t);
void pvr_wait_render_done(void);
void pvr_txr_load_ex(const void *, pvr_ptr_t, uint32_t, uint32_t, uint32_t);
void pvr_poly_cxt_txr(pvr_poly_cxt_t *, pvr_list_t, int, int, int, pvr_ptr_t, int);
void pvr_poly_cxt_col(pvr_poly_cxt_t *, pvr_list_t);
void pvr_poly_compile(pvr_poly_hdr_t *, const pvr_poly_cxt_t *);
int pvr_prim(const void *, size_t);
#endif

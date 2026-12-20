#ifndef HOOF_PVR_MESH_H
#define HOOF_PVR_MESH_H
#include "../../ps2/src/hoof3d/h3_gif.h"
typedef struct { float x, y, z, u, v; uint8_t c[2][4]; } HoofMeshVertex;
void dc_hoof_mesh_run(H3Packet *p, const HoofMeshVertex *v, const uint8_t *paired,
                      unsigned faces, int dusk, float cx, float cy, float cz);
#endif

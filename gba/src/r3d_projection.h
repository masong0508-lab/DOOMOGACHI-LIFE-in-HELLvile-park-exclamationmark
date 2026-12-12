#ifndef GBA_R3D_PROJECTION_H
#define GBA_R3D_PROJECTION_H
#include <stdint.h>
/* Evaluate these expressions inside the ARM-mode projection pass. GCC
 * can emit native SMULL/SMLAL instead of calls from THUMB into IWRAM.
 * Preserve the final shift after the full dot sum (camera basis <= 1.0
 * in 16.16). All operands are signed 32-bit, as in the old helpers. */
#define R3D_PROJ_MUL12(a,b) ((int32_t)(((int64_t)(int32_t)(a) * (int32_t)(b)) >> 12))
#define R3D_PROJ_DOT16(ax,bx,ay,by) ((int32_t)((((int64_t)(int32_t)(ax) * (int32_t)(bx)) + ((int64_t)(int32_t)(ay) * (int32_t)(by))) >> 16))
#endif

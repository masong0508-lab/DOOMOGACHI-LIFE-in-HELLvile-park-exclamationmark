/* saturn/src/packmaps.c - the maps' cell grids, LZ-packed (docs/SATURN.md S3b; the PS1's way: ps1/tools/packmaps.py
 * and ps1/src/packart.c).
 *
 * saturn/Makefile compiles the copies of core/gen/map_*.c that ps1/tools/packmaps.py writes: each map's cells[] is
 * "LZMC", u32 cell count (little-endian), then the save codec's LZ stream. A cell is 8 single bytes (map.h
 * DoomoCell), so the stream is the same on every CPU. map.c's map_load_def() is the only reader of a map's cells:
 * this map_def_cells() (it overrides the core's weak one) decodes them straight into the live map. */
#include <string.h>
#include "sat.h"
#include "doomo/map.h"

/* the save codec's LZ format (ps1/tools/packart.py): c < 0x80: c + 1 literal bytes; else (c & 0x7F) + 3 bytes
 * copied from distance d (u16 little-endian that follows) */
static void unlz(const uint8_t *src, uint8_t *dst, uint32_t n)
{
    uint8_t *d = dst, *end = dst + n;
    while (d < end) {
        uint32_t c = *src++;
        const uint8_t *s;
        if (c < 0x80) {
            c++;
            s = src;
            src += c;
        } else {
            uint32_t dist = (uint32_t)src[0] | ((uint32_t)src[1] << 8);
            src += 2;
            c = (c & 0x7f) + 3;
            if (dist == 0 || dist > (uint32_t)(d - dst))
                return;                         /* corrupt: never happens */
            s = d - dist;
        }
        if (c > (uint32_t)(end - d))
            c = (uint32_t)(end - d);
        while (c--)                             /* overlap-safe: bytewise */
            *d++ = *s++;
    }
}

void map_def_cells(const DoomoMapDef *d, DoomoCell *dst, int w, int h)
{
    const uint8_t *b = (const uint8_t *)(const void *)d->cells;
    uint32_t n;
    if (b[0] != 'L' || b[1] != 'Z' || b[2] != 'M' || b[3] != 'C') {
        int y;                                  /* not packed: a plain copy */
        for (y = 0; y < h; y++)
            memcpy(&dst[y * w], &d->cells[y * d->w], (size_t)w * sizeof(DoomoCell));
        return;
    }
    n = (uint32_t)b[4] | ((uint32_t)b[5] << 8) | ((uint32_t)b[6] << 16) | ((uint32_t)b[7] << 24);
    if (d->w != w || n > (uint32_t)(DOOMO_MAP_MAX_W * DOOMO_MAP_MAX_H)) {
        plat_log("map_def_cells: packed map does not fit the live map");
        memset(dst, 0, (size_t)(w * h) * sizeof(DoomoCell));
        return;
    }
    unlz(b + 8, (uint8_t *)dst, n * (uint32_t)sizeof(DoomoCell));
}

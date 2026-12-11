/* The GS samples the game's indices through a fixed CSM1 palette. A T8
 * page is 128x64 texels and consumes 8192 bytes of GS local memory. */
#ifndef PS2_INDEXED_PRESENT_H
#define PS2_INDEXED_PRESENT_H
#include <stdint.h>
#include <string.h>

enum { PS2_T8_PAGE_ROWS = 64, PS2_T8_PAGE_BYTES = 8192 };
typedef struct { int first_row, rows; } Ps2TextureRows;

static inline unsigned ps2_csm1_slot(unsigned index)
{
    /* GS CSM1 interchanges the middle two groups of eight in each 32. */
    return (index & ~24u) | ((index & 8u) << 1) | ((index & 16u) >> 1);
}

static inline uint32_t ps2_clut_rgba(uint16_t rgb555)
{
    /* Replicate the top three bits into the low end, exactly as sampling
     * an opaque CT16 texel does in the rendered output. */
    uint32_t high = ((uint32_t)(rgb555 & 31u) << 3) |
                    ((uint32_t)((rgb555 >> 5) & 31u) << 11) |
                    ((uint32_t)((rgb555 >> 10) & 31u) << 19);
    return 0x80000000u | high | ((high >> 5) & 0x070707u);
}

static inline Ps2TextureRows ps2_indexed_changed_rows(const uint8_t *frame, uint8_t *last,
                                                       int width, int height, const uint16_t *palette,
                                                       int resident)
{
    Ps2TextureRows changed = {0, 0};
    if (!resident) {
        memcpy(last, frame, (size_t)width * height);
        changed.rows = height;
        return changed;
    }
    for (int y = 0; y < height; y += PS2_T8_PAGE_ROWS) {
        int rows = height - y;
        if (rows > PS2_T8_PAGE_ROWS) rows = PS2_T8_PAGE_ROWS;
        size_t size = (size_t)rows * width;
        const uint8_t *src = frame + (size_t)y * width;
        uint8_t *prev = last + (size_t)y * width;
        if (memcmp(src, prev, size) == 0) continue;
        /* Some palette entries intentionally alias. Preserve exact visual
         * change detection even when the game swaps two equivalent indices. */
        for (size_t i = 0; i < size; ++i) {
            if (src[i] != prev[i] && palette[src[i]] != palette[prev[i]]) {
                if (!changed.rows) changed.first_row = y;
                changed.rows = y + rows - changed.first_row;
                break;
            }
        }
        memcpy(prev, src, size);
    }
    return changed;
}
#endif

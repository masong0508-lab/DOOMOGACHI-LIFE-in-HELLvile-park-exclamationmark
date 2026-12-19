/* The GS samples the game's indices through a fixed CSM1 palette. */
#ifndef PS2_INDEXED_PRESENT_H
#define PS2_INDEXED_PRESENT_H
#include <stdint.h>
#include <string.h>

typedef struct { int first_row, rows; } Ps2TextureRows;

/* The largest whole-number scale that fits the GS frame, centred. Every
 * source column and row then covers exactly `scale` GS pixels and lines.
 * The rest of the frame is the matte. */
typedef struct { int scale, left, top, width, height; } Ps2Fit;

static inline Ps2Fit ps2_integer_fit(int frame_w, int frame_h, int w, int h)
{
    int sx = frame_w / w, sy = frame_h / h;
    int scale = sx < sy ? sx : sy;
    if (scale < 1) scale = 1;
    Ps2Fit f = { scale, 0, 0, w * scale, h * scale };
    if (f.width < frame_w) f.left = (frame_w - f.width) / 2;
    if (f.height < frame_h) f.top = (frame_h - f.height) / 2;
    return f;
}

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

/* Scan inwards from both ends. Keep an exact index history even when a
 * palette alias changes without needing a transfer. */
static inline int ps2_row_changed(const uint8_t *src, uint8_t *prev, int width,
                                  const uint16_t *palette)
{
    if (!memcmp(src, prev, width)) return 0;
    for (int x = 0; x < width; ++x)
        if (src[x] != prev[x] && palette[src[x]] != palette[prev[x]]) return 1;
    memcpy(prev, src, width);
    return 0;
}

static inline Ps2TextureRows ps2_indexed_changed_rows(const uint8_t *frame, uint8_t *last,
                                                       int width, int height, const uint16_t *palette,
                                                       int resident)
{
    int top = 0, end = height;
    if (resident) {
        /* Skip runs of identical rows in bulk, then resolve the edges.
         * The interior is sent in one GIF transfer even for disjoint edits. */
        while (end - top >= 16 &&
               !memcmp(frame + top * width, last + top * width, 16 * width))
            top += 16;
        while (top < end && !ps2_row_changed(frame + top * width, last + top * width,
                                             width, palette))
            ++top;
        if (top == end) return (Ps2TextureRows){0, 0};
        while (end - top > 16 &&
               !memcmp(frame + (end - 16) * width, last + (end - 16) * width, 16 * width))
            end -= 16;
        while (end > top + 1 && !ps2_row_changed(frame + (end - 1) * width,
                                                  last + (end - 1) * width, width, palette))
            --end;
    }
    memcpy(last + top * width, frame + top * width, (size_t)(end - top) * width);
    return (Ps2TextureRows){top, end - top};
}
#endif

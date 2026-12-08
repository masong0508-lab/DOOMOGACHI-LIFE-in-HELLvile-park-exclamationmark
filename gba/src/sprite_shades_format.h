/* sprite_shades_format.h - exact precoloured static-prop pixels in ROM.
 * Generated from the canonical art and palette tables; no runtime RAM cache. */
#ifndef GBA_SPRITE_SHADES_FORMAT_H
#define GBA_SPRITE_SHADES_FORMAT_H

#include "doomo/palette.h"

#define GBA_SPRITE_SHADES_MAGIC       0x32444853u /* little-endian "SHD2" */
#define GBA_SPRITE_SHADES_HEADER_WORDS 4u
#define GBA_SPRITE_SHADES_NIGHT_COUNT 9u         /* even densities 0..16 */
#define GBA_SPRITE_SHADES_TL_COUNT    9u         /* view tint densities 0..8 */
#define GBA_SPRITE_SHADES_PHASE_COUNT 16u
#define GBA_SPRITE_SHADES_KEY_COUNT \
    (DOOMO_LIGHT_LEVELS * GBA_SPRITE_SHADES_NIGHT_COUNT * TINT_COUNT * GBA_SPRITE_SHADES_TL_COUNT)
#define GBA_SPRITE_SHADES_MAX_BYTES   (16u * 1024u * 1024u)

/* All words are little-endian uint32_t; all offsets are absolute from the
 * blob start, four-byte aligned, and zero means unsupported (normal drawing).
 *
 * header[4] = { MAGIC, total_bytes, doomo_art_frame_total, KEY_COUNT }
 * state_offsets[KEY_COUNT] immediately follows the header.
 * key = (((level * 9 + night / 2) * TINT_COUNT + tint) * 9 + tint_level).
 * A state points to frame_offsets[frame_count], indexed by the original
 * doomo_art_frames index. A frame points to phase_offsets[16], indexed by
 * ((screen_y & 3) * 4) + (screen_x & 3), the sprite's unclipped origin.
 * A phase points to an aligned, zero-padded row buffer. For the selected
 * origin phase, pad = phase & 3 and stride = (image->w + pad + 3) & ~3.
 * Its payload is image->h * stride bytes; original pixel (x,y) is stored at
 * payload[y * stride + pad + x]. Leading/trailing row padding stays zero.
 * The renderer uses payload + pad and that stride without changing the
 * canonical image's dimensions. Source and destination pixel addresses
 * then have equal alignment modulo four, including after left clipping.
 * Identical complete buffers may share offsets. Transparent pixels remain
 * zero; every original nonzero pixel is proven nonzero in emitted variants,
 * so the original row bounds and transparent-copy helpers remain valid.
 */

#endif

/* sprite_shades_format.h - exact precoloured static-prop pixels in ROM.
 * Generated from the canonical art and palette tables; no runtime RAM cache. */
#ifndef GBA_SPRITE_SHADES_FORMAT_H
#define GBA_SPRITE_SHADES_FORMAT_H

#include "doomo/palette.h"

#define GBA_SPRITE_SHADES_MAGIC       0x33444853u /* little-endian "SHD3": uniform tint maps */
#define GBA_SPRITE_SHADES_HEADER_WORDS 4u
#define GBA_SPRITE_SHADES_NIGHT_COUNT 9u         /* even night strengths 0..16 */
#define GBA_SPRITE_SHADES_TL_COUNT    9u         /* view tint strengths 0..8 */
#define GBA_SPRITE_SHADES_PHASE_COUNT 16u
#define GBA_SPRITE_SHADES_KEY_COUNT \
    (DOOMO_LIGHT_LEVELS * GBA_SPRITE_SHADES_NIGHT_COUNT * TINT_COUNT * GBA_SPRITE_SHADES_TL_COUNT)
#define GBA_SPRITE_SHADES_MAX_BYTES   (16u * 1024u * 1024u)
#define GBA_SPRITE_MIRROR_MAGIC       0x3152494du /* optional little-endian "MIR1" tail */
#define GBA_SPRITE_MIRROR_FOOTER_WORDS 4u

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
 *
 * SHD3 uses uniform strength-specific tint colours, unlike SHD2's spatial
 * Bayer blend. The changed magic rejects stale prelit banks. Four y phases
 * now share identical pixels; the x phases still provide aligned padding.
 *
 * An optional MIR1 extension keeps the SHD3 header and all state/phase
 * offsets unchanged. The final four words are { MIRROR_MAGIC, frame_count,
 * mirror_index_offset, 0 }. The index has two words per canonical frame:
 * { pixels_offset, row_bounds_offset }, both zero for unsupported widths.
 * Pixels are the unlit original image reversed independently on each row,
 * with its original width/stride. Bounds are the same two-byte first/end
 * format used by doomo_art_row_bounds, derived from the reversed source.
 * Both payloads and the index are four-byte aligned, precede the footer,
 * and use absolute blob offsets. Payloads precede the index. Missing or
 * invalid optional metadata selects the ordinary mirrored renderer.
 */

#endif

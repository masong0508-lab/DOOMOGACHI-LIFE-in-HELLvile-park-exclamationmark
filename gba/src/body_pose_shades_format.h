/* Exact raw colour variants of the canonical standing front/right poses.
 * All integers are little-endian. BPS1 does not change the BDY1 body bank.
 *
 * Eight u32 header fields: magic, byte length, record count, roster count,
 * pixels per image, pose mask, colormap-level mask, bytes per record.
 * Each record contains pose 0, then pose 2. Each pose contains 24 pairs
 * of source row bounds [first,last), with last bit 7 marking a wholly
 * opaque interval, then 384 raw pixels at level 12 and 384 at level 14.
 * Eight zero tail bytes permit the existing bounded word lookaround.
 * Runtime uses this only for an exact canonical cache hint, uniform
 * original colormaps and an unflipped, non-translucent 1x image. */
#ifndef GBA_BODY_POSE_SHADES_FORMAT_H
#define GBA_BODY_POSE_SHADES_FORMAT_H

#define GBA_BODY_POSE_SHADES_MAGIC 0x31535042u /* BPS1 */
#define GBA_BODY_POSE_SHADES_HEADER 32u
#define GBA_BODY_POSE_SHADES_PIXELS 384u
#define GBA_BODY_POSE_SHADES_BOUNDS 48u
#define GBA_BODY_POSE_SHADES_POSE 816u
#define GBA_BODY_POSE_SHADES_RECORD 1632u
#define GBA_BODY_POSE_SHADES_TAIL 8u
#define GBA_BODY_POSE_SHADES_POSE_MASK 5u
#define GBA_BODY_POSE_SHADES_LEVEL_MASK 0x5000u
#define GBA_BODY_POSE_SHADES_LEVEL_LOW 12u
#define GBA_BODY_POSE_SHADES_LEVEL_HIGH 14u

#endif

/* Independently compressed exact procedural bodies. All integers are LE.
 * Header: magic, byte length, record count, roster record count (u32 each).
 * Records: 48 gene bytes, species, status, two zero bytes, 16 u32 offsets.
 * Pose order is direction + 4 * walk phase. Each nonzero offset points to
 * u16 packed length, u16 decoded length, then the save-codec LZ bytes.
 * Every pose decodes independently into the existing 16x24 cache block. */
#ifndef GBA_BODY_POSES_FORMAT_H
#define GBA_BODY_POSES_FORMAT_H

#define GBA_BODY_POSES_MAGIC 0x31594442u /* BDY1 */
#define GBA_BODY_POSES_HEADER 16u
#define GBA_BODY_POSES_RECORD 116u
#define GBA_BODY_POSES_POSE_TABLE 52u
#define GBA_BODY_POSES_PHASES 16u
#define GBA_BODY_POSES_HEROES 6u /* default, Sunny, Marvin, Ember, Rook, Wick */
#define GBA_BODY_POSES_PIXELS 384u
#define GBA_BODY_POSES_MAX_PACKED 388u
#define GBA_BODY_POSES_MAX_BYTES (8u * 1024u * 1024u)

#endif

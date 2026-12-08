/* Exact uniform-light canonical body poses. Unsupported inputs use the
 * ordinary mapped image; returned rows retain the original 16-byte stride. */
#ifndef GBA_BODY_POSE_SHADES_H
#define GBA_BODY_POSE_SHADES_H

#include "doomo/types.h"

const uint8_t *gba_body_pose_shades_pixels(const DoomoImage *img, const uint8_t *cm,
                                          const uint8_t **bounds);

#endif

/* Indexed lighting for Hoof's outdoor materials. Each visible primitive samples
 * the bank once. The near/far ramps leave the paving, trees and plaster
 * distinct as their contrast falls into the distant landscape. */
#ifndef HOOF_PARK_LIGHT_H
#define HOOF_PARK_LIGHT_H
#include "doomo/palette.h"

/* Glass is a material identifier until rasterization: blue water and glass
 * can share the same daylight paint while only the panes glow after sunset. */
enum { PARK_GLASS = 256, PARK_SPILL_EDGE = PARK_GLASS + 8, PARK_SPILL_CORE, PARK_INKS };
#define R8(r,a,b,c,d,e,f,g,h) PAL_RAMP(RAMP_##r,a), PAL_RAMP(RAMP_##r,b), \
    PAL_RAMP(RAMP_##r,c), PAL_RAMP(RAMP_##r,d), PAL_RAMP(RAMP_##r,e), \
    PAL_RAMP(RAMP_##r,f), PAL_RAMP(RAMP_##r,g), PAL_RAMP(RAMP_##r,h)
#define PARK_STANDARD_PAINT \
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, \
    16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, \
    32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, \
    48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, \
    64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, \
    80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, \
    96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, \
    112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, \
    128, 129, 130, 131, 132, 133, 134, 135
#define PARK_EVENING_PAINT \
    0, 1, 20, 253, 24, 250, 4, 179, 253, 194, 20, 28, 225, 235, 86, 252, \
    19, 20, 20, 251, 19, 253, 249, 250, 251, 168, 26, 22, 160, 161, 162, 224, \
    225, 226, 161, 179, 140, 179, 180, 82, 135, 140, 4, 146, 147, 235, 200, 134, \
    135, 127, 124, 235, 243, 235, 236, 243, 244, 235, 154, 155, 66, 194, 195, 253, \
    192, 193, 65, 193, 67, 68, 171, 73, 173, 171, 172, 172, 80, 76, 172, 79, \
    80, 170, 81, 82, 82, 80, 85, 86, 85, 86, 82, 85, 88, 180, 232, 27, \
    233, 95, 135, 235, 24, 4, 141, 242, 155, 156, 211, 47, 128, 194, 61, 253, \
    4, 141, 20, 140, 4, 141, 135, 140, 4, 135, 235, 140, 234, 234, 235, 233, \
    234, 24, 137, 233, 234, 26, 27, 138

/* Each bank is ordered like the master palette: UI and character paints,
 * then stone, wood, grass, pink, sky, violet, candy, mint, peach, blood,
 * lava, flesh, bone, sick green and steel. Glass and lamplight follow. */
static const uint8_t park_banks[2][2][PARK_INKS] = {
    {
        { /* Day, foreground */
            PARK_STANDARD_PAINT,
            R8(STONE, 0,1,2,3,4,5,6,7),
            R8(WOOD, 0,1,2,3,4,5,6,7),
            R8(GRASS, 0,1,2,3,4,5,6,7),
            R8(PASTEL_PINK, 0,1,2,3,4,5,6,7),
            R8(SKY, 0,1,2,3,4,5,6,7),
            R8(VAPE, 0,1,2,3,4,5,6,7),
            R8(CANDY, 0,1,2,3,4,5,6,7),
            R8(MINT, 0,1,2,3,4,5,6,7),
            R8(PEACH, 0,1,2,3,4,5,6,7),
            R8(BLOOD, 0,1,2,3,4,5,6,7),
            R8(LAVA, 0,1,2,3,4,5,6,7),
            R8(FLESH, 0,1,2,3,4,5,6,7),
            R8(BONE, 0,1,2,3,4,5,6,7),
            R8(SICK, 0,1,2,3,4,5,6,7),
            R8(STEEL, 0,1,2,3,4,5,6,7),
            R8(SKY, 0,1,2,3,4,5,6,7),
            PAL_PAINT(PAINT_BONE,0), PAL_RAMP(RAMP_WOOD,6),
        },
        { /* Day, distant */
            PARK_STANDARD_PAINT,
            R8(STONE, 1,2,3,4,5,5,6,6),
            R8(WOOD, 1,2,3,4,5,5,6,6),
            R8(MINT, 1,2,3,4,4,4,5,5),
            R8(PASTEL_PINK, 2,3,3,4,5,5,6,6),
            R8(SKY, 2,3,4,4,5,5,6,6),
            R8(VAPE, 1,2,3,4,5,5,6,6),
            R8(CANDY, 1,2,3,4,5,5,6,6),
            R8(MINT, 1,2,3,4,5,5,6,6),
            R8(PEACH, 1,2,3,4,5,5,6,6),
            R8(BLOOD, 1,2,3,4,5,5,6,6),
            R8(LAVA, 1,2,3,4,5,5,6,6),
            R8(FLESH, 1,2,3,4,5,5,6,6),
            R8(BONE, 1,2,3,4,5,5,6,6),
            R8(SICK, 1,2,3,4,5,5,6,6),
            R8(STEEL, 1,2,3,4,5,5,6,6),
            R8(SKY, 1,2,3,4,5,5,6,6),
            PAL_PAINT(PAINT_BONE,0), PAL_RAMP(RAMP_WOOD,6),
        },
    },
    {
        { /* Evening, foreground */
            PARK_EVENING_PAINT,
            R8(STONE, 0,1,1,2,3,4,5,6),
            R8(WOOD, 0,0,1,2,3,3,4,5),
            R8(MINT, 0,0,1,1,2,3,3,4),
            R8(VAPE, 0,0,1,2,2,3,4,5),
            R8(SKY, 0,1,1,2,2,3,4,5),
            R8(VAPE, 0,0,1,2,2,3,4,5),
            R8(CANDY, 0,0,1,2,2,3,4,5),
            R8(MINT, 0,0,1,1,2,3,4,5),
            R8(STONE, 0,1,2,2,3,4,5,6),
            R8(BLOOD, 0,0,1,1,2,3,4,5),
            R8(LAVA, 0,0,1,2,3,4,5,6),
            R8(FLESH, 0,0,1,2,2,3,4,5),
            R8(STEEL, 0,1,2,2,3,4,5,6),
            R8(MINT, 0,0,1,1,2,2,3,4),
            R8(STEEL, 0,1,1,2,2,3,4,5),
            R8(CANDY, 0,1,2,3,4,5,6,7),
            PAL_PAINT(PAINT_BONE,0), PAL_RAMP(RAMP_WOOD,6),
        },
        { /* Evening, distant */
            PARK_EVENING_PAINT,
            R8(STONE, 1,1,2,2,3,3,4,5),
            R8(STONE, 1,1,1,2,2,3,4,4),
            R8(MINT, 0,1,1,1,2,2,2,3),
            R8(VAPE, 1,1,2,2,2,3,3,4),
            R8(SKY, 1,1,2,2,2,3,3,4),
            R8(VAPE, 1,1,2,2,2,3,3,4),
            R8(WOOD, 1,1,2,2,3,3,4,5),
            R8(MINT, 0,1,1,2,2,2,3,4),
            R8(STONE, 1,1,2,2,3,3,4,5),
            R8(STONE, 1,1,1,2,2,2,3,4),
            R8(FLESH, 1,1,2,2,3,3,4,5),
            R8(STONE, 1,1,2,2,3,3,4,4),
            R8(STEEL, 1,1,2,2,3,3,4,5),
            R8(MINT, 0,1,1,1,2,2,2,3),
            R8(STEEL, 1,1,2,2,2,3,3,4),
            R8(CANDY, 0,1,2,3,3,4,5,6),
            PAL_PAINT(PAINT_BONE,0), PAL_RAMP(RAMP_WOOD,6),
        },
    },
};
#undef PARK_STANDARD_PAINT
#undef PARK_EVENING_PAINT
#undef R8

static const uint8_t (*park_light_rows)[PARK_INKS] = park_banks[0];
static inline void park_light_begin(int dusk)
{
    park_light_rows = park_banks[dusk != 0];
}
static inline int park_is_evening(void)
{
    return park_light_rows == park_banks[1];
}
static inline unsigned park_glass_ink(uint8_t sky_ink)
{
    return PARK_GLASS + (sky_ink & 7u);
}
static inline uint8_t park_surface_ink(unsigned material, int depth)
{
    return park_light_rows[depth >= 512][material];
}
/* Between 448 and 576 units the two banks meet. A surface there is drawn
 * as a 50% dither of both, so the far bank fades in instead of switching
 * at one line. Returns the other bank's paint, or 0 outside the band. */
static inline uint8_t park_band_ink(unsigned material, int depth)
{
    return depth >= 448 && depth < 576 ? park_light_rows[depth < 512][material] : 0;
}

/* Sprites retain lighter skin and clothing values than the surroundings.
 * The first two entries keep both transparency and the ink outline intact. */
static inline uint8_t park_evening_ink(uint8_t index)
{
    static const uint8_t dusk_actor[256] = {
        0, 1, 21, 20, 19, 23, 20, 162, 197, 195, 3, 33, 210, 52, 180, 100,
        20, 3, 21, 24, 253, 254, 22, 138, 139, 25, 26, 137, 226, 34, 7, 209,
        12, 28, 161, 7, 163, 162, 181, 142, 228, 129, 237, 47, 48, 149, 200, 201,
        202, 97, 98, 122, 244, 246, 237, 244, 245, 15, 65, 156, 157, 195, 196, 197,
        64, 154, 155, 67, 68, 196, 70, 70, 74, 73, 173, 74, 76, 77, 73, 79,
        80, 171, 180, 181, 16, 85, 88, 180, 88, 180, 181, 91, 92, 181, 133, 134,
        135, 131, 132, 129, 235, 20, 3, 243, 55, 15, 218, 43, 52, 9, 69, 8,
        20, 142, 3, 236, 237, 142, 132, 236, 237, 96, 132, 236, 135, 132, 100, 95,
        96, 235, 145, 95, 96, 232, 233, 234, 136, 22, 250, 5, 24, 19, 141, 16,
        144, 145, 134, 127, 96, 132, 100, 237, 152, 64, 154, 65, 155, 156, 157, 237,
        160, 161, 34, 7, 163, 20, 142, 3, 168, 169, 170, 171, 172, 172, 173, 174,
        176, 177, 178, 179, 179, 82, 181, 16, 94, 146, 97, 186, 98, 150, 237, 3,
        192, 193, 194, 194, 61, 196, 197, 3, 200, 226, 147, 132, 129, 115, 237, 3,
        208, 224, 31, 210, 211, 212, 33, 228, 224, 210, 211, 47, 186, 187, 125, 237,
        224, 225, 160, 201, 227, 132, 129, 237, 232, 233, 234, 24, 235, 236, 142, 3,
        240, 241, 242, 242, 243, 244, 245, 15, 248, 249, 250, 23, 24, 19, 141, 16,
    };
    return dusk_actor[index];
}

#endif

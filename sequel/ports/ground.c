/* Draw the district in the logical 240x160 viewport used by the shared
 * survey pegs, footprints and characters. A map cell spans 64 world units. */
#include "../slice/hoof_platform.h"
#include "doomo/palette.h"
#include "doomo/textures.h"

typedef struct {
    const uint8_t *source;
    DoomoImage image;
    uint8_t pixels[16 * 16];
} GroundTile;

static GroundTile tiles[TEX_COUNT_ALL];
static const DoomoImage *tile_image(int texture, uint16_t time)
{
    GroundTile *tile = &tiles[texture];
    const uint8_t *pixels = texture_pixels(texture, time);
    if (!pixels) return NULL;
    if (pixels != tile->source) {
        for (int y = 0; y < 16; y++)
            for (int x = 0; x < 16; x++)
                tile->pixels[y * 16 + x] = pixels[(y * 4 + 2) * 64 + x * 4 + 2];
        tile->image = (DoomoImage){16, 16, tile->pixels, doomo_image_new_uid()};
        tile->source = pixels;
    }
    return &tile->image;
}

void hoof_ground_draw(const DoomoOverworldView *view)
{
    const DoomoMap *map = view->map;
    int sx = (FIX2INT(view->cx) / 4 - 120) & ~1;
    int sy = FIX2INT(view->cy) / 4 - 80;
    plat_rect(0, 0, 240, 160, PAL_RAMP(RAMP_GRASS, 4));
    for (int y = DOOMO_MAX(0, sy / 16); y < map->h && y * 16 - sy < 160; y++) {
        for (int x = DOOMO_MAX(0, sx / 16); x < map->w && x * 16 - sx < 240; x++) {
            const DoomoCell *cell = &map->cells[y * map->w + x];
            int texture = cell->wall ? cell->wall : cell->floor_tex;
            const DoomoImage *image = tile_image(texture, view->time);
            if (image) plat_image(x * 16 - sx, y * 16 - sy, image, 1, 0, 0);
        }
    }
}

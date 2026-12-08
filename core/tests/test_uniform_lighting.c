/* Whole-view shading must keep a flat opaque surface flat: night and
 * atmosphere colour should not introduce a screen-space dot pattern.
 * Transparent sprite coverage is an independent, deliberately retained rule. */
#include "test.h"

static DoomoMap lighting_map;
static uint8_t lighting_pixels[16 * 16];

static void lighting_view(DoomoOverworldView *view, DoomoBillboard *sprite,
                          DoomoImage *image, int daylight, int tint, int strength)
{
    int i;
    memset(&lighting_map, 0, sizeof lighting_map);
    lighting_map.w = lighting_map.h = 8;
    for (i = 0; i < 64; i++) {
        lighting_map.cells[i].floor_tex = TEX_GRASS;
        lighting_map.cells[i].ceil_tex = DOOMO_TEX_SKY;
        lighting_map.cells[i].ceil_h = 12;
        lighting_map.cells[i].light = 15;
    }
    memset(lighting_pixels, PAL_RAMP(RAMP_GRASS, 5), sizeof lighting_pixels);
    *image = (DoomoImage){16, 16, lighting_pixels, 0};
    memset(sprite, 0, sizeof *sprite);
    sprite->img = image;
    sprite->x = sprite->y = INT2FIX(3 * 64 + 32);
    sprite->scale = 256;
    sprite->flags = BB_FULLBRIGHT;
    memset(view, 0, sizeof *view);
    view->map = &lighting_map;
    view->cx = sprite->x; view->cy = sprite->y;
    view->vx = 7; view->vy = 9; view->vw = 48; view->vh = 40;
    view->daylight = (uint8_t)daylight;
    view->tint = (uint8_t)tint; view->tint_level = (uint8_t)strength;
    view->sprites = sprite; view->sprite_count = 1;
    plat_clear(PAL_UI_CREAM);
    plat_overworld(view);
}

TEST(overworld_night_keeps_flat_sprite_colour_uniform)
{
    DoomoOverworldView view;
    DoomoBillboard sprite;
    DoomoImage image;
    int daylight, x, y;
    for (daylight = 0; daylight < 16; daylight++) {
        uint8_t first;
        lighting_view(&view, &sprite, &image, daylight, TINT_NONE, 0);
        first = nat_fb[13 * nat_w + 23];
        for (y = 13; y < 29; y++) for (x = 23; x < 39; x++)
            CHECK_MSG(nat_fb[y * nat_w + x] == first,
                      "night %d introduces a screen-space pattern at %d,%d", daylight, x, y);
        CHECK_EQ(nat_fb[8 * nat_w + 23], PAL_UI_CREAM);
        CHECK_EQ(nat_fb[13 * nat_w + 6], PAL_UI_CREAM);
        CHECK_EQ(nat_fb[49 * nat_w + 23], PAL_UI_CREAM);
        CHECK_EQ(nat_fb[13 * nat_w + 55], PAL_UI_CREAM);
    }
}

TEST(overworld_atmosphere_keeps_flat_sprite_colour_uniform)
{
    DoomoOverworldView view;
    DoomoBillboard sprite;
    DoomoImage image;
    int tint, strength, x, y;
    for (tint = TINT_RED; tint < TINT_COUNT; tint++)
        for (strength = 0; strength <= 16; strength++) {
            uint8_t first;
            lighting_view(&view, &sprite, &image, 7, tint, strength);
            first = nat_fb[13 * nat_w + 23];
            for (y = 13; y < 29; y++) for (x = 23; x < 39; x++)
                CHECK_MSG(nat_fb[y * nat_w + x] == first,
                          "tint %d strength %d introduces a screen-space pattern at %d,%d",
                          tint, strength, x, y);
            CHECK_EQ(nat_fb[8 * nat_w + 23], PAL_UI_CREAM);
            CHECK_EQ(nat_fb[13 * nat_w + 6], PAL_UI_CREAM);
        }
}

TEST(uniform_tint_tables_preserve_endpoints_and_emission)
{
    int tint, level, i;
    for (tint = 0; tint < TINT_COUNT; tint++)
        for (i = 0; i < 256; i++) {
            CHECK_EQ(palette_tint_blend(tint, -10)[i], i);
            CHECK_EQ(palette_tint_blend(tint, 0)[i], i);
            CHECK_EQ(palette_tint_blend(tint, 16)[i], doomo_tintmap[tint][i]);
            CHECK_EQ(palette_tint_blend(tint, 100)[i], doomo_tintmap[tint][i]);
            for (level = 0; level <= 16; level++) {
                const uint8_t *map = palette_tint_blend(tint, level);
                CHECK_EQ(map[i] == 0, i == 0);
                if (doomo_tintmap[tint][i] == i) CHECK_EQ(map[i], i);
            }
        }
    for (level = -1; level <= 17; level++) for (i = 0; i < 256; i++) {
        CHECK_EQ(palette_tint_blend(-1, level)[i], i);
        CHECK_EQ(palette_tint_blend(TINT_COUNT, level)[i], i);
    }
}

TEST(uniform_tint_tables_are_nearest_strength_blends)
{
    int tint, level, i;
    /* Independent runtime RGB/nearest-colour helpers check the host-generated
     * table. Endpoints are covered separately so duplicate palette indices
     * remain identities instead of being collapsed by nearest-colour ties. */
    for (tint = 1; tint < TINT_COUNT; tint++) for (level = 1; level < 16; level++)
        for (i = 1; i < 256; i++) {
            uint8_t a[3], b[3], expected;
            int to = doomo_tintmap[tint][i];
            if (to == i) continue;
            palette_rgb((uint8_t)i, &a[0], &a[1], &a[2]);
            palette_rgb((uint8_t)to, &b[0], &b[1], &b[2]);
            expected = palette_nearest((a[0] * (16 - level) + b[0] * level + 8) / 16,
                                       (a[1] * (16 - level) + b[1] * level + 8) / 16,
                                       (a[2] * (16 - level) + b[2] * level + 8) / 16);
            CHECK_MSG(palette_tint_blend(tint, level)[i] == expected,
                      "uniform tint %d/%d colour %d differs from its nearest RGB blend", tint, level, i);
        }
}

TEST(uniform_shading_preserves_translucent_sprite_coverage)
{
    DoomoOverworldView view;
    DoomoBillboard sprite;
    DoomoImage image;
    uint8_t background[16 * 16], shaded;
    int x, y;
    lighting_view(&view, &sprite, &image, 3, TINT_PURPLE, 4);
    shaded = nat_fb[13 * nat_w + 23];
    view.sprite_count = 0;
    plat_overworld(&view);
    for (y = 0; y < 16; y++) for (x = 0; x < 16; x++)
        background[y * 16 + x] = nat_fb[(13 + y) * nat_w + 23 + x];
    view.sprite_count = 1;
    sprite.flags |= BB_TRANSLUCENT;
    lighting_pixels[0] = 0;
    plat_overworld(&view);
    for (y = 0; y < 16; y++) for (x = 0; x < 16; x++) {
        int sx = 23 + x, sy = 13 + y;
        uint8_t expected = ((sx + sy) & 1) || !(x || y) ? background[y * 16 + x] : shaded;
        CHECK_EQ(nat_fb[sy * nat_w + sx], expected);
    }
}

/* The test's function-entry instrumentation counts actual rasterizer calls.
 * Shipping builds have no hook, counter or diagnostic branch. */
#include "park_view.c"
#include <stdio.h>
#include <string.h>

static uint8_t pixels[160][240], reference[160][240];
static unsigned polygon_calls, failures;

void __cyg_profile_func_enter(void *callee, void *caller)
    __attribute__((no_instrument_function));
void __cyg_profile_func_exit(void *callee, void *caller)
    __attribute__((no_instrument_function));

void __cyg_profile_func_enter(void *callee, void *caller)
{
    (void)caller;
    if (callee == (void *)(uintptr_t)polygon) ++polygon_calls;
}

void __cyg_profile_func_exit(void *callee, void *caller)
{
    (void)callee;
    (void)caller;
}

void plat_clear(uint8_t color) { memset(pixels, color, sizeof pixels); }
void plat_rect(int x, int y, int w, int h, uint8_t color)
{
    int left = max(0, x), right = min(240, x + w);
    int top = max(0, y), bottom = min(160, y + h);
    if (left >= right) return;
    for (int row = top; row < bottom; ++row)
        memset(&pixels[row][left], color, (size_t)(right - left));
}
void plat_text(int x, int y, const char *s, uint8_t color)
{
    (void)x; (void)y; (void)s; (void)color;
}
uint32_t doomo_image_new_uid(void) { static uint32_t uid; return ++uid; }

static int image_w, image_h, image_x, image_y;
static uint32_t last_uid;
void plat_image(int x, int y, const DoomoImage *image, int scale,
                int flags, uint8_t color)
{
    image_w=image->w; image_h=image->h; image_x=x; image_y=y; last_uid=image->uid;
    (void)scale; (void)flags; (void)color;
}

static int ink_pixels(int color)
{
    int n=0;
    for (int y=TOP; y<BOTTOM; ++y)
        for (int x=0; x<WIDTH; ++x) n += pixels[y][x] == color;
    return n;
}

static void near_plane(void)
{
    camera_x=0; camera_y=256; camera_z=94;
    /* The near edge lies outside the frustum. Its intersections are at
     * y=188, rising from z=70 by 10*68/83 and tapering 13*68/83 per side. */
    World a={-27,120,70}, b={27,120,70}, c={14,203,80}, d={-14,203,80};
    plat_clear(0);
    face(a,b,(World){17,188,78},(World){-17,188,78},1);
    memcpy(reference,pixels,sizeof pixels);
    if (ink_pixels(1)==0) ++failures;
    plat_clear(0);
    face(a,b,c,d,1);
    if (memcmp(reference,pixels,sizeof pixels)) {
        fprintf(stderr,"Crossing roof plane differs from its clipped quadrilateral\n");
        ++failures;
    }
    plat_clear(0);
    face(d,c,b,a,1);
    if (memcmp(reference,pixels,sizeof pixels)) {
        fprintf(stderr,"Reversed shared edge changed its near-plane intersection\n");
        ++failures;
    }
    plat_clear(0);
    polygon_calls=0;
    face((World){-20,200,70},(World){20,200,70},c,d,1);
    facade(-20,20,200,60,80,1);
    if (polygon_calls || ink_pixels(1)) {
        fprintf(stderr,"Geometry behind the near plane reached the rasterizer\n");
        ++failures;
    }
}

static void landmarks(void)
{
    /* The front of the station has passed the lens, but its pitched side
     * remains visible from the path. Walking behind its center cuts it away. */
    camera_x=349; camera_y=680+ARM; camera_z=94;
    plat_clear(0);
    building(0);
    if (ink_pixels(COL(PEACH,4)) < 20 || !ink_pixels(COL(PASTEL_PINK,2))) {
        fprintf(stderr,"The field station disappeared beside the walking camera\n");
        ++failures;
    }
    camera_x=224;
    plat_clear(0);
    building(0);
    if (ink_pixels(0) != WIDTH*(BOTTOM-TOP)) {
        fprintf(stderr,"The station covers the resident on its far side\n");
        ++failures;
    }
    camera_x=HOOF_BANDSTAND_X; camera_y=HOOF_BANDSTAND_Y+ARM;
    plat_clear(0);
    bandstand(0,0,0);
    memcpy(reference,pixels,sizeof pixels);
    plat_clear(0);
    bandstand(1,0,0);
    int changed=0;
    for (int y=TOP; y<BOTTOM; ++y)
        for (int x=0; x<WIDTH; ++x)
            if (pixels[y][x] != reference[y][x]) {
                /* Linen is inside the right bay, below the canopy. */
                if (x < 124 || x > 145 || y < 60 || y > 85) ++failures;
                ++changed;
            }
    if (changed < 20 || !ink_pixels(PAL_UI_CREAM)) {
        fprintf(stderr,"Delivered linens are hidden by the bandstand\n");
        ++failures;
    }
}

int main(void)
{
    /* At depths 136 and 68, projection scale is exactly 1 and 2. These
     * hand-derived planes catch either off-by-one at the viewport edges,
     * reversed winding above the camera, and both depth clamps. */
    static const struct {
        const char *name;
        int y0, y1, z, first_row, last_row;
        unsigned calls, pixel_count;
    } cases[] = {
        {"level with camera", 120, 188, 94, 160, -1, 0, 0},
        {"ends at top", 120, 188, 106, 160, -1, 0, 0},
        {"starts at bottom", 120, 188, -3, 160, -1, 0, 0},
        {"first visible row", 120, 188, 105, 15, 15, 1, 0},
        {"last visible row", 120, 188, -2, 123, 123, 1, 0},
        {"one complete row", 120, 188, 93, 28, 28, 1, 64},
        {"reversed depth", 188, 120, 93, 28, 28, 1, 64},
        {"near depth clamp", 200, 240, 93, 160, -1, 0, 0},
        {"far depth clamp", -800, -900, 0, 160, -1, 0, 0},
        {"distant ground inlay", -400, -398, 0, 160, -1, 0, 0}
    };
    hoof_park_prepare();
    static uint8_t person[16*24];
    DoomoImage source={16,24,person,41};
    camera_x=256; camera_y=864+2*ARM; camera_z=94;
    porch_resident(&source,256,864);
    if (image_w!=8 || image_h!=12 || image_x!=116 ||
        image_y+image_h!=project(256,864,hoof_slice_ground(256,864)).y) return 1;
    uint32_t cached=last_uid;
    porch_resident(&source,256,864);
    if (last_uid!=cached) return 1;
    source.uid=42;
    porch_resident(&source,256,864);
    if (last_uid==cached) return 1;
    camera_x = 0;
    camera_y = 256;
    camera_z = 94;
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        unsigned count = 0;
        int first_row = 160, last_row = -1;
        plat_clear(0);
        polygon_calls = 0;
        horizontal(0, cases[i].y0, 64, cases[i].y1, cases[i].z, 1);
        for (int y = 0; y < 160; ++y)
            for (int x = 0; x < 240; ++x)
                if (pixels[y][x]) {
                    ++count;
                    first_row = min(first_row, y);
                    last_row = max(last_row, y);
                }
        if (first_row != cases[i].first_row || last_row != cases[i].last_row ||
            (cases[i].pixel_count && count != cases[i].pixel_count)) {
            fprintf(stderr, "%s: rows %d..%d, pixels %u\n", cases[i].name,
                    first_row, last_row, count);
            ++failures;
        }
        if (polygon_calls != cases[i].calls) {
            fprintf(stderr, "%s: %u scan conversions, expected %u\n",
                    cases[i].name, polygon_calls, cases[i].calls);
            ++failures;
        }
    }
    near_plane();
    landmarks();
    printf("Hoof field: %u horizontal fixtures, clipped faces and landmarks, %u failures\n",
           (unsigned)(sizeof cases / sizeof cases[0]), failures);
    return failures != 0;
}

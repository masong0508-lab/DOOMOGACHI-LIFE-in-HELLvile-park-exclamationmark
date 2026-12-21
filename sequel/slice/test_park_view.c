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
void plat_checker(int x, int y, int w, int h, uint8_t color)
{
    for (int j = 0; j < h; ++j)
        for (int i = (j & 1); i < w; i += 2)
            if (x+i >= 0 && x+i < 240 && y+j >= 0 && y+j < 160) pixels[y+j][x+i] = color;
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
    (void)color;
    if (scale < 1 || !image->pix) return;
    for (int row = 0; row < image->h * scale; ++row)
        for (int col = 0; col < image->w * scale; ++col) {
            int sx = col / scale, sy = row / scale;
            if (flags & IMG_FLIPX) sx = image->w - 1 - sx;
            uint8_t c = image->pix[sy * image->w + sx];
            if (c && x+col >= 0 && x+col < 240 && y+row >= 0 && y+row < 160) pixels[y+row][x+col] = c;
        }
}

static int ink_pixels(int color)
{
    int n=0;
    for (int y=TOP; y<BOTTOM; ++y)
        for (int x=0; x<WIDTH; ++x) n += pixels[y][x] == color;
    return n;
}

static void water_and_sky(void)
{
    const Pond *p=&ponds[0];
    int x=p->x+p->tree_x;
    camera_x=x; camera_y=530; camera_z=94;
    walker_x=camera_x-SHOULDER; walker_y=camera_y-ARM;
    park_light_begin(0);
    plat_clear(0);
    /* Only the western sliver of the crown is over water in this strip. */
    pond_reflection(p,(World){x-14,210,-4},(World){x-3,210,-4},
                    (World){x-14,276,-4},(World){x-3,276,-4});
    int marks=0, right=project(x-3,210,-4).x;
    for (int row=TOP;row<BOTTOM;++row)
        for (int col=0;col<WIDTH;++col) if (pixels[row][col]) {
            if (col>=right) {
                fprintf(stderr,"Reflection past wet edge at %d,%d\n",col,row);
                ++failures;
            }
            ++marks;
        }
    if (marks<4) {
        fprintf(stderr,"The north-bank tree lost its clipped reflection\n");
        ++failures;
    }
    /* Distant atlas tiles are opaque and retain several distinct depth
     * layers in both lighting phases. Changing phase invalidates their UID. */
    uint32_t day_uid=0;
    for (int dusk=0;dusk<=1;++dusk) {
        uint8_t used[256]={0};
        bake_sky(dusk);
        for (int tile_i=0;tile_i<SKY_TILES;++tile_i)
            for (int j=0;j<SKY_TILE_W*SKY_ROWS;++j) used[ridge_images[tile_i].pix[j]]=1;
        int colors=0;
        for (int j=1;j<256;++j) colors+=used[j];
        if (used[0] || colors<6 || !used[dusk ? COL(VAPE,4) : COL(SKY,6)] ||
            !used[dusk ? COL(MINT,1) : COL(MINT,3)] || ridge_images[0].uid==day_uid) {
            fprintf(stderr,"Sky phase %d: %d colors, transparent=%d, UID %u (was %u)\n",
                    dusk,colors,used[0],(unsigned)ridge_images[0].uid,(unsigned)day_uid);
            ++failures;
        }
        day_uid=ridge_images[0].uid;
    }
}

static void near_plane(void)
{
    camera_x=0; camera_y=256; camera_z=94;
    walker_x=camera_x-SHOULDER; walker_y=camera_y-ARM;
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
    walker_x=camera_x-SHOULDER; walker_y=camera_y-ARM;
    plat_clear(0);
    building(0);
    if (ink_pixels(COL(PEACH,4)) < 20 || !ink_pixels(COL(PASTEL_PINK,2))) {
        fprintf(stderr,"The field station disappeared beside the walking camera\n");
        ++failures;
    }
    camera_x=224;
    walker_x=camera_x-SHOULDER; walker_y=camera_y-ARM;
    plat_clear(0);
    building(0);
    if (ink_pixels(0) != WIDTH*(BOTTOM-TOP)) {
        fprintf(stderr,"The station covers the resident on its far side\n");
        ++failures;
    }
    camera_x=HOOF_BANDSTAND_X; camera_y=HOOF_BANDSTAND_Y+ARM;
    walker_x=camera_x-SHOULDER; walker_y=camera_y-ARM;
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

/* The same authored blue is used on water and on glass. Only the latter
 * is emissive at dusk, including the rectangular and projected paths. */
static void material_lighting(void)
{
    camera_x=0; camera_y=256; camera_z=94;
    walker_x=camera_x-SHOULDER; walker_y=camera_y-ARM;
    park_light_begin(1);
    plat_clear(0);
    unsigned glass=park_glass_ink(COL(SKY,4));
    facade(-25,-7,120,92,100,glass);
    face((World){7,120,92}, (World){25,120,92},
         (World){25,120,100}, (World){7,120,100}, COL(SKY,4));
    if (pixels[25][105]!=COL(CANDY,4) || pixels[25][135]!=COL(SKY,2) ||
        pixels[TOP-1][105] || pixels[BOTTOM][135]) {
        fprintf(stderr,"Night windows, water or viewport clipping changed\n");
        ++failures;
    }
    if (park_evening_ink(0) || park_evening_ink(PAL_BLACK)!=PAL_BLACK ||
        park_evening_ink(PAL_WHITE)==PAL_WHITE ||
        park_surface_ink(COL(PEACH,6),200)==park_surface_ink(COL(PEACH,6),640)) {
        fprintf(stderr,"Evening foreground, distant field or actor values collapsed\n");
        ++failures;
    }
    park_light_begin(0);
    if (park_surface_ink(glass,200)!=COL(SKY,4)) {
        fprintf(stderr,"Daylight failed to restore the glass palette\n");
        ++failures;
    }
}

static void evening_fitting_and_casts(void)
{
    uint8_t art[16*24] = {0,PAL_BLACK,PAL_WHITE};
    DoomoImage source = {16,24,art,400};
    park_light_begin(0);
    const DoomoImage *lit = hoof_park_evening_pose(&source);
    if (lit == &source || lit->pix[0] || lit->pix[1] != PAL_BLACK ||
        lit->pix[2] != park_evening_ink(PAL_WHITE) || art[2] != PAL_WHITE ||
        hoof_park_evening_pose(&source)->uid != lit->uid) {
        fprintf(stderr,"Wardrobe and field evening poses lost their paint or identity\n");
        ++failures;
    }
    uint32_t uid = lit->uid;
    source.uid = 401;
    if (hoof_park_evening_pose(&source)->uid == uid) ++failures;
    /* The station casts across the north edge of the avenue. Its projected
     * paving and grass darken in their own palette families. */
    camera_x=anchor[HOOF_PLACE_HOME][0]; camera_y=anchor[HOOF_PLACE_HOME][1]+ARM;
    walker_x=camera_x-SHOULDER; walker_y=camera_y-ARM;
    camera_z=CAMERA_HEIGHT;
    plat_clear(0);
    draw_cast_shadows();
    if (!cast_count || cast_count == sizeof cast_patches/sizeof cast_patches[0] ||
        !ink_pixels(shadow_ink('=')) || !ink_pixels(shadow_ink('.'))) {
        fprintf(stderr,"Building cast is missing, truncated or loses the receiving material\n");
        ++failures;
    }
}

static void moving_hillside_actor(void)
{
    static const uint8_t art[16*24] = {0,PAL_BLACK};
    const DoomoImage walker = {16,24,art,701};
    for (int y=192; y<800; y+=16) for (int x=64; x<1450; x+=16) {
        int dest=x+24, start_h=hoof_slice_ground(x,y), end_h=hoof_slice_ground(dest,y);
        if (max(start_h,end_h)-min(start_h,end_h)<6) continue;
        hoof_park_view(224,1056,&walker,0,0,0,0,0,NULL,NULL,0);
        hoof_park_view(x,y,&walker,0,0,0,0,0,NULL,NULL,0);
        hoof_park_view(dest,y,&walker,0,0,0,0,0,NULL,NULL,3);
        /* The camera is still on the incline, but the actor's feet belong
         * on the real destination floor plus the discrete jump height. */
        Point feet=project(dest,y,end_h+3);
        if (camera_x == dest+SHOULDER || camera_z-CAMERA_HEIGHT == end_h) continue;
        if (last_uid != walker.uid || image_x+walker.w/2 != feet.x ||
            image_y+walker.h != feet.y) {
            fprintf(stderr,"Hillside actor feet detached: (%d,%d), expected (%d,%d)\n",
                    image_x+walker.w/2,image_y+walker.h,feet.x,feet.y);
            ++failures;
        }
        return;
    }
    fprintf(stderr,"No graded hillside fixture exercised the easing difference\n");
    ++failures;
}

/* The field paints every pixel of the frame itself (Dec 21: only the HUD
 * bands are cleared, not the whole frame): a frame drawn over garbage must
 * equal one drawn over a clean surface, in both views and at dusk. */
static void covers_the_frame(void)
{
    static uint8_t person[16*24];
    DoomoImage body={16,24,person,77};
    static const int spots[][2]={{224,864},{640,600},{1100,400},{500,1100},{300,300},{1300,900}};
    for (int lower=0;lower<=1;++lower)
        for (unsigned i=0;i<sizeof spots/sizeof spots[0];++i) {
            hoof_camera.lower=(uint8_t)lower;
            memset(pixels,0,sizeof pixels);
            hoof_park_view(spots[i][0],spots[i][1],&body,0,0,0,0,i&3,NULL,NULL,0);
            memcpy(reference,pixels,sizeof pixels);
            memset(pixels,0xA5,sizeof pixels);
            hoof_park_view(spots[i][0],spots[i][1],&body,0,0,0,0,i&3,NULL,NULL,0);
            if (memcmp(reference,pixels,sizeof pixels)) {
                fprintf(stderr,"Field view %u (lower %d) leaves pixels of the previous frame\n",i,lower);
                ++failures;
            }
        }
    hoof_camera.lower=0;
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
    walker_x=camera_x-SHOULDER; walker_y=camera_y-ARM;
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
    for (unsigned p=0;p<sizeof ponds/sizeof ponds[0];++p)
        for (int row=0;row<(int)HOOF_SLICE_H;++row)
            for (unsigned i=0;i+1<ponds[p].count;++i) {
                int first=row*CELL-ponds[p].y, y=ponds[p].sections[i].y;
                if ((i>=pond_bands[p][row].first && i<pond_bands[p][row].end)
                    != (y>=first && y<first+CELL)) {
                    fprintf(stderr,"Wrong pond row range: pond %u, row %d, section %u\n",p,row,i);
                    ++failures;
                }
            }
    water_and_sky();
    near_plane();
    landmarks();
    material_lighting();
    evening_fitting_and_casts();
    moving_hillside_actor();
    covers_the_frame();
    printf("Hoof field: %u horizontal fixtures, clipped faces and landmarks, %u failures\n",
           (unsigned)(sizeof cases / sizeof cases[0]), failures);
    return failures != 0;
}

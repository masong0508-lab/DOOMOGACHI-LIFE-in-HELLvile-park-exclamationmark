/* Hoof's PS1 GPU field: the park as GTE-transformed, OT-sorted polygons.
 *
 * p3_world.c builds the static world once at boot (integer maths only;
 * the R3000 has no FPU) as compact vertices and polygons grouped into
 * objects, and builds the per-frame pieces (residents, the waterwheel,
 * park games, dusk lamps) the same way. p3_gpu.c owns VRAM, the ordering
 * table and the GTE. p3_hook.c swaps it in for park_view.c's entry points.
 * The scene follows the PS2 GS field (ps2/src/hoof3d/h3_field.c) at PS1
 * scale: same camera, same places, fewer polygons. */
#ifndef HOOF_P3_H
#define HOOF_P3_H
#include <stdint.h>
#include "doomo/types.h"
#include "../../../slice/park_play.h"

/* The 320x240 screen: HUD bars of the 240x160 frame at 1:1 over ink, the
 * field between them across the full width (the PS2 layout at half size). */
enum { P3_W = 320, P3_H = 240, P3_TOP = 23, P3_BOTTOM = 196, P3_HUD_LEFT = 40,
       P3_HUD_TOP_Y = 8 };

typedef struct {
    int x, y, lift, facing, dusk, escorting, supplied;
    unsigned route_stage, call_stage, clock;
    const DoomoImage *resident, *housemate;
    const ParkPlay *play;
} P3View;

typedef struct {
    unsigned polys, verts, objects, culled_back, fogged, bytes;
} P3Stats;

/* ---- World data (p3_world.c) ------------------------------------------ */
/* 12 bytes, word aligned: the GTE loads x,y and z as two words. */
typedef struct { int16_t x, y, z; uint8_t c[2][3]; } __attribute__((aligned(4))) P3Vtx;
/* Poly flags: a quad (else a triangle), two-sided, and drawn just in front
 * of its neighbours (a decal painted on a face: glass, signs). */
enum { P3F_QUAD = 1, P3F_TWO = 2, P3F_NEAR = 4 };
typedef struct { uint16_t v[4]; uint8_t uv[4][2]; uint8_t skin, flags; } P3Poly;
/* Draw layers, back to front. Ground is drawn before everything standing
 * on it (the park only dips), so the sort cannot bury a wall in a lawn. */
enum { L_SKY, L_UNDER, L_WATER, L_GROUND, L_FLAT, L_SHADOW, L_POOL, L_OBJ, L_GLOW, L_LAYERS };
enum { O_GROUND, O_TREE, O_TREE_FAR, O_BUILDING, O_HOME, O_LAB, O_MARKET, O_BANDSTAND,
       O_LAMP, O_BENCH, O_MIRROR, O_CELL, O_DYN, O_MODEL };
typedef struct {
    int16_t x0, y0, x1, y1, z1;
    uint8_t kind, layer;
    uint16_t v0, vn, p0, pn;
    uint8_t hidden, coarse;    /* coarse: the last poly is a one-quad LOD */
    int16_t ox, oy, oz;        /* an instance of a model: drawn moved by this */
} P3Object;

/* Skins: a texture with a palette paint baked into its CLUT, or a flat
 * paint (tex = P3T_NONE: vertex colours already carry the paint). */
enum { P3T_GRASS, P3T_PAVE, P3T_GRAVEL, P3T_SOIL, P3T_SAND, P3T_PLASTER, P3T_WOOD,
       P3T_ROOF, P3T_STONE, P3T_LEAF, P3T_BARK, P3T_GLASS, P3T_SIGN, P3T_RES0, P3T_RES1,
       P3T_COUNT, P3T_NONE = 255 };
typedef struct {
    uint8_t tex, paint;
    uint16_t tpage, clut;
    uint8_t avg[3];            /* mean texel colour with the paint */
    uint8_t fogmod[2][3];      /* vertex colour that turns avg into the fog colour */
} P3Skin;
enum { P3_SKINS = 160 };

extern P3Vtx p3_vtx[];
extern P3Poly p3_poly[];
extern P3Object p3_obj[];
extern P3Skin p3_skin[P3_SKINS];
extern unsigned p3_vtx_n, p3_poly_n, p3_obj_n, p3_skin_n, p3_static_obj_n;
extern const uint8_t p3_fog_rgb[2][3];

/* Camera (park_view.c's PS2 lens: arm 196 behind, 102 up, 64 right). */
enum { P3_ARM = 196, P3_CAM_H = 102, P3_SHOULDER = 64, P3_FOCAL = 156,
       P3_CX = 196, P3_HY = 67, P3_NEAR = 28, P3_FAR = 1150,
       P3_FOG_START = 300, P3_FOG_END = 1100 };

void p3_world_build(void);
/* Rebuild the per-frame objects after the static ones and mark hidden
 * objects for this view. */
void p3_world_frame(const P3View *v, int cam_x, int cam_y, int cam_z);
unsigned p3_world_dyn_polys(void);

/* Texture texels (p3_world.c generates, p3_gpu.c uploads): 64x64 4-bit
 * level indices and 16 level colours (index 0 = transparent). */
typedef struct { uint8_t pix[64 * 32]; uint8_t level[16][3]; uint8_t alpha; } P3Texture;
void p3_textures_build(P3Texture *scratch, void (*upload)(int tex, const P3Texture *));
/* Resident billboards: an 8-bit Scale2x copy of the 16x24 pose (32x48). */
const uint8_t *p3_resident_pixels(const DoomoImage *img);

/* ---- GPU side (p3_gpu.c) ---------------------------------------------- */
extern int p3_ready;              /* the GPU field has its VRAM */
extern int p3_view_pending;       /* the last park draw was a field view */
extern P3View p3_last_view;
void p3_init(void);
/* VRAM slots the world builder asks for while making skins. */
uint16_t p3_tex_tpage(int tex);
uint16_t p3_make_clut(const uint16_t rgb555[16]);
void p3_upload_resident(int slot, const uint8_t *pix32x48);
/* Build the frame's ordering table for draw buffer `page`; the HUD bars of
 * `hud` (the 240x160 RGB555 frame) are copied to VRAM and drawn on top.
 * Returns the OT entry to pass to DrawOTag. */
uint32_t *p3_build(int page, const uint16_t *hud, P3Stats *stats);
#endif

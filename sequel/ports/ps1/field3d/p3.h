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
    int yaw, tilt, zoom;   /* the orbit camera (park_camera.h); 0 = chase */
    int plain;             /* a scene with its own light: not the clock's */
} P3View;

typedef struct {
    unsigned polys, verts, objects, culled_back, fogged, bytes;
} P3Stats;

/* ---- World data (p3_world.c) ------------------------------------------ */
/* 8 bytes, word aligned: the GTE loads x,y and z as two words; col picks
 * the baked day and dusk colours from p3_col (Dec 23: the park's 14,651
 * vertices share 676 colour pairs, so the table saves a third of the
 * vertex RAM). */
typedef struct { int16_t x, y, z; uint16_t col; } __attribute__((aligned(4))) P3Vtx;
/* Colour pairs, 0x00bbggrr: [0] day, [1] dusk. The static world's pairs
 * come first (deduplicated), then each frame's moving pieces. */
enum { P3_COLS = 2560 };
extern uint32_t p3_col[2][P3_COLS];
/* The same pairs lit for this minute of the town's clock and its weather
 * (Dec 24): what surfaces are drawn with. Glows and shadows keep p3_col. */
extern uint32_t p3_col_now[P3_COLS];
/* The sky for this minute: zenith, middle, horizon. */
extern uint8_t p3_sky_rgb[3][3], p3_haze_now[3];
/* Follow the clock (p3_world_frame's caller, once a frame). plain: a
 * scene that sets its own evening (a call, the fireflies). */
void p3_daylight(int dusk, int plain);
extern unsigned p3_col_n;
/* Poly flags: a quad (else a triangle), two-sided, and drawn just in front
 * of its neighbours (a decal painted on a face: glass, signs). */
enum { P3F_QUAD = 1, P3F_TWO = 2, P3F_NEAR = 4 };
/* 20 bytes, word aligned so the draw loop reads it as five words. */
typedef struct { uint16_t v[4]; uint8_t uv[4][2]; uint8_t skin, flags; uint16_t pad; } __attribute__((aligned(4))) P3Poly;
/* Draw layers, back to front. Ground is drawn before everything standing
 * on it (the park only dips), so the sort cannot bury a wall in a lawn. */
enum { L_SKY, L_UNDER, L_WATER, L_GROUND, L_FLAT, L_SHADOW, L_POOL, L_OBJ, L_GLOW, L_LAYERS };
enum { O_GROUND, O_TREE, O_TREE_FAR, O_BUILDING, O_HOME, O_LAB, O_MARKET, O_BANDSTAND,
       O_LAMP, O_BENCH, O_MIRROR, O_CELL, O_DYN, O_MODEL };
typedef struct {
    int16_t x0, y0, x1, y1, z1;
    uint8_t kind, layer;
    uint16_t v0, vn, p0, pn;
    uint8_t hidden, coarse;    /* coarse (x8 units, 0 = none): past it only the last poly (on the last four
                                * vertices) is a one-quad LOD */
    int16_t ox, oy, oz;        /* an instance of a model: drawn moved by this */
    uint8_t near_max8, far_min8;  /* level of detail: shown only nearer than
                                   * near_max8*8 / farther than far_min8*8 */
    uint8_t spin;              /* 1: turns by p3_wheel_angle about the y axis, 2: backwards,
                                * 3: a card turned about z to face the lens */
    uint8_t dusk_only;         /* lamp light: drawn only at dusk */
} P3Object;
extern int p3_wheel_angle;     /* 4096 = one turn */

/* Skins: a texture with a palette paint baked into its CLUTs. Each skin has
 * 32 CLUTs side by side: 16 fog steps towards the day fog colour, then 16
 * towards the dusk one, so fog costs a CLUT choice per polygon. Plain
 * paints use the SOLID texture. P3T_NONE marks the untextured raw layers
 * (water, shadows, glows) whose vertex colours are final. */
enum { P3T_GRASS, P3T_PAVE, P3T_GRAVEL, P3T_SOIL, P3T_SAND, P3T_PLASTER, P3T_WOOD,
       P3T_ROOF, P3T_STONE, P3T_LEAF, P3T_BARK, P3T_GLASS, P3T_SIGN, P3T_SOLID, P3T_RES0, P3T_RES1,
       P3T_COUNT, P3T_CROWD0 = P3T_COUNT, P3T_NONE = 255 };
/* Town residents in the crowd (town.h's hoof_crowd), drawn as billboards
 * beside the household's two: two 32x48 poses to a texture slot (the
 * 64x64 texture window), eight in all from P3T_CROWD0 (ten residents with
 * the household, the PS1's cap). */
enum { P3_CROWD = 8 };
/* The town's shop and building signs (Dec 24): two more 4-bit textures,
 * eight words each, after the crowd's slots. */
enum { P3T_SIGNS = P3T_CROWD0 + P3_CROWD / 2, P3T_ALL = P3T_SIGNS + 2 };
static inline int p3_tex_8bit(int tex) { return tex >= P3T_RES0 && tex < P3T_SIGNS; }
/* A town sign's word: its texture and row (-1 if it has none). */
int p3_sign_word(const char *word, int *tex);
typedef struct {
    uint8_t tex, paint;
    uint16_t tpage, clut;
} P3Skin;
enum { P3_SKINS = 160 };

/* The town's district slots (p3_town.inc): each holds one district's
 * near ground, water, decks, hedges, trees, kit and props. */
#ifndef P3_TOWN_SLOTS
#define P3_TOWN_SLOTS 2
#endif
enum { P3_SLOT_V = 4020, P3_SLOT_P = 1430, P3_SLOT_O = 240 };
extern int p3_town_full, p3_col_full;
unsigned p3_town_peak(int k);
/* Set by the GPU side each frame: the last frame took more than two
 * vblanks (the town's slots then wait to build, up to three frames). */
extern int p3_last_slow;
unsigned p3_park_used(int k);    /* the park and far ground's vertices, polygons, objects */   /* the most vertices (0), polygons (1), objects (2) a slot held */
/* Host test: build district d into slot 0 now (all its steps). */
void p3_town_build_now(int d);
/* The most vertices one object may have (p3_gpu.c transforms an object's
 * vertices into a buffer this size). */
enum { P3_RAM_VERTS = 512 };
extern P3Vtx p3_vtx[];
extern P3Poly p3_poly[];
extern P3Object p3_obj[];
extern P3Skin p3_skin[P3_SKINS];
extern unsigned p3_vtx_n, p3_poly_n, p3_obj_n, p3_skin_n, p3_static_obj_n;
extern int p3_world_full;
extern const uint8_t p3_fog_rgb[2][3];    /* the sky's horizon */
extern const uint8_t p3_haze_rgb[2][3];   /* what far objects fog to */

/* Camera (park_view.c's PS2 lens: arm 196 behind, 102 up, 64 right). */
enum { P3_ARM = 196, P3_CAM_H = 102, P3_SHOULDER = 64, P3_FOCAL = 156,
       P3_CX = 196, P3_HY = 67, P3_NEAR = 28, P3_FAR = 960,
       P3_FOG_START = 260, P3_FOG_END = 920 };

/* The frame's lens (p3_build): position, the rows that take a world
 * offset to camera x (right), y (down) and depth, 4096 = 1, and the
 * horizontal forward. axis: the chase camera, whose rows are unit axes. */
typedef struct {
    int x, y, z, axis, arm, horizon, turn;
    int rx[3], ry[3], rd[3], fx, fy;
} P3Cam;
extern P3Cam p3_cam;

void p3_world_build(void);
/* The objects to draw this frame (p3_world_frame's cull). */
extern uint16_t p3_vis[];
extern unsigned p3_vis_n;
/* Rebuild the per-frame objects after the static ones and mark hidden
 * objects for this view. */
void p3_world_frame(const P3View *v, int cam_x, int cam_y, int cam_z);
unsigned p3_world_dyn_polys(void);

/* Texture texels (p3_world.c generates, p3_gpu.c uploads): 64x64 4-bit
 * level indices and 16 level colours (index 0 = transparent). */
typedef struct { uint8_t pix[64 * 32]; uint8_t level[16][3]; uint8_t alpha; } P3Texture;
/* The builder's work memory (18 KB), wanted only at boot. */
typedef struct { uint32_t texel[64 * 64]; P3Texture out; } P3TexWork;
void p3_textures_build(P3TexWork *work, void (*upload)(int tex, const P3Texture *));
/* Resident billboards: an 8-bit Scale2x copy of the 16x24 pose (32x48). */
const uint8_t *p3_resident_pixels(const DoomoImage *img);

/* ---- GPU side (p3_gpu.c) ---------------------------------------------- */
extern int p3_ready;              /* the GPU field has its VRAM */
extern int p3_view_pending;       /* the last park draw was a field view */
extern P3View p3_last_view;
void p3_init(void);
/* VRAM slots the world builder asks for while making skins. */
uint16_t p3_tex_tpage(int tex);
/* Upload a skin's 32 fogged CLUTs from its 16 colours (0 = clear). */
/* evening: the 16 colours after dusk, or NULL for the same. */
uint16_t p3_make_cluts(const uint8_t rgb[16][3], const uint8_t evening[16][3]);
/* Slots 0, 1: the household; 2..2+P3_CROWD-1: the crowd. */
void p3_upload_resident(int slot, const uint8_t *pix32x48);
/* Build the frame's ordering table for draw buffer `page`; the HUD bars of
 * `hud` (the 240x160 RGB555 frame) are copied to VRAM and drawn on top.
 * Returns the OT entry to pass to DrawOTag. */
uint32_t *p3_build(int page, const uint16_t *hud, P3Stats *stats);
#endif

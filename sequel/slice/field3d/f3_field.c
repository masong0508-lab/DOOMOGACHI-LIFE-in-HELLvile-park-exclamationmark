/* Hoof's 3D field (field3d, shared by the console renderers). The static
 * world is built once in world space with baked day and dusk vertex light;
 * each frame transforms the visible objects with the chase camera of
 * park_view.c, clips them at the near plane and a guard band, and sends
 * the triangles to the backend (f3.h) bucket by bucket. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include "f3.h"
#include "f3_tex.h"
#include "f3_sky.h"
#include "doomo/palette.h"
#include "../slice.h"
#include "../score.h"
#include "../park_scene.h"

/* park_view.c's PS2 chase camera: arm 196 behind, 102 up, lens 64 right
 * of the walker, focal 156 in the 240-wide band. The 640x480 frame shows
 * that band at 2x, centred, and extends the same projection to the full
 * width. */
enum { CELL = HOOF_SLICE_CELL, MW = HOOF_SLICE_W, MH = HOOF_SLICE_H, TW = HOOF_TOWN_W, TH = HOOF_TOWN_H,
       ARM = 196, CAM_H = 102, SHOULDER = 64 };
static const float FOCAL = 312.0f, CX = 392.0f, HY = 134.0f, NEAR = 18.0f;
static const float FAR = 1500.0f;
/* Fog by the day's weather (town.h): clear 330..1400, rain 220..1150,
 * mist 90..620 (the PS2; the Dreamcast's fog table keeps its distances
 * and takes the colour). */
static float FOG_START = 330.0f, FOG_END = 1400.0f;
#define RAMP(r,s) PAL_RAMP(RAMP_##r, s)

/* ---- Pools ------------------------------------------------------------ */
enum { M_OPAQUE, M_CUTOUT, M_DECAL, M_WATER, M_ADD, M_MODES };
enum { BUCKETS = M_MODES * (F3T_COUNT + 1) };
typedef struct { float x, y, z, u, v; uint8_t c[2][4]; } WV;
/* A back-face plane a triangle (F3_CULL_BACK). The Dreamcast (F3_LOD) keeps
 * a byte normal and tests against the triangle's first vertex: 4 bytes,
 * not 16, of its mesh RAM. A zero normal never culls. */
#ifdef F3_LOD
typedef int8_t PlaneT[4];
#define PLANE_BACK(w, v) ((w)[0] * (cam_x - (v)->x) + (w)[1] * (cam_y - (v)->y) + (w)[2] * (cam_z - (v)->z) < 0)
#else
typedef float PlaneT[4];
#define PLANE_BACK(w, v) ((w)[0] * cam_x + (w)[1] * cam_y + (w)[2] * cam_z + (w)[3] < 0)
#endif
typedef struct {
    WV *v; uint8_t *bucket; uint16_t *obj;
    unsigned n, cap;
    unsigned start[BUCKETS + 1];
    PlaneT *pl;           /* F3_CULL_BACK: a back-face plane a triangle */
    struct Runs *runs;    /* sorted pools: runs of one object in a bucket */
} Pool;
typedef struct Runs { uint16_t *obj; uint32_t *end; unsigned cap, ok, first[BUCKETS + 1]; } Runs;
/* The static pool holds the park (and the ground round the town); each
 * town district is built into a slot (f3_town.inc). */
#ifdef F3_LOD
enum { STATIC_TRIS = 16400, DYN_TRIS = 3000, SLOT_TRIS = 5200, SLOT_OBJS = 240,
       OBJECTS = 1300 + 3 * SLOT_OBJS + 200 };
#else
enum { STATIC_TRIS = 22000, DYN_TRIS = 3000, SLOT_TRIS = 10000, SLOT_OBJS = 320,
       OBJECTS = 1300 + 4 * SLOT_OBJS + 200 };
#endif
static WV sort_v[(STATIC_TRIS+DYN_TRIS)*3];
static uint8_t sort_b[STATIC_TRIS+DYN_TRIS];
static uint16_t sort_o[STATIC_TRIS+DYN_TRIS];
/* In-place sorts (the town slots, and the Dreamcast's static mesh) */
typedef char static_tri_index_fits_u16[STATIC_TRIS <= UINT16_MAX ? 1 : -1];
static uint16_t sort_destination[STATIC_TRIS > SLOT_TRIS ? STATIC_TRIS : SLOT_TRIS];
#ifdef F3_SORT_IN_PLACE
/* A backend short of RAM (the Dreamcast) builds the static mesh in its
 * final storage: a boot-time triangle permutation, not a second copy. */
#define static_v sort_v
#define static_b sort_b
#define static_o sort_o
#else
static WV static_v[STATIC_TRIS*3];
static uint8_t static_b[STATIC_TRIS];
static uint16_t static_o[STATIC_TRIS];
#endif
static WV dyn_v[DYN_TRIS*3];
static uint8_t dyn_b[DYN_TRIS];
static uint16_t dyn_o[DYN_TRIS];
static Pool world = {static_v, static_b, static_o, 0, STATIC_TRIS, {0}, NULL, NULL};
#ifdef F3_CULL_BACK
/* F3_CULL_BACK builds (the PVR): the plane of each static triangle of a
 * closed solid (box, cylinder, blob) or the terrain, facing out, so a
 * triangle the camera sees from behind is skipped before any work; other
 * triangles get a plane that never culls. */
#ifdef F3_SORT_IN_PLACE
/* The in-place sort moves each plane with its triangle: one copy. */
static PlaneT static_pl[STATIC_TRIS];
#define world_pl static_pl
#else
static PlaneT static_pl[STATIC_TRIS], world_pl[STATIC_TRIS];
#endif
static int cull_mode;            /* 0 none, 1 away from cull_c, 2 up */
static float cull_c[3];
static void cull_solid(float x, float y, float z);
static void cull_off(void) { cull_mode = 0; }
#define CULL_SOLID(x, y, z) cull_solid(x, y, z)
#define CULL_UP() (cull_mode = 2)
#define CULL_OFF() cull_off()
#else
#define CULL_SOLID(x, y, z) ((void)0)
#define CULL_UP() ((void)0)
#define CULL_OFF() ((void)0)
#endif
static Pool dyn = {dyn_v, dyn_b, dyn_o, 0, DYN_TRIS, {0}, NULL, NULL};
static Pool *pool = &world;

/* z0 is the lowest point of the object's static triangles (1e9 when it
 * has none); inside: every corner of the box is inside the view's clip
 * planes this frame, so its triangles need no clip test. */
typedef struct { float x0, y0, x1, y1, z1, z0; uint8_t kind, hidden, inside; } Object;
enum { O_GROUND, O_TREE, O_TREE_FAR, O_BUILDING, O_HOME, O_LAB, O_MARKET, O_BANDSTAND, O_LAMP, O_BENCH, O_MIRROR, O_SKY,
       /* F3_LOD builds only (the PVR): terrain cells with a near (2x2) and a
        * far (one quad) version, and kerbs that end at a distance. */
       O_GROUND_NEAR, O_GROUND_FAR, O_KERB };
#ifndef F3_OUTER_TILE
#define F3_OUTER_TILE 400
#endif
#ifdef F3_LOD
#ifndef F3_LOD_TREE_FAR
#define F3_LOD_TREE_FAR 1000.0f
#endif
#ifndef F3_LOD_GROUND
#define F3_LOD_GROUND 420.0f
#endif
#ifndef F3_LOD_KERB
#define F3_LOD_KERB 400.0f
#endif
#endif
static Object objects[OBJECTS];
static unsigned object_count;
static unsigned cur_obj;

/* Material state for the builder. */
static int cur_tex = F3T_NONE, cur_mode = M_OPAQUE;
static float albedo[3] = {1, 1, 1}, cur_alpha = 1, cur_emit, uv_scale = 64;
static float base_z = -1000;   /* wall AO: darken towards this ground height */
static int mirror;             /* reflect geometry through the pond plane */
static int dusk_now;

#ifndef F3_STREAM_STEPS
#ifdef F3_LOD
#define F3_STREAM_STEPS 1    /* town slot build steps a frame (the SH4: one) */
#else
#define F3_STREAM_STEPS 2
#endif
#endif
static unsigned object_limit = OBJECTS;   /* a slot build caps at its range */
static int slot_building;                  /* a town slot is building: no glows */
static void begin_object(int kind, float x0, float y0, float x1, float y1, float z1)
{
    if (object_count >= object_limit) { cur_obj = object_limit - 1; return; }
    objects[object_count] = (Object){x0, y0, x1, y1, z1, 1e9f, (uint8_t)kind, 0, 0};
    cur_obj = object_count++;
}
static void grow(float x, float y, float z)
{
    Object *o = &objects[cur_obj];
    if (x < o->x0) o->x0 = x;
    if (x > o->x1) o->x1 = x;
    if (y < o->y0) o->y0 = y;
    if (y > o->y1) o->y1 = y;
    if (z > o->z1) o->z1 = z;
    if (z < o->z0) o->z0 = z;
}

static void paint(uint8_t index)
{
    int c[3];
    f3_rgb(index, c);
    for (int k = 0; k < 3; ++k) albedo[k] = c[k] / 255.0f;
}
static void material(int tex, int mode, uint8_t index, float scale)
{
    cur_tex = tex; cur_mode = mode; uv_scale = scale; cur_alpha = 1; cur_emit = 0;
    paint(index);
}

/* Sun from the south west (park_view lights the west walls), a cool sky
 * fill and the lawn's warm bounce under it, so a shaded wall reads as
 * shade; dusk keeps a low pink sun and a violet sky. Values are GS colour
 * where 128 is the texel's own colour. An untextured solid takes 7/4 of
 * it, as the building textures carry (f3_tex.c, grey()). */
static void light(const float n[3], float ao, uint8_t out[2][4])
{
    static const float sun[2][3] = {{-0.42f, 0.58f, 0.70f}, {-0.86f, 0.22f, 0.34f}};
    static const float sun_rgb[2][3] = {{0.84f, 0.74f, 0.57f}, {0.84f, 0.45f, 0.32f}};
    static const float sky_rgb[2][3] = {{0.44f, 0.51f, 0.65f}, {0.38f, 0.36f, 0.59f}};
    static const float bounce[2][3] = {{0.16f, 0.17f, 0.10f}, {0.13f, 0.08f, 0.09f}};
    static const float glow[3] = {1.55f, 1.18f, 0.66f};
    const float gain = 128.0f * 1.32f * (cur_tex == F3T_NONE && cur_mode == M_OPAQUE ? 1.75f : 1.0f);
    for (int d = 0; d < 2; ++d) {
        float lambert = n[0]*sun[d][0] + n[1]*sun[d][1] + n[2]*sun[d][2];
        if (lambert < 0) lambert = 0;
        float hemi = 0.72f + 0.28f * n[2];
        for (int k = 0; k < 3; ++k) {
            float c = albedo[k] * (sky_rgb[d][k] * hemi * ao + sun_rgb[d][k] * lambert * (0.45f + 0.55f*ao)
                                   + bounce[d][k] * (1 - n[2]) * ao);
            if (cur_emit > 0) c = d ? albedo[k] * 0.3f + glow[k] * cur_emit : c + albedo[k] * 0.15f * cur_emit;
            int v = (int)(c * gain + 0.5f);
            /* A lit pane: its evening picture at twice its brightness. */
            if (cur_emit > 0 && d && cur_tex == F3T_GLASS) v = (int)(255 * (albedo[k] < 0.8f ? albedo[k] : 1.0f));
            out[d][k] = (uint8_t)(v > 255 ? 255 : v);
        }
        out[d][3] = (uint8_t)(cur_alpha * 128.0f);
    }
}

static void emit_tri(const WV *a, const WV *b, const WV *c)
{
    if (pool->n >= pool->cap) return;
    WV *v = &pool->v[pool->n*3];
    v[0] = *a; v[1] = *b; v[2] = *c;
    pool->bucket[pool->n] = (uint8_t)(cur_mode * (F3T_COUNT + 1) + cur_tex);
    pool->obj[pool->n] = (uint16_t)cur_obj;
#ifdef F3_CULL_BACK
    if (pool->pl) {
        float pl[4];
        float ux = b->x - a->x, uy = b->y - a->y, uz = b->z - a->z, vx = c->x - a->x, vy = c->y - a->y, vz = c->z - a->z;
        float n[3] = {uy*vz - uz*vy, uz*vx - ux*vz, ux*vy - uy*vx};
        float h[3] = {0, 0, 1};
        if (cull_mode == 1) {
            h[0] = (a->x + b->x + c->x) / 3 - cull_c[0];
            h[1] = (a->y + b->y + c->y) / 3 - cull_c[1];
            h[2] = (a->z + b->z + c->z) / 3 - (mirror ? -8.0f - cull_c[2] : cull_c[2]);
        }
        float dot = n[0]*h[0] + n[1]*h[1] + n[2]*h[2];
        if (!cull_mode || dot == 0 || n[0]*n[0] + n[1]*n[1] + n[2]*n[2] < 1e-6f) {
            pl[0] = pl[1] = pl[2] = 0; pl[3] = 1;
        } else {
            float sgn = dot > 0 ? 1.0f : -1.0f;
            pl[0] = n[0] * sgn; pl[1] = n[1] * sgn; pl[2] = n[2] * sgn;
            pl[3] = -(pl[0] * a->x + pl[1] * a->y + pl[2] * a->z);
        }
#ifdef F3_LOD
        float len = sqrtf(pl[0]*pl[0] + pl[1]*pl[1] + pl[2]*pl[2]);
        for (int k = 0; k < 3; ++k) pool->pl[pool->n][k] = (int8_t)(len > 0 ? lrintf(pl[k] / len * 127.0f) : 0);
        pool->pl[pool->n][3] = 0;
#else
        memcpy(pool->pl[pool->n], pl, sizeof pl);
#endif
    }
#endif
    pool->n++;
    if (pool != &dyn) { grow(a->x, a->y, a->z); grow(b->x, b->y, b->z); grow(c->x, c->y, c->z); }
}
#ifdef F3_CULL_BACK
static void cull_solid(float x, float y, float z) { cull_mode = 1; cull_c[0] = x; cull_c[1] = y; cull_c[2] = z; }
#endif

static WV vert(float x, float y, float z, float u, float v, const float n[3], float ao)
{
    WV w = {x, y, z, u, v, {{0}}};
    float nn[3] = {n[0], n[1], n[2]};
    if (base_z > -999 && z - base_z < 30) ao *= 0.6f + 0.4f * (z - base_z) / 30.0f;
    if (mirror) { w.z = -8.0f - z; nn[2] = -nn[2]; ao *= 0.8f; }
    light(nn, ao, w.c);
    return w;
}

/* Planar texture mapping on the dominant axis keeps tiles continuous
 * from one face to the next. */
static void planar(float x, float y, float z, const float n[3], float *u, float *v)
{
    float ax = fabsf(n[0]), ay = fabsf(n[1]), az = fabsf(n[2]);
    if (az >= ax && az >= ay) { *u = x / uv_scale; *v = y / uv_scale; }
    else if (ay >= ax) { *u = x / uv_scale; *v = -z / uv_scale; }
    else { *u = y / uv_scale; *v = -z / uv_scale; }
}

typedef struct { float x, y, z; } P3;
static void face_normal(P3 a, P3 b, P3 c, float n[3])
{
    float ux = b.x-a.x, uy = b.y-a.y, uz = b.z-a.z, vx = c.x-a.x, vy = c.y-a.y, vz = c.z-a.z;
    /* World y grows south, so a counter-clockwise loop seen from outside
     * (x east, z up, y south) has normal u x v with y flipped. */
    n[0] = uy*vz - uz*vy; n[1] = uz*vx - ux*vz; n[2] = ux*vy - uy*vx;
    float l = sqrtf(n[0]*n[0] + n[1]*n[1] + n[2]*n[2]);
    if (l > 0) { n[0] /= l; n[1] /= l; n[2] /= l; }
}
/* A flat polygon (convex, up to 8 points). Normal is supplied so winding
 * does not matter; the GS draws both sides. */
static void poly(const P3 *p, int n, const float nrm[3], float ao)
{
    WV w[8];
    for (int i = 0; i < n && i < 8; ++i) {
        float u, v;
        planar(p[i].x, p[i].y, p[i].z, nrm, &u, &v);
        w[i] = vert(p[i].x, p[i].y, p[i].z, u, v, nrm, ao);
    }
    for (int i = 1; i + 1 < n; ++i) emit_tri(&w[0], &w[i], &w[i+1]);
}
static void quad_n(P3 a, P3 b, P3 c, P3 d, float nx, float ny, float nz)
{
    P3 p[4] = {a, b, c, d};
    float n[3] = {nx, ny, nz};
    poly(p, 4, n, 1);
}
static void tri_auto(P3 a, P3 b, P3 c, int up)
{
    P3 p[3] = {a, b, c};
    float n[3];
    face_normal(a, b, c, n);
    if ((up && n[2] < 0) || (!up && n[1] < 0 && fabsf(n[1]) > fabsf(n[2]))) { n[0] = -n[0]; n[1] = -n[1]; n[2] = -n[2]; }
    poly(p, 3, n, 1);
}
static void quad_auto(P3 a, P3 b, P3 c, P3 d)
{
    P3 p[4] = {a, b, c, d};
    float n[3];
    face_normal(a, b, c, n);
    if (n[2] < -0.2f || (fabsf(n[2]) <= 0.2f && n[1] + n[0]*0.01f < 0)) { n[0] = -n[0]; n[1] = -n[1]; n[2] = -n[2]; }
    poly(p, 4, n, 1);
}

/* An axis-aligned box without a floor. y0 is north (back), y1 south. */
static void box(float x0, float x1, float y0, float y1, float z0, float z1)
{
    CULL_SOLID((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2);
    quad_n((P3){x0,y1,z0}, (P3){x1,y1,z0}, (P3){x1,y1,z1}, (P3){x0,y1,z1}, 0, 1, 0);
    quad_n((P3){x0,y0,z0}, (P3){x1,y0,z0}, (P3){x1,y0,z1}, (P3){x0,y0,z1}, 0, -1, 0);
    quad_n((P3){x0,y0,z0}, (P3){x0,y1,z0}, (P3){x0,y1,z1}, (P3){x0,y0,z1}, -1, 0, 0);
    quad_n((P3){x1,y0,z0}, (P3){x1,y1,z0}, (P3){x1,y1,z1}, (P3){x1,y0,z1}, 1, 0, 0);
    quad_n((P3){x0,y0,z1}, (P3){x1,y0,z1}, (P3){x1,y1,z1}, (P3){x0,y1,z1}, 0, 0, 1);
    CULL_OFF();
}
/* n-sided prism or cone (r1 = 0) around a vertical axis. */
static void cylinder(float x, float y, float z0, float z1, float r0, float r1, int sides, int cap)
{
    CULL_SOLID(x, y, (z0 + z1) / 2);
    for (int i = 0; i < sides; ++i) {
        float a0 = 6.2831853f * i / sides, a1 = 6.2831853f * (i + 1) / sides, am = (a0 + a1) / 2;
        float c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
        float slope = (r0 - r1) / (z1 - z0 + 0.001f);
        float l = sqrtf(1 + slope*slope);
        float n0[3] = {c0/l, s0/l, slope/l}, n1[3] = {c1/l, s1/l, slope/l};
        float u0 = (float)i / sides * 2, u1 = (float)(i + 1) / sides * 2;
        WV a = vert(x + c0*r0, y + s0*r0, z0, u0, -z0/uv_scale, n0, 1);
        WV b = vert(x + c1*r0, y + s1*r0, z0, u1, -z0/uv_scale, n1, 1);
        WV c = vert(x + c1*r1, y + s1*r1, z1, u1, -z1/uv_scale, n1, 1);
        WV d = vert(x + c0*r1, y + s0*r1, z1, u0, -z1/uv_scale, n0, 1);
        emit_tri(&a, &b, &c);
        if (r1 > 0) emit_tri(&a, &c, &d);
        if (cap && r1 > 0) {
            float up[3] = {0, 0, 1};
            WV m = vert(x, y, z1, 0.5f, 0.5f, up, 1);
            WV e = vert(x + c0*r1, y + s0*r1, z1, 0.5f + c0/2, 0.5f + s0/2, up, 1);
            WV f = vert(x + c1*r1, y + s1*r1, z1, 0.5f + c1/2, 0.5f + s1/2, up, 1);
            emit_tri(&m, &e, &f);
        }
        (void)am;
    }
    CULL_OFF();
}
/* A squashed low-poly sphere with smooth normals: tree crowns, shrubs. */
static void blob(float x, float y, float z, float rx, float rz, int seg, float ao_low)
{
    enum { RINGS = 3 };
    WV ring[RINGS + 1][13];
    if (seg > 12) seg = 12;
    CULL_SOLID(x, y, z);
    for (int r = 0; r <= RINGS; ++r) {
        float phi = 3.14159265f * r / RINGS, sp = sinf(phi), cp = cosf(phi);
        for (int s = 0; s <= seg; ++s) {
            float th = 6.2831853f * s / seg + r * 0.4f;
            float bump = 1.0f + 0.12f * sinf(th * 3 + r * 1.7f + x * 0.1f);
            float n[3] = {sp * cosf(th), sp * sinf(th), cp};
            float ao = ao_low + (1 - ao_low) * (0.5f + 0.5f * cp);
            ring[r][s] = vert(x + rx * bump * n[0], y + rx * bump * n[1], z + rz * cp,
                              (float)s / seg * 3, (float)r / RINGS * 1.5f, n, ao);
        }
    }
    for (int r = 0; r < RINGS; ++r) for (int s = 0; s < seg; ++s) {
        if (r+1 < RINGS) emit_tri(&ring[r][s], &ring[r+1][s], &ring[r+1][s+1]);
        if (r) emit_tri(&ring[r][s], &ring[r+1][s+1], &ring[r][s+1]);
    }
    CULL_OFF();
}
/* A gable roof whose ridge runs east-west. */
static void gable_x(float x0, float x1, float y0, float y1, float eave, float ridge, float over)
{
    float ym = (y0 + y1) / 2, rise = ridge - eave, run = (y1 - y0) / 2 + over;
    float k = sqrtf(rise*rise + run*run);
    float ze = eave - rise * over / ((y1 - y0) / 2);
    quad_n((P3){x0-over,ym,ridge}, (P3){x1+over,ym,ridge}, (P3){x1+over,y1+over,ze}, (P3){x0-over,y1+over,ze}, 0, rise/k, run/k);
    quad_n((P3){x0-over,ym,ridge}, (P3){x1+over,ym,ridge}, (P3){x1+over,y0-over,ze}, (P3){x0-over,y0-over,ze}, 0, -rise/k, run/k);
}
static void gable_ends_x(float x0, float x1, float y0, float y1, float eave, float ridge)
{
    float ym = (y0 + y1) / 2;
    float w[3] = {-1, 0, 0}, e[3] = {1, 0, 0};
    P3 a[3] = {{x0,y0,eave}, {x0,y1,eave}, {x0,ym,ridge}}, b[3] = {{x1,y0,eave}, {x1,y1,eave}, {x1,ym,ridge}};
    poly(a, 3, w, 1); poly(b, 3, e, 1);
}
/* A camera-facing card in the plane y = const. */
static void card(float x, float y, float z, float w, float h, float u0, float v0, float u1, float v1)
{
    float n[3] = {0, 1, 0.25f};
    WV a = vert(x - w/2, y, z, u0, v1, n, 1), b = vert(x + w/2, y, z, u1, v1, n, 1);
    WV c = vert(x + w/2, y, z + h, u1, v0, n, 1), d = vert(x - w/2, y, z + h, u0, v0, n, 1);
    emit_tri(&a, &b, &c); emit_tri(&a, &c, &d);
}
/* The same card in the plane x = const, facing east (+x). */
static void card_x(float x, float y, float z, float w, float h)
{
    float n[3] = {1, 0, 0.25f};
    WV a = vert(x, y + w/2, z, 0, 1, n, 1), b = vert(x, y - w/2, z, 1, 1, n, 1);
    WV c = vert(x, y - w/2, z + h, 1, 0, n, 1), d = vert(x, y + w/2, z + h, 0, 0, n, 1);
    emit_tri(&a, &b, &c); emit_tri(&a, &c, &d);
}
/* ---- Scene data --------------------------------------------------------- */
static char tile[TH][TW];   /* the town (town.h); the park is its top-left */
static int anchor[HOOF_PLACES][2];
typedef struct { int y, l, r; } Section;
static Section pond_sec[3][16];
static unsigned pond_n[3];
static int pond_tree[3][2];
static struct { float left, right, top, bottom; } pond_bounds[3];

/* ground() only uses signed distances > -10. A larger broad-phase margin
 * keeps far points out of the interpolation without affecting any shore. */
static void bounds_pond(unsigned p)
{
    if (!pond_n[p]) return;
    int left=pond_sec[p][0].l, right=pond_sec[p][0].r;
    for (unsigned i=1;i<pond_n[p];++i) {
        if (pond_sec[p][i].l<left) left=pond_sec[p][i].l;
        if (pond_sec[p][i].r>right) right=pond_sec[p][i].r;
    }
    pond_bounds[p].left=left-12;
    pond_bounds[p].right=right+12;
    pond_bounds[p].top=pond_sec[p][0].y-12;
    pond_bounds[p].bottom=pond_sec[p][pond_n[p]-1].y+12;
}

/* Signed distance into the water of one pond, horizontal (+ inside). */
static float pond_depth(unsigned p, float x, float y)
{
    unsigned n = pond_n[p];
    if (!n || y < pond_sec[p][0].y - 40 || y > pond_sec[p][n-1].y + 40) return -99;
    if (y <= pond_sec[p][0].y || y >= pond_sec[p][n-1].y) {
        const Section *s = y <= pond_sec[p][0].y ? &pond_sec[p][0] : &pond_sec[p][n-1];
        float dy = fabsf(y - s->y), m = (s->l + s->r) / 2.0f, half = (s->r - s->l) / 2.0f;
        float dx = fabsf(x - m) - half;
        return -(dy + (dx > 0 ? dx : 0));
    }
    unsigned i = 0;
    while (i + 1 < n && pond_sec[p][i+1].y < y) ++i;
    const Section *a = &pond_sec[p][i], *b = &pond_sec[p][i+1];
    float t = (y - a->y) / (float)(b->y - a->y);
    float l = a->l + (b->l - a->l) * t, r = a->r + (b->r - a->r) * t;
    float d = x - l < r - x ? x - l : r - x;
    float e = y - pond_sec[p][0].y, f = pond_sec[p][n-1].y - y;
    if (e < d) d = e;
    if (f < d) d = f;
    return d;
}
static float water_depth(float x, float y)
{
    float best = -99;
    for (unsigned p = 0; p < 3; ++p) {
        float d = pond_depth(p, x, y);
        if (d > best) best = d;
    }
    return best;
}
static float ground(float x, float y)
{
    float h = (float)(hoof_slice_ground((int)x, (int)y) + hoof_town_lake_depth((int)x, (int)y));
    float d = -99;
    for (unsigned p=0;p<3;++p) {
        if (!pond_n[p] || x<pond_bounds[p].left || x>pond_bounds[p].right ||
            y<pond_bounds[p].top || y>pond_bounds[p].bottom) continue;
        float local=pond_depth(p,x,y);
        if (local>d) d=local;
    }
    /* A rounded bank: smoothstep from the lawn down to the waterline,
     * then a shelf that eases into the deep. */
    if (d > 0) { float t = d > 12 ? 1 : d / 12; h = -4 - 11 * t * (2 - t); }
    else if (d > -10) { float t = 1 + d / 10; h = -4.0f * t * t * (3 - 2 * t); }
    return h;
}

/* Where figures stand: the ground, or the deck of a footbridge or jetty. */
static float stand(float x, float y)
{
    int c = (int)x / CELL, r = (int)y / CELL;
    if (x >= 0 && y >= 0 && c < TW && r < TH && tile[r][c] == 'w') return 1;
    return ground(x, y);
}

static uint8_t tile_paint(char t)
{
    switch (t) {
    case '=': case 'L': case 'H': case 'M': return RAMP(BONE,6);
    case ':': return RAMP(STONE,5);
    case ',': case 'E': case 'S': case 'O': return RAMP(BONE,6);
    default: return RAMP(GRASS,5);
    }
}
static int tile_tex(char t)
{
    switch (t) {
    case '=': case 'L': case 'H': case 'M': return F3T_PAVE;
    case ':': return F3T_GRAVEL;
    case ',': case 'E': case 'S': case 'O': return F3T_SOIL;
    default: return F3T_GRASS;
    }
}
static int is_shrub(int col, int row)
{
    if (tile[row][col] != '#') return 0;
    if (row>=9 && row<=10 && col>=9 && col<=10) return 0;
    return row < 11 || row > 12 || !((col >= 2 && col <= 4) || (col >= 19 && col <= 21));
}

/* Occlusion from nearby solids for a ground point. */
static float ground_ao(float x, float y)
{
    float ao = 1;
    int c = (int)x / CELL, r = (int)y / CELL;
    for (int dr = -1; dr <= 1; ++dr) for (int dc = -1; dc <= 1; ++dc) {
        int cc = c + dc, rr = r + dr;
        if (cc < 0 || rr < 0 || cc >= TW || rr >= TH || (tile[rr][cc] != '#' && tile[rr][cc] != 'B')) continue;
        float nx = x < cc*CELL ? cc*CELL : x > (cc+1)*CELL ? (cc+1)*CELL : x;
        float ny = y < rr*CELL ? rr*CELL : y > (rr+1)*CELL ? (rr+1)*CELL : y;
        float d = sqrtf((x-nx)*(x-nx) + (y-ny)*(y-ny));
        if (d < 26) { float k = 0.62f + 0.38f * d / 26; if (k < ao) ao = k; }
    }
    return ao;
}
static float tint_noise(float x, float y)
{
    return 0.92f + 0.08f * sinf(x * 0.021f + sinf(y * 0.017f) * 2) * cosf(y * 0.013f + x * 0.004f);
}

/* Terrain: each cell is a 2x2 grid (4x4 at the ponds) of lit, textured
 * quads with smooth normals from the height field. */
static void terrain_patch(int col, int row, int sub, int kind);
static void terrain_cell(int col, int row)
{
    char t = tile[row][col];
    int sub = 2;
    for (int dr = -1; dr <= 1; ++dr) for (int dc = -1; dc <= 1; ++dc) {
        int rr = row + dr, cc = col + dc;
        if (rr >= 0 && cc >= 0 && rr < MH && cc < MW && tile[rr][cc] == '~') sub = 4;
    }
    if (t == '~') sub = 6;
#ifdef F3_LOD
    if (sub == 2) {
        /* A flat cell away from the water is one quad at every distance
         * (from the Dreamcast's first PVR field). */
        float x = col*CELL, y = row*CELL, z = ground(x, y);
        int flat = 1;
        for (int a = 0; a <= 2; ++a) for (int b = 0; b <= 2; ++b)
            if (ground(x + a*CELL/2, y + b*CELL/2) != z) flat = 0;
        if (flat) { terrain_patch(col, row, 1, O_GROUND); return; }
        terrain_patch(col, row, 2, O_GROUND_NEAR);
        terrain_patch(col, row, 1, O_GROUND_FAR);
        return;
    }
#endif
    terrain_patch(col, row, sub, O_GROUND);
}
static void terrain_patch(int col, int row, int sub, int kind)
{
    char t = tile[row][col];
    float step = (float)CELL / sub;
    begin_object(kind, col*CELL, row*CELL, (col+1)*CELL, (row+1)*CELL, 0);
    CULL_UP();
    uint8_t base = tile_paint(t);
    int tex = tile_tex(t);
    if (t == '#') base = RAMP(GRASS,4);
    for (int j = 0; j < sub; ++j) for (int i = 0; i < sub; ++i) {
        WV v[4];
        float h[4];
        int wet = 0, dry = 0;
        for (int k = 0; k < 4; ++k) {
            float x = col*CELL + (i + (k == 1 || k == 2)) * step, y = row*CELL + (j + (k >= 2)) * step;
            h[k] = ground(x, y);
            if (h[k] < -4.5f && water_depth(x, y) > 0.5f) ++wet;
            if (h[k] > -0.5f) ++dry;
        }
        if (wet == 4) continue;  /* open water: the pond plane and reflections show */
        (void)dry;
        material(tex, M_OPAQUE, base, tex == F3T_GRASS ? 56 : 64);
        if (tex == F3T_GRASS) material(F3T_GRASS, M_OPAQUE, RAMP(BONE,7), 56);
        float sand[4];
        int shore = 0;
        for (int k = 0; k < 4; ++k) {
            float x = col*CELL + (i + (k == 1 || k == 2)) * step, y = row*CELL + (j + (k >= 2)) * step;
            float e = 4;
            float n[3] = {ground(x - e, y) - ground(x + e, y), ground(x, y - e) - ground(x, y + e), 2*e};
            float l = sqrtf(n[0]*n[0] + n[1]*n[1] + n[2]*n[2]);
            n[0] /= l; n[1] = -n[1] / l; n[2] /= l;
            float ao = ground_ao(x, y) * tint_noise(x, y);
            if (h[k] < -0.5f) ao *= 0.75f + 0.25f * (h[k] + 12) / 12;
            v[k] = vert(x, y, h[k], x / uv_scale, y / uv_scale, n, ao);
            float d = water_depth(x, y), a = (d + 18) / 12;
            sand[k] = a < 0 ? 0 : a > 1 ? 1 : a;
            if (sand[k] > 0) shore = 1;
        }
        emit_tri(&v[0], &v[1], &v[2]);
        emit_tri(&v[0], &v[2], &v[3]);
        if (shore) {
            /* Sand and wet mud fade in towards the water over the lawn. */
            material(F3T_SAND, M_DECAL, RAMP(PEACH,6), 40);
            WV w[4];
            for (int k = 0; k < 4; ++k) {
                float n[3] = {0, 0, 1};
                float wet = h[k] < -3 ? 0.62f : 1.0f;
                w[k] = vert(v[k].x, v[k].y, v[k].z, v[k].x / uv_scale, v[k].y / uv_scale, n, ground_ao(v[k].x, v[k].y) * wet);
                for (int dd = 0; dd < 2; ++dd) w[k].c[dd][3] = (uint8_t)(sand[k] * 128);
            }
            emit_tri(&w[0], &w[1], &w[2]);
            emit_tri(&w[0], &w[2], &w[3]);
        }
    }
    CULL_OFF();
}

/* Stone setts edge the lanes, the gravel loop and both avenue verges. */
static void kerbs(void)
{
    for (int row = 0; row < MH; ++row) for (int col = 0; col < MW; ++col) {
        char t = tile[row][col];
        int path = t == ':' || t == '=' || t == 'L' || t == 'H' || t == 'M';
        if (!path) continue;
#ifdef F3_LOD
        begin_object(O_KERB, col*CELL, row*CELL, (col+1)*CELL, (row+1)*CELL, 2);
#else
        begin_object(O_GROUND, col*CELL, row*CELL, (col+1)*CELL, (row+1)*CELL, 2);
#endif
        material(F3T_STONE, M_OPAQUE, t == ':' ? RAMP(STONE,4) : RAMP(PEACH,4), 16);
        float x0 = col*CELL, x1 = x0 + CELL, y0 = row*CELL, y1 = y0 + CELL, z = 1.5f;
        for (int side = 0; side < 4; ++side) {
            int cc = col + (side == 0 ? -1 : side == 1 ? 1 : 0), rr = row + (side == 2 ? -1 : side == 3 ? 1 : 0);
            char o = (cc >= 0 && rr >= 0 && cc < TW && rr < TH) ? tile[rr][cc] : '#';
            int other = o == ':' || o == '=' || o == 'L' || o == 'H' || o == 'M';
            if (other) continue;
            float g = (float)hoof_slice_ground((int)(x0+x1)/2, (int)(y0+y1)/2);
            if (g < -1) continue;
            if (side == 0) box(x0, x0+4, y0, y1, g, g+z);
            if (side == 1) box(x1-4, x1, y0, y1, g, g+z);
            if (side == 2) box(x0, x1, y0, y0+4, g, g+z);
            if (side == 3) box(x0, x1, y1-4, y1, g, g+z);
        }
    }
}

static void outer_tile(float x, float y, float x1, float y1)
{
    float up[3] = {0, 0, 1};
    WV a = vert(x, y, -0.5f, x/56, y/56, up, 0.9f), b = vert(x1, y, -0.5f, x1/56, y/56, up, 0.9f);
    WV c = vert(x1, y1, -0.5f, x1/56, y1/56, up, 0.9f), d = vert(x, y1, -0.5f, x/56, y1/56, up, 0.9f);
    emit_tri(&a, &b, &c); emit_tri(&a, &c, &d);
}
static void outer_ground(void)
{
    /* A ring of meadow round the whole town grid, then the districts not
     * built yet (town.h), each in 384-unit tiles. */
    const float W = TW*CELL, H = TH*CELL;
    begin_object(O_GROUND, -2600, -3000, W + 2600, H + 2600, 0);
    material(F3T_GRASS, M_OPAQUE, RAMP(GRASS,4), 56);
    const float r[4][4] = {{-2600,-3000,W+2600,0}, {-2600,H,W+2600,H+2600}, {-2600,0,0,H}, {W,0,W+2600,H}};
    for (int k = 0; k < 4; ++k) {
        /* Split into 400-unit tiles so vertex fog and clipping stay smooth
         * (a backend with per-pixel fog may use bigger ones). */
        for (float y = r[k][1]; y < r[k][3]; y += F3_OUTER_TILE) for (float x = r[k][0]; x < r[k][2]; x += F3_OUTER_TILE) {
            float x1 = x + F3_OUTER_TILE > r[k][2] ? r[k][2] : x + F3_OUTER_TILE;
            float y1 = y + F3_OUTER_TILE > r[k][3] ? r[k][3] : y + F3_OUTER_TILE;
            outer_tile(x, y, x1, y1);
        }
    }
    for (int d = 0; d < HOOF_DISTRICTS; ++d) {
        if (hoof_town_built(d)) continue;
        float x0 = d % HOOF_TOWN_COLS * MW * CELL, y0 = d / HOOF_TOWN_COLS * MH * CELL;
        begin_object(O_GROUND, x0, y0, x0 + MW*CELL, y0 + MH*CELL, 0);
        material(F3T_GRASS, M_OPAQUE, RAMP(GRASS,4), 56);
        for (float y = y0; y < y0 + MH*CELL; y += 384) for (float x = x0; x < x0 + MW*CELL; x += 384)
            outer_tile(x, y, x + 384, y + 384);
    }
}

/* ---- Objects ----------------------------------------------------------- */
/* Trees: a bark trunk with two boughs, a solid lit crown of two or three
 * blobs and cut-out leaf cards around it for a soft silhouette. */
static void tree_far(float x, float y, float z, int variation)
{
    int oak = variation & 1;
    float h = 58 + variation * 6;
    begin_object(O_TREE_FAR, x - 40, y - 40, x + 40, y + 40, z + h + 30);
#ifdef F3_LOD
    /* F3_LOD (from the first Dreamcast PVR field): the camera never yaws.
     * Beyond the near tree ring a trunk is at
     * most four pixels wide. Keep a faceted crown over one shaded trunk. */
    material(F3T_BARK, M_OPAQUE, RAMP(WOOD,3), 24);
    quad_n((P3){x-5,y,z},(P3){x+5,y,z},(P3){x+3,y,z+h*.6f},(P3){x-3,y,z+h*.6f},0,1,0);
    material(F3T_LEAF, M_OPAQUE, oak ? RAMP(GRASS,5) : RAMP(MINT,4), 48);
    float mid = z + (oak ? h*.55f+14 : 18);
    P3 l={x-25,y,mid}, r={x+25,y,mid}, f={x,y+22,mid};
    P3 peak={x+2,y,oak ? mid+22 : z+h+8};
    if (oak) {
        P3 low={x,y,mid-22};
        tri_auto(l,low,f,0); tri_auto(f,low,r,0);
        P3 shoulder={x-13,y,mid+16},rim={x+16,y,mid+15};
        tri_auto(l,f,shoulder,1); tri_auto(shoulder,f,peak,1);
        tri_auto(peak,f,rim,1); tri_auto(rim,f,r,1);
    } else {
        tri_auto(l,f,peak,1); tri_auto(peak,f,r,1);
    }
#else
    material(F3T_BARK, M_OPAQUE, RAMP(WOOD,3), 24);
    cylinder(x, y, z, z + h * 0.6f, 5, 3, 4, 0);
    material(F3T_LEAF, M_OPAQUE, oak ? RAMP(GRASS,5) : RAMP(MINT,4), 48);
    if (oak) blob(x, y, z + h * 0.55f + 14, 26, 22, 6, 0.6f);
    else cylinder(x, y, z + 18, z + h + 8, 24, 0, 6, 0);
#endif
}
static void tree(float x, float y, float z, int variation)
{
    int oak = variation & 1;
    float h = 58 + variation * 6;
    if (!mirror) tree_far(x, y, z, variation);
    begin_object(mirror ? O_MIRROR : O_TREE, x - 40, y - 40, x + 40, y + 40, z + h + 30);
    material(F3T_BARK, M_OPAQUE, variation == 3 ? RAMP(BONE,5) : RAMP(WOOD,3), 24);
    base_z = z;
    cylinder(x, y, z, z + h * 0.62f, 5.5f, 3.2f, 6, 0);
    base_z = -1000;
    float lo = z + h * 0.55f;
    if (oak) {
        material(F3T_LEAF, M_OPAQUE, RAMP(GRASS,5), 48);
        blob(x - 10, y - 4, lo + 10, 20, 16, 7, 0.55f);
        blob(x + 11, y + 4, lo + 6, 22, 17, 7, 0.55f);
        blob(x + 1, y - 2, lo + 24, 18, 14, 6, 0.65f);
    } else {
        material(F3T_LEAF, M_OPAQUE, RAMP(MINT,4), 40);
        for (int k = 0; k < 3; ++k)
            cylinder(x, y, z + 18 + k * 17, z + 48 + k * 17, 25 - k * 6, 0, 7, 0);
    }
    /* Leaf cards: three crossing panes for a fluffy edge. */
    material(F3T_LEAF, M_CUTOUT, oak ? RAMP(GRASS,5) : RAMP(MINT,4), 64);
    float s = oak ? 54 : 44, zc = oak ? lo - 4 : z + 22;
    for (int k = 0; k < 3; ++k) {
        float a = 1.0472f * k + variation, cx = cosf(a) * s / 2, cy = sinf(a) * s / 2;
        float n[3] = {-sinf(a) * 0.4f, cosf(a) * 0.4f, 0.9f};
        WV p = vert(x - cx, y - cy, zc, 0, 1, n, 0.75f), q = vert(x + cx, y + cy, zc, 1, 1, n, 0.75f);
        WV r = vert(x + cx, y + cy, zc + s * 0.85f, 1, 0, n, 1.0f), t = vert(x - cx, y - cy, zc + s * 0.85f, 0, 0, n, 1.0f);
        emit_tri(&p, &q, &r); emit_tri(&p, &r, &t);
    }
    if (!mirror) {
        /* Soft shadow on the ground, thrown north-east of the trunk. */
        material(F3T_BLOB, M_DECAL, RAMP(GRASS,0), 64);
        cur_alpha = 0.55f;
        float up[3] = {0, 0, 1};
        float rx = oak ? 34 : 26, ry = oak ? 24 : 20, cx = x + 16, cy = y - 12;
        float gz = ground(cx, cy) + 0.6f;
        WV a = vert(cx-rx, cy-ry, gz, 0, 0, up, 1), b = vert(cx+rx, cy-ry, gz, 1, 0, up, 1);
        WV c = vert(cx+rx, cy+ry, gz, 1, 1, up, 1), d = vert(cx-rx, cy+ry, gz, 0, 1, up, 1);
        for (int k = 0; k < 3; ++k) { a.c[1][k] = b.c[1][k] = c.c[1][k] = d.c[1][k] = 0; a.c[0][k] = b.c[0][k] = c.c[0][k] = d.c[0][k] = 0; }
        emit_tri(&a, &b, &c); emit_tri(&a, &c, &d);
    }
}

static void hedge_at(int west, int east, int row, float z)
{
    float l = west*CELL + 2, r = (east+1)*CELL - 2, back = row*CELL + 3, front = back + CELL - 6;
    begin_object(O_TREE, l, back, r, front, z + 14);
    material(F3T_LEAF, M_OPAQUE, RAMP(GRASS,3), 32);
    base_z = z;
    box(l, r, back + 3, front - 3, z, z + 9);
    base_z = -1000;
    material(F3T_LEAF, M_OPAQUE, RAMP(GRASS,4), 32);
    /* A rounded crown: two bevels and a lid. */
    quad_n((P3){l,front-3,z+9}, (P3){r,front-3,z+9}, (P3){r,front-9,z+15}, (P3){l,front-9,z+15}, 0, 0.7f, 0.7f);
    quad_n((P3){l,back+3,z+9}, (P3){r,back+3,z+9}, (P3){r,back+9,z+15}, (P3){l,back+9,z+15}, 0, -0.7f, 0.7f);
    quad_n((P3){l,back+9,z+15}, (P3){r,back+9,z+15}, (P3){r,front-9,z+15}, (P3){l,front-9,z+15}, 0, 0, 1);
}
static void hedge(int west, int east, int row)
{
    hedge_at(west, east, row, (float)hoof_slice_ground(west*CELL, row*CELL));
}

/* Window centres, for the warm halos at dusk. */
enum { GLOWS = 48 };
static float glow_at[GLOWS][4];
static unsigned glow_count;
static void remember_glow(float x, float y, float z, float size)
{
    if (!slot_building && glow_count < GLOWS) { glow_at[glow_count][0] = x; glow_at[glow_count][1] = y;
        glow_at[glow_count][2] = z; glow_at[glow_count][3] = size; ++glow_count; }
}
static void window_pane(float x0, float x1, float y, float z0, float z1)
{
    remember_glow((x0 + x1) / 2, y + 4, (z0 + z1) / 2, (x1 - x0) * 2.2f);
    /* A painted frame proud of the wall, a sill and recessed glass. */
    material(F3T_WOOD, M_OPAQUE, RAMP(BONE,7), 32);
    box(x0 - 3, x1 + 3, y - 1, y + 2, z0 - 3, z1 + 3);
    box(x0 - 5, x1 + 5, y - 1, y + 5, z0 - 5, z0 - 2);
    material(F3T_GLASS, M_OPAQUE, RAMP(BONE,7), 32);
    cur_emit = 1;
    float n[3] = {0, 1, 0};
    WV a = vert(x0, y + 2.5f, z0, 0, 1, n, 1), b = vert(x1, y + 2.5f, z0, 1, 1, n, 1);
    WV c = vert(x1, y + 2.5f, z1, 1, 0, n, 1), d = vert(x0, y + 2.5f, z1, 0, 0, n, 1);
    emit_tri(&a, &b, &c); emit_tri(&a, &c, &d);
    cur_emit = 0;
}
static void side_window(float x, float y0, float y1, float z0, float z1, float out)
{
    material(F3T_WOOD, M_OPAQUE, RAMP(BONE,7), 32);
    box(x - (out < 0 ? 2 : 1), x + (out > 0 ? 2 : 1), y0 - 3, y1 + 3, z0 - 3, z1 + 3);
    material(F3T_GLASS, M_OPAQUE, RAMP(BONE,7), 32);
    cur_emit = 1;
    float n[3] = {out, 0, 0}, xx = x + out * 2.5f;
    WV a = vert(xx, y0, z0, 0, 1, n, 1), b = vert(xx, y1, z0, 1, 1, n, 1);
    WV c = vert(xx, y1, z1, 1, 0, n, 1), d = vert(xx, y0, z1, 0, 0, n, 1);
    emit_tri(&a, &b, &c); emit_tri(&a, &c, &d);
    cur_emit = 0;
}
static void sign_dir(float x, float y, float z, float half, int word, float dir)
{
    int tb[4];
    f3_sign_box(word, tb);
    /* The park's words keep their old margins (0.02 of the width). */
    float u0 = tb[0] / 128.0f - (word < 4 ? 0.02f : 0.01f), u1 = word < 4 ? 1 - u0 : tb[2] / 128.0f + 0.01f;
    float v0 = tb[1] / 128.0f, v1 = tb[3] / 128.0f;
    float h = 2 * half * (tb[3] - tb[1]) / ((u1 - u0) * 128);
    material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,2), 32);
    box(x - half - 2, x + half + 2, y - 2*(dir > 0) - 1*(dir < 0), y + 1*(dir > 0) + 2*(dir < 0), z - 2, z + h + 2);
    material(F3T_SIGN, M_OPAQUE, RAMP(BONE,7), 64);
    float n[3] = {0, dir, 0}, fy = y + 1.5f * dir, l = x - half * dir, r = x + half * dir;
    WV a = vert(l, fy, z, u0, v1, n, 1), b = vert(r, fy, z, u1, v1, n, 1);
    WV c = vert(r, fy, z + h, u1, v0, n, 1), d = vert(l, fy, z + h, u0, v0, n, 1);
    emit_tri(&a, &b, &c); emit_tri(&a, &c, &d);
}
static void sign(float x, float y, float z, float half, int word) { sign_dir(x, y, z, half, word, 1); }

/* Roof shadow on the ground: the footprint swept away from the sun with
 * a soft outer ring (alpha fades to 0). */
static void cast_shadow(float x0, float x1, float y0, float y1, float h)
{
    begin_object(O_GROUND, x0 - 10, y0 - h, x1 + h, y1 + 10, 1);
    material(F3T_NONE, M_DECAL, RAMP(GRASS,0), 64);
    float dx = h * 0.52f, dy = -h * 0.62f;  /* away from the south-west sun */
    P3 hull[6] = {{x0,y1,0}, {x1,y1,0}, {x1+dx,y1+dy,0}, {x1+dx,y0+dy,0}, {x0+dx,y0+dy,0}, {x0,y0,0}};
    float up[3] = {0, 0, 1};
    WV in[6], out[6];
    float cx = (x0 + x1 + dx) / 2, cy = (y0 + y1 + dy) / 2;
    for (int i = 0; i < 6; ++i) {
        float ox = hull[i].x + (hull[i].x - cx) * 0.12f, oy = hull[i].y + (hull[i].y - cy) * 0.12f;
        in[i] = vert(hull[i].x, hull[i].y, ground(hull[i].x, hull[i].y) + 0.7f, 0, 0, up, 1);
        out[i] = vert(ox, oy, ground(ox, oy) + 0.7f, 0, 0, up, 1);
        for (int d = 0; d < 2; ++d) for (int k = 0; k < 3; ++k) in[i].c[d][k] = out[i].c[d][k] = 8;
        for (int d = 0; d < 2; ++d) { in[i].c[d][3] = d ? 40 : 66; out[i].c[d][3] = 0; }
    }
    for (int i = 1; i + 1 < 6; ++i) emit_tri(&in[0], &in[i], &in[i+1]);
    for (int i = 0; i < 6; ++i) {
        int j = (i + 1) % 6;
        emit_tri(&in[i], &out[i], &out[j]); emit_tri(&in[i], &out[j], &in[j]);
    }
}

static void field_station(void)
{
    HoofParkSite site;
    hoof_park_site(HOOF_SITE_HOME, &site);
    int door = site.door;
    float front = site.front, left = site.left, right = site.right, back = site.back, z = site.z;
    cast_shadow(left - 5, right + 5, back, front + 18, 98);
    begin_object(O_HOME, left - 10, back - 10, right + 10, front + 46, 120);
    /* Stone plinth, plaster walls, timber band. */
    material(F3T_STONE, M_OPAQUE, RAMP(STONE,5), 24);
    box(left - 2, right + 2, back - 2, front + 2, z, z + 9);
    material(F3T_PLASTER, M_OPAQUE, RAMP(BONE,6), 32);
    base_z = z;
    box(left, right, back, front, z + 9, z + 66);
    base_z = -1000;
    material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,3), 32);
    box(left - 1, right + 1, back - 1, front + 1, z + 60, z + 66);
    /* Gable ends in plaster above the eaves, then the tiled roof. */
    material(F3T_PLASTER, M_OPAQUE, RAMP(BONE,6), 32);
    gable_ends_x(left, right, back, front, z + 66, z + 98);
    material(F3T_ROOF, M_OPAQUE, RAMP(PASTEL_PINK,3), 28);
    gable_x(left, right, back, front, z + 66, z + 98, 7);
    material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,2), 32);
    box(left - 8, right + 8, (back + front) / 2 - 2, (back + front) / 2 + 2, z + 97, z + 101);
    /* Chimney with a cap. */
    float ridge = (back + front) / 2;
    material(F3T_STONE, M_OPAQUE, RAMP(STONE,4), 20);
    box(left + 20, left + 35, ridge - 5, ridge + 14, z + 80, z + 114);
    material(F3T_STONE, M_OPAQUE, RAMP(STONE,6), 20);
    box(left + 18, left + 37, ridge - 7, ridge + 16, z + 112, z + 117);
    /* Front windows with shutters, the door and its glazed fanlight. */
    for (int i = 0; i < 2; ++i) {
        float wx = i ? right - 43 : left + 20;
        material(F3T_WOOD, M_OPAQUE, RAMP(MINT,3), 32);
        box(wx - 11, wx - 4, front, front + 2, z + 19, z + 47);
        box(wx + 30, wx + 37, front, front + 2, z + 19, z + 47);
        window_pane(wx, wx + 26, front, z + 23, z + 45);
    }
    material(F3T_WOOD, M_OPAQUE, RAMP(MINT,3), 24);
    box(door - 11, door + 11, front, front + 2, z + 9, z + 44);
    material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,2), 24);
    box(door - 14, door + 14, front - 1, front + 1.5f, z + 9, z + 47);
    window_pane(door - 6, door + 6, front + 1, z + 30, z + 39);
    material(F3T_NONE, M_OPAQUE, RAMP(CANDY,7), 32);
    box(door + 6, door + 9, front + 2, front + 4, z + 22, z + 25);
    /* Side windows on both gable walls. */
    for (float wy = back + 15; wy < front - 22; wy += 57) {
        side_window(left, wy + 3, wy + 24, z + 24, z + 44, -1);
        side_window(right, wy + 3, wy + 24, z + 24, z + 44, 1);
    }
    /* The dormer and the bay window (park_ps2.inc's PS2 furniture). */
    float dx = left + 36, dy = front - 20, dz = z + 78;
    material(F3T_PLASTER, M_OPAQUE, RAMP(BONE,6), 32);
    box(dx - 14, dx + 14, dy - 20, dy + 3, dz - 6, dz + 8);
    material(F3T_PLASTER, M_OPAQUE, RAMP(BONE,6), 32);
    gable_ends_x(dx - 14, dx + 14, dy - 20, dy + 3, dz + 8, dz + 8);
    material(F3T_ROOF, M_OPAQUE, RAMP(PASTEL_PINK,3), 28);
    quad_n((P3){dx-17,dy-20,dz+22}, (P3){dx-17,dy+5,dz+22}, (P3){dx-17,dy+5,dz+6}, (P3){dx-17,dy-20,dz+6}, -1, 0, 0);
    tri_auto((P3){dx-17,dy+5,dz+6}, (P3){dx,dy+5,dz+22}, (P3){dx+17,dy+5,dz+6}, 0);
    quad_auto((P3){dx-17,dy-20,dz+6}, (P3){dx,dy-20,dz+22}, (P3){dx,dy+5,dz+22}, (P3){dx-17,dy+5,dz+6});
    quad_auto((P3){dx,dy-20,dz+22}, (P3){dx+17,dy-20,dz+6}, (P3){dx+17,dy+5,dz+6}, (P3){dx,dy+5,dz+22});
    material(F3T_PLASTER, M_OPAQUE, RAMP(BONE,6), 32);
    tri_auto((P3){dx-14,dy+3,dz+8}, (P3){dx,dy+3,dz+20}, (P3){dx+14,dy+3,dz+8}, 0);
    window_pane(dx - 6, dx + 6, dy + 3, dz - 3, dz + 7);
    float bx = right - 30, by = front, bz = z;
    material(F3T_PLASTER, M_OPAQUE, RAMP(MINT,2), 32);
    box(bx - 14, bx + 14, by, by + 15, bz + 9, bz + 18);
    material(F3T_GLASS, M_OPAQUE, RAMP(BONE,7), 24);
    cur_emit = 1;
    quad_auto((P3){bx-21,by,bz+18}, (P3){bx-14,by+15,bz+18}, (P3){bx-14,by+15,bz+45}, (P3){bx-21,by,bz+45});
    quad_auto((P3){bx+14,by+15,bz+18}, (P3){bx+21,by,bz+18}, (P3){bx+21,by,bz+45}, (P3){bx+14,by+15,bz+45});
    quad_n((P3){bx-14,by+15,bz+18}, (P3){bx+14,by+15,bz+18}, (P3){bx+14,by+15,bz+45}, (P3){bx-14,by+15,bz+45}, 0, 1, 0);
    cur_emit = 0;
    material(F3T_ROOF, M_OPAQUE, RAMP(MINT,3), 24);
    tri_auto((P3){bx-21,by,bz+45}, (P3){bx,by-2,bz+57}, (P3){bx-14,by+15,bz+45}, 1);
    tri_auto((P3){bx-14,by+15,bz+45}, (P3){bx,by-2,bz+57}, (P3){bx+14,by+15,bz+45}, 1);
    tri_auto((P3){bx+14,by+15,bz+45}, (P3){bx,by-2,bz+57}, (P3){bx+21,by,bz+45}, 1);
    /* Porch: deck, two posts and a cross gable over the door. */
    float py = front + 15, pl = door - 27, pr = door + 27;
    material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,5), 24);
    box(pl - 4, pr + 4, front, py + 4, z, z + 4);
    material(F3T_WOOD, M_OPAQUE, RAMP(BONE,7), 24);
    cylinder(pl + 5, py, z + 4, z + 48, 2.5f, 2.5f, 6, 0);
    cylinder(pr - 5, py, z + 4, z + 48, 2.5f, 2.5f, 6, 0);
    box(pl - 3, pr + 3, py - 2, py + 2, z + 46, z + 51);
    material(F3T_ROOF, M_OPAQUE, RAMP(PASTEL_PINK,3), 28);
    quad_auto((P3){pl-3,front-26,z+49}, (P3){door,front-26,z+79}, (P3){door,py+4,z+79}, (P3){pl-3,py+4,z+49});
    quad_auto((P3){door,front-26,z+79}, (P3){pr+3,front-26,z+49}, (P3){pr+3,py+4,z+49}, (P3){door,py+4,z+79});
    material(F3T_PLASTER, M_OPAQUE, RAMP(BONE,6), 32);
    tri_auto((P3){pl,py,z+51}, (P3){door,py,z+76}, (P3){pr,py,z+51}, 0);
    material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,3), 32);
    tri_auto((P3){pl+6,py+1,z+53}, (P3){door,py+1,z+70}, (P3){pr-6,py+1,z+53}, 0);
    sign(door, py + 3, z + 53, 14, 0);
}

static void laboratory(void)
{
    HoofParkSite site;
    hoof_park_site(HOOF_SITE_LAB, &site);
    int door = site.door;
    float front = site.front, left = site.left, right = site.right, back = site.back, z = site.z;
    cast_shadow(left - 5, right + 5, back, front + 4, 72);
    begin_object(O_LAB, left - 10, back - 10, right + 10, front + 20, 110);
    material(F3T_STONE, M_OPAQUE, RAMP(STEEL,3), 24);
    box(left - 1, right + 1, back - 1, front + 1, z, z + 8);
    material(F3T_PLASTER, M_OPAQUE, RAMP(MINT,6), 32);
    base_z = z;
    box(left, right, back, front, z + 8, z + 62);
    base_z = -1000;
    /* Flat roof with a deep steel parapet and a cornice shadow line. */
    material(F3T_STONE, M_OPAQUE, RAMP(STEEL,5), 32);
    box(left - 5, right + 5, back - 3, front + 4, z + 60, z + 69);
    material(F3T_STONE, M_OPAQUE, RAMP(MINT,2), 32);
    box(left - 6, right + 6, back - 4, front + 5, z + 58, z + 61);
    material(F3T_GRAVEL, M_OPAQUE, RAMP(BONE,7), 32);
    quad_n((P3){left,back,z+69.5f}, (P3){right,back,z+69.5f}, (P3){right,front,z+69.5f}, (P3){left,front,z+69.5f}, 0, 0, 1);
    /* Hexagonal glass lantern on the roof. */
    float lx = right - 53, ly = front - 54, lz = z + 70;
    material(F3T_STONE, M_OPAQUE, RAMP(STEEL,3), 24);
    cylinder(lx, ly + 8, lz, lz + 6, 30, 30, 6, 0);
    material(F3T_GLASS, M_OPAQUE, RAMP(BONE,7), 24);
    cur_emit = 1;
    cylinder(lx, ly + 8, lz + 6, lz + 30, 30, 0.1f, 6, 0);
    cur_emit = 0;
    material(F3T_STONE, M_OPAQUE, RAMP(STEEL,2), 24);
    cylinder(lx, ly + 8, lz + 28, lz + 42, 1.5f, 1.5f, 4, 0);
    material(F3T_NONE, M_OPAQUE, RAMP(CANDY,5), 24);
    box(lx - 5, lx + 5, ly + 7, ly + 9, lz + 37, lz + 40);
    /* Door, glazed band of lab windows with white mullions. */
    material(F3T_STONE, M_OPAQUE, RAMP(STEEL,2), 24);
    box(door - 16, door + 16, front - 1, front + 2, z + 8, z + 44);
    window_pane(door - 11, door + 11, front + 2, z + 8, z + 40);
    float a = door + 37, b = right - 12;
    material(F3T_STONE, M_OPAQUE, RAMP(MINT,2), 24);
    box(a - 5, b + 5, front - 1, front + 2, z + 14, z + 48);
    for (float x = a; x + 4 < b; x += 18) window_pane(x, x + 15 < b ? x + 15 : b, front + 1, z + 20, z + 43);
    for (float wy = back + 18; wy < front - 30; wy += 46) {
        side_window(left, wy, wy + 26, z + 22, z + 46, -1);
        side_window(right, wy, wy + 26, z + 22, z + 46, 1);
    }
    sign(door, front + 3, z + 50, 12, 1);
}

static void lantern(float x, float y, float z, int glass_emit)
{
    material(F3T_STONE, M_OPAQUE, RAMP(MINT,1), 24);
    cylinder(x, y, z, z + 38, 2.2f, 1.6f, 6, 0);
    cylinder(x, y, z, z + 5, 4.5f, 3.5f, 6, 0);
    material(F3T_GLASS, M_OPAQUE, RAMP(BONE,7), 16);
    cur_emit = glass_emit ? 1.4f : 0.6f;
    cylinder(x, y, z + 38, z + 51, 4, 7, 4, 0);
    cur_emit = 0;
    material(F3T_STONE, M_OPAQUE, RAMP(MINT,1), 24);
    cylinder(x, y, z + 51, z + 60, 9, 0.1f, 4, 0);
}

static void avenue_fixtures(void)
{
    for (int south = 0; south < 2; ++south)
        for (unsigned i = 0; i < hoof_park_lamp_count(south); ++i) {
            int x, y, bench;
            hoof_park_lamp(south, i, &x, &y, &bench);
            begin_object(O_LAMP, x - 10, y - 10, x + 10, y + 10, 62);
            lantern(x, y, 0, 1);
            if (bench) {
                begin_object(O_BENCH, bench - 24, y - 8, bench + 24, y + 8, 24);
                material(F3T_STONE, M_OPAQUE, RAMP(MINT,1), 16);
                for (int f = -14; f <= 14; f += 28) {
                    box(bench + f - 2, bench + f + 2, y - 5, y + 4, 0, 10);
                    box(bench + f - 1, bench + f + 1, y - 6, y - 3, 7, 22);
                }
                material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,5), 24);
                box(bench - 21, bench + 21, y - 4, y + 5, 9, 11);
                box(bench - 20, bench + 20, y - 7, y - 4, 13, 21);
            }
        }
}

static void market(void)
{
    HoofParkSite site;
    hoof_park_site(HOOF_SITE_MARKET, &site);
    int door = site.door;
    float front = site.front, left = site.left, right = site.right, back = site.back, outer = front + 21;
    cast_shadow(left - 3, right + 3, back, outer, 70);
    begin_object(O_MARKET, left - 12, back - 10, right + 12, outer + 8, 140);
    material(F3T_PLASTER, M_OPAQUE, RAMP(PEACH,5), 32);
    base_z = 0;
    box(left, right, back, front, 0, 62);
    base_z = -1000;
    material(F3T_WOOD, M_OPAQUE, RAMP(MINT,4), 32);
    box(left - 3, right + 3, back - 3, front + 2, 59, 65);
    /* Open counter: dark interior, crates of produce. */
    material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,1), 32);
    box(left + 10, right - 10, front - 2, front + 0.5f, 8, 46);
    material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,4), 24);
    box(left + 8, right - 8, front + 1, outer - 3, 0, 18);
    material(F3T_WOOD, M_OPAQUE, RAMP(MINT,3), 24);
    for (float x = left + 10; x < right - 10; x += 17) box(x, x + 12, outer - 3, outer - 2, 3, 13);
    static const uint8_t produce[3] = {RAMP(PASTEL_PINK,3), RAMP(CANDY,4), RAMP(GRASS,3)};
    for (int i = 0; i < 3; ++i) {
        float x = left + 15 + i * 31;
        material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,5), 24);
        box(x, x + 22, front + 5, outer - 5, 18, 22);
        material(F3T_NONE, M_OPAQUE, produce[i], 24);
        for (int k = 0; k < 5; ++k) blob(x + 4 + k * 3.5f, front + 9 + (k & 1) * 3, 24, 3.2f, 2.6f, 5, 0.6f);
    }
    /* Striped canvas awning on two posts. */
    for (int i = 0; i < 7; ++i) {
        float x0 = left - 5 + i * 18, x1 = x0 + 18;
        material(F3T_PLASTER, M_OPAQUE, (i & 1) ? RAMP(BONE,7) : RAMP(PEACH,3), 32);
        quad_auto((P3){x0,front-1,59}, (P3){x1,front-1,59}, (P3){x1,outer,44}, (P3){x0,outer,44});
        quad_n((P3){x0,outer,44}, (P3){x1,outer,44}, (P3){x1,outer,38}, (P3){x0,outer,38}, 0, 1, 0);
    }
    material(F3T_WOOD, M_OPAQUE, RAMP(MINT,2), 24);
    cylinder(left + 3, outer, 0, 44, 2.2f, 2.2f, 6, 0);
    cylinder(right - 3, outer, 0, 44, 2.2f, 2.2f, 6, 0);
    material(F3T_GLASS, M_OPAQUE, RAMP(BONE,7), 16);
    cur_emit = 1;
    box(left, left + 6, outer, outer + 5, 24, 34);
    box(right - 6, right, outer, outer + 5, 24, 34);
    cur_emit = 0;
    /* Copper cupola with four slopes and a flag pole. */
    float cy = front - 18, cb = cy - 34;
    material(F3T_PLASTER, M_OPAQUE, RAMP(BONE,6), 24);
    box(door - 19, door + 19, cb, cy, 64, 91);
    for (int dx = -10; dx <= 10; dx += 10) window_pane(door + dx - 3, door + dx + 3, cy, 70, 86);
    material(F3T_WOOD, M_OPAQUE, RAMP(CANDY,6), 24);
    box(door - 24, door + 24, cb - 5, cy + 5, 88, 92);
    material(F3T_ROOF, M_OPAQUE, RAMP(MINT,4), 20);
    float px = door, py = cy - 17;
    tri_auto((P3){door-24,cy+5,92}, (P3){px,py,112}, (P3){door+24,cy+5,92}, 1);
    tri_auto((P3){door-24,cb-5,92}, (P3){px,py,112}, (P3){door-24,cy+5,92}, 1);
    tri_auto((P3){door+24,cy+5,92}, (P3){px,py,112}, (P3){door+24,cb-5,92}, 1);
    tri_auto((P3){door+24,cb-5,92}, (P3){px,py,112}, (P3){door-24,cb-5,92}, 1);
    material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,2), 24);
    cylinder(px, py, 110, 138, 1.2f, 1.0f, 4, 0);
    /* Fascia board with the shop sign. */
    sign(door, front + 1, 62, 22, 2);
}

static void bandstand(void)
{
    HoofParkSite site;
    hoof_park_site(HOOF_SITE_BANDSTAND, &site);
    float x = site.door, front = site.front, back = site.back;
    cast_shadow(x - 51, x + 51, back - 6, front + 6, 55);
    begin_object(O_BANDSTAND, x - 90, back - 22, x + 90, front + 14, 95);
    /* Organ wings with pipes either side. */
    for (int side = -1; side <= 1; side += 2) {
        float cx = x + side * 64, y = back + 12;
        material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,4), 24);
        box(cx - 19, cx + 19, y - 13, y + 4, 1, 11);
        material(F3T_WOOD, M_OPAQUE, RAMP(MINT,2), 24);
        box(cx - 17, cx + 17, y - 11, y + 2, 11, 24);
        material(F3T_STONE, M_OPAQUE, RAMP(CANDY,5), 32);
        for (int i = 0; i < 4; ++i) {
            float pxx = cx + side * (12 - 8 * i), pyy = y - 3 - i, h = 46 + 10 * i;
            cylinder(pxx, pyy, 23, h, 3, 3, 6, 1);
        }
    }
    material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,5), 24);
    box(x - 48, x + 48, back - 3, front + 3, 0, 7);
    material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,6), 24);
    box(x - 23, x + 23, front + 3, front + 10, 0, 3.5f);
    /* Soundboard with painted notes. */
    material(F3T_WOOD, M_OPAQUE, RAMP(MINT,2), 24);
    box(x - 16, x + 16, back + 1, back + 3, 7, 42);
    material(F3T_NONE, M_OPAQUE, RAMP(CANDY,6), 24);
    box(x - 8, x - 5, back + 3, back + 4, 19, 34); box(x + 3, x + 6, back + 3, back + 4, 22, 36);
    box(x - 8, x + 6, back + 3, back + 4, 32, 35);
    /* Posts and rail. */
    material(F3T_WOOD, M_OPAQUE, RAMP(MINT,2), 24);
    for (int sx = -1; sx <= 1; sx += 2) {
        cylinder(x + sx * 41, front, 7, 47, 2.5f, 2.5f, 6, 0);
        cylinder(x + sx * 41, back + 3, 7, 47, 2.5f, 2.5f, 6, 0);
    }
    material(F3T_WOOD, M_OPAQUE, RAMP(MINT,3), 24);
    box(x - 41, x - 23, front - 1, front + 1, 19, 22);
    box(x + 23, x + 41, front - 1, front + 1, 19, 22);
    box(x - 41, x + 41, back + 2, back + 4, 19, 22);
    /* Pavilion roof: five slopes to the crown, brass lip and valance. */
    float eave = 47, crown = 74, lip = front + 5;
    P3 ridge = {x, back + 11, crown};
    P3 west = {x - 55, front - 12, eave}, east = {x + 55, front - 12, eave};
    P3 l = {x - 40, lip, eave}, r = {x + 40, lip, eave};
    material(F3T_ROOF, M_OPAQUE, RAMP(MINT,3), 22);
    tri_auto((P3){x - 48, back - 5, eave}, ridge, west, 1);
    tri_auto(east, ridge, (P3){x + 48, back - 5, eave}, 1);
    tri_auto(west, ridge, l, 1);
    tri_auto(r, ridge, east, 1);
    tri_auto(l, ridge, r, 1);
    tri_auto((P3){x + 48, back - 5, eave}, ridge, (P3){x - 48, back - 5, eave}, 1);
    material(F3T_NONE, M_OPAQUE, RAMP(CANDY,5), 24);
    box(x - 40, x + 40, lip - 1, lip + 1, 42, 47);
    material(F3T_NONE, M_OPAQUE, RAMP(PASTEL_PINK,4), 24);
    for (int k = -35; k <= 35; k += 10) tri_auto((P3){x+k-5,lip+1.5f,43}, (P3){x+k+5,lip+1.5f,43}, (P3){x+k,lip+1.5f,37}, 0);
    material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,2), 24);
    cylinder(x, back + 11, crown - 2, crown + 15, 1.5f, 1.2f, 4, 0);
    material(F3T_NONE, M_OPAQUE, RAMP(PASTEL_PINK,3), 24);
    tri_auto((P3){x+1,back+11,crown+15}, (P3){x+18,back+11,crown+12}, (P3){x+1,back+11,crown+6}, 0);
    sign(x, lip + 2, 49, 17, 3);
}

static void mill_house(void)
{
    begin_object(O_BUILDING, 70, 245, 155, 300, 70);
    material(F3T_STONE, M_OPAQUE, RAMP(STONE,5), 20);
    box(77, 127, 253, 291, -4, 12);
    material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,5), 24);
    box(79, 125, 255, 289, 12, 42);
    window_pane(92, 108, 289, 18, 34);
    material(F3T_PLASTER, M_OPAQUE, RAMP(BONE,6), 24);
    gable_ends_x(79, 125, 255, 289, 42, 42);
    tri_auto((P3){79,289,42}, (P3){101,289,60}, (P3){125,289,42}, 0);
    tri_auto((P3){79,255,42}, (P3){101,255,60}, (P3){125,255,42}, 0);
    material(F3T_ROOF, M_OPAQUE, RAMP(MINT,4), 22);
    quad_auto((P3){73,250,42}, (P3){101,250,60}, (P3){101,294,60}, (P3){73,294,42});
    quad_auto((P3){101,250,60}, (P3){131,250,42}, (P3){131,294,42}, (P3){101,294,60});
    material(F3T_STONE, M_OPAQUE, RAMP(STONE,5), 20);
    box(82, 90, 269, 282, 45, 66);
    box(76, 96, 276, 301, -4, 15);
    material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,4), 24);
    box(83, 144, 278, 291, 12, 20);
    box(141, 149, 286, 295, -3, 32);
}

static void survey_basin(void)
{
    static const int8_t rim[][2] = {
        {-102,-11},{-86,-44},{-41,-66},{21,-64},{65,-52},{92,-27},
        {100,8},{75,43},{22,58},{-27,55},{-79,31},{-102,-11}
    };
    float x = (anchor[HOOF_PLACE_EDGE][0] + anchor[HOOF_PLACE_SOIL][0]) / 2.0f;
    float y = anchor[HOOF_PLACE_EDGE][1];
    begin_object(O_GROUND, x - 110, y - 70, x + 110, y + 62, 8);
    for (unsigned i = 0; i + 1 < sizeof rim / sizeof rim[0]; ++i) {
        if (i == 4 || i == 8) continue;  /* openings for the two approach paths */
        float ax = x + rim[i][0], ay = y + rim[i][1], bx = x + rim[i+1][0], by = y + rim[i+1][1];
        float ix = x + rim[i][0]*0.86f, iy = y + rim[i][1]*0.86f, jx = x + rim[i+1][0]*0.86f, jy = y + rim[i+1][1]*0.86f;
        float az = ground(ax, ay), bz = ground(bx, by);
        material(F3T_SOIL, M_OPAQUE, i < 6 ? RAMP(BONE,6) : RAMP(PEACH,4), 32);
        quad_auto((P3){ax,ay,az+0.5f}, (P3){bx,by,bz+0.5f}, (P3){(bx+jx)/2,(by+jy)/2,bz+6}, (P3){(ax+ix)/2,(ay+iy)/2,az+6});
        quad_auto((P3){(ax+ix)/2,(ay+iy)/2,az+6}, (P3){(bx+jx)/2,(by+jy)/2,bz+6}, (P3){jx,jy,ground(jx,jy)+0.5f}, (P3){ix,iy,ground(ix,iy)+0.5f});
    }
    /* The bed and the two toe impressions, pressed into it. */
    float z = ground(x, y) + 0.4f;
    material(F3T_SAND, M_OPAQUE, RAMP(PEACH,5), 32);
    P3 bed[7] = {{x-47,y-16,z},{x-24,y-37,z},{x+19,y-39,z},{x+47,y-15,z},{x+41,y+14,z},{x+13,y+33,z},{x-27,y+29,z}};
    float up[3] = {0, 0, 1};
    poly(bed, 7, up, 0.95f);
    for (int side = -1; side <= 1; side += 2) {
        material(F3T_SOIL, M_OPAQUE, RAMP(WOOD,2), 32);
        P3 outer[6] = {{x+side*13,y-27,z+0.2f},{x+side*26,y-17,z+0.2f},{x+side*36,y+12,z+0.2f},
                       {x+side*32,y+25,z+0.2f},{x+side*13,y+18,z+0.2f},{x+side*5,y-5,z+0.2f}};
        poly(outer, 6, up, 0.7f);
        material(F3T_SOIL, M_OPAQUE, RAMP(PEACH,4), 32);
        P3 inner[5] = {{x+side*14,y-16,z+0.4f},{x+side*24,y-10,z+0.4f},{x+side*32,y+12,z+0.4f},
                       {x+side*28,y+18,z+0.4f},{x+side*15,y+11,z+0.4f}};
        poly(inner, 5, up, 0.8f);
    }
}

static void pegs(void)
{
    for (int i = HOOF_PLACE_EDGE; i <= HOOF_PLACE_SAMPLE; ++i) {
        float x = anchor[i][0], y = anchor[i][1], z = ground(x, y);
        begin_object(O_LAMP, x - 4, y - 4, x + 24, y + 4, z + 34);
        material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,2), 16);
        box(x - 2, x + 2, y - 2, y + 2, z, z + 31);
        material(F3T_NONE, M_OPAQUE, RAMP(CANDY,7), 16);
        box(x - 2.5f, x + 2.5f, y - 2.5f, y + 2.5f, z + 30, z + 34);
        material(F3T_PLASTER, M_OPAQUE, i == HOOF_PLACE_SAMPLE ? RAMP(MINT,3) : RAMP(PASTEL_PINK,4), 32);
        tri_auto((P3){x+2,y,z+31}, (P3){x+22,y+2,z+26}, (P3){x+2,y,z+20}, 0);
    }
}

static void pond_floor(void)
{
    /* Seen through the water: the reflected sky, deep below. Reflections
     * of the bank trees and the mill sit between it and the surface. */
    for (unsigned p = 0; p < 3; ++p) {
        unsigned n = pond_n[p];
        if (!n) continue;
        float x0 = 1e9f, x1 = -1e9f, y0 = (float)pond_sec[p][0].y, y1 = (float)pond_sec[p][n-1].y;
        for (unsigned i = 0; i < n; ++i) {
            if (pond_sec[p][i].l < x0) x0 = (float)pond_sec[p][i].l;
            if (pond_sec[p][i].r > x1) x1 = (float)pond_sec[p][i].r;
        }
        begin_object(O_GROUND, x0, y0, x1, y1, -4);
        material(F3T_NONE, M_OPAQUE, RAMP(SKY,6), 64);
        float up[3] = {0, 0, 1};
        /* (The PVR drew this backdrop over nearer land only while its
         * opaque headers had depth writes off: KOS's depth.write field is
         * the disable bit. With depth written it stays behind, as on the GS.) */
        P3 f[4] = {{x0-400,y0-900,-260}, {x1+400,y0-900,-260}, {x1+400,y1+60,-260}, {x0-400,y1+60,-260}};
        poly(f, 4, up, 1);
        /* The water surface over the whole pond. */
        material(F3T_WATER, M_WATER, RAMP(SKY,5), 64);
        P3 w[4] = {{x0-4,y0-4,-4}, {x1+4,y0-4,-4}, {x1+4,y1+4,-4}, {x0-4,y1+4,-4}};
        poly(w, 4, up, 1);
        /* Reeds and lily pads on the shelf. */
        float tx = pond_tree[p][0], ty = pond_tree[p][1];
        begin_object(O_TREE, tx - 40, ty, tx + 60, ty + 60, 20);
        material(F3T_NONE, M_OPAQUE, RAMP(GRASS,3), 32);
        for (int j = 0; j < 3; ++j) {
            float ax = tx + 29 + 10 * j, ay = ty + 36 + (j & 1) * 12;
            P3 pad[5] = {{ax-6,ay,-3.5f},{ax-2,ay-6,-3.5f},{ax+7,ay-1,-3.5f},{ax+3,ay+5,-3.5f},{ax-3,ay+4,-3.5f}};
            poly(pad, 5, up, 1);
        }
        for (int j = 0; j < 4; ++j) {
            float bx = tx - 30 + 5 * j, by = ty + 14 + (j & 1) * 3, h = 12 + j * 3;
            material(F3T_NONE, M_OPAQUE, RAMP(GRASS,2), 16);
            box(bx, bx + 1.5f, by, by + 1.5f, -4, h);
            material(F3T_NONE, M_OPAQUE, RAMP(WOOD,3), 16);
            cylinder(bx + 0.7f, by + 0.7f, h - 2, h + 5, 1.6f, 1.2f, 4, 0);
        }
    }
}

static void woodland(void)
{
    /* A ring of cut-out tree cards beyond the hedges, so the park sits in
     * woodland that fades into the fog. */
    material(F3T_LEAF, M_CUTOUT, RAMP(MINT,3), 64);
    for (int i = 0; i < 46; ++i) {
        float x = -260 + i * 46 + (i * 37 % 23), y = -150 - (i * 53 % 90);
        float s = 90 + (i * 29 % 50);
        begin_object(O_TREE, x - s, y - 4, x + s, y + 4, s);
        card(x, y, -2, s, s * 1.1f, 0, 0, 1, 1);
    }
    for (int side = 0; side < 2; ++side) for (int i = 0; i < 16; ++i) {
        if (side && hoof_town_built(HOOF_DISTRICT_MARKET_ROW)) break;
        float x = side ? MW*CELL + 120 + (i * 31 % 60) : -120 - (i * 31 % 60), y = -60 + i * 80;
        float s = 80 + (i * 41 % 40);
        begin_object(O_TREE, x - s, y - s, x + s, y + s, s);
        card(x, y, -2, s, s * 1.1f, 0, 0, 1, 1);
        /* A crossing card facing the park, for a camera turned east or west. */
        card_x(x, y, -2, s, s * 1.1f);
    }
    /* The south ring, seen when the camera turns to face south. */
    for (int i = 0; i < 40 && !hoof_town_built(HOOF_DISTRICT_MERE); ++i) {
        float x = -200 + i * 46 + (i * 41 % 23), y = MH*CELL + 140 + (i * 53 % 90);
        float s = 90 + (i * 29 % 50);
        begin_object(O_TREE, x - s, y - 4, x + s, y + 4, s);
        card(x, y, -2, s, s * 1.1f, 0, 0, 1, 1);
    }
}

static void sort_pool(Pool *pl, WV *tv, uint8_t *tb, uint16_t *to)
{
    unsigned count[BUCKETS + 1] = {0};
    for (unsigned i = 0; i < pl->n; ++i) count[pl->bucket[i] + 1]++;
    for (int b = 0; b < BUCKETS; ++b) count[b + 1] += count[b];
    memcpy(pl->start, count, sizeof pl->start);
    if (pl->v == tv) {
        /* Compute every destination before moving anything. Assigning
         * slots in emission order keeps the original stable bucket order. */
        for (unsigned i = 0; i < pl->n; ++i)
            sort_destination[i] = (uint16_t)count[pl->bucket[i]]++;
        for (unsigned i = 0; i < pl->n; ++i) {
            unsigned d;
            while ((d = sort_destination[i]) != i) {
                WV tri[3];
                uint8_t b = tb[i];
                uint16_t o = to[i];
                memcpy(tri, &tv[i*3], sizeof tri);
                memcpy(&tv[i*3], &tv[d*3], sizeof tri);
                memcpy(&tv[d*3], tri, sizeof tri);
                tb[i] = tb[d]; tb[d] = b;
                to[i] = to[d]; to[d] = o;
                if (pl->pl) {
                    PlaneT plane_i;
                    memcpy(plane_i, pl->pl[i], sizeof plane_i);
                    memcpy(pl->pl[i], pl->pl[d], sizeof plane_i);
                    memcpy(pl->pl[d], plane_i, sizeof plane_i);
                }
                sort_destination[i] = sort_destination[d];
                sort_destination[d] = (uint16_t)d;
            }
        }
        return;
    }
    for (unsigned i = 0; i < pl->n; ++i) {
        unsigned d = count[pl->bucket[i]]++;
        memcpy(&tv[d*3], &pl->v[i*3], sizeof(WV) * 3);
        tb[d] = pl->bucket[i]; to[d] = pl->obj[i];
    }
}

static void draw_pool(const Pool *pl, int mode_from, int mode_to);
static void build_runs_of(Pool *pl, Runs *r);
#include "f3_town.inc"

static void build_runs(void);
static void town_corner_table(void);
void f3_field_init(void)
{
    f3_tex_init();
    town_corner_table();   /* at boot, not on the first frame (a 35 ms tick on the SH4) */
    for (int y = 0; y < TH; ++y) hoof_town_row(0, y, TW, tile[y]);
    for (int i = 0; i < HOOF_PLACES; ++i) hoof_slice_anchor((HoofSlicePlace)i, &anchor[i][0], &anchor[i][1]);
    for (unsigned p = 0; p < 3 && p < hoof_park_pond_count(); ++p) {
        hoof_park_pond(p, &pond_tree[p][0], &pond_tree[p][1], &pond_n[p]);
        if (pond_n[p] > 16) pond_n[p] = 16;
        for (unsigned s = 0; s < pond_n[p]; ++s)
            hoof_park_pond_section(p, s, &pond_sec[p][s].y, &pond_sec[p][s].l, &pond_sec[p][s].r);
        bounds_pond(p);
    }
    world.n = 0; object_count = 0; pool = &world; glow_count = 0;
#ifdef F3_CULL_BACK
    world.pl = static_pl;
#endif
    outer_ground();
    for (int r = 0; r < MH; ++r) for (int c = 0; c < MW; ++c) terrain_cell(c, r);
    kerbs();
    pond_floor();
    survey_basin();
    woodland();
    for (int row = 0; row < MH; ++row) {
        for (int col = 0; col < MW;) {
            if (!is_shrub(col, row)) { ++col; continue; }
            int end_col = col;
            while (end_col + 1 < MW && is_shrub(end_col + 1, row)) ++end_col;
            hedge(col, end_col, row);
            for (int t = col; t <= end_col; ++t) {
                float wx = t*CELL + CELL/2, wy = row*CELL + CELL/2;
                tree(wx, wy, ground(wx, wy), (t + row*3) & 3);
            }
            col = end_col + 1;
        }
    }
    for (unsigned p = 0; p < 3; ++p) {
        tree(pond_tree[p][0], pond_tree[p][1], 0, 3);
        mirror = 1; tree(pond_tree[p][0], pond_tree[p][1], 0, 3); mirror = 0;
    }
    /* Mirror the row of bank trees that stand over the west inlet. */
    mirror = 1;
    for (int c = 1; c <= 4; ++c) tree(c*CELL + CELL/2, CELL/2, 0, (c) & 3);
    mirror = 0;
    mill_house();
    field_station();
    laboratory();
    market();
    bandstand();
    avenue_fixtures();
    pegs();
#if defined(F3_CULL_BACK) && !defined(F3_SORT_IN_PLACE)
    {
        /* The planes follow their triangles into bucket order. */
        unsigned count[BUCKETS + 1] = {0};
        for (unsigned i = 0; i < world.n; ++i) count[world.bucket[i] + 1]++;
        for (int b = 0; b < BUCKETS; ++b) count[b + 1] += count[b];
        for (unsigned i = 0; i < world.n; ++i) memcpy(world_pl[count[world.bucket[i]]++], static_pl[i], sizeof static_pl[i]);
    }
#endif
    sort_pool(&world, sort_v, sort_b, sort_o);
    world.v = sort_v; world.bucket = sort_b; world.obj = sort_o;
#ifdef F3_CULL_BACK
    world.pl = world_pl;
#endif
    build_runs();
    slots_init();
}

unsigned f3_field_static_triangles(void)
{
    unsigned n = world.n;
    for (int i = 0; i < SLOTS; ++i) if (slots[i].state == SLOT_SHOWN) n += slots[i].p.n;
    return n;
}
unsigned f3_field_objects(void) { return object_count; }

/* ---- Per frame --------------------------------------------------------- */
static float cam_x, cam_y, cam_z;
/* The orbit camera (park_camera.h): vx = rx.(P-C), vy = ry.(P-C) and
 * d = rd.(P-C) for the camera C. With no yaw and no pitch (cam_axis, the
 * chase camera) the rows are unit axes and every test below keeps its
 * old north-up arithmetic exactly. fwd is the horizontal forward. */
static int cam_axis = 1;
static float rx[3] = {1, 0, 0}, ry[3] = {0, 0, -1}, rd[3] = {0, -1, 0};
static float fwd_x = 0, fwd_y = -1, arm_h = ARM, horizon_y = HY, view_turn, cloud_turn;
static float walker[3];
static inline void cam_point(float x, float y, float z, float *vx, float *vy, float *d)
{
    if (cam_axis) { *vx = x - cam_x; *vy = cam_z - z; *d = cam_y - y; return; }
    float dx = x - cam_x, dy = y - cam_y, dz = z - cam_z;
    *vx = rx[0] * dx + rx[1] * dy;
    *vy = ry[0] * dx + ry[1] * dy + ry[2] * dz;
    *d = rd[0] * dx + rd[1] * dy + rd[2] * dz;
}
/* Horizontal distance ahead of the lens (level of detail, ranges). */
static inline float depth_h(float x, float y)
{
    return cam_axis ? cam_y - y : (x - cam_x) * fwd_x + (y - cam_y) * fwd_y;
}
static F3Stats *stats;
static const uint8_t fog_clear[2][3] = {{178, 198, 206}, {150, 112, 160}};
static const uint8_t fog_weather[3][2][3] = {
    {{158, 168, 182}, {104, 96, 124}},     /* rain: grey */
    {{206, 211, 216}, {132, 124, 146}},    /* mist: pale */
    {{184, 204, 214}, {150, 112, 160}},    /* wind: clear and bright */
};
/* The hours (Dec 24, after the PS1 field's p3_daylight): how much of each
 * vertex's day and dusk light shows, a colour each, and the sky's top,
 * middle and horizon. The town clock blends from key to key. */
typedef struct { int16_t minute; uint16_t day[3], dusk[3]; uint8_t sky[3][3]; } Hour;
#define SKY_NIGHT {{16, 20, 54}, {46, 46, 98}, {82, 84, 128}}
#define SKY_DUSK {{58, 44, 104}, {200, 104, 132}, {226, 150, 132}}
#define SKY_WARM {{92, 138, 200}, {214, 196, 188}, {246, 214, 176}}
#define SKY_DAY {{70, 132, 208}, {138, 190, 238}, {200, 220, 232}}
static const Hour hours[] = {
    {0,    {0, 0, 0},       {126, 142, 236}, SKY_NIGHT},
    {285,  {0, 0, 0},       {126, 142, 236}, SKY_NIGHT},
    {330,  {0, 0, 0},       {256, 256, 256}, SKY_DUSK},
    {390,  {0, 0, 0},       {256, 256, 256}, SKY_DUSK},
    {460,  {272, 236, 190}, {0, 0, 0},       SKY_WARM},
    {570,  {256, 256, 256}, {0, 0, 0},       SKY_DAY},
    {960,  {256, 256, 256}, {0, 0, 0},       SKY_DAY},
    {1065, {272, 230, 180}, {0, 0, 0},       SKY_WARM},
    {1125, {0, 0, 0},       {256, 256, 256}, SKY_DUSK},
    {1185, {0, 0, 0},       {256, 256, 256}, SKY_DUSK},
    {1225, {0, 0, 0},       {126, 142, 236}, SKY_NIGHT},
    {1440, {0, 0, 0},       {126, 142, 236}, SKY_NIGHT},
};
static int day_w[3] = {256, 256, 256}, dusk_w[3], hour_now = 720, sky_now[3][3];
static uint8_t fog_rgb[3];
/* Colour tables for the hour, a channel each: the world's day and dusk
 * vertex colours, and the figures' (drawn half as dim, so faces stay
 * readable at night). Lit glass keeps its light (tone_for). */
static uint8_t tone_day[3][256], tone_dusk[3][256], tone_fig[3][256];
enum { TONE_NONE, TONE_DAY, TONE_DUSK, TONE_BOTH };
static int tone_world, tone_fig_on;
/* The bucket's look-up, in one block for the vertex loop: the colour set
 * to read, its table (none: as is) and at sunset the dusk set's table. */
static struct { const uint8_t (*a)[256], (*b)[256]; int set; } tone_now;
static int lerp_w(int a, int b, int t, int span) { return a + (b - a) * t / span; }
/* Work the hour out for a view. dusk: the view's evening flag; a story
 * call or a park game can hold it against the clock. */
static void daylight(int dusk)
{
    static int seen = -1;
    int weather = hoof_life_weather(), real = hoof_life_light() >= HOOF_LIGHT_DUSK;
    int m = dusk == real ? hoof_life_minute() : dusk ? 1150 : 720, key = m * 4 + weather;
    FOG_START = weather == HOOF_WEATHER_FOG ? 90.0f : weather == HOOF_WEATHER_RAIN ? 220.0f : 330.0f;
    FOG_END = weather == HOOF_WEATHER_FOG ? 620.0f : weather == HOOF_WEATHER_RAIN ? 1150.0f : 1400.0f;
    if (key == seen) return;
    seen = key; hour_now = m;
    const Hour *b = hours + 1;
    while (b->minute <= m && b < hours + sizeof hours / sizeof hours[0] - 1) ++b;
    const Hour *a = b - 1;
    int span = b->minute - a->minute, t = m - a->minute, plain_day = 1, plain_dusk = 1;
    static const int16_t cloud[4][3] = {{256, 256, 256}, {200, 212, 228}, {228, 234, 242}, {256, 256, 256}};
    const uint8_t (*fc)[3] = weather == HOOF_WEATHER_CLEAR ? fog_clear : fog_weather[weather - 1];
    int fig[3];
    for (int k = 0; k < 3; ++k) {
        day_w[k] = lerp_w(a->day[k], b->day[k], t, span) * cloud[weather][k] >> 8;
        dusk_w[k] = lerp_w(a->dusk[k], b->dusk[k], t, span) * cloud[weather][k] >> 8;
        int f = (fc[0][k] * day_w[k] + fc[1][k] * dusk_w[k]) >> 8;
        /* The weather's fog already carries the cloud's grey. */
        f = f * 256 / cloud[weather][k];
        for (int i = 0; i < 3; ++i) sky_now[i][k] = lerp_w(a->sky[i][k], b->sky[i][k], t, span);
        /* On clear days the haze takes some of the horizon's own colour. */
        if (cloud[weather][k] == 256) f = (f * 5 + sky_now[2][k] * 3) / 8;
        fog_rgb[k] = (uint8_t)(f > 255 ? 255 : f);
        plain_day &= day_w[k] == 256 && !dusk_w[k];
        plain_dusk &= dusk_w[k] == 256 && !day_w[k];
        fig[k] = 256 - (256 - (day_w[k] + dusk_w[k])) * 9 / 16;
        if (fig[k] > 256) fig[k] = 256;
    }
    if (weather == HOOF_WEATHER_RAIN || weather == HOOF_WEATHER_FOG)
        for (int i = 0; i < 3; ++i) {     /* cloud: the sky's own brightness, grey */
            int l = (sky_now[i][0] * 3 + sky_now[i][1] * 4 + sky_now[i][2]) * (weather == HOOF_WEATHER_RAIN ? 7 : 8) >> 6;
            static const int tint[3] = {-6, 0, 10};
            for (int k = 0; k < 3; ++k) {
                int c = (sky_now[i][k] + (l + tint[k]) * 5) / 6;
                sky_now[i][k] = c < 0 ? 0 : c > 255 ? 255 : c;
            }
        }
    int any_day = day_w[0] | day_w[1] | day_w[2], any_dusk = dusk_w[0] | dusk_w[1] | dusk_w[2];
    tone_world = plain_day ? TONE_NONE : plain_dusk ? TONE_NONE : !any_dusk ? TONE_DAY : !any_day ? TONE_DUSK : TONE_BOTH;
    tone_fig_on = fig[0] != 256 || fig[1] != 256 || fig[2] != 256;
    for (int k = 0; k < 3; ++k) for (int c = 0; c < 256; ++c) {
        int d = c * day_w[k] >> 8, e = c * dusk_w[k] >> 8;
        tone_day[k][c] = (uint8_t)(d > 255 ? 255 : d);
        tone_dusk[k][c] = (uint8_t)(e > 255 ? 255 : e);
        tone_fig[k][c] = (uint8_t)(c * fig[k] >> 8);
    }
}
/* The colour tables of a bucket: lights and the dark shadows go through. */
static void tone_for(int mode, int tex)
{
    int fig = tex == F3T_RES0 || tex == F3T_RES1 || tex == F3T_CROWD;
    tone_now.a = tone_now.b = 0;
    tone_now.set = dusk_now;
    if (mode == M_ADD) return;
    if (fig || tex == F3T_GLASS) {
        /* Lit from inside in the evening; the day picture until then. */
        if (tone_fig_on && !(tex == F3T_GLASS && dusk_now)) tone_now.a = (const uint8_t (*)[256])tone_fig;
        return;
    }
    if (tone_world == TONE_NONE) return;
    tone_now.set = tone_world == TONE_DUSK;
    tone_now.a = (const uint8_t (*)[256])(tone_world == TONE_DUSK ? tone_dusk : tone_day);
    if (tone_world == TONE_BOTH) tone_now.b = (const uint8_t (*)[256])tone_dusk;
}
/* c: a vertex's two colour sets; out: r, g, b, a. */
static inline void tone(const uint8_t c[2][4], uint8_t *restrict out)
{
    const uint8_t *p = c[tone_now.set];
    const uint8_t (*a)[256] = tone_now.a;
    if (!a) { memcpy(out, p, 4); return; }
    int r = a[0][p[0]], g = a[1][p[1]], b = a[2][p[2]];
    if (tone_now.b) {
        /* The weights add up to about one: only the warm red and green can pass a byte. */
        const uint8_t (*t)[256] = tone_now.b, *q = c[1];
        r += t[0][q[0]]; g += t[1][q[1]]; b += t[2][q[2]];
        if (r > 255) r = 255;
        if (g > 255) g = 255;
        if (b > 255) b = 255;
    }
    out[0] = (uint8_t)r; out[1] = (uint8_t)g; out[2] = (uint8_t)b; out[3] = p[3];
}
_Static_assert(offsetof(F3Vert, a) == offsetof(F3Vert, r) + 3, "r, g, b, a in a row");
const uint8_t *f3_fog_rgb(int dusk) { daylight(dusk ? 1 : 0); return fog_rgb; }
void f3_fog_range(float *start, float *end) { *start = FOG_START; *end = FOG_END; }

typedef struct { float vx, vy, d, u, v; uint8_t c[4]; } CV;

static inline void project(const CV *c, F3Vert *out)
{
    F3Vert o;
    /* No divide but 1/d per vertex: the EE's and SH4's dividers stall. */
    float q = 1.0f / c->d, fq = FOCAL * q;
    o.x = CX + c->vx * fq;
    o.y = HY + c->vy * fq;
    o.q = q;
    o.u = c->u; o.v = c->v;
    o.r = c->c[0]; o.g = c->c[1]; o.b = c->c[2]; o.a = c->c[3];
#ifndef F3_LITE_VERTS
    /* A backend built with F3_LITE_VERTS (the PVR: perspective from q,
     * per-pixel fog) never reads s, t, z or fog. */
    o.s = c->u * q; o.t = c->v * q;
    float z = NEAR * 60000.0f * q;
    o.z = z > 65535 ? 65535 : (uint32_t)z;
    float f = (c->d - FOG_START) * (1.0f / (FOG_END - FOG_START));
    f = f < 0 ? 0 : f > 1 ? 1 : f;
    o.fog = (uint8_t)(255 - f * 215);
#else
    (void)FOG_START; (void)FOG_END;
#endif
    *out = o;
}

static CV lerp_cv(const CV *a, const CV *b, float t)
{
    CV r;
    r.vx = a->vx + (b->vx - a->vx) * t; r.vy = a->vy + (b->vy - a->vy) * t; r.d = a->d + (b->d - a->d) * t;
    r.u = a->u + (b->u - a->u) * t; r.v = a->v + (b->v - a->v) * t;
    for (int k = 0; k < 4; ++k) r.c[k] = (uint8_t)(a->c[k] + (b->c[k] - a->c[k]) * t);
    return r;
}
/* Plane value >= 0 is inside: near, then the four guard-band sides. The
 * GS band of 1000 pixels keeps x+2048 and y+2048 inside 4096; a backend
 * may build with a narrower one (-DF3_GUARD=...). */
#ifndef F3_GUARD
#define F3_GUARD 1000.0f
#endif
static float plane(const CV *c, int k)
{
    const float G = F3_GUARD;
    /* Constant slopes: a multiply per plane, not a divide. */
    switch (k) {
    case 0: return c->d - NEAR;
    case 1: return ((G + CX) * (1.0f / FOCAL)) * c->d + c->vx;
    case 2: return ((G + F3_W - CX) * (1.0f / FOCAL)) * c->d - c->vx;
    case 3: return ((G + HY) * (1.0f / FOCAL)) * c->d + c->vy;
    default: return ((G + F3_H - HY) * (1.0f / FOCAL)) * c->d - c->vy;
    }
}

/* project() straight from a world vertex (the same arithmetic). */
static inline void project_w(const WV *w, float vx, float vy, float d, F3Vert *o)
{
    float q = 1.0f / d, fq = FOCAL * q;
    o->x = CX + vx * fq;
    o->y = HY + vy * fq;
    o->q = q;
    o->u = w->u; o->v = w->v;
    tone(w->c, (uint8_t *)o + offsetof(F3Vert, r));
#ifndef F3_LITE_VERTS
    o->s = w->u * q; o->t = w->v * q;
    float z = NEAR * 60000.0f * q;
    o->z = z > 65535 ? 65535 : (uint32_t)z;
    float f = (d - FOG_START) * (1.0f / (FOG_END - FOG_START));
    f = f < 0 ? 0 : f > 1 ? 1 : f;
    o->fog = (uint8_t)(255 - f * 215);
#endif
}

static void draw_tri(const WV *w, int all_inside)
{
    float d[3], vx[3], vy[3];
    for (int i = 0; i < 3; ++i) cam_point(w[i].x, w[i].y, w[i].z, &vx[i], &vy[i], &d[i]);
    if (d[0] > FAR && d[1] > FAR && d[2] > FAR) return;
    if (!all_inside) {
        /* Quick accept: every vertex clearly inside every plane (the exact
         * test below would find the same, so nothing it draws changes). */
        const float kl = (F3_GUARD + CX) / FOCAL, kr = (F3_GUARD + F3_W - CX) / FOCAL;
        const float kt = (F3_GUARD + HY) / FOCAL, kb = (F3_GUARD + F3_H - HY) / FOCAL;
        all_inside = 1;
        for (int i = 0; i < 3 && all_inside; ++i) {
            float x = vx[i], y = vy[i];
            all_inside = d[i] - NEAR > 1.0f && kl * d[i] + x > 1.0f && kr * d[i] - x > 1.0f &&
                         kt * d[i] + y > 1.0f && kb * d[i] - y > 1.0f;
        }
    }
    if (!all_inside) {
        /* The guard band is wider than the field: reject faces wholly off
         * the view band before any work. Near-plane crossings still clip. */
        unsigned outside = 15;
        for (int i = 0; i < 3 && outside; ++i) {
            unsigned mask = (vx[i] < d[i] * (-(CX+1)/FOCAL)) |
                ((vx[i] > d[i] * ((F3_W-CX+1)/FOCAL)) << 1) |
                ((vy[i] < d[i] * ((F3_VIEW_TOP-HY-1)/FOCAL)) << 2) |
                ((vy[i] > d[i] * ((F3_VIEW_BOTTOM-HY+1)/FOCAL)) << 3);
            outside &= mask;
        }
        if (outside) return;
    }
    if (all_inside) {
        F3Vert o[3];
        project_w(&w[0], vx[0], vy[0], d[0], &o[0]); project_w(&w[1], vx[1], vy[1], d[1], &o[1]);
        project_w(&w[2], vx[2], vy[2], d[2], &o[2]);
        f3b_tri(o);
        stats->vertices += 3;
        stats->triangles++;
        return;
    }
    CV c[3];
    int inside = 1;
    for (int i = 0; i < 3; ++i) {
        c[i].vx = vx[i]; c[i].vy = vy[i]; c[i].d = d[i];
        c[i].u = w[i].u; c[i].v = w[i].v;
        tone(w[i].c, c[i].c);
    }
    for (int k = 0; k < 5 && inside; ++k) {
        int out = 0;
        for (int i = 0; i < 3; ++i) out += plane(&c[i], k) < 0;
        if (out == 3) return;
        if (out) inside = 0;
    }
    if (inside) {
#ifdef H3_DEBUG
        { extern int h3_dbg_tri; if ((int)stats->triangles == h3_dbg_tri) { extern void h3_dbg_print(const WV *); h3_dbg_print(w); } }
#endif
        F3Vert o[3];
        for (int i = 0; i < 3; ++i) project(&c[i], &o[i]);
        f3b_tri(o);
        stats->vertices += 3;
        stats->triangles++;
        return;
    }
    CV a[9], b[9];
    int n = 3;
    memcpy(a, c, sizeof c);
    for (int k = 0; k < 5; ++k) {
        int m = 0;
        for (int i = 0; i < n; ++i) {
            const CV *s = &a[i], *e = &a[(i + 1) % n];
            float ps = plane(s, k), pe = plane(e, k);
            if (ps >= 0) b[m++] = *s;
            if ((ps >= 0) != (pe >= 0) && m < 9) b[m++] = lerp_cv(s, e, ps / (ps - pe));
        }
        n = m;
        if (n < 3) return;
        memcpy(a, b, sizeof(CV) * (size_t)n);
    }
    stats->clipped++;
#ifdef H3_DEBUG
    { extern int h3_dbg_tri; if ((int)stats->triangles <= h3_dbg_tri && (int)stats->triangles + n - 2 > h3_dbg_tri) { extern void h3_dbg_print(const WV *); printf("clipped "); h3_dbg_print(w); } }
#endif
    for (int i = 1; i + 1 < n; ++i) {
        F3Vert o[3];
        project(&a[0], &o[0]); project(&a[i], &o[1]); project(&a[i+1], &o[2]);
        f3b_tri(o);
        stats->vertices += 3;
        stats->triangles++;
    }
}

static void bucket_state(int bucket)
{
    int mode = bucket / (F3T_COUNT + 1), tex = bucket % (F3T_COUNT + 1);
    static const uint8_t to_f3[M_MODES] = {F3M_OPAQUE, F3M_CUTOUT, F3M_DECAL, F3M_WATER, F3M_ADD};
    F3State st = {F3_TRIS, (uint8_t)tex, to_f3[mode], F3F_GOURAUD | F3F_FOG};
    if (tex == F3T_RES0 || tex == F3T_RES1 || tex == F3T_SIGN || tex == F3T_CROWD) st.flags |= F3F_NEAREST;
    if (tex == F3T_BLOB || tex == F3T_GLOW || tex >= F3T_SIGN) st.flags |= F3F_CLAMP;
    f3b_state(&st);
}

/* The static world as runs of one object's triangles inside a bucket, so
 * a frame skips a hidden object's triangles without visiting each. */
enum { RUNS = 12000 };
static uint16_t run_obj[RUNS];
static uint32_t run_end[RUNS];
static Runs world_runs = {run_obj, run_end, RUNS, 0, {0}};
static void build_runs_of(Pool *pl, Runs *r)
{
    unsigned n = 0;
    r->ok = 0;
    pl->runs = NULL;
    for (int b = 0; b < BUCKETS; ++b) {
        r->first[b] = n;
        for (unsigned i = pl->start[b]; i < pl->start[b + 1]; ++i) {
            if (n > r->first[b] && r->obj[n - 1] == pl->obj[i]) { r->end[n - 1] = i + 1; continue; }
            if (n >= r->cap) return;
            r->obj[n] = pl->obj[i]; r->end[n] = i + 1; ++n;
        }
    }
    r->first[BUCKETS] = n;
    r->ok = 1;
    pl->runs = r;
}
static void build_runs(void) { build_runs_of(&world, &world_runs); }

static void draw_pool(const Pool *pl, int mode_from, int mode_to)
{
    for (int b = mode_from * (F3T_COUNT + 1); b < (mode_to + 1) * (F3T_COUNT + 1); ++b) {
        unsigned s = pl->start[b], e = pl->start[b + 1];
        int open = 0;
        if (s == e) continue;
        tone_for(b / (F3T_COUNT + 1), b % (F3T_COUNT + 1));
        if (pl->runs) {
            const Runs *rn = pl->runs;
            unsigned i = s;
            for (unsigned r = rn->first[b]; r < rn->first[b + 1]; i = rn->end[r++]) {
                const Object *o = &objects[rn->obj[r]];
                if (o->hidden) continue;
                for (unsigned k = i; k < rn->end[r]; ++k) {
                    if (pl->pl && PLANE_BACK(pl->pl[k], &pl->v[k*3])) continue;
                    if (!open) { bucket_state(b); open = 1; }
                    draw_tri(&pl->v[k*3], o->inside);
                }
            }
            continue;
        }
        for (unsigned i = s; i < e; ++i) {
            if (objects[pl->obj[i]].hidden) continue;
            if (pl->pl && PLANE_BACK(pl->pl[i], &pl->v[i*3])) continue;
            if (!open) { bucket_state(b); open = 1; }
            draw_tri(&pl->v[i*3], objects[pl->obj[i]].inside);
        }
    }
}

/* An object whose whole box is a clear unit inside every clip plane needs
 * no per-triangle plane tests: each test would pass. The planes are linear
 * in the camera-space corner, so the eight corners bound them. */
/* The orbiting camera's frustum in world rows: the five clip planes
 * (plane(), as linear functions of P - C) and the cull's view edges. */
static float clip_w[5][3], clip_c[5];
static float edge_w[5][3];
/* The least value of row a.(P - C) over an object's box. */
static inline float box_min(const Object *o, const float a[3])
{
    float zlo = o->z0 > o->z1 ? o->z1 - 200 : o->z0;
    return a[0] * ((a[0] > 0 ? o->x0 : o->x1) - cam_x) + a[1] * ((a[1] > 0 ? o->y0 : o->y1) - cam_y) +
           a[2] * ((a[2] > 0 ? zlo : o->z1) - cam_z);
}
/* The least value of ax*(x - ox) + ay*(y - oy) over the box's footprint. */
static inline float rect_min(const Object *o, float ax, float ay, float ox, float oy)
{
    return ax * ((ax > 0 ? o->x0 : o->x1) - ox) + ay * ((ay > 0 ? o->y0 : o->y1) - oy);
}
static void camera_rows(void)
{
    const float G = F3_GUARD;
    const float k[5] = {0, (G + CX) / FOCAL, (G + F3_W - CX) / FOCAL, (G + HY) / FOCAL, (G + F3_H - HY) / FOCAL};
    for (int i = 0; i < 3; ++i) {
        clip_w[0][i] = rd[i];
        clip_w[1][i] = k[1] * rd[i] + rx[i];
        clip_w[2][i] = k[2] * rd[i] - rx[i];
        clip_w[3][i] = k[3] * rd[i] + ry[i];
        clip_w[4][i] = k[4] * rd[i] - ry[i];
        /* An object is off the view when one of these is > 0 over its box:
         * right of, left of, below or above the band (2 px guard), or
         * wholly behind the near plane. */
        edge_w[0][i] = rx[i] - (F3_W - CX + 2) / FOCAL * rd[i];
        edge_w[1][i] = -rx[i] - (CX + 2) / FOCAL * rd[i];
        edge_w[2][i] = FOCAL * ry[i] - (F3_VIEW_BOTTOM - HY + 2) * rd[i];
        edge_w[3][i] = -FOCAL * ry[i] - (HY - F3_VIEW_TOP + 2) * rd[i];
        edge_w[4][i] = -rd[i];
    }
    clip_c[0] = -NEAR; clip_c[1] = clip_c[2] = clip_c[3] = clip_c[4] = 0;
}

/* Whether the segment a-b passes through the object's box (padded). */
static int segment_hits(const Object *o, const float a[3], const float b[3], float pad)
{
    float lo[3] = {o->x0 - pad, o->y0 - pad, (o->z0 > o->z1 ? o->z1 - 200 : o->z0) - pad};
    float hi[3] = {o->x1 + pad, o->y1 + pad, o->z1 + pad};
    float t0 = 0, t1 = 1;
    for (int k = 0; k < 3; ++k) {
        float d = b[k] - a[k];
        if (d > -1e-4f && d < 1e-4f) {
            if (a[k] < lo[k] || a[k] > hi[k]) return 0;
            continue;
        }
        float ta = (lo[k] - a[k]) / d, tb = (hi[k] - a[k]) / d;
        if (ta > tb) { float t = ta; ta = tb; tb = t; }
        if (ta > t0) t0 = ta;
        if (tb < t1) t1 = tb;
        if (t0 > t1) return 0;
    }
    return 1;
}

static int box_inside(const Object *o)
{
    if (o->z0 > o->z1) return 0;
    if (!cam_axis) {
        for (int k = 0; k < 5; ++k)
            if (box_min(o, clip_w[k]) + clip_c[k] < 1.0f) return 0;
        return 1;
    }
    /* All four side planes have positive depth coefficients on both
     * backends. Test their minimum support corners at the nearest depth.
     * Choose the low/high x or z by the sign of that plane's axis term. */
    CV c = {.d = cam_y - o->y1, .vx = o->x0 - cam_x, .vy = cam_z - o->z1};
    if (plane(&c, 0) < 1.0f || plane(&c, 1) < 1.0f) return 0;
    c.vx = o->x1 - cam_x;
    if (plane(&c, 2) < 1.0f || plane(&c, 3) < 1.0f) return 0;
    c.vy = cam_z - o->z0;
    if (plane(&c, 4) < 1.0f) return 0;
    return 1;
}

/* Objects outside the view, or between the lens and the walker (the
 * park_view rules for buildings, trees and avenue lamps) are skipped. */

#ifdef F3_LOD
static const int tree_range = 430;      /* near trees end sooner on the PVR */
#else
static const int tree_range = 560;
#endif

/* The orbiting camera's cull: the same rules turned with the camera.
 * Off-view boxes drop; near trees, far trees and ground swap by their
 * horizontal distance ahead of the lens; and nothing solid may stand
 * between the lens and the walker (from the lens to the walker's feet
 * or head), nor may the lens sit inside it. */
/* Lamps taken out near the lens this frame: their glow and cone go too
 * (the pool of light on the ground stays). */
static const Object *lamp_off[24];
static unsigned lamp_off_n;
static void lamp_hidden(const Object *o)
{
    if (o->x1 < cam_x - 400 || o->x0 > cam_x + 400 || o->y1 < cam_y - 400 || o->y0 > cam_y + 400) return;
    if (lamp_off_n < sizeof lamp_off / sizeof lamp_off[0]) lamp_off[lamp_off_n++] = o;
}
static int lamp_shows(float x, float y)
{
    for (unsigned i = 0; i < lamp_off_n; ++i)
        if (x >= lamp_off[i]->x0 && x <= lamp_off[i]->x1 && y >= lamp_off[i]->y0 && y <= lamp_off[i]->y1) return 0;
    return 1;
}
static void cull_orbit(void)
{
    const float head[3] = {walker[0], walker[1], walker[2] + 28};
    const float feet[3] = {walker[0], walker[1], walker[2] + 4};
    const float lens[3] = {cam_x, cam_y, cam_z};
    const float sx = rx[0], sy = rx[1];
    for (unsigned i = 0; i < object_count; ++i) {
        Object *o = &objects[i];
        int hide = box_min(o, edge_w[4]) > -NEAR || box_min(o, rd) > FAR;
        for (int k = 0; k < 4 && !hide; ++k) if (box_min(o, edge_w[k]) > 0) hide = 1;
        float near_d = rect_min(o, fwd_x, fwd_y, cam_x, cam_y);
        int k = o->kind;
        int solid = (k >= O_BUILDING && k <= O_MARKET) ||
                    ((k == O_TREE || k == O_TREE_FAR || k == O_LAMP || k == O_BENCH) && o->z1 > 20);
        if (!hide && solid) {
            if (cam_x > o->x0 - 10 && cam_x < o->x1 + 10 && cam_y > o->y0 - 10 && cam_y < o->y1 + 10 &&
                cam_z < o->z1 + 10)
                hide = 1;
            else if (segment_hits(o, lens, feet, k >= O_BUILDING ? 4 : 8) ||
                     segment_hits(o, lens, head, k >= O_BUILDING ? 4 : 8))
                hide = 1;
        }
        if (!hide && o->kind == O_TREE && near_d > tree_range) hide = 1;
        /* Nothing tall may stand just in front of the lens. */
        if (!hide && (o->kind == O_TREE || o->kind == O_TREE_FAR || o->kind == O_MIRROR) && near_d < arm_h - 20 &&
            rect_min(o, sx, sy, cam_x, cam_y) < 60 && -rect_min(o, -sx, -sy, cam_x, cam_y) > -SHOULDER - 90)
            hide = 1;
        if (!hide && o->kind == O_TREE_FAR && near_d <= tree_range) hide = 1;
        if (!hide && o->kind == O_MIRROR && near_d > 700) hide = 1;
#ifdef F3_LOD
        if (!hide && o->kind == O_GROUND_NEAR && near_d > F3_LOD_GROUND) hide = 1;
        if (!hide && o->kind == O_GROUND_FAR && near_d <= F3_LOD_GROUND) hide = 1;
        if (!hide && o->kind == O_KERB && near_d > F3_LOD_KERB) hide = 1;
        if (!hide && o->kind == O_TREE_FAR && near_d > F3_LOD_TREE_FAR) hide = 1;
#endif
        o->hidden = (uint8_t)hide;
        if (hide && o->kind == O_LAMP) lamp_hidden(o);
        o->inside = !hide && box_min(o, edge_w[4]) > -FAR && box_inside(o);
    }
}

static void cull(int walker_x, int walker_y)
{
    lamp_off_n = 0;
    if (!cam_axis) { cull_orbit(); return; }
    for (unsigned i = 0; i < object_count; ++i) {
        Object *o = &objects[i];
        float near_d = cam_y - o->y1, far_d = cam_y - o->y0;
        int hide = far_d < NEAR || near_d > FAR;
        /* Bounds already include every static vertex. Keep a two-pixel
         * guard at the edges and reject geometry fully below the HUD. */
        if (cam_z > o->z1 && (cam_z-o->z1)*FOCAL > (F3_VIEW_BOTTOM-HY+2)*far_d) hide = 1;
        float reach = far_d * ((F3_W - CX + 2) / FOCAL);
        float reach_l = far_d * ((CX + 2) / FOCAL);
        if (!hide && (o->x0 > cam_x + reach || o->x1 < cam_x - reach_l)) hide = 1;
        if (!hide && o->kind >= O_HOME && o->kind <= O_BANDSTAND &&
            walker_y < o->y0 + 14 && walker_x >= o->x0 && walker_x <= o->x1 && o->kind != O_BANDSTAND)
            hide = 1;
        /* A town building the lens stands in (a walker in the lane behind it). */
        if (!hide && o->kind == O_MARKET && cam_x > o->x0 - 10 && cam_x < o->x1 + 10 &&
            cam_y > o->y0 - 10 && cam_y < o->y1 + 10 && cam_z < o->z1 + 10)
            hide = 1;
        if (!hide && (o->kind == O_TREE || o->kind == O_LAMP || o->kind == O_BENCH) && o->kind != O_GROUND &&
            o->y0 > walker_y + 4 && o->x0 < walker_x + 30 && o->x1 > walker_x - 30 && o->z1 > 20)
            hide = 1;
        if (!hide && o->kind == O_TREE && near_d > tree_range) hide = 1;
        /* Nothing tall may stand between the lens and the walker. */
        if (!hide && (o->kind == O_TREE || o->kind == O_TREE_FAR || o->kind == O_MIRROR) && near_d < ARM - 20 &&
            o->x0 < cam_x + 60 && o->x1 > cam_x - SHOULDER - 90) hide = 1;
        if (!hide && o->kind == O_TREE_FAR && near_d <= tree_range) hide = 1;
        if (!hide && o->kind == O_MIRROR && near_d > 700) hide = 1;
#ifdef F3_LOD
        if (!hide && o->kind == O_GROUND_NEAR && near_d > F3_LOD_GROUND) hide = 1;
        if (!hide && o->kind == O_GROUND_FAR && near_d <= F3_LOD_GROUND) hide = 1;
        if (!hide && o->kind == O_KERB && near_d > F3_LOD_KERB) hide = 1;
        if (!hide && o->kind == O_TREE_FAR && near_d > F3_LOD_TREE_FAR) hide = 1;
#endif
        o->hidden = (uint8_t)hide;
        if (hide && o->kind == O_LAMP) lamp_hidden(o);
        /* A bounding box is strictly inside when even its nearest face
         * fits the frustum. Dynamic objects bypass this frame's bounds. */
        o->inside = !hide && far_d < FAR && box_inside(o);
    }
}

static void sky_vert(F3Vert *v)
{
    v->u = v->s; v->v = v->t;
    f3b_vert(v);
}
static void sky_state(int prim, int tex, int mode, int flags)
{
    F3State st = {(uint8_t)prim, (uint8_t)tex, (uint8_t)mode, (uint8_t)flags};
    f3b_state(&st);
}

/* The backdrop: gradient bands (opaque pass), the sun glow and drifting
 * clouds (blend pass), then two ranges of hills (opaque pass). */
static void sky(const F3View *v, unsigned passes)
{
    int dusk = v->dusk;
    const uint8_t *fog = fog_rgb;
    if (passes & F3_PASS_OPAQUE) {
        sky_state(F3_TRIS, F3T_NONE, F3M_SKY, F3F_GOURAUD);
        /* Pitch moves the horizon (horizon_y; HY on the chase camera). */
        float h1 = horizon_y - 62, h2 = horizon_y - 26, h3 = horizon_y + 2;
        h1 = h1 < F3_VIEW_TOP ? F3_VIEW_TOP : h1 > F3_VIEW_BOTTOM ? F3_VIEW_BOTTOM : h1;
        h2 = h2 < h1 ? h1 : h2 > F3_VIEW_BOTTOM ? F3_VIEW_BOTTOM : h2;
        h3 = h3 < h2 ? h2 : h3 > F3_VIEW_BOTTOM ? F3_VIEW_BOTTOM : h3;
        float ys[5] = {F3_VIEW_TOP, h1, h2, h3, F3_VIEW_BOTTOM};
        /* The horizon glows in the hour's colour, then sinks into the fog. */
        uint8_t cols[5][3];
        for (int k = 0; k < 3; ++k) {
            cols[0][k] = (uint8_t)sky_now[0][k]; cols[1][k] = (uint8_t)sky_now[1][k];
            cols[2][k] = (uint8_t)((sky_now[2][k] * 3 + fog[k]) / 4); cols[3][k] = cols[4][k] = fog[k];
        }
        for (int band = 0; band < 4; ++band) {
            if (ys[band + 1] <= ys[band]) continue;
            F3Vert a = {0, ys[band], 0, 0, 1, 0, cols[band][0], cols[band][1], cols[band][2], 128, 255, 0, 0};
            F3Vert b = a; b.x = F3_W;
            F3Vert c = {F3_W, ys[band+1], 0, 0, 1, 0, cols[band+1][0], cols[band+1][1], cols[band+1][2], 128, 255, 0, 0};
            F3Vert d = c; d.x = 0;
            sky_vert(&a); sky_vert(&b); sky_vert(&c);
            sky_vert(&a); sky_vert(&c); sky_vert(&d);
        }
    }
    if (passes & F3_PASS_BLEND) {
        /* Stars, the sun or moon and drifting clouds, scrolling with the camera. */
        sky_state(F3_SPRITES, F3T_GLOW, F3M_SKY_ADD, F3F_CLAMP);
        int dark = 256 - (sky_now[1][0] + sky_now[1][1]) * 256 / 220, dim = hoof_life_weather();
        if (dark > 0 && dim != HOOF_WEATHER_RAIN && dim != HOOF_WEATHER_FOG)
            for (int i = 0; i < 46; ++i) {
                uint32_t h = (uint32_t)(i + 3) * 2654435761u;
                float span = F3_CLOUD_PERIOD, x = (float)(h >> 8 & 1023u) - cam_x / 40.0f - view_turn;
                x -= floorf(x / span) * span;
                float y = F3_VIEW_TOP + (float)(h >> 19 & 127u) * (horizon_y - 40 - F3_VIEW_TOP) / 128.0f, r = 1.4f + (float)(h >> 29 & 3u) * 0.5f;
                if (x > F3_W || y < F3_VIEW_TOP) continue;
                int tw = ((v->clock + (h >> 12)) % 90u) < 8u ? 1 : 2, a = 255 * dark / 256 * tw / 2;
                F3Vert s0 = {x - r, y - r, 0, 0, 1, 1, (uint8_t)a, (uint8_t)a, (uint8_t)a, 128, 255, 0, 0};
                F3Vert s1 = s0; s1.x = x + r; s1.y = y + r; s1.s = 1; s1.t = 1;
                sky_vert(&s0); sky_vert(&s1);
            }
        /* view_turn: the yaw in screen pixels at the horizon (FOCAL a radian). */
        /* The sun follows the town clock (town.h) east to west, low at
         * morning and evening; at night a small pale moon; none overcast. */
        int m = hour_now, weather = hoof_life_weather();
        if (weather != HOOF_WEATHER_RAIN && weather != HOOF_WEATHER_FOG) {
            int night = m < 300 || m >= 1200;
            float t = m < 360 ? 0 : m > 1200 ? 840 : (float)(m - 360);
            float sx = (night ? 240 + (m % 720) * 0.3f : 600 - t * 0.62f) - cam_x / 28.0f - view_turn;
            float lift = 1.0f - (t - 420) * (t - 420) / (420.0f * 420.0f);
            float sy = night ? horizon_y - 80 : dusk ? horizon_y - 24 : horizon_y - 20 - 50 * lift, r = night ? 14 : dusk ? 44 : 27;
            int cr = night ? 90 : 255, cg = night ? 100 : dusk ? 150 : 214, cb = night ? 140 : dusk ? 90 : 160;
            /* A wide halo, then the disc over it. */
            for (int pass = 0; pass < 2; ++pass) {
                float hr = r * (pass ? 1.0f : 3.4f);
                int f = pass ? 256 : night ? 90 : 84;
                F3Vert h0 = {sx - hr, sy - hr, 0, 0, 1, 1, (uint8_t)(cr * f >> 8), (uint8_t)(cg * f >> 8), (uint8_t)(cb * f >> 8), 128, 255, 0, 0};
                F3Vert h1 = h0; h1.x = sx + hr; h1.y = sy + hr; h1.s = 1; h1.t = 1;
                sky_vert(&h0); sky_vert(&h1);
            }
            F3Vert s0 = {sx - r, sy - r, 0, 0, 1, 1, (uint8_t)cr, (uint8_t)cg, (uint8_t)cb, 128, 255, 0, 0};
            F3Vert s1 = s0; s1.x = sx + r; s1.y = sy + r; s1.s = 1; s1.t = 1;
            sky_vert(&s0); sky_vert(&s1);
        }
        sky_state(F3_SPRITES, F3T_CLOUD, F3M_SKY_BLEND, F3F_CLAMP);
        for (int i = 0; i < 7; ++i) {
            float w = f3_cloud_width((unsigned)i), h = w * 0.36f;
            float x = f3_cloud_x((unsigned)i, v->clock, cam_x + cloud_turn * (10.0f + i * 3.0f));
            if (x >= F3_W || x + w <= 0.0f) continue;
            float y = F3_VIEW_TOP + 6 + (i * 37 % 52) + (horizon_y - HY);
            if (y >= horizon_y) continue;
            /* Clouds catch the hour's light: the sky's middle, half to white by day. */
            int lit = (day_w[1] * 128 + dusk_w[1] * 26) >> 8, cc[3];
            for (int k = 0; k < 3; ++k) { cc[k] = sky_now[1][k] / 2 + lit / 2; if (cc[k] > 134) cc[k] = 134; }
            F3Vert a = {x, y, 0, 0, 1, 0, (uint8_t)cc[0], (uint8_t)cc[1], (uint8_t)cc[2], dusk ? 78 : 104, 255, 0, 0};
            F3Vert b = a; b.x = x + w; b.y = y + h; b.s = 1; b.t = 1;
            sky_vert(&a); sky_vert(&b);
        }
    }
    if (!(passes & F3_PASS_OPAQUE)) return;
    /* Two ranges of hills, far and near, with parallax. */
    sky_state(F3_TRIS, F3T_NONE, F3M_SKY, F3F_GOURAUD);
    for (int layer = 0; layer < 2; ++layer) {
        float shift = cam_x / (layer ? 9.0f : 22.0f) + view_turn;
        uint8_t hc[3], lc[3];
        for (int k = 0; k < 3; ++k) {
            static const uint8_t wood[2][2][3] = {{{140, 164, 158}, {104, 138, 118}}, {{120, 104, 140}, {82, 86, 104}}};
            int far_col = (wood[0][layer][k] * day_w[k] + wood[1][layer][k] * dusk_w[k]) >> 8;
            hc[k] = (uint8_t)((fog[k] * (layer ? 3 : 4) + (far_col > 255 ? 255 : far_col) * (layer ? 5 : 4)) / 8);
            lc[k] = fog[k];   /* the foot sinks into the haze over the land */
        }
        float origin = -16 + shift;
        /* Whole waves per turn (n / FOCAL a pixel), so an orbit wraps seamlessly. */
        const float f1 = (layer ? 3.0f : 2.0f) / FOCAL, f2 = 9.0f / FOCAL;
        float h0 = (layer ? 18 : 30) + (layer ? 10 : 16) * sinf(origin * f1) + 7 * sinf(origin * f2 + layer);
        for (int x = -16; x < F3_W + 16; x += 16) {
            float wx1 = x + 16 + shift;
            float h1 = (layer ? 18 : 30) + (layer ? 10 : 16) * sinf(wx1 * f1) + 7 * sinf(wx1 * f2 + layer);
            float base = horizon_y + 3;
            F3Vert a = {(float)x, base - h0, 0, 0, 1, 1, hc[0], hc[1], hc[2], 128, 255, 0, 0};
            F3Vert b = {(float)x + 16, base - h1, 0, 0, 1, 1, hc[0], hc[1], hc[2], 128, 255, 0, 0};
            F3Vert c2 = {(float)x + 16, base, 0, 0, 1, 1, lc[0], lc[1], lc[2], 128, 255, 0, 0};
            F3Vert d = {(float)x, base, 0, 0, 1, 1, lc[0], lc[1], lc[2], 128, 255, 0, 0};
            sky_vert(&a); sky_vert(&b); sky_vert(&c2);
            sky_vert(&a); sky_vert(&c2); sky_vert(&d);
            h0 = h1;
        }
        if (layer) {
            /* Haze from the hills' foot down behind the land's far edge:
             * the sun's halo must not show under them. */
            F3Vert a = {0, horizon_y + 3, 0, 0, 1, 1, fog[0], fog[1], fog[2], 128, 255, 0, 0}, b = a, c = a, d = a;
            b.x = c.x = F3_W; c.y = d.y = horizon_y + 40;
            sky_vert(&a); sky_vert(&b); sky_vert(&c);
            sky_vert(&a); sky_vert(&c); sky_vert(&d);
        }
    }
}

/* ---- Dynamic pieces ---------------------------------------------------- */
static uint32_t res_uid[2];
static uint32_t res_pix[32*64];

/* Scale2x the 16x24 indexed pose into a 32x48 RGBA billboard. */
static void upload_resident(int slot, const DoomoImage *img)
{
    if (!img || img->uid == res_uid[slot]) return;
    res_uid[slot] = img->uid;
    memset(res_pix, 0, sizeof res_pix);
    int w = img->w > 16 ? 16 : img->w, h = img->h > 32 ? 32 : img->h;
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        uint8_t e = img->pix[y*img->w + x];
        uint8_t B = y ? img->pix[(y-1)*img->w + x] : e, H = y + 1 < h ? img->pix[(y+1)*img->w + x] : e;
        uint8_t D = x ? img->pix[y*img->w + x - 1] : e, F = x + 1 < w ? img->pix[y*img->w + x + 1] : e;
        uint8_t o[4] = {e, e, e, e};
        if (B != H && D != F) {
            if (D == B) o[0] = D;
            if (B == F) o[1] = F;
            if (D == H) o[2] = D;
            if (H == F) o[3] = F;
        }
        for (int k = 0; k < 4; ++k) {
            int c[3], px = 2*x + (k & 1), py = 2*y + (k >> 1);
            if (!o[k]) continue;
            f3_rgb(o[k], c);
            res_pix[py*32 + px] = (uint32_t)c[0] | (uint32_t)c[1] << 8 | (uint32_t)c[2] << 16 | 0x80u << 24;
        }
    }
    f3b_upload(slot ? F3T_RES1 : F3T_RES0, 32, 64, res_pix);
}

static void dyn_light(uint8_t c[2][4], int r, int g, int b, int a)
{
    for (int d = 0; d < 2; ++d) { c[d][0] = (uint8_t)r; c[d][1] = (uint8_t)g; c[d][2] = (uint8_t)b; c[d][3] = (uint8_t)a; }
}

static void billboard(int tex, float x, float y, float z, float w, float h, float v1, int r, int g, int b, int a)
{
    cur_tex = tex; cur_mode = (tex == F3T_GLOW) ? M_ADD : M_CUTOUT;
    /* Across the view: x on the chase camera, turned with an orbit. */
    float ax = rx[0] * w / 2, ay = rx[1] * w / 2;
    WV p[4] = {{x - ax, y - ay, z, 0, v1, {{0}}}, {x + ax, y + ay, z, 1, v1, {{0}}},
               {x + ax, y + ay, z + h, 1, 0, {{0}}}, {x - ax, y - ay, z + h, 0, 0, {{0}}}};
    for (int i = 0; i < 4; ++i) dyn_light(p[i].c, r, g, b, a);
    emit_tri(&p[0], &p[1], &p[2]); emit_tri(&p[0], &p[2], &p[3]);
}
/* Follow the actual height at all corners instead of a horizontal sheet.
 * Shared samples and the same diagonal meet exactly in the two triangles;
 * the slight lift keeps the decal on top of the sampled park surface. */
static void decal_corners(WV p[4], float x, float y, float rx, float ry, float bias)
{
    p[0]=(WV){x-rx,y-ry,0,0,0,{{0}}};
    p[1]=(WV){x+rx,y-ry,0,1,0,{{0}}};
    p[2]=(WV){x+rx,y+ry,0,1,1,{{0}}};
    p[3]=(WV){x-rx,y+ry,0,0,1,{{0}}};
    for (int i=0;i<4;++i) p[i].z=stand(p[i].x,p[i].y)+bias;
}

static void blob_shadow(float x, float y, float rx, float ry, int a)
{
    if (rx<=0 || ry<=0) return;
    cur_tex = F3T_BLOB; cur_mode = M_DECAL;
    WV p[4];
    decal_corners(p,x,y,rx,ry,0.8f);
    for (int i = 0; i < 4; ++i) dyn_light(p[i].c, 0, 0, 0, a);
    emit_tri(&p[0], &p[1], &p[2]); emit_tri(&p[0], &p[2], &p[3]);
}
static void light_pool(float x, float y, float r, int strength)
{
    cur_tex = F3T_GLOW; cur_mode = M_ADD;
    WV p[4];
    decal_corners(p,x,y,r,r*0.7f,1.0f);
    for (int i = 0; i < 4; ++i) dyn_light(p[i].c, 255, 170, 90, strength);
    emit_tri(&p[0], &p[1], &p[2]); emit_tri(&p[0], &p[2], &p[3]);
}

static void waterwheel(unsigned clock)
{
    enum { BACK = 294, FRONT = 310, R = 32 };
    float phase = (float)((clock >> 1) & 63u) * 6.2831853f / 64.0f;
    /* Identical angle samples are used by both rims and the reflection.
     * Keep both angle expressions: reassociating a1 with the next a0 can
     * change floating rounding and subtly alter clip-plane vertices. */
    struct { float c0, s0, c1, s1, hubc, hubs, spkc, spks, paddc, padds; } rim[16];
    for (int j = 0; j < 16; ++j) {
        float a0 = phase + j * 0.3927f, a1 = a0 + 0.3927f;
        rim[j].c0 = cosf(a0); rim[j].s0 = sinf(a0);
        rim[j].c1 = cosf(a1); rim[j].s1 = sinf(a1);
        if (!(j & 1)) {
            rim[j].hubc = cosf(a0+0.15f); rim[j].hubs = sinf(a0+0.15f);
            rim[j].spkc = cosf(a0+0.08f); rim[j].spks = sinf(a0+0.08f);
            rim[j].paddc = cosf(a0+0.2f); rim[j].padds = sinf(a0+0.2f);
        }
    }
    for (int m = 0; m < 2; ++m) {
        mirror = m;
        material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,4), 24);
        for (int plane = 0; plane < 2; ++plane) {
            float y = plane ? FRONT : BACK;
            for (int j = 0; j < 16; ++j) {
                P3 p0 = {145 + rim[j].c0*R, y, 28 + rim[j].s0*R}, p1 = {145 + rim[j].c1*R, y, 28 + rim[j].s1*R};
                P3 q0 = {145 + rim[j].c0*(R-4), y, 28 + rim[j].s0*(R-4)}, q1 = {145 + rim[j].c1*(R-4), y, 28 + rim[j].s1*(R-4)};
                quad_n(p0, p1, q1, q0, 0, 1, 0);
                if (plane && !(j & 1)) {
                    P3 h0 = {145 + rim[j].c0*3, y, 28 + rim[j].s0*3}, h1 = {145 + rim[j].hubc*3, y, 28 + rim[j].hubs*3};
                    P3 s1 = {145 + rim[j].spkc*(R-3), y, 28 + rim[j].spks*(R-3)};
                    quad_n(h0, h1, s1, q0, 0, 1, 0);
                }
                if (!plane && !(j & 1)) {
                    material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,5), 24);
                    P3 a = {145 + rim[j].c0*(R+2), BACK, 28 + rim[j].s0*(R+2)}, b = {a.x, FRONT, a.z};
                    P3 c = {145 + rim[j].paddc*(R-7), FRONT, 28 + rim[j].padds*(R-7)}, d = {c.x, BACK, c.z};
                    quad_auto(a, b, c, d);
                    material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,4), 24);
                }
            }
        }
        material(F3T_NONE, M_OPAQUE, RAMP(CANDY,6), 24);
        box(140, 150, FRONT, FRONT + 4, 23, 33);
    }
    mirror = 0;
}

static void pennant(unsigned clock)
{
    float x = anchor[HOOF_PLACE_MARKET][0], py = anchor[HOOF_PLACE_MARKET][1] - CELL/2 - 18 - 17;
    float ph = (float)(clock & 63u) * 0.19635f;
    material(F3T_PLASTER, M_OPAQUE, RAMP(PASTEL_PINK,4), 32);
    P3 a = {x + 1, py, 133}, b = {x + 1, py, 120};
    P3 m0 = {x + 14, py + 3 * sinf(ph), 133 + 1.5f * sinf(ph)}, m1 = {m0.x, m0.y, 121 + 1.5f * sinf(ph)};
    P3 tip = {x + 29, py + 5 * sinf(ph + 1.2f), 127 + 2 * sinf(ph + 1.2f)};
    quad_auto(a, m0, m1, b);
    tri_auto(m0, tip, m1, 0);
}

static void targets(const ParkPlay *pl)
{
    for (int i = 0; i < PLAY_TARGETS; ++i) {
        const ParkTarget *t = &pl->targets[i];
        if (!t->live) continue;
        float x = t->x, y = t->y, floor_z = ground(x, y), z = floor_z + t->z;
        int hot = i == pl->nearest;
        if (t->type == GATE || t->type == HURDLE) {
            if (i > pl->won + 2) continue;
            for (int s = -1; s <= 1; s += 2) {
                float a = x + 36 * s, h = ground(a, y);
                material(F3T_WOOD, M_OPAQUE, RAMP(BONE,7), 16);
                cylinder(a, y, h, h + 48, 2.6f, 2.2f, 6, 1);
                material(F3T_PLASTER, M_OPAQUE, t->type == HURDLE ? RAMP(CANDY,6) : RAMP(MINT,5), 16);
                for (int v = 7; v < 40; v += 14) cylinder(a, y, h + v, h + v + 6, 2.9f, 2.9f, 6, 0);
                material(F3T_PLASTER, M_OPAQUE, hot ? (t->type == HURDLE ? RAMP(CANDY,6) : RAMP(MINT,5)) : RAMP(BONE,6), 16);
                float wave = sinf(pl->ticks * 0.3f + i) * 3;
                tri_auto((P3){a,y,h+48}, (P3){a-s*21,y+wave,h+41}, (P3){a,y,h+33}, 0);
                blob_shadow(a + 4, y - 3, 7, 5, 60);
            }
            if (t->type == HURDLE) {
                material(F3T_PLASTER, M_OPAQUE, RAMP(CANDY,7), 16);
                box(x - 33, x + 33, y - 2, y + 2, floor_z + 9, z > floor_z + 12 ? z : floor_z + 16);
            }
            if (hot) billboard(F3T_GLOW, x, y, floor_z + 30, 30, 30, 1, 255, 220, 140, 70);
            continue;
        }
        int red = t->type == RAIN, fly = t->type == FLY || t->type == HIGH_FLY;
        blob_shadow(x, y, 7, 4, red ? 40 : 60);
        if (fly) {
            billboard(F3T_GLOW, x, y, z - 14, 34, 34, 1, 120, 210, 60, 70);
            billboard(F3T_GLOW, x, y, z - 4, 12, 12, 1, 230, 255, 140, 110);
            float wing = ((pl->ticks / 4 + i) & 1) ? 7 : 2;
            material(F3T_NONE, M_OPAQUE, RAMP(SKY,7), 16);
            for (int s = -1; s <= 1; s += 2) tri_auto((P3){x,y,z}, (P3){x+s*13,y-3,z+wing}, (P3){x+s*6,y-4,z+9}, 0);
        } else {
            material(F3T_NONE, M_OPAQUE, red ? RAMP(PASTEL_PINK,4) : RAMP(CANDY,6), 16);
            cur_emit = red ? 0 : 0.6f;
            P3 top = {x, y, z + 11}, low = {x, y, z - 10}, a = {x - 9, y, z}, b = {x, y + 6, z}, c = {x + 9, y, z};
            tri_auto(a, b, top, 0); tri_auto(b, c, top, 0); tri_auto(a, b, low, 0); tri_auto(b, c, low, 0);
            cur_emit = 0;
            if (!red) billboard(F3T_GLOW, x, y + 2, z - 14, 30, 30, 1, 255, 220, 120, 90);
        }
    }
}

/* The town's residents (town.h's crowd, filled by the game): each drawn
 * walker keeps a cell of the atlas while it is drawn; a cell is redrawn
 * and the atlas sent again only when a pose changes. */
static uint32_t crowd_atlas[F3_CROWD_W * F3_CROWD_H];
static uint32_t crowd_cell_uid[F3_CROWD_CELLS];
static uint8_t crowd_cell_walker[F3_CROWD_CELLS], crowd_cell_frame[F3_CROWD_CELLS];
static unsigned crowd_clock;
static void crowd(void)
{
    int dirty = 0;
    ++crowd_clock;
    for (unsigned i = 0; i < hoof_crowd_count && i < HOOF_CROWD_DRAWN; ++i) {
        const HoofCrowdFigure *f = &hoof_crowd[i];
        const DoomoImage *img = f->pose;
        if (!img || img->w != 16 || img->h != 24) continue;
        float fx = f->x, fy = f->y;
        if (depth_h(fx, fy) <= NEAR) continue;
        int cell = -1;
        for (int c = 0; c < F3_CROWD_CELLS; ++c)
            if (crowd_cell_walker[c] == f->walker + 1) { cell = c; break; }
        for (int c = 0; cell < 0 && c < F3_CROWD_CELLS; ++c)
            if (!crowd_cell_walker[c]) cell = c;
        if (cell < 0) continue;                      /* the atlas is full this frame */
        crowd_cell_walker[cell] = (uint8_t)(f->walker + 1);
        crowd_cell_frame[cell] = (uint8_t)crowd_clock;
        int cx = (cell % F3_CROWD_COLS) * 16, cy = (cell / F3_CROWD_COLS) * 32;
        if (crowd_cell_uid[cell] != img->uid) {
            crowd_cell_uid[cell] = img->uid;
            for (int y = 0; y < 32; ++y) for (int x = 0; x < 16; ++x) {
                uint8_t e = y >= 8 ? img->pix[(y-8)*16 + x] : 0;
                int c3[3];
                uint32_t px = 0;
                if (e) { f3_rgb(e, c3); px = (uint32_t)c3[0] | (uint32_t)c3[1] << 8 | (uint32_t)c3[2] << 16 | 0x80u << 24; }
                crowd_atlas[(cy + y) * F3_CROWD_W + cx + x] = px;
            }
            dirty = 1;
        }
        float s = f->kid ? 0.8f : 1.0f, w = 20.1f * s, h = 40.3f * s;   /* 16x32 cell, art 16x24 at its foot */
        float u0 = (float)cx / F3_CROWD_W, u1 = (float)(cx + 16) / F3_CROWD_W;
        float v0 = (float)cy / F3_CROWD_H, v1 = (float)(cy + 32) / F3_CROWD_H;
        if (f->flip) { float t = u0; u0 = u1; u1 = t; }
        blob_shadow(fx + 2, fy - 1, 8 * s, 4 * s, 70);
        float z = stand(fx, fy), ax = rx[0] * w / 2, ay = rx[1] * w / 2;
        cur_tex = F3T_CROWD; cur_mode = M_CUTOUT;
        WV p[4] = {{fx - ax, fy - ay, z, u0, v1, {{0}}}, {fx + ax, fy + ay, z, u1, v1, {{0}}},
                   {fx + ax, fy + ay, z + h, u1, v0, {{0}}}, {fx - ax, fy - ay, z + h, u0, v0, {{0}}}};
        for (int k = 0; k < 4; ++k) dyn_light(p[k].c, 128, 128, 128, 128);
        emit_tri(&p[0], &p[1], &p[2]); emit_tri(&p[0], &p[2], &p[3]);
    }
    /* Cells of walkers no longer drawn are free again. */
    for (int c = 0; c < F3_CROWD_CELLS; ++c)
        if (crowd_cell_frame[c] != (uint8_t)crowd_clock) crowd_cell_walker[c] = 0;
    if (dirty) f3b_upload(F3T_CROWD, F3_CROWD_W, F3_CROWD_H, crowd_atlas);
}

static void figures(const F3View *v)
{
    float w = 20.1f, h = 30.2f;  /* 16x24 art at 1:1 at the arm's length */
    int light = v->dusk ? 128 : 128;
    begin_object(O_SKY, -1e5f, -1e5f, 1e5f, 1e5f, 0);
    cur_obj = object_count - 1;
    objects[cur_obj].hidden = 0;
    if (v->housemate) {
        float hx = anchor[HOOF_PLACE_HOME][0] + 37, hy = anchor[HOOF_PLACE_HOME][1] - 22;
        if (depth_h(hx, hy) > NEAR) {
            upload_resident(1, v->housemate);
            blob_shadow(hx + 2, hy - 1, 9, 5, 80);
            billboard(F3T_RES1, hx, hy, stand(hx, hy), w, h, 0.75f, light, light, light, 128);
        }
    }
    crowd();
    upload_resident(0, v->resident);
    float lift = (float)v->lift;
    blob_shadow(v->x + 2, v->y - 1, 9 - lift / 10, 5 - lift / 16, 90);
    if (v->resident) billboard(F3T_RES0, v->x, v->y, stand(v->x, v->y) + lift, w, h, 0.75f, light, light, light, 128);
    if (v->escorting) {
        float cx = v->x + (v->facing == 1 ? 26 : v->facing == 2 ? -26 : 0);
        float cy = v->y + (v->facing == 0 ? -26 : v->facing == 3 ? 26 : 0), z = stand(cx, cy);
        blob_shadow(cx, cy, 16, 12, 70);
        material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,5), 16);
        box(cx - 12, cx + 12, cy - 8, cy + 8, z + 4, z + 10);
        material(F3T_STONE, M_OPAQUE, RAMP(STEEL,3), 16);
        for (int s = -1; s <= 1; s += 2) cylinder(cx + s * 8, cy + 8, z, z + 8, 4, 4, 6, 0);
        material(F3T_NONE, M_OPAQUE, RAMP(SKY,4), 16);
        cylinder(cx, cy, z + 10, z + 19, 6, 6, 8, 0);
        material(F3T_NONE, M_OPAQUE, RAMP(BONE,7), 16);
        cylinder(cx, cy, z + 19, z + 22, 7, 2, 8, 0);
    }
    const ParkPlay *pl = v->play;
    if (pl && (pl->dash || pl->trail) && (pl->dx || pl->dy)) {
        static const int tint[4][3] = {{255,180,120}, {255,150,200}, {150,255,200}, {170,210,255}};
        const int *c = tint[pl->trail & 3];
        for (int k = 1; k <= (pl->dash ? 7 : 5); ++k) {
            float tx = v->x - (pl->dx > 0 ? 1 : pl->dx < 0 ? -1 : 0) * (5 + k * 4);
            float ty = v->y - (pl->dy > 0 ? 1 : pl->dy < 0 ? -1 : 0) * (5 + k * 4) + 1;
            billboard(F3T_GLOW, tx, ty, ground(tx, ty) + lift + 4 + (k * 7 % 9), 10, 10, 1, c[0], c[1], c[2], 110 - k * 10);
        }
    }
    if (pl && pl->mode != FREE_WALK) targets(pl);
}

/* The matched bell posts on the two landings (park_view.c signal_post):
 * twin posts, an enamel lintel under a pitched cap, and a clapper that
 * swings with the field clock. Shown once the bell call is waiting. */
static void signal_post(float x, float y, unsigned stage, unsigned clock)
{
    if (stage < HOOF_BELL_WAITING) return;
    uint8_t enamel = stage == HOOF_BELL_CLEAR ? RAMP(MINT,4) : RAMP(PASTEL_PINK,3);
    float swing = 2.8f * sinf((float)(clock & 63u) * 0.09817f);
    blob_shadow(x + 4, y - 3, 22, 8, 60);
    for (int side = -1; side <= 1; side += 2) {
        float px = x + side * 13;
        material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,3), 16);
        box(px - 2, px + 2, y - 6, y, 0, 53);
        material(F3T_STONE, M_OPAQUE, RAMP(MINT,2), 16);
        box(px - 3, px + 3, y - 7, y + 1, 0, 10);
        material(F3T_NONE, M_OPAQUE, RAMP(BONE,7), 16);
        for (int z = 13; z < 26; z += 8) box(px - 2.4f, px + 2.4f, y - 6.4f, y + 0.4f, z, z + 4);
    }
    material(F3T_WOOD, M_OPAQUE, enamel, 16);
    box(x - 17, x + 17, y - 10, y + 2, 50, 54);
    material(F3T_ROOF, M_OPAQUE, RAMP(MINT,3), 16);
    tri_auto((P3){x-19,y-11,54}, (P3){x,y-4,67}, (P3){x-19,y+3,54}, 1);
    tri_auto((P3){x+19,y+3,54}, (P3){x,y-4,67}, (P3){x+19,y-11,54}, 1);
    tri_auto((P3){x-19,y+3,54}, (P3){x,y-4,67}, (P3){x+19,y+3,54}, 1);
    tri_auto((P3){x-19,y-11,54}, (P3){x,y-4,67}, (P3){x+19,y-11,54}, 1);
    material(F3T_NONE, M_OPAQUE, RAMP(CANDY,6), 16);
    box(x - 2, x + 2, y - 5, y - 1, 64, 70);
    /* The brass bell hangs from the lintel; its lip and clapper swing. */
    material(F3T_NONE, M_OPAQUE, RAMP(CANDY,5), 16);
    cur_emit = 0.3f;
    cylinder(x + swing * 0.4f, y - 4, 31, 46, 8.5f, 3.5f, 8, 1);
    cur_emit = 0;
    material(F3T_NONE, M_OPAQUE, RAMP(WOOD,2), 16);
    cylinder(x + swing, y - 4, 26, 33, 1.6f, 1.6f, 4, 0);
    material(F3T_NONE, M_OPAQUE, enamel, 16);
    for (int i = 0; i < (stage == HOOF_BELL_CLEAR ? 2 : 1); ++i) {
        float px = x - 5 + i * 10;
        box(px - 3, px + 3, y, y + 1, 10, 20);
        tri_auto((P3){px-3,y+0.5f,10}, (P3){px+3,y+0.5f,10}, (P3){px,y+0.5f,6}, 0);
    }
}

/* Story props on the stage and the landings. */
static void stage_props(const F3View *v)
{
    HoofParkSite b, m;
    hoof_park_site(HOOF_SITE_BANDSTAND, &b);
    hoof_park_site(HOOF_SITE_MARKET, &m);
    float x = b.door, front = b.front, back = b.back;
    if (cam_axis ? cam_y - back < NEAR || cam_y - front > 900 :
        fmaxf(fmaxf(depth_h(b.left, back), depth_h(b.right, back)), fmaxf(depth_h(b.left, front), depth_h(b.right, front))) < NEAR ||
        fminf(fminf(depth_h(b.left, back), depth_h(b.right, back)), fminf(depth_h(b.left, front), depth_h(b.right, front))) > 900)
        return;
    if (v->supplied) {
        /* Stacked clean linen on the shelter table, a folded teal hem. */
        material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,5), 16);
        box(x + 11, x + 35, back + 12, front - 3, 7, 16);
        material(F3T_PLASTER, M_OPAQUE, PAL_UI_CREAM, 12);
        for (int k = 0; k < 3; ++k) box(x + 12 + k, x + 34 - k, back + 13 + k, front - 4 - k, 16 + k * 3, 19 + k * 3);
        material(F3T_NONE, M_OPAQUE, RAMP(MINT,3), 16);
        box(x + 12, x + 34, front - 4.5f, front - 3.5f, 19, 21);
    }
    if (v->route_stage == HOOF_ROUTE_MAP) {
        /* The route map pinned to an easel at the stage edge. */
        material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,3), 16);
        box(x - 35, x - 33, front - 1, front + 1, 7, 34);
        box(x - 20, x - 18, front - 1, front + 1, 7, 34);
        material(F3T_PLASTER, M_OPAQUE, PAL_UI_CREAM, 12);
        box(x - 37, x - 16, front + 1, front + 2, 15, 34);
        material(F3T_NONE, M_OPAQUE, RAMP(MINT,2), 16);
        box(x - 32, x - 21, front + 2, front + 2.6f, 24, 26);
        box(x - 23, x - 21, front + 2, front + 2.6f, 20, 25);
    } else if (v->route_stage == HOOF_ROUTE_CHALK) {
        /* Three chalk arrows on the paving point east to the lab. */
        material(F3T_NONE, M_DECAL, PAL_UI_CREAM, 16);
        float up[3] = {0, 0, 1};
        for (int i = 0; i < 3; ++i) {
            float ax = x + 16 + i * 19, ay = front + 34, z = ground(ax, ay) + 0.6f;
            P3 head[3] = {{ax-6,ay,z}, {ax,ay-4,z}, {ax,ay+4,z}};
            P3 shaft[4] = {{ax,ay-1,z}, {ax+7,ay-1,z}, {ax+7,ay+1,z}, {ax,ay+1,z}};
            cur_alpha = 0.85f;
            poly(head, 3, up, 1); poly(shaft, 4, up, 1);
        }
        cur_alpha = 1;
    }
    if (v->call_stage >= HOOF_CALL_EN_ROUTE) {
        material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,2), 16);
        box(x + 34, x + 41, front, front + 2, 26, 35);
        material(F3T_GLASS, M_OPAQUE, RAMP(CANDY,7), 16);
        cur_emit = 1;
        box(x + 35, x + 40, front + 1, front + 3, 28, 33);
        cur_emit = 0;
        if (v->call_stage >= HOOF_CALL_ANSWERED) {
            material(F3T_WOOD, M_OPAQUE, RAMP(SKY,3), 16);
            box(x - 9, x + 7, front - 7, front - 1, 6, 16);
            material(F3T_WOOD, M_OPAQUE, RAMP(WOOD,3), 16);
            box(x - 4, x + 2, front - 6, front - 2, 16, 18);
        }
    }
    signal_post(m.right - 10, m.front + 25, v->call_stage, v->clock);
    signal_post(x - 55, front + 7, v->call_stage, v->clock);
}

static uint32_t mixhash(int x, int y)
{
    uint32_t h = (uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u;
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return h;
}

enum { TUFT_STEP = 30, MAX_TUFTS = 240 };
static void tuft(const F3View *v, int x, int y, unsigned *n)
{
    uint32_t h = mixhash(x, y);
    if ((h & 3u) < 2) return;
    float tx = x + (float)(h >> 8 & 15) * 1.6f, ty = y + (float)(h >> 12 & 15) * 1.6f;
    int c = (int)tx / CELL, r = (int)ty / CELL;
    if (c < 0 || r < 0 || c >= TW || r >= TH || tile[r][c] != '.') return;
    if (water_depth(tx, ty) > -14) return;
    if (fabsf(tx - v->x) < 12 && fabsf(ty - v->y) < 10) return;
    float s = 7 + (float)(h >> 16 & 7), z = ground(tx, ty);
    /* Fade the tips into the soil at the edge of the patch. */
    float reach = depth_h(tx, ty);
    if (reach > 235) {
        if (reach >= 270) return;
        s *= (270 - reach) / 35;
    }
    float sway = sinf((float)v->clock * 0.15f + tx * 0.05f) * 1.5f;
    float ax = rx[0] * s / 2, ay = rx[1] * s / 2, wx = rx[0] * sway, wy = rx[1] * sway;
    cur_tex = F3T_TUFT; cur_mode = M_CUTOUT;
    int lit = v->dusk ? 84 : 112 + (int)(h >> 20 & 15);
    WV p[4] = {{tx - ax, ty - ay, z - 0.5f, 0, 1, {{0}}}, {tx + ax, ty + ay, z - 0.5f, 1, 1, {{0}}},
               {tx + ax + wx, ty + ay + wy, z + s * 0.8f, 1, 0, {{0}}}, {tx - ax + wx, ty - ay + wy, z + s * 0.8f, 0, 0, {{0}}}};
    for (int i = 0; i < 4; ++i) dyn_light(p[i].c, lit * (v->dusk ? 100 : 108) / 128, lit, lit * (v->dusk ? 128 : 96) / 128, 128);
    emit_tri(&p[0], &p[1], &p[2]); emit_tri(&p[0], &p[2], &p[3]);
    ++*n;
}

/* Grass tufts near the lens: camera-facing cut-out cards on a jittered
 * lattice over the lawn, swaying a little with the field clock. */
static void grass_detail(const F3View *v)
{
    unsigned n = 0;
    if (cam_axis) {
        int y1 = (int)cam_y - 24, y0 = (int)cam_y - 300;
        for (int y = y1 - y1 % TUFT_STEP; y >= y0 && n < MAX_TUFTS; y -= TUFT_STEP) {
            float d = cam_y - y, half = d * (CX + 40) / FOCAL;
            for (int x = (int)(cam_x - half) / TUFT_STEP * TUFT_STEP; x <= cam_x + half * 0.7f && n < MAX_TUFTS; x += TUFT_STEP)
                tuft(v, x, y, &n);
        }
        return;
    }
    /* Turned: the same patch ahead of the lens (24 to 300 units, the
     * view's width), walked over the world lattice nearest rows first. */
    const float k = (CX + 40) / FOCAL;
    float lo_x = 1e9f, lo_y = 1e9f, hi_x = -1e9f, hi_y = -1e9f;
    for (int i = 0; i < 4; ++i) {
        float d = i < 2 ? 24 : 300, l = (i & 1) ? d * k * 0.7f : -d * k;
        float x = cam_x + fwd_x * d + rx[0] * l, y = cam_y + fwd_y * d + rx[1] * l;
        lo_x = fminf(lo_x, x); hi_x = fmaxf(hi_x, x); lo_y = fminf(lo_y, y); hi_y = fmaxf(hi_y, y);
    }
    for (int band = 0; band < 10 && n < MAX_TUFTS; ++band) {
        float d0 = 24 + band * 27.6f, d1 = d0 + 27.6f;
        for (int y = (int)floorf(lo_y / TUFT_STEP) * TUFT_STEP; y <= hi_y && n < MAX_TUFTS; y += TUFT_STEP)
            for (int x = (int)floorf(lo_x / TUFT_STEP) * TUFT_STEP; x <= hi_x && n < MAX_TUFTS; x += TUFT_STEP) {
                float d = depth_h((float)x, (float)y);
                if (d < d0 || d >= d1) continue;
                float l = (x - cam_x) * rx[0] + (y - cam_y) * rx[1];
                if (l < -d * k || l > d * k * 0.7f) continue;
                tuft(v, x, y, &n);
            }
    }
}

/* ---- Town life (town.h): live each frame -------------------------------- */
/* A soft puff (smoke, a cloud of breath) facing the lens. */
static void puff(float x, float y, float z, float r, int grey, int a)
{
    cur_tex = F3T_CLOUD; cur_mode = M_DECAL;
    float ax = rx[0] * r, ay = rx[1] * r;
    WV p[4] = {{x - ax, y - ay, z - r * 0.4f, 0, 1, {{0}}}, {x + ax, y + ay, z - r * 0.4f, 1, 1, {{0}}},
               {x + ax, y + ay, z + r * 0.4f, 1, 0, {{0}}}, {x - ax, y - ay, z + r * 0.4f, 0, 0, {{0}}}};
    for (int i = 0; i < 4; ++i) dyn_light(p[i].c, grey, grey, grey + 6, a);
    emit_tri(&p[0], &p[1], &p[2]); emit_tri(&p[0], &p[2], &p[3]);
}

static void life_box(float x0, float x1, float y0, float y1, float z0, float z1, int r, int g, int b)
{
    /* A small lit box (boats, posts): the top and the four sides. */
    cur_tex = F3T_NONE; cur_mode = M_OPAQUE;
    const float shade[5] = {1.0f, 0.82f, 0.7f, 0.9f, 0.6f};
    P3 c[8] = {{x0,y0,z0},{x1,y0,z0},{x1,y1,z0},{x0,y1,z0},{x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1}};
    static const uint8_t f[5][4] = {{4,5,6,7},{3,2,6,7},{0,1,5,4},{1,2,6,5},{0,3,7,4}};
    for (int k = 0; k < 5; ++k) {
        WV p[4];
        for (int j = 0; j < 4; ++j) {
            const P3 *q = &c[f[k][j]];
            p[j] = (WV){q->x, q->y, q->z, 0, 0, {{0}}};
            dyn_light(p[j].c, (int)(r * shade[k]), (int)(g * shade[k]), (int)(b * shade[k]), 128);
        }
        emit_tri(&p[0], &p[1], &p[2]); emit_tri(&p[0], &p[2], &p[3]);
    }
}

/* Is (x, y) roughly inside the lens's view (m units of slack)? A cheap
 * test for live town things: depth and the half width at that depth. */
static int near_view(float x, float y, float m)
{
    float d = depth_h(x, y), lat = (x - cam_x) * rx[0] + (y - cam_y) * rx[1];
    return d > -m && fabsf(lat) < d * (CX / FOCAL + 0.3f) + m;
}

/* The distant town: kit buildings of districts no slot holds now stand as
 * plain blocks with their wall colour and roof (a few triangles each, live
 * each frame, fogged with the rest), so the next district's roofs and the
 * clock tower show over the trees instead of an empty edge. */
static void town_far3d(void)
{
    int shown[HOOF_DISTRICTS];
    for (int d = 0; d < HOOF_DISTRICTS; ++d) shown[d] = d == HOOF_DISTRICT_PARK || town_district_shown(d);
    for (unsigned i = 0; i < hoof_town_kit_count(); ++i) {
        const HoofKit *k = hoof_town_kit(i);
        int ix0, ix1, iy0, iy1;
        hoof_kit_box(k, &ix0, &ix1, &iy0, &iy1);
        float x0 = ix0, x1 = ix1, y0 = iy0, y1 = iy1, cx = (x0 + x1) / 2, cy = (y0 + y1) / 2;
        int d = hoof_town_district((int)cx, (int)cy);
        if (d < 0 || shown[d]) continue;
        float dd = depth_h(cx, cy);
        if (dd < 400 || dd > FAR - 40 || !near_view(cx, cy, x1 - x0 + y1 - y0)) continue;
        float eave = hoof_kit_eave(k), top = eave + hoof_kit_rise(k), z0 = stand(cx, cy);
        const int wall = k->wall < sizeof kit3d_walls / sizeof kit3d_walls[0] ? k->wall : 0;
        material(F3T_NONE, M_OPAQUE, kit3d_walls[wall].front, 24);
        box(x0, x1, y0, y1, z0, z0 + eave);
        if (k->style == HOOF_KIT_TOWER) {
            material(F3T_NONE, M_OPAQUE, kit3d_roofs[k->roof % 3u], 24);
            P3 apex = {cx, cy, z0 + top};
            tri_auto((P3){x0,y1,z0+eave}, apex, (P3){x1,y1,z0+eave}, 1);
            tri_auto((P3){x1,y1,z0+eave}, apex, (P3){x1,y0,z0+eave}, 1);
            tri_auto((P3){x1,y0,z0+eave}, apex, (P3){x0,y0,z0+eave}, 1);
            tri_auto((P3){x0,y0,z0+eave}, apex, (P3){x0,y1,z0+eave}, 1);
        } else {
            gable_ends_x(x0, x1, y0, y1, z0 + eave, z0 + top);
            material(F3T_NONE, M_OPAQUE, kit3d_roofs[k->roof % 3u], 24);
            gable_x(x0, x1, y0, y1, z0 + eave, z0 + top, HOOF_KIT_EAVE);
        }
    }
}

/* Rounded corners (town.h's hoof_town_corners), live near the walker: a
 * quarter-round fan of the neighbouring ground's own material and light
 * just over the cell corner, so paths bend instead of turning on the cell
 * grid. No static triangles (the Dreamcast's district caps are full). */
#ifndef F3_CORNER_FAR
#ifdef F3_LITE_VERTS
#define F3_CORNER_FAR 560.0f   /* the SH4's frame: near corners only */
#else
#define F3_CORNER_FAR 900.0f
#endif
#endif
/* The whole town's corners, worked out once (the tile reads are the cost):
 * per cell the mask in the low four bits, the fill above them. */
static uint8_t corner_cells[HOOF_TOWN_H][HOOF_TOWN_W];
static void town_corner_table(void)
{
    static int ready;
    static const char fills[4] = {'.', '=', ':', ','};
    if (ready) return;
    ready = 1;
    for (int r = 0; r < HOOF_TOWN_H; ++r) for (int c = 0; c < HOOF_TOWN_W; ++c) {
        char fill = 0;
        unsigned mask = hoof_town_corners(c, r, &fill);
        int f = 0;
        while (f < 3 && fills[f] != fill) ++f;
        unsigned cell = mask ? mask | (unsigned)f << 4 : 0;
        /* Worn verges (town_life3d): bit 6 a verge, bit 7 on the north edge. */
        if (hoof_town_district(c * CELL, r * CELL) > HOOF_DISTRICT_PARK && hoof_town_tile(c, r) == '.') {
            char n = hoof_town_tile(c, r - 1), so = hoof_town_tile(c, r + 1);
            int up = n == '=' || n == ':', down = so == '=' || so == ':';
            if ((up || down) && !(hoof_town_hash(c * 5 + 1, r) & 1u)) cell |= 64u | (up ? 128u : 0u);
        }
        corner_cells[r][c] = (uint8_t)cell;
    }
}

static void town_corners3d(const F3View *v)
{
    static const char fills[4] = {'.', '=', ':', ','};
    int c0 = v->x / CELL - 8, r0 = v->y / CELL - 10;
    float up[3] = {0, 0, 1};
    town_corner_table();
    for (int r = r0; r < r0 + 15; ++r) for (int c = c0; c < c0 + 17; ++c) {
        if (r < 0 || c < 0 || r >= HOOF_TOWN_H || c >= HOOF_TOWN_W || !(corner_cells[r][c] & 15u)) continue;
        unsigned mask = corner_cells[r][c] & 15u;
        char fill = fills[(corner_cells[r][c] >> 4) & 3u];
        float cd = depth_h(c * CELL + CELL / 2, r * CELL + CELL / 2);
        if (cd > F3_CORNER_FAR || !near_view(c * CELL + CELL / 2, r * CELL + CELL / 2, CELL)) continue;
        int tex = town_tex(fill);
        material(tex, M_OPAQUE, tex == F3T_GRASS ? RAMP(BONE,7) : town_paint(fill), tex == F3T_GRASS ? 56 : 64);
        for (int k = 0; k < 4; ++k) {
            if (!(mask >> k & 1u)) continue;
            float cx = c * CELL + (k == 1 || k == 2 ? CELL : 0), cy = r * CELL + (k >= 2 ? CELL : 0);
            float sx = k == 1 || k == 2 ? -1 : 1, sy = k >= 2 ? -1 : 1, R = HOOF_CORNER_R;
            if (depth_h(cx, cy) < NEAR) continue;
            /* One height and one light a fillet (it is small and flat):
             * the corner's, shared by the arc. */
            static const float arc[4][2] = {{0, 1}, {0.5f, 0.8660254f}, {0.8660254f, 0.5f}, {1, 0}};
            WV p[5];
            float ox = cx + sx * R, oy = cy + sy * R, z = ground(cx, cy) + 0.6f;
            p[0] = vert(cx, cy, z, cx / uv_scale, cy / uv_scale, up, ground_ao(cx, cy) * tint_noise(cx, cy));
            for (int i = 0; i < 4; ++i) {   /* the arc in thirds (i = 0: A, 3: B) */
                float x = ox - sx * R * arc[i][0], y = oy - sy * R * arc[i][1];
                p[i + 1] = p[0];
                p[i + 1].x = x; p[i + 1].y = y; p[i + 1].u = x / uv_scale; p[i + 1].v = y / uv_scale;
            }
            for (int i = 1; i <= 3; ++i) {
                /* Face up whichever way the corner winds. */
                if (sx * sy > 0) emit_tri(&p[0], &p[i], &p[i + 1]);
                else emit_tri(&p[0], &p[i + 1], &p[i]);
            }
        }
    }
}

static void town_life3d(const F3View *v)
{
    int weather = hoof_life_weather(), m = hoof_life_minute();
    unsigned tick = hoof_life_tick;
    /* Chimney smoke from the houses (as the software field picks). */
    for (unsigned i = 0; i < hoof_town_kit_count(); ++i) {
        const HoofKit *k = hoof_town_kit(i);
        if (k->style != HOOF_KIT_HOUSE && k->style != HOOF_KIT_TERRACE) continue;
        int x0, x1, y0, y1;
        hoof_kit_box(k, &x0, &x1, &y0, &y1);
        uint32_t h = hoof_town_hash(k->col, k->row);
        int cool = m < 10 * 60 || m >= 17 * 60;
        if (!((cool || (h & 6u) == 0) && (h & 8u))) continue;
        float span = (float)(x1 - x0), cx = (h & 1) ? x0 + span / 5 : x1 - span / 5, cy = (y0 + y1) / 2.0f;
        if (k->style == HOOF_KIT_TERRACE) cx = (k->col + 1) * CELL;
        float top = hoof_kit_eave(k) + hoof_kit_rise(k) + 14;
        if (depth_h(cx, cy) < NEAR + 20 || depth_h(cx, cy) > 900) continue;
        float wind = weather == HOOF_WEATHER_WIND ? 1.4f : 0.45f;
        for (int p = 0; p < 4; ++p) {
            unsigned t = (tick + h % 64u + (unsigned)p * 18u) % 72u;
            float rise = t * 0.8f, r = 5 + t * 0.22f;
            puff(cx + rise * wind + hoof_life_sway((int)cx + p, (int)cy), cy, top + rise, r,
                 v->dusk ? 120 : 220 - (int)t, 100 - (int)t);
        }
    }
    /* Boats moored at the ferry landing and the slip, bobbing. */
    static const float boats[3][2] = {{17*CELL+16, 28*CELL+30}, {19*CELL+48, 27*CELL+40}, {5*CELL+44, 28*CELL+20}};
    for (int b = 0; b < 3; ++b) {
        float x = boats[b][0], y = boats[b][1], z = HOOF_LAKE_SURFACE + hoof_life_sway((int)x, (int)y) * 0.5f;
        if (depth_h(x, y) < NEAR + 10 || depth_h(x, y) > 900) continue;
        life_box(x - 22, x + 22, y - 9, y + 9, z - 2, z + 6, 150, 104, 70);
        life_box(x - 4, x + 4, y - 7, y + 7, z + 6, z + 8, 200, 190, 170);
    }
    /* The flag in Clock Square and the washing by the slip, in the wind. */
    {
        float x = 30*CELL+20, y = 5*CELL+30, sw = hoof_life_sway((int)x, (int)y);
        if (depth_h(x, y) > NEAR && depth_h(x, y) < 1000) {
            float g = stand(x, y);   /* on the terrain's hills */
            life_box(x - 1, x + 1, y - 1, y + 1, g, g + 96, 90, 96, 110);
            cur_tex = F3T_NONE; cur_mode = M_OPAQUE;
            WV f[4] = {{x+1,y,g+94,0,0,{{0}}}, {x+24+sw,y,g+92+sw/2,0,0,{{0}}}, {x+24+sw,y,g+80+sw/2,0,0,{{0}}}, {x+1,y,g+80,0,0,{{0}}}};
            for (int i = 0; i < 4; ++i) dyn_light(f[i].c, 230, 80, 90, 128);
            emit_tri(&f[0], &f[1], &f[2]); emit_tri(&f[0], &f[2], &f[3]);
            emit_tri(&f[0], &f[2], &f[1]); emit_tri(&f[0], &f[3], &f[2]);
        }
    }
    if (weather != HOOF_WEATHER_RAIN) {
        float y = 30*CELL+40, x0 = 1*CELL+40, x1 = 3*CELL+40;
        if (depth_h(x0, y) > NEAR && depth_h(x0, y) < 900) {
            float g = stand((x0 + x1) / 2, y);
            life_box(x0 - 1, x0 + 1, y - 1, y + 1, g, g + 40, 120, 86, 60);
            life_box(x1 - 1, x1 + 1, y - 1, y + 1, g, g + 40, 120, 86, 60);
            static const uint8_t cloth[5][3] = {{240,236,226}, {150,196,236}, {240,170,190}, {150,220,190}, {240,130,150}};
            cur_tex = F3T_NONE; cur_mode = M_OPAQUE;
            for (int i = 0; i < 5; ++i) {
                float cx = x0 + 10 + i * (x1 - x0 - 20) / 4, sw = hoof_life_sway((int)cx, (int)y + i * 16);
                float low = 24 + (i & 1) * 4;
                WV c[4] = {{cx-6,y,g+38,0,0,{{0}}}, {cx+6,y,g+38,0,0,{{0}}}, {cx+6+sw,y+1,g+low,0,0,{{0}}}, {cx-6+sw,y+1,g+low,0,0,{{0}}}};
                for (int j = 0; j < 4; ++j) dyn_light(c[j].c, cloth[i][0], cloth[i][1], cloth[i][2], 128);
                emit_tri(&c[0], &c[1], &c[2]); emit_tri(&c[0], &c[2], &c[3]);
                emit_tri(&c[0], &c[2], &c[1]); emit_tri(&c[0], &c[3], &c[2]);
            }
        }
    }
    /* The town's lamps light pools at dusk and at night. */
    if (v->dusk)
        for (unsigned i = 0; i < hoof_town_prop_count(); ++i) {
            const HoofProp *p = hoof_town_prop(i);
            if (p->kind != HOOF_PROP_LAMP || depth_h(p->x, p->y) < NEAR || depth_h(p->x, p->y) > 900) continue;
            light_pool(p->x, p->y + 6, 44, 80);
            if (lamp_shows(p->x, p->y)) billboard(F3T_GLOW, p->x, p->y + 1, 36, 20, 20, 1, 255, 190, 110, 80);
        }
    /* Worn verges where the town's grass meets paving (the software
     * field's cells and shapes): soft earth decals across the cell edge. */
    {
        int c0 = v->x / CELL - 7, r0 = v->y / CELL - 9;
        town_corner_table();
        for (int r = r0; r < r0 + 14; ++r) for (int c = c0; c < c0 + 15; ++c) {
            if (r < 0 || c < 0 || r >= HOOF_TOWN_H || c >= HOOF_TOWN_W || !(corner_cells[r][c] & 64u)) continue;
            int up = (corner_cells[r][c] >> 7) & 1u;
            uint32_t h = hoof_town_hash(c * 5 + 1, r);
            float len = 22 + (float)(h >> 8 & 15u), x = c * CELL + 8 + (float)(h >> 3 & 15u) + len / 2;
            float y = up ? r * CELL : (r + 1) * CELL;
            if (depth_h(x, y) < NEAR + 10 || depth_h(x, y) > 700) continue;
            cur_tex = F3T_BLOB; cur_mode = M_DECAL;
            WV q[4];
            decal_corners(q, x, y, len * 0.6f, 7, 0.9f);
            int earth = (h >> 14) & 1u;
            for (int i = 0; i < 4; ++i) dyn_light(q[i].c, earth ? 150 : 96, earth ? 118 : 140, earth ? 84 : 70, 90);
            emit_tri(&q[0], &q[1], &q[2]); emit_tri(&q[0], &q[2], &q[3]);
        }
    }
    if (weather == HOOF_WEATHER_RAIN) {
        /* Puddles on the town's paving near the walker, then the rain. */
        int c0 = v->x / CELL - 6, r0 = v->y / CELL - 8;
        for (int r = r0; r < r0 + 12; ++r) for (int c = c0; c < c0 + 13; ++c) {
            if (((c * 3 + r * 5) & 7) || hoof_town_district(c * CELL, r * CELL) <= HOOF_DISTRICT_PARK) continue;
            char t = hoof_town_tile(c, r);
            if (t != '=' && t != 'r' && t != ':') continue;
            uint32_t h = hoof_town_hash(r, c);
            float px = c * CELL + 14 + (float)(h & 31u), py = r * CELL + 18 + (float)((h >> 5) & 15u), w = 12 + (float)((h >> 9) & 7u);
            if (depth_h(px, py) < NEAR) continue;
            cur_tex = F3T_BLOB; cur_mode = M_WATER;
            WV q[4];
            decal_corners(q, px, py, w, w * 0.45f, 1.2f);
            for (int i = 0; i < 4; ++i) dyn_light(q[i].c, 120, 150, 200, 110);
            emit_tri(&q[0], &q[1], &q[2]); emit_tri(&q[0], &q[2], &q[3]);
        }
        cur_tex = F3T_NONE; cur_mode = M_DECAL;
        for (int i = 0; i < 70; ++i) {
            uint32_t h = (uint32_t)i * 2654435761u;
            float ox = (float)((int)(h >> 8 & 511u) - 256), oy = (float)((int)(h >> 17 & 511u) - 384);
            float x = v->x + ox, y = v->y + oy;
            float z = 180.0f - (float)((tick * 9u + (h >> 4)) % 180u);
            if (depth_h(x, y) < NEAR + 10) continue;
            float ax = rx[0] * 0.8f, ay = rx[1] * 0.8f;
            WV p[4] = {{x - ax, y - ay, z, 0, 0, {{0}}}, {x + ax, y + ay, z, 0, 0, {{0}}},
                       {x + ax + 2, y + ay, z + 22, 0, 0, {{0}}}, {x - ax + 2, y - ay, z + 22, 0, 0, {{0}}}};
            for (int k = 0; k < 4; ++k) dyn_light(p[k].c, 200, 214, 240, k < 2 ? 70 : 10);
            emit_tri(&p[0], &p[1], &p[2]); emit_tri(&p[0], &p[2], &p[3]);
        }
    }
}

/* Moving glints on the pond surfaces in daylight. */
static void water_glints(unsigned clock)
{
    for (unsigned p = 0; p < 3; ++p) {
        unsigned n = pond_n[p];
        if (!n) continue;
        for (int i = 0; i < 10; ++i) {
            uint32_t h = mixhash((int)p * 31 + i, 7);
            unsigned sidx = 1 + h % (n - 2 > 0 ? n - 2 : 1);
            const Section *s = &pond_sec[p][sidx];
            float t = (float)((h >> 8) % 100) / 100.0f;
            float x = s->l + 10 + (s->r - s->l - 20) * t, y = s->y;
            float phase = (float)((clock + (h >> 16)) % 48) / 48.0f;
            float a = phase < 0.5f ? phase * 2 : (1 - phase) * 2;
            if (depth_h(x, y) < NEAR + 20 || water_depth(x, y) < 8) continue;
            billboard(F3T_GLOW, x + phase * 6, y, -4.5f, 9, 4, 1, 255, 250, 220, (int)(a * 90));
        }
    }
}

/* Dusk bloom: halos round lit windows and light shafts under lanterns. */
static void dusk_bloom(void)
{
    for (unsigned i = 0; i < glow_count; ++i) {
        float x = glow_at[i][0], y = glow_at[i][1], z = glow_at[i][2], s = glow_at[i][3];
        if (depth_h(x, y) < NEAR + 10 || depth_h(x, y) > 800) continue;
        if (!lamp_shows(x, y)) continue;
        billboard(F3T_GLOW, x, y + 2, z - s / 2, s, s, 1, 255, 170, 90, 54);
    }
    cur_tex = F3T_NONE; cur_mode = M_ADD;
    for (int south = 0; south < 2; ++south)
        for (unsigned i = 0; i < hoof_park_lamp_count(south); ++i) {
            int x, y, bench;
            hoof_park_lamp(south, i, &x, &y, &bench);
            if (depth_h(x, y) < NEAR + 10 || depth_h(x, y) > 700 || !lamp_shows(x, y)) continue;
            /* A soft cone from the lantern glass to the paving. */
            for (int k = 0; k < 6; ++k) {
                float a0 = 6.2831853f * k / 6, a1 = 6.2831853f * (k + 1) / 6;
                WV top0 = {x + 4 * cosf(a0), y + 4 * sinf(a0), 40, 0, 0, {{0}}};
                WV top1 = {x + 4 * cosf(a1), y + 4 * sinf(a1), 40, 0, 0, {{0}}};
                WV bot0 = {x + 26 * cosf(a0), y + 18 * sinf(a0), 1, 0, 0, {{0}}};
                WV bot1 = {x + 26 * cosf(a1), y + 18 * sinf(a1), 1, 0, 0, {{0}}};
                dyn_light(top0.c, 255, 190, 110, 34); dyn_light(top1.c, 255, 190, 110, 34);
                dyn_light(bot0.c, 255, 170, 90, 0); dyn_light(bot1.c, 255, 170, 90, 0);
                emit_tri(&top0, &bot0, &bot1); emit_tri(&top0, &bot1, &top1);
            }
        }
}

static void lamps_at_dusk(void)
{
    for (int south = 0; south < 2; ++south)
        for (unsigned i = 0; i < hoof_park_lamp_count(south); ++i) {
            int x, y, bench;
            hoof_park_lamp(south, i, &x, &y, &bench);
            if (depth_h(x, y) < NEAR || depth_h(x, y) > 900) continue;
            light_pool(x, y, 44, 80);
            if (lamp_shows(x, y)) billboard(F3T_GLOW, x, y + 1, 36, 20, 20, 1, 255, 190, 110, 80);
        }
    int door = anchor[HOOF_PLACE_MARKET][0];
    float front = anchor[HOOF_PLACE_MARKET][1] - CELL/2;
    light_pool(door, front + 35, 56, 90);
    light_pool(HOOF_BANDSTAND_X + 29, HOOF_BANDSTAND_Y - 10, 50, 80);
    light_pool(anchor[HOOF_PLACE_HOME][0], anchor[HOOF_PLACE_HOME][1] - 6, 40, 70);
    light_pool(anchor[HOOF_PLACE_LAB][0], anchor[HOOF_PLACE_LAB][1] - 10, 40, 70);
}

/* The lens for this frame. yaw, tilt and zoom 0 (park_camera.h) are the
 * chase camera: 196 behind, 102 up, 64 right of the walker. An orbit
 * turns it about the walker; tilt raises it (to 55 degrees above the
 * walker, 1.15x as far) or lowers it (to 9 degrees, 0.7x as far, over
 * the shoulder); zoom scales the arm from 0.65x to 1.5x. The lens
 * pitches with the elevation, so the walker keeps its place on screen.
 * The lens stays 16 units over the ground under it. */
/* The mill and its reflection, for a turned lens: a box test. */
static int mill_in_view(void)
{
    Object box = {60, 240, 200, 330, 90, -60, O_BUILDING, 0, 0};
    if (box_min(&box, edge_w[4]) > -NEAR || box_min(&box, rd) > FAR) return 0;
    for (int k = 0; k < 4; ++k) if (box_min(&box, edge_w[k]) > 0) return 0;
    return 1;
}

static void camera(const F3View *v)
{
    float gz = (float)hoof_slice_ground(v->x, v->y);
    walker[0] = (float)v->x; walker[1] = (float)v->y; walker[2] = gz;
    cam_axis = !v->yaw && !v->tilt && !v->zoom;
    if (cam_axis) {
        cam_x = (float)(v->x + SHOULDER);
        cam_y = (float)(v->y + ARM);
        cam_z = gz + CAM_H;
        rx[0] = 1; rx[1] = 0; rx[2] = 0;
        ry[0] = 0; ry[1] = 0; ry[2] = -1;
        rd[0] = 0; rd[1] = -1; rd[2] = 0;
        fwd_x = 0; fwd_y = -1; arm_h = ARM;
        horizon_y = HY; view_turn = cloud_turn = 0;
        return;
    }
    const float PI = 3.14159265f;
    float t = (float)v->tilt / 256.0f, z = (float)v->zoom / 256.0f;
    float e0 = atan2f((float)CAM_H, (float)ARM), dist0 = sqrtf((float)(ARM * ARM + CAM_H * CAM_H));
    float elev = t >= 0 ? e0 + t * (55.0f * PI / 180 - e0) : e0 + t * (e0 - 9.0f * PI / 180);
    float dist = dist0 * (t >= 0 ? 1 + 0.15f * t : 1 + 0.3f * t) * (z >= 0 ? 1 + 0.5f * z : 1 + 0.35f * z);
    float yaw = (float)(v->yaw & 4095) * (2 * PI / 4096);
    if (yaw > PI) yaw -= 2 * PI;
    float sy = sinf(yaw), cy = cosf(yaw);
    fwd_x = sy; fwd_y = -cy;
    arm_h = dist * cosf(elev);
    cam_x = v->x - fwd_x * arm_h + cy * SHOULDER;
    cam_y = v->y - fwd_y * arm_h + sy * SHOULDER;
    cam_z = gz + dist * sinf(elev);
    float under = (float)hoof_slice_ground((int)cam_x, (int)cam_y) + 16;
    if (cam_z < under) cam_z = under;
    float pitch = elev - e0, sp = sinf(pitch), cp = cosf(pitch);
    rx[0] = cy; rx[1] = sy; rx[2] = 0;
    rd[0] = cp * sy; rd[1] = -cp * cy; rd[2] = -sp;
    ry[0] = -sp * sy; ry[1] = sp * cy; ry[2] = -cp;
    horizon_y = HY - FOCAL * tanf(pitch);
    view_turn = yaw * FOCAL;
    cloud_turn = yaw * (2.0f * F3_CLOUD_PERIOD / (2 * PI));
    camera_rows();
}

static Pool dyn_sorted;
static unsigned saved_objects;
static const F3View *frame_view;

void f3_field_prepare(const F3View *v, F3Stats *st)
{
    static F3Stats scratch;
    stats = st ? st : &scratch;
    memset(stats, 0, sizeof *stats);
    frame_view = v;
    dusk_now = v->dusk ? 1 : 0;
    daylight(dusk_now);
    f3_tex_evening(dusk_now);
    f3_field_stream(v->x, v->y, F3_STREAM_STEPS);
    camera(v);
    cull(v->x, v->y);
    saved_objects = object_count;
    /* Dynamic geometry: lit live, sorted into the same buckets. */
    pool = &dyn; dyn.n = 0;
    figures(v);
    /* The mill and its reflection fit this one box. Building all rim
     * segments for the opposite end of the park costs a full dynamic sort. */
    float mill_far = cam_y - 258;
    if (cam_axis ? mill_far > NEAR && cam_x - 190 <= mill_far * (CX/FOCAL) &&
                   100 - cam_x <= mill_far * ((F3_W-CX)/FOCAL) : mill_in_view())
        waterwheel(v->clock);
    pennant(v->clock);
    stage_props(v);
    grass_detail(v);
    town_life3d(v);
    town_far3d();
    town_corners3d(v);
    if (v->dusk) dusk_bloom();
    else water_glints(v->clock);
    if (v->dusk) lamps_at_dusk();
    pool = &world;
    sort_pool(&dyn, sort_v + world.n*3, sort_b + world.n, sort_o + world.n);
    dyn_sorted = (Pool){sort_v + world.n*3, sort_b + world.n, sort_o + world.n, dyn.n, dyn.n, {0}, NULL, NULL};
    memcpy(dyn_sorted.start, dyn.start, sizeof dyn_sorted.start);
    f3b_frame_begin(F3_VIEW_TOP, F3_VIEW_BOTTOM);
}

void f3_field_emit(unsigned passes)
{
    const Pool *d = &dyn_sorted;
    sky(frame_view, passes);
    if (passes & F3_PASS_OPAQUE) f3b_fog(fog_rgb);
    if ((passes & F3_PASS_OPAQUE) && (passes & F3_PASS_CUTOUT)) {
        draw_pool(&world, M_OPAQUE, M_CUTOUT);
        draw_slots(M_OPAQUE, M_CUTOUT);
        draw_pool(d, M_OPAQUE, M_CUTOUT);
    } else if (passes & (F3_PASS_OPAQUE | F3_PASS_CUTOUT)) {
        int m = (passes & F3_PASS_OPAQUE) ? M_OPAQUE : M_CUTOUT;
        draw_pool(&world, m, m);
        draw_slots(m, m);
        draw_pool(d, m, m);
    }
    if (passes & F3_PASS_BLEND) {
        draw_pool(&world, M_DECAL, M_DECAL);
        draw_slots(M_DECAL, M_DECAL);
        draw_pool(d, M_DECAL, M_DECAL);
        draw_pool(&world, M_WATER, M_ADD);
        draw_slots(M_WATER, M_ADD);
        draw_pool(d, M_WATER, M_ADD);
    }
}

void f3_field_finish(void)
{
    object_count = saved_objects;
    f3b_frame_end();
}

void f3_field_frame(const F3View *v, F3Stats *st)
{
    f3_field_prepare(v, st);
    f3_field_emit(F3_PASS_ALL);
    f3_field_finish();
}
#ifdef H3_DEBUG
#include <stdio.h>
int h3_dbg_tri = -1;
void h3_dbg_print(const WV *v) { printf("PICK %.0f,%.0f,%.1f %.0f,%.0f,%.1f %.0f,%.0f,%.1f\n", v[0].x,v[0].y,v[0].z,v[1].x,v[1].y,v[1].z,v[2].x,v[2].y,v[2].z); }
void h3_debug(void)
{
    for (unsigned i = 0; i < world.n; ++i) {
        WV *v = &world.v[i*3];
        if (v->x > 1000 && v->x < 1200 && v->y > 260 && v->y < 300)
            printf("b%d t%d o%u k%d  %.0f %.0f %.1f\n", world.bucket[i] / (F3T_COUNT+1), world.bucket[i] % (F3T_COUNT+1), world.obj[i], objects[world.obj[i]].kind, v->x, v->y, v->z);
    }
}
#endif

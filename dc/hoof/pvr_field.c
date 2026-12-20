/* Native Hoof field: the live shared scene produces perspective-correct
 * PVR vertices rather than an indexed texture. Matte and HUD stay in 2D. */
#include <dc/pvr.h>
#include <string.h>
#include "pvr_field.h"
#include "pvr_math.h"
#include "../../ps2/src/hoof3d/h3_field.h"
#include "../../ps2/src/hoof3d/h3_tex.h"
#include "park_view.h"

void hoof_park_prepare_soft(void);
void hoof_park_ps2_tick_soft(void);
void hoof_park_view_soft(int, int, const DoomoImage *, int, unsigned, unsigned,
                         int, int, const DoomoImage *, const ParkPlay *, int);

/* Native TA commands are 32 bytes; bound each list and leave space in
 * the TA vertex buffer for the ordinary field HUD and matte. */
typedef union { pvr_poly_hdr_t h; pvr_vertex_t v; } Cmd;
typedef char command_must_be_32_bytes[sizeof(Cmd) == 32 ? 1 : -1];
enum { OPAQUE, CUTOUT, OVERLAY, TOTAL_LISTS };
static Cmd op[32000] __attribute__((aligned(32)));
static Cmd pt[1500] __attribute__((aligned(32)));
static Cmd tr[5000] __attribute__((aligned(32)));
static struct List { Cmd *out; unsigned cap, used; } lists[TOTAL_LISTS] = {
    {op, sizeof op / sizeof *op, 0}, {pt, sizeof pt / sizeof *pt, 0},
    {tr, sizeof tr / sizeof *tr, 0}
};
static const pvr_list_t hw_list[TOTAL_LISTS] = {
    PVR_LIST_OP_POLY, PVR_LIST_PT_POLY, PVR_LIST_TR_POLY
};
typedef struct { unsigned tbp, w, h; pvr_ptr_t ptr; } Texture;
static Texture tex[H3T_COUNT];
static unsigned ntex, field_tick, list, prim, tint, fog, sky, count;
static int ready, pending, booting, load_failed, texture_wait, linear, clamp_uv, blend_add, no_z, cutout;
static Texture *bound;
static H3Vert first;
static uint16_t upload[128*128] __attribute__((aligned(32)));

static Texture *find_tex(unsigned tbp)
{
    for (unsigned i = 0; i < ntex; ++i) if (tex[i].tbp == tbp) return &tex[i];
    return NULL;
}

void h3_upload(unsigned tbp, unsigned w, unsigned h, const uint32_t *rgba)
{
    if (load_failed) return;
    Texture *t = find_tex(tbp);
    if (!t && booting && ntex < H3T_COUNT && w*h <= sizeof upload / sizeof *upload) {
        pvr_ptr_t ptr = pvr_mem_malloc(w*h*2);
        if (ptr) {
            t = &tex[ntex++];
            *t = (Texture){tbp, w, h, ptr};
        }
    }
    if (!t || t->w != w || t->h != h) { load_failed = 1; return; }
    /* Reused animated billboards share addresses across frames. Allow
     * PVR to finish reading the previous textures before overwriting. */
    if (!booting && !texture_wait) { pvr_wait_render_done(); texture_wait = 1; }
    for (unsigned i = 0; i < w*h; ++i) upload[i] = dc_hoof_argb4444(rgba[i]);
    pvr_txr_load_ex(upload, t->ptr, w, h, PVR_TXRLOAD_16BPP);
}

void dc_hoof_pvr_init(void)
{
    booting = 1;
    (void)h3_field_init(0, 0);
    booting = 0;
    if (load_failed || ntex != H3T_COUNT) {
        while (ntex) pvr_mem_free(tex[--ntex].ptr);
        return;
    }
    ready = 1;
}

void dc_hoof_pvr_reset(void) { pending = 0; }

int dc_hoof_pvr_submit(int hardware_list)
{
    if (!pending) return 0;
    for (unsigned i = 0; i < TOTAL_LISTS; ++i) {
        const struct List *b = &lists[i];
        if ((int)hw_list[i] == hardware_list && b->used) {
            return pvr_prim(b->out, b->used * sizeof(Cmd)) == 0;
        }
    }
    return 0;
}

static Cmd *reserve(H3Packet *p, unsigned n)
{
    struct List *b = &lists[list];
    if (p->overflow || n > b->cap - b->used) { p->overflow = 1; return NULL; }
    Cmd *out = b->out + b->used;
    b->used += n;
    p->used += n;
    return out;
}

void h3_ad(H3Packet *p, unsigned reg, uint64_t value)
{
    (void)p;
    switch (reg) {
    case H3_TEX0: bound = find_tex(value & 0x3fffu); break;
    case H3_TEX1: linear = value != 0; break;
    case H3_CLAMP: clamp_uv = value != 0; break;
    case H3_ALPHA: blend_add = ((value >> 2) & 3) == 2; break;
    case H3_ZBUF: no_z = (value >> 32) & 1; break;
    case H3_TEST: cutout = value & 1; break;
    case H3_FOGCOL:
        tint = (value & 255u) << 16 | (value & 0xff00u) | (value >> 16 & 255u);
        break;
    default: break; /* field planes and matte handle scissor; no GS dither */
    }
}

void h3_begin(H3Packet *p, unsigned mode)
{
    prim = mode & 7;
    fog = !!(mode & H3_FGE);
    if (!fog) ++sky;
    count = 0;
    list = (mode & H3_ABE) ? OVERLAY : cutout ? CUTOUT : OPAQUE;
    int textured = !!(mode & H3_TME);
    if (textured && !bound) { p->overflow = 1; return; }
    pvr_poly_cxt_t cx;
    if (textured) {
        pvr_poly_cxt_txr(&cx, hw_list[list], PVR_TXRFMT_ARGB4444 | PVR_TXRFMT_TWIDDLED,
            bound->w, bound->h, bound->ptr, linear ? PVR_FILTER_BILINEAR : PVR_FILTER_NONE);
    } else pvr_poly_cxt_col(&cx, hw_list[list]);
    cx.depth.comparison = PVR_DEPTHCMP_GEQUAL;
    /* The PVR header stores the disable bit, so zero writes depth. */
    cx.depth.write = no_z ? PVR_DEPTHWRITE_DISABLE : PVR_DEPTHWRITE_ENABLE;
    cx.gen.culling = PVR_CULLING_NONE;
    cx.gen.shading = true;
    cx.gen.fog_type = PVR_FOG_DISABLE;
    cx.gen.specular = fog;              /* interpolate the fog addend */
    cx.gen.alpha = list != OPAQUE;
    cx.txr.alpha = list == OPAQUE;      /* use texture alpha for PT and TR */
    cx.txr.env = list == OPAQUE ? PVR_TXRENV_MODULATE : PVR_TXRENV_MODULATEALPHA;
    cx.txr.uv_clamp = clamp_uv ? PVR_UVCLAMP_UV : PVR_UVCLAMP_NONE;
    cx.blend.src = list == OVERLAY ? PVR_BLEND_SRCALPHA : PVR_BLEND_ONE;
    cx.blend.dst = list == OVERLAY ? (blend_add ? PVR_BLEND_ONE : PVR_BLEND_INVSRCALPHA)
                                 : PVR_BLEND_ZERO;
    Cmd *c = reserve(p, 1);
    if (c) pvr_poly_compile(&c->h, &cx);
    if (!textured) bound = NULL;
}

static pvr_vertex_t vertex(const H3Vert *v, unsigned end)
{
    DcHoofPV a = dc_hoof_vertex(v, bound != NULL, fog, tint, sky);
    return (pvr_vertex_t){
        .flags = end ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX,
        .x = a.x, .y = a.y, .z = a.z, .u = a.u, .v = a.v,
        .argb = a.argb, .oargb = a.offset,
    };
}

static int clip_sprite_axis(float *a, float *b, float *ta, float *tb,
                            float low, float high)
{
    if (*b <= low || *a >= high || *b <= *a) return 0;
    float slope = (*tb - *ta) / (*b - *a);
    if (*a < low) { *ta += (low - *a) * slope; *a = low; }
    if (*b > high) { *tb += (high - *b) * slope; *b = high; }
    return 1;
}

void h3_vert(H3Packet *p, const H3Vert *v)
{
    if (prim == H3_SPRITE) {
        if (!count++) { first = *v; return; }
        count = 0;
        H3Vert last = *v;
        if (!clip_sprite_axis(&first.x, &last.x, &first.s, &last.s, 0, H3_W) ||
            !clip_sprite_axis(&first.y, &last.y, &first.t, &last.t, H3_VIEW_TOP, H3_VIEW_BOTTOM))
            return;
        H3Vert b = first, c = last;
        b.x = last.x; b.s = last.s;
        c.x = first.x; c.s = first.s;
        Cmd *q = reserve(p, 4);
        if (!q) return;
        q[0].v = vertex(&first, 0); q[1].v = vertex(&b, 0);
        q[2].v = vertex(&c, 0); q[3].v = vertex(&last, 1);
    } else {
        Cmd *q = reserve(p, 1);
        if (!q) return;
        q->v = vertex(v, count == 2);
        count = (count + 1) % 3;
    }
}

void hoof_park_prepare(void) { hoof_park_prepare_soft(); }
void hoof_park_ps2_tick(void) { ++field_tick; hoof_park_ps2_tick_soft(); }

void hoof_park_view(int x, int y, const DoomoImage *resident, int supplied,
                    unsigned route_stage, unsigned call_stage, int escorting, int facing,
                    const DoomoImage *housemate, const ParkPlay *play, int lift)
{
    if (ready && !load_failed) {
        H3Packet p = {0, 0};
        int dusk = call_stage == HOOF_CALL_EN_ROUTE || (play && play->mode == FIREFLIES);
        const H3View view = {x, y, lift, facing, dusk, escorting, supplied, route_stage,
            call_stage, field_tick, dusk ? hoof_park_evening_pose(resident) : resident,
            dusk ? hoof_park_evening_pose(housemate) : housemate, play};
        for (unsigned i = 0; i < TOTAL_LISTS; ++i) lists[i].used = 0;
        sky = 0; texture_wait = 0;
        h3_field_frame(&p, &view, NULL);
        if (!p.overflow && !load_failed) { pending = 1; return; }
    }
    pending = 0;
    hoof_park_view_soft(x, y, resident, supplied, route_stage, call_stage, escorting,
                        facing, housemate, play, lift);
}

/* Static faces wholly inside the field can use native UVs. The PVR does
 * perspective correction itself. Bypass the GS round trip and strip
 * shared diagonals so each corner is transformed only once per quad. */
#include "pvr_mesh.h"
static inline uint32_t modulate(uint32_t rgb, unsigned f)
{
    unsigned rb = ((rgb & 0xff00ff) * f + 0x800080);
    unsigned g = (rgb & 0xff00) * f + 0x8000;
    return (((rb + ((rb>>8) & 0xff00ff)) >> 8) & 0xff00ff) |
           (((g + (g>>8)) >> 8) & 0xff00);
}
static inline void mesh_vertex(pvr_vertex_t *out, const HoofMeshVertex *w, unsigned flag,
                               int dusk, float cx, float cy, float cz)
{
    float d = cy - w->y, q = 1.0f / d;
    const uint8_t *c = w->c[dusk];
    unsigned r=c[0], g=c[1], b=c[2];
    if (bound) { r=dc_hoof_double(r); g=dc_hoof_double(g); b=dc_hoof_double(b); }
    unsigned rgb = (r<<16) | (g<<8) | b, add = 0;
    if (d > 330.0f) {
        unsigned f = d >= 1400.0f ? 40u : (unsigned)(255.0f-(d-330.0f)*(215.0f/1070.0f));
        rgb = modulate(rgb, f);
        add = modulate(tint,255-f);
    }
    out->flags = flag;
    out->x = (2*HOOF_DC_X + 392.0f*(480.0f/H3_W)) + (w->x-cx)*(312.0f*480/H3_W)*q;
    out->y = (2*(HOOF_DC_Y+15) + (134.0f-H3_VIEW_TOP)*(218.0f/(H3_VIEW_BOTTOM-H3_VIEW_TOP))) +
             (cz-w->z)*(312.0f*218/(H3_VIEW_BOTTOM-H3_VIEW_TOP))*q;
    out->z = q; out->u = w->u; out->v = w->v;
    out->argb = (dc_hoof_double(c[3]) << 24) | rgb;
    out->oargb = add;
}

void dc_hoof_mesh_run(H3Packet *p, const HoofMeshVertex *v, const uint8_t *paired,
                      unsigned faces, int dusk, float cx, float cy, float cz)
{
    for (unsigned i=0; i<faces; ) {
        unsigned quad = paired[i];
        Cmd *cmd = reserve(p,3+quad);
        if (!cmd) return;
        /* BACD preserves the A-C diagonal of ABC + ACD. No face culling. */
        for (unsigned j=0;j<3+quad;++j) {
            unsigned k = !quad ? j : j<2 ? 1-j : j==2 ? 2 : 5;
            mesh_vertex(&cmd[j].v,&v[i*3+k],j==2+quad ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX,
                        dusk,cx,cy,cz);
        }
        i += 1+quad;
    }
}

#include <stdlib.h>
/* Hoof's Dreamcast PVR field on the host: the shared field3d world with the
 * Dreamcast's build options, through a backend that records what
 * dc/hoof/f3_pvr.c would send. For the twelve views of the PS2 preview it
 * checks every pass (opaque, punch-through, translucent) has work, every
 * vertex is finite and inside the 64-pixel guard band, and the frame fits
 * the TA vertex budget (f3_pvr.h) as 3-vertex strips. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "doomo/sprites.h"
#include "park_view.h"
#include "slice.h"
#include "field3d/f3.h"

static unsigned uploads, tex_w[F3T_COUNT], tex_h[F3T_COUNT];
static unsigned pass, states[8], tris[8], sprites, verts, fallback;
static int cur_mode = -1, cur_prim, sprite_half;

void f3b_upload(int tex, unsigned w, unsigned h, const uint32_t *rgba)
{
    assert(tex >= 0 && tex < F3T_COUNT && rgba && w >= 8 && h >= 8 && w <= 128 && h <= 128);
    assert(!(w & (w - 1)) && !(h & (h - 1)));
    assert(!tex_w[tex] || (tex_w[tex] == w && tex_h[tex] == h));
    tex_w[tex] = w; tex_h[tex] = h;
    ++uploads;
}
void f3b_frame_begin(int top, int bottom) { assert(top == F3_VIEW_TOP && bottom == F3_VIEW_BOTTOM); }
static int pass_of(int mode)
{
    return mode == F3M_OPAQUE || mode == F3M_SKY ? F3_PASS_OPAQUE :
           mode == F3M_CUTOUT ? F3_PASS_CUTOUT : F3_PASS_BLEND;
}
void f3b_state(const F3State *s)
{
    assert(s->mode < F3M_COUNT && s->tex <= F3T_NONE);
    assert(pass_of(s->mode) & pass);         /* a pass sends only its own lists */
    if (s->tex < F3T_COUNT) assert(tex_w[s->tex]);
    cur_mode = s->mode; cur_prim = s->prim; sprite_half = 0;
    ++states[s->mode];
}
static void check(const F3Vert *v)
{
    assert(cur_mode >= 0);
    assert(isfinite(v->x) && isfinite(v->y) && isfinite(v->u) && isfinite(v->v) && v->q > 0);
    assert(v->x >= -64.5f && v->x <= F3_W + 64.5f && v->y >= -64.5f && v->y <= F3_H + 64.5f);
    ++verts;
}
void f3b_tri(const F3Vert v[3])
{
    assert(cur_prim == F3_TRIS);
    check(&v[0]); check(&v[1]); check(&v[2]);
    ++tris[cur_mode];
}
void f3b_vert(const F3Vert *v)
{
    if (cur_mode >= F3M_SKY) { assert(isfinite(v->x) && isfinite(v->y)); ++verts; } else check(v);
    if (cur_prim == F3_SPRITES && (++sprite_half & 1) == 0) ++sprites;
}
void f3b_fog(const uint8_t rgb[3]) { (void)rgb; }
void f3b_frame_end(void) {}

/* park_view.c is built with its entry points renamed (Makefile): the real
 * prepare fills the scene accessors; the indexed field is never drawn. */
void real_park_prepare(void);
void hoof_park_prepare_soft(void) { real_park_prepare(); }
void hoof_park_view_soft(int x, int y, const DoomoImage *r, int s, unsigned rs, unsigned cs, int e, int f,
                         const DoomoImage *h, const ParkPlay *p, int l)
{
    (void)x; (void)y; (void)r; (void)s; (void)rs; (void)cs; (void)e; (void)f; (void)h; (void)p; (void)l;
    ++fallback;
}

int main(void)
{
    const DoomoImage *body = &doomo_art_frames[173];
    static const struct Scene { const char *name; int x, y, dusk, mode; } scenes[] = {
        {"home",224,905,0,FREE_WALK}, {"avenue",470,880,0,FREE_WALK}, {"bandstand",768,930,0,FREE_WALK},
        {"market",640,790,0,FREE_WALK}, {"lab",1240,905,0,FREE_WALK}, {"basin",1120,470,0,FREE_WALK},
        {"pond",168,404,0,FREE_WALK}, {"dusk",640,900,1,FREE_WALK}, {"slalom",1120,920,0,SLALOM},
        {"fireflies",610,292,1,FIREFLIES}, {"starfall",1120,510,0,STARFALL}, {"southpond",520,930,0,FREE_WALK},
        /* The town around the park (docs/sequel/OPEN_WORLD.md). */
        {"town-gate",1440,864,0,FREE_WALK}, {"high-street",2336,864,0,FREE_WALK},
        {"clock-square",2336,520,0,FREE_WALK}, {"footbridge",864,1600,0,FREE_WALK}, {"promenade",864,2016,1,FREE_WALK},
        {"ferry-lane",2400,2016,0,FREE_WALK}, {"st-cuddles",2592,1720,0,FREE_WALK}, {"farm-lane",3400,870,0,FREE_WALK}, {"survey-wood",59*64+32,25*64,0,FREE_WALK}, {"mill-bridge",36*64+32,44*64+32,0,FREE_WALK}, {"far-bank",62*64,50*64+32,0,FREE_WALK}
    };
    /* HOOF_SEED (hex): a save's landform (OPEN_WORLD.md 7.1). */
    if (getenv("HOOF_SEED")) {
        hoof_town_set_seed((uint32_t)strtoul(getenv("HOOF_SEED"), NULL, 16));
        printf("terrain seed=%08x hash=%08x\n", (unsigned)hoof_town_seed(), (unsigned)hoof_town_height_hash());
    }
    hoof_park_prepare();
    f3_field_init();
    assert(uploads == F3T_COUNT);
    printf("Hoof DC field host: %u static triangles (park %u, largest district %u) in %u objects\n",
           f3_field_static_triangles(), f3_field_base_triangles(), f3_field_slot_peak(), f3_field_objects());
    printf("district objects: most %u of %u\n", f3_field_slot_peak_objects(), f3_field_slot_object_cap());
    /* Nothing truncated: the park and every district fit their pools. */
    assert(f3_field_base_triangles() < f3_field_base_cap() && f3_field_slot_peak() < f3_field_slot_cap());
    f3_ready = 1;
    for (unsigned i = 0; i < sizeof scenes / sizeof *scenes; ++i) {
        const struct Scene *s = &scenes[i];
        ParkPlay p = {.mode = s->mode, .dash = 1, .dx = 8, .ticks = 12};
        for (int j = 0; j < 4; ++j) {
            int kind = s->mode == SLALOM ? GATE : s->mode == FIREFLIES ? FLY : STAR;
            p.targets[j] = (ParkTarget){s->x-99+66*j, s->y-85-60*j, 40+j*10, kind+(j&1), 1};
        }
        f3_view_pending = 0;
        hoof_park_view(s->x, s->y, body, 0, 0, s->dusk ? HOOF_CALL_EN_ROUTE : 0, 0, 0,
                       s->x < 400 && s->y > 800 ? body : NULL, s->mode == FREE_WALK ? NULL : &p, 0);
        assert(f3_view_pending);
        memset(states, 0, sizeof states); memset(tris, 0, sizeof tris);
        sprites = verts = 0;
        F3Stats st;
        f3_field_stream(s->x, s->y, -1);
        f3_field_prepare(&f3_last_view, &st);
        static const unsigned order[3] = {F3_PASS_OPAQUE, F3_PASS_CUTOUT, F3_PASS_BLEND};
        for (int k = 0; k < 3; ++k) { pass = order[k]; f3_field_emit(pass); }
        f3_field_finish();
        unsigned op = tris[F3M_OPAQUE] + tris[F3M_SKY], pt = tris[F3M_CUTOUT];
        unsigned tr = tris[F3M_DECAL] + tris[F3M_WATER] + tris[F3M_ADD];
        unsigned headers = 0;
        for (int m = 0; m < F3M_COUNT; ++m) headers += states[m];
        unsigned bytes = (op + pt + tr) * 96 + sprites * 128 + headers * 32;
        fflush(stdout);
        printf("%-10s opaque %5u cutout %4u blend %4u triangles, %2u sprites, %3u states, %6u TA bytes\n",
               s->name, op, pt, tr, sprites, headers, bytes);
        /* Town streets may show no leaf cards: only the park needs them. */
        int town = hoof_town_district(s->x, s->y) != HOOF_DISTRICT_PARK;
        assert(op > (town ? 300u : 1000u) && (town || pt > 4) && tr > 10 && sprites >= 2 && st.triangles == op + pt + tr);
        /* The field's share of the TA vertex buffer (f3_pvr.h): about 1.4 MB. */
        assert(bytes < 1400u * 1024u && st.triangles < 9000);
        /* No district merged objects (a full object range would). */
        assert(f3_field_slot_peak_objects() < f3_field_slot_object_cap() && f3_field_slot_peak() < f3_field_slot_cap());
    }
    assert(!fallback);
    puts("Hoof DC field host: 14 views, every pass, finite vertices in the guard band, within the TA budget");
    return 0;
}

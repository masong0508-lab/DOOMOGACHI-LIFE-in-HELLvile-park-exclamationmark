#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dc/pvr.h>
#include "doomo/sprites.h"
#include "park_view.h"
#include "slice.h"
#include "pvr_field.h"
#include "../../../ps2/src/hoof3d/h3_tex.h"

static unsigned fail_at = H3T_COUNT, allocated, released, uploaded, waits, fallback;
static unsigned opaque_quads, active_list, commands[5], listed[5], textured, fogged, additive;

pvr_ptr_t pvr_mem_malloc(size_t n) { return allocated < fail_at ? (++allocated, malloc(n)) : NULL; }
void pvr_mem_free(pvr_ptr_t p) { ++released; free(p); }
void pvr_wait_render_done(void) { ++waits; }
void pvr_txr_load_ex(const void *p, pvr_ptr_t q, uint32_t w, uint32_t h, uint32_t fmt)
{
    assert(w && h && fmt == PVR_TXRLOAD_16BPP);
    memcpy(q, p, (size_t)w*h*2);
    ++uploaded;
}
void pvr_poly_cxt_col(pvr_poly_cxt_t *cx, pvr_list_t list)
{
    memset(cx, 0, sizeof *cx);
    cx->list = list;
}
void pvr_poly_cxt_txr(pvr_poly_cxt_t *cx, pvr_list_t list, int fmt, int w, int h,
                     pvr_ptr_t ptr, int filter)
{
    pvr_poly_cxt_col(cx, list);
    assert(ptr && w && h && fmt == (PVR_TXRFMT_TWIDDLED | PVR_TXRFMT_ARGB4444));
    cx->txr.on = true;
    cx->txr.filter = filter;
}
void pvr_poly_compile(pvr_poly_hdr_t *h, const pvr_poly_cxt_t *cx)
{
    assert(cx->depth.comparison == PVR_DEPTHCMP_GEQUAL && cx->gen.shading);
    assert(cx->gen.alpha == (cx->list != PVR_LIST_OP_POLY));
    assert(cx->depth.write == (cx->list == PVR_LIST_TR_POLY));
    if (cx->list == PVR_LIST_PT_POLY)
        assert(cx->txr.on && !cx->txr.alpha && cx->txr.env == PVR_TXRENV_MODULATEALPHA);
    ++listed[cx->list];
    textured += cx->txr.on;
    additive += cx->list == PVR_LIST_TR_POLY && cx->blend.dst == PVR_BLEND_ONE;
    *h = (pvr_poly_hdr_t){{0x80840000, cx->list}};
}
int pvr_prim(const void *data, size_t len)
{
    assert((uintptr_t)data % 32 == 0 && len % 32 == 0);
    unsigned strip = 0;
    int header = 0;
    for (size_t i = 0; i < len; i += 32) {
        pvr_vertex_t v;
        memcpy(&v, (const unsigned char *)data+i, sizeof v);
        if (v.flags == 0x80840000) {
            unsigned list;
            memcpy(&list, (const unsigned char *)data+i+4, 4);
            assert(strip == 0 && list == active_list);
            header = 1;
        } else {
            assert(header && isfinite(v.x) && isfinite(v.y) && isfinite(v.u) && isfinite(v.v));
            assert(v.x >= 67 && v.x <= 573 && v.y >= 109.99f && v.y <= 328.01f && v.z > 0.0001f);
            assert(v.flags == PVR_CMD_VERTEX || v.flags == PVR_CMD_VERTEX_EOL);
            ++strip;
            fogged += v.oargb != 0;
            if (v.flags == PVR_CMD_VERTEX_EOL) {
                assert(strip == 3 || strip == 4);
                opaque_quads += strip == 4 && active_list == PVR_LIST_OP_POLY;
                strip = 0;
            }
        }
    }
    assert(!strip);
    commands[active_list] += len / 32;
    return 0;
}
void hoof_park_prepare_soft(void) {}
void hoof_park_ps2_tick_soft(void) {}
void hoof_park_view_soft(int x, int y, const DoomoImage *r, int supplies, unsigned route,
                         unsigned call, int esc, int f, const DoomoImage *h, const ParkPlay *p, int lift)
{
    (void)x; (void)y; (void)r; (void)supplies; (void)route; (void)call; (void)esc;
    (void)f; (void)h; (void)p; (void)lift;
    ++fallback;
}
static void send_lists(void)
{
    active_list = PVR_LIST_OP_POLY; dc_hoof_pvr_submit(active_list);
    active_list = PVR_LIST_PT_POLY; dc_hoof_pvr_submit(active_list);
    active_list = PVR_LIST_TR_POLY; dc_hoof_pvr_submit(active_list);
}

int main(int argc, char **argv)
{
    const DoomoImage *body = &doomo_art_frames[173];
    if (argc > 1) fail_at = strcmp(argv[1], "last") ? (unsigned)atoi(argv[1]) : H3T_COUNT - 1u;
    dc_hoof_pvr_init();
    assert(allocated == fail_at && uploaded == allocated);
    if (fail_at != H3T_COUNT) {
        assert(released == fail_at);
        hoof_park_view(224, 905, body, 0, 0, 0, 0, 0, NULL, NULL, 0);
        send_lists();
        assert(fallback == 1 && commands[PVR_LIST_OP_POLY] == 0);
        puts("PVR texture failure: allocation rolled back, indexed frame drawn");
        return 0;
    }
    static const struct Scene { const char *name; int x, y, dusk, mode; } scenes[] = {
        {"home",224,905,0,FREE_WALK}, {"avenue",470,880,0,FREE_WALK}, {"bandstand",768,930,0,FREE_WALK},
        {"market",640,790,0,FREE_WALK}, {"lab",1240,905,0,FREE_WALK}, {"basin",1120,470,0,FREE_WALK},
        {"pond",168,404,0,FREE_WALK}, {"dusk",640,900,1,FREE_WALK}, {"slalom",1120,920,0,SLALOM},
        {"fireflies",610,292,1,FIREFLIES}, {"starfall",1120,510,0,STARFALL}, {"southpond",520,930,0,FREE_WALK}
    };
    for (unsigned i = 0; i < sizeof scenes / sizeof *scenes; ++i) {
        const struct Scene *s = &scenes[i];
        ParkPlay p = {.mode = s->mode, .dash = 1, .dx = 8, .ticks = 12};
        for (int j = 0; j < 4; ++j) {
            int kind = s->mode == SLALOM ? GATE : s->mode == FIREFLIES ? FLY : STAR;
            p.targets[j] = (ParkTarget){s->x-99+66*j, s->y-85-60*j, 40+j*10, kind+(j&1), 1};
        }
        dc_hoof_pvr_reset();
        memset(commands, 0, sizeof commands);
        send_lists();
        assert(commands[PVR_LIST_OP_POLY] == 0);
        opaque_quads = textured = fogged = additive = 0;
        memset(listed, 0, sizeof listed);
        unsigned uploads_before = uploaded, waits_before = waits;
        hoof_park_view(s->x, s->y, body, 0, 0, s->dusk ? HOOF_CALL_EN_ROUTE : 0, 0, 0,
                       s->x < 400 && s->y > 800 ? body : NULL, s->mode == FREE_WALK ? NULL : &p, 0);
        send_lists();
        printf("%-10s OP=%u PT=%u TR=%u %u opaque quads\n", s->name,
               commands[PVR_LIST_OP_POLY], commands[PVR_LIST_PT_POLY], commands[PVR_LIST_TR_POLY], opaque_quads);
        assert(opaque_quads > 32);
        assert(!fallback && textured > 8 && fogged > 100 && additive > 0);
        assert(commands[PVR_LIST_OP_POLY] > 1000 && listed[PVR_LIST_OP_POLY] > 6);
        assert(commands[PVR_LIST_TR_POLY] > 20 && listed[PVR_LIST_TR_POLY] > 2);
        assert(commands[PVR_LIST_PT_POLY] > 4 && listed[PVR_LIST_PT_POLY] > 0);
        assert(waits - waits_before == (uploaded > uploads_before));
    }
    return 0;
}

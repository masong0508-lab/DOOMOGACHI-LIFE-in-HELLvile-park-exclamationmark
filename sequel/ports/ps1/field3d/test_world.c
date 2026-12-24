/* Host check of the PS1 3D field's world builder: the static world fits
 * its tables with room for a frame's moving pieces, every polygon points
 * at real vertices and a real skin, and each tour view stays inside the
 * per-frame budgets. VRAM calls are stubbed. Prints the counts per view. */
#include <stdio.h>
#include <stdlib.h>
#include "p3.h"
#include "../../../slice/slice.h"

uint16_t p3_res_clut;
P3View p3_last_view;
static unsigned cluts;
uint16_t p3_tex_tpage(int tex) { return (uint16_t)tex; }
uint16_t p3_make_cluts(const uint8_t c[16][3], const uint8_t e[16][3]) { (void)c; (void)e; return (uint16_t)cluts++; }
void p3_upload_resident(int s, const uint8_t *p) { (void)s; (void)p; }
void plat_rect(int x, int y, int w, int h, uint8_t c) { (void)x; (void)y; (void)w; (void)h; (void)c; }
void plat_checker(int x, int y, int w, int h, uint8_t c) { (void)x; (void)y; (void)w; (void)h; (void)c; }
void plat_text(int x, int y, const char *s, uint8_t c) { (void)x; (void)y; (void)s; (void)c; }
void plat_image(int x, int y, const DoomoImage *i, int s, int f, uint8_t l) { (void)x; (void)y; (void)i; (void)s; (void)f; (void)l; }
int plat_screen_w(void) { return 240; }
int plat_screen_h(void) { return 160; }
static void upload(int t, const P3Texture *x) { (void)t; (void)x; }
/* Core pieces the host link does not carry. */
uint32_t doomo_image_new_uid(void) { static uint32_t u = 0x02000000u; return ++u; }
const char *lang_tr(const char *s) { return s; }

int main(void)
{
    static P3TexWork tex;
    int bad = 0;
    p3_textures_build(&tex, upload);
    p3_world_build();
    printf("park and far ground: %u vertices, %u polygons, %u objects; %u skins (%u CLUT rows), %u colour pairs\n",
           p3_park_used(0), p3_park_used(1), p3_park_used(2), p3_skin_n, cluts, p3_col_n);
    if (p3_world_full) { printf("FAIL: park tables too full\n"); bad = 1; }
    if (cluts > 192) { printf("FAIL: CLUT rows exceed VRAM\n"); bad = 1; }
    for (unsigned i = 0; i < p3_poly_n; ++i) {
        const P3Poly *p = &p3_poly[i];
        for (int k = 0; k < 4; ++k) if (p->v[k] >= p3_vtx_n) { printf("FAIL: poly %u vertex\n", i); bad = 1; break; }
        if (p->skin >= p3_skin_n) { printf("FAIL: poly %u skin\n", i); bad = 1; }
    }
    static const struct { const char *name; int x, y, dusk; } views[] = {
        {"home", 224, 905, 0}, {"avenue", 470, 880, 0}, {"bandstand", 768, 930, 0},
        {"market", 640, 790, 0}, {"lab", 1240, 905, 0}, {"basin", 1120, 470, 0},
        {"pond", 168, 404, 0}, {"dusk", 640, 900, 1},
    };
    for (unsigned n = 0; n < sizeof views / sizeof views[0]; ++n) {
        P3View v = {views[n].x, views[n].y, 0, 0, views[n].dusk, 0, 0, 0, 0, 40, NULL, NULL, NULL, 0, 0, 0, 0};
        int cy = v.y + P3_ARM;
        p3_world_frame(&v, v.x + P3_SHOULDER, cy, hoof_slice_ground(v.x, v.y) + P3_CAM_H);
        unsigned verts = 0, polys = 0, objects = 0;
        for (unsigned q = 0; q < p3_vis_n; ++q) {
            const P3Object *o = &p3_obj[p3_vis[q]];
            int lod = o->coarse && cy - o->y1 > o->coarse * 8;
            verts += lod ? 4u : o->coarse ? o->vn - 4u : o->vn;
            polys += lod ? 1u : o->coarse ? o->pn - 1u : o->pn;
            ++objects;
        }
        printf("%-10s objects %4u vertices %5u candidate polygons %5u\n", views[n].name, objects, verts, polys);
        if (getenv("P3_KINDS")) {
            unsigned byk[16][2] = {{0}};
            for (unsigned q = 0; q < p3_vis_n; ++q) {
                const P3Object *o = &p3_obj[p3_vis[q]];
                int lod = o->coarse && cy - o->y1 > o->coarse * 8;
                unsigned pp = lod ? 1u : o->coarse ? o->pn - 1u : o->pn;
                byk[o->kind & 15][0] += pp; if (o->kind == O_GROUND) byk[o->layer][1] += pp;
            }
            for (int k = 0; k < 16; ++k) if (byk[k][0] || byk[k][1]) printf("   kind %2d: %4u polys (O_GROUND in layer %d: %u)\n", k, byk[k][0], k, byk[k][1]);
        }
        if (verts > 6000 || polys > 2600) { printf("FAIL: %s over the per-frame budget\n", views[n].name); bad = 1; }
    }
    /* The town: every district into a slot on flat ground and three
     * landforms; then a view in each district with its slots streamed. */
    static const uint32_t seeds[] = {0, 0x565e0810u, 0x4b90d777u, 0x00c0ffeeu};
    static const struct { const char *name; int x, y; } town[] = {
        {"high-street", 1700, 870}, {"clock-square", 2336, 480}, {"farm-lane", 3400, 870},
        {"promenade", 900, 2016}, {"ferry-lane", 2080, 2016}, {"survey-wood", 3808, 1600},
        {"riverside", 864, 2592}, {"mill-bridge", 2304, 2850}, {"far-bank", 3970, 3232},
    };
    for (unsigned k = 0; k < sizeof seeds / sizeof seeds[0]; ++k) {
        hoof_town_set_seed(seeds[k]);
        for (int d = 1; d < HOOF_DISTRICTS; ++d) { p3_town_build_now(d); if (getenv("P3_DEBUG")) printf("district %d: %u %u %u\n", d, p3_town_peak(0), p3_town_peak(1), p3_town_peak(2)); }
        for (unsigned n = 0; n < sizeof town / sizeof town[0]; ++n) {
            P3View v = {town[n].x, town[n].y, 0, 0, 0, 0, 0, 0, 0, 40, NULL, NULL, NULL, 0, 0, 0, 0};
            int cy = v.y + P3_ARM;
            for (int f = 0; f < 120; ++f)
                p3_world_frame(&v, v.x + P3_SHOULDER, cy, hoof_slice_ground(v.x, v.y) + P3_CAM_H);
            unsigned verts = 0, polys = 0, objects = 0;
            for (unsigned q = 0; q < p3_vis_n; ++q) {
                const P3Object *o = &p3_obj[p3_vis[q]];
                if (!o->pn) continue;
                int lod = o->coarse && cy - o->y1 > o->coarse * 8;
                verts += lod ? 4u : o->coarse ? o->vn - 4u : o->vn;
                polys += lod ? 1u : o->coarse ? o->pn - 1u : o->pn;
                ++objects;
            }
            if (!k || seeds[k] == 0x4b90d777u)
                printf("%08x %-12s objects %4u vertices %5u candidate polygons %5u\n", (unsigned)seeds[k], town[n].name, objects, verts, polys);
            if (verts > 6000 || polys > 2600) { printf("FAIL: %s over the per-frame budget\n", town[n].name); bad = 1; }
        }
    }
    {
        unsigned big = 0;
        for (unsigned i = 0; i < p3_obj_n; ++i) if (p3_obj[i].pn && p3_obj[i].vn > big) big = p3_obj[i].vn;
        printf("largest object: %u vertices (the GPU side's RAM_VERTS must hold it)\n", big);
        if (big > P3_RAM_VERTS) { printf("FAIL: an object over RAM_VERTS\n"); bad = 1; }
    }
    printf("town slots: at most %u of %u vertices, %u of %u polygons, %u of %u objects; %u colour pairs\n",
           p3_town_peak(0), (unsigned)P3_SLOT_V, p3_town_peak(1), (unsigned)P3_SLOT_P, p3_town_peak(2), (unsigned)P3_SLOT_O, p3_col_n);
    if (p3_town_full) { printf("FAIL: a town slot filled\n"); bad = 1; }
    if (p3_col_full) { printf("FAIL: the colour pairs filled\n"); bad = 1; }
    if (cluts > 192) { printf("FAIL: CLUT rows exceed VRAM\n"); bad = 1; }
    printf(bad ? "field3d world: FAILED\n" : "field3d world: ok\n");
    return bad;
}

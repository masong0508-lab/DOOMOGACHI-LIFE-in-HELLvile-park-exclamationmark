/* Host check of the PS1 3D field's world builder: the static world fits
 * its tables with room for a frame's moving pieces, every polygon points
 * at real vertices and a real skin, and each tour view stays inside the
 * per-frame budgets. VRAM calls are stubbed. Prints the counts per view. */
#include <stdio.h>
#include "p3.h"
#include "../../../slice/slice.h"

uint16_t p3_res_clut;
static unsigned cluts;
uint16_t p3_tex_tpage(int tex) { return (uint16_t)tex; }
uint16_t p3_make_cluts(const uint8_t c[16][3]) { (void)c; return (uint16_t)cluts++; }
void p3_upload_resident(int s, const uint8_t *p) { (void)s; (void)p; }
void plat_rect(int x, int y, int w, int h, uint8_t c) { (void)x; (void)y; (void)w; (void)h; (void)c; }
void plat_checker(int x, int y, int w, int h, uint8_t c) { (void)x; (void)y; (void)w; (void)h; (void)c; }
void plat_text(int x, int y, const char *s, uint8_t c) { (void)x; (void)y; (void)s; (void)c; }
void plat_image(int x, int y, const DoomoImage *i, int s, int f, uint8_t l) { (void)x; (void)y; (void)i; (void)s; (void)f; (void)l; }
int plat_screen_w(void) { return 240; }
int plat_screen_h(void) { return 160; }
static void upload(int t, const P3Texture *x) { (void)t; (void)x; }

int main(void)
{
    static P3Texture tex;
    int bad = 0;
    p3_textures_build(&tex, upload);
    p3_world_build();
    printf("static world: %u vertices, %u polygons, %u objects, %u skins (%u CLUT rows)\n",
           p3_vtx_n, p3_poly_n, p3_obj_n, p3_skin_n, cluts);
    if (p3_world_full) { printf("FAIL: world tables too full\n"); bad = 1; }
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
        P3View v = {views[n].x, views[n].y, 0, 0, views[n].dusk, 0, 0, 0, 0, 40, NULL, NULL, NULL, 0, 0, 0};
        int cy = v.y + P3_ARM;
        p3_world_frame(&v, v.x + P3_SHOULDER, cy, hoof_slice_ground(v.x, v.y) + P3_CAM_H);
        unsigned verts = 0, polys = 0, objects = 0;
        for (unsigned i = 0; i < p3_obj_n; ++i) {
            const P3Object *o = &p3_obj[i];
            if (o->hidden) continue;
            int lod = o->coarse && cy - o->y1 > 300;
            verts += lod ? 4u : o->coarse ? o->vn - 4u : o->vn;
            polys += lod ? 1u : o->coarse ? o->pn - 1u : o->pn;
            ++objects;
        }
        printf("%-10s objects %4u vertices %5u candidate polygons %5u\n", views[n].name, objects, verts, polys);
        if (verts > 6000 || polys > 2600) { printf("FAIL: %s over the per-frame budget\n", views[n].name); bad = 1; }
    }
    printf(bad ? "field3d world: FAILED\n" : "field3d world: ok\n");
    return bad;
}

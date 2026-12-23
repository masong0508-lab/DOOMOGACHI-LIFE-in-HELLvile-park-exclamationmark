/* saturn/src/view3d_jo.c - the game's first-person view (plat_view3d) on the Saturn's polygon chip, through Jo
 * Engine 2026.13's 3D pipeline (docs/SATURN.md S5). A Saturn feature: the other consoles' software raycaster
 * (core/native/raycast.c) draws every pixel on the CPU; here the VDP1 draws the walls, floors, ceilings, the sky and
 * the sprites as textured quads, and the CPU only lists them.
 *
 *   map      every open cell near the camera and in front of it gives a floor quad, a ceiling quad (not under open
 *            sky) and a wall quad for each side that faces a solid cell, a higher floor or a lower ceiling; walls are
 *            cut at multiples of 64 units, so a texture repeats every 64 units as in the raycaster
 *   sky      a cylinder of 8 quads far around the camera, each a 32-texel strip of the 256 x 96 sky (360 degrees)
 *   sprites  quads that face the camera, the image's own size and scale, feet on the ground
 *   colours  8-bit textures in the frame's own palette (VDP2 colour RAM), so a texel is the same colour as in 2D
 *   light    as the raycaster: a quad's level is its cell's light less one step per `div` units of distance
 *            (raycast.c fade()); the VDP1 can't shade a palette texel, so 4 more palettes in spare colour RAM hold the
 *            game's palette through the colormaps of levels 12, 9, 6 and 3, and a quad takes the nearest
 *   HUD      the 2D frame (NBG0) stays in front: the view's rectangle is left transparent (index 0) in it, the 3D shows
 *            through, and what the core draws over the view afterwards (weapon, messages) covers the 3D
 *
 * Textures go to the VDP1 VRAM as Jo sprites the first time they are seen (64 x 64 = 4 KB each); sprite images too,
 * up to a limit after which they are all dropped and uploaded again as needed. World (x, y, z up) maps to Jo's axes
 * (X right, Y down, Z ahead, left handed) as (x, -z, -y). Not yet: translucent sprites, the palette tints of
 * postfx.c on the light palettes, the third-person camera's own rules. */
#include <jo/jo.h>
#include "sat.h"
#include "native.h"
#include "doomo/map.h"
#include "doomo/textures.h"
#include "doomo/fixmath.h"
#include "doomo/doomo.h"
#include "doomo/palette.h"
#include "doomo/surface_light.h"

#define MAXQ      640                     /* quads a frame (VDP1 commands: Jo's table holds more)           */
#define BATCHQ    128                     /* quads a mesh draw: its points (4 each) under the slave CPU's 1024    */
#define VIEW_R    10                      /* cells around the camera                                         */
#define SKY_R     2400                    /* units: the sky cylinder's radius                               */
#define SKY_SEGS  8
#define TEX_MAX   96                      /* cached 64 x 64 textures (and sky strips)                        */
#define IMG_MAX   96                      /* cached sprite images                                            */

static jo_pos3D_fixed           pts[MAXQ * 4];
static jo_3d_polygon            polys[MAXQ];
static jo_3d_polygon_attribute  attrs[MAXQ];
static jo_3d_mesh               mesh = { { pts, 0, polys, 0, attrs } };
static int                      nq;

typedef struct Tex { const uint8_t *key; int sub; int id; jo_3d_polygon_attribute attr; } Tex;
static Tex      tex[TEX_MAX];
static int      ntex;
static Tex      img[IMG_MAX];
static int      nimg, img_first_id = -1;
static uint8_t  strip[32 * SKY_H];        /* one sky strip while it is uploaded */
static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static jo_camera cam;
static const uint8_t bank_level[5] = { 15, 12, 9, 6, 3 };
static int      bank_id[5];               /* jo palette ids: the frame's own, then the dimmed copies */
static int      light_div, cur_light;
static int      camx_, camy_;

static int bank_tab_ok;
static void make_banks(void)
{
    bank_tab_ok = 0;
    int b, k;
    bank_id[0] = sat_fb_palette_id();
    for (b = 1; b < 5; b++) {
        jo_palette p;
        jo_create_palette(&p);
        bank_id[b] = p.id;
        for (k = 1; k < 256; k++) p.data[k - 1] = doomo_palette[doomo_colormap[bank_level[b]][k]];
    }
}

/* the palette of light level l (0..15): the nearest of the 5 */
static int bank_of_slow(int l)
{
    int b, best = 0, bd = 99;
    for (b = 0; b < 5; b++) {
        int d = l - bank_level[b];
        if (d < 0) d = -d;
        if (d < bd) { bd = d; best = b; }
    }
    return bank_id[best];
}
static int bank_tab[16];                           /* bank_of_slow() of each light, once the banks exist */
static int bank_of(int l)
{
    if (!bank_tab_ok) {
        int k;
        for (k = 0; k < 16; k++) bank_tab[k] = bank_of_slow(k);
        bank_tab_ok = 1;
    }
    return bank_tab[l & 15];
}

/* the light of a quad centred at (x, y): its cell's light less a step per light_div units (raycast.c fade()) */
static int light_at_dist(int light, int x, int y)
{
    int dx = x - camx_, dy = y - camy_, d;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    d = dx > dy ? dx + dy / 2 : dy + dx / 2;
    return clampi(light - d / light_div, 1, 15);
}
static int      ready;
static uint32_t n_upload;

/* the attribute of a textured, 8-bit, palette polygon for sprite `id` (Jo's own setters on a one-quad mesh) */
static void make_attr(int id, jo_3d_polygon_attribute *out)
{
    static jo_pos3D_fixed p1[4];
    static jo_3d_polygon q1;
    static jo_3d_polygon_attribute a1;
    jo_3d_mesh one = { { p1, 4, &q1, 1, &a1 } };
    a1 = (jo_3d_polygon_attribute)JO_3D_ATTRIBUTE(JO_3D_DUAL_PLANE, JO_3D_SORT_CENTER, JO_3D_NO_TEXTURE, JO_COLOR_White,
                                                  JO_VDP1_NO_GOURAUD, JO_VDP1_COLOR_MODE_RGB, JO_VDP1_POLYGON,
                                                  JO_3D_NO_OPTION);
    jo_3d_set_mesh_polygon_texture(&one, id, 0);
    jo_3d_set_mesh_polygon_palette(&one, sat_fb_palette_id(), 0);
    a1.plane = JO_3D_DUAL_PLANE;
    *out = a1;
}

static int upload(const uint8_t *pix, int w, int h)
{
    jo_img_8bits im;
    int id;
    im.width = (unsigned short)w;
    im.height = (unsigned short)h;
    im.data = (unsigned char *)pix;
    id = jo_sprite_add_8bits_image(&im);
    n_upload++;
    return id;
}

/* a 64 x 64 texture frame (a virtual pointer: artcache.c decodes it), or one 32-texel strip of a sky frame */
static const Tex *texture(const uint8_t *frame, int sub)
{
    int i;
    const uint8_t *pix;
    if (!frame) return 0;
    for (i = 0; i < ntex; i++)
        if (tex[i].key == frame && tex[i].sub == sub) return &tex[i];
    if (ntex == TEX_MAX) return 0;
    if (img_first_id >= 0) {                   /* the textures come first in the VRAM: drop the sprite images */
        jo_sprite_free_from(img_first_id);
        nimg = 0;
        img_first_id = -1;
    }
    if (!(pix = sat_art_pix(frame))) return 0;
    if (sub < 0) {
        tex[ntex].id = upload(pix, DOOMO_TEX_SIZE, DOOMO_TEX_SIZE);
    } else {
        int y;
        for (y = 0; y < SKY_H; y++) memcpy(strip + y * 32, pix + y * SKY_W + sub * 32, 32);
        tex[ntex].id = upload(strip, 32, SKY_H);
    }
    if (tex[ntex].id < 0) return 0;
    tex[ntex].key = frame;
    tex[ntex].sub = sub;
    make_attr(tex[ntex].id, &tex[ntex].attr);
    return &tex[ntex++];
}

/* texture(texture_pixels(id, time), -1) for a texture id, worked out once a frame (a view lists about 600 quads from a
 * few textures; texture() searches its cache one by one) */
static const Tex *memo_t[256];
static uint16_t memo_at[256], memo_now;
static const Tex *tex_id(int id, uint16_t time)
{
    id &= 255;
    if (memo_at[id] != memo_now) {
        memo_t[id] = texture(texture_pixels(id, time), -1);
        memo_at[id] = memo_now;
    }
    return memo_t[id];
}

/* a sprite image (by its pixels' address); the images are uploaded after the textures and dropped together */
static const Tex *image(const DoomoImage *im)
{
    int i;
    const uint8_t *pix;
    if (!im || !im->pix || (im->w & 7) || !im->h) return 0;   /* (the VDP1 wants widths of 8 texels) */
    for (i = 0; i < nimg; i++)
        if (img[i].key == im->pix) return &img[i];
    if (nimg == IMG_MAX) {                                     /* drop them all; the next frames upload again */
        jo_sprite_free_from(img_first_id);
        nimg = 0;
        img_first_id = -1;
        return 0;
    }
    if (!(pix = sat_art_pix(im->pix))) return 0;
    img[nimg].id = upload(pix, im->w, im->h);
    if (img[nimg].id < 0) return 0;
    if (img_first_id < 0) img_first_id = img[nimg].id;
    img[nimg].key = im->pix;
    img[nimg].sub = 0;
    make_attr(img[nimg].id, &img[nimg].attr);
    return &img[nimg++];
}

/* one quad: world corners top-left, top-right, bottom-right, bottom-left as seen (x, y, z up; units) */
static void quad(const Tex *t, int x0, int y0, int z0, int x1, int y1, int z1, int x2, int y2, int z2,
                 int x3, int y3, int z3)
{
    jo_pos3D_fixed *p;
    if (!t || nq == MAXQ) return;
    p = &pts[nq * 4];
    p[0].x = jo_int2fixed(x0); p[0].y = jo_int2fixed(-z0); p[0].z = jo_int2fixed(-y0);
    p[1].x = jo_int2fixed(x1); p[1].y = jo_int2fixed(-z1); p[1].z = jo_int2fixed(-y1);
    p[2].x = jo_int2fixed(x2); p[2].y = jo_int2fixed(-z2); p[2].z = jo_int2fixed(-y2);
    p[3].x = jo_int2fixed(x3); p[3].y = jo_int2fixed(-z3); p[3].z = jo_int2fixed(-y3);
    polys[nq].vertices[0] = (unsigned short)(nq % BATCHQ * 4);       /* (in its batch's points) */
    polys[nq].vertices[1] = (unsigned short)(nq % BATCHQ * 4 + 1);
    polys[nq].vertices[2] = (unsigned short)(nq % BATCHQ * 4 + 2);
    polys[nq].vertices[3] = (unsigned short)(nq % BATCHQ * 4 + 3);
    polys[nq].normal.x = polys[nq].normal.y = polys[nq].normal.z = 0;
    attrs[nq] = t->attr;
    attrs[nq].color = (unsigned short)JO_MULT_BY_256(bank_of(light_at_dist(cur_light, (x0 + x2) / 2, (y0 + y2) / 2)));
    nq++;
}

/* a wall between heights lo..hi on the side from (ax, ay) to (bx, by) (left to right as seen), cut at multiples of 64 */
static void wall(const Tex *t, int ax, int ay, int bx, int by, int lo, int hi)
{
    while (hi > lo) {
        int cut = (hi - 1) & ~63;                 /* the texture's top row sits on a multiple of 64 (raycast.c) */
        if (cut < lo) cut = lo;
        quad(t, ax, ay, hi, bx, by, hi, bx, by, cut, ax, ay, cut);
        hi = cut;
    }
}


/* raycast.c's light_at() and roof_of() */
static int light_at3(const DoomoMap *M, const DoomoCell *c)
{
    return clampi(c->light ? c->light : M->ambient ? M->ambient : 12, 0, 15);
}

static int roof_of3(const DoomoMap *M, int cx, int cy)
{
    static const int8_t nb[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    int k, roof = 127;
    for (k = 0; k < 4; k++) {
        int nx = cx + nb[k][0], ny = cy + nb[k][1];
        const DoomoCell *o;
        if (nx < 0 || ny < 0 || nx >= M->w || ny >= M->h) continue;
        o = &M->cells[ny * M->w + nx];
        if (o->wall && o->ceil_h > o->floor_h && (roof == 127 || o->ceil_h > roof)) roof = o->ceil_h;
    }
    return roof;
}

static void view3d(const DoomoView3D *v);

/* quads q0 .. q1-1 (whole batches) through jo_3d_mesh_draw() (slave 0) or jo_3d_slave_mesh_draw() (slave 1) */
static void draw_batches(jo_3d_mesh *m, int q0, int q1, int slave)
{
    int k;
    for (k = q0; k < q1; k += BATCHQ) {
        int n = q1 - k < BATCHQ ? q1 - k : BATCHQ;
        m->data.points = &pts[k * 4];
        m->data.point_count = (unsigned int)n * 4;
        m->data.polygons = &polys[k];
        m->data.polygon_count = (unsigned int)n;
        m->data.attributes = &attrs[k];
        if (slave) jo_3d_slave_mesh_draw(m);
        else jo_3d_mesh_draw(m);
    }
}

/* the slave CPU's half (jo_core_exec_on_slave(); its cache is purged first: it reads the quads the master listed) */
static jo_3d_mesh slave_mesh;
static int slave_q0, slave_q1;
static void slave_draw(void) { draw_batches(&slave_mesh, slave_q0, slave_q1, 1); }

static unsigned scratch_epoch;

/* pts[] is filled again at each frame of the 3D view: between them, the town's second CPU keeps its tiles there
 * (views.c), dropped when the epoch moves */
void *sat_view3d_scratch(unsigned *bytes, unsigned *epoch)
{
    *bytes = sizeof pts;
    *epoch = scratch_epoch;
    return pts;
}

/* (a test build's checks borrow the buffer's start: the town's slave tiles start again) */
void sat_view3d_scratch_spoil(void) { scratch_epoch++; }

static int drawn;                                  /* the view drew in this frame (S2's picture checks skip it) */
int sat_view3d_drawn(void) { return drawn; }
void sat_view3d_new_frame(void) { drawn = 0; }

void plat_view3d(const DoomoView3D *v)
{
    sat_dl_hold(1);                                 /* (the draw list lives in pts[]: the view's own 2D calls go straight in) */
    drawn = 1;
    scratch_epoch++;
    SAT_PROF(PF_3D);
    view3d(v);
    SAT_PROF_END;
    sat_dl_hold(0);
}

static void view3d(const DoomoView3D *v)
{
    const DoomoMap *M = v->map;
    int vx = v->vx, vy = v->vy, vw = v->vw, vh = v->vh, cx, cy, ccx, ccy, r, k;
    int camx, camy, eye, plane, fov, deg, key = world_key_strength(M->ambient);
    fix16 dirx, diry;
    if (vx < 0) { vw += vx; vx = 0; }
    if (vy < 0) { vh += vy; vy = 0; }
    if (vx + vw > nat_w) vw = nat_w - vx;
    if (vy + vh > nat_h) vh = nat_h - vy;
    if (vw <= 0 || vh <= 0) return;
    plat_rect(vx, vy, vw, vh, 0);                 /* transparent in the 2D frame: the 3D shows through */
    if (!M) return;
    if (!ready) {
        jo_3d_camera_init(&cam);
        make_banks();
        ready = 1;
    }
    {
        int vd = v->view_dist;
        light_div = vd >= 4 && vd <= 32 ? vd * 4 : 128;
    }
    /* the window, its centre and the field of view of the raycaster (OPT_FOV: tan of half the angle) */
    fov = opt_get(OPT_FOV);
    plane = fov == 0 ? 36000 : fov == 2 ? 52000 : 43250;
    deg = (int)((int32_t)(unsigned short)jo_atan2_angle((jo_fixed)((int64_t)plane * 320 / vw), JO_FIXED_1) * 720 / 65536);
    jo_3d_perspective_angle(clampi(deg, 30, 150));
    jo_3d_window(vx, vy, vx + vw - 1, vy + vh - 1, 0x7FFF, vx + vw / 2, vy + vh / 2);
    jo_3d_window_clip(true);

    dirx = fx_cos(v->angle);
    diry = fx_sin(v->angle);
    camx = v->x >> 16;
    camy = v->y >> 16;
    camx_ = camx;
    camy_ = camy;
    eye = (v->z >> 16) + v->bob;
    cam.viewpoint[0] = v->x;
    cam.viewpoint[1] = -((jo_fixed)eye << 16);
    cam.viewpoint[2] = -v->y;
    cam.target[0] = v->x + dirx * 256;
    cam.target[1] = cam.viewpoint[1] - (jo_fixed)((int64_t)v->pitch * 84 * 65536 / 100);
    cam.target[2] = -v->y - diry * 256;
    cam.z_angle = 0;
    jo_3d_camera_look_at(&cam);
    if (++memo_now == 0) { memset(memo_at, 0, sizeof memo_at); memo_now = 1; }

    /* the sky: 8 strips on a cylinder (360 degrees = 256 texels), never dimmed */
    cur_light = 15;
    light_div = 0x7fffffff;
    {
        const uint8_t *sky = sky_pixels(M->sky, v->time);
        for (k = 0; k < SKY_SEGS; k++) {
            int a0 = k * DOOMO_ANG_FULL / SKY_SEGS, a1 = (k + 1) * DOOMO_ANG_FULL / SKY_SEGS;
            int x0 = camx + (int)(((int64_t)fx_cos(a0) * SKY_R) >> 16), y0 = camy + (int)(((int64_t)fx_sin(a0) * SKY_R) >> 16);
            int x1 = camx + (int)(((int64_t)fx_cos(a1) * SKY_R) >> 16), y1 = camy + (int)(((int64_t)fx_sin(a1) * SKY_R) >> 16);
            quad(texture(sky, k), x0, y0, eye + 1200, x1, y1, eye + 1200, x1, y1, eye - 300, x0, y0, eye - 300);
        }
    }

    {
        int vd = v->view_dist;
        light_div = vd >= 4 && vd <= 32 ? vd * 4 : 128;
    }
    /* the map: open cells within VIEW_R, in front of the camera */
    ccx = camx / DOOMO_CELL_UNITS;
    ccy = camy / DOOMO_CELL_UNITS;
    r = v->view_dist >= 4 && v->view_dist < VIEW_R ? v->view_dist : VIEW_R;
    for (cy = ccy - r; cy <= ccy + r; cy++) {
        for (cx = ccx - r; cx <= ccx + r; cx++) {
            const DoomoCell *c;
            int x0 = cx * DOOMO_CELL_UNITS, y0 = cy * DOOMO_CELL_UNITS, x1 = x0 + DOOMO_CELL_UNITS, y1 = y0 + DOOMO_CELL_UNITS;
            int fz, czv, sky, s, base;
            int64_t ahead;
            if (cx < 0 || cy < 0 || cx >= M->w || cy >= M->h) continue;
            c = map_cell(M, cx, cy);
            if (c->wall) continue;
            /* behind the camera (with a cell of slack for the corners) */
            ahead = (int64_t)(x0 + 32 - camx) * dirx + (int64_t)(y0 + 32 - camy) * diry;
            if (ahead < -(int64_t)DOOMO_CELL_UNITS * 65536) continue;
            cur_light = light_at3(M, c);
            fz = map_floor_z(M, cx, cy);
            czv = map_ceil_z(M, cx, cy);
            sky = c->ceil_tex == DOOMO_TEX_SKY;
            if (c->floor_tex && eye > fz)               /* faces seen from behind are left out (the VDP1 draws both sides) */
                quad(tex_id(c->floor_tex, v->time), x0, y0, fz, x1, y0, fz, x1, y1, fz,
                     x0, y1, fz);
            if (!sky && c->ceil_tex && eye < czv)
                quad(tex_id(c->ceil_tex, v->time), x0, y0, czv, x1, y0, czv, x1, y1, czv,
                     x0, y1, czv);
            /* the four sides: east, south, west, north (left and right as seen from inside this cell), as
             * raycast.c draws a boundary met from this cell: the light is this cell's with the northwest key
             * (east and south faces lighter, west and north darker), risers and lintels a step darker */
            base = light_at3(M, c);
            for (s = 0; s < 4; s++) {
                static const int8_t dx[4] = { 1, 0, -1, 0 }, dy[4] = { 0, 1, 0, -1 };
                int nx = cx + dx[s], ny = cy + dy[s], ax, ay, bx, by;
                const DoomoCell *n = map_cell_safe(M, nx, ny);
                int lit = base + (s == 0 ? key : s == 1 ? key - 1 : s == 2 ? -key : -key - 1);
                if (s == 0 ? camx >= x1 : s == 1 ? camy >= y1 : s == 2 ? camx <= x0 : camy <= y0)
                    continue;                                  /* the camera is behind this side */
                switch (s) {
                case 0:  ax = x1; ay = y0; bx = x1; by = y1; break;
                case 1:  ax = x1; ay = y1; bx = x0; by = y1; break;
                case 2:  ax = x0; ay = y1; bx = x0; by = y0; break;
                default: ax = x0; ay = y0; bx = x1; by = y0; break;
                }
                if (n->wall) {
                    int top = czv;
                    if (sky)                                   /* under the sky: the wall's own top, or 256 up */
                        top = nx >= 0 && ny >= 0 && nx < M->w && ny < M->h && n->ceil_h > n->floor_h
                                  ? map_ceil_z(M, nx, ny) : fz + 256;
                    cur_light = lit;
                    wall(tex_id(n->wall, v->time), ax, ay, bx, by, fz, top);
                } else {
                    int nfz = map_floor_z(M, nx, ny), ncz = map_ceil_z(M, nx, ny);
                    int nsky = n->ceil_tex == DOOMO_TEX_SKY;
                    cur_light = lit - 1;
                    if (nfz > fz)                              /* a step up: its riser, in the next floor */
                        wall(tex_id(n->floor_tex ? n->floor_tex : 1, v->time),
                             ax, ay, bx, by, fz, nfz);
                    if (!nsky && n->ceil_tex && (sky || ncz < czv)) {   /* a lower ceiling: its lintel, in its ceiling */
                        int ltop = czv;
                        if (sky) {                             /* a roofed cell seen from under the sky */
                            int roof = roof_of3(M, nx, ny);
                            ltop = roof != 127 ? roof * DOOMO_HEIGHT_STEP : fz + 256;
                            if (ltop < ncz) ltop = ncz;
                        }
                        wall(tex_id(n->ceil_tex, v->time), ax, ay, bx, by, ncz, ltop);
                    }
                }
            }
            cur_light = base;
        }
    }

    /* the sprites: quads facing the camera, feet on the ground (scale 8.8: 256 = a texel a unit) */
    for (k = 0; k < (v->sprites ? v->sprite_count : 0); k++) {
        const DoomoBillboard *b = &v->sprites[k];
        const DoomoImage *im = b->img;
        int bx, by, bz, w, h, rx, ry;
        if (!im || !im->w || !im->h) continue;
        bx = b->x >> 16;
        by = b->y >> 16;
        bz = b->z >> 16;
        if ((int64_t)(bx - camx) * dirx + (int64_t)(by - camy) * diry < 8 * 65536) continue;   /* behind */
        w = (im->w * (b->scale ? b->scale : 256)) >> 8;
        h = (im->h * (b->scale ? b->scale : 256)) >> 8;
        rx = (int)(((int64_t)-diry * w / 2) >> 16);      /* the camera's right, half the width */
        ry = (int)(((int64_t)dirx * w / 2) >> 16);
        if (b->flags & BB_FLIPX) { rx = -rx; ry = -ry; }
        if (b->flags & BB_FULLBRIGHT) {
            cur_light = 15;
        } else {
            int scx = bx / DOOMO_CELL_UNITS, scy = by / DOOMO_CELL_UNITS;
            const DoomoCell *sc = map_cell_safe(M, scx, scy);
            cur_light = clampi((sc->light ? sc->light : (M->ambient ? M->ambient : 12)) + b->light, 0, 15);
        }
        quad(image(im), bx - rx, by - ry, bz + h, bx + rx, by + ry, bz + h, bx + rx, by + ry, bz, bx - rx, by - ry, bz);
    }

    /* In batches: Jo Engine transforms at most 2040 points a mesh on the master CPU and 1024 on the slave (the Plushie
     * Factory's view had 525 quads, 2100 points, and stopped on Jo Engine's error screen). It sorts the polygons of the
     * whole frame together, so the batches draw in the same order as one mesh, and the slave CPU transforms the last
     * half of them while the master transforms the first half (the textures are all in the VDP1's VRAM by now). */
    SAT_PROF(PF_JO3D);
    {
        int nb = (nq + BATCHQ - 1) / BATCHQ, mb = nb > 1 ? (nb + 1) / 2 : nb;
        slave_q0 = mb * BATCHQ < nq ? mb * BATCHQ : nq;
        slave_q1 = nq;
        if (slave_q0 < slave_q1) {
            jo_3d_slave_begin();
            jo_core_exec_on_slave(slave_draw);
        }
        draw_batches(&mesh, 0, slave_q0, 0);
        if (slave_q0 < slave_q1) {
            jo_core_wait_for_slave();
            jo_3d_slave_end();
        }
    }
    SAT_PROF_END;
    nq = 0;
}

uint32_t sat_view3d_uploads(void) { return n_upload; }

/* The original game's PS2 polygon town. The EE draws perspective-correct
 * textured surfaces and per-pixel sprite occlusion into the indexed scene;
 * the shared game draws the HUD and effects over the town before the GS
 * presents the completed scene. World coordinates are in 64-unit cells. */
#include <string.h>
#include "frame_ref.h"
#include "doomo/ow_contact.h"
#include "doomo/ow_roof.h"
#include "doomo/surface_light.h"
#include "doomo/town_camera.h"
#include "town_diagnostics.h"

#define CELL DOOMO_CELL_UNITS
#define CP 0.5298036f
#define SP 0.8481203f
#define NEAR_Z 16.0f
#define Z_SCALE (65530.0f * NEAR_Z)

typedef struct CameraPoint {
    float x, y, depth;
} CameraPoint;
typedef struct ScreenPoint {
    float x, y;
} ScreenPoint;
typedef enum Plane { GROUND, SOUTH, SIDE, SLOPE } Plane;
typedef struct Surface {
    Plane plane;
    int coordinate, top, level, shadow;
    unsigned contact;
    const uint8_t *texture;
    uint8_t average;
    float a, kx, ky;        /* SLOPE: the roof plane z = a + kx x + ky y */
} Surface;

static struct {
    const DoomoOverworldView *view;
    float ex, ey, ez, cx, cy, focal, inv_focal;
    int left, top, right, bottom, day;
    float ray_y[PS2_GAME_H], ray_z[PS2_GAME_H];
} camera;

/* Reversed depth. Transparent texels and contact shadows leave it intact. */
static uint16_t depth_buffer[PS2_GAME_W * PS2_GAME_H];
static float edge_a[PS2_GAME_W], edge_b[PS2_GAME_W];
static uint8_t tinted_colour[16][256];
static const uint8_t (*colour)[256];
static const uint8_t *materials[256];
static const DoomoCell sea = {0, TEX_WATER, DOOMO_TEX_SKY, -2, 0, 12, CELL_WATER, 0};

#ifdef PS2_TOWN_TEST
static Ps2TownDiagnostics stats;
const Ps2TownDiagnostics *ps2_town_diagnostics(void)
{
    return &stats;
}
#define COUNT(field) (++stats.field)
#else
#define COUNT(field) ((void)0)
#endif

static const DoomoCell *town_cell(int x, int y)
{
    const DoomoMap *m = camera.view->map;
    return (unsigned)x < m->w && (unsigned)y < m->h ? &m->cells[y * m->w + x] : &sea;
}

static int floor_z(const DoomoCell *c, int x, int y)
{
    return c->flags & CELL_LIFT ? map_floor_z(camera.view->map, x, y) : c->floor_h * DOOMO_HEIGHT_STEP;
}

static int roof_z(const DoomoCell *c)
{
    if (c->ceil_h > c->floor_h) return c->ceil_h * DOOMO_HEIGHT_STEP;
    int rise = c->wall == TEX_TREE                                     ? 56
               : (c->wall == TEX_HEDGE || c->wall == TEX_PICKET_FENCE) ? 24
                                                                       : 48;
    return c->floor_h * DOOMO_HEIGHT_STEP + rise;
}

static int roof_material(const DoomoCell *c)
{
    if (c->floor_tex) return c->floor_tex;
    switch (c->wall) {
    case TEX_SHOP_FRONT:
    case TEX_CAFE_FRONT:
    case TEX_APARTMENT_FRONT:
    case TEX_WORKSHOP_FRONT:
    case TEX_VAPE_SHOP_FRONT:
    case TEX_CHURCH_WALL:
    case TEX_PASTEL_BRICK:
    case TEX_WOOD_WALL:
        return TEX_ROOF_TILES;
    default:
        return c->wall;
    }
}

static TownHeightRange height_range(const DoomoMap *m)
{
    static const DoomoMap *last;
    static const DoomoMapDef *def;
    static int w, h, next;
    static uint16_t tick;
    static TownHeightRange z;
    if (m != last || m->def != def || m->w != w || m->h != h || m->time < tick) {
        last = m;
        def = m->def;
        w = m->w;
        h = m->h;
        next = 0;
        z = (TownHeightRange){-2 * DOOMO_HEIGHT_STEP, 0};
        for (int i = 0; i < w * h; ++i)
            town_include_cell(&z, &m->cells[i]);
    } else {
        for (int x = 0; x < w; ++x)
            town_include_cell(&z, &m->cells[next * w + x]);
        if (++next == h) next = 0;
    }
    tick = m->time;
    return z;
}

static void palette_for_view(const DoomoOverworldView *v)
{
    /* Daylight without a colour wash can use the original shade table. The
     * blended table depends only on these three table pointers. */
    static const uint8_t (*previous_light)[256];
    static const uint8_t *previous_night, *previous_tint;
    int daylight = DOOMO_CLAMP(v->daylight, 0, 15);
    int night = daylight < 8 ? (8 - daylight) * 2 : 0;
    int tint = v->tint < TINT_COUNT ? v->tint : TINT_NONE;
    int amount = tint ? DOOMO_CLAMP(v->tint_level, 0, 16) : 0;
    const uint8_t *nm = palette_tint_blend(TINT_NIGHT, night);
    const uint8_t *tm = palette_tint_blend(tint, amount);
    camera.day = 5 + daylight * 10 / 15;
    if (!night && !amount) {
        colour = doomo_colormap;
        return;
    }
    colour = tinted_colour;
    if (previous_light == doomo_colormap && previous_night == nm && previous_tint == tm) return;
    previous_light = doomo_colormap;
    previous_night = nm;
    previous_tint = tm;
    for (int l = 0; l < 16; ++l)
        for (int k = 0; k < 256; ++k) {
            uint8_t value = doomo_colormap[l][k];
            if (night) value = nm[value];
            tinted_colour[l][k] = amount ? tm[value] : value;
        }
}

static int cell_level(const DoomoCell *c)
{
    int level = camera.day;
    if (c->light >= 13 && level < 12) level += 4;
    if (c->light && c->light < 8) level -= (8 - c->light) / 2;
    return DOOMO_CLAMP(level, 2, 15);
}

static Surface material(Plane plane, int coord, int top, int tex, int level)
{
    Surface s = {plane, coord, top, DOOMO_CLAMP(level, 1, 15), 0, 0, NULL, 0, 0, 0, 0};
    if (tex <= 0 || tex >= 255) tex = TEX_GRASS;
    if (!materials[tex]) materials[tex] = texture_pixels(tex, camera.view->time);
    s.texture = materials[tex];
    if (!s.texture) s.average = texture_avg(tex);
    return s;
}

static CameraPoint transform(float x, float y, float z)
{
    y -= camera.ey;
    z -= camera.ez;
    CameraPoint p = {x - camera.ex, SP * y - CP * z, -CP * y - SP * z};
    return p;
}

static ScreenPoint project(CameraPoint p)
{
    float scale = camera.focal / p.depth;
    ScreenPoint s = {camera.cx + p.x * scale, camera.cy + p.y * scale};
    return s;
}

/* The first sample is at (x+0.5,y+0.5). Half-open intervals give a shared
 * projected edge to exactly one of its two adjoining faces. */
static int pixel_edge(float f, int lo, int hi)
{
    if (f <= (float)lo + 0.5f) return lo;
    if (f >= (float)hi + 0.5f) return hi;
    /* Now inside the nonnegative viewport. One truncation and comparison
     * replace a libm call at both ends of every rasterized span on the EE. */
    float sample = f - 0.5f;
    int i = (int)sample;
    return i + (sample > (float)i);
}

/* The depth of a horizontal plane or an east-west face is constant across
 * a screen row. The depth of a north-south face is constant down a column.
 * Intersect the ray with that plane once and increment the world texture
 * coordinates linearly along the span. Both coordinates and depth are
 * perspective correct all the way across it. */
/* A roof slope (doomo/ow_roof.h): neither its depth nor its texture
 * coordinates are linear along a row, so every sample intersects its ray
 * with the plane. Only roof pixels pay for it. */
static void draw_slope_span(const Surface *s, int row, int start, int end)
{
    const float ry = camera.ray_y[row], rz = camera.ray_z[row];
    const float num = s->a + s->kx * camera.ex + s->ky * camera.ey - camera.ez;
    int level = s->level, offset = row * PS2_GAME_W + start;
    const uint8_t *lit = colour[level];
    COUNT(spans);
    for (int i = start; i < end; ++i, ++offset) {
        float rx = ((float)i + 0.5f - camera.cx) * camera.inv_focal;
        float den = rz - s->kx * rx - s->ky * ry, depth;
        if (den == 0) continue;
        depth = num / den;
        if (depth < NEAR_Z - 0.01f) continue;
        uint16_t z = (uint16_t)(Z_SCALE / DOOMO_MAX(NEAR_Z, depth));
        if (z < depth_buffer[offset]) continue;
        int x = (int)(camera.ex + rx * depth) & 63, y = (int)(camera.ey + ry * depth) & 63;
        nat_fb[offset] = lit[s->texture ? s->texture[y * 64 + x] : s->average];
        depth_buffer[offset] = z;
    }
}

static void draw_span(const Surface *s, int major, int start, int end)
{
    float depth, u, v, du, dv;
    int offset, stride;
    if (s->plane == SLOPE) {
        draw_slope_span(s, major, start, end);
        return;
    }
    if (s->plane == SIDE) {
        float ray_x = ((float)major + 0.5f - camera.cx) * camera.inv_focal;
        if (ray_x == 0) return;
        depth = ((float)s->coordinate - camera.ex) / ray_x;
        u = camera.ey + camera.ray_y[start] * depth;
        v = (float)s->top - camera.ez - camera.ray_z[start] * depth;
        du = SP * depth * camera.inv_focal;
        dv = CP * depth * camera.inv_focal;
        offset = start * PS2_GAME_W + major;
        stride = PS2_GAME_W;
    } else {
        float ray = s->plane == GROUND ? camera.ray_z[major] : camera.ray_y[major];
        if (ray == 0) return;
        depth = ((float)s->coordinate - (s->plane == GROUND ? camera.ez : camera.ey)) / ray;
        du = depth * camera.inv_focal;
        dv = 0;
        u = camera.ex + ((float)start + 0.5f - camera.cx) * du;
        v = s->plane == GROUND ? camera.ey + camera.ray_y[major] * depth
                               : (float)s->top - camera.ez - camera.ray_z[major] * depth;
        offset = major * PS2_GAME_W + start;
        stride = 1;
    }
    if (depth < NEAR_Z - 0.01f) return;
    uint16_t z = (uint16_t)(Z_SCALE / DOOMO_MAX(NEAR_Z, depth));
    COUNT(spans);
    if (s->shadow) {
        for (int i = start; i < end; ++i, offset += stride)
            if (z + 2 >= depth_buffer[offset]) nat_fb[offset] = doomo_colormap[10][nat_fb[offset]];
        return;
    }
    int level = s->level;
    if (depth > TOWN_CAMERA_DISTANCE * 1.18f && level > 2) --level;
    int32_t uq = (int32_t)(u * 4096.0f), vq = (int32_t)(v * 4096.0f);
    int32_t step_u = (int32_t)(du * 4096.0f), step_v = (int32_t)(dv * 4096.0f);
    const uint8_t *lit = colour[level], *shaded = colour[DOOMO_MAX(1, level - 3)];
    /* Floors, roofs and front walls sample one texture row per span.
     * In that row the three contact tests reduce to one X cutoff. */
    if (s->plane != SIDE && s->texture) {
        int y = (vq >> 12) & 63;
        const uint8_t *row = s->texture + y * 64;
        int cutoff = 0;
        if (s->contact) {
            int north = (int)((s->contact >> SURFACE_NE) & 3u) * 2;
            int west = (int)((s->contact >> SURFACE_SW) & 3u) * 2;
            int corner = (int)((s->contact >> SURFACE_NW) & 3u) * 5;
            cutoff = y < north ? 64 : DOOMO_MAX(west, corner - y);
        }
        if (cutoff == 64) lit = shaded;
        if (cutoff == 0 || cutoff == 64) {
            for (int i = start; i < end; ++i, ++offset, uq += step_u) {
                if (z < depth_buffer[offset]) continue;
                nat_fb[offset] = lit[row[(uq >> 12) & 63]];
                depth_buffer[offset] = z;
            }
            return;
        }
        for (int i = start; i < end; ++i, ++offset, uq += step_u) {
            if (z < depth_buffer[offset]) continue;
            int x = (uq >> 12) & 63;
            nat_fb[offset] = (x < cutoff ? shaded : lit)[row[x]];
            depth_buffer[offset] = z;
        }
        return;
    }
    for (int i = start; i < end; ++i, offset += stride, uq += step_u, vq += step_v) {
        if (z < depth_buffer[offset]) continue;
        int x = (uq >> 12) & 63, y = (vq >> 12) & 63;
        uint8_t ink = s->texture ? s->texture[y * 64 + x] : s->average;
        unsigned mask = s->contact;
        int dark = mask && (y < (int)((mask >> SURFACE_NE) & 3u) * 2 ||
                            x < (int)((mask >> SURFACE_SW) & 3u) * 2 ||
                            (x + y < (int)((mask >> SURFACE_NW) & 3u) * 5));
        nat_fb[offset] = (dark ? shaded : lit)[ink];
        depth_buffer[offset] = z;
    }
}

static void polygon(const CameraPoint *points, int count, const Surface *s)
{
    ScreenPoint shape[10];
    CameraPoint prev = points[count - 1];
    int n = 0;
    for (int i = 0; i < count; ++i) {
        CameraPoint cur = points[i];
        if ((cur.depth >= NEAR_Z) != (prev.depth >= NEAR_Z)) {
            float t = (NEAR_Z - prev.depth) / (cur.depth - prev.depth);
            CameraPoint intersection = {prev.x + t * (cur.x - prev.x), prev.y + t * (cur.y - prev.y),
                                        NEAR_Z};
            shape[n++] = project(intersection);
        }
        if (cur.depth >= NEAR_Z) shape[n++] = project(cur);
        prev = cur;
    }
    if (n < 3) return;
    int columns = s->plane == SIDE;
    int lo = columns ? camera.left : camera.top, hi = columns ? camera.right : camera.bottom;
    int cross_lo = columns ? camera.top : camera.left,
        cross_hi = columns ? camera.bottom : camera.right;
    int first = hi, last = lo;
    ScreenPoint a = shape[n - 1];
    for (int i = 0; i < n; ++i) {
        ScreenPoint b = shape[i];
        float a0 = columns ? a.x : a.y, a1 = columns ? a.y : a.x;
        float b0 = columns ? b.x : b.y, b1 = columns ? b.y : b.x;
        a = b;
        if (a0 == b0) continue;
        float *edge = edge_a;
        if (a0 > b0) {
            float swap = a0;
            a0 = b0;
            b0 = swap;
            swap = a1;
            a1 = b1;
            b1 = swap;
            edge = edge_b;
        }
        int begin = pixel_edge(a0, lo, hi), end = pixel_edge(b0, lo, hi);
        if (end <= begin) continue;
        float slope = (b1 - a1) / (b0 - a0);
        float x = a1 + ((float)begin + 0.5f - a0) * slope;
        for (int k = begin; k < end; ++k, x += slope)
            edge[k] = x;
        if (begin < first) first = begin;
        if (end > last) last = end;
    }
    for (int k = first; k < last; ++k) {
        float u = edge_a[k], v = edge_b[k];
        int left = pixel_edge(u < v ? u : v, cross_lo, cross_hi);
        int right = pixel_edge(u < v ? v : u, cross_lo, cross_hi);
        if (right > left) draw_span(s, k, left, right);
    }
}

static void ground_face(int x, int y, int z, int tex, int light, unsigned contact)
{
    Surface s = material(GROUND, z, z, tex, light);
    s.contact = contact;
    CameraPoint q[4] = {transform(x, y, z), transform(x + CELL, y, z), transform(x + CELL, y + CELL, z),
                        transform(x, y + CELL, z)};
    polygon(q, 4, &s);
}

static void wall_face(int x0, int y0, int x1, int y1, int bottom, int top, int tex, int light)
{
    if (bottom >= top) return;
    Plane p = x0 == x1 ? SIDE : SOUTH;
    Surface s = material(p, p == SIDE ? x0 : y0, top, tex, light);
    CameraPoint q[4] = {transform(x0, y0, bottom), transform(x1, y1, bottom), transform(x1, y1, top),
                        transform(x0, y0, top)};
    COUNT(wall_faces);
    polygon(q, 4, &s);
}

/* A roof or gable piece with its corners' own heights. */
static void roof_poly(const int (*p)[3], int n, Surface *s)
{
    CameraPoint q[4];
    for (int i = 0; i < n; ++i)
        q[i] = transform((float)p[i][0], (float)p[i][1], (float)p[i][2]);
    polygon(q, n, s);
}

/* A gable roof over one building cell (as the PS1 and the Dreamcast draw
 * it): the slopes, split at the ridge, the eaves past the outer walls,
 * the gable wall above the eave on an exposed end. The sun's slope (south,
 * or west) lit as the flat roof was, the other three levels darker. */
static void roof_cell(int cx, int cy, int top, const DoomoRoof *r, int rtex, int wtex, int light)
{
    const int o = DOOMO_ROOF_OVERHANG;
    int x0 = cx * CELL, y0 = cy * CELL, x1 = x0 + CELL, y1 = y0 + CELL;
    int ex0 = cx == r->x0 ? x0 - o : x0, ex1 = cx == r->x1 ? x1 + o : x1;
    int ey0 = cy == r->y0 ? y0 - o : y0, ey1 = cy == r->y1 ? y1 + o : y1;
    int gx = r->kind == OWROOF_GABLE_X;
    int mid = gx ? (r->y0 + r->y1 + 1) * CELL / 2 : (r->x0 + r->x1 + 1) * CELL / 2;
    int cuts[3], n = 0;
    float k = (float)r->rise / (float)((gx ? r->y1 - r->y0 + 1 : r->x1 - r->x0 + 1) * CELL / 2);
    cuts[n++] = gx ? ey0 : ex0;
    if (mid > cuts[0] && mid < (gx ? ey1 : ex1)) cuts[n++] = mid;
    cuts[n++] = gx ? ey1 : ex1;
    COUNT(roof_faces);
    for (int i = 0; i + 1 < n; ++i) {
        int a = cuts[i], b = cuts[i + 1];
        int far = b <= mid;                       /* north (or west) of the ridge */
        Surface s = material(SLOPE, 0, top, rtex, (gx ? far : !far) ? light - 4 : light - 1);
        /* z = top + rise - k |p - mid| on this side of the ridge */
        float sign = far ? 1.0f : -1.0f;
        s.a = (float)top + (float)r->rise - sign * k * (float)mid;
        s.kx = gx ? 0 : sign * k;
        s.ky = gx ? sign * k : 0;
        int pts[4][3];
        if (gx) {
            int za = top + doomo_roof_z(r, x0, a), zb = top + doomo_roof_z(r, x0, b);
            int q[4][3] = {{ex0, a, za}, {ex1, a, za}, {ex1, b, zb}, {ex0, b, zb}};
            memcpy(pts, q, sizeof pts);
        } else {
            int za = top + doomo_roof_z(r, a, y0), zb = top + doomo_roof_z(r, b, y0);
            int q[4][3] = {{a, ey0, za}, {b, ey0, zb}, {b, ey1, zb}, {a, ey1, za}};
            memcpy(pts, q, sizeof pts);
        }
        roof_poly(pts, 4, &s);
    }
    /* the gable walls: an exposed east / west end of an east-west ridge,
     * the street end of a north-south one */
    if (gx && ((cx == r->x0 && (float)x0 > camera.ex) || (cx == r->x1 && (float)x1 < camera.ex))) {
        int wx = cx == r->x0 ? x0 : x1;
        Surface s = material(SIDE, wx, top + r->rise, wtex, cx == r->x0 ? light - 1 : light - 3);
        int ha = doomo_roof_z(r, wx, y0), hb = doomo_roof_z(r, wx, y1);
        if (mid > y0 && mid < y1) {
            int q[4][3] = {{wx, y0, top}, {wx, y1, top}, {wx, y1, top + hb}, {wx, mid, top + r->rise}};
            int q2[3][3] = {{wx, y0, top}, {wx, mid, top + r->rise}, {wx, y0, top + ha}};
            roof_poly(q, 4, &s);
            roof_poly(q2, 3, &s);
        } else {
            int q[4][3] = {{wx, y0, top}, {wx, y1, top}, {wx, y1, top + hb}, {wx, y0, top + ha}};
            roof_poly(q, 4, &s);
        }
    } else if (!gx && cy == r->y1) {
        Surface s = material(SOUTH, y1, top + r->rise, wtex, light - 2);
        int ha = doomo_roof_z(r, x0, y1), hb = doomo_roof_z(r, x1, y1);
        if (mid > x0 && mid < x1) {
            int q[4][3] = {{x0, y1, top}, {x1, y1, top}, {x1, y1, top + hb}, {mid, y1, top + r->rise}};
            int q2[3][3] = {{x0, y1, top}, {mid, y1, top + r->rise}, {x0, y1, top + ha}};
            roof_poly(q, 4, &s);
            roof_poly(q2, 3, &s);
        } else {
            int q[4][3] = {{x0, y1, top}, {x1, y1, top}, {x1, y1, top + hb}, {x0, y1, top + ha}};
            roof_poly(q, 4, &s);
        }
    }
}

static int surface_z(const DoomoCell *c, int x, int y)
{
    return c->wall ? roof_z(c) : floor_z(c, x, y);
}

static void terrain(int cx, int cy)
{
    const DoomoCell *c = town_cell(cx, cy);
    int x = cx * CELL, y = cy * CELL;
    int bottom = floor_z(c, cx, cy), top = c->wall ? roof_z(c) : bottom;
    int light = cell_level(c);
    int tex = c->floor_tex ? c->floor_tex : TEX_GRASS;
    COUNT(cells);
    if (c->wall) {
        DoomoRoof rf;
        if (doomo_roof_at(camera.view->map, cx, cy, &rf) >= OWROOF_GABLE_X && top == rf.eave) {
            roof_cell(cx, cy, top, &rf, roof_material(c), c->wall, light);
        } else {
            COUNT(roof_faces);
            ground_face(x, y, top, roof_material(c), light - 1, 0);
        }
        tex = c->wall;
    } else {
        unsigned shade = (c->light >= 13 && camera.day < 11)
                             ? 0
                             : surface_floor_shadow(camera.view->map, cx, cy, bottom);
        COUNT(ground_faces);
        ground_face(x, y, bottom, tex, light, shade);
        if (tex == TEX_GRASS || tex == TEX_FLOWERS) tex = TEX_HELL_ROCK;
    }
    int neighbor = surface_z(town_cell(cx, cy + 1), cx, cy + 1);
    wall_face(x, y + CELL, x + CELL, y + CELL, neighbor, top, tex, light - 2);
    if ((float)x > camera.ex) {
        neighbor = surface_z(town_cell(cx - 1, cy), cx - 1, cy);
        wall_face(x, y, x, y + CELL, neighbor, top, tex, light - 1);
    } else if ((float)(x + CELL) < camera.ex) {
        neighbor = surface_z(town_cell(cx + 1, cy), cx + 1, cy);
        wall_face(x + CELL, y, x + CELL, y + CELL, neighbor, top, tex, light - 3);
    }
}

static void shadow(float x, float y, int ground, int radius)
{
    if (radius < 1) return;
    /* Cut the four corners of the contact patch on the actual floor. */
    const float dx[8] = {-1, -0.55f, 0.55f, 1, 1, 0.55f, -0.55f, -1};
    const float dy[8] = {-0.45f, -1, -1, -0.45f, 0.45f, 1, 1, 0.45f};
    Surface s = {GROUND, ground, ground, 0, 1, 0, NULL, 0, 0, 0, 0};
    CameraPoint q[8];
    for (int i = 0; i < 8; ++i)
        q[i] = transform(x + radius * dx[i], y + radius * 0.65f * dy[i], ground);
    polygon(q, 8, &s);
}

static void sprite(const DoomoBillboard *b, int shadows)
{
    if (shadows && !(b->flags & BB_SHADOW)) return;
    const DoomoImage *im = b->img;
    if (!im || !im->pix || !im->w || !im->h) return;
    float x = b->x / 65536.0f, y = b->y / 65536.0f, z = b->z / 65536.0f;
    int cx = (b->x >> 16) >> 6, cy = (b->y >> 16) >> 6;
    const DoomoCell *c = town_cell(cx, cy);
    int ground = floor_z(c, cx, cy);
    float scale = 3.0f * (b->scale ? b->scale : 256) / 256.0f;
    CameraPoint p = transform(x, y, z < ground ? z : (float)ground);
    if (p.depth < NEAR_Z || y >= camera.ey) return;
    float ratio = camera.focal / p.depth;
    ScreenPoint foot = {camera.cx + p.x * ratio, camera.cy + p.y * ratio};
    if (shadows) {
        int radius = ow_contact_radius(((int)(im->w * scale) * 3 >> 3) + 2, (int)z - ground);
        if (foot.x + radius * ratio >= camera.left && foot.x - radius * ratio < camera.right)
            shadow(x, y, ground, radius);
        return;
    }
    if (z > ground) foot.y -= (z - ground) * 0.75f * ratio;
    float width = im->w * scale * ratio, height = im->h * scale * ratio;
    float left = foot.x - width * 0.5f, top = foot.y - height;
    int x0 = pixel_edge(left, camera.left, camera.right),
        x1 = pixel_edge(left + width, camera.left, camera.right);
    int y0 = pixel_edge(top, camera.top, camera.bottom),
        y1 = pixel_edge(foot.y, camera.top, camera.bottom);
    if (x0 >= x1 || y0 >= y1) return;
    COUNT(billboards);
    int level = (b->flags & BB_FULLBRIGHT) ? 15 : DOOMO_CLAMP(cell_level(c) + b->light, 1, 15);
    const uint8_t *lit = colour[level];
    float inv = 1.0f / (scale * ratio);
    int32_t du = (int32_t)(inv * 65536.0f), u0 = (int32_t)(((float)x0 + 0.5f - left) * inv * 65536.0f);
    /* Upright billboards have the same source X on every scanline. */
    uint16_t columns[PS2_GAME_W];
    for (int sx = x0; sx < x1; ++sx) {
        int tx = DOOMO_CLAMP(u0 >> 16, 0, im->w - 1);
        columns[sx] = (b->flags & BB_FLIPX) ? im->w - 1 - tx : tx;
        u0 += du;
    }
    /* Keep the art upright at its grounded screen position. Depth belongs
     * to the vertical world plane through its feet, so a short parapet can
     * hide its legs while the head is visible above the roof. */
    /* In a close-up, several scanlines share one source row. Trim its
     * transparent margins once, after clipping and flip, without treating
     * holes in the middle as opaque. Keep depth at screen-row precision. */
    const int stipple = !!(b->flags & BB_TRANSLUCENT), step = 1 + stipple;
    int previous = -1, begin = x0, end = x1;
    for (int sy = y0; sy < y1; ++sy) {
        int ty = DOOMO_CLAMP((int)(((float)sy + 0.5f - top) * inv), 0, im->h - 1);
        const uint8_t *src = im->pix + ty * im->w;
        if (inv < 1.0f && ty != previous) {
            previous = ty;
            begin = x0;
            end = x1;
            while (begin < end && !src[columns[begin]]) ++begin;
            while (end > begin && !src[columns[end-1]]) --end;
        }
        int start = begin + ((begin + sy) & stipple);
        /* Empty margins and single-pixel stipple gaps need neither of
         * the two perspective divides, nor a depth buffer access. */
        if (start >= end) continue;
        float d = (y - camera.ey) / camera.ray_y[sy];
        if (d < NEAR_Z) continue;
        uint16_t depth = (uint16_t)(Z_SCALE / d);
        int off = sy * PS2_GAME_W + start;
        for (int sx = start; sx < end; sx += step, off += step) {
            if (depth < depth_buffer[off]) continue;
            uint8_t ink = src[columns[sx]];
            if (!ink) continue;
            nat_fb[off] = lit[ink];
            depth_buffer[off] = depth;
        }
    }
}

int plat_overworld_edge_follow(void)
{
    return 1;
}

void plat_overworld(const DoomoOverworldView *v)
{
    if (!v) return;
    int w = v->vw > 0 ? DOOMO_MIN(v->vw, PS2_GAME_W) : PS2_GAME_W;
    int h = v->vh > 0 ? DOOMO_MIN(v->vh, PS2_GAME_H) : PS2_GAME_H;
    int vx = v->vw > 0 ? v->vx : 0, vy = v->vh > 0 ? v->vy : 0;
    camera.left = DOOMO_MAX(0, vx);
    camera.right = DOOMO_MIN(PS2_GAME_W, vx + w);
    camera.top = DOOMO_MAX(0, vy);
    camera.bottom = DOOMO_MIN(PS2_GAME_H, vy + h);
    if (camera.left >= camera.right || camera.top >= camera.bottom) return;
    if (!v->map || !v->map->w || !v->map->h) {
        plat_rect(camera.left, camera.top, camera.right - camera.left, camera.bottom - camera.top,
                  PAL_RAMP(RAMP_GRASS, 5));
        return;
    }
    camera.view = v;
    camera.ex = v->cx / 65536.0f;
    int cx = v->cx >> 22, cy = v->cy >> 22;
    int focus_z = 0;
    if ((unsigned)cx < v->map->w && (unsigned)cy < v->map->h)
        focus_z = floor_z(town_cell(cx, cy), cx, cy);
    camera.ey = v->cy / 65536.0f + CP * TOWN_CAMERA_DISTANCE;
    camera.ez = focus_z + 8.0f + SP * TOWN_CAMERA_DISTANCE;
    camera.cx = vx + 0.5f * w;
    camera.cy = vy + 0.5f * h;
    camera.focal = w * (0.5f / 0.45f);
    camera.inv_focal = 1.0f / camera.focal;
#ifdef PS2_TOWN_TEST
    memset(&stats, 0, sizeof(stats));
    stats.focus_x = camera.ex;
    stats.focus_y = v->cy / 65536.0f;
    stats.eye_y = camera.ey;
    stats.eye_z = camera.ez;
    stats.focal = camera.focal;
#endif
    palette_for_view(v);
    memset(materials, 0, sizeof(materials));
    uint8_t sky =
        colour[camera.day][sky_horizon(v->map->sky < SKY_COUNT ? v->map->sky : SKY_PASTEL_DAY)];
    for (int y = camera.top; y < camera.bottom; ++y) {
        int pos = y * PS2_GAME_W + camera.left, n = camera.right - camera.left;
        memset(nat_fb + pos, sky, (size_t)n);
        memset(depth_buffer + pos, 0, (size_t)n * sizeof(*depth_buffer));
        float angle = ((float)y + 0.5f - camera.cy) * camera.inv_focal;
        camera.ray_y[y] = -CP + SP * angle;
        camera.ray_z[y] = -SP - CP * angle;
    }
    TownFootprint f = town_footprint((int)camera.ex, (int)camera.ey, (int)camera.ez,
                                     height_range(v->map), w, h, (int)camera.focal);
    for (int row = f.first_y; row <= f.last_y; ++row) {
        int half = town_row_half(&f, row);
        int right = (f.x + half) >> 6;
        for (int x = (f.x - half) >> 6; x <= right; ++x)
            terrain(x, row);
    }
    if (v->sprites) {
        for (int i = 0; i < v->sprite_count; ++i)
            sprite(&v->sprites[i], 1);
        for (int i = 0; i < v->sprite_count; ++i)
            sprite(&v->sprites[i], 0);
    }
}

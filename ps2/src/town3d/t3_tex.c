/* The town's GS textures.
 *
 * World textures are the core's own 64x64 art (texture_pixels), stored
 * PSMCT16 (the palette is 15-bit, so nothing is lost). A map uses about
 * thirty of them; slots are filled on first use and refilled on a new
 * map. Animated art (water, lava, slime) is re-sent when its frame
 * changes. Facades with windows get a second texture, the same art with
 * only the glass kept and warmed, that the renderer adds at night.
 *
 * Billboards (residents, the pet, props) live in a 512x512 CT16 atlas of
 * 64x64 slots, Scale2x'd when they fit, keyed by image uid and replaced
 * least recently used. Effects (shadows, glows, sparkles, leaves,
 * butterflies, birds, the picket fence, flags) share one 128x128 CT32
 * atlas built from the palette at boot; drifting cloud reflections have
 * their own wrapping texture.
 *
 * VRAM after tbp_base, in 256-byte blocks:
 *   world   40 slots x 32  = 1280  (320 KiB)
 *   glow     8 slots x 32  =  256  ( 64 KiB)
 *   effects 128x128 CT32   =  256  ( 64 KiB)
 *   clouds  64x64 CT32     =   64  ( 16 KiB)
 *   sprites 512x512 CT16   = 2048  (512 KiB)
 *   total                  = 3904  (976 KiB) */
#include <string.h>
#include "t3_int.h"
#include "doomo/palette.h"
#include "doomo/textures.h"

enum { WORLD_SLOTS = 40, GLOW_SLOTS = 8, SPRITE_SLOTS = 64, ATLAS = 512, SLOT = 64 };
enum { B_WORLD = 0, B_GLOW = B_WORLD + WORLD_SLOTS * 32, B_FX = B_GLOW + GLOW_SLOTS * 32,
       B_CLOUD = B_FX + 256, B_SPRITE = B_CLOUD + 64, B_END = B_SPRITE + 2048 };

static unsigned base;
static uint32_t buf[128 * 128] __attribute__((aligned(64)));
static unsigned uploads;

static struct { int16_t id; const uint8_t *pix; T3Tex t; } world[WORLD_SLOTS], glow[GLOW_SLOTS];
static unsigned world_next, glow_next;
static T3Tex fx, cloud, sprites;
static struct { uint32_t uid; const uint8_t *pix; uint32_t used; uint16_t w, h; } slot[SPRITE_SLOTS];
static uint32_t sprite_clock;
/* Upload precedes submission. Nothing referenced by the current GIF
 * packet can be recycled until the following frame. */
static uint8_t pinned[SPRITE_SLOTS], world_pin[WORLD_SLOTS], glow_pin[GLOW_SLOTS];
static int exhausted;

void t3_tex_begin_frame(void)
{
    memset(pinned, 0, sizeof pinned);
    memset(world_pin, 0, sizeof world_pin);
    memset(glow_pin, 0, sizeof glow_pin);
    exhausted = 0;
}

int t3_tex_exhausted(void) { return exhausted; }

static unsigned unused_slot(uint8_t *pins, unsigned n, unsigned *next)
{
    for (unsigned k = 0; k < n; ++k) {
        unsigned i = (*next)++ % n;
        if (!pins[i]) { pins[i] = 1; return i; }
    }
    exhausted = 1;
    return n;
}

const T3Rect t3_fx_rect[FX_COUNT] = {
    [FX_BLOB] = {0, 0, 32, 32},   [FX_GLOW] = {32, 0, 32, 32},  [FX_SPARK] = {64, 0, 32, 32},
    [FX_SMOKE] = {96, 0, 32, 32}, [FX_DROP] = {0, 32, 16, 16},  [FX_LEAF] = {16, 32, 16, 16},
    [FX_FLY0] = {32, 32, 16, 16}, [FX_FLY1] = {48, 32, 16, 16}, [FX_BIRD0] = {64, 32, 32, 16},
    [FX_BIRD1] = {96, 32, 32, 16}, [FX_FENCE] = {0, 64, 64, 64}, [FX_FLAG] = {64, 64, 32, 32},
    [FX_PETAL] = {96, 64, 16, 16}, [FX_RING] = {64, 96, 32, 32},
};

void t3_rgb(uint8_t index, int out[3])
{
    uint16_t c = doomo_palette[index];
    out[0] = (c & 31) << 3 | (c & 31) >> 2;
    out[1] = ((c >> 5) & 31) << 3 | ((c >> 5) & 31) >> 2;
    out[2] = ((c >> 10) & 31) << 3 | ((c >> 10) & 31) >> 2;
}

static uint32_t pack(int r, int g, int b, int a)
{
    r = r < 0 ? 0 : r > 255 ? 255 : r;
    g = g < 0 ? 0 : g > 255 ? 255 : g;
    b = b < 0 ? 0 : b > 255 ? 255 : b;
    a = a < 0 ? 0 : a > 128 ? 128 : a;
    return (uint32_t)r | (uint32_t)g << 8 | (uint32_t)b << 16 | (uint32_t)a << 24;
}
static uint32_t ink(uint8_t index, int a)
{
    int c[3];
    t3_rgb(index, c);
    return pack(c[0], c[1], c[2], a);
}
static uint32_t hash(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x;
}

static T3Tex make(unsigned block, unsigned w, unsigned h, unsigned psm)
{
    T3Tex t = {base + block, w >= 64 ? w / 64 : 1, 0, 0, psm};
    while ((1u << t.tw) < w) ++t.tw;
    while ((1u << t.th) < h) ++t.th;
    return t;
}

unsigned t3_tex_blocks(void) { return B_END; }

/* ---- Effects atlas ------------------------------------------------------ */
static void put(int x, int y, uint32_t c) { if ((unsigned)x < 128 && (unsigned)y < 128) buf[y * 128 + x] = c; }

static void radial(const T3Rect *r, int kind)
{
    float cx = r->w / 2.0f, cy = r->h / 2.0f, rad = r->w / 2.0f - 1;
    for (int y = 0; y < r->h; ++y) for (int x = 0; x < r->w; ++x) {
        float dx = (x + 0.5f - cx) / rad, dy = (y + 0.5f - cy) / rad, d2 = dx * dx + dy * dy;
        float f = d2 >= 1 ? 0 : 1 - d2;
        int a = 0, c = 255;
        if (kind == FX_BLOB) a = (int)(128 * f * f);
        else if (kind == FX_GLOW) a = (int)(128 * f * f * f);
        else if (kind == FX_RING) { float ring = 1 - (d2 > 0.7f ? (d2 - 0.7f) / 0.3f : (0.7f - d2) / 0.25f); a = ring > 0 ? (int)(110 * ring) : 0; }
        else if (kind == FX_SPARK) {
            float ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
            float star = (ax < 0.12f ? 1 - ay : 0) + (ay < 0.12f ? 1 - ax : 0);
            star = star > 1 ? 1 : star;
            a = (int)(128 * (star * 0.8f + f * f * f * f * 0.9f));
        } else if (kind == FX_SMOKE) {
            int n = (int)(hash((uint32_t)(x / 4 + 9 * (y / 4)) * 2654435761u) & 63);
            a = (int)(f * (90 + n * 0.6f));
            c = 236;
        }
        put(r->x + x, r->y + y, pack(c, c, c, a > 128 ? 128 : a));
    }
}

static void small_art(void)
{
    /* droplet: a bright bead with a soft rim */
    const T3Rect *d = &t3_fx_rect[FX_DROP];
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) {
        float dx = (x - 7.5f) / 5.0f, dy = (y - 8.5f) / 6.5f, r2 = dx * dx + dy * dy;
        if (r2 < 1) put(d->x + x, d->y + y, pack(230 - (int)(60 * r2), 244, 255, (int)(128 * (1 - r2 * r2))));
    }
    /* leaf: an almond with a stem line, two greens */
    const T3Rect *l = &t3_fx_rect[FX_LEAF];
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) {
        float u = (x - 7.5f) / 7.0f, v = (y - 7.5f) / 4.0f;
        float w = 1 - u * u;
        if (w > 0 && v * v < w * w) put(l->x + x, l->y + y, ink(y < 8 ? PAL_RAMP(RAMP_GRASS, 6) : PAL_RAMP(RAMP_GRASS, 4), 128));
    }
    /* petal: small pink oval */
    const T3Rect *pe = &t3_fx_rect[FX_PETAL];
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) {
        float u = (x - 7.5f) / 6.0f, v = (y - 7.5f) / 4.0f;
        if (u * u + v * v < 1) put(pe->x + x, pe->y + y, ink(u < 0 ? PAL_RAMP(RAMP_PASTEL_PINK, 6) : PAL_RAMP(RAMP_PASTEL_PINK, 7), 128));
    }
    /* butterfly: two frames, wings open and folded; body dark */
    for (int f = 0; f < 2; ++f) {
        const T3Rect *b = &t3_fx_rect[f ? FX_FLY1 : FX_FLY0];
        float span = f ? 3.0f : 7.0f;
        for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) {
            float u = (x - 7.5f), v = (y - 7.5f);
            float au = u < 0 ? -u : u;
            int wing = au > 0.8f && au < span + 0.5f && ((v < 0 && v > -6 + au * 0.3f) || (v >= 0 && v < 4.5f - au * 0.25f));
            if (au < 0.9f && v > -5 && v < 5) put(b->x + x, b->y + y, ink(PAL_RAMP(RAMP_WOOD, 1), 128));
            else if (wing) put(b->x + x, b->y + y, ink(v < 0 ? PAL_PAINT(PAINT_LEMON, 2) : PAL_PAINT(PAINT_TANGERINE, 1), 128));
        }
    }
    /* bird: a dark gull "v", wings up and down */
    for (int f = 0; f < 2; ++f) {
        const T3Rect *b = &t3_fx_rect[f ? FX_BIRD1 : FX_BIRD0];
        for (int x = 1; x < 31; ++x) {
            float u = (x - 15.5f) / 14.5f, au = u < 0 ? -u : u;
            float yc = f ? 8 + au * 4.0f - au * au * 2 : 9 - au * 6.0f + au * au * 2.5f;
            for (int t = 0; t < 2 + (au < 0.2f); ++t) put(b->x + x, b->y + (int)yc + t, ink(PAL_RAMP(RAMP_STONE, au < 0.3f ? 1 : 2), 128));
        }
    }
    /* picket fence: five white pickets with pointed tops and two rails */
    const T3Rect *fe = &t3_fx_rect[FX_FENCE];
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 64; ++x) {
        int px = x % 13, rail = (y > 22 && y < 29) || (y > 46 && y < 52);
        int picket = px >= 2 && px <= 10 && y >= 6 + (px < 6 ? 6 - px : px - 6) && y < 63;
        if (picket) put(fe->x + x, fe->y + y, ink(px == 2 || y > 58 ? PAL_GRAY_L : PAL_WHITE, 128));
        else if (rail) put(fe->x + x, fe->y + y, ink(PAL_UI_CREAM, 128));
    }
    /* flag: candy stripes (the town's own pink and cream) */
    const T3Rect *fl = &t3_fx_rect[FX_FLAG];
    for (int y = 0; y < 32; ++y) for (int x = 0; x < 32; ++x)
        put(fl->x + x, fl->y + y, ink(((y / 6) & 1) ? PAL_UI_CREAM : PAL_RAMP(RAMP_PASTEL_PINK, 5), 128));
}

static void clouds(void)
{
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 64; ++x) {
        float v = 0;
        for (int k = 0; k < 6; ++k) {
            uint32_t h = hash((uint32_t)k * 7919u + 17);
            float cx = (float)(h & 63), cy = (float)((h >> 8) & 63), r = 9 + (float)((h >> 16) & 7);
            float dx = x - cx, dy = (y - cy) * 1.6f;
            if (dx > 32) dx -= 64;
            if (dx < -32) dx += 64;
            if (dy > 32) dy -= 64;
            if (dy < -32) dy += 64;
            float d = (dx * dx + dy * dy) / (r * r);
            if (d < 1) v += (1 - d) * (1 - d);
        }
        if (v > 1) v = 1;
        buf[y * 64 + x] = pack(255, 255, 255, (int)(v * 128));
    }
}

unsigned t3_tex_init(unsigned tbp)
{
    base = tbp;
    memset(world, 0, sizeof world);
    memset(glow, 0, sizeof glow);
    memset(slot, 0, sizeof slot);
    for (unsigned i = 0; i < WORLD_SLOTS; ++i) world[i].id = -1, world[i].t = make(B_WORLD + i * 32, 64, 64, T3_PSM16);
    for (unsigned i = 0; i < GLOW_SLOTS; ++i) glow[i].id = -1, glow[i].t = make(B_GLOW + i * 32, 64, 64, T3_PSM16);
    fx = make(B_FX, 128, 128, T3_PSM32);
    cloud = make(B_CLOUD, 64, 64, T3_PSM32);
    sprites = make(B_SPRITE, ATLAS, ATLAS, T3_PSM16);
    memset(buf, 0, sizeof buf);
    for (int k = FX_BLOB; k <= FX_SMOKE; ++k) radial(&t3_fx_rect[k], k);
    radial(&t3_fx_rect[FX_RING], FX_RING);
    small_art();
    t3_upload(fx.tbp, 128, 0, 0, 128, 128, buf, 0);
    clouds();
    t3_upload(cloud.tbp, 64, 0, 0, 64, 64, buf, 0);
    /* Clear the sprite atlas once so unused texels are transparent. */
    memset(buf, 0, sizeof buf);
    for (unsigned y = 0; y < ATLAS; y += 128)
        for (unsigned x = 0; x < ATLAS; x += 128) t3_upload(sprites.tbp, ATLAS, x, y, 128, 128, buf, 1);
    uploads = 0;
    return base + B_END;
}

void t3_tex_new_map(void)
{
    for (unsigned i = 0; i < WORLD_SLOTS; ++i) world[i].id = -1;
    for (unsigned i = 0; i < GLOW_SLOTS; ++i) glow[i].id = -1;
    world_next = glow_next = 0;
}

/* ---- World textures ----------------------------------------------------- */
static void send_art(const T3Tex *t, const uint8_t *pix)
{
    for (int i = 0; i < 64 * 64; ++i) buf[i] = pix[i] ? ink(pix[i], 128) : ink(PAL_BLACK, 128);
    t3_upload(t->tbp, 64, 0, 0, 64, 64, buf, 1);
    ++uploads;
}

const T3Tex *t3_world_tex(int tex_id, uint16_t time)
{
    if (tex_id <= 0 || tex_id >= TEX_COUNT) return 0;
    const uint8_t *pix = texture_pixels(tex_id, time);
    if (!pix) return 0;
    for (unsigned i = 0; i < WORLD_SLOTS; ++i)
        if (world[i].id == tex_id) {
            if (world[i].pix != pix) { world[i].pix = pix; send_art(&world[i].t, pix); }
            world_pin[i] = 1;
            return &world[i].t;
        }
    unsigned i = unused_slot(world_pin, WORLD_SLOTS, &world_next);
    if (i == WORLD_SLOTS) return NULL;
    world[i].id = (int16_t)tex_id;
    world[i].pix = pix;
    send_art(&world[i].t, pix);
    return &world[i].t;
}

/* Glass that lights up at night. Plain windows read as pale blue in the
 * art; stained glass, neon and screens keep their own colours. */
int t3_has_glow(int tex_id)
{
    switch (tex_id) {
    case TEX_SHOP_FRONT: case TEX_CHURCH_WALL: case TEX_STAINED_GLASS: case TEX_VAPE_SHOP_FRONT:
    case TEX_APARTMENT_FRONT: case TEX_WORKSHOP_FRONT: case TEX_CAFE_FRONT: case TEX_DOOR_CUTE:
    case TEX_TECH_PANEL: case TEX_DEMON_EYES: case TEX_EXIT_SIGN:
        return 1;
    default:
        return 0;
    }
}

static uint32_t glow_texel(int tex_id, uint8_t index)
{
    int c[3];
    if (!index) return 0;
    t3_rgb(index, c);
    int hi = c[0] > c[1] ? (c[0] > c[2] ? c[0] : c[2]) : (c[1] > c[2] ? c[1] : c[2]);
    int lo = c[0] < c[1] ? (c[0] < c[2] ? c[0] : c[2]) : (c[1] < c[2] ? c[1] : c[2]);
    int luma = (c[0] * 3 + c[1] * 6 + c[2]) / 10, sat = hi - lo;
    switch (tex_id) {
    case TEX_CHURCH_WALL: case TEX_STAINED_GLASS: case TEX_VAPE_SHOP_FRONT: case TEX_EXIT_SIGN:
        if (sat > 70 && hi > 120) return pack(c[0], c[1], c[2], 128);
        return pack(0, 0, 0, 128);
    case TEX_TECH_PANEL:
        if (c[1] > c[0] + 40 && c[1] > 120) return pack(c[0], c[1], c[2], 128);
        return pack(0, 0, 0, 128);
    case TEX_DEMON_EYES:
        if (c[0] > 190 && c[1] > 110 && c[2] < 120) return pack(c[0], c[1], c[2], 128);
        return pack(0, 0, 0, 128);
    default:
        /* pale blue glass: a warm lamp-lit pane at night */
        if (c[2] > c[0] + 18 && c[2] >= c[1] - 8 && luma > 96)
            return pack(255 * luma / 230, 196 * luma / 230, 110 * luma / 230, 128);
        return pack(0, 0, 0, 128);
    }
}

const T3Tex *t3_glow_tex(int tex_id, uint16_t time)
{
    if (!t3_has_glow(tex_id)) return 0;
    const uint8_t *pix = texture_pixels(tex_id, time);
    if (!pix) return 0;
    for (unsigned i = 0; i < GLOW_SLOTS; ++i)
        if (glow[i].id == tex_id && glow[i].pix == pix) { glow_pin[i] = 1; return &glow[i].t; }
    unsigned i;
    for (i = 0; i < GLOW_SLOTS && glow[i].id != tex_id; ++i) {}
    if (i == GLOW_SLOTS) i = unused_slot(glow_pin, GLOW_SLOTS, &glow_next);
    if (i == GLOW_SLOTS) return NULL;
    glow_pin[i] = 1;
    glow[i].id = (int16_t)tex_id;
    glow[i].pix = pix;
    for (int k = 0; k < 64 * 64; ++k) buf[k] = glow_texel(tex_id, pix[k]);
    t3_upload(glow[i].t.tbp, 64, 0, 0, 64, 64, buf, 1);
    ++uploads;
    return &glow[i].t;
}

const T3Tex *t3_fx_tex(void) { return &fx; }
const T3Tex *t3_cloud_tex(void) { return &cloud; }
unsigned t3_tex_uploads(void) { unsigned n = uploads; uploads = 0; return n; }

/* ---- Billboards --------------------------------------------------------- */
/* Scale2x (EPX) the indexed image into 64x64 texels when it fits in 31x31
 * pixels; otherwise copy it 1:1 (props up to 62 pixels), or sample it down.
 * Clear texels take the colour of an opaque neighbour so bilinear
 * filtering leaves no dark fringe; their alpha stays clear. */
static void bake_sprite(const DoomoImage *img, unsigned *ow, unsigned *oh)
{
    unsigned w = img->w, h = img->h;
    for (unsigned j = 0; j < SLOT * SLOT; ++j) buf[j] = 0;
    if (w * 2 <= SLOT - 2 && h * 2 <= SLOT - 2) {
        for (unsigned y = 0; y < h; ++y) for (unsigned x = 0; x < w; ++x) {
            const uint8_t *p = img->pix;
            uint8_t e = p[y * w + x];
            uint8_t B = y ? p[(y - 1) * w + x] : 0, H = y + 1 < h ? p[(y + 1) * w + x] : 0;
            uint8_t D = x ? p[y * w + x - 1] : 0, F = x + 1 < w ? p[y * w + x + 1] : 0;
            uint8_t o[4] = {e, e, e, e};
            if (B != H && D != F) {
                if (D == B) o[0] = D;
                if (B == F) o[1] = F;
                if (D == H) o[2] = D;
                if (H == F) o[3] = F;
            }
            for (int k = 0; k < 4; ++k)
                if (o[k]) buf[(1 + 2 * y + (k >> 1)) * SLOT + 1 + 2 * x + (k & 1)] = ink(o[k], 128);
        }
        w *= 2; h *= 2;
    } else {
        unsigned sw = w, sh = h;
        if (w > SLOT - 2) w = SLOT - 2;
        if (h > SLOT - 2) h = SLOT - 2;
        for (unsigned y = 0; y < h; ++y) for (unsigned x = 0; x < w; ++x) {
            uint8_t e = img->pix[(y * sh / h) * sw + x * sw / w];
            if (e) buf[(1 + y) * SLOT + 1 + x] = ink(e, 128);
        }
    }
    for (unsigned y = 0; y < SLOT; ++y) for (unsigned x = 0; x < SLOT; ++x) {
        uint32_t *c = &buf[y * SLOT + x];
        if (*c >> 24) continue;
        static const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
        for (int k = 0; k < 4; ++k) {
            unsigned nx = x + (unsigned)dx[k], ny = y + (unsigned)dy[k];
            if (nx < SLOT && ny < SLOT && (buf[ny * SLOT + nx] >> 24) == 128) { *c = buf[ny * SLOT + nx] & 0xffffffu; break; }
        }
    }
    *ow = w;
    *oh = h;
}

const T3Tex *t3_sprite_tex(const DoomoImage *img, float uv[4])
{
    unsigned i, pick = SPRITE_SLOTS;
    ++sprite_clock;
    for (i = 0; i < SPRITE_SLOTS; ++i)
        if (slot[i].uid == img->uid && slot[i].pix == img->pix && img->uid) break;
    if (i == SPRITE_SLOTS) {
        for (i = 0; i < SPRITE_SLOTS; ++i)
            if (!pinned[i] && (pick == SPRITE_SLOTS || slot[i].used < slot[pick].used)) pick = i;
        if (pick == SPRITE_SLOTS) { exhausted = 1; return NULL; }
        i = pick;
        unsigned w, h;
        bake_sprite(img, &w, &h);
        slot[i].uid = img->uid;
        slot[i].pix = img->pix;
        slot[i].w = (uint16_t)w;
        slot[i].h = (uint16_t)h;
        t3_upload(sprites.tbp, ATLAS, (i % 8) * SLOT, (i / 8) * SLOT, SLOT, SLOT, buf, 1);
        ++uploads;
    }
    pinned[i] = 1;
    slot[i].used = sprite_clock;
    uv[0] = (float)((i % 8) * SLOT + 1);
    uv[1] = (float)((i / 8) * SLOT + 1);
    uv[2] = uv[0] + slot[i].w;
    uv[3] = uv[1] + slot[i].h;
    return &sprites;
}

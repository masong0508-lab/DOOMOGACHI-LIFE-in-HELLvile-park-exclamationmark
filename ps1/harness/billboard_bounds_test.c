/* Run the production billboard path after supplying projected GTE vertices.
 * A pitched, upright sprite can have a wider lower edge than upper edge: the
 * viewport test must preserve it when only the lower corner is on screen.
 * The independent reference uses a four-corner bounding box. No GTE accuracy
 * or frame-rate claim is made by this host-only test. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef BILLBOARD_SOURCE
#define BILLBOARD_SOURCE "../src/r3d.c"
#endif
#include BILLBOARD_SOURCE

typedef struct Projected { int x, y, z; } Projected;
static Projected projected[5];
static R3V inputs[5];
static int next_vertex, allocations, uploads, failures, checks, cases, lost_tiles;
static int expected_tx, expected_ty;
static uint32_t ordering[OT_LEN];
static POLY_FT4 packet;
static const char *case_name;

static void require(int ok, const char *what)
{
    ++checks;
    if (!ok) {
        if (failures < 12) printf("FAIL %s: %s\n", case_name, what);
        ++failures;
    }
}

void billboard_fixture_project(void *vertex)
{
    R3V *v = vertex;
    const Projected *p;
    if (next_vertex >= 5) abort();
    inputs[next_vertex].x = v->x;
    inputs[next_vertex].y = v->y;
    inputs[next_vertex].z = v->z;
    p = &projected[next_vertex++];
    v->sxy = (uint16_t)p->x | ((uint32_t)(uint16_t)p->y << 16);
    v->sz = p->z;
}

void *gfx_alloc(size_t bytes)
{
    require(bytes == sizeof packet, "wrong primitive size");
    require(allocations == 0, "duplicate sprite tile");
    ++allocations;
    return &packet;
}

int vram_image(const DoomoImage *image, int tx, int ty, TexRef *out)
{
    require(image->uid == 41, "wrong resident image");
    require(tx == expected_tx && ty == expected_ty, "changed tile/facing request");
    ++uploads;
    memset(out, 0, sizeof *out);
    out->u = 19; out->v = 27; out->clut = 0x1234; out->tpage = 0x5678;
    out->ok = 1;
    return 1;
}

static int reference_visible(void)
{
    int minx = projected[1].x, maxx = minx;
    int miny = projected[1].y, maxy = miny;
    if (projected[0].z < g_cam.clip_z || projected[0].z > g_cam.far_z)
        return 0;
    for (int i = 1; i <= 4; ++i) {
        const Projected *p = &projected[i];
        if (p->z < g_cam.clip_z || p->x <= -1000 || p->x >= 1000 ||
            p->y <= -1000 || p->y >= 1000)
            return 0;
        if (p->x < minx) minx = p->x;
        if (p->x > maxx) maxx = p->x;
        if (p->y < miny) miny = p->y;
        if (p->y > maxy) maxy = p->y;
    }
    return maxx >= g_cam.vx && minx < g_cam.vx + g_cam.vw &&
           maxy >= g_cam.vy && miny < g_cam.vy + g_cam.vh;
}

static void run_case(const char *name, const Projected corners[4], int flip, int semi,
                     int vx, int vy, int vw, int vh)
{
    static const uint8_t pixels[64 * 96];
    const DoomoImage img = { 64, 96, pixels, 41 };
    DoomoBillboard b;
    int visible, slot;
    case_name = name;
    ++cases;
    memset(&b, 0, sizeof b);
    b.img = &img;
    b.flags = (flip ? BB_FLIPX : 0) | (semi ? BB_TRANSLUCENT : 0);
    memset(&g_cam, 0, sizeof g_cam);
    g_cam.ca = g_cam.cp = 4096;
    g_cam.ot = ordering;
    g_cam.vx = vx; g_cam.vy = vy; g_cam.vw = vw; g_cam.vh = vh;
    g_cam.clip_z = 40; g_cam.near_z = 100; g_cam.far_z = 9000; g_cam.ot_shift = 3;
    projected[0] = (Projected){ 160, 120, 512 };
    memcpy(projected + 1, corners, 4 * sizeof *corners);
    visible = reference_visible();
    next_vertex = allocations = uploads = 0;
    expected_tx = flip << 8; expected_ty = 0;
    memset(ordering, 0xff, sizeof ordering);
    memset(&packet, 0, sizeof packet);
    r3_stats_reset();
    r3_billboard(&b, 100 << 16, 200 << 16, 16 << 16, 0x705030, R3F_NOFOG);
    if (visible && !allocations) ++lost_tiles;
    require(allocations == visible, "visible tile dropped or invisible tile emitted");
    require(uploads == visible, "visibility does not match texture request");
    require(g_r3stats.polys == visible, "polygon count does not match visibility");
    require(next_vertex == 5, "changed complete four-corner projection");
    if (!visible || !allocations) return;
    slot = (projected[0].z >> g_cam.ot_shift) - 2;
    require((ordering[slot] & 0xffffffu) == ((uintptr_t)&packet & 0xffffffu), "changed depth order");
    require(packet.code == (semi ? 0x2e : 0x2c), "changed transparency");
    require(packet.r0 == 0x30 && packet.g0 == 0x50 && packet.b0 == 0x70, "changed colour");
    require(packet.x0 == corners[0].x && packet.y0 == corners[0].y &&
            packet.x1 == corners[1].x && packet.y1 == corners[1].y &&
            packet.x2 == corners[2].x && packet.y2 == corners[2].y &&
            packet.x3 == corners[3].x && packet.y3 == corners[3].y, "changed geometry");
    /* Exclusive right/bottom UVs (u + tw, v + th): the GPU leaves out a
     * quad's last column and row, and the cache pads each tile (r3d.c). */
    require(packet.u0 == 19 && packet.v0 == 27 && packet.u1 == 83 && packet.v1 == 27 &&
            packet.u2 == 19 && packet.v2 == 123 && packet.u3 == 83 && packet.v3 == 123,
            "changed texture coordinates");
    require(packet.clut == 0x1234 && packet.tpage == 0x5678, "changed resident texture");
    require(inputs[1].z == 112 && inputs[2].z == 112 &&
            inputs[3].z == 16 && inputs[4].z == 16, "changed world heights");
}

int main(void)
{
    static const Projected regressions[][4] = {
        /* Upright 64x96 body, 200 world units ahead and 167 left/right,
         * eye 64 above its feet, looking down 22.5 degrees, H=242.
         * The farther lower edge moves inward across the viewport edge. */
        { {-119, -29, 1360}, {-29, -29, 1360}, {-70, 100, 1650}, {4, 100, 1650} },
        { {349, -29, 1360}, {439, -29, 1360}, {316, 100, 1650}, {390, 100, 1650} },
        { {-24, 42, 400}, {-1, 42, 400}, {-16, 156, 600}, {0, 156, 600} },
        { {320, 42, 400}, {344, 42, 400}, {319, 156, 600}, {335, 156, 600} },
        { {20, 12, 600}, {41, 12, 600}, {16, 57, 400}, {49, 57, 400} },
    };
    for (unsigned i = 0; i < sizeof regressions / sizeof regressions[0]; ++i)
        for (int flags = 0; flags < 4; ++flags)
            run_case("pitched lower edge", regressions[i], flags & 1, flags >> 1, 0, 0, 320, 240);
    /* Sweep edges of full and inset viewports, with wider and narrower lower
     * edges, reversed horizontal geometry and exact half-open boundaries. */
    for (int inset = 0; inset < 2; ++inset)
        for (int x = -160; x <= 400; x += 8)
            for (int y = -96; y <= 280; y += 8)
                for (int spread = -24; spread <= 24; spread += 24) {
                    Projected q[4] = {
                        {x, y, 600}, {x + 32, y + 1, 600},
                        {x - spread, y + 64, 400}, {x + 32 + spread, y + 65, 400}
                    };
                    run_case("viewport sweep", q, (x & 8) != 0, (y & 8) != 0,
                             inset ? 32 : 0, inset ? 24 : 0, inset ? 256 : 320, inset ? 192 : 240);
                }
    printf("PS1 billboard bounds: %d cases, %d checks, %d failures, %d visible tiles lost\n",
           cases, checks, failures, lost_tiles);
    return failures ? 1 : 0;
}

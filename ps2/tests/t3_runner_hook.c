/* Host runner hook for the GS town: the shared game runs as on the PS2,
 * plat_overworld builds the town packet and the host software GS draws
 * it; each runner "shot" also writes NAME.png.gs.ppm, the 640x480 frame
 * as the PS2 composes it (the indexed HUD over the town, index 0 clear).
 * Link with -Wl,--wrap=nat_png_write and ref_overworld.c renamed to
 * plat_overworld_soft. */
#include <stdio.h>
#include <string.h>
#include "h3_soft_gs.h"
#include "../src/town3d/t3_town.h"
#include "doomo/doomo.h"
#include "native.h"

void plat_overworld_soft(const DoomoOverworldView *v);
int __real_nat_png_write(const char *path, const uint8_t *pix, int w, int h, int zoom);
static H3Qword packet[T3_PACKET_QW];
static uint32_t town_frame[H3_W * H3_H];
static uint32_t built_at = 0xffffffffu;
static int ready;
static unsigned ticks;

void plat_overworld(const DoomoOverworldView *v)
{
    if (!ready) {
        h3soft_reset();
        t3_init(0x2000, (uint64_t)0x1c0 | (uint64_t)0x2 << 24);
        ready = 1;
    }
    if (!v || !v->map || !v->map->w) { plat_overworld_soft(v); return; }
    int w = v->vw > 0 ? v->vw : nat_w, h = v->vh > 0 ? v->vh : nat_h;
    int x = v->vw > 0 ? v->vx : 0, y = v->vh > 0 ? v->vy : 0;
    plat_rect(x, y, w, h, 0);
    H3Packet p;
    T3Stats st;
    h3_packet_reset(&p, packet, T3_PACKET_QW);
    t3_frame(&p, v, ticks++, &st);
    h3_finish(&p);
    h3soft_reset();
    if (p.overflow || !h3soft_run(packet, p.used)) fprintf(stderr, "town GS: bad packet\n");
    memcpy(town_frame, h3soft_frame, sizeof town_frame);
    built_at = doomo_frame_count();
}

int __wrap_nat_png_write(const char *path, const uint8_t *pix, int w, int h, int zoom)
{
    int ok = __real_nat_png_write(path, pix, w, h, zoom);
    if (built_at + 1 >= doomo_frame_count() && built_at <= doomo_frame_count() && w * 2 == H3_W && h * 2 == H3_H) {
        char name[600];
        snprintf(name, sizeof name, "%s.gs.ppm", path);
        FILE *f = fopen(name, "wb");
        if (!f) return ok;
        fprintf(f, "P6\n%d %d\n255\n", H3_W, H3_H);
        for (int y = 0; y < H3_H; ++y) for (int x = 0; x < H3_W; ++x) {
            uint8_t i = pix[(y / 2) * w + x / 2], rgb[3];
            if (i) palette_rgb(i, &rgb[0], &rgb[1], &rgb[2]);
            else { uint32_t c = town_frame[y * H3_W + x]; rgb[0] = (uint8_t)c; rgb[1] = (uint8_t)(c >> 8); rgb[2] = (uint8_t)(c >> 16); }
            fwrite(rgb, 1, 3, f);
        }
        fclose(f);
    }
    return ok;
}

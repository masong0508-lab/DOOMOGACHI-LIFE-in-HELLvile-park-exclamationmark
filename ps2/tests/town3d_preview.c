/* Host preview of the PS2 GS town. For each named view it draws the
 * shipping indexed town (ref_overworld.c, shown 2x as the PS2 presents
 * it) and the GS town (the real GIF packet through the host software GS)
 * and writes them side by side as a 1280x480 PPM. It prints the per-view
 * triangle, vertex, transform, packet and GS fill counts, and fails if a
 * packet does not parse or a view is over budget.
 * Usage: town3d_preview OUTDIR [view-name] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "h3_soft_gs.h"
#include "../src/town3d/t3_town.h"
#include "doomo/doomo.h"
#include "doomo/actor.h"
#include "doomo/sprites.h"
#include "doomo/portrait.h"
#include "native.h"

void plat_overworld(const DoomoOverworldView *v);   /* the indexed town */
static H3Qword packet[T3_PACKET_QW];
static DoomoBillboard bb[160];
static int nbb;
static uint8_t sheet[H3_H][2 * H3_W][3];

static uint32_t pal(uint8_t i)
{
    uint16_t c = doomo_palette[i];
    return ((c & 31) << 3) | (((c >> 5) & 31) << 3) << 8 | (((c >> 10) & 31) << 3) << 16;
}

static void add(int x, int y, int z, const DoomoImage *im, int flags)
{
    if (!im || nbb >= 160) return;
    bb[nbb++] = (DoomoBillboard){(fix16)(x * 65536), (fix16)(y * 65536), (fix16)(z * 65536), im, 256, (uint8_t)flags, 0};
}

static int prop_spr(int type, int *flags)
{
    *flags = BB_SHADOW;
    switch (type) {
    case THING_PROP_TREE: return SPR_TREE;
    case THING_PROP_LAMP: return SPR_LAMP;
    case THING_PROP_BENCH: return SPR_BENCH;
    case THING_PROP_FOUNTAIN: return SPR_FOUNTAIN;
    case THING_PROP_BARREL: return SPR_BARREL;
    case THING_PROP_SKULLS: return SPR_SKULL_PILE;
    case THING_PROP_TORCH: *flags = BB_FULLBRIGHT; return SPR_TORCH;
    case THING_PROP_SIGN: return SPR_SIGN;
    case THING_PROP_FLOWERS: *flags = 0; return SPR_FLOWER_BED;
    case THING_PROP_MAILBOX: return SPR_MAILBOX;
    default: return -1;
    }
}

typedef struct { const char *name; int map, cx, cy, daylight, crowd, tint, tint_level; } View;

int main(int argc, char **argv)
{
    static const View views[] = {
        {"plaza_day", MAPID_HAHALAND, 34 * 64 + 32, 22 * 64, 15, 6, 0, 0},
        {"plaza_dusk", MAPID_HAHALAND, 34 * 64 + 32, 22 * 64, 9, 6, 0, 0},
        {"plaza_night", MAPID_HAHALAND, 34 * 64 + 32, 22 * 64, 4, 6, 0, 0},
        {"shops", MAPID_HAHALAND, 40 * 64, 17 * 64, 14, 5, 0, 0},
        {"houses", MAPID_HAHALAND, 10 * 64, 9 * 64, 13, 3, 0, 0},
        {"pier", MAPID_HAHALAND, 38 * 64 + 64, 56 * 64, 14, 4, 0, 0},
        {"crowd", MAPID_HAHALAND, 30 * 64, 32 * 64, 15, 24, 0, 0},
        {"hellvile", MAPID_HELLVILE, 30 * 64, 26 * 64, 11, 6, TINT_PURPLE, 4},
        {"hellvile_shacks", MAPID_HELLVILE, 8 * 64, 42 * 64, 11, 6, TINT_PURPLE, 4},
        {"invaded", MAPID_HAHALAND_INVADED, 34 * 64 + 32, 22 * 64, 11, 6, TINT_RED, 4},
    };
    const char *outdir = argc > 1 ? argv[1] : ".";
    const char *only = argc > 2 ? argv[2] : NULL;
    NatOptions no = {.w = 320, .h = 240, .quiet = 1, .seed = 0x5eed1234u};
    nat_init(&no);
    doomo_init();
    h3soft_reset();
    unsigned end = t3_init(0x2000, (uint64_t)0x1c0 | (uint64_t)0x2 << 24);
    printf("town textures and sprite cache: %u blocks (%u KiB)\n", end - 0x2000, (end - 0x2000) / 4);
    int bad = 0;
    for (unsigned n = 0; n < sizeof views / sizeof views[0]; ++n) {
        const View *v = &views[n];
        if (only && strcmp(only, v->name)) continue;
        map_load(v->map);
        nbb = 0;
        const DoomoMapDef *d = doomo_map.def;
        for (int i = 0; i < d->thing_count; ++i) {
            int fl, s = prop_spr(d->things[i].type, &fl);
            if (s < 0) continue;
            int x = d->things[i].x * 64 + 32, y = d->things[i].y * 64 + 32;
            if (abs(x - v->cx) > 800 || abs(y - v->cy) > 900) continue;
            add(x, y + 8, doomo_map.cells[d->things[i].y * doomo_map.w + d->things[i].x].floor_h * 8,
                sprite_image(s, 0), fl);
        }
        /* residents around the focus, the player at it */
        for (int r = 0; r < v->crowd; ++r) {
            int ang = r * 2399, dist = r ? 50 + (r * 37) % 260 : 0;
            int x = v->cx + (int)(dist * __builtin_cos(ang / 1000.0)), y = v->cy + (int)(dist * __builtin_sin(ang / 1000.0) * 0.7);
            int cx = x >> 6, cy = y >> 6;
            if ((unsigned)cx >= doomo_map.w || (unsigned)cy >= doomo_map.h || doomo_map.cells[cy * doomo_map.w + cx].wall) continue;
            const DoomoImage *im = bodyspr_image(r % 24, r & 3, (r >> 2) & 1);
            add(x, y, doomo_map.cells[cy * doomo_map.w + cx].floor_h * 8, im, BB_SHADOW | ((r & 4) ? BB_FLIPX : 0));
        }
        DoomoOverworldView ov = {&doomo_map, (fix16)(v->cx * 65536), (fix16)(v->cy * 65536), 0, 0, 320, 240,
                                 bb, nbb, (uint8_t)v->daylight, (uint8_t)v->tint, (uint8_t)v->tint_level, 40};
        memset(nat_fb, 0, 320 * 240);
        plat_overworld(&ov);
        for (int y = 0; y < H3_H; ++y) for (int x = 0; x < H3_W; ++x) {
            uint32_t c = pal(nat_fb[(y / 2) * 320 + x / 2]);
            for (int k = 0; k < 3; ++k) sheet[y][x][k] = (uint8_t)(c >> (8 * k));
        }
        H3Packet p;
        T3Stats st;
        h3_packet_reset(&p, packet, T3_PACKET_QW);
        clock_t t0 = clock();
        int frames = getenv("T3_FRAMES") ? atoi(getenv("T3_FRAMES")) : 3;
        if (frames < 1 || frames > 10000) return 2;
        for (int warm = 0; warm < frames; ++warm) { h3_packet_reset(&p, packet, T3_PACKET_QW); t3_frame(&p, &ov, 600 + warm, &st); }
        clock_t t1 = clock();
        h3_finish(&p);
        h3soft_reset();
        if (p.overflow || !h3soft_run(packet, p.used)) { fprintf(stderr, "%s: bad packet\n", v->name); bad = 1; }
        if (st.triangles > 9000 || p.used > T3_PACKET_QW - 1024) { fprintf(stderr, "%s: over the town budget\n", v->name); bad = 1; }
        printf("%-12s tris %5u clipped %3u verts %6u xforms %5u sprites %3u particles %3u props %u shadows %u qwords %6u fill %7lu px (%.2f screens) host %.2f ms\n",
               v->name, st.triangles, st.clipped, st.vertices, st.transforms, st.sprites, st.particles, st.props3d, st.shadows, p.used,
               h3soft_pixels, h3soft_pixels / (double)(H3_W * H3_H), (t1 - t0) * 1000.0 / CLOCKS_PER_SEC / frames);
        for (int y = 0; y < H3_H; ++y) for (int x = 0; x < H3_W; ++x) {
            uint32_t c = h3soft_frame[y * H3_W + x];
            for (int k = 0; k < 3; ++k) sheet[y][H3_W + x][k] = (uint8_t)(c >> (8 * k));
        }
        char path[512];
        snprintf(path, sizeof path, "%s/%s.ppm", outdir, v->name);
        FILE *f = fopen(path, "wb");
        if (!f) return 2;
        fprintf(f, "P6\n%d %d\n255\n", 2 * H3_W, H3_H);
        fwrite(sheet, 1, sizeof sheet, f);
        fclose(f);
    }
    return bad;
}

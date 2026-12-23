/* saturn/src/regions.c - read the program's disc regions before the core starts (docs/SATURN.md section 6; the layout
 * is saturn/saturn.ld): cd/LOW.BIN (the core's resident code) and cd/DATA.BIN (its const data) to the low work RAM,
 * cd/SND.BIN (the packed art and part icons) to the sound RAM. The scene overlays come later (overlay.c). Reads go
 * through a buffer in the high work RAM, so no DMA ever touches the low work RAM or the B-bus: the 3D view's quad
 * buffer, unused this early (sat_view3d_scratch()). */
#include <jo/jo.h>
#include "sat.h"

extern char _sat_low_start[], _sat_low_end[], _sat_data_start[], _sat_data_end[];
extern char _sat_snd_start[], _sat_snd_end[];
extern char _sat_lwbss_start[], _sat_lwbss_end[];

#define BOUNCE 16384u                       /* bytes */
static uint32_t *bounce;

static int load(const char *name, char *dst, char *end, int words)
{
    jo_file f;
    uint32_t want = (uint32_t)(end - dst), got = 0;
    if (!want) return 1;
    if (!jo_fs_open(&f, name)) return 0;
    while (got < want) {
        uint32_t n = want - got < BOUNCE ? want - got : BOUNCE;
        int r = jo_fs_read_next_bytes(&f, (char *)bounce, n);
        if (r <= 0) break;
        if (words) {                        /* the sound RAM: 16-bit writes */
            volatile uint16_t *d = (volatile uint16_t *)(void *)(dst + got);
            const uint16_t *b = (const uint16_t *)(const void *)bounce;
            int k;
            for (k = 0; k < (r + 1) / 2; k++) d[k] = b[k];
        } else {
            memcpy(dst + got, bounce, (uint32_t)r);
        }
        got += (uint32_t)r;
        jo_printf(2, 26, "Loading %s %d%%  ", name, (int)(got / (want / 100u + 1u)));
        jo_core_run_frame();                /* (also keeps the watchdog of a debug build quiet) */
    }
    jo_fs_close(&f);
    return got == want;
}

int sat_regions_load(const char **why)
{
    unsigned bytes, epoch;
    bounce = (uint32_t *)sat_view3d_scratch(&bytes, &epoch);
    if (bytes < BOUNCE) { *why = "No room to read the disc."; return 0; }
    if (!load("LOW.BIN", _sat_low_start, _sat_low_end, 0)) { *why = "Could not read LOW.BIN from the disc."; return 0; }
    if (!load("DATA.BIN", _sat_data_start, _sat_data_end, 0)) { *why = "Could not read DATA.BIN from the disc."; return 0; }
    if (!load("SND.BIN", _sat_snd_start, _sat_snd_end, 1)) { *why = "Could not read SND.BIN from the disc."; return 0; }
    memset(_sat_lwbss_start, 0, (uint32_t)(_sat_lwbss_end - _sat_lwbss_start));   /* the low RAM's buffers */
    jo_cpu_cache_purge();                   /* code was written as data */
    return 1;
}

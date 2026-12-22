/* saturn/src/regions.c - read the program's two disc regions before the core starts (docs/SATURN.md section 6;
 * the layout is saturn/saturn.ld): cd/LOW.BIN to the low work RAM (core code) and cd/CART.BIN to the 4 MB RAM
 * cartridge (core const data and the bigger scene families' code). Reads go through a small buffer in the high
 * work RAM, so no DMA ever touches the low work RAM or the A-bus. */
#include <jo/jo.h>
#include "sat.h"

extern char _sat_low_start[], _sat_low_end[], _sat_cart_start[], _sat_cart_end[];
extern char _sat_cart_bss_start[], _sat_cart_bss_end[];

#define CART_ENABLE (*(volatile unsigned short *)0x257EFFFE)
#define CART_ID     (*(volatile unsigned char *)0x24FFFFFF)
#define SCU_ASR0    (*(volatile unsigned int *)0x25FE00B0)
#define SCU_AREF    (*(volatile unsigned int *)0x25FE00B8)

static uint32_t bounce[8192];               /* 32 KB */

static int load(const char *name, char *dst, char *end)
{
    jo_file f;
    uint32_t want = (uint32_t)(end - dst), got = 0;
    if (!want) return 1;
    if (!jo_fs_open(&f, name)) return 0;
    while (got < want) {
        uint32_t n = want - got < sizeof(bounce) ? want - got : sizeof(bounce);
        int r = jo_fs_read_next_bytes(&f, (char *)bounce, n);
        if (r <= 0) break;
        memcpy(dst + got, bounce, (uint32_t)r);
        got += (uint32_t)r;
        jo_printf(2, 26, "Loading %s %d%%  ", name, (int)(got / (want / 100u + 1u)));
        jo_core_run_frame();                /* (also keeps the watchdog of a debug build quiet) */
    }
    jo_fs_close(&f);
    return got == want;
}

int sat_regions_load(const char **why)
{
    if ((uint32_t)_sat_cart_end != (uint32_t)_sat_cart_start) {
        volatile uint32_t *probe = (volatile uint32_t *)0x22400000u;
        CART_ENABLE = 1;
        SCU_ASR0 = 0x23301FF0u;            /* A-bus timings and refresh for the DRAM cartridge (Jo's values) */
        SCU_AREF = 0x00000013u;
        probe[0] = 0x5A7C0DE1u; probe[1] = 0x12345678u;
        if (CART_ID != 0x5C || probe[0] != 0x5A7C0DE1u || probe[1] != 0x12345678u) {
            static char msg[64];
            jo_sprintf(msg, "Needs the 4 MB RAM cartridge (id %x, ram %x).", (unsigned)CART_ID, (unsigned)probe[0]);
            *why = msg;
            return 0;
        }
    }
    memset(_sat_cart_bss_start, 0, (uint32_t)(_sat_cart_bss_end - _sat_cart_bss_start));
    if (!load("LOW.BIN", _sat_low_start, _sat_low_end)) { *why = "Could not read LOW.BIN from the disc."; return 0; }
    if (!load("CART.BIN", _sat_cart_start, _sat_cart_end)) { *why = "Could not read CART.BIN from the disc."; return 0; }
    jo_cpu_cache_purge();                   /* code was written as data */
    return 1;
}

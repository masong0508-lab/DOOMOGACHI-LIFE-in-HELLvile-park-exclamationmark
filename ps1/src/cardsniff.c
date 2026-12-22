/* cardsniff.c - the names on the memory card in slot 1 (plat_ext.h
 * plat_card_sniff: the pet smells them, core/src/pet_extra.inc).
 *
 * Reads the directory through the BIOS (firstfile / nextfile) and nothing
 * else: no file is opened, written or erased. */
#include <string.h>
#include <psxapi.h>
#include <psxgpu.h>
#include "ps1.h"
#include "doomo/plat_ext.h"

extern volatile uint32_t g_io_beat;             /* memcard.c: the harness heartbeat */

int plat_card_sniff(char (*names)[21], int cap)
{
    struct DIRENTRY e;
    int n = 0, tries;
    if (!names || cap <= 0) return -1;
    gfx_busy_banner("Checking MEMORY CARD...");
    DrawSync(0);
    audio_hw_hush(1);
    g_io_beat++;
    for (tries = 0; tries < 2 && !n; tries++) {
        if (tries) _bu_init();                  /* a card put in after boot: scan once more */
        if (!firstfile("bu00:*", &e)) continue;
        do {
            memcpy(names[n], e.name, 20);
            names[n][20] = 0;
            n++;
        } while (n < cap && nextfile(&e));
    }
    audio_hw_hush(0);
    g_io_beat++;
    gfx_busy_end();
    dbg("memcard: sniffed %d files\n", n);
    return n;
}

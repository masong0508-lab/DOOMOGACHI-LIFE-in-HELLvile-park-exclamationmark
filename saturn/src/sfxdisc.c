/* saturn/src/sfxdisc.c - the sound effect PCM, read from the disc (docs/SATURN.md section 6, S3b; the PS1's way:
 * ps1/src/sfxdisc.c).
 *
 * core/gen/sfx_data.c's 47 KB PCM array is not linked (DOOMO_SFX_ON_DISC): ps1/tools/sfxbin.py writes it to
 * cd/SFX.BIN (signed 8-bit bytes: no byte order), and the core's audio_sfx_pcm() asks plat_sfx_pcm() for one effect.
 * Today the only reader is the Library jukebox's waveform, one small read when the selection changes. S7 will copy
 * the whole file to the SCSP's sound RAM once at boot (as the PS1 fills SPU RAM) and play from there.
 *
 * The window holds the sectors that cover one effect (the longest is 2,836 bytes: at most 3 sectors). The pointer is
 * valid until the next call. */
#include <jo/jo.h>
#include "sat.h"
#include "doomo/audio.h"

#define SECTOR   2048u
#define WIN_SECT 3u

static uint32_t s_win[WIN_SECT * SECTOR / 4];
static int      s_have = -1;             /* first sector in the window, -1 none */
static unsigned s_have_n;
static int      s_missing;               /* SFX.BIN could not be opened */

const int8_t *plat_sfx_pcm(uint32_t offset, uint32_t len)
{
    uint32_t first = offset / SECTOR, last = (offset + len - 1) / SECTOR, n = last - first + 1;
    jo_file f;
    int ok;
    if (!len || n > WIN_SECT || s_missing) return NULL;
    if (!(s_have >= 0 && (uint32_t)s_have <= first && (uint32_t)s_have + s_have_n > last)) {
        s_have = -1;
        if (!jo_fs_open(&f, "SFX.BIN")) { s_missing = 1; plat_log("sfx: SFX.BIN missing"); return NULL; }
        ok = (!first || jo_fs_seek_forward(&f, first * SECTOR)) && jo_fs_read_exact(&f, s_win, n * SECTOR);
        jo_fs_close(&f);
        if (!ok) return NULL;
        s_have = (int)first;
        s_have_n = n;
    }
    return (const int8_t *)s_win + (offset - (uint32_t)s_have * SECTOR);
}

/* saturn/src/txtload.c - the story text packs on the Saturn (docs/SATURN.md section 6, S3b; the PS1's way:
 * ps1/src/txtload.c).
 *
 * The packs are not linked (saturn/Makefile drops core/gen/text_*.c): `textpack.py --bin-be` writes them to
 * cd/TEXT.BIN with every number big-endian, and this file reads the ones the story needs into resident windows, so a
 * line can be decoded from any scene:
 *
 *   slot E  12 KB  the episode / Feast / legacy pack (and a chapter-common pack too big for slot C)
 *   slot S   8 KB  the side pack
 *   slot C   2 KB  the chapter-common pack (objectives, idle lines: read while an episode runs)
 *
 * TEXT.BIN: sector 0 = {u32 'TEXT', u32 n, n x {u32 sector, u32 bytes}, then n more for Spanish (0, 0 = none)}, then
 * the packs at sector boundaries. txt_plat_load() is called by core/src/txt.c when a pack is not live: one read of
 * 4-12 KB at a story boundary. */
#include <jo/jo.h>
#include "sat.h"
#include "doomo/txt.h"
#include "doomo/lang.h"

#define SECTOR    2048u
#define SLOT_E    (12u * 1024u)
#define SLOT_S    (8u * 1024u)
#define SLOT_C    (2u * 1024u)
#define TXT_MAGIC 0x54584554u           /* "TEXT" (big-endian in --bin-be) */

static uint32_t win_e[SLOT_E / 4], win_s[SLOT_S / 4], win_c[SLOT_C / 4];
static int16_t  live[3] = { -1, -1, -1 };     /* pack in slot E / S / C */
static uint8_t  live_es[3];                    /* the slot holds the Spanish version */
static int      state;                         /* 0 = directory not read, 1 = ready, -1 = TEXT.BIN missing or stale */
static uint16_t s_sector[TXT_PACK_MAX], s_sector_es[TXT_PACK_MAX], s_bytes_es[TXT_PACK_MAX];

static int read_at(uint32_t offset, void *dst, uint32_t nbytes)
{
    jo_file f;
    int ok;
    if (!jo_fs_open(&f, "TEXT.BIN")) return 0;
    ok = (!offset || jo_fs_seek_forward(&f, offset)) && jo_fs_read_exact(&f, dst, nbytes);
    jo_fs_close(&f);
    return ok;
}

static int find_text_bin(void)
{
    const uint32_t *h = win_s;          /* sector 0 lands in slot S for a moment */
    unsigned i, base;
    if (state) return state > 0;
    state = -1;
    if (!read_at(0, win_s, SECTOR) || h[0] != TXT_MAGIC || h[1] != doomo_txt_npacks) {
        plat_log("txt: TEXT.BIN missing or stale");
        return 0;
    }
    for (i = 0; i < doomo_txt_npacks && i < TXT_PACK_MAX; i++) {
        s_sector[i] = (uint16_t)h[2 + i * 2];
        if (h[3 + i * 2] != doomo_txt_pack_bytes[i]) {
            plat_log("txt: TEXT.BIN does not match this build");
            return 0;
        }
    }
    base = 2 + doomo_txt_npacks * 2;
    for (i = 0; i < doomo_txt_npacks && i < TXT_PACK_MAX && base + i * 2 + 1 < SECTOR / 4; i++) {
        s_sector_es[i] = (uint16_t)h[base + i * 2];
        s_bytes_es[i] = (uint16_t)h[base + 1 + i * 2];
    }
    live[1] = -1;                        /* slot S held the directory */
    state = 1;
    return 1;
}

static int want_es(int pack)
{
    return pack < TXT_PACK_MAX && s_bytes_es[pack] && lang_get() == LANG_ES;
}

const uint8_t *txt_plat_pack(int pack)
{
    int es;
    if (pack < 0) return NULL;
    es = want_es(pack);
    if (live[0] == pack && live_es[0] == es) return (const uint8_t *)win_e;
    if (live[1] == pack && live_es[1] == es) return (const uint8_t *)win_s;
    if (live[2] == pack && live_es[2] == es) return (const uint8_t *)win_c;
    return NULL;
}

int txt_plat_load(int pack)
{
    int s, es;
    uint32_t n, bytes, cap;
    if (pack < 0 || pack >= (int)doomo_txt_npacks) return 0;
    if (txt_plat_pack(pack)) return 1;
    if (!find_text_bin()) return 0;
    es = want_es(pack);
    bytes = es ? s_bytes_es[pack] : doomo_txt_pack_bytes[pack];
    n = (bytes + SECTOR - 1) / SECTOR;
    s = doomo_txt_pack_kinds[pack] == TXT_KIND_SIDE ? 1 :
        (doomo_txt_pack_kinds[pack] == TXT_KIND_COMMON && n * SECTOR <= SLOT_C) ? 2 : 0;
    if (s == 1 && n * SECTOR > SLOT_S) s = 0;   /* a big Spanish side pack takes the episode slot */
    cap = s == 1 ? SLOT_S : s == 2 ? SLOT_C : SLOT_E;
    if (bytes > cap) {
        plat_log("txt: a pack does not fit its slot");
        return 0;
    }
    live[s] = -1;
    if (!read_at((uint32_t)(es ? s_sector_es[pack] : s_sector[pack]) * SECTOR, s == 1 ? win_s : s == 2 ? win_c : win_e,
                 bytes)) {
        plat_log("txt: TEXT.BIN read error");
        return 0;
    }
    live[s] = (int16_t)pack;
    live_es[s] = (uint8_t)es;
    return 1;
}

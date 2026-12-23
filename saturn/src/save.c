/* saturn/src/save.c - saves in the Saturn's backup RAM (docs/SATURN.md section 9, phase S8).
 *
 * Files: DOOMO_00 (story), DOOMO_01 (free play), DOOMO_CF (the 48-byte machine config record). The internal backup
 * RAM first (32 KB for every game on the console), then a backup cartridge when one is present and the internal
 * memory is full. The core streams a save through a small window (plat_save_scratch); here the stream fills one
 * 32 KB buffer in the low work RAM, written to the backup RAM in one go and checked against it (the BIOS's own
 * verify), so a slot is either the new save or what the BIOS reports as broken (which the core reads as no save).
 * A save over 32 KB fails cleanly: the core says so on screen. Loads read the file into the same buffer.
 *
 * Jo Engine's backup calls allocate the BIOS library's 24 KB with jo_malloc(); that comes from a zone given here,
 * in the low work RAM, because the high work RAM's heap is 16 KB. Reads go straight to the BIOS's read call into the
 * buffer (Jo Engine's load allocates a copy of the file). */
#include <string.h>
#include <jo/jo.h>
#include "sat.h"
#include "doomo/doomo.h"
#include "doomo/save.h"
#include "doomo/plat_ext.h"

#define LW __attribute__((section(".sat_lwbss.save"), aligned(4)))
#define BUF_MAX 32768u

static uint8_t  buf[BUF_MAX] LW;              /* the save being written, or the file last read */
static uint8_t  heap[26 * 1024] LW;           /* Jo Engine's backup library and work space (jo_malloc) */
static int      mounted, cart;                /* internal memory mounted; a backup cartridge mounted too */
static int      cached = -1;                  /* the slot whose file is in buf (-1: none) */
static uint32_t cached_size;
static int      w_slot = -1;                  /* the stream being written */
static uint32_t w_size, w_got;

/* the BIOS backup library's read call (Jo Engine's backup.c: JO_BACKUP_DRIVER_READ, function 20) */
#define BUP_FN(i)  (*(unsigned int *)((*(volatile unsigned int *)0x6000354) + (i)))
#define BUP_READ(dev, name, out) ((int (*)(unsigned int, unsigned char *, volatile unsigned char *))BUP_FN(20))(dev, name, out)

static char *name_of(int slot)
{
    static char n[3][9] = { "DOOMO_00", "DOOMO_01", "DOOMO_CF" };
    return n[slot < 0 || slot > 2 ? 2 : slot];
}

static int mount(void)
{
    if (!mounted) {
        jo_add_memory_zone(heap, sizeof(heap));
        jo_malloc_set_slow_memory_first(true);
        mounted = jo_backup_mount(JoInternalMemoryBackup) ? 1 : 0;
        {   /* a backup cartridge: its id at the cartridge port's last byte (0x21 to 0x24: 4 to 32 Mbit); mounting
             * none is an error that stops a debug build */
            uint8_t id = *(volatile uint8_t *)0x24FFFFFF;
            cart = mounted && id >= 0x21 && id <= 0x24 && jo_backup_mount(JoCartridgeMemoryBackup) ? 1 : 0;
        }
        jo_malloc_set_slow_memory_first(false);
        if (!mounted) mounted = -1;
    }
    return mounted > 0;
}

/* where the file is: 0 internal, 1 cartridge, -1 nowhere */
static int find(int slot, uint32_t *size)
{
    unsigned int bytes = 0, blocks = 0;
    if (!mount()) return -1;
    if (jo_backup_file_exists(JoInternalMemoryBackup, name_of(slot)) &&
        jo_backup_get_file_size(JoInternalMemoryBackup, name_of(slot), &bytes, &blocks)) {
        *size = bytes;
        return 0;
    }
    if (cart && jo_backup_file_exists(JoCartridgeMemoryBackup, name_of(slot)) &&
        jo_backup_get_file_size(JoCartridgeMemoryBackup, name_of(slot), &bytes, &blocks)) {
        *size = bytes;
        return 1;
    }
    return -1;
}

/* the slot's file into buf; 0 = no file, too big or unreadable */
static int load(int slot)
{
    uint32_t size = 0;
    int dev, st;
    if (cached == slot) return 1;
    cached = -1;
    if ((dev = find(slot, &size)) < 0 || size == 0 || size > BUF_MAX) return 0;
    jo_core_disable_reset();
    st = BUP_READ((unsigned int)dev, (unsigned char *)name_of(slot), buf);
    jo_core_enable_reset();
    if (st != 0) return 0;
    cached = slot;
    cached_size = size;
    return 1;
}

/* buf[0, size) as the slot's file: the internal memory, else the cartridge; the other copy goes */
static int store(int slot, uint32_t size)
{
    static char comment[] = "BOREagotch";     /* 10 characters at most */
    int ok;
    cached = -1;
    if (!mount() || size == 0 || size > BUF_MAX) return 0;
    ok = jo_backup_save_file_contents(JoInternalMemoryBackup, name_of(slot), comment, buf, size);
    if (ok && cart) jo_backup_delete_file(JoCartridgeMemoryBackup, name_of(slot));
    if (!ok && cart) {
        ok = jo_backup_save_file_contents(JoCartridgeMemoryBackup, name_of(slot), comment, buf, size);
        if (ok) jo_backup_delete_file(JoInternalMemoryBackup, name_of(slot));
    }
    if (!ok) return 0;
    /* read it back and compare (the BIOS's verify needs the same bytes in RAM, so a second read is simplest) */
    {
        static uint32_t sum0;
        uint32_t i, s = 0;
        for (i = 0; i < size; i++) s = s * 31u + buf[i];
        sum0 = s;
        if (!load(slot) || cached_size != size) return 0;
        for (s = 0, i = 0; i < size; i++) s = s * 31u + buf[i];
        if (s != sum0) { cached = -1; return 0; }
    }
    return 1;
}

/* ---- the core's calls (platform.h, plat_ext.h) ---------------------------------------------------------------- */

void *plat_save_scratch(uint32_t *cap)
{
    static uint8_t win[DOOMO_SAVE_STREAM_MIN] __attribute__((aligned(8)));
    if (cap) *cap = (uint32_t)sizeof(win);
    return win;
}

int plat_save_stream_begin(int slot, uint32_t size)
{
    if (slot < 0 || slot > 1 || size == 0 || size > BUF_MAX) return 0;
    cached = -1;
    w_slot = slot;
    w_size = size;
    w_got = 0;
    return 1;
}

int plat_save_stream_write(const void *data, uint32_t n)
{
    if (w_slot < 0 || w_got + n > w_size) return 0;
    memcpy(buf + w_got, data, n);
    w_got += n;
    return 1;
}

int plat_save_stream_end(int commit)
{
    int slot = w_slot, ok;
    w_slot = -1;
    if (slot < 0) return 0;
    if (!commit || w_got != w_size) { cached = -1; return 0; }
    ok = store(slot, w_size);
    return ok;
}

int plat_save_read_at(int slot, uint32_t offset, void *data, uint32_t n, uint32_t *size)
{
    if (size) *size = 0;
    if (slot < 0 || slot > 1 || !load(slot)) return 0;
    if (size) *size = cached_size;
    if (offset + n > cached_size) return 0;
    memcpy(data, buf + offset, n);
    return 1;
}

int plat_save_write(int slot, const void *data, uint32_t size)
{
    if (slot < 0 || slot > 1 || size == 0 || size > BUF_MAX) return 0;
    memcpy(buf, data, size);
    return store(slot, size);
}

int plat_save_read(int slot, void *data, uint32_t cap, uint32_t *size)
{
    uint32_t n;
    if (size) *size = 0;
    if (slot < 0 || slot > 1 || !load(slot)) return 0;
    n = cached_size < cap ? cached_size : cap;     /* as the PS1's card files: at most cap bytes (a header peek) */
    memcpy(data, buf, n);
    if (size) *size = n;
    return 1;
}

int plat_save_erase(int slot)
{
    if (slot < 0 || slot > 1) return 0;
    cached = -1;
    if (!mount()) return 0;
    if (jo_backup_file_exists(JoInternalMemoryBackup, name_of(slot)))
        jo_backup_delete_file(JoInternalMemoryBackup, name_of(slot));
    if (cart && jo_backup_file_exists(JoCartridgeMemoryBackup, name_of(slot)))
        jo_backup_delete_file(JoCartridgeMemoryBackup, name_of(slot));
    return 1;
}

int plat_config_read(uint8_t *dst, uint32_t cap)
{
    uint32_t n;
    if (w_slot >= 0 || !load(2)) return 0;
    n = cached_size < cap ? cached_size : cap;
    memcpy(dst, buf, n);
    return (int)n;
}

int plat_config_write(const uint8_t *src, uint32_t len)
{
    if (len == 0 || len > PLAT_CONFIG_MAX || w_slot >= 0) return 0;   /* (not inside a save's stream: one buffer) */
    memcpy(buf, src, len);
    return store(2, len);
}

#ifdef SAT_BKTEST
/* a test build only: each step of a save on the text screen before the game starts */
void sat_save_selftest(void)
{
    static const uint8_t pat[100] = { 1, 2, 3, 4, 5 };
    uint8_t back[100];
    uint32_t sz = 0;
    int k;
    jo_printf(2, 8, "bk: mount...");
    for (k = 0; k < 30; k++) jo_core_run_frame();
    jo_printf(2, 8, "bk: mount %d cart %d   ", mount(), cart);
    for (k = 0; k < 30; k++) jo_core_run_frame();
    jo_printf(2, 10, "bk: free %d blocks   ", jo_backup_get_free_block_count(JoInternalMemoryBackup));
    for (k = 0; k < 30; k++) jo_core_run_frame();
    jo_printf(2, 12, "bk: write...");
    for (k = 0; k < 30; k++) jo_core_run_frame();
    jo_printf(2, 12, "bk: write %d   ", plat_save_write(1, pat, sizeof(pat)));
    for (k = 0; k < 30; k++) jo_core_run_frame();
    cached = -1;
    jo_printf(2, 14, "bk: read %d size %d first %d   ", plat_save_read(1, back, sizeof(back), &sz), (int)sz, back[0]);
    for (k = 0; k < 240; k++) jo_core_run_frame();
}
#endif

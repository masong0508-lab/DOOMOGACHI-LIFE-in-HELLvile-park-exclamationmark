/* save_flash.c - plat_save_*() on the cartridge's 128 KB FLASH
 * (owner: gba). Low-level chip routines: flash_ram.c, run from a copy
 * on the stack (G0, task #78; flash_int.h).
 *
 * Layout (platform.h / save.h):
 *   slot 0 (story)     0x00000 .. 0x09FFF   40 KB
 *   slot 1 (free play) 0x0A000 .. 0x1FFFF   88 KB (crosses the 64 KB bank)
 * The last 12 bytes of each slot are a trailer written LAST:
 *   "DMSV", size (LE32), ~size (LE32)
 * so a slot only reads back as valid once every data byte is programmed
 * and verified. Writing first erases the trailer sector (the old save is
 * gone from that moment - the core only writes after a successful
 * serialise), then erases and programs only the 4 KB sectors the data
 * needs, verifying every byte. Capacity per slot is therefore the slot
 * size minus 12 bytes. On a 64 KB chip slot 1 shrinks to what fits.
 *
 * The core streams its saves (platform.h): plat_save_scratch() (bigbuf.c)
 * offers only 17 KB, less than a slot, so save_game() sizes the save
 * first, then calls plat_save_stream_begin(size) / _write(chunk)... /
 * _end(commit) with the same steps as plat_save_write: begin erases the
 * trailer sector, each 4 KB sector is erased when the stream first enters
 * it and programmed (and verified) as the bytes arrive, and end writes
 * the trailer. load_game() reads through plat_save_read_at(). No RAM copy
 * of the save exists at any time.
 */
#include "gba_plat.h"
#include "flash_int.h"
#include "doomo/save.h"
#include "doomo/plat_ext.h"        /* plat_busy_step (S2-10) */

/* ---- the chip routines' RAM copy (flash_int.h) ---------------------------
 * The ARM block __flash_ram_start .. __flash_ram_end (flash_ram.c) must run
 * from RAM. Every entry point of this file copies it into a local array
 * (FL_RUN: <= 1,152 B of stack, a 0.07 ms DMA per call) and the helpers below
 * call the copy through FL(); the block is position independent. It used
 * to live in IWRAM for good, which took 1,092 B from the main stack. */
static uint32_t *fl_ram;                  /* the live copy (NULL: none)  */

static void fl_ram_load(uint32_t *buf)
{
    /* DMA3 (main thread only): ~0.07 ms, a third of a CPU copy from ROM */
    dma3_copy32(buf, __flash_ram_start, (uint32_t)(__flash_ram_end - __flash_ram_start));
}

#define FL(fn) ((__typeof__(&fn))(void *)((uint8_t *)fl_ram + \
                ((uintptr_t)(fn) - (uintptr_t)__flash_ram_start)))
/* run `call` (an expression of type T) with the copy on this stack frame */
#define FL_RUN(T, call) do {                                                  \
        uint32_t fl_buf_[FL_RAM_WORDS];                                        \
        uint32_t *fl_was_ = fl_ram;                                            \
        T fl_r_;                                                               \
        if (!fl_was_) { fl_ram_load(fl_buf_); fl_ram = fl_buf_; }              \
        fl_r_ = (call);                                                        \
        fl_ram = fl_was_;                                                      \
        return fl_r_;                                                          \
    } while (0)

#define SECTOR      4096u
#define TRAILER     12u
#define SLOT0_OFF   0x00000u
#define SLOT0_LEN   0x0A000u
#define SLOT1_OFF   0x0A000u
#define SLOT1_LEN   0x16000u

#ifdef DOOMO_HOOF_SLICE
#include "../../sequel/slice/slice_save.h"
#define SAVE_TAG0 'H'
#define SAVE_TAG1 'F'
#else
#define SAVE_TAG0 'D'
#define SAVE_TAG1 'M'
#endif

static uint16_t chip_id;
static int chip_kb;            /* 0 = none */
static int chip_macronix, chip_atmel;
static int cur_bank = -1;
static const char *chip_name = "none";

static int flash_init_body(void)
{
    /* A bank switch before the ID read: harmless on 64 KB chips (unknown
     * command, back to read mode), and it makes emulators that guess the
     * flash size on first use (mGBA) switch to the 128 KB chip. */
    FL(fl_bank)(1);
    FL(fl_bank)(0);
    chip_id = FL(fl_read_id)();
    chip_kb = 0;
    switch (chip_id) {
    case 0x09C2: chip_kb = 128; chip_macronix = 1; chip_name = "Macronix MX29L010"; break;
    case 0x1362: chip_kb = 128; chip_name = "Sanyo LE26FV10N1TS"; break;
    case 0x1CC2: chip_kb = 64; chip_macronix = 1; chip_name = "Macronix MX29L512"; break;
    case 0x1B32: chip_kb = 64; chip_name = "Panasonic MN63F805MNP"; break;
    case 0xD4BF: chip_kb = 64; chip_name = "SST 39VF512"; break;
    case 0x3D1F: chip_kb = 64; chip_atmel = 1; chip_name = "Atmel AT29LV512"; break;
    default:
        chip_name = "none";
        break;
    }
    cur_bank = -1;
    if (chip_kb == 128) { FL(fl_bank)(0); cur_bank = 0; }
    return chip_kb;
}

static int flash_init_entry(void);
void flash_init(void) { (void)flash_init_entry(); }

int flash_detected(void) { return chip_kb; }
const char *flash_chip_name(void) { return chip_name; }

/* ---------------------------------------------------------------------- */
static void select_bank(uint32_t addr)
{
    int b = (int)(addr >> 16);
    if (chip_kb != 128) return;
    if (b != cur_bank) { FL(fl_bank)(b); cur_bank = b; }
}

static void read_bytes(uint32_t addr, uint8_t *dst, uint32_t n)
{
    while (n) {
        uint32_t room = 0x10000u - (addr & 0xFFFFu);
        uint32_t k = n < room ? n : room;
        select_bank(addr);
        FL(fl_read)(addr & 0xFFFFu, dst, k);
        addr += k; dst += k; n -= k;
    }
}

static int erase_sector(uint32_t addr)
{
    if (chip_atmel) {
        /* no erase command: write 0xFF pages */
        static const uint8_t ff[128] = {
            255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
            255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
            255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
            255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
            255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
            255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
            255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
            255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255 };
        uint32_t p;
        for (p = 0; p < SECTOR; p += 128)
            if (!FL(fl_program_atmel_page)((addr + p) & 0xFFFFu, ff)) return 0;
        return 1;
    }
    select_bank(addr);
    return FL(fl_erase_sector)(addr & 0xFFFFu, chip_macronix);
}

/* program n bytes at addr (the area must be erased; never crosses a bank
 * because callers write within one 4 KB sector) */
static int program(uint32_t addr, const uint8_t *src, uint32_t n)
{
    if (chip_atmel) {
        /* page-aligned read-modify-write */
        uint8_t page[128];
        while (n) {
            uint32_t base = addr & ~127u, o = addr - base;
            uint32_t k = 128 - o < n ? 128 - o : n;
            uint32_t i;
            read_bytes(base, page, 128);
            for (i = 0; i < k; i++) page[o + i] = src[i];
            if (!FL(fl_program_atmel_page)(base & 0xFFFFu, page)) return 0;
            addr += k; src += k; n -= k;
        }
        return 1;
    }
    select_bank(addr);
    return FL(fl_program)(addr & 0xFFFFu, src, n, chip_macronix);
}

static int slot_region(int slot, uint32_t *off, uint32_t *len)
{
    uint32_t cap = (uint32_t)chip_kb * 1024u;
    if (!chip_kb) return 0;
    if (slot == 0) { *off = SLOT0_OFF; *len = SLOT0_LEN; }
    else if (slot == 1) { *off = SLOT1_OFF; *len = SLOT1_LEN; }
    else return 0;
    if (*off >= cap) return 0;
    if (*off + *len > cap) *len = cap - *off;
    *len &= ~(SECTOR - 1);
    return *len >= SECTOR;
}

static int read_trailer(uint32_t off, uint32_t len, uint32_t *size)
{
    uint8_t t[TRAILER];
    uint32_t s, ns;
    read_bytes(off + len - TRAILER, t, TRAILER);
    if (t[0] != SAVE_TAG0 || t[1] != SAVE_TAG1 || t[2] != 'S' || t[3] != 'V') return 0;
    s = (uint32_t)t[4] | ((uint32_t)t[5] << 8) | ((uint32_t)t[6] << 16) | ((uint32_t)t[7] << 24);
    ns = (uint32_t)t[8] | ((uint32_t)t[9] << 8) | ((uint32_t)t[10] << 16) | ((uint32_t)t[11] << 24);
    if (s != ~ns || s == 0 || s > len - TRAILER) return 0;
    *size = s;
    return 1;
}

/* ---------------------------------------------------------------------- */
static int save_write_body(int slot, const void *data, uint32_t size)
{
    uint32_t off, len, last, s, done;
    const uint8_t *src = (const uint8_t *)data;
    uint8_t t[TRAILER];
    if (!data || size == 0 || !slot_region(slot, &off, &len)) return 0;
    if (size > len - TRAILER) {
        gba_logf("save: slot %d: %u bytes do not fit (%u max)", slot, size, len - TRAILER);
        return 0;
    }
    last = off + len - SECTOR;
    /* 1. invalidate: erase the trailer sector */
    if (!erase_sector(last)) { gba_log("save: erase failed"); return 0; }
    /* 2. data sectors */
    for (done = 0, s = off; done < size; s += SECTOR) {
        uint32_t k = size - done < SECTOR ? size - done : SECTOR;
        if (s != last && !erase_sector(s)) { gba_log("save: erase failed"); return 0; }
        if (!program(s, src + done, k)) { gba_logf("save: program/verify failed at 0x%x", s); return 0; }
        done += k;
        plat_busy_step((int)done, (int)size);       /* S2-10: a picture when one is due, once per sector */
    }
    /* 3. commit: the trailer */
    t[0] = SAVE_TAG0; t[1] = SAVE_TAG1; t[2] = 'S'; t[3] = 'V';
    t[4] = (uint8_t)size; t[5] = (uint8_t)(size >> 8);
    t[6] = (uint8_t)(size >> 16); t[7] = (uint8_t)(size >> 24);
    t[8] = (uint8_t)~size; t[9] = (uint8_t)(~size >> 8);
    t[10] = (uint8_t)(~size >> 16); t[11] = (uint8_t)(~size >> 24);
    if (!program(off + len - TRAILER, t, TRAILER)) { gba_log("save: trailer failed"); return 0; }
    {
        uint32_t chk;
        if (!read_trailer(off, len, &chk) || chk != size) return 0;
    }
    return 1;
}

/* ---- streaming (platform.h) -------------------------------------------- */
static struct {
    int active, ok;
    uint32_t off, len, size, pos;
} ws;

static int stream_begin_body(int slot, uint32_t size)
{
    uint32_t off, len;
    ws.active = 0;
    if (size == 0 || !slot_region(slot, &off, &len)) return 0;
    if (size > len - TRAILER) {
        gba_logf("save: slot %d: %u bytes do not fit (%u max)", slot, size, len - TRAILER);
        return 0;
    }
    /* invalidate first: from here on the slot reads as empty until _end */
    if (!erase_sector(off + len - SECTOR)) { gba_log("save: erase failed"); return 0; }
    ws.active = 1;
    ws.ok = 1;
    ws.off = off;
    ws.len = len;
    ws.size = size;
    ws.pos = 0;
    return 1;
}

static int stream_write_body(const void *data, uint32_t n)
{
    const uint8_t *src = (const uint8_t *)data;
    if (!ws.active || !ws.ok || ws.pos + n > ws.size) { ws.ok = 0; return 0; }
    while (n) {
        uint32_t addr = ws.off + ws.pos, in = addr & (SECTOR - 1);
        uint32_t k = SECTOR - in < n ? SECTOR - in : n;
        /* entering a sector: erase it (the trailer sector already is) */
        if (in == 0 && addr != ws.off + ws.len - SECTOR && !erase_sector(addr)) {
            gba_log("save: erase failed");
            ws.ok = 0;
            return 0;
        }
        if (!program(addr, src, k)) {
            gba_logf("save: program/verify failed at 0x%x", addr);
            ws.ok = 0;
            return 0;
        }
        ws.pos += k; src += k; n -= k;
        plat_busy_step((int)ws.pos, (int)ws.size);  /* S2-10 (plat_ext.h): a picture when one is due, per sector */
    }
    return 1;
}

static int stream_end_body(int commit)
{
    uint8_t t[TRAILER];
    uint32_t size = ws.size, chk;
    int ok = ws.active && ws.ok && commit && ws.pos == ws.size;
    ws.active = 0;
    if (!ok) return 0;                   /* the trailer stays erased: no save */
    t[0] = SAVE_TAG0; t[1] = SAVE_TAG1; t[2] = 'S'; t[3] = 'V';
    t[4] = (uint8_t)size; t[5] = (uint8_t)(size >> 8);
    t[6] = (uint8_t)(size >> 16); t[7] = (uint8_t)(size >> 24);
    t[8] = (uint8_t)~size; t[9] = (uint8_t)(~size >> 8);
    t[10] = (uint8_t)(~size >> 16); t[11] = (uint8_t)(~size >> 24);
    if (!program(ws.off + ws.len - TRAILER, t, TRAILER)) { gba_log("save: trailer failed"); return 0; }
    return read_trailer(ws.off, ws.len, &chk) && chk == size;
}

static int read_at_body(int slot, uint32_t offset, void *data, uint32_t n, uint32_t *size)
{
    uint32_t off, len, s;
    if (size) *size = 0;
    if (!data || !slot_region(slot, &off, &len)) return 0;
    if (!read_trailer(off, len, &s)) return 0;
    if (size) *size = s;
    if (offset > s || n > s - offset) return 0;
    read_bytes(off + offset, (uint8_t *)data, n);
    return 1;
}

static int read_body(int slot, void *data, uint32_t cap, uint32_t *size)
{
    uint32_t off, len, s, n;
    if (size) *size = 0;
    if (!data || !slot_region(slot, &off, &len)) return 0;
    if (!read_trailer(off, len, &s)) return 0;
    n = s < cap ? s : cap;
    read_bytes(off, (uint8_t *)data, n);
    if (size) *size = n;
    return 1;
}

static int erase_body(int slot)
{
    uint32_t off, len, s, sz = 0, end;
    if (!slot_region(slot, &off, &len)) return 0;
    if (read_trailer(off, len, &sz)) end = off + ((sz + SECTOR - 1) & ~(SECTOR - 1));
    else end = off;
    if (!erase_sector(off + len - SECTOR)) return 0;
    for (s = off; s < end && s < off + len - SECTOR; s += SECTOR)
        if (!erase_sector(s)) return 0;
    return 1;
}

/* ---- the entry points: each body runs with the chip routines' copy on
 * its caller's stack (FL_RUN) ------------------------------------------- */
static int flash_init_entry(void) { FL_RUN(int, flash_init_body()); }
int plat_save_write(int slot, const void *data, uint32_t size) { FL_RUN(int, save_write_body(slot, data, size)); }
int plat_save_stream_begin(int slot, uint32_t size) { FL_RUN(int, stream_begin_body(slot, size)); }
int plat_save_stream_write(const void *data, uint32_t n) { FL_RUN(int, stream_write_body(data, n)); }
int plat_save_stream_end(int commit) { FL_RUN(int, stream_end_body(commit)); }
int plat_save_read_at(int slot, uint32_t offset, void *data, uint32_t n, uint32_t *size) { FL_RUN(int, read_at_body(slot, offset, data, n, size)); }
int plat_save_read(int slot, void *data, uint32_t cap, uint32_t *size) { FL_RUN(int, read_body(slot, data, cap, size)); }
int plat_save_erase(int slot) { FL_RUN(int, erase_body(slot)); }

#ifdef DOOMO_HOOF_SLICE
/* A failed ordinary read cannot distinguish fresh, foreign and interrupted
 * storage. The sequel must make that distinction before creating a timeline
 * or erasing either bank. Original game code does not compile this adapter. */
static int hoof_read_body(unsigned slot,void *out,uint32_t capacity,uint32_t *size)
{
    uint32_t off,len,n=0,pos;
    uint8_t trailer[TRAILER],header[4],chunk[128];
    unsigned i;
    int erased=1,partial=1,started=0,ended=0;
    static const uint8_t marker[4]={'H','F','S','1'};
    if(size) *size=0;
    if(!size || !out || capacity<HOOF_SLICE_WIRE || slot>1 ||
       !slot_region((int)slot,&off,&len)) return HOOF_SAVE_IO;
    read_bytes(off+len-TRAILER,trailer,TRAILER);
    read_bytes(off,header,sizeof header);
    if(trailer[0]=='D' && trailer[1]=='M' && trailer[2]=='S' && trailer[3]=='V')
        return HOOF_SAVE_FOREIGN;
    if(trailer[0]=='H' && trailer[1]=='F' && trailer[2]=='S' && trailer[3]=='V') {
        if(!read_trailer(off,len,&n) || n!=HOOF_SLICE_WIRE) return HOOF_SAVE_CORRUPT;
        read_bytes(off,out,n); *size=n;
        return HOOF_SAVE_LOADED;
    }
    /* An interrupted first program may contain only a prefix of HFS1. A
     * complete HFS1 header also identifies a torn trailer. Neither is valid
     * until the final trailer exists, but a different bank may recover it. */
    for(i=0;i<4;++i) {
        if(header[i]==255) ended=1;
        else if(ended || header[i]!=marker[i]) partial=0;
        else started=1;
    }
    if(partial && started) return HOOF_SAVE_CORRUPT;
    /* Erased metadata alone is not evidence of an empty slot: scan its data
     * as well, retaining any unrecognized source save without writing. */
    for(pos=0;pos<len && erased;pos+=sizeof chunk) {
        uint32_t k=len-pos<sizeof chunk?len-pos:(uint32_t)sizeof chunk;
        read_bytes(off+pos,chunk,k);
        for(i=0;i<k;++i) if(chunk[i]!=255) { erased=0; break; }
    }
    return erased?HOOF_SAVE_EMPTY:HOOF_SAVE_FOREIGN;
}
int hoof_flash_read(unsigned slot,void *out,uint32_t capacity,uint32_t *size)
{
    FL_RUN(int,hoof_read_body(slot,out,capacity,size));
}
#endif

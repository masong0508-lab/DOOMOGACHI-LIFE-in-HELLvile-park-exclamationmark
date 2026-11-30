/* PS2-2: real memory-card transport for the shared DMOO save codec.
 * Two checksum-verified banks per slot. A write replaces ONLY the
 * older/invalid bank; an interrupted write preserves the newest valid
 * bank. No new framebuffer/heap allocation and no "saved to RAM" lie.
 *
 * libmc uses asynchronous IOP RPC. Every operation is explicitly synced
 * before the caller may reuse a buffer. The 1KiB aligned transfer buffer
 * is static and only used from the game's single-threaded save callbacks.
 */
#include <stdint.h>
#include <limits.h>
#include <string.h>
#include <stdio.h>
/* Raw flag values for libmc RPC. Standard file I/O still uses Newlib. */
#define NEWLIB_PORT_AWARE
#include <io_common.h>
#undef NEWLIB_PORT_AWARE
#include <libmc.h>
#include <loadfile.h>
#include "doomo/save.h"
#include "save_journal.h"

#define MC_PORT 0
#define MC_SLOT 0
#define MC_DIR "/DOOMOGACHI"
#define IO_SIZE 1024u
/* MCMAN sceMcResNoEntry; other negative RPC results are NOT absence. */
#define MC_NO_ENTRY (-4)
#define MC_RPC_ERROR INT_MIN

enum { BANK_IO_ERROR=-1, BANK_INVALID=0, BANK_VALID=1 };

static uint8_t io[IO_SIZE] __attribute__((aligned(64)));
static uint8_t mc_ready;
/* Old MCMAN/MCSERV always reports fmt=0, even on formatted cards.
 * Retain the last confirmed formatted-card state across r=0 polls. */
static uint8_t mc_formatted;
static const char *const bank_name[2][2] = {
    { MC_DIR "/STORYA", MC_DIR "/STORYB" },
    { MC_DIR "/ISLANDA", MC_DIR "/ISLANDB" }
};

static int sync_result(void)
{
    int result = MC_RPC_ERROR;
    /* mcSync's return status is separate from the completed RPC result.
     * A failed sync must never masquerade as MCMAN's changed-card (-1). */
    if(mcSync(0,NULL,&result)!=1) return MC_RPC_ERROR;
    return result;
}
static int card_ready(void)
{
    int type=0,free_space=0,fmt=0,r;
    if(!mc_ready || mcGetInfo(MC_PORT,MC_SLOT,&type,&free_space,&fmt)<0)
        return 0;
    r=sync_result();
    /* An incomplete RPC cannot authorize this operation or prove that the
     * previously confirmed card changed. Old MCMAN's next unchanged poll
     * has fmt=0, so retain that confirmation until a completed media result. */
    if(r==MC_RPC_ERROR) return 0;
    /* MCMAN/MCSERV always sets fmt=0, even on a formatted card.
     * -1 confirms a newly inserted formatted card; 0 is unchanged,
     * so preserve the last known status rather than rejecting every
     * subsequent save. XMCSERV may additionally provide fmt!=0.
     * Completed removal/unformatted/error results invalidate that status. */
    if(type!=2 || r < -1) {
        mc_formatted=0;
        return 0;
    }
    if(r==-1 || fmt!=0) mc_formatted=1;
    return mc_formatted!=0;
}
int ps2_memcard_init(void)
{
    if(SifLoadModule("rom0:SIO2MAN",0,NULL)<0) {
        /* A pad driver may already have loaded this module. Continue
         * only if MCMAN and MCSERV genuinely initialize below. */
    }
    /* Some launchers pre-load MCMAN/MCSERV; a second SifLoadModule can
     * return "already resident". The actual mcInit RPC decides whether
     * the service is usable, not the module loader's status alone. */
    (void)SifLoadModule("rom0:MCMAN",0,NULL);
    (void)SifLoadModule("rom0:MCSERV",0,NULL);
    /* A repeated mcInit() does NOT imply that MCMAN has observed a newly
     * inserted card. Its subsequent mcGetInfo/mcSync can legally return
     * 0 ("same card"), with fmt=0 on the old MCSERV. Preserve a
     * previously confirmed formatted state across an RPC reinit; the
     * actual card_ready() call below still invalidates it for removed,
     * unformatted or wrong-type cards. A failed mcInit clears it. */
    mc_ready=(uint8_t)(mcInit(MC_TYPE_MC)>=0);
    if(!mc_ready){mc_formatted=0;return 0;}
    return card_ready();
}
static int open_bank(int slot,int bank,int flags)
{
    if(mcOpen(MC_PORT,MC_SLOT,bank_name[slot][bank],flags)<0)
        return MC_RPC_ERROR;
    return sync_result();
}
static int seek_bank(int fd,int off,int origin)
{
    if(mcSeek(fd,off,origin)<0)return -1;
    return sync_result();
}
static int close_bank(int fd)
{
    if(mcClose(fd)<0)return 0;
    return sync_result()>=0;
}
/* Read exactly n into the aligned IOP buffer. If a caller wants data,
 * copy only after each RPC finishes; no DMA references its destination. */
static int read_exact(int fd,void *out,uint32_t n)
{
    uint8_t *dst=(uint8_t *)out;
    while(n){
        uint32_t chunk=n>IO_SIZE?IO_SIZE:n;
        int got;
        if(mcRead(fd,io,(int)chunk)<0)return 0;
        got=sync_result();
        if(got!=(int)chunk)return 0;
        if(dst){memcpy(dst,io,chunk);dst+=chunk;}
        n-=chunk;
    }
    return 1;
}
static int write_exact(int fd,const void *data,uint32_t n)
{
    const uint8_t *src=(const uint8_t *)data;
    while(n){
        uint32_t chunk=n>IO_SIZE?IO_SIZE:n;
        int wrote;
        memcpy(io,src,chunk);
        if(mcWrite(fd,io,(int)chunk)<0)return 0;
        wrote=sync_result();
        if(wrote!=(int)chunk)return 0;
        src+=chunk;
        n-=chunk;
    }
    return 1;
}
/* Verify the entire journal bank, including its streamed CRC, even when
 * the caller only requests the 48-byte DMOO header for the save menu. */
static int read_bank(int slot,int bank,uint32_t *gen,
                     void *out,uint32_t cap,uint32_t *actual)
{
    uint8_t h[PS2_SJ_HEADER];
    uint32_t len=0,crc=0,epoch=0,pos=0,calc=0xFFFFFFFFu;
    int fd,filesize,status=BANK_IO_ERROR;
    uint8_t *dst=(uint8_t *)out;
    /* libmc sends IOP file flags verbatim. Newlib O_RDONLY is zero,
     * and O_WRONLY is the IOP's read-only value. */
    fd=open_bank(slot,bank,FIO_O_RDONLY);
    if(fd==MC_NO_ENTRY)return BANK_INVALID;
    if(fd<0)return BANK_IO_ERROR;
    filesize=seek_bank(fd,0,SEEK_END);
    if(filesize<0)goto end;
    if(filesize<(int)PS2_SJ_HEADER){status=BANK_INVALID;goto end;}
    if(seek_bank(fd,0,SEEK_SET)!=0 || !read_exact(fd,h,sizeof h))goto end;
    if(!ps2_sj_decode(h,slot?DOOMO_SAVE_SLOT1_MAX:DOOMO_SAVE_SLOT0_MAX,&epoch,&len,&crc) ||
       (uint32_t)filesize!=PS2_SJ_HEADER+len){status=BANK_INVALID;goto end;}
    if(dst && cap<len && cap!=DOOMO_SAVE_HEADER_SIZE)goto end;
    while(pos<len){
        uint32_t chunk=len-pos;
        if(chunk>IO_SIZE)chunk=IO_SIZE;
        if(mcRead(fd,io,(int)chunk)<0 || sync_result()!=(int)chunk)goto end;
        calc=ps2_sj_crc_step(calc,io,chunk);
        if(dst && pos<cap){
            uint32_t n=cap-pos;
            if(n>chunk)n=chunk;
            memcpy(dst+pos,io,n);
        }
        pos+=chunk;
    }
    if((calc^0xFFFFFFFFu)!=crc){status=BANK_INVALID;goto end;}
    status=BANK_VALID;
end:
    if(!close_bank(fd))return BANK_IO_ERROR;
    if(status==BANK_VALID){
        if(actual)*actual=dst && cap==DOOMO_SAVE_HEADER_SIZE ?
                         DOOMO_SAVE_HEADER_SIZE : len;
        if(gen)*gen=epoch;
    }
    return status;
}
/* For a load the on-card generation is only a hint about which payload
 * to try first. read_bank reopens it and verifies its length and CRC. */
static int probe_generation(int slot,int bank,uint32_t *generation)
{
    uint8_t h[PS2_SJ_HEADER];
    int fd=open_bank(slot,bank,FIO_O_RDONLY);
    int ok;
    if(fd<0)return 0;
    ok=read_exact(fd,h,sizeof h) &&
       ps2_sj_decode(h,slot?DOOMO_SAVE_SLOT1_MAX:DOOMO_SAVE_SLOT0_MAX,
                     generation,NULL,NULL);
    return close_bank(fd) && ok;
}

static int latest_bank(int slot,uint32_t *generation,int for_write)
{
    uint32_t ga=0,gb=0;
    int a,b;
    if(for_write){
        /* An unreadable bank could be the only intact save. Verify both
         * payloads before selecting a file to truncate. */
        a=read_bank(slot,0,&ga,NULL,0,NULL);
        b=read_bank(slot,1,&gb,NULL,0,NULL);
        if(a==BANK_IO_ERROR || b==BANK_IO_ERROR)return -2;
    }else{
        a=probe_generation(slot,0,&ga);
        b=probe_generation(slot,1,&gb);
    }
    if(!a && !b)return -1;
    if(b && (!a || ps2_sj_newer(gb,ga))){
        if(generation)*generation=gb;
        return 1;
    }
    if(generation)*generation=ga;
    return 0;
}

int plat_save_read(int slot,void *data,uint32_t cap,uint32_t *size)
{
    int b;
    if(size)*size=0;
    if(slot<0 || slot>1 || !data || !size || !card_ready())return 0;
    b=latest_bank(slot,NULL,0);
    if(b<0)return 0;
    if(read_bank(slot,b,NULL,data,cap,size)==BANK_VALID)return 1;
    /* A torn, corrupt or unreadable newer bank must not hide the
     * surviving generation, including during a save-menu preview. */
    return read_bank(slot,1-b,NULL,data,cap,size)==BANK_VALID;
}
int plat_save_write(int slot,const void *data,uint32_t size)
{
    uint32_t generation=0;
    uint8_t h[PS2_SJ_HEADER];
    int newest,target,fd,ok;
    if(slot<0 || slot>1 || !data ||
       size<DOOMO_SAVE_HEADER_SIZE ||
       size>(slot?DOOMO_SAVE_SLOT1_MAX:DOOMO_SAVE_SLOT0_MAX) ||
       !card_ready())return 0;
    newest=latest_bank(slot,&generation,1);
    if(newest==-2)return 0;
    target=newest<0?0:1-newest;
    ps2_sj_header(h,generation+1u,size,ps2_sj_crc(data,size));
    /* Safe to try an existing folder; "already exists" is not a
     * failure. A later mcOpen/write/verify is the real success check. */
    if(mcMkDir(MC_PORT,MC_SLOT,MC_DIR)>=0)(void)sync_result();
    fd=open_bank(slot,target,FIO_O_WRONLY|FIO_O_CREAT|FIO_O_TRUNC);
    if(fd<0)return 0;
    ok=write_exact(fd,h,sizeof h) && write_exact(fd,data,size);
    if(ok && mcFlush(fd)>=0)ok=sync_result()>=0;
    else ok=0;
    if(!close_bank(fd))ok=0;
    /* Even after a successful RPC, require a full disk readback and CRC.
     * If verification fails, the untouched bank stays loadable. */
    return ok && read_bank(slot,target,NULL,NULL,0,NULL)==BANK_VALID;
}
int plat_save_erase(int slot)
{
    int b,r,fd,ok=1;
    if(slot<0 || slot>1 || !card_ready())return 0;
    for(b=0;b<2;b++){
        if(mcDelete(MC_PORT,MC_SLOT,bank_name[slot][b])<0){ok=0;continue;}
        r=sync_result();
        if(r!=0 && r!=MC_NO_ENTRY)ok=0;
    }
    /* Invalid/corrupt is not the same as absent. Require both actual
     * directory entries to be gone, including previously torn banks. */
    for(b=0;b<2;b++){
        fd=open_bank(slot,b,FIO_O_RDONLY);
        if(fd>=0){(void)close_bank(fd);ok=0;}
        else if(fd!=MC_NO_ENTRY)ok=0;
    }
    return ok && card_ready();
}

#ifdef DOOMO_HOOF_SLICE
#include "../../sequel/slice/hoof_platform.h"

/* Hoof owns these two records. The slice layer selects the inactive bank and
 * verifies its complete contents after the card has flushed and closed it. */
static const char *const hoof_banks[2] = { "/HOOF/FIELDA", "/HOOF/FIELDB" };

static int hoof_read_bank(void *ctx, unsigned bank, uint8_t *out, size_t cap, size_t *size)
{
    int fd, length, status;
    (void)ctx;
    *size = 0;
    if (bank >= 2 || cap < HOOF_SLICE_WIRE || !card_ready()) return HOOF_SAVE_IO;
    if (mcOpen(MC_PORT, MC_SLOT, hoof_banks[bank], FIO_O_RDONLY) < 0) return HOOF_SAVE_IO;
    fd = sync_result();
    if (fd == MC_NO_ENTRY) return HOOF_SAVE_EMPTY;
    if (fd < 0) return HOOF_SAVE_IO;
    length = seek_bank(fd, 0, SEEK_END);
    if (length < 0) status = HOOF_SAVE_IO;
    /* A failed write can truncate the target before any data reaches it.
     * Nonempty files need a complete owner signature before we reuse them. */
    else if (!length) status = HOOF_SAVE_CORRUPT;
    else if (length < 4 || (size_t)length > HOOF_SLICE_WIRE) status = HOOF_SAVE_FOREIGN;
    else if (seek_bank(fd, 0, SEEK_SET) != 0 || !read_exact(fd, out, (uint32_t)length))
        status = HOOF_SAVE_IO;
    else if (memcmp(out, "HFS1", 4)) status = HOOF_SAVE_FOREIGN;
    else if ((size_t)length < HOOF_SLICE_WIRE) status = HOOF_SAVE_CORRUPT;
    else {
        *size = (size_t)length;
        status = HOOF_SAVE_LOADED;
    }
    return close_bank(fd) ? status : HOOF_SAVE_IO;
}

static int hoof_write_bank(void *ctx, unsigned bank, const uint8_t *data, size_t size)
{
    int fd, ok;
    (void)ctx;
    if (bank >= 2 || size != HOOF_SLICE_WIRE || !card_ready()) return 0;
    if (mcMkDir(MC_PORT, MC_SLOT, "/HOOF") < 0) return 0;
    /* An existing directory can return a completed MCMAN error. */
    if (sync_result() == MC_RPC_ERROR) return 0;
    if (mcOpen(MC_PORT, MC_SLOT, hoof_banks[bank], FIO_O_WRONLY | FIO_O_CREAT | FIO_O_TRUNC) < 0)
        return 0;
    fd = sync_result();
    if (fd < 0) return 0;
    ok = write_exact(fd, data, (uint32_t)size) && mcFlush(fd) >= 0 && sync_result() >= 0;
    return close_bank(fd) && ok;
}

static const HoofSliceIO hoof_card = { NULL, hoof_read_bank, hoof_write_bank };

int hoof_platform_load(HoofSlice *slice) { return hoof_slice_load(&hoof_card, slice); }
int hoof_platform_save(HoofSlice *slice) { return hoof_slice_save(&hoof_card, slice); }
#endif

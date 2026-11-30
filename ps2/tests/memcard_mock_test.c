/* Mock PS2SDK/libmc integration for the REAL memcard.c transport.
 * No PS2 headers or hardware required. Specifically tests failed writes,
 * corrupt newest bank, card removal, header-only save menu and slots. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <io_common.h>
#include "libmc.h"
#include "loadfile.h"
#include "doomo/save.h"
#include "save_journal.h"

enum { NBANK=6, MAX_FILE=DOOMO_SAVE_SLOT1_MAX+64u };
typedef struct {
    const char *name;
    uint8_t data[MAX_FILE];
    int live,size;
} Bank;
static Bank bank[NBANK] = {
    { .name="/DOOMOGACHI/STORYA" },
    { .name="/DOOMOGACHI/STORYB" },
    { .name="/DOOMOGACHI/ISLANDA" },
    { .name="/DOOMOGACHI/ISLANDB" },
    { .name="/HOOF/FIELDA" },
    { .name="/HOOF/FIELDB" }
};
static int pending,open_id=-1,open_access,offset,card_present=1,card_formatted=1;
static int card_seen; /* MCMAN's first poll returns -1, later 0. */
static int writes,fail_write_after=-1;
static unsigned payload_reads, payload_bytes;
static int fail_read_bank=-1,fail_read_offset,fail_delete,fail_sync_once;
static int failures,checks;
#define CHECK(x) do {checks++;if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);failures++;}}while(0)

int SifLoadModule(const char *name,int argc,const char *argv)
{(void)name;(void)argc;(void)argv;return 1;}
int mcInit(int type)
{
    /* mcInit resets client RPC binding, NOT the IOP's remembered card
     * identity. A second mcGetInfo may therefore return r=0 / fmt=0. */
    return type==MC_TYPE_MC?0:-1;
}
int mcSync(int mode,int *cmd,int *result)
{
    (void)mode;(void)cmd;
    if(fail_sync_once){fail_sync_once=0;return -1;}
    if(result)*result=pending;
    return 1;
}
int mcGetInfo(int port,int slot,int *type,int *free_space,int *format)
{
    (void)port;(void)slot;
    if(type)*type=card_present?2:0;
    if(free_space)*free_space=8192;
    /* The real ROM MCMAN returns 0 for *format even for formatted
     * cards. Reproduce the initial -1 and subsequent 0 status path. */
    if(format)*format=0;
    if(!card_present){pending=-10;card_seen=0;}
    else if(!card_formatted){pending=-2;card_seen=0;}
    else if(!card_seen){pending=-1;card_seen=1;}
    else pending=0;
    return 0;
}
int mcOpen(int port,int slot,const char *name,int mode)
{
    int i, access=mode & FIO_O_RDWR;
    (void)port;(void)slot;
    pending=-4;
    if(!card_present || !card_formatted)return 0;
    if(access!=FIO_O_RDONLY && access!=FIO_O_WRONLY && access!=FIO_O_RDWR)return 0;
    if(access==FIO_O_RDONLY && (mode & (FIO_O_CREAT|FIO_O_TRUNC)))return 0;
    for(i=0;i<NBANK;i++)if(!strcmp(bank[i].name,name))break;
    if(i==NBANK)return 0;
    if(!bank[i].live && !(mode&FIO_O_CREAT))return 0;
    if(!bank[i].live){bank[i].live=1;bank[i].size=0;}
    if(mode&FIO_O_TRUNC)bank[i].size=0;
    open_id=i;open_access=access;offset=0;
    pending=i+1;
    return 0;
}
int mcClose(int fd)
{
    pending=(open_id==fd-1)?0:-4;
    open_id=-1;
    return 0;
}
int mcSeek(int fd,int off,int origin)
{
    int to;
    if(open_id!=fd-1){pending=-4;return 0;}
    to=origin==SEEK_END?bank[open_id].size+off:off;
    if(to<0 || to>MAX_FILE){pending=-4;return 0;}
    offset=to;pending=offset;
    return 0;
}
int mcRead(int fd,void *data,int n)
{
    Bank *b;
    if(open_id!=fd-1 || !card_present || !(open_access & FIO_O_RDONLY)){pending=-4;return 0;}
    if(open_id==fail_read_bank && offset>=fail_read_offset){pending=-12;return 0;}
    b=&bank[open_id];
    if(n<0 || offset+n>b->size){pending=-4;return 0;}
    if(offset >= (int)PS2_SJ_HEADER){
        payload_reads++;
        payload_bytes+=(unsigned)n;
    }
    memcpy(data,b->data+offset,(size_t)n);
    offset+=n;pending=n;
    return 0;
}
int mcWrite(int fd,const void *data,int n)
{
    Bank *b;
    if(open_id!=fd-1 || !card_present || !(open_access & FIO_O_WRONLY)){pending=-4;return 0;}
    writes++;
    if(fail_write_after>=0 && writes>=fail_write_after){
        pending=-3;return 0;
    }
    b=&bank[open_id];
    if(n<0 || offset+n>MAX_FILE){pending=-3;return 0;}
    memcpy(b->data+offset,data,(size_t)n);
    offset+=n;
    if(offset>b->size)b->size=offset;
    pending=n;return 0;
}
int mcFlush(int fd){pending=open_id==fd-1?0:-4;return 0;}
int mcMkDir(int port,int slot,const char *name)
{(void)port;(void)slot;(void)name;pending=0;return 0;}
int mcDelete(int port,int slot,const char *name)
{
    int i;
    (void)port;(void)slot;
    pending=-4;
    if(fail_delete){pending=-12;return 0;}
    for(i=0;i<NBANK;i++)if(!strcmp(bank[i].name,name) && bank[i].live){
        bank[i].live=0;bank[i].size=0;pending=0;break;
    }
    return 0;
}

int ps2_memcard_init(void);
int plat_save_write(int slot,const void *data,uint32_t size);
int plat_save_read(int slot,void *data,uint32_t cap,uint32_t *size);
int plat_save_erase(int slot);

#ifdef DOOMO_HOOF_SLICE
#include "../../sequel/slice/hoof_platform.h"

static void test_hoof_banks(void)
{
    HoofSlice live, loaded;
    CHECK(ps2_memcard_init());
    /* Existing first-game files must survive both Hoof writes and recovery. */
    for (int i = 0; i < 4; ++i) {
        bank[i].live = bank[i].size = 1;
        bank[i].data[0] = (uint8_t)(0xa0 + i);
    }
    hoof_slice_new(&live);
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_EMPTY);
    CHECK(hoof_platform_save(&live) && live.world.generation == 1);
    /* A valid A alone never grants permission to truncate a foreign B. */
    static const int foreign_sizes[] = { 3, 174, HOOF_SLICE_WIRE, HOOF_SLICE_WIRE + 1 };
    uint8_t retained[HOOF_SLICE_WIRE + 1], prior[HOOF_SLICE_WIRE];
    memset(retained, 0xa5, sizeof retained);
    memcpy(prior, bank[4].data, sizeof prior);
    for (unsigned i = 0; i < sizeof foreign_sizes / sizeof foreign_sizes[0]; ++i) {
        int length = foreign_sizes[i], before = writes;
        /* Even the HFS1 prefix cannot identify an oversized file as this format. */
        if (length > (int)HOOF_SLICE_WIRE) memcpy(retained, "HFS1", 4);
        bank[5].live = 1;
        bank[5].size = length;
        memcpy(bank[5].data, retained, (size_t)length);
        CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_FOREIGN);
        CHECK(!hoof_platform_save(&live) && writes == before && live.world.generation == 1);
        CHECK(bank[5].size == length && !memcmp(bank[5].data, retained, (size_t)length));
        CHECK(bank[4].size == HOOF_SLICE_WIRE && !memcmp(bank[4].data, prior, sizeof prior));
    }
    /* A short record that identifies itself as Hoof is recoverable from A. */
    memcpy(bank[5].data, prior, 17);
    bank[5].size = 17;
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_LOADED && loaded.world.generation == 1);
    CHECK(hoof_slice_act(&live, HOOF_ACT_KIT, live.world.campaign.serial + 1));
    CHECK(hoof_platform_save(&live) && live.world.generation == 2);
    CHECK(bank[4].size == HOOF_SLICE_WIRE && bank[5].size == HOOF_SLICE_WIRE);
    bank[5].data[HOOF_SLICE_WIRE - 1] ^= 1;
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_LOADED && loaded.world.generation == 1 && !loaded.flags);
    bank[5].data[HOOF_SLICE_WIRE - 1] ^= 1;
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_LOADED && loaded.flags == live.flags);
    fail_write_after = writes + 1;
    CHECK(!hoof_platform_save(&live) && live.world.generation == 2);
    fail_write_after = -1;
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_LOADED && loaded.world.generation == 2);
    fail_read_bank = 5;
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_IO);
    CHECK(!hoof_platform_save(&live));
    fail_read_bank = -1;
    bank[5].data[HOOF_SLICE_WIRE - 1] ^= 1;
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_CORRUPT);
    card_present = 0;
    CHECK(hoof_platform_load(&loaded) == HOOF_SAVE_IO);
    card_present = 1;
    CHECK(ps2_memcard_init());
    for (int i = 0; i < 4; ++i) {
        CHECK(bank[i].live && bank[i].size == 1 && bank[i].data[0] == 0xa0 + i);
        bank[i].live = bank[i].size = 0;
    }
}
#endif

int main(void)
{
    static uint8_t a[6000],b[6000],c[6000],out[6000];
    uint32_t size=0;
    int i;
#ifdef DOOMO_HOOF_SLICE
    test_hoof_banks();
#endif
    for(i=0;i<6000;i++){
        a[i]=(uint8_t)(i*3+7);
        b[i]=(uint8_t)(i*5+11);
        c[i]=(uint8_t)(i*7+13);
    }
    CHECK(ps2_memcard_init());
    /* The SECOND and later polls return r=0 with fmt=0 under MCMAN.
     * This previously made subsequent saving permanently fail. */
    CHECK(!plat_save_read(0,out,sizeof out,&size));
    CHECK(plat_save_write(0,a,sizeof a));
    CHECK(plat_save_read(0,out,sizeof out,&size));
    CHECK(size==sizeof a && memcmp(out,a,sizeof a)==0);
    CHECK(plat_save_read(0,out,DOOMO_SAVE_HEADER_SIZE,&size));
    CHECK(size==DOOMO_SAVE_HEADER_SIZE && memcmp(out,a,size)==0);

    CHECK(plat_save_write(0,b,sizeof b));
    CHECK(plat_save_read(0,out,sizeof out,&size));
    CHECK(size==sizeof b && memcmp(out,b,sizeof b)==0);
    /* Third write targets the older bank, and fails in the middle of
     * its payload. The last valid complete B must still be chosen. */
    writes=0;fail_write_after=3;
    CHECK(!plat_save_write(0,c,sizeof c));
    fail_write_after=-1;
    CHECK(plat_save_read(0,out,sizeof out,&size));
    CHECK(size==sizeof b && memcmp(out,b,sizeof b)==0);

    CHECK(plat_save_write(0,c,sizeof c));
    CHECK(plat_save_read(0,out,sizeof out,&size));
    CHECK(size==sizeof c && memcmp(out,c,sizeof c)==0);
    /* Newest C is corrupted on the card: load B, never a torn C. */
    bank[0].data[32]^=0x80u;
    CHECK(plat_save_read(0,out,sizeof out,&size));
    CHECK(size==sizeof b && memcmp(out,b,sizeof b)==0);

    card_present=0;
    CHECK(!plat_save_read(0,out,sizeof out,&size));
    CHECK(!plat_save_write(0,c,sizeof c));
    card_present=1;
    CHECK(plat_save_read(0,out,sizeof out,&size));
    CHECK(size==sizeof b && memcmp(out,b,sizeof b)==0);

    card_formatted=0;
    CHECK(!plat_save_write(1,a,sizeof a));
    card_formatted=1;
    CHECK(plat_save_write(1,a,sizeof a));
    CHECK(plat_save_read(1,out,sizeof out,&size));
    CHECK(size==sizeof a && memcmp(out,a,sizeof a)==0);
    CHECK(plat_save_erase(0));
    CHECK(!plat_save_read(0,out,sizeof out,&size));
    CHECK(plat_save_read(1,out,sizeof out,&size));
    CHECK(size==sizeof a && memcmp(out,a,sizeof a)==0);

    /* Reinitialize the real libmc transport as it would be after a fresh
     * boot, but do not clear the mock's memory-card files. A successful
     * write must survive re-creating the RPC client, not just the
     * process-local 'ready' flag or the one-frame save UI. */
    CHECK(ps2_memcard_init());
    memset(out,0x00,sizeof out);
    size=0;
    CHECK(plat_save_read(1,out,sizeof out,&size));
    CHECK(size==sizeof a && memcmp(out,a,sizeof a)==0);
    CHECK(!plat_save_read(0,out,sizeof out,&size)); /* erased slot stays gone */

    /* Both journal banks survive independent boots; verify newest-bank
     * selection and recovery from an interrupted next save after reboot. */
    CHECK(plat_save_write(1,b,sizeof b));
    CHECK(ps2_memcard_init());
    memset(out,0x00,sizeof out);
    CHECK(plat_save_read(1,out,sizeof out,&size));
    CHECK(size==sizeof b && memcmp(out,b,sizeof b)==0);
    writes=0;fail_write_after=3;
    CHECK(!plat_save_write(1,c,sizeof c));
    fail_write_after=-1;
    CHECK(ps2_memcard_init());
    CHECK(plat_save_read(1,out,sizeof out,&size));
    CHECK(size==sizeof b && memcmp(out,b,sizeof b)==0);

    /* Reboot with missing/unformatted media must reject success instead of
     * trusting an earlier ready or formatted state. A subsequent reboot
     * with restored media must recover the same verified saved bytes. */
    card_present=0;
    CHECK(!ps2_memcard_init());
    CHECK(!plat_save_read(1,out,sizeof out,&size));
    card_present=1;card_formatted=0;
    CHECK(!ps2_memcard_init());
    CHECK(!plat_save_write(1,c,sizeof c));
    card_formatted=1;
    CHECK(ps2_memcard_init());
    memset(out,0x00,sizeof out);
    CHECK(plat_save_read(1,out,sizeof out,&size));
    CHECK(size==sizeof b && memcmp(out,b,sizeof b)==0);
    /* A transport failure is NOT a corrupt/empty bank. Protect the only
     * complete Story A from truncation while its scan is unreadable. */
    CHECK(plat_save_write(0,a,sizeof a));
    fail_read_bank=0;
    writes=0;
    CHECK(!plat_save_write(0,c,sizeof c));
    CHECK(writes==0);
    fail_read_bank=-1;
    CHECK(plat_save_read(0,out,sizeof out,&size));
    CHECK(size==sizeof a && memcmp(out,a,sizeof a)==0);

    /* A failed erase plus an unreadable valid bank must not claim that
     * the slot is gone. Both files (even the torn bank) must be absent. */
    fail_delete=1;fail_read_bank=3;
    CHECK(!plat_save_erase(1));
    fail_delete=0;fail_read_bank=-1;
    CHECK(plat_save_read(1,out,sizeof out,&size));
    CHECK(size==sizeof b && memcmp(out,b,sizeof b)==0);

    /* A failed mcSync is different from a successful RPC returning -1
     * (new formatted card). No write may start without a completed poll. */
    fail_sync_once=1;writes=0;
    CHECK(!plat_save_write(1,c,sizeof c));
    CHECK(writes==0);
    /* The same formatted card is still inserted. Old MCMAN now reports
     * unchanged (r=0, fmt=0); a lost reply must not make it unusable. */
    CHECK(plat_save_read(1,out,sizeof out,&size));
    CHECK(size==sizeof b && memcmp(out,b,sizeof b)==0);
    CHECK(plat_save_write(1,c,sizeof c));
    CHECK(plat_save_read(1,out,sizeof out,&size));
    CHECK(size==sizeof c && memcmp(out,c,sizeof c)==0);
    /* A completed missing-card poll must still invalidate readiness. */
    card_present=0;
    CHECK(!ps2_memcard_init());
    /* Losing the replacement card's insertion notification must not revive
     * the old card's cached readiness on a subsequent r=0/fmt=0 poll. */
    card_present=1;fail_sync_once=1;writes=0;
    CHECK(!ps2_memcard_init());
    CHECK(!plat_save_write(1,a,sizeof a));
    CHECK(writes==0);
    card_present=0;
    CHECK(!ps2_memcard_init());
    card_present=1;
    CHECK(ps2_memcard_init());
    CHECK(plat_save_read(1,out,sizeof out,&size));
    CHECK(size==sizeof c && memcmp(out,c,sizeof c)==0);
    CHECK(plat_save_erase(1));
    CHECK(plat_save_erase(1)); /* already absent is idempotent */
    CHECK(!plat_save_read(1,out,sizeof out,&size) && size==0);
#if defined(DOOMO_PLATFORM_PS2)
    {
        static uint8_t full[DOOMO_SAVE_SLOT1_MAX], recovered[DOOMO_SAVE_SLOT1_MAX];
        unsigned j;
        for(j=0;j<sizeof full;j++) full[j]=(uint8_t)(j*73u+(j>>9));
        CHECK(plat_save_write(0,full,DOOMO_SAVE_SLOT0_MAX));
        CHECK(plat_save_write(1,full,sizeof full));
        CHECK(ps2_memcard_init());
        CHECK(plat_save_read(0,recovered,sizeof recovered,&size));
        CHECK(size==DOOMO_SAVE_SLOT0_MAX && !memcmp(recovered,full,size));
        CHECK(plat_save_read(1,recovered,sizeof recovered,&size));
        CHECK(size==sizeof full && !memcmp(recovered,full,size));
        /* With two healthy maximum-size generations, the newest payload
         * should cross the IOP boundary once, including for slot previews. */
        full[0]^=0xFFu;
        CHECK(plat_save_write(1,full,sizeof full));
        payload_reads=payload_bytes=0;
        CHECK(plat_save_read(1,recovered,sizeof recovered,&size));
        CHECK(size==sizeof full && !memcmp(recovered,full,size));
        printf("Healthy island load: %u payload reads, %u bytes\n",
               payload_reads,payload_bytes);
        CHECK(payload_reads==sizeof full/1024u && payload_bytes==sizeof full);
        payload_reads=payload_bytes=0;
        CHECK(plat_save_read(1,recovered,DOOMO_SAVE_HEADER_SIZE,&size));
        CHECK(size==DOOMO_SAVE_HEADER_SIZE && !memcmp(recovered,full,size));
        printf("Healthy island preview: %u payload reads, %u bytes\n",
               payload_reads,payload_bytes);
        CHECK(payload_reads==sizeof full/1024u && payload_bytes==sizeof full);
        /* Damage the last byte of newer B, well outside the preview. The
         * menu must display older A, and all bytes of both were checked. */
        bank[3].data[bank[3].size-1]^=1u;
        payload_reads=payload_bytes=0;
        CHECK(plat_save_read(1,recovered,DOOMO_SAVE_HEADER_SIZE,&size));
        CHECK(size==DOOMO_SAVE_HEADER_SIZE && recovered[0]==(uint8_t)(full[0]^0xFFu));
        CHECK(payload_bytes==2u*sizeof full);
        bank[3].data[bank[3].size-1]^=1u;
        /* Losing access to the newest payload after its readable journal
         * header permits recovery reads but must block destructive writes. */
        fail_read_bank=3; fail_read_offset=PS2_SJ_HEADER+1024;
        CHECK(plat_save_read(1,recovered,sizeof recovered,&size));
        full[0]^=0xFFu;
        CHECK(size==sizeof full && !memcmp(recovered,full,size));
        full[0]^=0xFFu;
        writes=0;
        CHECK(!plat_save_write(1,full,sizeof full) && writes==0);
        fail_read_bank=-1; fail_read_offset=0;
        CHECK(!plat_save_write(0,full,DOOMO_SAVE_SLOT0_MAX+1u));
        CHECK(!plat_save_write(1,full,DOOMO_SAVE_SLOT1_MAX+1u));
        /* A torn large rewrite must retain the complete existing bank. */
        full[0]^=0xFFu;
        writes=0;fail_write_after=100;
        CHECK(!plat_save_write(1,full,sizeof full));
        fail_write_after=-1;full[0]^=0xFFu;
        CHECK(ps2_memcard_init());
        CHECK(plat_save_read(1,recovered,sizeof recovered,&size));
        CHECK(size==sizeof full && !memcmp(recovered,full,size));
    }
#endif
    printf("PS2 memory-card host integration: %d checks, %d failures\n",checks,failures);
    return failures?1:0;
}

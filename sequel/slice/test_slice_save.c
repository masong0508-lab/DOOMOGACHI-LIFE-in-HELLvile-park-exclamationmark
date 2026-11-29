#include "slice_save.h"
#include <stdio.h>
#include <string.h>

static unsigned checks, failures;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; \
    if (failures < 16) fprintf(stderr,"line %d: %s\n",__LINE__,#x); } } while (0)

typedef struct {
    uint8_t bytes[2][HOOF_SLICE_WIRE];
    size_t len[2], tear;
    int status[2], fail_write, bad_readback, wrote;
    unsigned writes, target;
} Disk;

static int read_bank(void *ctx,unsigned bank,uint8_t *out,size_t capacity,size_t *size)
{
    Disk *d=ctx;
    size_t n;
    if(bank>1) return HOOF_SAVE_IO;
    *size=d->len[bank];
    if(d->status[bank]!=HOOF_SAVE_LOADED) return d->status[bank];
    n=*size<capacity?*size:capacity;
    memcpy(out,d->bytes[bank],n);
    if(d->bad_readback && d->wrote && n>100) out[100]^=1;
    return HOOF_SAVE_LOADED;
}
static int write_bank(void *ctx,unsigned bank,const uint8_t *in,size_t size)
{
    Disk *d=ctx;
    size_t n=size<d->tear?size:d->tear;
    if(bank>1 || size!=HOOF_SLICE_WIRE) return 0;
    ++d->writes; d->target=bank; d->wrote=1;
    memset(d->bytes[bank],255,sizeof d->bytes[bank]);
    memcpy(d->bytes[bank],in,n); d->len[bank]=n; d->status[bank]=HOOF_SAVE_LOADED;
    return n==size && !d->fail_write;
}
static void setup(Disk *d,HoofSlice *s)
{
    memset(d,0,sizeof *d); d->tear=SIZE_MAX;
    memset(d->bytes,255,sizeof d->bytes);
    hoof_slice_new(s);
}
static void rejected_load(HoofSliceIO *io,HoofSlice *out,int want)
{
    HoofSlice before=*out;
    CHECK(hoof_slice_load(io,out)==want);
    CHECK(!memcmp(out,&before,sizeof before));
}
int main(void)
{
    Disk disk, saved;
    HoofSlice s,out,before;
    HoofSliceIO io={&disk,read_bank,write_bank};
    uint8_t prior[HOOF_SLICE_WIRE];
    unsigned writes;
    size_t cut;
    setup(&disk,&s);
    CHECK(hoof_slice_valid(&s));
    memset(&out,0xa5,sizeof out);
    rejected_load(&io,&out,HOOF_SAVE_EMPTY);
    CHECK(hoof_slice_save(&io,&s)==1);
    CHECK(s.world.generation==1 && disk.target==0 && disk.writes==1);
    CHECK(disk.status[1]==HOOF_SAVE_EMPTY);
    CHECK(hoof_slice_load(&io,&out)==HOOF_SAVE_LOADED);
    CHECK(out.world.generation==1 && out.flags==0 && out.world.home.materials==20);
    CHECK(hoof_slice_act(&s,HOOF_ACT_KIT,s.world.campaign.serial+1));
    CHECK(hoof_slice_save(&io,&s)==1);
    CHECK(s.world.generation==2 && disk.target==1);
    CHECK(hoof_slice_load(&io,&out)==HOOF_SAVE_LOADED);
    CHECK(out.flags==1 && out.world.home.materials==6 && out.world.campaign.research.stock==14);
    memcpy(prior,disk.bytes[1],sizeof prior); saved=disk;
    /* A torn replacement must never erase the earlier readable generation. */
    for(cut=0;cut<HOOF_SLICE_WIRE;++cut) {
        disk=saved; disk.tear=cut; before=s;
        CHECK(hoof_slice_save(&io,&s)==0);
        CHECK(!memcmp(&s,&before,sizeof s));
        CHECK(!memcmp(prior,disk.bytes[1],sizeof prior));
        CHECK(hoof_slice_load(&io,&out)==HOOF_SAVE_LOADED);
        CHECK(out.world.generation==2 && out.flags==1 && out.world.campaign.research.stock==14);
    }
    disk=saved; disk.bytes[1][100]^=4;
    CHECK(hoof_slice_load(&io,&out)==HOOF_SAVE_LOADED);
    CHECK(out.world.generation==1 && out.flags==0 && out.world.home.materials==20);
    CHECK(hoof_slice_save(&io,&out)==1 && out.world.generation==2 && disk.target==1);
    /* Corrupt-only, unavailable or foreign storage is never a fresh game. */
    setup(&disk,&s); memset(&out,0x5a,sizeof out);
    disk.status[0]=HOOF_SAVE_LOADED; disk.len[0]=HOOF_SLICE_WIRE;
    rejected_load(&io,&out,HOOF_SAVE_CORRUPT);
    CHECK(!hoof_slice_save(&io,&s) && disk.writes==0);
    disk.status[0]=HOOF_SAVE_CORRUPT;
    rejected_load(&io,&out,HOOF_SAVE_CORRUPT);
    CHECK(!hoof_slice_save(&io,&s) && disk.writes==0);
    for(cut=0;cut<2;++cut) {
        disk=saved; disk.status[cut]=HOOF_SAVE_IO; writes=disk.writes;
        rejected_load(&io,&out,HOOF_SAVE_IO);
        CHECK(!hoof_slice_save(&io,&s) && disk.writes==writes);
        disk.status[cut]=HOOF_SAVE_FOREIGN;
        rejected_load(&io,&out,HOOF_SAVE_FOREIGN);
        CHECK(!hoof_slice_save(&io,&s) && disk.writes==writes);
    }
    /* Same generations are ambiguous; older snapshots cannot overwrite newer. */
    disk=saved; memcpy(disk.bytes[0],disk.bytes[1],HOOF_SLICE_WIRE);
    rejected_load(&io,&out,HOOF_SAVE_CORRUPT);
    CHECK(!hoof_slice_save(&io,&s));
    disk=saved; hoof_slice_new(&s); writes=disk.writes;
    CHECK(!hoof_slice_save(&io,&s) && disk.writes==writes && s.world.generation==0);
    s.world.generation=1;
    CHECK(!hoof_slice_save(&io,&s) && disk.writes==writes);
    CHECK(hoof_slice_load(&io,&s)==HOOF_SAVE_LOADED);
    /* Reported failure may leave a complete readable newer generation. */
    disk.fail_write=1; before=s;
    CHECK(!hoof_slice_save(&io,&s) && !memcmp(&s,&before,sizeof s));
    disk.fail_write=0;
    CHECK(hoof_slice_load(&io,&out)==HOOF_SAVE_LOADED && out.world.generation==3);
    CHECK(!hoof_slice_save(&io,&s));
    s=out; disk.bad_readback=1; disk.wrote=0; before=s;
    CHECK(!hoof_slice_save(&io,&s) && !memcmp(&s,&before,sizeof s));
    disk.bad_readback=0;
    CHECK(hoof_slice_load(&io,&out)==HOOF_SAVE_LOADED && out.world.generation==4);
    /* Generation exhaustion preserves both records and the live world. */
    setup(&disk,&s);
    CHECK(hoof_slice_encode(&s,UINT32_MAX,disk.bytes[0],HOOF_SLICE_WIRE));
    disk.len[0]=HOOF_SLICE_WIRE; disk.status[0]=HOOF_SAVE_LOADED;
    CHECK(hoof_slice_load(&io,&s)==HOOF_SAVE_LOADED && s.world.generation==UINT32_MAX);
    before=s;
    CHECK(!hoof_slice_save(&io,&s) && !disk.writes && !memcmp(&s,&before,sizeof s));
    rejected_load(NULL,&out,HOOF_SAVE_IO);
    CHECK(!hoof_slice_save(NULL,&s) && !hoof_slice_save(&io,NULL));
    CHECK(hoof_slice_load(&io,NULL)==HOOF_SAVE_IO);
    printf("Hoof slice journal: %u checks, %u failures\n",checks,failures);
    return failures?1:0;
}

#include "slice_save.h"
#include <string.h>

/* A small fixed slice keeps all I/O scratch outside the console stack. */
static uint8_t records[2][HOOF_SLICE_WIRE];
static HoofSlice decoded;

static int scan(const HoofSliceIO *io,int *current,uint32_t *generation)
{
    uint32_t gen[2]={0,0};
    int status[2];
    unsigned b;
    if(!io || !io->read) return HOOF_SAVE_IO;
    for(b=0;b<2;++b) {
        size_t size=0;
        status[b]=io->read(io->ctx,b,records[b],HOOF_SLICE_WIRE,&size);
        if(status[b]==HOOF_SAVE_IO || status[b]==HOOF_SAVE_FOREIGN) return status[b];
        if(status[b]==HOOF_SAVE_LOADED && size>HOOF_SLICE_WIRE) return HOOF_SAVE_FOREIGN;
        if(status[b]==HOOF_SAVE_LOADED && size==HOOF_SLICE_WIRE) {
            HoofRecordStatus record=hoof_slice_read_record(&decoded,records[b],size);
            if(record==HOOF_RECORD_UNKNOWN) return HOOF_SAVE_FOREIGN;
            if(record==HOOF_RECORD_VALID) gen[b]=decoded.world.generation;
        } else if(status[b]!=HOOF_SAVE_EMPTY && status[b]!=HOOF_SAVE_LOADED &&
                status[b]!=HOOF_SAVE_CORRUPT) return HOOF_SAVE_IO;
    }
    if(!gen[0] && !gen[1]) {
        *current=-1; *generation=0;
        return status[0]==HOOF_SAVE_EMPTY && status[1]==HOOF_SAVE_EMPTY ?
               HOOF_SAVE_EMPTY:HOOF_SAVE_CORRUPT;
    }
    if(gen[0] && gen[0]==gen[1]) return HOOF_SAVE_CORRUPT;
    *current=gen[0]>gen[1]?0:1;
    *generation=gen[*current];
    return HOOF_SAVE_LOADED;
}

int hoof_slice_load(const HoofSliceIO *io,HoofSlice *s)
{
    int current=-1,status;
    uint32_t generation=0;
    if(!s) return HOOF_SAVE_IO;
    status=scan(io,&current,&generation);
    if(status!=HOOF_SAVE_LOADED) return status;
    if(!hoof_slice_decode(&decoded,records[current],HOOF_SLICE_WIRE)) return HOOF_SAVE_CORRUPT;
    *s=decoded;
    return HOOF_SAVE_LOADED;
}

int hoof_slice_save(const HoofSliceIO *io,HoofSlice *s)
{
    int current=-1,status;
    uint32_t generation=0;
    unsigned target;
    size_t size=0;
    if(!s || !io || !io->write || !hoof_slice_valid(s)) return 0;
    status=scan(io,&current,&generation);
    if((status!=HOOF_SAVE_LOADED && status!=HOOF_SAVE_EMPTY) ||
       generation!=s->world.generation || generation==UINT32_MAX) return 0;
    target=current<0?0u:(unsigned)(1-current);
    if(!hoof_slice_encode(s,generation+1u,records[0],HOOF_SLICE_WIRE) ||
       !io->write(io->ctx,target,records[0],HOOF_SLICE_WIRE) ||
       io->read(io->ctx,target,records[1],HOOF_SLICE_WIRE,&size)!=HOOF_SAVE_LOADED ||
       size!=HOOF_SLICE_WIRE || memcmp(records[0],records[1],HOOF_SLICE_WIRE) ||
       !hoof_slice_decode(&decoded,records[1],size)) return 0;
    s->world.generation=generation+1u;
    return 1;
}

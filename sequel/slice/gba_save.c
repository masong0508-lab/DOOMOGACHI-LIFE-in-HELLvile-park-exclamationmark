#include "slice_save.h"
#include "doomo/platform.h"

/* Implemented only by the sequel's flash variant. */
int hoof_flash_read(unsigned bank,void *out,uint32_t capacity,uint32_t *size);

static int read_bank(void *ctx,unsigned bank,uint8_t *out,size_t capacity,size_t *size)
{
    uint32_t n=0;
    int status;
    (void)ctx;
    status=hoof_flash_read(bank,out,(uint32_t)capacity,&n);
    *size=n;
    return status;
}
static int write_bank(void *ctx,unsigned bank,const uint8_t *in,size_t size)
{
    (void)ctx;
    return plat_save_write((int)bank,in,(uint32_t)size);
}
static const HoofSliceIO io={NULL,read_bank,write_bank};
int hoof_gba_load(HoofSlice *s) { return hoof_slice_load(&io,s); }
int hoof_gba_save(HoofSlice *s) { return hoof_slice_save(&io,s); }

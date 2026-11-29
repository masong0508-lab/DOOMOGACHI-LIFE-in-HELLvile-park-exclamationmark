#ifndef HOOF_SLICE_SAVE_H
#define HOOF_SLICE_SAVE_H
#include "slice.h"

enum { HOOF_SAVE_EMPTY=0, HOOF_SAVE_LOADED=1, HOOF_SAVE_CORRUPT=-1,
       HOOF_SAVE_IO=-2, HOOF_SAVE_FOREIGN=-3 };
typedef struct {
    void *ctx;
    /* Write at most capacity bytes, report actual record length. Empty means
     * genuinely erased/missing, never an unreadable, foreign or torn record. */
    int (*read)(void *ctx,unsigned bank,uint8_t *out,size_t capacity,size_t *size);
    /* Return 1 only after the complete data reaches the medium. */
    int (*write)(void *ctx,unsigned bank,const uint8_t *in,size_t size);
} HoofSliceIO;

/* Exclusive synchronous operations: callbacks and the caller must keep the
 * live slice stable. Internal bounded scratch is shared, not reentrant.
 * Load changes the destination only on LOADED; save advances its generation
 * only after exact valid readback, and returns exactly 0 or 1. */
int hoof_slice_load(const HoofSliceIO *io,HoofSlice *s);
int hoof_slice_save(const HoofSliceIO *io,HoofSlice *s);
int hoof_gba_load(HoofSlice *s);
int hoof_gba_save(HoofSlice *s);
#endif

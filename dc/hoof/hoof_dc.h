#ifndef DC_HOOF_H
#define DC_HOOF_H
/* Where the 240 x 160 picture sits on the 320 x 240 canvas (whole 2x). */
#define HOOF_DC_X 40
#define HOOF_DC_Y 40
void dc_hoof_present(void);   /* move the drawn picture there, matte around it */

#include "slice.h"
#include "vms.h"

/* The hardware adapter holds the same VMU and its filesystem lock for an
 * entire load or save, including the checkpoint's readback. */
int dc_hoof_load(const VmuIo *io, HoofSlice *slice);
int dc_hoof_save(const VmuIo *io, HoofSlice *slice);
void dc_hoof_run(void);
extern int dc_hoof_two_fields;
void dc_hoof_draw(int halfway);
void dc_hoof_frame(uint32_t buttons);

#endif

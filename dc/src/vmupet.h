/* vmupet.h - the pet on the VMU's screen (owner: dreamcast; vmupet.c). Portable. */
#ifndef DC_VMUPET_H
#define DC_VMUPET_H

#include <stdint.h>

void dc_vmupet_draw(uint8_t *bits, uint32_t t);  /* the picture now (doomo/lcd48.h); all clear without a pet */
void dc_vmupet_poll(uint32_t t);                 /* once a tick, at its end: sends the picture when it changed */

#endif

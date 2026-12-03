#ifndef HOOF_PEG_WATCH_H
#define HOOF_PEG_WATCH_H

#include "doomo/types.h"

void hoof_watch_prepare(const DoomoImage *imprint);
void hoof_watch_open(int signed_already);
/* Returns true exactly when a viewer identifies the west toe first. */
int hoof_watch_tick(uint32_t pressed, int signed_already);
void hoof_watch_draw(const char *witness, const char *notice);

#endif

#ifndef HOOF_STUDIO_H
#define HOOF_STUDIO_H
#include "slice.h"
#include "doomo/platform.h"

typedef enum { HOOF_STUDIO, HOOF_BANDSTAND, HOOF_JUKEBOX } HoofMusicPlace;
HoofMusicPlace hoof_music_place(const HoofSlice *s);
void hoof_studio_open(const HoofSlice *s);
void hoof_studio_stop(void);
int hoof_studio_input(HoofSlice *s, uint32_t pressed);
void hoof_studio_draw(const HoofSlice *s, const DoomoImage *const portraits[2], const char *notice);
#endif

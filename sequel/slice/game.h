#ifndef HOOF_GAME_H
#define HOOF_GAME_H
#include <stdint.h>

/* Handheld and PS1 present only the completed tick. Host tests exercise
 * the two-refresh path shared by indexed PS2 and NTSC Dreamcast.
 * Native PVR submits one complete pose per tick and still polls twice. */
#if !defined(DOOMO_PLATFORM_GBA) && !defined(DOOMO_PLATFORM_PS1) && !defined(HOOF_PVR_FIELD)
#define HOOF_TWO_REFRESHES 1
#endif
void hoof_game_init(void);
/* A 60 Hz port runs one tick per two refreshes. Draw halfway through
 * the accepted move first, then at its endpoint on the next refresh. */
void hoof_game_sample(uint32_t buttons);
void hoof_game_tick(uint32_t buttons);
/* True when the first drawing needs an endpoint on the second refresh. */
int hoof_game_needs_endpoint(void);
void hoof_game_draw(int halfway);
void hoof_game_frame(uint32_t buttons);
void hoof_game_idle(int (*lines_left)(void));

#endif

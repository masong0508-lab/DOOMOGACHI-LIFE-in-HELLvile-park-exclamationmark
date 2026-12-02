#ifndef HOOF_GAME_H
#define HOOF_GAME_H
#include <stdint.h>

void hoof_game_init(void);
/* A 60 Hz port runs one tick per two refreshes. Draw halfway through
 * the accepted move first, then at its endpoint on the next refresh. */
void hoof_game_sample(uint32_t buttons);
void hoof_game_tick(uint32_t buttons);
int hoof_game_camera_moved(void);
void hoof_game_draw(int halfway);
void hoof_game_frame(uint32_t buttons);

#endif

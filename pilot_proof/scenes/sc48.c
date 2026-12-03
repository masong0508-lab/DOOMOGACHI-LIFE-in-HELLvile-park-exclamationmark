/* SC48: third eyecatch, 150 native frames. */
#include "eyecatch_candles.h"
#define SHOTS(X) X(main, 5.0)
#include "scene_tl.h"
void scene_main(int f,int n){(void)n;ec3_draw(f,1);}
void scene_main_audio(double t0,double dur){(void)t0;(void)dur;}
void tk_music(void){ec3_music(1);}

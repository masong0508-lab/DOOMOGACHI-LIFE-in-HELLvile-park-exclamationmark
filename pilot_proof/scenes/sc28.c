/* SC28 EC1-OUT: the lantern. No dialogue, exactly 150 frames. */
#include "eyecatch_lantern.h"
#define SHOTS(X) X(main, 5.0)
#include "scene_tl.h"
void scene_main(int f,int n){(void)n;ec1_draw(f,0);}
void scene_main_audio(double t0,double dur){(void)t0;(void)dur;}
void tk_music(void){ec1_music(0);}

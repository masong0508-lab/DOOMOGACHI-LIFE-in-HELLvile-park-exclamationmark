/* SC29 EC1-IN: same lantern, changed interior. No dialogue. */
#include "eyecatch_lantern.h"
#define SHOTS(X) X(main, 5.0)
#include "scene_tl.h"
void scene_main(int f,int n){(void)n;ec1_draw(f,1);}
void scene_main_audio(double t0,double dur){(void)t0;(void)dur;}
void tk_music(void){ec1_music(1);}

/* SC39 EC2-IN: same layout, demon in second eggshell. */
#include "eyecatch_eggs.h"
#define SHOTS(X) X(main,5.0)
#include "scene_tl.h"
void scene_main(int f,int n){(void)n;ec2_draw(f,1);}
void scene_main_audio(double t0,double dur){(void)t0;(void)dur;}
void tk_music(void){ec2_music(1);}

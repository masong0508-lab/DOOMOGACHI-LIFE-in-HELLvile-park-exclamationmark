/* Same field implementation as the console, with only a deterministic
 * model height function for this numerical geometry test. */
#include <assert.h>
#include <stdio.h>
#include "../../sequel/slice/field3d/f3_field.c"

int hoof_slice_ground(int x, int y)
{
    /* One sloping scene and one level scene. */
    return y < 400 ? (x + y) / 4 - 140 : 0;
}
/* No town lake in this model. */
int hoof_town_lake_depth(int x, int y) { (void)x; (void)y; return 0; }

static int all_corners(const Object *o)
{
    if (o->z0 > o->z1) return 0;
    for (unsigned bits=0; bits<8; ++bits) {
        CV c;
        c.vx=(bits&1 ? o->x1 : o->x0)-cam_x;
        c.d=cam_y-(bits&2 ? o->y1 : o->y0);
        c.vy=cam_z-(bits&4 ? o->z1 : o->z0);
        for (int pl=0;pl<5;++pl) if (plane(&c,pl)<1.0f) return 0;
    }
    return 1;
}

static float unpruned_ground(float x,float y)
{
    float h=(float)hoof_slice_ground((int)x,(int)y);
    float d=water_depth(x,y);
    if (d>0) { float t=d>12 ? 1 : d/12; h=-4-11*t*(2-t); }
    else if (d>-10) { float t=1+d/10; h=-4.0f*t*t*(3-2*t); }
    return h;
}

int main(void)
{
    unsigned accepted=0, cases=0, samples=0;
    for (int p=0;p<3;++p) {
        pond_n[p]=3;
        pond_sec[p][0]=(Section){180+p*200,15+p*180,40+p*180};
        pond_sec[p][1]=(Section){219+p*200,-8+p*180,64+p*180};
        pond_sec[p][2]=(Section){380+p*200,31+p*180,58+p*180};
        bounds_pond((unsigned)p);
    }
    for(int x=-30;x<575;++x) for(int y=140;y<840;y+=3) {
        float xx=x+.25f, yy=y+.75f;
        assert(ground(xx,yy)==unpruned_ground(xx,yy));
        ++samples;
    }
    WV v[4];
    decal_corners(v,120,330,14,7,0.8f);
    assert(v[0].z < v[2].z && v[0].z < v[1].z && v[0].z < v[3].z);
    for (int i=0;i<4;++i) {
        assert(v[i].z==ground(v[i].x,v[i].y)+0.8f);
        assert(v[i].u==(float)(i==1||i==2) && v[i].v==(float)(i>=2));
    }
    decal_corners(v,1000,900,14,7,1.0f);
    for (int i=0;i<4;++i) assert(v[i].z==1.0f);

    /* Translate continuously across all frustum planes in both backend
     * builds. Exact acceptance matters: a false positive skips clipping. */
    for (int camera=-47;camera<680;camera+=87) for(int z=-68;z<=120;z+=31) {
        cam_x = camera+0.123f; cam_y = 600-camera*0.3f; cam_z = z+0.321f;
        for (int x=-280;x<976;x+=31) for(int y=-100;y<1024;y+=41)
            for (int w=1;w<140;w*=3) {
                Object o={.x0=x+0.21f,.x1=x+w+0.41f,.y0=y-0.42f,.y1=y+w+0.39f,
                          .z0=z-21.0f-w/2,.z1=z+23.0f+w/3};
                int ref=all_corners(&o), actual=box_inside(&o);
                assert(ref==actual);
                accepted+=(unsigned)actual; ++cases;
            }
    }
    assert(accepted>1000 && accepted<cases);
    printf("%u box checks (%u fully enclosed), %u terrain samples, quad follows slope and preserves flat UVs\n",cases,accepted,samples);
    return 0;
}

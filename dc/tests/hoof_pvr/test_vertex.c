#include <assert.h>
#include <math.h>
#include "pvr_math.h"

static int near(float a, float b) { return fabsf(a - b) < 0.0001f; }

int main(void)
{
    H3Vert a = {0, H3_VIEW_TOP, 0.25f, 0.125f, 0.5f, 65535, 128, 64, 32, 128, 255};
    H3Vert b = {H3_W, H3_VIEW_BOTTOM, 0, 0, 1, 0, 128, 64, 32, 128, 0};
    DcHoofPV p = dc_hoof_vertex(&a, 1, 1, 0x123456, 0);
    assert(near(p.x, 80) && near(p.y, 110));
    assert(near(p.u, 0.5f) && near(p.v, 0.25f));
    assert(near(p.z, 32.0f));
    assert(p.argb == 0xffff8040 && p.offset == 0);
    p = dc_hoof_vertex(&b, 0, 1, 0x123456, 0);
    assert(near(p.x, 560) && near(p.y, 328));
    assert(p.argb == 0xff000000 && p.offset == 0x123456);
    p = dc_hoof_vertex(&b, 0, 0, 0xffffff, 1);
    assert(p.z > 0.0002f && p.z < 1.0f / 1500 && p.z > dc_hoof_vertex(&b, 0, 0, 0, 0).z);
    b.q = 1.0f/1500.0f;
    assert(dc_hoof_vertex(&b,0,1,0,0).z > 0.001f);
    assert(dc_hoof_vertex(&b,0,0,0,0).z > 0.0001f);
    assert(p.argb == 0xff804020 && !p.offset);
    assert(dc_hoof_argb4444(0x80fa7e02) == 0xf07f);
    assert(dc_hoof_argb4444(0x00ffffff) == 0x0fff);
    assert(dc_hoof_argb4444(0x40ffffff) == 0x8fff);
    for (unsigned c=0; c<256; ++c) for (unsigned f=0; f<256; ++f) {
        unsigned rgb=(c<<16) | ((255-c)<<8) | ((c*73)&255);
        unsigned expected=0;
        for (unsigned shift=0; shift<=16; shift+=8)
            expected |= ((((rgb>>shift)&255)*f+127)/255) << shift;
        assert(dc_hoof_modulate(rgb,f)==expected);
    }
    return 0;
}

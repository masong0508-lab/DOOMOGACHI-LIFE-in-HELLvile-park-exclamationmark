/* Render live field vertices using independent triangle coverage. This
 * deliberately previews polygons only, not the software sky, sprites, HUD
 * or rectangle artwork; it does not predict GS pixel coverage or timing. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "game2d.h"
#include "../../sequel/slice/park_view.h"
#include "../../sequel/slice/slice.h"
#include "doomo/palette.h"

static uint8_t frame[PS2_GAME_W * PS2_GAME_H];
static uint8_t baseline[sizeof frame], daylight[sizeof frame];
static unsigned polygons, triangles;
static int top, bottom;

static int min(int a, int b) { return a < b ? a : b; }
static int max(int a, int b) { return a > b ? a : b; }

/* Pixel centres in doubled screen coordinates; s64 keeps edge arithmetic
 * safe even for large near-plane vertices outside the scissor. */
static int64_t edge(HoofParkPoint a, HoofParkPoint b, int x2, int y2)
{
    return (int64_t)(b.x-a.x)*(y2-2*a.y) - (int64_t)(b.y-a.y)*(x2-2*a.x);
}

static void triangle(HoofParkPoint a, HoofParkPoint b, HoofParkPoint c, uint8_t ink)
{
    int64_t winding = edge(a,b,2*c.x,2*c.y);
    if (!winding) return;
    int x0=max(0,min(a.x,min(b.x,c.x))), x1=min(PS2_GAME_W,max(a.x,max(b.x,c.x)));
    int y0=max(top,min(a.y,min(b.y,c.y))), y1=min(bottom,max(a.y,max(b.y,c.y)));
    if (x0>=x1 || y0>=y1) return;
    ++triangles;
    for (int y=y0;y<y1;++y) for (int x=x0;x<x1;++x) {
        int64_t ab=edge(a,b,2*x+1,2*y+1), bc=edge(b,c,2*x+1,2*y+1), ca=edge(c,a,2*x+1,2*y+1);
        if (winding>0 ? ab>=0 && bc>=0 && ca>=0 : ab<=0 && bc<=0 && ca<=0)
            frame[y*PS2_GAME_W+x]=ink;
    }
}

static void draw(const HoofParkPoint *p, int n, uint8_t ink, int y0, int y1)
{
    assert(n>=3 && n<=10 && y0==15 && y1==124);
    top=y0;
    bottom=y1;
    ++polygons;
    for (int i=1;i+1<n;++i) triangle(p[0],p[i],p[i+1],ink);
}

static void write_preview(const char *filename)
{
    FILE *f=fopen(filename,"wb");
    assert(f);
    fprintf(f,"P6\n%d %d\n255\n",PS2_GAME_W,PS2_GAME_H);
    for (unsigned i=0;i<sizeof frame;++i) {
        uint16_t c=doomo_palette[frame[i]];
        fputc((c&31)*255/31,f);
        fputc(((c>>5)&31)*255/31,f);
        fputc(((c>>10)&31)*255/31,f);
    }
    assert(fclose(f)==0);
}

int main(int argc, char **argv)
{
    static const uint8_t pixels[16*24]={[8]=5,[24]=6,[25]=7,[281]=8};
    const DoomoImage body={16,24,pixels,11};
    const int cameras[][2]={{168,404},{640,920},{785,860}};
    hoof_park_prepare();
    for (unsigned v=0;v<sizeof cameras/sizeof *cameras;++v) {
        int x=cameras[v][0], y=cameras[v][1];
        for (unsigned dusk=0;dusk<2;++dusk) {
            unsigned stage=dusk ? HOOF_CALL_EN_ROUTE : 0;
            memset(ps2_indexed_fb,0,sizeof frame);
            hoof_park_view(x,y,&body,1,1,stage,0,0,NULL,NULL,0);
            memcpy(baseline,ps2_indexed_fb,sizeof frame);
            memset(ps2_indexed_fb,0,sizeof frame);
            memset(frame,0,sizeof frame);
            polygons=triangles=0;
            hoof_park_polygon_preview(draw);
            hoof_park_view(x,y,&body,1,1,stage,0,0,NULL,NULL,0);
            hoof_park_polygon_preview(NULL);
            assert(!memcmp(baseline,ps2_indexed_fb,sizeof frame));
            unsigned cover=0;
            for (int py=0;py<PS2_GAME_H;++py)
                for (int px=0;px<PS2_GAME_W;++px)
                    if (frame[py*PS2_GAME_W+px]) {
                        assert(py>=15 && py<124);
                        ++cover;
                    }
            assert(polygons>=40 && triangles>=40 && cover>3000);
            if (dusk) assert(memcmp(daylight,frame,sizeof frame));
            else memcpy(daylight,frame,sizeof frame);
            printf("Hoof polygon preview %u, dusk=%u: %u polygons, %u triangles, %u pixels, indexed output unchanged\n",
                   v,dusk,polygons,triangles,cover);
            if (!v && !dusk && argc==2) write_preview(argv[1]);
        }
    }
    return 0;
}

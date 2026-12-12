/* Check the T8 row planner against a per-pixel CT16 reference, with
 * palette aliases, a partial last page, separated changes and guard bytes. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "indexed_present.h"

enum { W=320, H=240, GUARD=16 };
static uint8_t frame[W*H], last[W*H+GUARD], video[W*H];
static uint16_t colors[256];
static uint32_t seed=0x2345FE12u;
static int failures, checks;
#define CHECK(p) do{checks++;if(!(p)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#p);failures++;}}while(0)
static uint32_t rand32(void)
{
    seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
    return seed;
}
static void expect_rows(int width, int height, int first, int rows, int resident)
{
    Ps2TextureRows change=ps2_indexed_changed_rows(frame,last,width,height,colors,resident);
    CHECK(change.first_row==first && change.rows==rows);
    CHECK(change.first_row>=0 && change.first_row+change.rows<=height);
    CHECK((change.rows*width)%16==0);
    CHECK(!memcmp(frame,last,(size_t)width*height));
    if(change.rows)memcpy(video+change.first_row*width,frame+change.first_row*width,(size_t)change.rows*width);
    int matches=1;
    for(int i=0;i<width*height;++i)if(colors[video[i]]!=colors[frame[i]])matches=0;
    CHECK(matches);
}
static void test_size(int width, int height)
{
    memset(last,0xB4,sizeof last);
    memset(frame,0,sizeof frame);
    memset(video,0x3F,sizeof video);
    expect_rows(width,height,0,height,0);
    expect_rows(width,height,0,0,1);
    frame[64*width+15]=14;  /* 14 and 0 are both black */
    expect_rows(width,height,0,0,1);
    frame[63*width+15]=22;frame[128*width+5]=64;
    expect_rows(width,height,63,66,1);
    /* A later index change that aliases black must not extend the transfer,
     * even across different pages. Test both ends of every page. */
    for(int y=0;y<height;++y){
        int xy=y*width+(y%2 ? width-1 : 0);
        frame[xy]=frame[xy]==21 ? 22 : 21;
        frame[height*width-2]^=14;
        int end=y/64*64+63;
        if(end>=height)end=height-1;
        frame[end*width+7]^=14;
        expect_rows(width,height,y,1,1);
        expect_rows(width,height,0,0,1);
    }
    for(int i=0;i<1000;++i){
        int y=(int)(rand32()%(unsigned)height), x=(int)(rand32()%(unsigned)width);
        uint8_t value=(uint8_t)rand32();
        int dirty=colors[frame[y*width+x]]!=colors[value];
        int first=dirty ? y : 0;
        int rows=dirty ? y+1-first : 0;
        frame[y*width+x]=value;
        expect_rows(width,height,first,rows,1);
    }
    for(int i=width*height;i<width*height+GUARD;++i)CHECK(last[i]==0xB4);
}
int main(void)
{
    for(unsigned i=0;i<256;++i){
        unsigned slot=(i/32)*32+(i%8)+((i/16)%2)*8+((i/8)%2)*16;
        CHECK(ps2_csm1_slot(i)==slot);
        colors[i]=(uint16_t)((i*121u)&32767u);
    }
    colors[14]=colors[0];
    CHECK(ps2_clut_rgba(0x7C1F)==0x80FF00FFu);
    CHECK(ps2_clut_rgba(0x03E0)==0x8000FF00u);
    test_size(W,H);
    test_size(240,160);
    printf("PS2 indexed row updates: %d checks, %d failures\n",checks,failures);
    return failures!=0;
}

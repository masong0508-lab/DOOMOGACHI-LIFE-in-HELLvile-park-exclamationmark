/* Exercise the real town hook, atlas, GS packet builder and indexed HUD
 * against a recording DMA sink. The separate raster test checks pixels. */
#include <stdio.h>
#include <string.h>
#include <dmaKit.h>
#include "game2d.h"
#include "town3d/t3_hook.h"
#include "town3d/t3_town.h"

int ps2_town_init(GSGLOBAL *gs);
static int failures, indexed_draws, sends, refs, keyed, calls, fail_alloc;
/* gsKit_queue_exec checks the final inline DMA tag before submitting a
 * queue, even when there are earlier DMA references in the chain. */
static int inline_qwords;
static u32 next_byte = 0x1c2000, keyed_addr;
static u64 chain[2];
static const H3Qword *packet;
static size_t synced;
static int hud_uploads, first_row, rows;
#define CHECK(c) do { ++calls; if (!(c)) { ++failures; fprintf(stderr, "failed at %d: %s\n",__LINE__,#c); } } while (0)

u32 gsKit_vram_alloc(GSGLOBAL *gs, u32 size, int type)
{
    (void)gs; (void)type;
    if (fail_alloc) return GSKIT_ALLOC_ERROR;
    u32 at = next_byte;
    next_byte += (size+255u) & ~255u;
    CHECK(next_byte <= 4u*1024*1024);
    return at;
}
u32 gsKit_texture_size(int w,int h,int psm) { return w*h*(psm == GS_PSM_CT32 ? 4 : 1); }
void gsKit_setup_tbw(GSTEXTURE *t) { t->TBW = 6; }
void gsKit_set_clamp(GSGLOBAL *gs, int mode)
{
    (void)gs;
    CHECK(mode == GS_CMODE_CLAMP);
    inline_qwords += 2;
}
void gsKit_texture_send(u32 *data,int w,int h,u32 address,u32 psm,u32 tbw,uint8_t clut)
{
    (void)w; (void)h; (void)psm; (void)tbw; (void)clut;
    if (data[0] == 0) {
        keyed_addr = address;
        CHECK((data[1] >> 24) == 128);
        ++keyed;
    }
}
void gsKit_prim_sprite(GSGLOBAL *gs,float x,float y,float r,float b,int z,u64 color)
{ (void)gs; (void)x; (void)y; (void)r; (void)b; (void)z; (void)color; }
void gsKit_prim_sprite_texture(GSGLOBAL *gs,GSTEXTURE *t,float x,float y,float u,float v,
                               float r,float b,float s,float q,int z,u64 color)
{
    (void)gs; (void)t; (void)x; (void)y; (void)u; (void)v; (void)r; (void)b;
    (void)s; (void)q; (void)z; (void)color;
    ++indexed_draws;
}
u64 *gsKit_heap_alloc_dma(GSGLOBAL *gs, int n, int bytes)
{
    (void)gs;
    CHECK(n==1 && bytes==16);
    inline_qwords = 0;
    ++refs;
    return chain;
}
void dmaKit_wait_fast(void) {}
void SyncDCache(void *first,void *end)
{
    packet = first;
    synced = (uintptr_t)end - (uintptr_t)first;
    CHECK(((uintptr_t)first & 15u) == 0);
}
void dmaKit_send_chain(u16 channel,void *data,u32 count)
{
    const u64 (*c)[2] = data;
    CHECK(channel == DMA_CHANNEL_GIF && count == 12);
    CHECK((c[8][0] & 0xffffu)*16 == synced);
    CHECK((u32)(c[8][0] >> 32) == (u32)(uintptr_t)packet);
    if ((c[2][0] >> 56) == GS_PSM_T8) {
        ++hud_uploads;
        first_row = (int)(c[3][0] >> 48);
        rows = (int)(c[4][0] >> 32);
    }
    ++sends;
}

int main(void)
{
    static DoomoMap m;
    static const DoomoMapDef def={.w=40,.h=40,.name="Town presenter test"};
    GSGLOBAL gs={.Width=640,.Height=480,.ZBuffer=0x12c000,.PSMZ=0x0a};
    m.def=&def; m.w=m.h=40; m.ambient=15;
    for (int i=0;i<1600;++i) m.cells[i]=(DoomoCell){.floor_tex=TEX_GRASS,.light=12};
    DoomoOverworldView v={&m,1280*65536,1280*65536,0,0,320,240,NULL,0,15,0,0,40};
    palette_init();
    textures_init();
    CHECK(ps2_game2d_init(&gs));
    CHECK(!ps2_town_init(&gs) && !ps2_town_ready);
    gs.ZBuffering=GS_SETTING_ON;
    fail_alloc=1;
    CHECK(!ps2_town_init(&gs) && !ps2_town_ready);
    plat_overworld(&v);
    CHECK(!ps2_town_pending && ps2_indexed_fb[0]!=0);
    fail_alloc=0;
    CHECK(ps2_town_init(&gs) && ps2_town_ready && keyed==1);
    plat_clear(PAL_BLACK);
    ps2_game2d_present(&gs,1);
    CHECK(indexed_draws==1 && hud_uploads==1);
    plat_overworld(&v);
    CHECK(ps2_town_pending && ps2_indexed_fb[0]==0);
    plat_rect(0,7,10,1,PAL_BLACK);
    plat_shade_rect(0,0,320,240,7);
    ps2_game2d_present(&gs,1);
    CHECK(refs==1 && !ps2_town_pending && hud_uploads==2 && rows==240);
    CHECK(inline_qwords > 0);
    unsigned used=(unsigned)(chain[0] & 0xffffu);
    CHECK(used>20 && used<=T3_PACKET_QW && synced==used*16 && (packet[used-2].lo & 0x8000u));
    int found=0;
    for (unsigned i=0;i<used;++i)
        if (packet[i].hi==H3_TEX0 && ((packet[i].lo>>20)&63)==GS_PSM_T8 &&
            ((packet[i].lo>>37)&0x3fff)==keyed_addr/256 && (packet[i].lo>>61)==1) found=1;
    CHECK(found);
    int old_sends=sends;
    u64 ref=chain[0];
    ps2_game2d_present(&gs,0);
    CHECK(sends==old_sends && refs==2 && chain[0]==ref);
    CHECK(inline_qwords > 0);
    plat_overworld(&v);
    ps2_game2d_present(&gs,1);
    CHECK(refs==3 && hud_uploads==3 && first_row==7 && rows==1);

    /* 65 distinct images cannot share 64 slots in one deferred packet.
     * The indexed fallback must replace this frame before the HUD draws. */
    DoomoImage images[65];
    DoomoBillboard crowd[65];
    static const uint8_t pixels[4]={PAL_WHITE,PAL_WHITE,PAL_WHITE,PAL_WHITE};
    for (int i=0;i<65;++i) {
        images[i]=(DoomoImage){2,2,pixels,(uint32_t)(i+1)};
        crowd[i]=(DoomoBillboard){v.cx,v.cy,0,&images[i],256,BB_FULLBRIGHT,0};
    }
    v.sprites=crowd; v.sprite_count=65;
    plat_overworld(&v);
    CHECK(!ps2_town_pending && ps2_indexed_fb[0]!=0);
    ps2_game2d_present(&gs,1);
    CHECK(indexed_draws==2 && refs==3);
    v.sprite_count=64;
    plat_overworld(&v);
    CHECK(ps2_town_pending);
    ps2_game2d_present(&gs,1);
    CHECK(refs==4);
    plat_clear(PAL_BLACK);
    ps2_game2d_present(&gs,1);
    CHECK(indexed_draws==3 && refs==4);
    printf("PS2 town presenter: %d checks, %d failures\n",calls,failures);
    return failures!=0;
}

/* Execute the cartridge's real ARM/Thumb tile builder in mGBA. Check all
 * palette indices, light levels, night/tint thresholds, map composition,
 * destination guards and overlay/missing-texture fallbacks against an
 * independent scalar oracle. Source and map alignments vary independently.
 *
 * cc -std=gnu99 -O2 -Wall -Wextra -Werror test_ow_tile_lighting.c -lmgba -o test_ow_tile_lighting
 * test_ow_tile_lighting BASE.gba BASE.nm NEW.gba NEW.nm [--require-faster|--require-uniform-faster]
 * Same-ROM comparisons are supported; --require-faster is only for a
 * deliberately different baseline. --require-uniform-faster separately
 * gates each gameplay coverage pair (0/0, 0/16, 16/0, 16/16), retaining all
 * partial-coverage comparisons and the original all-threshold speed gate.
 * Synthetic source/map cycle totals isolate the builder and must not be
 * reported as gameplay FPS.
 */
#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/core/timing.h>
#include <mgba/internal/arm/arm.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 240
#define H 160
#define PAGE 0x06000000u
#define RETURN_PC 0x03007b00u
#define STACK 0x03007b00u
#define STACK_LOW (STACK - 5632u)
#define GUARD 32u
#define SHADE_PAGE (PAGE + 64u)

typedef struct Game {
    struct mCore *core;
    color_t *video;
    uint32_t invalidate, overlay, source;
    uint32_t owf, cache, maps, lit, builder, ovlcur, texture, blends;
    uint64_t last_cycles;
} Game;

static unsigned failures, cases, helper_cases, uniform_cases, missing_tex, missing_avg;

static void quiet_log(struct mLogger *logger, int category, enum mLogLevel level,
                      const char *format, va_list args)
{ (void)logger; (void)category; (void)level; (void)format; (void)args; }

static uint32_t symbol(const char *path, const char *name)
{
    FILE *f = fopen(path, "r");
    char line[512], label[256], kind;
    unsigned address;
    if (!f) { perror(path); exit(2); }
    while (fgets(line, sizeof line, f))
        if (sscanf(line, "%x %c %255s", &address, &kind, label) == 3 && !strcmp(label, name)) {
            fclose(f); return address;
        }
    fclose(f); return 0;
}

static Game load_game(const char *rom, const char *nm)
{
    Game g = {0};
    unsigned i;
    /* Fixture maps and the guarded output live above linked EWRAM. */
    uint32_t end = symbol(nm, "__ewram_end");
    if (end < 0x02000000u || end > 0x02040000u) {
        fprintf(stderr, "missing or invalid __ewram_end in %s\n", nm); exit(2);
    }
    g.source = (end + 3u) & ~3u;
    if (g.source + 928u > 0x02040000u ||
        symbol(nm, "__iwram_bss_end") > STACK_LOW) {
        fprintf(stderr, "insufficient free EWRAM for renderer test in %s\n", nm); exit(2);
    }
    g.owf = symbol(nm, "owf");
    g.cache = symbol(nm, "lc");
    g.maps = symbol(nm, "doomo_colormap");
    g.blends = symbol(nm, "doomo_art_tintblend");
    g.lit = symbol(nm, "ow_lit");
    g.builder = symbol(nm, "ow_build_tile");
    g.ovlcur = symbol(nm, "ovl_cur");
    g.texture = symbol(nm, "texture_pixels");
    g.invalidate = symbol(nm, "ow_invalidate");
    g.overlay = symbol(nm, "iwram_ovl_use");
    if (!g.owf || !g.cache || !g.maps || !g.lit || !g.ovlcur ||
        !g.texture || !g.invalidate || !g.overlay) {
        fprintf(stderr, "missing tile renderer symbols in %s\n", nm); exit(2);
    }
    g.core = mCoreFind(rom);
    if (!g.core || !g.core->init(g.core)) { fprintf(stderr, "cannot initialize %s\n", rom); exit(2); }
    mCoreInitConfig(g.core, NULL);
    mCoreConfigSetDefaultIntValue(&g.core->config, "skipBios", 1);
    mCoreConfigSetDefaultValue(&g.core->config, "idleOptimization", "ignore");
    mCoreLoadConfig(g.core);
    g.video = calloc(W * H, sizeof *g.video);
    g.core->setVideoBuffer(g.core, g.video, W);
    if (!mCoreLoadFile(g.core, rom)) { fprintf(stderr, "cannot load %s\n", rom); exit(2); }
    g.core->reset(g.core);
    for (i = 0; i < 90; ++i) g.core->runFrame(g.core);
    /* Test calls run outside the game loop, with audio DMA/interrupts stopped.
     * All rendering, texture lookup and VRAM accesses still execute on ARM7. */
    g.core->busWrite16(g.core, 0x04000208, 0);
    for (i = 0; i < 4; ++i) {
        g.core->busWrite16(g.core, 0x040000ba + i * 12, 0);
        g.core->busWrite16(g.core, 0x04000102 + i * 4, 0);
    }
    return g;
}

static void reg_write(Game *g, const char *name, uint32_t value)
{
    if (!g->core->writeRegister(g->core, name, &value)) {
        fprintf(stderr, "cannot write register %s\n", name); exit(2);
    }
}

static int call5(Game *g, uint32_t address, int thumb, uint32_t a, uint32_t b,
                  uint32_t c, uint32_t d, uint32_t e)
{
    struct ARMCore *cpu = g->core->cpu;
    unsigned steps, r;
    uint64_t start;
    for (r = 0; r < GUARD; ++r) {
        g->core->busWrite8(g->core, STACK_LOW + r, 0xd7);
        g->core->busWrite8(g->core, STACK + 8u + r, 0xd7);
    }
    /* AAPCS: the fifth argument is on the caller's stack, before the
     * callee saves any registers. The return sentinel is never executed. */
    g->core->busWrite32(g->core, STACK, e);
    reg_write(g, "cpsr", 0xdfu | (thumb ? 0x20u : 0));
    reg_write(g, "sp", STACK);
    reg_write(g, "lr", RETURN_PC);
    cpu->gprs[0] = (int32_t)a; cpu->gprs[1] = (int32_t)b;
    cpu->gprs[2] = (int32_t)c; cpu->gprs[3] = (int32_t)d;
    for (r = 4; r <= 11; ++r) cpu->gprs[r] = (int32_t)(0x12340000u + r);
    cpu->halted = 0;
    reg_write(g, "pc", address);
    start = mTimingGlobalTime(g->core->timing);
    for (steps = 0; steps < 2000000u; ++steps) {
        uint32_t pc = (uint32_t)cpu->gprs[15] - (cpu->executionMode == MODE_THUMB ? 2u : 4u);
        if (pc == RETURN_PC) break;
        g->core->step(g->core);
    }
    g->last_cycles = mTimingGlobalTime(g->core->timing) - start;
    if (steps == 2000000u) { fprintf(stderr, "renderer call did not return at %08x\n", address); ++failures; return 0; }
    if ((uint32_t)cpu->gprs[13] != STACK) { fprintf(stderr, "stack not restored\n"); ++failures; return 0; }
    for (r = 4; r <= 11; ++r) if ((uint32_t)cpu->gprs[r] != 0x12340000u + r) {
        fprintf(stderr, "callee register r%u not restored\n", r); ++failures; return 0;
    }
    for (r = 0; r < GUARD; ++r) if (g->core->busRead8(g->core, STACK_LOW + r) != 0xd7 ||
                                  g->core->busRead8(g->core, STACK + 8u + r) != 0xd7) {
        fprintf(stderr, "stack guard changed at %08x\n", address); ++failures; return 0;
    }
    return 1;
}

static int call(Game *g, uint32_t address, int thumb, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    return call5(g, address, thumb, a, b, c, d, 0);
}


#define TEX 0x06010000u
#define CM 0x06014000u
/* offsetof(OwLit, frame_tex): overworld.c asserts the same number. */
#define LC_FRAME_TEX 40u
static const unsigned char bayer[16] = {0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
static void setup(Game *g, const char *nm, unsigned night, unsigned tint, unsigned mode)
{
    struct mCore *c = g->core;
    uint32_t f = g->owf, lc = g->cache, cms = g->maps;
    (void)nm;
    unsigned i;
    if (!f || !lc || !cms) { fprintf(stderr,"missing builder symbols\n"); exit(2); }
    call(g,g->invalidate,1,0,0,0,0);
    c->busWrite32(c,lc+LC_FRAME_TEX+4,missing_tex ? 0 : TEX);
    c->busWrite32(c,cms,CM);
    c->busWrite32(c,f+28,night);
    c->busWrite32(c,f+32,tint);
    c->busWrite32(c,f+36,g->source);
    c->busWrite32(c,f+40,g->source+256u);
    for (i=0;i<256;++i) {
        c->busWrite8(c,g->source+i,mode ? (i*73u+41u)&255u : i);
        c->busWrite8(c,g->source+256u+i,mode ? (i*157u+61u)&255u : i);
    }
}
static unsigned cmap(unsigned p,unsigned lvl) { return (p*37u+lvl*23u+13u)&255u; }
static unsigned sample(unsigned x,unsigned y) { return (x/4u + (y/4u)*16u)&255u; }
static void fixture(Game *g)
{
    struct mCore *c=g->core;
    unsigned x,y,lvl,i;
    for (y=0;y<64;++y) for(x=0;x<64;x+=2)
        c->busWrite16(c,TEX+y*64u+x,sample(x,y) | sample(x+1,y)<<8);
    for(lvl=0;lvl<16;++lvl) for(i=0;i<256;i+=2)
        c->busWrite16(c,CM+lvl*256u+i,cmap(i,lvl)|cmap(i+1,lvl)<<8);
    call(g,g->overlay,1,5,0,0,0);
}
static uint64_t run(Game *g,const char *nm,unsigned n,unsigned t,unsigned lvl,unsigned mode,unsigned front)
{
    uint32_t lit=g->lit,out;
    unsigned y,x;
    struct mCore *c=g->core;
    setup(g,nm,n,t,mode);
    if(!call(g,lit,1,1,lvl,front,0))return 0;
    out=(uint32_t)((struct ARMCore*)c->cpu)->gprs[0];
    if(out<0x02000000u||out+256u>0x02040000u){fprintf(stderr,"bad tile pointer %08x\n",out);++failures;return 0;}
    for(y=0;y<16;++y)for(x=0;x<16;++x){
        unsigned want=0;
        if(!front || y<front){
            unsigned texel=missing_tex ? missing_avg :
                (front ? sample(x*4u+2u,(y*64u/front)&63u) : y*16u+x);
            want=cmap(texel,lvl);
            unsigned b=bayer[(y&3u)*4u+(x&3u)];
            if(b<n&&mode)want=(want*73u+41u)&255u;
            if(b<t&&mode)want=(want*157u+61u)&255u;
        }
        unsigned got=c->busRead8(c,out+y*16u+x);
        if(got!=want){fprintf(stderr,"tile n%u t%u l%u mode%u front%u at%u,%u got%u want%u\n",n,t,lvl,mode,front,x,y,got,want);++failures;return 0;}
    }
    ++cases;
    return g->last_cycles;
}

static void helper_guard(Game *g,const char *nm)
{
    /* The direct kernel is the fast path; guard every destination byte
     * and vary the source/map address alignment independently. */
    if(!g->builder)return;
    struct mCore *c=g->core;
    uint32_t dst;
    for(unsigned n=0;n<=16;++n)for(unsigned t=0;t<=16;++t)
        for(unsigned off=0;off<4;++off)for(unsigned co=0;co<4;++co){
            setup(g,nm,n,t,1);
            dst=g->source+608u+((off^co)&3u);
            for(unsigned i=0;i<320;++i)c->busWrite8(c,dst-32u+i,0xa7);
            if(!call(g,g->builder,0,dst,TEX+off,CM+co,0))return;
            for(unsigned i=0;i<320;++i){
                unsigned want=0xa7;
                if(i>=32&&i<288){
                    unsigned j=i-32,x=j&15u,y=j>>4;
                    unsigned at=off+(y*4+1)*64+x*4+1;
                    unsigned v=sample(at%64u,at/64u);
                    want=cmap((co+v)&255u,(co+v)>>8);
                    if(bayer[(y&3u)*4+(x&3u)]<n)want=(want*73u+41u)&255u;
                    if(bayer[(y&3u)*4+(x&3u)]<t)want=(want*157u+61u)&255u;
                }
                if(c->busRead8(c,dst-32u+i)!=want){
                    fprintf(stderr,"helper guard n%u t%u source+%u map+%u byte%u\n",n,t,off,co,i);
                    ++failures;return;
                }
            }
            ++helper_cases;
        }
    for(unsigned i=0;i<4096;++i) {
        if(c->busRead8(c,TEX+i)!=sample(i%64u,i/64u) ||
           c->busRead8(c,CM+i)!=cmap(i&255u,i>>8)) {
            fprintf(stderr,"source/map mutated at byte%u\n",i);++failures;return;
        }
    }
}

/* Gameplay selects 0/16 spatial coverage with these generated maps. Every
 * colour in the synthetic tile must receive the same strength-dependent
 * mapping, independent of its position within a 4x4 screen phase. */
static void uniform_tiles(Game *g,const char *nm)
{
    struct mCore *c=g->core;
    if(!g->blends)return;
    for(unsigned night=0;night<=16;++night)for(unsigned tint=0;tint<6;++tint)
        for(unsigned strength=0;strength<=16;++strength){
            unsigned level=(night+strength)&15u;
            uint32_t nmix=g->blends+(5u*17u+night)*256u;
            uint32_t tmix=g->blends+(tint*17u+strength)*256u,out;
            setup(g,nm,night?16u:0u,strength?16u:0u,0);
            c->busWrite32(c,g->owf+36u,nmix);
            c->busWrite32(c,g->owf+40u,tmix);
            if(!call(g,g->lit,1,1,level,0,0))return;
            out=(uint32_t)((struct ARMCore*)c->cpu)->gprs[0];
            if(out<0x02000000u||out+256u>0x02040000u){++failures;return;}
            for(unsigned y=0;y<16;++y)for(unsigned x=0;x<16;++x){
                unsigned want=cmap(y*16u+x,level);
                if(night)want=c->busRead8(c,nmix+want);
                if(strength)want=c->busRead8(c,tmix+want);
                if(c->busRead8(c,out+y*16u+x)!=want){
                    fprintf(stderr,"uniform tile night%u tint%u strength%u at%u,%u\n",night,tint,strength,x,y);
                    ++failures;return;
                }
            }
            ++uniform_cases;
        }
}
static void fallback_checks(Game *g,const char *nm)
{
    /* Load other actual overlay groups. For NONE leave 3D bytes loaded
     * but mark the slot absent, so an accidental OW call cannot succeed. */
    for(unsigned overlay=0;overlay<5;++overlay){
        call(g,g->overlay,1,overlay?overlay:1,0,0,0);
        if(!overlay)g->core->busWrite8(g->core,g->ovlcur,0);
        for(unsigned n=0;n<=16;n+=8)for(unsigned t=0;t<=16;t+=8)
            for(unsigned level=0;level<16;level+=5)run(g,nm,n,t,level,1,0);
    }
    /* Missing textures cannot be requested from the standard built-in
     * art bank. Fault-inject only the emulator's texture_pixels entry
     * to return null, then restore its bytes; this checks the real
     * average-colour fallback without changing the cartridge source. */
    struct mCore *c=g->core;
    uint32_t before=c->rawRead32(c,g->texture,-1);
    uint32_t avg=symbol(nm,"texture_avg");
    call(g,avg,1,1,0,0,0);
    missing_avg=(unsigned)((struct ARMCore*)c->cpu)->gprs[0];
    c->rawWrite32(c,g->texture,-1,0x47702000u); /* Thumb movs r0,#0; bx lr */
    if(c->rawRead32(c,g->texture,-1)!=0x47702000u){fprintf(stderr,"cannot inject missing texture\n");++failures;return;}
    missing_tex=1;
    call(g,g->overlay,1,5,0,0,0);
    for(unsigned n=0;n<=16;n+=4)for(unsigned t=0;t<=16;t+=4)
        for(unsigned front=0;front<=16;++front)run(g,nm,n,t,7,1,front);
    missing_tex=0;
    c->rawWrite32(c,g->texture,-1,before);
}
int main(int argc,char **argv)
{
    struct mLogger logger={.log=quiet_log};mLogSetDefaultLogger(&logger);
    if(argc!=5 && (argc!=6 || (strcmp(argv[5],"--require-faster") && strcmp(argv[5],"--require-uniform-faster")))){
        fprintf(stderr,"usage: %s BASE.gba BASE.nm NEW.gba NEW.nm [--require-faster|--require-uniform-faster]\n",argv[0]);return 2;
    }
    Game a=load_game(argv[1],argv[2]),b=load_game(argv[3],argv[4]);
    fixture(&a);fixture(&b);
    uint64_t ac=0,bc=0;
    uint64_t au[4]={0},bu[4]={0};
    for(unsigned mode=0;mode<2;++mode)for(unsigned n=0;n<=16;++n)for(unsigned t=0;t<=16;++t)for(unsigned l=0;l<16;++l){
        uint64_t av=run(&a,argv[2],n,t,l,mode,0),bv=run(&b,argv[4],n,t,l,mode,0);
        ac+=av;bc+=bv;
        if((n==0||n==16)&&(t==0||t==16)){
            unsigned pair=(n?2u:0u)|(t?1u:0u);
            au[pair]+=av;bu[pair]+=bv;
        }
    }
    uint64_t af=0,bf=0;
    for(unsigned n=0;n<=16;n+=4)for(unsigned t=0;t<=16;t+=4)for(unsigned h=1;h<=16;++h){
        af+=run(&a,argv[2],n,t,5,1,h);
        bf+=run(&b,argv[4],n,t,5,1,h);
    }
    helper_guard(&b,argv[4]);
    uniform_tiles(&b,argv[4]);
    fallback_checks(&a,argv[2]);fallback_checks(&b,argv[4]);
    printf("tile lighting: %u tile comparisons, %u direct helper/guard cases, failures %u\n",cases,helper_cases,failures);
    printf("uniform gameplay lighting: %u actual ARM tile cases\n",uniform_cases);
    printf("top cycles: %llu -> %llu (%.3f%% saved)\n",(unsigned long long)ac,(unsigned long long)bc,100.0*((double)ac-(double)bc)/(double)ac);
    for(unsigned pair=0;pair<4;++pair){
        printf("uniform coverage %u/%u cycles: %llu -> %llu (%.3f%% saved)\n",
               pair&2u?16u:0u,pair&1u?16u:0u,(unsigned long long)au[pair],(unsigned long long)bu[pair],
               100.0*((double)au[pair]-(double)bu[pair])/(double)au[pair]);
        if(argc>5&&!strcmp(argv[5],"--require-uniform-faster")&&bu[pair]>=au[pair]){
            fprintf(stderr,"uniform coverage %u/%u did not get faster\n",pair&2u?16u:0u,pair&1u?16u:0u);++failures;
        }
    }
    printf("front fallback cycles: %llu -> %llu\n",(unsigned long long)af,(unsigned long long)bf);
    if(argc>5&&!strcmp(argv[5],"--require-faster")&&bc>=ac){fprintf(stderr,"tile lighting did not get faster\n");++failures;}
    a.core->deinit(a.core);b.core->deinit(b.core);free(a.video);free(b.video);
    return failures?1:0;
}

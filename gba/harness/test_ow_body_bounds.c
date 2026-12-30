/* where the camera's spring stands in OwScratch: behind the marker pictures (6432 with three, SP4 added the fourth) */
#define CREEP_AT 6624
#define BRAKE_AT 6628
#if defined(OW_BODY_ABI_ONLY)
/* Compile once with the cartridge compiler to validate the private layouts
 * exercised by the host-driven, actual-ARM checks below. */
#include <stddef.h>
#include "../../core/src/overworld_int.h"
_Static_assert(offsetof(DoomoMap, w) == 4 && offsetof(DoomoMap, cells) == 12, "cartridge map");
_Static_assert(sizeof(DoomoCell) == 8 && offsetof(DoomoCell, floor_h) == 3 &&
               offsetof(DoomoCell, flags) == 6, "cartridge cell");
_Static_assert(sizeof(OwState) == 208, "overworld state size");
_Static_assert(offsetof(OwState, camx) == 20, "camera x");
_Static_assert(offsetof(OwState, camy) == 24, "camera y");
_Static_assert(offsetof(OwState, shake) == 171, "camera shake");
_Static_assert(offsetof(OwState, pause) == 184, "pause");
_Static_assert(offsetof(OwState, t) == 204, "world clock");
_Static_assert(sizeof(OwNpc) == 40, "npc size");
_Static_assert(offsetof(OwNpc, sflags) == 36, "npc clock flags");
_Static_assert(offsetof(OwNpc, hop) == 38, "npc hop");
_Static_assert(offsetof(OwScratch, cam) + offsetof(OwCam, creep) == CREEP_AT, "camera creep");
_Static_assert(offsetof(OwScratch, cam) + offsetof(OwCam, brake) + offsetof(TwSpring, e) == BRAKE_AT, "camera brake");
#else
/* Independent bounds oracle for the actual GBA cartridge. It calls the
 * linked ARM sprite_visible and THUMB ow_body_in_view, rather than compiling
 * a host substitute for either implementation. Pixel enumeration provides
 * a separate oracle for their union of the 16x24 body and two-row shadow.
 * It also checks real view construction/cached scroll and marker-only NPCs.
 *
 * $HOSTCC -std=gnu99 -O2 -Wall -Wextra -Werror test_ow_body_bounds.c -lmgba -o test_ow_body_bounds
 * test_ow_body_bounds ROM.gba ROM.nm [--reference-only]
 * The optional mode permits the frozen baseline, which has no early test.
 * ROM files and production source are never changed. Synthetic inputs only
 * replace data in the emulator after the real story scene has initialized.
 */
#include <mgba/core/core.h>
#include <mgba/core/config.h>
#include <mgba/core/log.h>
#include <mgba/internal/arm/arm.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 240
#define H 160
#define STACK 0x03007b00u
#define STACK_LOW (STACK - 5632u)
#define RETURN_PC STACK
#define GUARD 32u
#define MAILBOX 0x02000000u
#define BB_SHADOW 8u

typedef struct Game {
    struct mCore *core;
    color_t *video;
    uint32_t visible, predicate, image_predicate, scroll_x, scroll_y, owf, ow;
    uint32_t view_fill, world, story_draw, npc_add, floor_h, body, map, floor_z;
    uint32_t overlay_use, ow_scr, npc_count, bb_count, bb_list, dh;
    uint32_t scratch, image, bb, view, source;
    unsigned calls, natural_views, synthetic_views, body_requests;
    int watch_world, synthetic, reference_only;
    int32_t npc_bounds[4];
    unsigned npc_bounds_seen;
} Game;
static unsigned failures, cases, camera_cases, marker_cases, shadow_only, body_only, neither;

static void quiet_log(struct mLogger *l, int c, enum mLogLevel level, const char *f, va_list a)
{ (void)l; (void)c; (void)level; (void)f; (void)a; }
static void die(const char *s) { fprintf(stderr, "body bounds: %s\n", s); exit(2); }
static uint32_t sym(const char *path, const char *name, int required)
{
    FILE *f = fopen(path, "r");
    char line[512], label[256], type;
    unsigned addr;
    if (!f) { perror(path); exit(2); }
    while (fgets(line, sizeof line, f))
        if (sscanf(line, "%x %c %255s", &addr, &type, label) == 3 && !strcmp(label, name)) {
            fclose(f); return addr;
        }
    fclose(f);
    if (required) { fprintf(stderr, "missing symbol %s\n", name); exit(2); }
    return 0;
}
static void wr(Game *g, uint32_t a, uint32_t v) { g->core->busWrite32(g->core, a, v); }
static uint32_t rd(Game *g, uint32_t a) { return g->core->busRead32(g->core, a); }
static int32_t si(Game *g, uint32_t a) { return (int32_t)rd(g, a); }
static void reg(Game *g, const char *n, uint32_t v)
{ if (!g->core->writeRegister(g->core, n, &v)) die("register write failed"); }
static uint32_t pc_of(struct ARMCore *cpu)
{ return (uint32_t)cpu->gprs[15] - (cpu->executionMode == MODE_THUMB ? 2u : 4u); }
static void check_view(Game *g, uint32_t v)
{
    int cx = si(g, v + 4) / 65536, cy = si(g, v + 8) / 65536;
    int sx = (cx / 4 - W / 2) & ~1, sy = cy / 4 - H / 2;
    if (g->predicate && (si(g, g->scroll_x) != sx || si(g, g->scroll_y) != sy)) {
        if (failures++ < 12)
            fprintf(stderr, "cached camera mismatch: view=%d,%d expected=%d,%d cache=%d,%d\n",
                    cx, cy, sx, sy, si(g, g->scroll_x), si(g, g->scroll_y));
    }
    if (g->synthetic && !g->reference_only) {
        /* The production NPC prefilter is centered on the same camera as
         * the final view. Its Q4 center may differ by up to 15 units from
         * the whole-world camera's truncation. */
        int32_t bx = (g->npc_bounds[0] + g->npc_bounds[2]) / 2;
        int32_t by = g->npc_bounds[3] - 520 * 16;
        if (g->npc_bounds_seen != 1 || abs(bx - cx * 16) > 15 || abs(by - cy * 16) > 15) {
            if (failures++ < 12)
                fprintf(stderr, "NPC prefilter center: count=%u bounds=%d,%d view=%d,%d\n",
                        g->npc_bounds_seen, (int)bx, (int)by, cx * 16, cy * 16);
        }
    }
    if (g->synthetic) ++g->synthetic_views; else ++g->natural_views;
}
static void observe_before_step(Game *g)
{
    struct ARMCore *cpu = g->core->cpu;
    uint32_t pc;
    /* ARMRun handles due events before choosing its instruction. Observe
     * after the same event loop so an IRQ cannot duplicate a call entry. */
    while (cpu->cycles >= cpu->nextEvent) cpu->irqh.processEvents(cpu);
    pc = pc_of(cpu);
    if (pc == g->body) ++g->body_requests;
    if (g->watch_world && pc == g->npc_add) {
        for (unsigned i = 0; i < 4; ++i) g->npc_bounds[i] = (int32_t)cpu->gprs[i];
        ++g->npc_bounds_seen;
    }
    if (g->watch_world && pc == g->world) check_view(g, (uint32_t)cpu->gprs[0]);
}
static uint32_t call(Game *g, uint32_t fn, int thumb,
                     uint32_t a, uint32_t b, uint32_t c, uint32_t d,
                     uint32_t e, uint32_t f)
{
    struct ARMCore *cpu = g->core->cpu;
    unsigned i, step;
    for (i = 0; i < GUARD; ++i) {
        g->core->busWrite8(g->core, STACK_LOW + i, 0xd7);
        g->core->busWrite8(g->core, STACK + 8u + i, 0xd7);
    }
    wr(g, STACK, e); wr(g, STACK + 4u, f);
    reg(g, "cpsr", 0xdfu | (thumb ? 0x20u : 0));
    reg(g, "sp", STACK); reg(g, "lr", RETURN_PC);
    cpu->gprs[0] = (int32_t)a; cpu->gprs[1] = (int32_t)b;
    cpu->gprs[2] = (int32_t)c; cpu->gprs[3] = (int32_t)d;
    for (i = 4; i <= 11; ++i) cpu->gprs[i] = (int32_t)(0x12340000u + i);
    cpu->halted = 0; reg(g, "pc", fn);
    for (step = 0; step < 3000000u; ++step) {
        if (pc_of(cpu) == RETURN_PC) break;
        observe_before_step(g);
        g->core->step(g->core);
    }
    if (step == 3000000u || (uint32_t)cpu->gprs[13] != STACK) die("ARM call did not return safely");
    for (i = 0; i < GUARD; ++i)
        if (g->core->busRead8(g->core, STACK_LOW + i) != 0xd7 ||
            g->core->busRead8(g->core, STACK + 8u + i) != 0xd7) die("ARM stack guard changed");
    for (i = 4; i <= 11; ++i)
        if ((uint32_t)cpu->gprs[i] != 0x12340000u + i) die("callee-saved register changed");
    ++g->calls;
    return (uint32_t)cpu->gprs[0];
}
static void command(Game *g, unsigned cmd, unsigned arg, const char *name)
{
    unsigned i;
    if (name) for (i = 0; i < 20; ++i)
        g->core->busWrite8(g->core, MAILBOX + 44u + i, i < strlen(name) ? (uint8_t)name[i] : 0);
    wr(g, MAILBOX + 20u, arg); wr(g, MAILBOX + 16u, cmd);
    for (i = 0; i < 600; ++i) {
        g->core->runFrame(g->core);
        if (!rd(g, MAILBOX + 16u)) return;
    }
    die("story setup command timed out");
}
static Game load_game(const char *rom, const char *nm, int reference_only)
{
    Game g = {0};
    unsigned i;
    uint32_t arena_end, iwram_end;
    g.reference_only = reference_only;
    g.visible = sym(nm, "sprite_visible", 1);
    g.predicate = sym(nm, "ow_body_in_view", !reference_only);
    g.image_predicate = sym(nm, "ow_image_in_view", !reference_only);
    g.scroll_x = sym(nm, "ow_body_scroll_x", !!g.predicate);
    g.scroll_y = sym(nm, "ow_body_scroll_y", !!g.predicate);
    g.map = sym(nm,"doomo_map",1); g.floor_z = sym(nm,"map_floor_z",!reference_only);
    g.owf = sym(nm, "owf", 1); g.ow = sym(nm, "ow", 1);
    g.view_fill = sym(nm, "ow_view_fill", 1); g.world = sym(nm, "plat_overworld", 1);
    g.story_draw = sym(nm, "story_draw", 1); g.npc_add = sym(nm, "ownpc_add_billboards", 1);
    g.floor_h = sym(nm, "ow_floor_h", 1); g.body = sym(nm, "bodyspr_image", 1);
    g.overlay_use = sym(nm, "iwram_ovl_use", 1); g.ow_scr = sym(nm, "ow_scr", 1);
    g.npc_count = sym(nm, "ow_npc_count", 1); g.bb_count = sym(nm, "ow_bb_count", 1);
    g.dh = sym(nm, "dh", 1); g.scratch = sym(nm, "gba_ow", 1);
    arena_end = sym(nm, "__ewram_end", 1); iwram_end = sym(nm, "__iwram_bss_end", 1);
    if (g.scratch < 0x02000000u || arena_end > 0x02040000u || iwram_end > STACK_LOW)
        die("invalid scratch/stack layout");
    g.core = mCoreFind(rom);
    if (!g.core || !g.core->init(g.core)) die("cannot initialize emulator");
    mCoreInitConfig(g.core, NULL);
    mCoreConfigSetDefaultIntValue(&g.core->config, "skipBios", 1);
    mCoreConfigSetDefaultValue(&g.core->config, "idleOptimization", "ignore");
    mCoreLoadConfig(g.core);
    g.video = calloc(W * H, sizeof *g.video);
    if (!g.video) die("cannot allocate video");
    g.core->setVideoBuffer(g.core, g.video, W);
    if (!mCoreLoadFile(g.core, rom)) die("cannot load ROM");
    g.core->reset(g.core);
    for (i = 0; i < 90; ++i) g.core->runFrame(g.core);
    if (rd(&g, MAILBOX) != 0x42474d44u) die("mailbox missing");
    wr(&g, MAILBOX + 72u, 2);
    command(&g, 9, 4242, NULL); command(&g, 7, 101, "STORY");
    for (i = 0; i < 300; ++i) g.core->runFrame(g.core);
    g.bb_list = rd(&g, sym(nm, "doomo_frame_bb", 1));
    if (g.bb_list < g.scratch + 1024u || g.bb_list >= arena_end || !rd(&g, g.ow_scr))
        die("no initialized overworld scratch");
    g.image = g.scratch + 64u; g.bb = g.scratch + 96u;
    g.view = g.scratch + 128u; g.source = g.scratch + 256u;
    g.watch_world = 1;
    for (i = 0; i < 6000000u && g.natural_views < 8; ++i) {
        observe_before_step(&g); g.core->step(g.core);
    }
    if (g.natural_views != 8) die("could not observe eight natural world builds");
    g.watch_world = 0;
    g.core->busWrite16(g.core, 0x04000208u, 0);
    for (i = 0; i < 4; ++i) {
        g.core->busWrite16(g.core, 0x040000bau + i * 12u, 0);
        g.core->busWrite16(g.core, 0x04000102u + i * 4u, 0);
    }
    call(&g, g.overlay_use, 1, 5, 0, 0, 0, 0, 0);
    return g;
}
/* Portable floor division is independent of the cartridge's arithmetic
 * shift. Q4 -> whole world units floors; the subsequent /4 truncates. */
static int whole_world(int q4) { return q4 >= 0 ? q4 / 16 : -((-q4 + 15) / 16); }
static unsigned pixel_union_size(Game *g, int qx, int qy, int z, int sx, int sy,
                                 int w, int h, int flags)
{
    int cx = whole_world(qx) / 4 - sx, fy = whole_world(qy) / 4 - sy;
    int surface = 0, floor_z = 0, half = w / 3 + 1;
    if (!g->reference_only) {
        int wx=whole_world(qx), wy=whole_world(qy);
        unsigned width=g->core->busRead8(g->core,g->map+4), height=g->core->busRead8(g->core,g->map+5);
        if (wx>=0 && wy>=0 && (unsigned)wx/64<width && (unsigned)wy/64<height) {
            uint32_t cell = g->map+12+8*((unsigned)wy/64*width+(unsigned)wx/64);
            int level = (int8_t)g->core->busRead8(g->core,cell+3);
            surface = level<=0 ? 0 : level>4 ? 8 : 2*level;
            floor_z = 8*level;
            if (g->core->busRead8(g->core,cell+6)&2)
                floor_z=(int32_t)call(g,g->floor_z,1,g->map,(unsigned)wx/64,(unsigned)wy/64,0,0,0);
        }
        int lift=z-floor_z;
        if (lift>0) half -= half*(lift>64 ? 64 : lift)/128;
    }
    fy -= surface;
    int x0 = cx-w/2, y0 = fy-h-(z-floor_z)/4, x, y;
    unsigned mask = 0;
    for (y = 0; y < h && !(mask & 1u); ++y)
        for (x = 0; x < w; ++x)
            if (x0 + x >= 0 && x0 + x < W && y0 + y >= 0 && y0 + y < H) { mask |= 1u; break; }
    if (flags & BB_SHADOW) for (y = -1; y <= 0; ++y)
        for (x = -half; x <= half; ++x)
            if (cx + x >= 0 && cx + x < W && fy + y >= 0 && fy + y < H) mask |= 2u;
    return mask;
}
static unsigned pixel_union(Game *g, int qx, int qy, int z, int sx, int sy, int q8)
{
    return pixel_union_size(g, qx, qy, z, sx, sy,
                            (16 * q8 + 128) / 256, (24 * q8 + 128) / 256, BB_SHADOW);
}
static void setup_projection(Game *g, int sx, int sy)
{
    wr(g, g->owf, 0); wr(g, g->owf + 4, 0); wr(g, g->owf + 8, W); wr(g, g->owf + 12, H);
    wr(g, g->owf + 16, (uint32_t)sx); wr(g, g->owf + 20, (uint32_t)sy);
    if (g->predicate) { wr(g, g->scroll_x, (uint32_t)sx); wr(g, g->scroll_y, (uint32_t)sy); }
}
static void point(Game *g, int qx, int qy, int z, int sx, int sy)
{
    unsigned expected = pixel_union(g,qx, qy, z, sx, sy, 256), actual, early = !!expected;
    setup_projection(g, sx, sy);
    wr(g, g->bb, (uint32_t)((int64_t)qx * 4096));
    wr(g, g->bb + 4, (uint32_t)((int64_t)qy * 4096));
    wr(g, g->bb + 8, (uint32_t)((int64_t)z * 65536));
    actual = !!call(g, g->visible, 0, g->bb, 0, 0, 0, 0, 0);
    if (g->predicate) early = !!call(g, g->predicate, 1, (uint32_t)qx, (uint32_t)qy, (uint32_t)z, 0, 0, 0);
    ++cases;
    shadow_only += expected == 2; body_only += expected == 1; neither += expected == 0;
    if (actual != !!expected || early != !!expected) {
        if (failures++ < 12)
            fprintf(stderr, "bounds mismatch #%u q4=%d,%d z=%d scroll=%d,%d mask=%u renderer=%u early=%u\n",
                    cases, qx, qy, z, sx, sy, expected, actual, early);
    }
}
/* Test real linked visibility at fractional-scale edges. The early
 * resident-body predicate remains specifically a 1x, 16x24 contract. */
static void fractional_bounds(Game *g)
{
    static const int q8s[] = {64,102,127,128,191,236,255,257,266,307,511,767,1023};
    unsigned i, j, k;
    if (g->reference_only) return;
    for (i = 0; i < sizeof q8s / sizeof *q8s; ++i) {
        int s = q8s[i], w = (16*s+128)/256, h = (24*s+128)/256;
        int xs[] = {-w/2-1,-w/2,-w/2+1,0,W-1,W+w/2-1,W+w/2,W+w/2+1};
        int ys[] = {-1,0,1,H-1,H,H+h-1,H+h,H+h+1};
        g->core->busWrite16(g->core, g->bb+16, (uint16_t)s);
        for (j=0; j<sizeof xs/sizeof *xs; ++j)
            for (k=0; k<sizeof ys/sizeof *ys; ++k) {
                int sx=10,sy=10,qx=(sx+xs[j])*64,qy=(sy+ys[k])*64;
                int z = (int)((i+j+k)%3)*4;
                unsigned want = !!pixel_union(g,qx,qy,z,sx,sy,s), got;
                setup_projection(g,sx,sy);
                wr(g,g->bb,(uint32_t)((int64_t)qx*4096));
                wr(g,g->bb+4,(uint32_t)((int64_t)qy*4096));
                wr(g,g->bb+8,(uint32_t)(z*65536));
                got=!!call(g,g->visible,0,g->bb,0,0,0,0,0);
                ++cases;
                if (got!=want && failures++<12)
                    fprintf(stderr,"fractional visibility: scale=%d screen=%d,%d got=%u want=%u\n",s,xs[j],ys[k],got,want);
            }
    }
    g->core->busWrite16(g->core,g->bb+16,256);
}

static uint32_t rand32(uint32_t *s) { *s ^= *s << 13; *s ^= *s >> 17; *s ^= *s << 5; return *s; }
static void bounds_cases(Game *g)
{
    static const int xs[] = {-10,-9,-8,-7,-6,-1,0,1,6,7,8,119,120,231,232,233,234,239,240,241,246,247,248,249};
    static const int ys[] = {-25,-24,-23,-2,-1,0,1,2,23,24,25,79,80,159,160,161,183,184,185,186,255};
    static const int zs[] = {-129,-128,-127,-97,-96,-95,-5,-4,-3,-1,0,1,3,4,5,95,96,97,127,128,129,512};
    static const int ss[] = {-1026,-258,-2,0,2,254,1024};
    uint32_t rng = 0x42554e44u;
    unsigned i,j,k,f;
    for (i=0;i<1024;++i) g->core->busWrite8(g->core,g->scratch+i,0xa6);
    g->core->busWrite16(g->core,g->image,16);g->core->busWrite16(g->core,g->image+2,24);
    wr(g,g->image+4,g->source);wr(g,g->image+8,0x626f6479u);
    wr(g,g->bb+12,g->image);g->core->busWrite16(g->core,g->bb+16,256);
    g->core->busWrite8(g->core,g->bb+18,BB_SHADOW);
    for(i=0;i<384;++i)g->core->busWrite8(g->core,g->source+i,(uint8_t)(1+i%254));
    for(i=0;i<sizeof xs/sizeof *xs;++i)for(j=0;j<sizeof ys/sizeof *ys;++j)for(k=0;k<sizeof zs/sizeof *zs;++k){
        int sx=ss[(i+k)%7],sy=ss[(j+k)%7];
        point(g,(sx+xs[i])*64+(int)((i+j+k)%64),(sy+ys[j])*64+(int)((3*i+5*j+k)%64),zs[k],sx,sy);
    }
    for(i=0;i<sizeof xs/sizeof *xs;++i)for(f=0;f<64;++f)for(k=0;k<4;++k){
        int sx=ss[(i+k)%7],sy=ss[(f+k)%7];
        point(g,(sx+xs[i])*64+(int)f,(sy+80)*64+(int)(63-f),zs[k*6],sx,sy);
    }
    for(j=0;j<sizeof ys/sizeof *ys;++j)for(f=0;f<64;++f)for(k=0;k<sizeof zs/sizeof *zs;++k){
        int sx=ss[(j+k)%7],sy=ss[(f+k)%7];
        point(g,(sx+120)*64+(int)(63-f),(sy+ys[j])*64+(int)f,zs[k],sx,sy);
    }
    for(i=0;i<8192;++i){
        int sx=(int)(rand32(&rng)%2048)-1024,sy=(int)(rand32(&rng)%2048)-1024;
        int qx=(sx+(int)(rand32(&rng)%288)-24)*64+(int)(rand32(&rng)&63);
        int qy=(sy+(int)(rand32(&rng)%256)-48)*64+(int)(rand32(&rng)&63);
        int z=(int)(rand32(&rng)%1024)-256;
        point(g,qx,qy,z,sx,sy);
    }
    for(i=0;i<GUARD;++i)
        if(g->core->busRead8(g->core,g->scratch+i)!=0xa6||g->core->busRead8(g->core,g->scratch+1024-GUARD+i)!=0xa6)
            die("bounds fixture guard changed");
}
static void camera_checks(Game *g)
{
    static const int cams[] = {-16385,-1025,-65,-64,-63,-17,-16,-15,-1,0,1,15,16,17,63,64,65,1023,16385};
    static const int brakes[] = {-193,-17,-1,0,1,17,193};
    unsigned i,j;
    uint32_t scratch=rd(g,g->ow_scr);
    for(i=0;i<sizeof cams/sizeof *cams;++i)for(j=0;j<3;++j){
        unsigned t=i*13+j,shake=j;
        int camx=cams[i],camy=cams[(i*7+j)%19],brake=brakes[(i+j)%7],creep=(int)(i%5)*257-515;
        /* Include cinematic-scale creep as well as fractional camera edges. */
        if (i % 5 == 0) creep += 200 * 256;
        if (i % 5 == 1) creep -= 200 * 256;
        int dx=brake+(creep>=0?creep/256:-((-creep+255)/256))*16;
        int shx=shake?((int)((t*13u)%7u)-3)*32:0;
        int shy=shake?((int)((t*7u)%7u)-3)*32:0;
        int cx=(camx+dx+shx)/16,cy=(camy+shy)/16;
        wr(g,g->ow+20,(uint32_t)camx);wr(g,g->ow+24,(uint32_t)camy);wr(g,g->ow+204,t);
        g->core->busWrite8(g->core,g->ow+171,(uint8_t)shake);
        wr(g,scratch+CREEP_AT,(uint32_t)creep);wr(g,scratch+BRAKE_AT,(uint32_t)brake);
        call(g,g->view_fill,1,g->view,0,0,0,0,0);
        if(si(g,g->view+4)!=(int32_t)((int64_t)cx*65536)||si(g,g->view+8)!=(int32_t)((int64_t)cy*65536)){
            if(failures++<12)fprintf(stderr,"view camera mismatch case=%u,%u expected=%d,%d actual=%d,%d\n",i,j,cx,cy,si(g,g->view+4)/65536,si(g,g->view+8)/65536);
        }
        /* Real story_draw computes the early cache, including the shake
         * decrement belonging to this draw. Inspect its final view at the
         * actual plat_overworld entry, not a reconstructed host frame. */
        g->core->busWrite8(g->core,g->dh,0);g->core->busWrite8(g->core,g->ow+184,0);
        g->watch_world=1;g->synthetic=1;g->npc_bounds_seen=0;
        call(g,g->story_draw,1,0,0,0,0,0,0);
        g->watch_world=0;
        ++camera_cases;
    }
    if(g->synthetic_views!=camera_cases)die("a synthetic camera skipped the real world build");
}
/* Real linked early prop/demon predicate versus the independent pixel
 * envelope and the real renderer. Include odd widths, raised ground,
 * negative coordinates, and shadow-only intersections. */
static void image_bounds(Game *g)
{
    static const int dims[][2] = {{1,1},{3,7},{16,24},{48,64},{65,37},{96,80}};
    unsigned i, j, k, f;
    if (!g->image_predicate || g->reference_only) return;
    for (i = 0; i < sizeof dims / sizeof *dims; ++i) {
        int w = dims[i][0], h = dims[i][1];
        int xs[] = {-w/2-2,-w/2,-w/2+1,-1,0,W-1,W+w/2-1,W+w/2,W+w/2+1};
        int ys[] = {-2,-1,0,1,H-1,H,H+h-1,H+h,H+h+1};
        g->core->busWrite16(g->core, g->image, (uint16_t)w);
        g->core->busWrite16(g->core, g->image + 2, (uint16_t)h);
        for (f = 0; f < 2; ++f) {
            unsigned flags = f ? BB_SHADOW : 0;
            g->core->busWrite8(g->core, g->bb + 18, (uint8_t)flags);
            for (j = 0; j < sizeof xs / sizeof *xs; ++j)
                for (k = 0; k < sizeof ys / sizeof *ys; ++k) {
                    int sx = 10, sy = 10;
                    int qx = (sx + xs[j]) * 64 + (int)((i+j)%16);
                    int qy = (sy + ys[k]) * 64 + (int)((i+k)%16);
                    int z = (int)((i+j+k)%5)*8 - 8;
                    unsigned want = !!pixel_union_size(g,qx,qy,z,sx,sy,w,h,flags), early, actual;
                    setup_projection(g,sx,sy);
                    wr(g,g->bb,(uint32_t)((int64_t)qx*4096));
                    wr(g,g->bb+4,(uint32_t)((int64_t)qy*4096));
                    wr(g,g->bb+8,(uint32_t)((int64_t)z*65536));
                    early=!!call(g,g->image_predicate,1,(uint32_t)qx,(uint32_t)qy,(uint32_t)z,g->image,flags,0);
                    actual=!!call(g,g->visible,0,g->bb,0,0,0,0,0);
                    ++cases;
                    if ((early!=want || actual!=want) && failures++<12)
                        fprintf(stderr,"image bounds %dx%d flags=%u at %d,%d early=%u renderer=%u want=%u\n",w,h,flags,xs[j],ys[k],early,actual,want);
                }
        }
    }
    g->core->busWrite16(g->core,g->image,16);
    g->core->busWrite16(g->core,g->image+2,24);
    g->core->busWrite8(g->core,g->bb+18,BB_SHADOW);
}

static void marker_checks(Game *g)
{
    uint32_t scratch=rd(g,g->ow_scr), n=(uint32_t)si(g,g->npc_count), i, saved[10];
    int id=-1,x=0,y=0,z,sx,sy;
    if(!g->predicate)return;
    for(i=0;i<n;++i){
        uint32_t p=scratch+i*40u;
        if(g->core->busRead8(g->core,p+2)==0){
            id=(int16_t)g->core->busRead16(g->core,p);x=si(g,p+4);y=si(g,p+8);
            for(unsigned k=0;k<10;++k)saved[k]=rd(g,p+k*4u);
            break;
        }
    }
    if(id<0)die("no resident for independent marker check");
    for(i=0;i<10;++i)wr(g,scratch+i*4u,saved[i]);
    wr(g,g->npc_count,1);
    g->core->busWrite8(g->core,scratch+29,0); /* idle */
    g->core->busWrite8(g->core,scratch+34,0); /* phase */
    g->core->busWrite8(g->core,scratch+36,3); /* BCLK_STILL */
    g->core->busWrite8(g->core,scratch+38,0); /* no hop */
    z=(int32_t)call(g,g->floor_h,1,(uint32_t)(x/1024),(uint32_t)(y/1024),0,0,0,0)*8;
    sx=(whole_world(x)/4-W/2)&~1;
    for(i=0;i<4;++i){
        unsigned count,before,body_count=0,marker_count=0;
        int on=(i&1)!=0;
        sy=whole_world(y)/4-(on?80:185+z/4);
        setup_projection(g,sx,sy);wr(g,g->bb_count,0);
        g->core->busWrite8(g->core,scratch+3,i<2?2:0); /* MAIN marker or emote */
        g->core->busWrite8(g->core,scratch+33,i<2?0:1);
        g->core->busWrite8(g->core,scratch+37,i<2?0:90);
        before=g->body_requests;
        call(g,g->npc_add,1,(uint32_t)(x-10240),(uint32_t)(y-11200),(uint32_t)(x+10240),(uint32_t)(y+8320),0,0);
        count=rd(g,g->bb_count);
        for(unsigned j=0;j<count;++j){
            uint32_t bb=g->bb_list+j*20u,img=rd(g,bb+12);
            unsigned w=g->core->busRead16(g->core,img),h=g->core->busRead16(g->core,img+2);
            if(w==16&&h==24)++body_count;
            else if(call(g,g->visible,0,bb,0,0,0,0,0))++marker_count;
        }
        if(body_count!=(unsigned)on||marker_count!=1||g->body_requests-before!=(unsigned)on){
            if(failures++<12)fprintf(stderr,"marker case=%u resident=%d body=%u marker=%u requests=%u expected_body=%d count=%u\n",i,id,body_count,marker_count,g->body_requests-before,on,count);
        }
        ++marker_cases;
    }
}
int main(int argc,char **argv)
{
    struct mLogger logger={.log=quiet_log,.filter=NULL};
    Game g;
    if(argc<3||argc>4||(argc==4&&strcmp(argv[3],"--reference-only"))){
        fprintf(stderr,"usage: %s ROM.gba ROM.nm [--reference-only]\n",argv[0]);return 2;
    }
    mLogSetDefaultLogger(&logger);
    g=load_game(argv[1],argv[2],argc==4);
    camera_checks(&g);
    call(&g,g.overlay_use,1,5,0,0,0,0,0);
    bounds_cases(&g);
    fractional_bounds(&g);
    image_bounds(&g);
    marker_checks(&g);
    printf("body bounds: %u cases, %u camera constructions, %u natural + %u synthetic world views, %u marker/emote cases, %u ARM calls\n",
           cases,camera_cases,g.natural_views,g.synthetic_views,marker_cases,g.calls);
    printf("body bounds: shadow-only=%u body-only=%u both-offscreen=%u predicate=%s failures=%u\n",
           shadow_only,body_only,neither,g.predicate?"actual ARM":"reference only",failures);
    fflush(stdout);
    g.core->deinit(g.core);free(g.video);
    return failures?1:0;
}
#endif

#if defined(BODY_POSES_ABI_ONLY)
#include <stddef.h>
#include "../../core/include/doomo/portrait.h"
#include "../../core/include/doomo/look_fields.h"
#include "../../core/include/doomo/town.h"
#include "../src/ow_int.h"
_Static_assert(sizeof(DoomoResident) == 76, "resident byte count");
_Static_assert(offsetof(DoomoResident, species) == 0, "resident species");
_Static_assert(offsetof(DoomoResident, status) == 9, "resident status");
_Static_assert(offsetof(DoomoResident, gene) == 28, "resident genes");
_Static_assert(GF_AGE == 70, "stage gene index");
_Static_assert(DF_PUPIL == 0, "reference override field");
_Static_assert(OPT_SLIDER_RANGE == 69, "slider option index");
_Static_assert(DOOMO_PLAYER_ID == 1000, "player id");
_Static_assert(BODYSPR_W == 16 && BODYSPR_H == 24, "canonical body size");
_Static_assert(sizeof(DoomoImage) == 12 && offsetof(DoomoImage, uid) == 8,
               "body image ABI");
_Static_assert(sizeof(OwFrame) == 72 && offsetof(OwFrame, night) == 28 &&
               offsetof(OwFrame, tint_level) == 32, "body lighting ABI");
_Static_assert(sizeof(DoomoBillboard) == 20 && offsetof(DoomoBillboard, img) == 12 &&
               offsetof(DoomoBillboard, scale) == 16 && offsetof(DoomoBillboard, flags) == 18,
               "body dispatcher ABI");
_Static_assert(OPT_WINDOW_SKIN == 33 && OPT_FONT_STYLE == 34 && OPT_CURSOR == 42 &&
               OPT_UI_BOUNCE == 44 && OPT_LANGUAGE == 62, "title option keys");
#else
/* Exact canonical body poses: actual ARM procedural painter versus the
 * linked ROM lookup/decoder, plus eligibility, malformed inputs and cache
 * identity/pinning checks. A same-ROM baseline is valid: an explicit zero
 * non-chibi override forces its old procedural path without changing any
 * chibi pixel. An older frozen cartridge adds historical verification.
 *
 * $HOSTCC -std=gnu99 -O2 -Wall -Wextra -Werror test_body_poses.c -lmgba -o test_body_poses
 * test_body_poses BASE.gba BASE.nm CANDIDATE.gba CANDIDATE.nm
 * Cartridge files are read only. Corrupt-stream tests change emulator ROM
 * memory temporarily, then restore every affected byte.
 */
#include <mgba/core/core.h>
#include <mgba/core/config.h>
#include <mgba/core/log.h>
#include <mgba/core/timing.h>
#include <mgba/internal/arm/arm.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/body_poses_format.h"
#include "../src/body_pose_shades_format.h"

#define COUNT 1006u
#define ROSTER 1000u
#define POSES 16u
#define PIXELS 384u
#define RES_BYTES 76u
#define STACK 0x03007b00u
#define STACK_LOW (STACK-5632u)
#define GUARD 32u
#define PALPTR_MIN 0x08000000u

typedef struct Game {
    const char *label;
    struct mCore *core;
    color_t *video;
    uint32_t body,lazy,batch_begin,batch_end,invalidate,cache_ready;
    uint32_t town_res,town_bind,premade,def,hero,sanitize,stage,gene_get;
    uint32_t pool_load,pool_put,pool_drop,opt_set,overlay;
    uint32_t find,find_hint,pose_hint,reset,init,new_uid,decode,blob,end,maps,tints,player;
    uint32_t shade_lookup,shade_draw,shade_blob,shade_end,shade_state,dispatch,nodraw,owf,back;
    uint32_t title_cached,text_big,panel_key,key_str,lang_tr,pool_big,tap,raster_target,raster_off;
    uint32_t scratch,res,out,run;
    uint64_t last_cycles;
    unsigned calls,decode_entries,shade_entries,title_bakes;
} Game;
static unsigned failures,checks,images,eligibility,malformed,cache_checks,hint_checks;
static unsigned shaded_images,shaded_draws,shaded_fallbacks,dispatch_cases;
static unsigned title_frames,title_fallbacks,title_lifetime;
static unsigned current_record,current_pose;
static uint8_t canonical[COUNT][RES_BYTES];
static uint8_t reference[COUNT][POSES][PIXELS];
static uint64_t procedural_cycles,decode_cycles;

static void quiet_log(struct mLogger *l,int c,enum mLogLevel v,const char *f,va_list a)
{(void)l;(void)c;(void)v;(void)f;(void)a;}
static void die(const char *s){fprintf(stderr,"body poses: %s\n",s);exit(2);}
static void check(int ok,const char *what)
{
    ++checks;
    if(!ok&&failures++<20)fprintf(stderr,"body poses: record=%u pose=%u: %s\n",current_record,current_pose,what);
}
static uint32_t symbol(const char *path,const char *name,int required)
{
    FILE *f=fopen(path,"r");char line[512],label[256],kind;unsigned address;
    if(!f){perror(path);exit(2);}
    while(fgets(line,sizeof line,f))if(sscanf(line,"%x %c %255s",&address,&kind,label)==3&&!strcmp(label,name)){fclose(f);return address;}
    fclose(f);if(required){fprintf(stderr,"missing symbol %s\n",name);exit(2);}return 0;
}
static uint32_t rd(Game*g,uint32_t a){return g->core->busRead32(g->core,a);}
static void wr(Game*g,uint32_t a,uint32_t v){g->core->busWrite32(g->core,a,v);}
static void bytes_in(Game*g,uint32_t a,const uint8_t*p,unsigned n)
{for(unsigned i=0;i<n;++i)g->core->busWrite8(g->core,a+i,p[i]);}
static void bytes_out(Game*g,uint32_t a,uint8_t*p,unsigned n)
{for(unsigned i=0;i<n;++i)p[i]=g->core->busRead8(g->core,a+i);}
static void reg(Game*g,const char*n,uint32_t v)
{if(!g->core->writeRegister(g->core,n,&v))die("cannot write CPU register");}
static uint32_t pc_of(struct ARMCore*c){return(uint32_t)c->gprs[15]-(c->executionMode==MODE_THUMB?2u:4u);}
static uint32_t call_mode(Game*g,uint32_t fn,uint32_t a,uint32_t b,uint32_t c,uint32_t d,uint32_t e,uint32_t f,int arm)
{
    struct ARMCore*cpu=g->core->cpu;unsigned i,step;uint64_t start;
    for(i=0;i<GUARD;++i){g->core->busWrite8(g->core,STACK_LOW+i,0xd7);g->core->busWrite8(g->core,STACK+8u+i,0xd7);}
    wr(g,STACK,e);wr(g,STACK+4u,f);
    reg(g,"cpsr",arm?0xdf:0xff);reg(g,"sp",STACK);reg(g,"lr",STACK);
    cpu->gprs[0]=(int32_t)a;cpu->gprs[1]=(int32_t)b;cpu->gprs[2]=(int32_t)c;cpu->gprs[3]=(int32_t)d;
    for(i=4;i<=11;++i)cpu->gprs[i]=(int32_t)(0x12340000u+i);
    cpu->halted=0;reg(g,"pc",fn);start=mTimingGlobalTime(g->core->timing);
    for(step=0;step<3000000u;++step){
        if(pc_of(cpu)==STACK)break;
        while(cpu->cycles>=cpu->nextEvent)cpu->irqh.processEvents(cpu);
        if(g->decode&&pc_of(cpu)==g->decode)++g->decode_entries;
        if(g->shade_draw&&pc_of(cpu)==g->shade_draw)++g->shade_entries;
        if(g->raster_target&&pc_of(cpu)==g->raster_target)++g->title_bakes;
        g->core->step(g->core);
    }
    g->last_cycles=mTimingGlobalTime(g->core->timing)-start;
    if(step==3000000u||(uint32_t)cpu->gprs[13]!=STACK){fprintf(stderr,"%s ARM call failed fn=%08x pc=%08x sp=%08x\n",g->label,fn,pc_of(cpu),(uint32_t)cpu->gprs[13]);exit(2);}
    for(i=0;i<GUARD;++i)if(g->core->busRead8(g->core,STACK_LOW+i)!=0xd7||g->core->busRead8(g->core,STACK+8u+i)!=0xd7)die("stack guard changed");
    for(i=4;i<=11;++i)if((uint32_t)cpu->gprs[i]!=0x12340000u+i)die("callee-saved register changed");
    ++g->calls;return(uint32_t)cpu->gprs[0];
}
static uint32_t call(Game*g,uint32_t fn,uint32_t a,uint32_t b,uint32_t c,uint32_t d,uint32_t e,uint32_t f)
{return call_mode(g,fn,a,b,c,d,e,f,0);}
static void cache_reset(Game*g)
{
    call(g,g->batch_end,0,0,0,0,0,0);
    g->core->busWrite8(g->core,g->cache_ready,0);
    call(g,g->lazy,0,0,0,0,0,0);
}
static Game load_game(const char*rom,const char*nm,const char*label,int candidate)
{
    Game g={0};unsigned i;uint32_t bb,ewram;
    g.label=label;
#define SYM(field,name,required) g.field=symbol(nm,name,required)
    SYM(body,"bodyspr_image",1);SYM(lazy,"bodyspr_lazy",1);SYM(batch_begin,"bodyspr_batch_begin",1);SYM(batch_end,"bodyspr_batch_end",1);
    SYM(invalidate,"portrait_invalidate",1);SYM(cache_ready,"cache_ready",1);
    SYM(town_res,"town_res",1);SYM(town_bind,"town_bind",1);SYM(premade,"town_premade_record",1);SYM(def,"resident_default",1);SYM(hero,"hero_preset",1);SYM(sanitize,"resident_sanitize",1);SYM(stage,"resident_set_stage",1);SYM(gene_get,"gene_get",1);
    SYM(pool_load,"look_pool_load",1);SYM(pool_put,"look_pool_put",1);SYM(pool_drop,"look_pool_drop",1);SYM(opt_set,"opt_set",1);SYM(overlay,"iwram_ovl_use",1);
    SYM(find,"gba_body_pose_find",candidate);SYM(decode,"gba_body_pose_decode",candidate);SYM(blob,"gba_body_poses",candidate);SYM(end,"gba_body_poses_end",candidate);
    SYM(find_hint,"gba_body_pose_find_hint",candidate);SYM(pose_hint,"bodyspr_pose_hint",candidate);
    SYM(reset,"portrait_cache_reset",0);SYM(init,"cache_init.part.0",0);
    if(candidate&&!g.reset&&!g.init)g.init=symbol(nm,"cache_init",1);
    SYM(new_uid,"doomo_image_new_uid",candidate);
    SYM(shade_lookup,"gba_body_pose_shades_pixels",candidate);SYM(shade_draw,"draw_body_shaded",candidate);
    SYM(shade_blob,"gba_body_pose_shades",candidate);SYM(shade_end,"gba_body_pose_shades_end",candidate);
    SYM(shade_state,"body_shades_state",0);
    SYM(dispatch,"draw_sprite",1);SYM(nodraw,"gba_nodraw",1);
    SYM(title_cached,"draw_big_title_cached",candidate);SYM(text_big,"ui_text_big",1);
    SYM(panel_key,"ui_panel_key",1);SYM(key_str,"ui_key_str",1);SYM(lang_tr,"lang_tr",1);
    SYM(pool_big,"portrait_pool_big",1);SYM(tap,"ur_tap",1);
    SYM(raster_target,"ui_raster_target",1);SYM(raster_off,"ui_raster_target_off",1);
    SYM(owf,"owf",candidate);SYM(back,"gba_back",candidate);
    SYM(maps,"doomo_colormap",1);SYM(tints,"doomo_tintmap",1);SYM(scratch,"gba_ow",1);
#undef SYM
    ewram=symbol(nm,"__ewram_end",1);
    if(symbol(nm,"__iwram_bss_end",1)>STACK_LOW||g.scratch<0x02000000u||ewram>0x02040000u)die("invalid scratch/stack bounds");
    g.core=mCoreFind(rom);if(!g.core||!g.core->init(g.core))die("cannot initialize emulator");
    mCoreInitConfig(g.core,NULL);mCoreConfigSetDefaultIntValue(&g.core->config,"skipBios",1);
    mCoreConfigSetDefaultValue(&g.core->config,"idleOptimization","ignore");mCoreLoadConfig(g.core);
    g.video=calloc(240u*160u,sizeof*g.video);if(!g.video)die("video allocation failed");
    g.core->setVideoBuffer(g.core,g.video,240);if(!mCoreLoadFile(g.core,rom))die("cannot load cartridge");g.core->reset(g.core);
    for(i=0;i<90;++i)g.core->runFrame(g.core);
    g.core->busWrite16(g.core,0x04000208u,0);
    for(i=0;i<4;++i){g.core->busWrite16(g.core,0x040000bau+i*12u,0);g.core->busWrite16(g.core,0x04000102u+i*4u,0);}
    bb=rd(&g,symbol(nm,"doomo_frame_bb",1));if(bb<g.scratch+2048u||bb>=ewram)die("insufficient checked scratch");
    if(g.core->busRead8(g.core,symbol(nm,"doomo_df_flags",1))&1u)
        die("reference override field became chibi-visible");
    g.res=g.scratch+64u;g.out=g.scratch+256u;g.run=g.scratch+768u;
    g.player=call(&g,g.town_res,1000,0,0,0,0,0);if(g.player<0x02000000u||g.player+RES_BYTES>ewram)die("player record outside EWRAM");
    call(&g,g.pool_load,0,0,0,0,0,0);call(&g,g.opt_set,69,0,0,0,0,0);
    call(&g,g.overlay,5,0,0,0,0,0);cache_reset(&g);
    return g;
}
static uint32_t find(Game*g,uint32_t r,int id,int dir,int frame)
{return call(g,g->find,r,(uint32_t)id,(uint32_t)dir,(uint32_t)frame,0,0);}
static uint32_t find_hint(Game*g,uint32_t r,int id,int dir,int frame,unsigned expected)
{
    uint8_t before[34],after[34];uint32_t at=g->run+128u,result;
    memset(before,0xa9,sizeof before);bytes_in(g,at-16u,before,sizeof before);
    result=call(g,g->find_hint,r,(uint32_t)id,(uint32_t)dir,(uint32_t)frame,at,0);
    bytes_out(g,at-16u,after,sizeof after);
    check(!memcmp(before,after,16)&&!memcmp(before+18,after+18,16),"pose hint output escaped its halfword");
    check(g->core->busRead16(g->core,at)==expected,"canonical lookup returned a wrong/stale pose hint");
    ++hint_checks;return result;
}
static unsigned image_hint(Game*g,uint32_t img)
{++hint_checks;return call(g,g->pose_hint,img,0,0,0,0,0);}
static int host_decode(const uint8_t*src,unsigned length,uint8_t*out)
{
    unsigned p=0,n=0;
    while(p<length&&n<PIXELS){
        unsigned command=src[p++],count;
        if(command<128){count=command+1;if(count>length-p||count>PIXELS-n)return 0;for(unsigned i=0;i<count;++i)out[n++]=src[p++];}
        else{unsigned distance;if(length-p<2)return 0;distance=src[p]|((unsigned)src[p+1]<<8);p+=2;count=(command&127u)+3u;if(!distance||distance>n||count>PIXELS-n)return 0;while(count--){out[n]=out[n-distance];++n;}}
    }
    return n==PIXELS&&p==length;
}
static void output_guard(Game*g)
{
    for(unsigned i=0;i<PIXELS+2u*GUARD;++i)g->core->busWrite8(g->core,g->out-GUARD+i,0xa9);
}
static void check_output_guard(Game*g)
{
    for(unsigned i=0;i<GUARD;++i)if(g->core->busRead8(g->core,g->out-GUARD+i)!=0xa9||g->core->busRead8(g->core,g->out+PIXELS+i)!=0xa9){check(0,"decoder output guard changed");return;}
    check(1,"decoder output guards");
}
static uint32_t body_image(Game*g,int id,unsigned pose,uint8_t*out)
{
    uint32_t img=call(g,g->body,(uint32_t)id,pose&3u,pose>>2,0,0,0);
    if(!img){check(0,"body request returned NULL");memset(out,0,PIXELS);return 0;}
    if(g->core->busRead16(g->core,img)!=16||g->core->busRead16(g->core,img+2)!=24)die("unexpected body dimensions");
    bytes_out(g,rd(g,img+4),out,PIXELS);check(rd(g,img+8)!=0,"body image UID must be nonzero");return img;
}
static void make_record(Game*g,unsigned index)
{
    if(index<ROSTER)call(g,g->premade,index,g->player,0,0,0,0);
    else if(index==ROSTER)call(g,g->def,g->player,0,0,0,0,0);
    else{uint8_t data[RES_BYTES];uint32_t r=call(g,g->hero,index-ROSTER,0,0,0,0,0);if(!r)die("missing hero preset");bytes_out(g,r,data,sizeof data);bytes_in(g,g->player,data,sizeof data);}
    call(g,g->sanitize,g->player,0,0,0,0,0);bytes_out(g,g->player,canonical[index],RES_BYTES);
    if(canonical[index][9]!=1)die("canonical resident is not alive");
    call(g,g->invalidate,1000,0,0,0,0,0);
}
static void all_poses(Game*base,Game*next)
{
    uint32_t total=next->end-next->blob;
    uint8_t run[2]={0,0}; /* DF_PUPIL has no DFF_CHIBI: exact procedural fallback. */
    if(total>GBA_BODY_POSES_MAX_BYTES||rd(next,next->blob)!=GBA_BODY_POSES_MAGIC||rd(next,next->blob+4)!=total||rd(next,next->blob+8)!=COUNT||rd(next,next->blob+12)!=ROSTER)die("invalid linked BDY1 header");
    bytes_in(base,base->run,run,sizeof run);
    if(!call(base,base->pool_put,1000,0,base->run,sizeof run,0,0))die("cannot install procedural fallback override");
    for(current_record=0;current_record<COUNT;++current_record){
        uint32_t record=next->blob+GBA_BODY_POSES_HEADER+current_record*GBA_BODY_POSES_RECORD;
        uint8_t meta[52];
        make_record(base,current_record);bytes_in(next,next->res,canonical[current_record],RES_BYTES);
        bytes_out(next,record,meta,sizeof meta);
        check(!memcmp(meta,canonical[current_record]+28,48)&&meta[48]==canonical[current_record][0]&&meta[49]==canonical[current_record][9]&&!meta[50]&&!meta[51],"template record differs from actual ARM canonical resident");
        if(base->find)check(!find(base,base->player,1000,0,0),"reference must use procedural fallback");
        for(current_pose=0;current_pose<POSES;++current_pose){
            uint8_t decoded[PIXELS],scalar[PIXELS],packed[GBA_BODY_POSES_MAX_PACKED];
            uint32_t offset=rd(next,record+GBA_BODY_POSES_POSE_TABLE+current_pose*4u),data;
            unsigned length,result;
            body_image(base,1000,(unsigned)current_pose,reference[current_record][current_pose]);procedural_cycles+=base->last_cycles;
            data=find(next,next->res,current_record<ROSTER?(int)current_record:1000,current_pose&3u,current_pose>>2);
            check(data==next->blob+offset,"lookup points to the wrong canonical pose");
            check(find_hint(next,next->res,current_record<ROSTER?(int)current_record:1000,
                            current_pose&3u,current_pose>>2,current_record*POSES+current_pose+1u)==data,
                  "hinted and four-argument pose lookups differ");
            if(offset<GBA_BODY_POSES_HEADER+COUNT*GBA_BODY_POSES_RECORD||(offset&3u)||offset>total-4u)die("pose offset outside blob");
            length=next->core->busRead16(next->core,data);
            if(!length||length>sizeof packed||length>next->end-data-4u||next->core->busRead16(next->core,data+2)!=PIXELS)die("invalid packed pose bounds");
            bytes_out(next,data+4,packed,length);check(host_decode(packed,length,scalar),"independent LZ decoder rejected pose");
            output_guard(next);result=call(next,next->decode,data,next->out,0,0,0,0);decode_cycles+=next->last_cycles;
            check(result==1,"actual ARM decoder rejected pose");check_output_guard(next);bytes_out(next,next->out,decoded,sizeof decoded);
            check(!memcmp(decoded,scalar,PIXELS),"ARM decoder differs from independent LZ decode");
            if(memcmp(decoded,reference[current_record][current_pose],PIXELS)){
                if(failures<20){unsigned k=0;while(k<PIXELS&&decoded[k]==reference[current_record][current_pose][k])++k;fprintf(stderr,"first pixel difference record=%u pose=%u at=%u procedural=%u decoded=%u\n",current_record,current_pose,k,reference[current_record][current_pose][k],decoded[k]);}
                check(0,"decoded pixels differ from frozen procedural ARM renderer");
            }else check(1,"procedural pixel parity");
            ++images;
        }
        if((current_record&63u)==63u){printf("body poses: checked %u/%u templates\n",current_record+1,COUNT);fflush(stdout);}
    }
}
static void expect_find(Game*g,int id,int expected,const char*why)
{
    uint32_t found=find(g,g->res,id,0,0);
    check(!!found==expected,why);
    check(find_hint(g,g->res,id,0,0,expected?current_record*POSES+1u:0u)==found,
          "eligibility differs for the hinted lookup");
    ++eligibility;
}
static void eligibility_cases(Game*g)
{
    static const unsigned ids[]={0,1,72,249,499,500,750,999,1000,1001,1005};
    for(unsigned k=0;k<sizeof ids/sizeof*ids;++k){
        unsigned index=ids[k];int id=index<ROSTER?(int)index:1000;uint8_t altered[RES_BYTES];
        current_record=index;current_pose=0;bytes_in(g,g->res,canonical[index],RES_BYTES);
        expect_find(g,id,1,"canonical record should be eligible");
        check(!find(g,0,id,0,0),"NULL resident should fall back");++eligibility;
        expect_find(g,-1,0,"negative id should fall back");expect_find(g,1001,0,"family id should fall back");
        for(unsigned j=0;j<48;++j){memcpy(altered,canonical[index],RES_BYTES);altered[28+j]^=0x80;bytes_in(g,g->res,altered,RES_BYTES);expect_find(g,id,0,"changed gene byte should fall back");}
        memcpy(altered,canonical[index],RES_BYTES);altered[0]=255;bytes_in(g,g->res,altered,RES_BYTES);expect_find(g,id,0,"changed species should fall back");
        for(unsigned st=0;st<6;++st)if(st!=1){memcpy(altered,canonical[index],RES_BYTES);altered[9]=(uint8_t)st;bytes_in(g,g->res,altered,RES_BYTES);expect_find(g,id,0,"changed status should fall back");}
        memcpy(altered,canonical[index],RES_BYTES);altered[1]^=3;altered[10]^=0x40;altered[16]='?';bytes_in(g,g->res,altered,RES_BYTES);expect_find(g,id,1,"nonvisual resident fields must retain eligibility");
        bytes_in(g,g->res,canonical[index],RES_BYTES);
        for(unsigned m=1;m<=3;++m){call(g,g->opt_set,69,m,0,0,0,0);expect_find(g,id,0,"extended slider range should fall back");}
        call(g,g->opt_set,69,0,0,0,0,0);expect_find(g,id,1,"restored slider range should be eligible");
        for(unsigned run_case=0;run_case<3;++run_case){uint8_t run[2]={(uint8_t)(run_case?2:0),(uint8_t)(run_case==2)};
            bytes_in(g,g->run,run,2);check(call(g,g->pool_put,(uint32_t)id,0,g->run,2,0,0)==1,"install deep override");expect_find(g,id,0,"any deep run, including explicit zero, must fall back");call(g,g->pool_drop,(uint32_t)id,0,0,0,0,0);}
        for(unsigned kind=1;kind<=2;++kind){uint8_t name[2]={'X',0};bytes_in(g,g->run,name,2);call(g,g->pool_put,(uint32_t)id,kind,g->run,2,0,0);expect_find(g,id,1,"name/nickname runs must retain eligibility");call(g,g->pool_drop,(uint32_t)id,0,0,0,0,0);}
    }
    current_record=0;bytes_in(g,g->res,canonical[0],RES_BYTES);
    for(unsigned which=0;which<2;++which){uint32_t ptr=which?g->tints:g->maps,old=rd(g,ptr);wr(g,ptr,old+256);expect_find(g,0,0,"noncanonical palette pointer must fall back");wr(g,ptr,old);expect_find(g,0,1,"restored palette pointer should be eligible");}
    for(unsigned h=ROSTER;h<COUNT;++h){bytes_in(g,g->res,canonical[h],RES_BYTES);for(unsigned id=0;id<=1000;id+=500){for(unsigned pose=0;pose<POSES;++pose){uint32_t p=find(g,g->res,(int)id,(int)(pose&3u),(int)(pose>>2));uint32_t want=rd(g,g->blob+GBA_BODY_POSES_HEADER+h*GBA_BODY_POSES_RECORD+GBA_BODY_POSES_POSE_TABLE+pose*4u);check(p==g->blob+want,"hero template must work at any valid resident id");++eligibility;}}}
}
static uint32_t install(Game*g,int id,const uint8_t*r)
{
    uint32_t p;if(id!=1000&&((int32_t)call(g,g->town_bind,(uint32_t)id,0,0,0,0,0)<0))die("cannot bind resident slot");
    p=call(g,g->town_res,(uint32_t)id,0,0,0,0,0);if(p<0x02000000u||p+RES_BYTES>0x02040000u)die("resident slot not writable");bytes_in(g,p,r,RES_BYTES);call(g,g->invalidate,(uint32_t)id,0,0,0,0,0);return p;
}
static void fallback_pixels(Game*base,Game*next)
{
    uint8_t modified[RES_BYTES],a[PIXELS],b[PIXELS];
    static const unsigned indices[]={0,137,499,500,999,1000,1005};
    for(unsigned i=0;i<sizeof indices/sizeof*indices;++i){
        unsigned index=indices[i];current_record=index;
        for(unsigned kind=0;kind<7;++kind){
            uint8_t run[2]={2,(uint8_t)(kind==4)};unsigned before;
            memcpy(modified,canonical[index],sizeof modified);
            if(kind==0)modified[28]^=1;
            else if(kind==1)modified[9]=5; /* ghost */
            else if(kind==5)modified[0]=modified[0]?0:1; /* human / imp */
            call(base,base->pool_load,0,0,0,0,0,0);call(next,next->pool_load,0,0,0,0,0,0);
            install(base,1000,modified);install(next,1000,modified);
            if(kind==2){call(base,base->opt_set,69,2,0,0,0,0);call(next,next->opt_set,69,2,0,0,0,0);}
            if(kind==3||kind==4){bytes_in(base,base->run,run,2);bytes_in(next,next->run,run,2);call(base,base->pool_put,1000,0,base->run,2,0,0);call(next,next->pool_put,1000,0,next->run,2,0,0);}
            if(kind==6){unsigned age=call(base,base->gene_get,base->player+28,70,0,0,0,0);age=age==1?2:1;call(base,base->stage,base->player,age,0,0,0,0);call(next,next->stage,next->player,age,0,0,0,0);}
            before=next->decode_entries;
            for(unsigned pose=0;pose<POSES;pose+=5){uint32_t img;current_pose=pose;body_image(base,1000,pose,a);img=body_image(next,1000,pose,b);check(!memcmp(a,b,PIXELS),"customized fallback pixels differ from original ARM painter");check(!image_hint(next,img),"procedural fallback retained a canonical pose hint");++eligibility;}
            check(next->decode_entries==before,"ineligible body unexpectedly entered baked decoder");
            call(base,base->opt_set,69,0,0,0,0,0);call(next,next->opt_set,69,0,0,0,0,0);
        }
    }
    call(base,base->pool_load,0,0,0,0,0,0);call(next,next->pool_load,0,0,0,0,0,0);
}
static void corrupt_decode(Game*g)
{
    uint32_t p=rd(g,g->blob+GBA_BODY_POSES_HEADER+GBA_BODY_POSES_POSE_TABLE)+g->blob;
    uint8_t old[400],test[400],want[PIXELS],got[PIXELS];
    static const int modes[]={0,1,2,3,4,5,6,7,8,9,10};
    if(p+sizeof old>g->end)die("corruption fixture exceeds blob");
    bytes_out(g,p,old,sizeof old);
    for(unsigned k=0;k<sizeof modes/sizeof*modes;++k){
        unsigned length=1,raw=PIXELS,ok,result;memset(test,0,sizeof test);
        switch(modes[k]){
        case 0:length=0;break;
        case 1:length=GBA_BODY_POSES_MAX_PACKED+1;break;
        case 2:raw=383;break;
        case 3:raw=385;break;
        case 4:test[4]=127;length=2;break; /* truncated literal */
        case 5:test[4]=128;length=2;break; /* truncated back-reference */
        case 6:test[4]=128;length=3;break; /* zero distance */
        case 7:test[4]=128;test[5]=1;length=3;break; /* before output */
        case 8: /* exact maximum literal stream */
            length=0;for(unsigned block=0;block<3;++block){test[4+length++]=127;for(unsigned j=0;j<128;++j)test[4+length++]=(uint8_t)(block*128+j);}break;
        case 9: /* overlapping distance-one copies, exactly 384 bytes */
            test[4]=0;test[5]=23;test[6]=255;test[7]=1;test[8]=0;test[9]=255;test[10]=1;test[11]=0;test[12]=248;test[13]=1;test[14]=0;length=11;break;
        case 10:test[4]=0;test[5]=23;test[6]=255;test[7]=1;test[8]=0;test[9]=255;test[10]=1;test[11]=0;test[12]=255;test[13]=1;test[14]=0;length=11;break; /* output overflow */
        }
        test[0]=(uint8_t)length;test[1]=(uint8_t)(length>>8);test[2]=(uint8_t)raw;test[3]=(uint8_t)(raw>>8);
        ok=raw==PIXELS&&length>0&&length<=GBA_BODY_POSES_MAX_PACKED&&host_decode(test+4,length,want);
        for(unsigned j=0;j<sizeof test;++j)g->core->rawWrite8(g->core,p+j,-1,test[j]);
        output_guard(g);result=call(g,g->decode,p,g->out,0,0,0,0);check(result==ok,"malformed/edge codec acceptance differs from scalar decoder");check_output_guard(g);
        if(ok){bytes_out(g,g->out,got,sizeof got);check(!memcmp(got,want,PIXELS),"edge codec output differs");}++malformed;
    }
    for(unsigned j=0;j<sizeof old;++j)g->core->rawWrite8(g->core,p+j,-1,old[j]);
    {uint32_t bad[]={0,g->blob-1,g->end,g->end-3,g->end+1};for(unsigned i=0;i<sizeof bad/sizeof*bad;++i){output_guard(g);check(!call(g,g->decode,bad[i],g->out,0,0,0,0),"outside-blob source should fail");check_output_guard(g);++malformed;}}
    check(!call(g,g->decode,p,0,0,0,0,0),"NULL decoder output should fail");++malformed;
}
static void cache_cases(Game*g)
{
    uint8_t pixels[PIXELS],saved[72][PIXELS];uint32_t pointers[72],uids[72];unsigned before;
    call(g,g->pool_load,0,0,0,0,0,0);call(g,g->opt_set,69,0,0,0,0,0);
    for(unsigned id=0;id<ROSTER;++id){uint32_t p=call(g,g->town_res,id,0,0,0,0,0);if(p>=0x02000000u&&p<0x02040000u)g->core->busWrite8(g->core,p+9,0);}
    for(unsigned mode=0;mode<=4;++mode){
        uint32_t img,uid,again;install(g,0,canonical[0]);cache_reset(g);call(g,g->lazy,mode,0,0,0,0,0);before=g->decode_entries;
        img=body_image(g,0,7,pixels);uid=img?rd(g,img+8):0;
        check(image_hint(g,img)==8u,"canonical cache miss did not retain its exact pose hint");
        check(!memcmp(pixels,reference[0][7],PIXELS),"canonical miss must immediately return the exact full pose in every lazy mode");
        check(g->decode_entries==before+1,"canonical cache miss must decode once");
        again=body_image(g,0,7,pixels);check(again==img&&rd(g,again+8)==uid,"exact cache hit must retain pointer and UID");
        check(image_hint(g,again)==8u,"canonical cache hit changed its pose hint");
        check(g->decode_entries==before+1,"exact cache hit must not decode again");++cache_checks;
    }
    cache_reset(g);for(unsigned id=0;id<=72;++id)install(g,(int)id,canonical[id]);
    call(g,g->lazy,2,0,0,0,0,0);call(g,g->batch_begin,0,0,0,0,0,0);
    for(unsigned id=0;id<72;++id){pointers[id]=body_image(g,(int)id,id%16,saved[id]);uids[id]=pointers[id]?rd(g,pointers[id]+8):0;check(!memcmp(saved[id],reference[id][id%16],PIXELS),"decoded batch image differs from procedural pose");check(image_hint(g,pointers[id])==id*POSES+id%POSES+1u,"batch entry has another resident or pose hint");++cache_checks;}
    check(!call(g,g->body,72,0,0,0,0,0),"over-capacity batch must not overwrite a retained body");++cache_checks;
    for(unsigned id=0;id<72;++id){bytes_out(g,rd(g,pointers[id]+4),pixels,PIXELS);check(rd(g,pointers[id]+8)==uids[id]&&!memcmp(pixels,saved[id],PIXELS),"retained decoded image or UID changed during batch pressure");check(image_hint(g,pointers[id])==id*POSES+id%POSES+1u,"batch pressure replaced retained pose metadata");++cache_checks;}
    call(g,g->batch_end,0,0,0,0,0,0);before=g->decode_entries;
    {uint32_t img=body_image(g,72,0,pixels),uid=img?rd(g,img+8):0;check(img&&g->decode_entries==before+1&&!memcmp(pixels,reference[72][0],PIXELS),"released cache entry must decode the replacement completely");check(image_hint(g,img)==72u*POSES+1u,"recycled entry retained the previous resident's pose hint");for(unsigned id=0;id<72;++id)check(uid!=uids[id],"replacement must receive a fresh image UID");++cache_checks;}
}

/* Resolve the actual allocator's Thumb literal, then prove it by executing
 * the allocator. This avoids depending on a compiler's local-static name. */
static uint32_t uid_counter(Game*g)
{
    for(unsigned off=0;off<32u;off+=2u){
        unsigned ins=g->core->busRead16(g->core,g->new_uid+off);
        if((ins&0xf800u)==0x4800u){
            uint32_t p=rd(g,((g->new_uid+off+4u)&~3u)+(ins&255u)*4u);
            if(p>=0x02000000u&&p<0x02040000u&&!(p&3u)){
                uint32_t old=rd(g,p),got=call(g,g->new_uid,0,0,0,0,0,0);
                if(rd(g,p)==got&&got==(old==UINT32_MAX?0x01000000u:old+1u))return p;
            }
        }
    }
    die("cannot identify the proven UID allocator counter");return 0;
}

static void hint_lifetime_cases(Game*g)
{
    uint8_t pixels[PIXELS],copy[36];uint32_t img,other,uidaddr,saved_uid,key;
    call(g,g->pool_load,0,0,0,0,0,0);call(g,g->opt_set,69,0,0,0,0,0);
    cache_reset(g);install(g,0,canonical[0]);install(g,1,canonical[1]);
    img=body_image(g,0,0,pixels);check(image_hint(g,img)==1,"initial cache hint missing");
    bytes_out(g,img,copy,sizeof copy);bytes_in(g,g->out,copy,sizeof copy);
    check(!image_hint(g,0)&&!image_hint(g,img+1u)&&!image_hint(g,img+4u)&&!image_hint(g,g->out),
          "NULL, interior or copied images acquired cache metadata");
    g->core->busWrite8(g->core,img+33u,1);
    check(!image_hint(g,img),"unfinished cache body exposed a canonical hint");
    g->core->busWrite8(g->core,img+33u,0);
    key=rd(g,img+12u);wr(g,img+12u,key^2u);
    check(!image_hint(g,img),"metadata from another pose passed the cache guard");
    wr(g,img+12u,(key&0xfffu)|(5u<<12));
    check(!image_hint(g,img),"nonliving cache status acquired canonical metadata");wr(g,img+12u,key);
    call(g,g->invalidate,0,0,0,0,0,0);
    check(!image_hint(g,img),"cache drop retained a callable pose hint");
    other=body_image(g,1,2,pixels);
    check(image_hint(g,other)==19u,"reused allocation retained old resident/pose metadata");
    g->core->busWrite8(g->core,g->cache_ready,0);
    check(!image_hint(g,other),"uninitialized cache exposed old metadata");
    img=body_image(g,0,0,pixels);cache_reset(g);
    /* The unused public test reset is normally linker-collected from the
     * shipping cartridge. Its real shared initializer remains callable. */
    call(g,g->reset?g->reset:g->init,0,0,0,0,0,0);
    check(!image_hint(g,img)&&!image_hint(g,other),"cache initialization left old hints reachable");
    check(!g->core->busRead16(g->core,img+34u)&&!g->core->busRead16(g->core,other+34u),
          "cache initialization did not clear stale pose metadata");

    /* Allocate two different residents at the same UID, using real wrap.
     * The hint belongs to the new entry even when its address is reused. */
    uidaddr=uid_counter(g);saved_uid=rd(g,uidaddr);wr(g,uidaddr,0x00ffffffu);
    img=body_image(g,0,0,pixels);
    check(rd(g,img+8u)==0x01000000u&&image_hint(g,img)==1u,"first repeated-UID body is wrong");
    call(g,g->invalidate,0,0,0,0,0,0);wr(g,uidaddr,UINT32_MAX);
    other=body_image(g,1,0,pixels);
    check(rd(g,other+8u)==0x01000000u&&image_hint(g,other)==17u&&
          !memcmp(pixels,reference[1][0],PIXELS),"UID rollover reused stale canonical body metadata");
    cache_reset(g);call(g,g->reset?g->reset:g->init,0,0,0,0,0,0);wr(g,uidaddr,saved_uid);
}

static uint32_t shade_lookup(Game*g,uint32_t img,uint32_t cm,uint32_t *bounds)
{
    uint32_t at=g->run+192u,result;
    wr(g,at-4u,0x81c273b4u);wr(g,at,0xa9a9a9a9u);wr(g,at+4u,0x5e9f60d1u);
    result=call(g,g->shade_lookup,img,cm,at,0,0,0);
    check(rd(g,at-4u)==0x81c273b4u&&rd(g,at+4u)==0x5e9f60d1u,"shade lookup output pointer escaped its guard");
    *bounds=rd(g,at);return result;
}

static void shaded_frame(Game*g,uint32_t img,unsigned level,const uint8_t *source,unsigned seed)
{
    enum{WIDTH=240,HEIGHT=160,BYTES=WIDTH*HEIGHT};
    const uint32_t page=0x0600a000u,cm=rd(g,g->maps)+level*256u;
    uint8_t expected[BYTES+2u*GUARD],actual[BYTES+2u*GUARD],before[PIXELS],after[PIXELS];
    uint32_t uid=rd(g,img+8u);int x=40+(int)(seed&3u),y=40+(int)((seed>>2)&3u);
    unsigned placement=seed&7u;
    if(placement==4)x=-7;else if(placement==5)x=233;
    else if(placement==6)y=-11;else if(placement==7)y=151;
    for(unsigned i=0;i<sizeof expected;++i)expected[i]=(uint8_t)(i*13u+(i>>7)+seed*17u);
    for(unsigned i=0;i<sizeof expected;i+=4u){uint32_t v=0;for(unsigned j=0;j<4u;++j)v|=(uint32_t)expected[i+j]<<(j*8);wr(g,page-GUARD+i,v);}
    for(int sy=0;sy<24;++sy)for(int sx=0;sx<16;++sx){
        int dx=x+sx,dy=y+sy;unsigned v=source[sy*16+sx];
        if(v&&dx>=0&&dx<WIDTH&&dy>=0&&dy<HEIGHT)expected[GUARD+dy*WIDTH+dx]=g->core->busRead8(g->core,cm+v);
    }
    bytes_out(g,rd(g,img+4u),before,sizeof before);wr(g,g->back,page);
    check(call(g,g->shade_draw,img,(uint32_t)x,(uint32_t)y,cm,0,0)==1,"eligible body did not use its actual raw-span entry");
    bytes_out(g,page-GUARD,actual,sizeof actual);bytes_out(g,rd(g,img+4u),after,sizeof after);
    check(!memcmp(expected,actual,sizeof expected),"prelit body framebuffer or neighbour/outer guard differs from scalar mapper");
    check(uid==rd(g,img+8u)&&!memcmp(before,after,sizeof before),"drawing prelit body changed its original cached image/UID");
    ++shaded_draws;
}

static void all_shades(Game*g)
{
    uint8_t saved_owf[72],body[PIXELS],pixels[PIXELS],expected[PIXELS],bounds[48],want[48];
    uint32_t oldback=rd(g,g->back),total=g->shade_end-g->shade_blob;
    const uint32_t header[8]={GBA_BODY_POSE_SHADES_MAGIC,total,COUNT,ROSTER,PIXELS,5u,0x5000u,1632u};
    bytes_out(g,g->owf,saved_owf,sizeof saved_owf);for(unsigned i=0;i<72u;i+=4u)wr(g,g->owf+i,0);
    for(unsigned i=0;i<8;++i)check(rd(g,g->shade_blob+i*4u)==header[i],"prelit body header differs from the supported format");
    check(total==32u+COUNT*1632u+8u,"prelit body blob size does not match complete records and tail");
    for(unsigned i=0;i<8;++i)check(!g->core->busRead8(g->core,g->shade_end-8u+i),"prelit body tail lookaround is not zero");
    call(g,g->pool_load,0,0,0,0,0,0);call(g,g->opt_set,69,0,0,0,0,0);cache_reset(g);
    for(unsigned id=0;id<ROSTER;++id){uint32_t p=call(g,g->town_res,id,0,0,0,0,0);if(p>=0x02000000u&&p<0x02040000u)g->core->busWrite8(g->core,p+9u,0);}
    for(current_record=0;current_record<COUNT;++current_record){
        int id=current_record<ROSTER?(int)current_record:1000;uint32_t resident=install(g,id,canonical[current_record]);
        for(current_pose=0;current_pose<=2;current_pose+=2){
            uint32_t img=body_image(g,id,current_pose,body);
            uint32_t entry=g->shade_blob+32u+current_record*1632u+(current_pose/2u)*816u;
            check(image_hint(g,img)==current_record*POSES+current_pose+1u,"prelit image has the wrong canonical record/pose hint");
            check(!memcmp(body,reference[current_record][current_pose],PIXELS),"prelit source body differs from the procedural reference");
            for(unsigned y=0;y<24;++y){
                const uint8_t *row=reference[current_record][current_pose]+y*16u;
                unsigned first=16,last=0,opaque=1;
                for(unsigned x=0;x<16;++x)if(row[x]){if(first==16)first=x;last=x+1;}
                if(last)for(unsigned x=first;x<last;++x)if(!row[x])opaque=0;
                want[y*2]=(uint8_t)(last?first:0);want[y*2+1]=(uint8_t)(last?(last|(opaque?128u:0u)):0);
            }
            bytes_out(g,entry,bounds,sizeof bounds);check(!memcmp(bounds,want,sizeof bounds),"prelit bounds/opaque flags differ from original procedural pixels");
            for(unsigned li=0;li<2;++li){
                unsigned level=li?14u:12u;uint32_t found_bounds,cm=rd(g,g->maps)+level*256u;
                uint32_t found=shade_lookup(g,img,cm,&found_bounds);
                check(found_bounds==entry&&found==entry+48u+li*PIXELS,"actual shade lookup selected the wrong record, pose or level");
                if(found!=entry+48u+li*PIXELS)continue;
                bytes_out(g,found,pixels,sizeof pixels);
                for(unsigned i=0;i<PIXELS;++i){unsigned v=reference[current_record][current_pose][i];expected[i]=v?g->core->busRead8(g->core,cm+v):0;if(v&&!expected[i])die("opaque canonical body pixel maps to transparent zero");}
                check(!memcmp(pixels,expected,sizeof pixels),"prelit raw pixels differ from procedural source through original palette");
                shaded_frame(g,img,level,reference[current_record][current_pose],current_record*4u+current_pose+li);
                ++shaded_images;
            }
        }
        call(g,g->invalidate,(uint32_t)id,0,0,0,0,0);g->core->busWrite8(g->core,resident+9u,0);
    }
    bytes_in(g,g->owf,saved_owf,sizeof saved_owf);wr(g,g->back,oldback);
}

static void shade_fallback(Game*g,uint32_t img,uint32_t cm,const char*why)
{
    uint32_t bounds;check(!shade_lookup(g,img,cm,&bounds)&&!bounds,why);++shaded_fallbacks;
}

static void shade_eligibility(Game*g)
{
    uint8_t saved_owf[72],pixels[PIXELS],copy[12];uint32_t img,cm,old,hint;
    current_record=17;current_pose=0;
    bytes_out(g,g->owf,saved_owf,sizeof saved_owf);for(unsigned i=0;i<72u;i+=4u)wr(g,g->owf+i,0);
    call(g,g->pool_load,0,0,0,0,0,0);call(g,g->opt_set,69,0,0,0,0,0);cache_reset(g);install(g,17,canonical[17]);
    cm=rd(g,g->maps)+14u*256u;
    for(unsigned pose=0;pose<POSES;++pose){img=body_image(g,17,pose,pixels);if(pose!=0&&pose!=2)shade_fallback(g,img,cm,"unrepresented direction/stride did not fall back");}
    img=body_image(g,17,0,pixels);bytes_out(g,img,copy,sizeof copy);bytes_in(g,g->out,copy,sizeof copy);
    shade_fallback(g,0,cm,"NULL body did not fall back");shade_fallback(g,g->out,cm,"copied image borrowed another entry's canonical metadata");
    shade_fallback(g,img,0,"NULL palette did not fall back");
    for(unsigned level=0;level<16u;++level)if(level!=12&&level!=14)shade_fallback(g,img,rd(g,g->maps)+level*256u,"unrepresented light level did not fall back");
    shade_fallback(g,img,cm+1u,"unaligned palette did not fall back");
    old=rd(g,g->maps);wr(g,g->maps,old+256u);shade_fallback(g,img,cm,"custom global palette did not fall back");wr(g,g->maps,old);
    old=rd(g,g->tints);wr(g,g->tints,old+256u);shade_fallback(g,img,cm,"custom global tint palette did not fall back");wr(g,g->tints,old);
    wr(g,g->owf+28u,1);shade_fallback(g,img,cm,"night filter did not fall back");wr(g,g->owf+28u,0);
    wr(g,g->owf+32u,1);shade_fallback(g,img,cm,"view tint did not fall back");wr(g,g->owf+32u,0);
    check(!call(g,g->shade_lookup,img,cm,0,0,0,0),"NULL bounds destination did not fall back");++shaded_fallbacks;
    for(unsigned word=0;word<8u;++word){
        uint32_t at=g->shade_blob+word*4u,value=rd(g,at),bad=value^1u;
        /* Shipping ROM is immutable: validate each malformed header as
         * a fresh first load, then restore both ROM and validity state. */
        if(g->shade_state)g->core->busWrite8(g->core,g->shade_state,0);
        for(unsigned j=0;j<4u;++j)g->core->rawWrite8(g->core,at+j,-1,(uint8_t)(bad>>(j*8)));
        shade_fallback(g,img,cm,"malformed prelit header was accepted");
        for(unsigned j=0;j<4u;++j)g->core->rawWrite8(g->core,at+j,-1,(uint8_t)(value>>(j*8)));
        if(g->shade_state)g->core->busWrite8(g->core,g->shade_state,0);
    }
    hint=g->core->busRead16(g->core,img+34u);
    {static const unsigned bad[]={0,65521,65535,2};for(unsigned i=0;i<4u;++i){g->core->busWrite16(g->core,img+34u,(uint16_t)bad[i]);shade_fallback(g,img,cm,"invalid record/pose hint was accepted");}}
    g->core->busWrite16(g->core,img+34u,(uint16_t)hint);
    call(g,g->invalidate,17,0,0,0,0,0);shade_fallback(g,img,cm,"dropped entry retained prelit eligibility");
    bytes_in(g,g->owf,saved_owf,sizeof saved_owf);
}

/* Enter the actual world dispatcher, not its body-only helper. The same
 * non-chibi override used above forces the reference's general mapped
 * path even in same-ROM CI, plus its complete flags/scaling/shadow paths. */
static void shade_dispatch(Game*base,Game*next)
{
    static const struct { int pose,level,scale,flags,x,y,vx,vy,vw,vh; } cases[]={
        {0,12,1,0,40,40,0,0,240,160}, {2,14,1,0,41,41,0,0,240,160},
        {1,14,1,0,43,43,0,0,240,160}, {4,12,1,0,42,42,0,0,240,160},
        {0,9,1,0,40,40,0,0,240,160},  {0,14,1,2,41,40,0,0,240,160},
        {0,14,1,1,41,43,0,0,240,160}, {2,12,1,4,41,42,0,0,240,160},
        {0,14,2,0,41,43,0,0,240,160}, {2,12,4,0,-16,135,0,0,240,160},
        {0,14,1,0,9,11,10,12,220,136},{2,12,1,8,41,50,0,0,240,160},
        {0,14,1,13,41,45,0,0,240,160},{2,12,1,0,-7,40,0,0,240,160},
        {0,14,1,0,233,40,0,0,240,160},{2,12,1,0,40,-11,0,0,240,160}
    };
    enum{BYTES=240*160};const uint32_t page=0x0600a000u;
    uint8_t saved_owf[2][72],frames[2][BYTES+2u*GUARD],pixels[PIXELS];
    uint32_t oldback[2],oldnodraw[2];Game *games[2]={base,next};
    current_record=17;
    for(unsigned k=0;k<2;++k){
        Game*g=games[k];bytes_out(g,g->owf,saved_owf[k],72);oldback[k]=rd(g,g->back);oldnodraw[k]=rd(g,g->nodraw);
        call(g,g->pool_load,0,0,0,0,0,0);call(g,g->opt_set,69,0,0,0,0,0);cache_reset(g);install(g,17,canonical[17]);
    }
    {uint8_t run[2]={0,0};bytes_in(base,base->run,run,sizeof run);
     check(call(base,base->pool_put,17,0,base->run,sizeof run,0,0),"cannot force dispatch reference through its procedural body path");}
    for(unsigned n=0;n<sizeof cases/sizeof cases[0];++n){
        current_pose=(unsigned)cases[n].pose;
        for(unsigned k=0;k<2;++k){
            Game*g=games[k];uint32_t img=body_image(g,17,current_pose,pixels),b=g->run+256u;
            unsigned before=g->shade_entries;
            for(unsigned i=0;i<72u;i+=4u)wr(g,g->owf+i,0);
            wr(g,g->owf,(uint32_t)cases[n].vx);wr(g,g->owf+4u,(uint32_t)cases[n].vy);
            wr(g,g->owf+8u,(uint32_t)cases[n].vw);wr(g,g->owf+12u,(uint32_t)cases[n].vh);
            wr(g,g->owf+24u,(uint32_t)cases[n].level);wr(g,g->back,page);wr(g,g->nodraw,0);
            wr(g,b,(uint32_t)((cases[n].x+8*cases[n].scale-cases[n].vx)*4*65536));
            wr(g,b+4u,(uint32_t)((cases[n].y+24*cases[n].scale-cases[n].vy)*4*65536));
            wr(g,b+8u,0);wr(g,b+12u,img);
            wr(g,b+16u,(uint32_t)cases[n].scale*256u|((uint32_t)cases[n].flags<<16));
            for(unsigned i=0;i<sizeof frames[k];i+=4u){
                uint32_t v=0;for(unsigned j=0;j<4u;++j)v|=(uint32_t)(uint8_t)((i+j)*13u+((i+j)>>7)+n*17u)<<(j*8);
                wr(g,page-GUARD+i,v);
            }
            call_mode(g,g->dispatch,b,0,0,0,0,0,1);
            bytes_out(g,page-GUARD,frames[k],sizeof frames[k]);
            if(k){
                unsigned want=cases[n].scale==1&&!(cases[n].flags&7)&&
                    !cases[n].vx&&!cases[n].vy&&cases[n].vw==240&&cases[n].vh==160&&
                    (cases[n].level==12||cases[n].level==14);
                check(g->shade_entries-before==want,"production dispatcher used body helper outside its supported flags/scale/viewport");
            }
        }
        check(!memcmp(frames[0],frames[1],sizeof frames[0]),"production body dispatch differs from the frozen complete renderer");
        ++dispatch_cases;
    }
    for(unsigned k=0;k<2;++k){Game*g=games[k];bytes_in(g,g->owf,saved_owf[k],72);wr(g,g->back,oldback[k]);wr(g,g->nodraw,oldnodraw[k]);}
}

static uint32_t title_text(Game*g,const char*text)
{
    uint32_t at=g->run+512u;
    if(!text)return 0;
    if(strlen(text)>=128u)die("title test string exceeds scratch");
    bytes_in(g,at,(const uint8_t*)text,(unsigned)strlen(text)+1u);return at;
}
static void title_background(Game*g,unsigned seed,uint8_t*out)
{
    const uint32_t page=0x0600a000u;unsigned bytes=240u*160u+2u*GUARD;
    for(unsigned i=0;i<bytes;i+=4u){
        uint32_t v=0;
        for(unsigned j=0;j<4u;++j){uint8_t c=(uint8_t)((i+j)*17u+((i+j)>>7)+seed*31u);if(out)out[i+j]=c;v|=(uint32_t)c<<(j*8);}
        wr(g,page-GUARD+i,v);
    }
    wr(g,g->back,page);wr(g,g->nodraw,0);call(g,g->raster_off,0,0,0,0,0,0);
}
static uint32_t title_image(Game*g,const char*text)
{
    uint32_t translated=call(g,g->lang_tr,title_text(g,text),0,0,0,0,0),key;
    unsigned len=0;
    while(len<128u&&g->core->busRead8(g->core,translated+len))++len;
    check(len&&len<128u,"title lookup has no bounded translated text");
    key=call(g,g->panel_key,0,0,0,0,0,0)^0x43524249u;
    key=call(g,g->key_str,key,translated,0,0,0,0);
    return call(g,g->pool_big,key,len*12u+3u,20,0,0,0);
}
static uint32_t title_pair(Game*base,Game*next,const char*text,int x,int y,unsigned seed,int fresh)
{
    enum{BYTES=240*160+2u*GUARD};uint8_t expected[BYTES],actual[BYTES],background[BYTES];
    unsigned before=next->title_bakes,changed=0;uint32_t img;
    title_background(base,seed,background);title_background(next,seed,NULL);
    call(base,base->text_big,(uint32_t)x,(uint32_t)y,title_text(base,text),2,2,7);
    check(call(next,next->title_cached,(uint32_t)x,(uint32_t)y,title_text(next,text),0,0,0)==1,
          "supported cached credits title fell back");
    bytes_out(base,0x0600a000u-GUARD,expected,BYTES);bytes_out(next,0x0600a000u-GUARD,actual,BYTES);
    if(memcmp(expected,actual,BYTES)&&failures<20){unsigned at=0,n=0;while(at<BYTES&&expected[at]==actual[at])++at;for(unsigned i=0;i<BYTES;++i)n+=expected[i]!=actual[i];fprintf(stderr,"title difference text=%s x=%d y=%d seed=%u fresh=%d first=%u,%u ref=%u got=%u different=%u\n",text,x,y,seed,fresh,(at-GUARD)%240u,(at-GUARD)/240u,expected[at],actual[at],n);}
    check(!memcmp(expected,actual,BYTES),"cached title differs from original text over a patterned background or its guards");
    for(unsigned i=GUARD;i<BYTES-GUARD;++i)changed+=expected[i]!=background[i];
    check(changed>0&&changed<4000u,"title reference lacks painted pixels or transparent gaps");
    if(fresh>=0)check(next->title_bakes-before==(unsigned)fresh,"cached title was unexpectedly rebuilt or not baked on allocation");
    img=title_image(next,text);check(img!=0,"drawn title is absent from its exact pool key");
    if(img){
        unsigned w=next->core->busRead16(next->core,img),h=next->core->busRead16(next->core,img+2u),zeros=0;
        uint32_t pix=rd(next,img+4u);
        for(unsigned i=0;i<w*h;++i)zeros+=next->core->busRead8(next->core,pix+i)==0;
        check(zeros>0&&zeros<w*h,"cached title does not retain transparent gaps and painted letters");
        check(!image_hint(next,img),"foreign title allocation acquired canonical body metadata");
    }
    ++title_frames;return img;
}
static void title_fallback(Game*g,const char*text,int x,int y)
{
    enum{BYTES=240*160+2u*GUARD};uint8_t expected[BYTES],actual[BYTES];unsigned before=g->title_bakes;
    title_background(g,91u+title_fallbacks,expected);
    {uint32_t result=call(g,g->title_cached,(uint32_t)x,(uint32_t)y,title_text(g,text),0,0,0);
     if(result&&failures<20)fprintf(stderr,"title unexpected eligibility text=%s x=%d y=%d tap=%08x\n",text?text:"<NULL>",x,y,rd(g,g->tap));
     check(!result,
          "unsupported or unavailable title did not return to its original text path");
    }
    bytes_out(g,0x0600a000u-GUARD,actual,BYTES);
    check(!memcmp(expected,actual,BYTES)&&before==g->title_bakes,"title fallback drew pixels or started a cache bake");
    ++title_fallbacks;
}
static void title_body_snapshot(Game*g,unsigned count,uint32_t*ptr,uint32_t*uid,uint8_t pixels[72][PIXELS])
{
    for(unsigned id=0;id<count;++id){
        if(canonical[id][9]!=1)make_record(g,id);
        install(g,(int)id,canonical[id]);ptr[id]=body_image(g,(int)id,2,pixels[id]);uid[id]=rd(g,ptr[id]+8u);
    }
}
static void title_body_unchanged(Game*g,unsigned count,const uint32_t*ptr,const uint32_t*uid,const uint8_t pixels[72][PIXELS])
{
    uint8_t actual[PIXELS];
    for(unsigned id=0;id<count;++id){
        bytes_out(g,rd(g,ptr[id]+4u),actual,PIXELS);
        check(rd(g,ptr[id]+8u)==uid[id]&&!memcmp(actual,pixels[id],PIXELS)&&image_hint(g,ptr[id])==id*16u+3u,
              "title allocation changed a retained body's pixels, UID or canonical hint");++title_lifetime;
    }
}
static void credits_title_cases(Game*base,Game*next)
{
    static const char*names[]={"BOREagotchi TIME!","BOREagotchi TIME?","Citizens","Starring"};
    static const unsigned options[]={33,34,42,44};
    uint32_t oldback[2]={rd(base,base->back),rd(next,next->back)},oldnodraw[2]={rd(base,base->nodraw),rd(next,next->nodraw)};
    uint32_t ptr[72],uid[72],img,old_uid,english_uid=0;uint8_t saved[72][PIXELS],pixels[PIXELS];
    Game*games[2]={base,next};unsigned seed=200;
    for(unsigned k=0;k<2;++k){Game*g=games[k];call(g,g->pool_load,0,0,0,0,0,0);call(g,g->opt_set,69,0,0,0,0,0);cache_reset(g);wr(g,g->tap,0);for(unsigned j=0;j<4;++j)call(g,g->opt_set,options[j],0,0,0,0,0);}
    for(unsigned language=0;language<2;++language){
        for(unsigned k=0;k<2;++k)call(games[k],games[k]->opt_set,62,language,0,0,0,0);
        for(unsigned n=0;n<4;++n){
            img=title_pair(base,next,names[n],2,6,seed++,1);old_uid=rd(next,img+8u);
            if(!n){if(!language)english_uid=old_uid;else check(old_uid!=english_uid,"language switch reused the old title cache identity");}
            check(rd(next,title_pair(base,next,names[n],2,6,seed++,0)+8u)==old_uid,"title cache hit changed its UID");
            /* The shipping helper has one caller at y=6. GCC legally
             * propagates that constant even with noinline/noclone; only
             * x and text remain variable in its actual cartridge ABI. */
            check(rd(next,title_pair(base,next,names[n],3,6,seed++,0)+8u)==old_uid,"moving an in-bounds title lost its translation-invariant cache entry");
        }
    }
    for(unsigned k=0;k<2;++k)call(games[k],games[k]->opt_set,62,0,0,0,0,0);
    for(unsigned n=0;n<4;++n){
        img=title_pair(base,next,names[0],2,6,seed++,-1);old_uid=rd(next,img+8u);
        for(unsigned k=0;k<2;++k)call(games[k],games[k]->opt_set,options[n],1,0,0,0,0);
        img=title_pair(base,next,names[0],2,6,seed++,1);
        check(rd(next,img+8u)!=old_uid,"UI option switch reused a stale title cache identity");
        title_pair(base,next,names[0],2,6,seed++,0);
        for(unsigned k=0;k<2;++k)call(games[k],games[k]->opt_set,options[n],0,0,0,0,0);
    }
    title_fallback(next,NULL,2,6);title_fallback(next,"",2,6);
    title_fallback(next,"A\nB",2,6);title_fallback(next,"ABCDEFGHIJKLMNOPQRSTUVWXY",2,6);
    title_fallback(next,"ABCDEFGHIJKLMNOPQRSTUVWX",2,6);
    title_fallback(next,names[0],0,6);title_fallback(next,names[0],100,6);
    wr(next,next->tap,next->raster_off|1u);title_fallback(next,names[0],2,6);wr(next,next->tap,0);

    /* A full visible batch retains every body while the first caption
     * occupies the existing foreign-image pool, then replays next frame. */
    cache_reset(next);call(next,next->batch_begin,0,0,0,0,0,0);
    title_body_snapshot(next,35,ptr,uid,saved);
    img=title_pair(base,next,names[0],2,6,seed++,1);old_uid=rd(next,img+8u);
    title_body_unchanged(next,35,ptr,uid,saved);call(next,next->batch_end,0,0,0,0,0,0);
    call(next,next->batch_begin,0,0,0,0,0,0);
    for(unsigned id=0;id<35;++id){uint32_t hit=body_image(next,(int)id,2,pixels);check(hit==ptr[id]&&rd(next,hit+8u)==uid[id],"caption caused next-frame body churn");}
    check(rd(next,title_pair(base,next,names[0],2,6,seed++,0)+8u)==old_uid,"body reuse evicted the shared cached caption");
    title_body_unchanged(next,35,ptr,uid,saved);call(next,next->batch_end,0,0,0,0,0,0);

    cache_reset(next);call(next,next->batch_begin,0,0,0,0,0,0);title_body_snapshot(next,72,ptr,uid,saved);
    title_fallback(next,names[0],2,6);title_body_unchanged(next,72,ptr,uid,saved);
    call(next,next->batch_end,0,0,0,0,0,0);img=title_pair(base,next,names[0],2,6,seed++,1);old_uid=rd(next,img+8u);
    for(unsigned id=0;id<72;++id)body_image(next,(int)id,2,pixels);
    check(!title_image(next,names[0]),"full body working set did not evict the old foreign title allocation");
    img=title_pair(base,next,names[0],2,6,seed++,1);
    check(rd(next,img+8u)!=old_uid,"evicted title did not receive a fresh image UID");
    for(unsigned k=0;k<2;++k){Game*g=games[k];call(g,g->batch_end,0,0,0,0,0,0);call(g,g->raster_off,0,0,0,0,0,0);wr(g,g->back,oldback[k]);wr(g,g->nodraw,oldnodraw[k]);}
}

int main(int argc,char**argv)
{
    struct mLogger logger={.log=quiet_log,.filter=NULL};Game base,next;
    if(argc!=5){fprintf(stderr,"usage: %s BASE.gba BASE.nm CANDIDATE.gba CANDIDATE.nm\n",argv[0]);return 2;}
    mLogSetDefaultLogger(&logger);base=load_game(argv[1],argv[2],"procedural baseline",0);next=load_game(argv[3],argv[4],"candidate",1);
    all_poses(&base,&next);eligibility_cases(&next);fallback_pixels(&base,&next);corrupt_decode(&next);cache_cases(&next);
    hint_lifetime_cases(&next);all_shades(&next);shade_eligibility(&next);shade_dispatch(&base,&next);credits_title_cases(&base,&next);
    printf("body poses: %u exact images (%u pixels), %u eligibility/fallback cases, %u codec edge cases, %u cache/UID/pinning cases, %u checks, %u failures\n",images,images*PIXELS,eligibility,malformed,cache_checks,checks,failures);
    printf("body poses: procedural %.4f ms/pose, ROM decode %.4f ms/pose, %u + %u guarded ARM calls\n",procedural_cycles/16777.216/images,decode_cycles/16777.216/images,base.calls,next.calls);
    printf("body pose shades: %u exact images, %u guarded framebuffer draws, %u fallback/bounds cases, %u hint/lifetime checks, %u world-dispatch cases\n",shaded_images,shaded_draws,shaded_fallbacks,hint_checks,dispatch_cases);
    printf("credits title cache: %u exact guarded frames, %u fallback cases, %u retained body checks\n",title_frames,title_fallbacks,title_lifetime);
    fflush(stdout);base.core->deinit(base.core);next.core->deinit(next.core);free(base.video);free(next.video);return failures?1:0;
}

#endif

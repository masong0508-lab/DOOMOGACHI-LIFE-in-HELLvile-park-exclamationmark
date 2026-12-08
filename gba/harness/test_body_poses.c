#if defined(BODY_POSES_ABI_ONLY)
#include <stddef.h>
#include "../../core/include/doomo/portrait.h"
#include "../../core/include/doomo/look_fields.h"
#include "../../core/include/doomo/town.h"
_Static_assert(sizeof(DoomoResident) == 76, "resident byte count");
_Static_assert(offsetof(DoomoResident, species) == 0, "resident species");
_Static_assert(offsetof(DoomoResident, status) == 9, "resident status");
_Static_assert(offsetof(DoomoResident, gene) == 28, "resident genes");
_Static_assert(GF_AGE == 70, "stage gene index");
_Static_assert(DF_PUPIL == 0, "reference override field");
_Static_assert(OPT_SLIDER_RANGE == 69, "slider option index");
_Static_assert(DOOMO_PLAYER_ID == 1000, "player id");
_Static_assert(BODYSPR_W == 16 && BODYSPR_H == 24, "canonical body size");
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
    uint32_t find,decode,blob,end,maps,tints,player;
    uint32_t scratch,res,out,run;
    uint64_t last_cycles;
    unsigned calls,decode_entries;
} Game;
static unsigned failures,checks,images,eligibility,malformed,cache_checks;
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
static uint32_t call(Game*g,uint32_t fn,uint32_t a,uint32_t b,uint32_t c,uint32_t d,uint32_t e,uint32_t f)
{
    struct ARMCore*cpu=g->core->cpu;unsigned i,step;uint64_t start;
    for(i=0;i<GUARD;++i){g->core->busWrite8(g->core,STACK_LOW+i,0xd7);g->core->busWrite8(g->core,STACK+8u+i,0xd7);}
    wr(g,STACK,e);wr(g,STACK+4u,f);
    reg(g,"cpsr",0xff);reg(g,"sp",STACK);reg(g,"lr",STACK);
    cpu->gprs[0]=(int32_t)a;cpu->gprs[1]=(int32_t)b;cpu->gprs[2]=(int32_t)c;cpu->gprs[3]=(int32_t)d;
    for(i=4;i<=11;++i)cpu->gprs[i]=(int32_t)(0x12340000u+i);
    cpu->halted=0;reg(g,"pc",fn);start=mTimingGlobalTime(g->core->timing);
    for(step=0;step<3000000u;++step){
        if(pc_of(cpu)==STACK)break;
        while(cpu->cycles>=cpu->nextEvent)cpu->irqh.processEvents(cpu);
        if(g->decode&&pc_of(cpu)==g->decode)++g->decode_entries;
        g->core->step(g->core);
    }
    g->last_cycles=mTimingGlobalTime(g->core->timing)-start;
    if(step==3000000u||(uint32_t)cpu->gprs[13]!=STACK){fprintf(stderr,"%s ARM call failed fn=%08x pc=%08x sp=%08x\n",g->label,fn,pc_of(cpu),(uint32_t)cpu->gprs[13]);exit(2);}
    for(i=0;i<GUARD;++i)if(g->core->busRead8(g->core,STACK_LOW+i)!=0xd7||g->core->busRead8(g->core,STACK+8u+i)!=0xd7)die("stack guard changed");
    for(i=4;i<=11;++i)if((uint32_t)cpu->gprs[i]!=0x12340000u+i)die("callee-saved register changed");
    ++g->calls;return(uint32_t)cpu->gprs[0];
}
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
{check(!!find(g,g->res,id,0,0)==expected,why);++eligibility;}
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
    bytes_in(g,g->res,canonical[0],RES_BYTES);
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
            for(unsigned pose=0;pose<POSES;pose+=5){current_pose=pose;body_image(base,1000,pose,a);body_image(next,1000,pose,b);check(!memcmp(a,b,PIXELS),"customized fallback pixels differ from original ARM painter");++eligibility;}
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
        check(!memcmp(pixels,reference[0][7],PIXELS),"canonical miss must immediately return the exact full pose in every lazy mode");
        check(g->decode_entries==before+1,"canonical cache miss must decode once");
        again=body_image(g,0,7,pixels);check(again==img&&rd(g,again+8)==uid,"exact cache hit must retain pointer and UID");
        check(g->decode_entries==before+1,"exact cache hit must not decode again");++cache_checks;
    }
    cache_reset(g);for(unsigned id=0;id<=72;++id)install(g,(int)id,canonical[id]);
    call(g,g->lazy,2,0,0,0,0,0);call(g,g->batch_begin,0,0,0,0,0,0);
    for(unsigned id=0;id<72;++id){pointers[id]=body_image(g,(int)id,id%16,saved[id]);uids[id]=pointers[id]?rd(g,pointers[id]+8):0;check(!memcmp(saved[id],reference[id][id%16],PIXELS),"decoded batch image differs from procedural pose");++cache_checks;}
    check(!call(g,g->body,72,0,0,0,0,0),"over-capacity batch must not overwrite a retained body");++cache_checks;
    for(unsigned id=0;id<72;++id){bytes_out(g,rd(g,pointers[id]+4),pixels,PIXELS);check(rd(g,pointers[id]+8)==uids[id]&&!memcmp(pixels,saved[id],PIXELS),"retained decoded image or UID changed during batch pressure");++cache_checks;}
    call(g,g->batch_end,0,0,0,0,0,0);before=g->decode_entries;
    {uint32_t img=body_image(g,72,0,pixels),uid=img?rd(g,img+8):0;check(img&&g->decode_entries==before+1&&!memcmp(pixels,reference[72][0],PIXELS),"released cache entry must decode the replacement completely");for(unsigned id=0;id<72;++id)check(uid!=uids[id],"replacement must receive a fresh image UID");++cache_checks;}
}
int main(int argc,char**argv)
{
    struct mLogger logger={.log=quiet_log,.filter=NULL};Game base,next;
    if(argc!=5){fprintf(stderr,"usage: %s BASE.gba BASE.nm CANDIDATE.gba CANDIDATE.nm\n",argv[0]);return 2;}
    mLogSetDefaultLogger(&logger);base=load_game(argv[1],argv[2],"procedural baseline",0);next=load_game(argv[3],argv[4],"candidate",1);
    all_poses(&base,&next);eligibility_cases(&next);fallback_pixels(&base,&next);corrupt_decode(&next);cache_cases(&next);
    printf("body poses: %u exact images (%u pixels), %u eligibility/fallback cases, %u codec edge cases, %u cache/UID/pinning cases, %u checks, %u failures\n",images,images*PIXELS,eligibility,malformed,cache_checks,checks,failures);
    printf("body poses: procedural %.4f ms/pose, ROM decode %.4f ms/pose, %u + %u guarded ARM calls\n",procedural_cycles/16777.216/images,decode_cycles/16777.216/images,base.calls,next.calls);
    fflush(stdout);base.core->deinit(base.core);next.core->deinit(next.core);free(base.video);free(next.video);return failures?1:0;
}

#endif

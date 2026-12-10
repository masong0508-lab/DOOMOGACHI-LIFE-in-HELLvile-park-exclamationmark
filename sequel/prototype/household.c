#include "household.h"
#include <string.h>

const HoofLabJob hoof_lab_jobs[3]={
    {0,40,4,45,12}, {40,80,13,55,22}, {80,100,20,65,30}
};

static int valid(const HoofHome *h)
{
    unsigned i,j;
    if (!h || h->count>HOOF_HOME_MAX || h->funds>HOOF_HOME_FUNDS_MAX ||
        h->food>HOOF_HOME_FOOD_MAX || h->materials>HOOF_HOME_MATERIAL_MAX) return 0;
    for(i=0;i<h->count;i++) {
        const HoofHomeMember *m=&h->members[i];
        if(m->id==HOOF_NONE || (m->flags&~7u) ||
           ((m->flags&HOOF_HOME_JOB)&&!(m->flags&HOOF_HOME_ADULT)) ||
           m->hunger>100 || m->energy>100 || m->social>100 || m->health>100 ||
           m->wage_skill>100 || m->action>=HOOF_HOME_ACTIONS || m->reserved) return 0;
        for(j=0;j<i;j++) if(h->members[j].id==m->id) return 0;
        if(m->action==HOOF_HOME_SOCIAL) {
            if(m->peer==m->id || m->peer==HOOF_NONE) return 0;
            for(j=0;j<h->count;j++) if(h->members[j].id==m->peer &&
                h->members[j].action==HOOF_HOME_SOCIAL && h->members[j].peer==m->id) break;
            if(j==h->count) return 0;
        } else if(m->peer!=HOOF_NONE) return 0;
    }
    return 1;
}
static uint8_t add(uint8_t v,unsigned n)
{
    return (uint8_t)((unsigned)v+n>100u?100u:(unsigned)v+n);
}
static uint8_t sub(uint8_t v,unsigned n)
{
    return (uint8_t)(v>n?v-n:0u);
}
static int ready(const HoofHomeMember *m)
{
    return m->action==HOOF_HOME_NONE && (m->flags&HOOF_HOME_PRESENT);
}
static int capable(const HoofHomeMember *m)
{
    return ready(m) && (m->flags&HOOF_HOME_ADULT) && m->health>=35 && m->energy>=30;
}
static int priority(const HoofHomeMember *a,const HoofHomeMember *b)
{
    if(a->hunger!=b->hunger) return a->hunger<b->hunger;
    if((a->flags&HOOF_HOME_ADULT)!=(b->flags&HOOF_HOME_ADULT)) return !(a->flags&HOOF_HOME_ADULT);
    return a->id<b->id;
}
static int campaign_valid(const HoofCampaign *c)
{
    uint8_t wire[HOOF_CAMPAIGN_WIRE];
    return hoof_campaign_encode(c,wire,sizeof wire);
}
static void serve(HoofHome *h,const uint8_t *order)
{
    unsigned i;
    for(i=0;i<h->count && h->food;i++) {
        HoofHomeMember *m=&h->members[order[i]];
        if(!ready(m)||m->hunger>=45) continue;
        --h->food; m->hunger=add(m->hunger,40); m->action=HOOF_HOME_EAT;
    }
}
int hoof_home_day_plan(HoofHome *h,HoofCampaign *c,uint32_t day,unsigned project,unsigned plan)
{
    HoofHome tmp; HoofCampaign world; uint8_t order[HOOF_HOME_MAX]={0}; unsigned i,j;
    if(!valid(h)||!campaign_valid(c)||c->life.pending||h->day==UINT32_MAX||
       day!=h->day+1u||project>HOOF_PROJECTS||plan>=HOOF_HOME_PLANS) return 0;
    tmp=*h; world=*c; tmp.day=day;
    for(i=0;i<tmp.count;i++) {
        HoofHomeMember *m=&tmp.members[i];
        m->peer=HOOF_NONE;
        if(!(m->flags&HOOF_HOME_PRESENT)) m->action=HOOF_HOME_AWAY;
        else {
            m->action=HOOF_HOME_NONE; m->hunger=sub(m->hunger,12);
            m->energy=sub(m->energy,10); m->social=sub(m->social,8);
            if(!m->hunger) m->health=sub(m->health,5);
        }
        for(j=i;j && priority(m,&tmp.members[order[j-1]]);j--) order[j]=order[j-1];
        order[j]=(uint8_t)i;
    }
    if(plan==HOOF_HOME_PLAN_SUPPER||plan==HOOF_HOME_PLAN_CARE||plan==HOOF_HOME_PLAN_OUTING) {
        int active=-1,guest=-1;
        for(i=0;i<tmp.count;i++) {
            HoofHomeMember *m=&tmp.members[i];
            if(!ready(m)||!(m->flags&HOOF_HOME_ADULT)) continue;
            if(plan==HOOF_HOME_PLAN_SUPPER&&(!capable(m)||m->energy<40)) continue;
            if(plan==HOOF_HOME_PLAN_OUTING&&(!capable(m)||m->energy<45||m->hunger<35)) continue;
            if(m->id==world.life.actor) active=(int)i;
            else if(guest<0||m->id<tmp.members[guest].id) guest=(int)i;
        }
        if(active<0||guest<0||(plan!=HOOF_HOME_PLAN_OUTING&&tmp.food<2)) return 0;
        HoofHomeMember *a=&tmp.members[active],*b=&tmp.members[guest];
        if(plan!=HOOF_HOME_PLAN_OUTING) tmp.food-=2;
        if(plan==HOOF_HOME_PLAN_SUPPER||plan==HOOF_HOME_PLAN_OUTING) {
            a->action=b->action=HOOF_HOME_SOCIAL;
            a->peer=b->id; b->peer=a->id;
            if(plan==HOOF_HOME_PLAN_SUPPER) {
                a->hunger=add(a->hunger,35); b->hunger=add(b->hunger,35);
            }
            unsigned social=plan==HOOF_HOME_PLAN_OUTING?35u:25u;
            unsigned energy=plan==HOOF_HOME_PLAN_OUTING?14u:4u;
            a->social=add(a->social,social); b->social=add(b->social,social);
            a->energy=sub(a->energy,energy); b->energy=sub(b->energy,energy);
        } else {
            /* Recovery follows the ordinary daily costs, including the
             * health cost of starting the day with low fullness. The
             * meal makes rest possible even for an exhausted housemate. */
            a->action=b->action=HOOF_HOME_REST;
            a->hunger=add(a->hunger,40); b->hunger=add(b->hunger,40);
            a->energy=add(a->energy,35); b->energy=add(b->energy,35);
            a->health=add(a->health,4); b->health=add(b->health,4);
        }
    }
    if(plan==HOOF_HOME_PLAN_SOUP||plan==HOOF_HOME_PLAN_TWO_SOUPS||plan==HOOF_HOME_PLAN_STOCK) {
        HoofHomeMember *visitor=NULL,*guest=NULL;
        for(i=0;i<tmp.count;i++) {
            HoofHomeMember *m=&tmp.members[i];
            if(!ready(m)||!(m->flags&HOOF_HOME_ADULT)) continue;
            if(m->id==world.life.actor) visitor=m;
            else if(!guest||m->id<guest->id) guest=m;
        }
        if(!visitor) return 0;
        if(plan==HOOF_HOME_PLAN_STOCK) {
            /* Payment in food arrives before the remaining residents eat. */
            if(!capable(visitor)||tmp.food>HOOF_HOME_FOOD_MAX-2u) return 0;
            tmp.food+=2;
            visitor->energy=sub(visitor->energy,18);
            visitor->action=HOOF_HOME_WORK;
        } else {
            int pair=plan==HOOF_HOME_PLAN_TWO_SOUPS;
            unsigned price=pair?hoof_home_soup_price(h):5u;
            if(tmp.funds<price||(pair&&!guest)) return 0;
            tmp.funds-=price;
            for(i=0;i<(pair?2u:1u);i++) {
                HoofHomeMember *m=i?guest:visitor;
                m->hunger=add(m->hunger,50); m->energy=add(m->energy,20);
                m->health=add(m->health,8); m->action=HOOF_HOME_EAT;
                if(pair) m->social=add(m->social,15);
            }
        }
    }
    if(plan==HOOF_HOME_PLAN_PERSONAL_CARE) {
        int patient=-1;
        if(!tmp.food) return 0;
        for(i=0;i<tmp.count;i++) if(tmp.members[i].id==world.life.actor&&
            ready(&tmp.members[i])&&(tmp.members[i].flags&HOOF_HOME_ADULT)) { patient=(int)i; break; }
        if(patient<0) return 0;
        HoofHomeMember *m=&tmp.members[patient];
        --tmp.food; m->action=HOOF_HOME_REST;
        m->hunger=add(m->hunger,40); m->energy=add(m->energy,35); m->health=add(m->health,4);
    }
    if(plan==HOOF_HOME_PLAN_SHOP||plan==HOOF_HOME_PLAN_BULK_SHOP) {
        int shopper=-1;
        unsigned price=plan==HOOF_HOME_PLAN_BULK_SHOP?30u:12u;
        unsigned portions=plan==HOOF_HOME_PLAN_BULK_SHOP?6u:2u;
        /* Pay from the opening funds. The active adult reserves the trip,
         * so later meals, work and research cannot also claim that person.
         * A full pantry is a refusal, never a truncated paid purchase. */
        if(tmp.funds<price || tmp.food>HOOF_HOME_FOOD_MAX-portions) return 0;
        for(i=0;i<tmp.count;i++) if(tmp.members[i].id==world.life.actor && capable(&tmp.members[i])) {
            shopper=(int)i; break;
        }
        if(shopper<0) return 0;
        HoofHomeMember *m=&tmp.members[shopper];
        tmp.funds-=price; tmp.food=(uint16_t)(tmp.food+portions);
        m->energy=sub(m->energy,5); m->action=HOOF_HOME_SHOP;
    }
    if(plan==HOOF_HOME_PLAN_WORK_PRACTICE) {
        int learner=-1;
        if(tmp.funds<6) return 0;
        for(i=0;i<tmp.count;i++) {
            HoofHomeMember *m=&tmp.members[i];
            if(m->id==world.life.actor && capable(m) && (m->flags&HOOF_HOME_JOB) &&
               m->hunger>=45 && m->energy>=45 && m->wage_skill<100) {
                learner=(int)i; break;
            }
        }
        if(learner<0) return 0;
        HoofHomeMember *m=&tmp.members[learner];
        tmp.funds-=6; m->energy=sub(m->energy,12);
        m->wage_skill=add(m->wage_skill,10); m->action=HOOF_HOME_RESEARCH;
    }
    if(plan==HOOF_HOME_PLAN_SHIFT||plan==HOOF_HOME_PLAN_LEARN||
       (plan>=HOOF_HOME_PLAN_CATALOG&&plan<=HOOF_HOME_PLAN_LEAD)) {
        int active=-1,tutor=-1;
        for(i=0;i<tmp.count;i++) {
            HoofHomeMember *m=&tmp.members[i];
            if(!capable(m)||!(m->flags&HOOF_HOME_JOB)||m->hunger<45||m->energy<45) continue;
            if(m->id==world.life.actor) active=(int)i;
            else if(m->wage_skill>=40 && (tutor<0||m->wage_skill>tmp.members[tutor].wage_skill||
                    (m->wage_skill==tmp.members[tutor].wage_skill&&m->id<tmp.members[tutor].id))) tutor=(int)i;
        }
        if(active<0) return 0;
        HoofHomeMember *m=&tmp.members[active];
        if(plan>=HOOF_HOME_PLAN_CATALOG) {
            const HoofLabJob *job=&hoof_lab_jobs[plan-HOOF_HOME_PLAN_CATALOG];
            if(m->wage_skill<job->minimum||m->energy<job->energy||
               job->wage>HOOF_HOME_FUNDS_MAX-tmp.funds) return 0;
            tmp.funds+=job->wage;
            m->energy=sub(m->energy,job->effort);
            m->action=HOOF_HOME_WORK;
            /* Residents can still take a lighter job after a promotion. */
            if(m->wage_skill<job->ceiling) {
                m->wage_skill=add(m->wage_skill,5);
                if(m->wage_skill>job->ceiling) m->wage_skill=job->ceiling;
            }
        } else if(plan==HOOF_HOME_PLAN_SHIFT) {
            unsigned wage=8u+m->wage_skill/20u;
            if(wage>HOOF_HOME_FUNDS_MAX-tmp.funds) return 0;
            tmp.funds+=wage; m->energy=sub(m->energy,18); m->action=HOOF_HOME_WORK;
        } else {
            if(tutor<0||tmp.members[tutor].wage_skill<=m->wage_skill) return 0;
            HoofHomeMember *p=&tmp.members[tutor];
            unsigned gain=p->wage_skill-m->wage_skill;
            m->wage_skill=add(m->wage_skill,gain<10?gain:10);
            m->action=p->action=HOOF_HOME_RESEARCH;
            m->energy=sub(m->energy,12); p->energy=sub(p->energy,12);
            m->social=add(m->social,12); p->social=add(p->social,12);
        }
    }
    /* Feed those with the greatest hunger first. Dependents win equal-need
     * ties. One affordable shopping activity can provide two more servings. */
    serve(&tmp,order);
    if(plan!=HOOF_HOME_PLAN_SHOP && plan!=HOOF_HOME_PLAN_BULK_SHOP && !tmp.food && tmp.funds>=12) {
        int hungry=0,shopper=-1;
        for(i=0;i<tmp.count;i++) if(ready(&tmp.members[i])&&tmp.members[i].hunger<45) hungry=1;
        if(hungry) for(i=0;i<tmp.count;i++) {
            HoofHomeMember *m=&tmp.members[order[i]];
            if(!capable(m)) continue;
            /* Prefer the existing well-fed shopper. If everyone is hungry,
             * a capable adult can still restock, using the same need order. */
            if(shopper<0) shopper=order[i];
            if(m->hunger>=45) { shopper=order[i]; break; }
        }
        if(shopper>=0) {
            HoofHomeMember *m=&tmp.members[shopper];
            tmp.funds-=12; tmp.food=2; m->energy=sub(m->energy,5); m->action=HOOF_HOME_SHOP;
            serve(&tmp,order);
        }
    }
    for(i=0;i<tmp.count;i++) {
        HoofHomeMember *m=&tmp.members[order[i]];
        if(ready(m)&&(m->energy<40||m->health<35)) {
            m->energy=add(m->energy,35); if(m->hunger>=25) m->health=add(m->health,4);
            m->action=HOOF_HOME_REST;
        }
    }
    /* Research uses the active person's actual current skills and the
     * campaign's real institutional stock, not an invented menu reward. */
    if(project<HOOF_PROJECTS && world.serial!=UINT32_MAX) for(i=0;i<tmp.count;i++) {
        HoofHomeMember *m=&tmp.members[order[i]];
        if(m->id!=world.life.actor||!capable(m)||m->hunger<45||m->energy<45) continue;
        if(hoof_campaign_work(&world,world.serial+1u,m->id,project,
            5u+world.skills.skills[HOOF_RESEARCH]/10u,1)!=HOOF_WORK_REJECTED) {
            m->energy=sub(m->energy,12); m->action=HOOF_HOME_RESEARCH;
        }
        break;
    }
    for(i=0;i<tmp.count;i++) {
        HoofHomeMember *m=&tmp.members[order[i]];
        if(!ready(m)||m->social>=50||m->hunger<35||m->energy<30||m->health<35) continue;
        for(j=i+1;j<tmp.count;j++) {
            HoofHomeMember *p=&tmp.members[order[j]];
            if(!ready(p)||p->social>=50||p->hunger<35||p->energy<30||p->health<35) continue;
            m->action=p->action=HOOF_HOME_SOCIAL; m->peer=p->id; p->peer=m->id;
            m->social=add(m->social,25); p->social=add(p->social,25);
            m->energy=sub(m->energy,4); p->energy=sub(p->energy,4); break;
        }
    }
    for(i=0;i<tmp.count;i++) {
        HoofHomeMember *m=&tmp.members[order[i]];
        unsigned wage=8u+m->wage_skill/20u;
        if(!ready(m)) continue;
        if(capable(m)&&(m->flags&HOOF_HOME_JOB)&&m->hunger>=10&&wage<=HOOF_HOME_FUNDS_MAX-tmp.funds) {
            tmp.funds+=wage; m->energy=sub(m->energy,18); m->action=HOOF_HOME_WORK;
        } else m->action=m->hunger<45?HOOF_HOME_WAIT_FOOD:HOOF_HOME_IDLE;
    }
    *h=tmp; *c=world; return 1;
}
int hoof_home_day(HoofHome *h,HoofCampaign *c,uint32_t day,unsigned project)
{
    return hoof_home_day_plan(h,c,day,project,HOOF_HOME_PLAN_ROUTINE);
}
int hoof_home_supply(HoofHome *h,HoofCampaign *c,uint32_t event,unsigned amount,int authorized)
{
    HoofCampaign world; unsigned i;
    if(!authorized||!valid(h)||!campaign_valid(c)||!amount||amount>h->materials||c->life.pending) return 0;
    for(i=0;i<h->count;i++) {
        const HoofHomeMember *m=&h->members[i];
        if(m->id==c->life.actor&&(m->flags&HOOF_HOME_PRESENT)&&(m->flags&HOOF_HOME_ADULT)&&m->health>=35) break;
    }
    if(i==h->count) return 0;
    world=*c;
    if(!hoof_campaign_supply(&world,event,world.life.actor,amount,1)) return 0;
    h->materials=(uint16_t)(h->materials-amount); *c=world; return 1;
}
static void put16(uint8_t *p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static uint16_t get16(const uint8_t *p){return (uint16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));}
static void put32(uint8_t *p,uint32_t v){unsigned i;for(i=0;i<4;i++)p[i]=(uint8_t)(v>>(8u*i));}
static uint32_t get32(const uint8_t *p){unsigned i;uint32_t v=0;for(i=0;i<4;i++)v|=(uint32_t)p[i]<<(8u*i);return v;}
static uint32_t crc(const uint8_t *p,size_t n)
{
    uint32_t v=UINT32_MAX; unsigned i;
    while(n--){v^=*p++;for(i=0;i<8;i++)v=(v>>1)^((v&1u)?UINT32_C(0xedb88320):0);}
    return ~v;
}
int hoof_home_encode(const HoofHome *h,const HoofCampaign *c,uint8_t *out,size_t n)
{
    uint8_t wire[HOOF_HOME_WIRE]={0}; unsigned i;
    if(!out||n!=sizeof wire||!valid(h)||!hoof_campaign_encode(c,wire+4,HOOF_CAMPAIGN_WIRE)) return 0;
    memcpy(wire,"HFH1",4); put32(wire+72,h->day); put32(wire+76,h->funds);
    put16(wire+80,h->food); put16(wire+82,h->materials); wire[84]=h->count;
    for(i=0;i<h->count;i++) {
        const HoofHomeMember *m=&h->members[i]; uint8_t *p=wire+88+16*i;
        put32(p,m->id); put32(p+4,m->peer); p[8]=m->flags; p[9]=m->hunger;
        p[10]=m->energy; p[11]=m->social; p[12]=m->health; p[13]=m->action; p[14]=m->wage_skill;
    }
    put32(wire+248,crc(wire,248)); memcpy(out,wire,sizeof wire); return 1;
}
int hoof_home_decode(HoofHome *h,HoofCampaign *c,const uint8_t *in,size_t n)
{
    HoofHome tmp={0}; HoofCampaign world={0}; unsigned i,j;
    if(!h||!c||!in||n!=HOOF_HOME_WIRE||memcmp(in,"HFH1",4)||get32(in+248)!=crc(in,248)||
       in[85]||in[86]||in[87]||in[84]>HOOF_HOME_MAX||!hoof_campaign_decode(&world,in+4,HOOF_CAMPAIGN_WIRE)) return 0;
    tmp.day=get32(in+72); tmp.funds=get32(in+76); tmp.food=get16(in+80);
    tmp.materials=get16(in+82); tmp.count=in[84];
    for(i=0;i<HOOF_HOME_MAX;i++) {
        const uint8_t *p=in+88+16*i; HoofHomeMember *m=&tmp.members[i];
        if(i>=tmp.count){for(j=0;j<16;j++)if(p[j])return 0;continue;}
        m->id=get32(p); m->peer=get32(p+4); m->flags=p[8]; m->hunger=p[9]; m->energy=p[10];
        m->social=p[11]; m->health=p[12]; m->action=p[13]; m->wage_skill=p[14]; m->reserved=p[15];
    }
    if(!valid(&tmp))return 0;
    *h=tmp; *c=world; return 1;
}

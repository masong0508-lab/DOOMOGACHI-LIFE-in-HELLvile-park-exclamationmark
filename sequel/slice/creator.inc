/* The character workshop edits a copy. Only Wear rebuilds the field poses.
 * Keep the painter scratch out of the GBA stack and redraw on pose changes. */
enum OptionKind { PART, SLIDER, SKIN, DYE, CHEEKS, DETAIL, VOICE, TEXT };
static const struct { const char *label; uint8_t kind; } options[] = {
#define P(id,limit,label,kind) {label,kind},
#include "profile_fields.inc"
#undef P
};
enum { NAME_FIELD=HOOF_PROFILE_FIELDS, BLUSH_BIT, SPARKLE_BIT=BLUSH_BIT+7 };
#define ROW(x) HP_##x
static const struct Group { const char *title; unsigned count; uint8_t row[8]; } groups[]={
    {"Identity",6,{NAME_FIELD,ROW(surname),ROW(pronoun),ROW(month),ROW(day),ROW(species)}},
    {"Body",6,{ROW(body),ROW(height),ROW(build),ROW(skin),ROW(head_shape),ROW(head_size)}},
    {"Eyes",8,{ROW(eye_style),ROW(eye_color),ROW(eye_count),ROW(eye_size),ROW(eye_spacing),ROW(eye_height),ROW(eye_tilt),ROW(pupil)}},
    {"Expression",7,{ROW(brow_style),ROW(brow_height),ROW(nose_style),ROW(nose_size),ROW(mouth_style),ROW(mouth_size),ROW(fangs)}},
    {"Eye detail",6,{ROW(sclera),ROW(lashes),ROW(lid),ROW(liner),ROW(bags),ROW(glasses)}},
    {"Hair",5,{ROW(hair_style),ROW(hair_color),ROW(hair_highlight),ROW(facial_hair),ROW(hood)}},
    {"Cheek layers",8,{BLUSH_BIT,BLUSH_BIT+1,BLUSH_BIT+2,BLUSH_BIT+3,BLUSH_BIT+4,BLUSH_BIT+5,BLUSH_BIT+6,SPARKLE_BIT}},
    {"Face paint",6,{ROW(marking),ROW(marking_color),ROW(blush),ROW(freckles),ROW(mole),ROW(scar)}},
    {"Silhouette",7,{ROW(ears),ROW(fold),ROW(horns),ROW(horn_color),ROW(horn_size),ROW(tail),ROW(wings)}},
    {"Coat and aura",5,{ROW(fur),ROW(fur_color),ROW(halo),ROW(aura),ROW(trail)}},
    {"Layers",6,{ROW(top),ROW(top_color),ROW(pattern),ROW(pattern_color),ROW(outer),ROW(legwear)}},
    {"Streetwear",6,{ROW(bottom),ROW(bottom_color),ROW(shoes),ROW(shoes_color),ROW(hat),ROW(hat_color)}},
    {"Accessories",4,{ROW(accessory),ROW(accessory_color),ROW(glasses),ROW(favorite)}},
    {"Voice booth",5,{ROW(pitch),ROW(speed),ROW(timbre),ROW(lilt),ROW(volume)}},
    {"Personality",5,{ROW(movement),ROW(speech),ROW(expression),ROW(attitude),ROW(quirk)}},
    {"Favorites",6,{ROW(food),ROW(hobby),ROW(music),ROW(favorite),ROW(fear),ROW(motto)}}
};
#undef ROW
enum { GROUPS=sizeof groups/sizeof groups[0], EDIT_ROWS, EDIT_TOOLS, EDIT_NAME, EDIT_CARD, EDIT_GALLERY };
static const char *const tools[]={"Edit name","Shuffle page","Shuffle look","Undo tool","Reset look","Player card"};
static const char keyboard[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789- ";
static struct {
    HoofProfile draft,undo;
    unsigned tab,row,view,mode,tool,key,tick,repeat,sound,last_pose;
    uint32_t rng;
    enum Page back;
    int dirty;
    char typing[HOOF_NAME+1];
    uint8_t pixels[FIGURE_W*FIGURE_H];
    DoomoImage image;
#ifdef DOOMO_PLATFORM_GBA
    unsigned pending,building_view,building_pose,shown_view;
    uint8_t scratch[FIGURE_W*FIGURE_H];
#endif
} maker;

static void draft_default(void)
{
    unsigned id=actor();
    HoofProfile *p=&maker.draft;
    DoomoLook l=resident_look(id,game.wardrobe[id]);
    memset(p->v,0,sizeof p->v);
    profile_store_look(p,&l);
    p->v[HP_pitch]=16; p->v[HP_speed]=31; p->v[HP_volume]=15;
    p->v[HP_timbre]=(uint8_t)id;
    for (int i=HP_movement;i<=HP_quirk;++i) p->v[i]=8;
    p->v[HP_favorite]=l.top_color;
}

static void open_creator(enum Page back)
{
#ifdef DOOMO_PLATFORM_GBA
    maker.pending=0;
    maker.image=(DoomoImage){0};
#endif
    maker.back=back;
    maker.draft=game.profile[actor()];
    if (!maker.draft.name[0]) {
        memcpy(maker.draft.name,actor() ? "Jules" : "Riley",6);
        draft_default();
    }
    maker.undo=maker.draft;
    maker.mode=EDIT_ROWS;
    maker.tick=maker.tab=maker.row=maker.view=maker.repeat=maker.sound=maker.tool=0;
    maker.rng=game.world.campaign.serial+actor()+1709;
    maker.dirty=1;
    page=CREATOR;
    notice_ticks=0;
    hoof_platform_log("Hoof: character workshop");
}

static unsigned field_limit(unsigned field)
{
    if (field==HP_day) return hoof_month_days(maker.draft.v[HP_month]);
    return field>=BLUSH_BIT ? 2 : hoof_options(field);
}

static unsigned field_value(unsigned field)
{
    if (field==NAME_FIELD) return 0;
    if (field>=BLUSH_BIT) return (maker.draft.v[HP_cheeks]>>(field-BLUSH_BIT))&1u;
    return maker.draft.v[field];
}

/* Choose a coherent starting silhouette on a species change. All of
 * these parts remain editable, including cross-species combinations. */
static void species_shape(uint8_t *v,unsigned species)
{
    static const uint8_t ears[SPECIES_COUNT]={
        EARS_NORMAL,EARS_POINTY,EARS_NORMAL,EARS_POINTY,EARS_NONE,EARS_NONE,EARS_DOG,EARS_NONE,
        EARS_BAT,EARS_NONE,EARS_BEAR,EARS_NONE,EARS_NONE,EARS_POINTY,EARS_FIN,EARS_BUNNY,
        EARS_CAT,EARS_FOX,EARS_BEAR,EARS_FLOPPY_PUP,EARS_MOUSE,EARS_SHEEP,EARS_RACCOON,
        EARS_OWL_TUFTS,EARS_NONE,EARS_BEAR
    };
    static const uint8_t tails[SPECIES_COUNT]={
        TAIL_NONE,TAIL_DEVIL,TAIL_NONE,TAIL_NONE,TAIL_SKELETAL,TAIL_NONE,TAIL_FLAME,TAIL_NONE,
        TAIL_DEVIL,TAIL_NONE,TAIL_BEAR_NUB,TAIL_NONE,TAIL_NONE,TAIL_NONE,TAIL_NONE,TAIL_BUNNY,
        TAIL_CAT,TAIL_FOX,TAIL_BEAR_NUB,TAIL_PUP_WAGGY,TAIL_MOUSE,TAIL_SHEEP_PUFF,TAIL_RACCOON_RINGED,
        TAIL_FEATHER_FAN,TAIL_FEATHER_FAN,TAIL_BEAR_NUB
    };
    v[HP_ears]=ears[species];
    v[HP_tail]=tails[species];
    v[HP_skin]=doomo_species_info[species].default_skin;
}

static void draft_value(HoofProfile *p,unsigned field,unsigned value)
{
    uint8_t *v=p->v;
    if (field==HP_trail && !hoof_trail_available(p,value)) return;
    if (field>=BLUSH_BIT) {
        unsigned bit=1u<<(field-BLUSH_BIT);
        v[HP_cheeks]=(uint8_t)((v[HP_cheeks]&~bit)|(value ? bit : 0));
    } else v[field]=(uint8_t)value;
    if (field==HP_species) species_shape(v,value);
    if (field==HP_month && v[HP_day]>=hoof_month_days(value)) v[HP_day]=(uint8_t)(hoof_month_days(value)-1u);
}

static void field_update(unsigned field,unsigned value)
{
    draft_value(&maker.draft,field,value);
    if ((field>=HP_pitch && field<=HP_volume) || field==HP_speech || field==HP_quirk) maker.sound=25;
    maker.dirty=1;
}

static void typing_open(void)
{
    memcpy(maker.typing,maker.draft.name,sizeof maker.typing);
    maker.key=0;
    maker.mode=EDIT_NAME;
}

static void type_name(uint32_t pressed)
{
    unsigned n=(unsigned)strlen(maker.typing);
    if (pressed&BTN_B) maker.mode=EDIT_ROWS;
    else if ((pressed&BTN_START) && n) {
        memcpy(maker.draft.name,maker.typing,sizeof maker.typing);
        maker.mode=EDIT_ROWS;
    } else if ((pressed&BTN_L) && n) maker.typing[n-1]=0;
    else if (pressed&BTN_R) memset(maker.typing,0,sizeof maker.typing);
    else if ((pressed&BTN_A) && n<HOOF_NAME && (n || keyboard[maker.key]!=' '))
        maker.typing[n]=keyboard[maker.key];
    else if (pressed&BTN_UP) maker.key=(maker.key+48)%64;
    else if (pressed&BTN_DOWN) maker.key=(maker.key+16)%64;
    else if (pressed&BTN_LEFT) maker.key=(maker.key+63)%64;
    else if (pressed&BTN_RIGHT) maker.key=(maker.key+1)%64;
}

static void creator_tool(void)
{
    if (!maker.tool) { typing_open(); return; }
    if (maker.tool==5) { maker.mode=EDIT_CARD; return; }
    HoofProfile old=maker.draft;
    if (maker.tool==3) maker.draft=maker.undo;
    else if (maker.tool==4) draft_default();
    else {
        maker.rng+=maker.tick;
        const struct Group *g=&groups[maker.tab];
        unsigned count=maker.tool==1 ? g->count : HP_pitch;
        for (unsigned i=0;i<count;++i) {
            unsigned field=maker.tool==1 ? g->row[i] : i;
            if (field==NAME_FIELD || field_limit(field)<2) continue;
            maker.rng=maker.rng*1664525u+1013904223u;
            field_update(field,(maker.rng>>12)%field_limit(field));
        }
    }
    maker.undo=old;
    maker.mode=EDIT_ROWS;
    maker.dirty=1;
}

#ifdef DOOMO_PLATFORM_GBA
/* Two refreshes are 561792 cycles. Leave room for the last layer, the
 * thumbnail copy and presentation. Only completed images receive a UID. */
enum { PREVIEW_BUDGET=418000, BUILD_MAIN=1, BUILD_TILE=2 };

static int preview_ready(void)
{
    extern uint32_t gba_work_now(void);
    while (gba_work_now()<PREVIEW_BUDGET)
        if (portrait_preview_step()) return 1;
    return 0;
}
#endif
#include "gallery.inc"

static void creator_input(uint32_t pressed,uint32_t held)
{
    const struct Group *g=&groups[maker.tab];
    unsigned field=g->row[maker.row];
    ++maker.tick;
    uint32_t arrows=held&(BTN_UP|BTN_DOWN|BTN_LEFT|BTN_RIGHT);
    if (!arrows || (arrows&pressed)) maker.repeat=0;
    else if (++maker.repeat>=14 && !(maker.repeat%3)) pressed|=arrows;
    if (maker.mode==EDIT_GALLERY) gallery_input(field,pressed);
    else if (maker.mode==EDIT_NAME) type_name(pressed);
    else if (maker.mode==EDIT_CARD) {
        if (pressed&(BTN_A|BTN_B|BTN_START)) maker.mode=EDIT_ROWS;
    } else if (maker.mode==EDIT_TOOLS) {
        if (pressed&BTN_START) gallery_open(field);
        else if (pressed&BTN_B) maker.mode=EDIT_ROWS;
        else if (pressed&BTN_UP) maker.tool=(maker.tool+5)%6;
        else if (pressed&BTN_DOWN) maker.tool=(maker.tool+1)%6;
        else if (pressed&BTN_A) creator_tool();
    } else if (pressed&(BTN_A|BTN_B)) {
        plat_tone(0,0,0,0);
        page=maker.back;
        if (pressed&BTN_A) {
            game.profile[actor()]=maker.draft;
            prepare_resident((int)actor(),game.wardrobe[actor()]);
            page=maker.back==TITLE ? FIELD : NOTEBOOK;
            hoof_platform_logf("Hoof: character applied %s",maker.draft.name);
            tell("New look. START saves your walk.");
        }
        return;
    } else if (pressed&BTN_START) { maker.mode=EDIT_TOOLS; maker.tool=0; }
    else if (pressed&HOOF_VIEW_BUTTON) { maker.view=(maker.view+1)%4; maker.dirty=1; }
    else if (pressed&(BTN_L|BTN_R)) {
        maker.tab=(maker.tab+(pressed&BTN_L ? GROUPS-1 : 1))%GROUPS;
        maker.row=0;
        maker.dirty=1;
    } else if (pressed&BTN_UP) maker.row=(maker.row+g->count-1)%g->count;
    else if (pressed&BTN_DOWN) maker.row=(maker.row+1)%g->count;
    else if (pressed&(BTN_LEFT|BTN_RIGHT)) {
        if (field==NAME_FIELD) typing_open();
        else {
            unsigned n=field_limit(field);
            unsigned next=field_value(field);
            do { next=(next+(pressed&BTN_LEFT ? n-1 : 1))%n; }
            while (field==HP_trail && !hoof_trail_available(&maker.draft,next));
            field_update(field,next);
        }
    }
    if (maker.sound) {
        unsigned t=25-maker.sound;
        HoofProfile voice=maker.draft;
        if (maker.mode==EDIT_GALLERY && field>=HP_pitch && field<=HP_volume)
            voice.v[field]=(uint8_t)gallery.cursor;
        HoofTone tone=hoof_voice(&voice,(HoofTone){t<12 ? 330 : 494,10,0},t%12);
        if (!--maker.sound) tone=(HoofTone){0};
        plat_tone(0,tone.hz,tone.vol,tone.wave);
    }
}

static const char *field_name(unsigned field)
{
    if (field==NAME_FIELD) return "Given name";
    if (field>=BLUSH_BIT) return doomo_cheek_names[field-BLUSH_BIT];
    return options[field].label;
}

static const char *field_text(unsigned f,unsigned v)
{
    static const char *const timbre[]={"Round","Reed","Soft","Bright"};
    if (f==NAME_FIELD) return maker.draft.name;
    if (f>=BLUSH_BIT) return v ? "On" : "Off";
    if (f==HP_trail) {
        static const char *const trails[]={"Auto","Off","Ribbon","Fireflies","Comet"};
        return trails[v];
    }
    if (f==HP_timbre) return timbre[v];
    if (f==HP_month) return doomo_month_names[v];
    if (f==HP_surname) return v ? doomo_last_names[v-1] : "None";
    if (f==HP_pronoun) return doomo_pronoun_names[v];
    if (f==HP_food) return doomo_food_names[v];
    if (f==HP_hobby) return doomo_hobby_names[v];
    if (f==HP_music) return doomo_music_names[v];
    if (f==HP_fear) return doomo_fear_names[v];
    if (f==HP_motto) return doomo_catchphrases[v];
    if (options[f].kind==DYE) return v==32 ? "None" : doomo_paint_names[v];
    if (f==HP_skin) return v<8 ? doomo_skin_names[v] : doomo_paint_names[v-8];
    if (options[f].kind==PART) return part_name_of(f ? f-1 : PL_SPECIES,v);
    if (options[f].kind==DETAIL) {
        static const uint8_t lists[]={GF_PUPIL,GF_SCLERA,GF_BLUSH_STYLE,GF_GLASSES,GF_EAR_FOLD,
            PL_DEEP0+DF_HOOD_HEAD,PL_DEEP0+DF_LASH,PL_DEEP0+DF_LID,PL_DEEP0+DF_LINER,
            PL_DEEP0+DF_BAGS,PL_DEEP0+DF_FRECKLE,PL_DEEP0+DF_MOLE,PL_DEEP0+DF_SCAR2,
            0,0,0,GF_FUR_PATTERN,0,GF_OUTER,GF_LEGWEAR};
        return part_name_of(lists[f-HP_pupil],v);
    }
    return "";
}

static void clipped(int x,int y,const char *s,unsigned n,uint8_t color)
{
    char buf[38];
    unsigned k=0;
    while (s[k] && k<n && k<sizeof(buf)-1) { buf[k]=s[k]; ++k; }
    buf[k]=0;
    plat_text(x,y,buf,color);
}

static void refresh_preview(void)
{
    static const int dirs[]={0,1,3,2};
    unsigned view=maker.view;
    unsigned pose=view>=2 ? maker.tick/8%16 : maker.tick/32%2;
    int refresh=maker.dirty || pose!=maker.last_pose;
#ifdef DOOMO_PLATFORM_GBA
    /* Complete a pose even during key repeat. A subsequent edit stays dirty
     * and queues the latest draft, without an ever-growing backlog. */
    if (maker.pending && maker.building_view!=view) maker.pending=0;
    if (!maker.pending && refresh) {
#else
    if (refresh) {
#endif
        DoomoLook l;
        DoomoDeep d;
        profile_look(&maker.draft,&l,&d);
        int expr=pose ? EXPR_NEUTRAL : maker.draft.v[HP_expression]>6 ? EXPR_HAPPY : EXPR_SLEEPY;
        int anim=(int)(maker.tick&255);
        maker.dirty=0;
#ifdef DOOMO_PLATFORM_GBA
        maker.pending=BUILD_MAIN;
        maker.building_view=view;
        maker.building_pose=pose;
        portrait_preview_begin(&l,&d,view==0 ? PREVIEW_FIGURE : view==1 ? PREVIEW_FACE : PREVIEW_BODY,
                               expr,anim,dirs[pose/4],pose%4,maker.scratch);
    }
    if (!maker.pending || !preview_ready()) return;
    maker.pending=0;
    maker.shown_view=view;
    pose=maker.building_pose;
#else
        if (view==0) figure_render_deep(&l,&d,RES_ALIVE,expr,anim,maker.pixels);
        else if (view==1) portrait_render_deep(&l,&d,RES_ALIVE,expr,anim,maker.pixels);
        else bodyspr_render_deep(&l,&d,RES_ALIVE,dirs[pose/4],pose%4,maker.pixels);
    } else return;
#endif
    int w=view==0 ? FIGURE_W : view==1 ? PORTRAIT_W : BODYSPR_W;
    int h=view==0 ? FIGURE_H : view==1 ? PORTRAIT_H : BODYSPR_H;
#ifdef DOOMO_PLATFORM_GBA
    memcpy(maker.pixels,maker.scratch,w*h);
#endif
    maker.image=(DoomoImage){w,h,maker.pixels,doomo_image_new_uid()};
    maker.last_pose=pose;
}

static void creator_preview(void)
{
#ifdef DOOMO_PLATFORM_GBA
    unsigned view=maker.image.pix ? maker.shown_view : maker.view;
#else
    refresh_preview();
    unsigned view=maker.view;
#endif
    uint8_t favorite=maker.draft.v[HP_favorite];
    plat_rect(4,21,98,112,view==3 ? PAL_RAMP(RAMP_SKY,2) : PAL_RAMP(RAMP_SKY,5));
    plat_rect(4,95,98,38,view==3 ? TEAL : MINT);
    for (int i=0;i<6;++i) {
        int x=4+i*17;
        plat_rect(x,76-(i*7)%23,12,24+(i*7)%23,view==3 ? INK : PAL_RAMP(RAMP_SKY,4));
        plat_rect(x+3,81,5,4,view==3 ? GOLD : PAPER);
    }
    plat_rect(15,115,76,7,TEAL);
    plat_rect(22,119,62,5,PAL_PAINT(favorite,0));
#ifdef DOOMO_PLATFORM_GBA
    if (maker.pending || maker.dirty) plat_text(76,25,"...",TEAL);
    if (!maker.image.pix) {
        plat_image(29,48,&bodies[actor()*16],3,0,0);
        return;
    }
#endif
    const DoomoImage *im=view==3 ? hoof_park_evening_pose(&maker.image) : &maker.image;
    int scale=view==1 ? 2 : view==0 ? 1 : 4;
    plat_image(53-im->w*scale/2,view==1 ? 21 : 120-im->h*scale,im,scale,0,0);
}

static void draw_creator(void)
{
    const struct Group *g=&groups[maker.tab];
    unsigned f=g->row[maker.row], v=field_value(f);
    if (maker.mode==EDIT_GALLERY) { draw_gallery(f); return; }
    plat_clear(INK);
    plat_text(6,6,"CREATOR",MINT);
    plat_text(61,6,maker.draft.name,PAPER);
    if (maker.mode==EDIT_NAME) {
        plat_text(155,6,"NAME",GOLD);
        plat_rect(8,24,224,21,PAPER);
        plat_text(17,31,maker.typing,INK);
        plat_text(143,31,HOOF_R_KEY " Clear",TEAL);
        for (unsigned k=0;k<64;++k) {
            int x=9+14*(int)(k%16),y=51+19*(int)(k/16);
            char letter[2]={keyboard[k]==' ' ? '_' : keyboard[k],0};
            plat_rect(x,y,12,16,k==maker.key ? GOLD : TEAL);
            plat_text(x+3,y+4,letter,k==maker.key ? INK : PAPER);
        }
        plat_text(9,132,HOOF_A_KEY " Type  " HOOF_L_KEY " Erase  START Keep",MINT);
        plat_text(9,146,HOOF_B_KEY " Cancel    11 letters",PAPER);
        return;
    }
    creator_preview();
    plat_rect(106,21,130,112,PAPER);
    if (maker.mode==EDIT_CARD) {
        plat_text(158,6,"PLAYER CARD",GOLD);
        const unsigned details[]={HP_surname,HP_species,HP_pronoun,HP_food,HP_hobby,HP_music,HP_fear};
        for (unsigned i=0;i<7;++i) {
            unsigned key=details[i];
            clipped(110,26+14*(int)i,field_name(key),7,TEAL);
            clipped(156,26+14*(int)i,field_text(key,maker.draft.v[key]),13,INK);
        }
        clipped(8,140,field_text(HP_motto,maker.draft.v[HP_motto]),37,GOLD);
        return;
    }
    if (maker.mode==EDIT_TOOLS) {
        plat_text(158,6,"TOOLS",GOLD);
        for (unsigned i=0;i<6;++i) {
            int y=27+(int)i*17;
            if (i==maker.tool) plat_rect(108,y-3,126,15,TEAL);
            plat_text(115,y,tools[i],i==maker.tool ? PAPER : INK);
        }
        plat_text(7,141,HOOF_A_KEY " Choose   " HOOF_B_KEY " Back   START Gallery",MINT);
        return;
    }
    plat_text(139,6,g->title,GOLD);
    number(222,6,maker.tab+1,MINT);
    for (unsigned i=0;i<g->count;++i) {
        int y=25+11*(int)i;
        unsigned k=g->row[i], value=field_value(k);
        if (i==maker.row) plat_rect(108,y-1,126,10,TEAL);
        uint8_t col=i==maker.row ? PAPER : INK;
        clipped(110,y,field_name(k),12,col);
        const char *str=field_text(k,value);
        if (*str) clipped(186,y,str,8,col);
        else number(193,y,value+1,col);
    }
    plat_rect(106,112,130,21,TEAL);
    const char *label=field_text(f,v);
    if (*label) clipped(110,114,label,20,PAPER);
    else number(110,114,v+1,PAPER);
    if (f!=NAME_FIELD) {
        plat_rect(110,125,122,4,INK);
        plat_rect(110,125,(int)(122*(v+1)/field_limit(f)),4,GOLD);
        if (f<HOOF_PROFILE_FIELDS && options[f].kind==DYE && v<32)
            plat_rect(217,114,14,8,PAL_PAINT(v,1));
    }
    plat_text(6,137,HOOF_LINE_KEYS " Page   " HOOF_VIEW_KEY " View   START Tools",MINT);
    plat_text(6,149,"<> Edit " HOOF_A_KEY " Apply " HOOF_B_KEY " Back  2xSTART Grid",PAPER);
}

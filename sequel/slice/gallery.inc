/* Compare a page of real alternatives on the current player. A full page
 * of rendered heads costs 21 KiB. Populate one cell per draw so the GBA
 * keeps accepting input while the remaining poses are being painted. */
enum { TILE_COUNT=8, CLOSE_UP, OUTFIT, REAR };
static struct {
    unsigned cursor,view,valid;
    uint8_t pixels[TILE_COUNT][PORTRAIT_W*PORTRAIT_H];
    DoomoImage image[TILE_COUNT];
} gallery;

static void gallery_clear(void)
{
    gallery.valid=0;
#ifdef DOOMO_PLATFORM_GBA
    maker.pending=0;
    maker.dirty=1;
#endif
}

static void gallery_open(unsigned field)
{
    if (field==NAME_FIELD) { typing_open(); return; }
    gallery.cursor=field_value(field);
    gallery_clear();
    gallery.view=(field==HP_species || (field>=HP_body && field<HP_skin) ||
                  field==HP_tail || field==HP_wings ||
                  (field>=HP_top && field<HP_hat) || (field>=HP_aura && field<HP_pupil) ||
                  field==HP_outer || field==HP_legwear) ? OUTFIT : CLOSE_UP;
    maker.mode=EDIT_GALLERY;
}

static int gallery_available(unsigned field,unsigned value)
{
    return value<field_limit(field) && (field!=HP_trail || hoof_trail_available(&maker.draft,value));
}

static void gallery_input(unsigned field,uint32_t pressed)
{
    unsigned n=field_limit(field);
    int step=0;
    if (pressed&BTN_B) {
        gallery_clear();
        maker.mode=EDIT_ROWS;
    } else if (pressed&BTN_A) {
        maker.undo=maker.draft;
        field_update(field,gallery.cursor);
        gallery_clear();
        maker.mode=EDIT_ROWS;
    } else if ((pressed&HOOF_VIEW_BUTTON) && field<HP_pitch) {
        gallery.view=gallery.view==REAR ? CLOSE_UP : gallery.view+1;
        gallery_clear();
    } else if (pressed&BTN_LEFT) step=-1;
    else if (pressed&BTN_RIGHT) step=1;
    else if (pressed&BTN_UP) step=-4;
    else if (pressed&BTN_DOWN) step=4;
    else if (pressed&BTN_R) step=TILE_COUNT;
    else if (pressed&BTN_L) step=-TILE_COUNT;
    if (step) {
        unsigned was=gallery.cursor, next;
        if (step==TILE_COUNT || step==-TILE_COUNT) {
            int pages=(int)(n+TILE_COUNT-1)/TILE_COUNT;
            int page=((int)was/TILE_COUNT+pages+step/TILE_COUNT)%pages;
            next=(unsigned)(page*TILE_COUNT)+was%TILE_COUNT;
            if (next>=n) next=n-1;
        } else next=(unsigned)(((int)was+step%(int)n+(int)n)%(int)n);
        while (!gallery_available(field,next)) next=(next+(step<0 ? n-1 : 1))%n;
        if (next/TILE_COUNT!=was/TILE_COUNT) gallery_clear();
        gallery.cursor=next;
        if (field>=HP_pitch && field<=HP_volume) maker.sound=25;
    }
}

/* A tile is invisible until its final band has finished. Continue that
 * tile if the cursor moves within the page, then prioritize the selection. */
static void gallery_paint(unsigned field,unsigned value)
{
#ifdef DOOMO_PLATFORM_GBA
    if (maker.pending) value=maker.pending-BUILD_TILE;
    uint8_t *figure=maker.scratch;
#else
    uint8_t *figure=maker.pixels;
#endif
    unsigned cell=value%TILE_COUNT;
    uint8_t *out=gallery.pixels[cell];
#ifdef DOOMO_PLATFORM_GBA
    if (!maker.pending)
#endif
    {
        HoofProfile preview=maker.draft;
        draft_value(&preview,field,value);
        DoomoLook look;
        DoomoDeep deep;
        profile_look(&preview,&look,&deep);
#ifdef DOOMO_PLATFORM_GBA
        maker.pending=BUILD_TILE+value;
        portrait_preview_begin(&look,&deep,gallery.view==OUTFIT ? PREVIEW_FIGURE :
                               gallery.view==REAR ? PREVIEW_BODY : PREVIEW_FACE,
                               EXPR_NEUTRAL,0,3,0,gallery.view==OUTFIT ? figure : out);
#else
        if (gallery.view==OUTFIT) {
            figure_render_deep(&look,&deep,RES_ALIVE,EXPR_NEUTRAL,0,figure);
            maker.dirty=1;
        } else if (gallery.view==REAR) bodyspr_render_deep(&look,&deep,RES_ALIVE,3,0,out);
        else portrait_render_deep(&look,&deep,RES_ALIVE,EXPR_NEUTRAL,0,out);
#endif
    }
#ifdef DOOMO_PLATFORM_GBA
    if (!preview_ready()) return;
    maker.pending=0;
#endif
    int w=PORTRAIT_W,h=PORTRAIT_H;
    if (gallery.view==OUTFIT) {
        w=FIGURE_W*h/FIGURE_H;
        uint8_t columns[FIGURE_W*PORTRAIT_H/FIGURE_H];
        for (int x=0;x<w;++x) columns[x]=(uint8_t)(x*FIGURE_W/w);
        for (int y=0;y<h;++y) {
            const uint8_t *row=figure+(y*FIGURE_H/h)*FIGURE_W;
            for (int x=0;x<w;++x) out[y*w+x]=row[columns[x]];
        }
    } else if (gallery.view==REAR) {
        w=BODYSPR_W; h=BODYSPR_H;
    }
    gallery.image[cell]=(DoomoImage){w,h,out,doomo_image_new_uid()};
    gallery.valid|=1u<<cell;
}

static const char *field_name(unsigned field);
static const char *field_text(unsigned field,unsigned value);
static void clipped(int x,int y,const char *s,unsigned n,uint8_t color);

static void gallery_next(unsigned field,unsigned val,unsigned first,unsigned n)
{
    for (unsigned i=0;i<TILE_COUNT;++i) {
        unsigned cell=(val+i)%TILE_COUNT;
        if (!(gallery.valid&(1u<<cell)) && first+cell<n && gallery_available(field,first+cell)) {
            gallery_paint(field,first+cell);
            break;
        }
    }
}

static void draw_gallery(unsigned field)
{
    unsigned val=gallery.cursor, n=field_limit(field), first=val-val%TILE_COUNT;
    int paint=field<HP_pitch || field>=BLUSH_BIT;
    plat_clear(INK);
    plat_text(5,4,"GALLERY",MINT);
    clipped(57,4,field_name(field),15,PAPER);
    number(177,4,val+1,GOLD); plat_text(200,4,"/",PAPER); number(212,4,n,PAPER);
#ifndef DOOMO_PLATFORM_GBA
    if (paint) gallery_next(field,val,first,n);
#endif
    for (unsigned i=0;i<TILE_COUNT && first+i<n;++i) {
        int x=5+(int)(i%4)*58,y=16+(int)(i/4)*60;
        unsigned choice=first+i;
        int enabled=gallery_available(field,choice);
        if (choice==val) plat_rect(x-2,y-2,60,60,GOLD);
        plat_rect(x,y,56,56,enabled ? (choice==val ? MINT : PAPER) : TEAL);
        if (!enabled) plat_text(x+10,y+24,"Locked",PAPER);
        else if (!paint) {
            const char *name=field_text(field,choice);
            if (*name) clipped(x+3,y+17,name,8,INK);
            else number(x+19,y+17,choice+1,INK);
            if (field==HP_favorite) plat_rect(x+7,y+33,42,13,PAL_PAINT(choice,1));
            else plat_rect(x+7,y+36,(int)(42*(choice+1)/n)+1,4,TEAL);
        } else if (gallery.valid&(1u<<i)) {
            DoomoImage *pic=&gallery.image[i];
            int scale=gallery.view==REAR ? 2 : 1;
            plat_image(x+28-pic->w*scale/2,y+56-pic->h*scale,pic,scale,0,0);
        } else plat_text(x+20,y+24,"...",TEAL);
        if (choice==field_value(field)) plat_rect(x+2,y+2,6,4,TEAL);
    }
    const char *name=field_text(field,val);
    if (*name) clipped(5,135,name,25,GOLD);
    else number(5,135,val+1,GOLD);
    if (paint) plat_text(166,135,HOOF_VIEW_KEY " View",MINT);
    plat_text(5,148,HOOF_LINE_KEYS " Page   " HOOF_A_KEY " Pick   " HOOF_B_KEY " Back",PAPER);
#ifdef DOOMO_PLATFORM_GBA
    if (paint) gallery_next(field,val,first,n);
#endif
}

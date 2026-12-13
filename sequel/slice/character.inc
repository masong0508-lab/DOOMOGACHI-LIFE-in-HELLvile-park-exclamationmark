/* Player look and quick wardrobe share the character painter. Changing
 * clothes touches only those layers, never the face, name or records. */
typedef char hoof_shared_look[(sizeof(DoomoLook)==HP_pupil &&
                              HP_pitch-HP_pupil==DF_COUNT) ? 1 : -1];

static void profile_look(const HoofProfile *p,DoomoLook *l,DoomoDeep *d)
{
    memcpy(l,p->v,sizeof *l);
    ++l->eye_count;
    if (l->hair_highlight==32) l->hair_highlight=LOOK_NO_COLOR;
    memcpy(d->v,p->v+HP_pupil,DF_COUNT);
}

static void profile_store_look(HoofProfile *p,const DoomoLook *l)
{
    memcpy(p->v,l,sizeof *l);
    --p->v[HP_eye_count];
    if (l->hair_highlight==LOOK_NO_COLOR) p->v[HP_hair_highlight]=32;
}

static void field_look(unsigned id,unsigned outfit,DoomoLook *look,DoomoDeep *details)
{
    DoomoLook clothes=resident_look((int)id,outfit);
    const HoofProfile *p=&game.profile[id];
    if (!p->name[0]) {
        *look=clothes;
        memset(details,0,sizeof *details);
        return;
    }
    profile_look(p,look,details);
    unsigned changed=outfit^game.wardrobe[id];
    if (changed&48u) {
        look->top=clothes.top;
        look->bottom=clothes.bottom;
        look->bottom_color=clothes.bottom_color;
        look->shoes=clothes.shoes;
        look->shoes_color=clothes.shoes_color;
        details->v[DF_OUTER]=0;
        details->v[DF_LEGWEAR]=0;
    }
    if (changed&3u) look->hat=clothes.hat;
    if (changed&12u) {
        look->top_color=clothes.top_color;
        look->hat_color=clothes.hat_color;
        look->accessory_color=clothes.accessory_color;
    }
}

static void paint_field(unsigned id,const DoomoLook *l,const DoomoDeep *d,int dir,int phase,uint8_t *out)
{
    if (game.profile[id].name[0]) bodyspr_render_deep(l,d,RES_ALIVE,dir,phase,out);
    else bodyspr_render(l,RES_ALIVE,dir,phase,out);
}

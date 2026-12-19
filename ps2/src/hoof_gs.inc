/* Experimental Hoof-only hybrid. Keep the opaque indexed backing image;
 * later software artwork is punched back over GS terrain using opaque
 * texture spans. Never toggle GS blending, depth or alpha-test state. */
enum { GS_TRI_LIMIT=768, GS_OVER_LIMIT=1024, GS_CLIP_MAX=16 };
typedef struct { float x,y; } HoofGsPoint;
typedef struct { HoofGsPoint a,b,c; uint8_t ink,crown; } HoofGsTri;
typedef struct { uint16_t l,t,r,b; } HoofGsRun;
static HoofGsTri gs_tri[GS_TRI_LIMIT];
static HoofGsRun gs_runs[GS_OVER_LIMIT];
static uint8_t gs_over[W*H];
static int gs_tri_count,gs_run_count,gs_crown_count,gs_record,gs_mask,gs_terrain_ink,gs_status;
static unsigned long gs_active_frames,gs_terrain_fallbacks,gs_overlay_fallbacks;
HoofPs2NativeStats ps2_hoof_native_stats(void)
{
    return (HoofPs2NativeStats){gs_status,gs_tri_count,gs_crown_count,gs_run_count,
                                gs_active_frames,gs_terrain_fallbacks,gs_overlay_fallbacks};
}
static void hoof_gs_reset(void)
{
    gs_tri_count=gs_run_count=gs_crown_count=gs_record=gs_mask=gs_terrain_ink=gs_status=0;
}
static inline void hoof_gs_mark(int x,int y,int n)
{
    if (gs_mask) memset(gs_over+y*W+x,!gs_terrain_ink,(size_t)n);
}
void ps2_hoof_terrain_begin(void)
{
    hoof_gs_reset();
    memset(gs_over,0,sizeof gs_over);
    gs_record=gs_mask=1;
}
void ps2_hoof_terrain_seal(void) { gs_record=0; }
void ps2_hoof_terrain_ink(int on) { gs_terrain_ink=on; }

static float hoof_gs_coord(HoofGsPoint p,int axis) { return axis ? p.y : p.x; }
static int hoof_gs_clip(const HoofGsPoint *in,int n,HoofGsPoint *out,
                        int axis,float edge,int lower)
{
    int count=0;
    HoofGsPoint a=in[n-1];
    float a_d=hoof_gs_coord(a,axis)-edge;
    for(int i=0;i<n;i++){
        HoofGsPoint b=in[i];
        float b_d=hoof_gs_coord(b,axis)-edge;
        int a_in=lower ? a_d>=0 : a_d<=0;
        int b_in=lower ? b_d>=0 : b_d<=0;
        if(a_in!=b_in && a_d!=0 && b_d!=0){
            float f=a_d/(a_d-b_d);
            out[count++]=axis ? (HoofGsPoint){a.x+(b.x-a.x)*f,edge}
                              : (HoofGsPoint){edge,a.y+(b.y-a.y)*f};
        }
        if(b_in) out[count++]=b;
        a=b;a_d=b_d;
    }
    return count;
}
static int hoof_gs_polygon(const HoofParkPoint *p,int n,uint8_t ink,int top,int bottom,int crown)
{
    if(!(crown ? gs_mask : gs_record) || gs_status || n<3 || n>10 || top<0 || bottom>H || top>=bottom) return 0;
    HoofGsPoint a[GS_CLIP_MAX],b[GS_CLIP_MAX];
    for(int i=0;i<n;i++) a[i]=(HoofGsPoint){p[i].x,p[i].y};
    n=hoof_gs_clip(a,n,b,0,0,1);
    if(n<3) return 0;
    n=hoof_gs_clip(b,n,a,0,W,0);
    if(n<3) return 0;
    n=hoof_gs_clip(a,n,b,1,top,1);
    if(n<3) return 0;
    n=hoof_gs_clip(b,n,a,1,bottom,0);
    if(n<3) return 0;
    int first=gs_tri_count;
    for(int i=1;i<n-1;i++){
        float area=(a[i].x-a[0].x)*(a[i+1].y-a[0].y)-(a[i].y-a[0].y)*(a[i+1].x-a[0].x);
        if(area>-0.001f && area<0.001f) continue;
        if(gs_tri_count==GS_TRI_LIMIT){
            /* Optional crown detail can safely remain indexed without
             * discarding all the ground that already fits this frame. */
            if(crown) gs_tri_count=first;
            else gs_status=HOOF_NATIVE_TERRAIN_LIMIT;
            return 0;
        }
        gs_tri[gs_tri_count++]=(HoofGsTri){a[0],a[i],a[i+1],ink,crown};
    }
    if(crown) gs_crown_count+=gs_tri_count-first;
    return gs_tri_count!=first;
}
int ps2_hoof_terrain_polygon(const HoofParkPoint *p,int n,uint8_t ink,int top,int bottom)
{ return hoof_gs_polygon(p,n,ink,top,bottom,0); }
int ps2_hoof_crown_triangle(const HoofParkPoint *p,uint8_t ink,int top,int bottom)
{ return hoof_gs_polygon(p,3,ink,top,bottom,1); }
static void hoof_gs_finish(void)
{
    gs_mask=gs_record=0;
    if(gs_status==HOOF_NATIVE_TERRAIN_LIMIT){gs_terrain_fallbacks++;return;}
    if(!gs_tri_count) return;
    /* Exact, half-open runs. Merge consecutive rows with one matching run.
     * Fragmented sprites remain independent. If over budget use only the
     * untouched backing image, rather than emitting half a composition. */
    for(int y=0;y<H;y++){
        const uint8_t *row=gs_over+y*W;
        for(int x=0;x<W;){
            int l;
            while(x<W && !row[x]) x++;
            l=x;
            while(x<W && row[x]) x++;
            if(x==l) break;
            HoofGsRun *last=gs_run_count ? &gs_runs[gs_run_count-1] : NULL;
            if(last && last->l==l && last->r==x && last->b==y) last->b++;
            else {
                if(gs_run_count==GS_OVER_LIMIT){gs_status=HOOF_NATIVE_OVERLAY_LIMIT;gs_overlay_fallbacks++;return;}
                gs_runs[gs_run_count++]=(HoofGsRun){l,y,x,y+1};
            }
        }
    }
    gs_status=HOOF_NATIVE_ACTIVE;
    gs_active_frames++;
}
static u64 hoof_gs_tint(uint8_t index,float y,int crown)
{
    uint32_t rgba=ps2_clut_rgba(doomo_palette[index]);
    unsigned k=crown ? 243u-(unsigned)y/5u : 218u+(unsigned)y/5u;
    /* Keep the park palette and baked dusk colours. Mild distance grading
     * is interpolated by the GS between corners of the ground faces. */
    unsigned r=((rgba&255u)*k)>>8;
    unsigned g=(((rgba>>8)&255u)*(k+5))>>8;
    unsigned b=(((rgba>>16)&255u)*(k+12))>>8;
    return GS_SETREG_RGBAQ(r,g,b,0x80,0);
}
static void hoof_gs_draw(GSGLOBAL *gs,float l,float t,float sx,float sy,u64 tint)
{
    if(gs_status!=HOOF_NATIVE_ACTIVE) return;
    for(int i=0;i<gs_tri_count;i++){
        const HoofGsTri *p=&gs_tri[i];
        gsKit_prim_triangle_gouraud_3d(gs,
            l+p->a.x*sx,t+p->a.y*sy,1,l+p->b.x*sx,t+p->b.y*sy,1,
            l+p->c.x*sx,t+p->c.y*sy,1,
            hoof_gs_tint(p->ink,p->a.y,p->crown),hoof_gs_tint(p->ink,p->b.y,p->crown),hoof_gs_tint(p->ink,p->c.y,p->crown));
    }
    for(int i=0;i<gs_run_count;i++){
        const HoofGsRun *p=&gs_runs[i];
        gsKit_prim_sprite_texture(gs,&picture,l+p->l*sx,t+p->t*sy,p->l,p->t,
                                l+p->r*sx,t+p->b*sy,p->r,p->b,1,tint);
    }
}

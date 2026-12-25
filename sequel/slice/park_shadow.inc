/* The roof, awning and canopy silhouettes extend across paving, gravel and
 * grass. Split their two exposed edges at material boundaries once at load.
 * All four building sites occupy the level avenue or market flat. */
typedef struct {
    int16_t x[8], y[8];
    int16_t left, right, back, front;
    uint8_t count, ink;
} CastPatch;

static CastPatch cast_patches[200];
static unsigned cast_count;
/* The patches of one roof lie together, so a frame tests a roof's box
 * before its patches. */
typedef struct { int16_t left, right, back, front; uint8_t first, end; } CastRoof;
static CastRoof cast_roofs[40];
static unsigned cast_roof_count;

static uint8_t shadow_ink(char ground)
{
    uint8_t surface = terrain_paint(ground);
    return surface ? (uint8_t)((surface & ~7u) + 3u) : COL(GRASS,2);
}

static int clip_ground_edge(const Point *in, int n, Point *out, int axis, int edge, int keep_high)
{
    int count = 0;
    if (!n) return 0;
    Point a = in[n-1];
    for (int i = 0; i < n; ++i) {
        Point b = in[i];
        int u = (axis ? a.y : a.x) - edge, v = (axis ? b.y : b.x) - edge;
        if ((u < 0 && v > 0) || (v < 0 && u > 0)) {
            Point crossing = axis ? (Point){a.x + (b.x-a.x)*u/(u-v),edge}
                                  : (Point){edge,a.y + (b.y-a.y)*u/(u-v)};
            out[count++] = crossing;
        }
        if (keep_high ? v >= 0 : v <= 0) out[count++] = b;
        a = b;
    }
    return count;
}

static void cache_cast_strip(Point start, Point end, int dx, int dy)
{
    Point shape[4] = {start,end,{end.x+dx,end.y+dy},{start.x+dx,start.y+dy}};
    int left = min(start.x,end.x)/CELL, right = (max(start.x,end.x)+dx-1)/CELL;
    int top = min(start.y,end.y)/CELL, bottom = (max(start.y,end.y)+dy-1)/CELL;
    for (int r = top; r <= bottom; ++r) {
        for (int c = left; c <= right;) {
            uint8_t ink = shadow_ink(hoof_town_tile(c,r));
            int last = c;
            while (last < right && shadow_ink(hoof_town_tile(last+1,r)) == ink) ++last;
            Point a[8], b[8];
            int n = clip_ground_edge(shape,4,a,0,c*CELL,1);
            n = clip_ground_edge(a,n,b,0,(last+1)*CELL,0);
            n = clip_ground_edge(b,n,a,1,r*CELL,1);
            n = clip_ground_edge(a,n,b,1,(r+1)*CELL,0);
            if (n >= 3 && cast_count < sizeof cast_patches / sizeof cast_patches[0]) {
                CastPatch *patch = &cast_patches[cast_count++];
                patch->count = (uint8_t)n;
                patch->ink = ink;
                patch->left=patch->right=(int16_t)b[0].x;
                patch->back=patch->front=(int16_t)b[0].y;
                for (int i=0; i<n; ++i) {
                    patch->x[i]=(int16_t)b[i].x;
                    patch->y[i]=(int16_t)b[i].y;
                    patch->left=(int16_t)min(patch->left,b[i].x);
                    patch->right=(int16_t)max(patch->right,b[i].x);
                    patch->back=(int16_t)min(patch->back,b[i].y);
                    patch->front=(int16_t)max(patch->front,b[i].y);
                }
            }
            c = last+1;
        }
    }
}

static void cache_roof(int left, int right, int back, int front, int dx, int dy)
{
    unsigned first = cast_count;
    cache_cast_strip((Point){left,front},(Point){right,front},dx,dy);
    cache_cast_strip((Point){right,front},(Point){right,back},dx,dy);
    if (first == cast_count || cast_roof_count == sizeof cast_roofs / sizeof cast_roofs[0]) {
        cast_count = first;
        return;
    }
    CastRoof *roof = &cast_roofs[cast_roof_count++];
    *roof = (CastRoof){(int16_t)left,(int16_t)(right+dx),(int16_t)back,(int16_t)(front+dy),
                       (uint8_t)first,(uint8_t)cast_count};
}

static unsigned park_casts;   /* the park's own; the town's follow */
static void prepare_cast_shadows(void)
{
    cast_count = cast_roof_count = 0;
    for (int lab=0; lab<=1; ++lab) {
        int door = lab ? HOOF_PLACE_LAB : HOOF_PLACE_HOME;
        int front = anchor[door][1]-CELL/2+4;
        int left = (lab ? 19 : 2)*CELL;
        cache_roof(left,left+3*CELL,front-2*CELL,front,32,25);
    }
    int front = anchor[HOOF_PLACE_MARKET][1]-CELL/2+21;
    cache_roof(9*CELL,11*CELL,9*CELL+2,front,22,14);
    front = HOOF_BANDSTAND_Y-25;
    cache_roof(HOOF_BANDSTAND_X-51,HOOF_BANDSTAND_X+51,front-46,front,25,19);
    park_casts = cast_count;
    /* The town's kit buildings throw the same low western light. */
    for (unsigned i = 0; i < hoof_town_kit_count(); ++i) {
        const HoofKit *k = hoof_town_kit(i);
        int x0, x1, y0, y1, h = hoof_kit_eave(k);
        hoof_kit_box(k,&x0,&x1,&y0,&y1);
        int dx = min(56, 32*h/66), dy = min(44, 25*h/66);
        cache_roof(x0,x1,y0,y1+4,dx,dy);
    }
}

static void draw_cast_patch(const CastPatch *p, int reach)
{
    int far_depth = camera_y-p->back, near_depth = camera_y-p->front;
    if (far_depth < NEAR_Z || near_depth > reach ||
        p->right < camera_x-far_depth || p->left > camera_x+far_depth) return;
    if (near_depth >= NEAR_Z) {
        Point screen[8];
        for (unsigned i=0; i<p->count; ++i) screen[i]=project(p->x[i],p->y[i],0);
        polygon(screen,p->count,park_surface_ink(p->ink,camera_y-p->y[0]));
    } else {
        World v[8];
        for (unsigned i=0; i<p->count; ++i) v[i]=(World){p->x[i],p->y[i],0};
        world_polygon(v,p->count,p->ink);
    }
}

static void draw_cast_shadows(void)
{
    for (unsigned r=0; r<cast_roof_count; ++r) {
        const CastRoof *roof = &cast_roofs[r];
        int depth = camera_y-roof->back, reach = roof->first < park_casts ? 550 : 420;
        if (depth < NEAR_Z || camera_y-roof->front > reach ||
            roof->right < camera_x-depth || roof->left > camera_x+depth) continue;
        for (unsigned j=roof->first; j<roof->end; ++j) draw_cast_patch(&cast_patches[j],reach);
    }
}

/* Ground-contact silhouettes stay attached to the feet and cart axles
 * on the survey grade. Draw them in the same depth order as their caster. */
static void contact_shadow(int x, int y, int w, int h)
{
    int z = hoof_slice_ground(x,y);
    x += 3; y += 2;
    World v[] = {{x-w,y-h/2,z},{x-w/3,y-h,z},{x+w-1,y-h/2,z},
                 {x+w+2,y+h/2,z},{x+w/3,y+h,z},{x-w+2,y+h/2,z}};
    world_polygon(v,6,shadow_ink(hoof_slice_tile((unsigned)x/CELL,(unsigned)y/CELL)));
}

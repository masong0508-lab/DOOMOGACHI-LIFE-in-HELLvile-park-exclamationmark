/* PS2 field furniture. The off-axis camera can see the return faces on the
 * bay, organ chests and paddle wheel while walking along the avenue. */
static unsigned ps2_field_clock;

void hoof_park_ps2_tick(void)
{
    ++ps2_field_clock;
}

static void ps2_dormer(int x, int y, int z)
{
    World peak={x,y+3,z+22}, left={x-17,y+3,z+6}, right={x+17,y+3,z+6};
    World ridge={x,y-20,z+22};
    face((World){x-17,y-20,z+6},ridge,peak,left,COL(PASTEL_PINK,3));
    face(ridge,(World){x+17,y-20,z+6},right,peak,COL(PASTEL_PINK,2));
    facade(x-14,x+14,y,z-4,z+8,COL(BONE,6));
    triangle(left,peak,right,COL(WOOD,3));
    triangle((World){x-12,y+3,z+7},(World){x,y+3,z+18},
             (World){x+12,y+3,z+7},COL(BONE,6));
    facade(x-7,x+7,y+3,z-3,z+9,COL(MINT,1));
    facade(x-5,x+5,y+3,z-2,z+7,park_glass_ink(COL(SKY,5)));
    facade(x-1,x+1,y+3,z-2,z+7,COL(BONE,7));
}

static void ps2_bay_window(int x, int y, int z)
{
    int front=y+15, left=x-21, right=x+21;
    World a={left,y,z+18}, b={x-14,front,z+18};
    World c={x+14,front,z+18}, d={right,y,z+18};
    World ah={left,y,z+45}, bh={x-14,front,z+45};
    World ch={x+14,front,z+45}, dh={right,y,z+45};
    face(a,ah,bh,b,park_glass_ink(COL(SKY,5)));
    face(c,ch,dh,d,park_glass_ink(COL(SKY,3)));
    facade(x-14,x+14,front,z+15,z+45,COL(MINT,2));
    facade(x-12,x+12,front,z+20,z+41,park_glass_ink(COL(SKY,5)));
    facade(x-12,x+12,front,z+32,z+39,park_glass_ink(COL(SKY,6)));
    facade(x-6,x-4,front,z+19,z+42,COL(BONE,7));
    facade(x+4,x+6,front,z+19,z+42,COL(BONE,7));
    horizontal(x-15,front-4,x+15,front+3,z+18,COL(BONE,7));
    World cap={x,y-2,z+57};
    triangle(ah,cap,bh,COL(MINT,4));
    triangle(bh,cap,ch,COL(MINT,3));
    triangle(ch,cap,dh,COL(MINT,2));
}

/* Twin ranks of flue pipes flank the stage. The cut lips, raised feet,
 * wooden windchests and alternating heights remain visible from the road. */
static void ps2_organ_wing(int x, int y, int side)
{
    int depth=camera_y-y, cx=x+side*64;
    if (depth<NEAR_Z || depth>510 || cx+23<camera_x-depth || cx-23>camera_x+depth) return;
    int walker_x=camera_x-SHOULDER;
    if (camera_y-ARM<y+4 && walker_x>cx-24 && walker_x<cx+24) return;
    box(cx-19,cx+19,y-13,y+4,1,11,COL(WOOD,5),COL(WOOD,4),COL(WOOD,2));
    box(cx-17,cx+17,y-11,y+2,11,24,COL(WOOD,4),COL(MINT,2),COL(WOOD,3));
    for (int i=0;i<4;++i) {
        int px=cx+side*(12-8*i), py=y-i, h=46+10*i;
        box(px-3,px+3,py-6,py,23,h,COL(CANDY,6),COL(CANDY,4),COL(WOOD,4));
        facade(px-3,px-1,py,26,h-2,COL(BONE,7));
        facade(px-2,px+3,py,31+i,35+i,COL(WOOD,2));
        facade(px-4,px+4,py,h-4,h-1,COL(CANDY,6));
    }
    facade(cx-17,cx+17,y+2,17,20,COL(CANDY,5));
}

static const int8_t wheel_sine[64]={
     0,  6, 12, 19, 24, 30, 36, 41, 45, 49, 53, 56, 59, 61, 63, 64,
    64, 64, 63, 61, 59, 56, 53, 49, 45, 41, 36, 30, 24, 19, 12,  6,
     0, -6,-12,-19,-24,-30,-36,-41,-45,-49,-53,-56,-59,-61,-63,-64,
   -64,-64,-63,-61,-59,-56,-53,-49,-45,-41,-36,-30,-24,-19,-12, -6
};

static World wheel_point(int y, int radius, unsigned angle)
{
    return (World){145+wheel_sine[(angle+16u)&63u]*radius/64,y,
                   28+wheel_sine[angle&63u]*radius/64};
}

/* The water is at z=-4. Mirror the front rim (hub z=28) about that
 * plane, then clip each scanline against the real west inlet. A reflected
 * polygon alone would paint over the near bank on oblique approaches. */
static void ps2_mill_reflection(int front, unsigned phase)
{
    const Pond *pond=&ponds[0];
    Point lip=project(145,front,-4), hub=project(145,front,-36);
    int radius=hub.y-lip.y;
    if (radius<3 || lip.y>=BOTTOM || lip.x+radius+2<0 || lip.x-radius-2>=WIDTH) return;
    int width=0, limit=radius*radius;
    unsigned band=0;
    while (band+1<pond->count && pond->y+pond->sections[band+1].y<=front) ++band;
    uint8_t deep=park_surface_ink(COL(SKY,3),camera_y-front);
    uint8_t glint=park_surface_ink(COL(SKY,5),camera_y-front);
    for (;band+1<pond->count;++band) {
        PondSection a=pond->sections[band], b=pond->sections[band+1];
        int y0=pond->y+a.y, y1=pond->y+b.y;
        Point l0=project(pond->x+a.left+5,y0,-4), r0=project(pond->x+a.right-5,y0,-4);
        Point l1=project(pond->x+b.left+5,y1,-4), r1=project(pond->x+b.right-5,y1,-4);
        int first=max(lip.y,l0.y), end=min(BOTTOM,min(hub.y,l1.y));
        if (first>=end) continue;
        int inv=reciprocal[l1.y-l0.y];
        for (int y=first;y<end;++y) {
            int dy=hub.y-y, t=(y-l0.y)*inv;
            while ((width+1)*(width+1)+dy*dy<=limit) ++width;
            int left=max(0,l0.x+(((l1.x-l0.x)*t)>>15)+1);
            int right=min(WIDTH,r0.x+(((r1.x-r0.x)*t)>>15)-1);
            int ripple=(y-lip.y)*5+(int)phase;
            int cx=lip.x+wheel_sine[ripple&63]/32;
            /* Broken arcs and a moving strip of sky between the rims. */
            if ((ripple&15)==0) continue;
            int edge=max(2,radius/5);
            int lo=max(left,cx-width), hi=min(right,cx+width);
            if (hi<=lo) continue;
            if (width<=edge*2 || (ripple&7)<2) {
                plat_rect(lo,y,hi-lo,1,(ripple&7)==1 ? glint : deep);
            } else {
                int aend=min(hi,cx-width+edge), bstart=max(lo,cx+width-edge);
                if (lo<aend) plat_rect(lo,y,aend-lo,1,deep);
                if (bstart<hi) plat_rect(bstart,y,hi-bstart,1,deep);
            }
        }
    }
}

/* A new paddle crosses the water every eighth angle step. Two narrow
 * crests spread down the channel as the next paddle approaches. */
static void ps2_mill_spray(unsigned phase)
{
    int age=(int)(phase&7u);
    for (int n=0;n<2;++n) {
        int t=age+n*8, y=311+2*t;
        horizontal(137-t,y,148-t/2,y+4,-4,n ? COL(SKY,5) : COL(SKY,7));
        horizontal(151-t/2,y+2,158+t/3,y+6,-4,n ? COL(SKY,6) : COL(MINT,6));
    }
    for (int i=0;i<5;++i) {
        int t=(age+3*i)&7, x=135+i*5+t;
        int h=(t*(8-t)*(2+(i&1)))/5;
        facade(x,x+3,312+i,-4+h,-1+h,i&1 ? COL(MINT,7) : COL(SKY,7));
    }
}

/* Plant rushes inside the two shelves of the west inlet. Keep the
 * clumps in world space so the foreground passes the wheel naturally. */
static void ps2_mill_rushes(int x, int y)
{
    if (camera_y-y<NEAR_Z || camera_y-y>345) return;
    horizontal(x-7,y-2,x+7,y+4,-4,COL(MINT,2));
    for (int i=-1;i<=1;++i) {
        int base=x+3*i, tip=base+3*i, height=i==0 ? 15 : 8-i;
        triangle((World){base-2,y,-4},(World){tip,y,height},(World){base+2,y,-4},
                 i==1 ? COL(GRASS,4) : COL(MINT,2));
        if (i<=0) facade(tip-1,tip+2,y,height-4,height+2,COL(WOOD,4));
    }
}

static void ps2_waterwheel(void)
{
    enum { BACK=294, FRONT=310, R=32 };
    int depth=camera_y-FRONT;
    if (depth<NEAR_Z || depth>600 || 192<camera_x-depth || 76>camera_x+depth) return;
    unsigned phase=(ps2_field_clock>>1)&63u;
    if (depth<390) ps2_mill_reflection(FRONT,phase);
    /* The mill-house and its stone course stand on the bank. The open
     * hatch faces a timber race and exposes the wheel's rear bearing. */
    box(77,127,253,291,-4,12,COL(STONE,5),COL(STONE,4),COL(STONE,3));
    box(79,125,255,289,12,42,COL(WOOD,5),COL(WOOD,4),COL(WOOD,3));
    facade(82,86,289,12,42,COL(WOOD,2));
    facade(116,121,289,12,42,COL(WOOD,2));
    facade(89,111,289,15,37,COL(WOOD,2));
    facade(92,108,289,18,34,park_glass_ink(COL(SKY,4)));
    facade(98,101,289,18,34,COL(BONE,6));
    World roof={101,294,60};
    triangle((World){73,294,42},roof,(World){131,294,42},COL(BONE,6));
    face((World){73,250,42},(World){101,250,60},roof,(World){73,294,42},COL(MINT,4));
    face((World){101,250,60},(World){131,250,42},(World){131,294,42},roof,COL(MINT,2));
    if (depth<410) {
        box(82,90,269,282,45,64,COL(STONE,5),COL(STONE,4),COL(STONE,3));
        box(80,92,267,284,62,67,COL(WOOD,4),COL(WOOD,3),COL(WOOD,2));
    }
    facade(73,131,294,39,43,COL(WOOD,2));
    if (depth<410) {
        /* Timber framing, slate courses and a little glazed loft. */
        facade(80,124,290,12,16,COL(WOOD,3));
        facade(89,111,290,24,27,COL(WOOD,2));
        facade(87,113,290,14,18,COL(BONE,6));
        facade(98,104,294,43,56,COL(WOOD,3));
        facade(95,107,295,44,51,COL(WOOD,2));
        facade(98,104,296,45,49,park_glass_ink(COL(SKY,5)));
        facade(77,127,291,4,7,COL(STONE,3));
        facade(94,97,291,-3,4,COL(STONE,3));
        facade(106,109,291,7,12,COL(STONE,3));
    }
    /* A stone millrace reaches from the cut bank to the back bearing. */
    box(76,96,BACK-18,BACK+7,-4,15,COL(STONE,5),COL(STONE,4),COL(STONE,3));
    box(83,144,BACK-16,BACK-3,12,20,COL(WOOD,5),COL(WOOD,3),COL(WOOD,2));
    box(83,144,BACK-16,BACK-13,20,25,COL(BONE,5),COL(WOOD,4),COL(WOOD,3));
    box(141,149,BACK-8,BACK+1,-3,32,COL(WOOD,5),COL(WOOD,3),COL(WOOD,2));
    int step=depth<395 ? 4 : 8;
    /* The paddles connect the two rings along the axle. Each near rim is
     * open, so the water, spokes and rear bearing show through its center. */
    for (int plane=0;plane<2;++plane) {
        int y=plane ? FRONT : BACK;
        for (int j=0;j<64;j+=step) {
            unsigned a=phase+(unsigned)j, b=a+(unsigned)step;
            World p=wheel_point(y,R,a), q=wheel_point(y,R,b);
            if (!plane && !(j&7)) {
                World fp=wheel_point(FRONT,R+2,a), bp=wheel_point(BACK,R+2,a);
                face(bp,fp,wheel_point(FRONT,R-7,a+3),wheel_point(BACK,R-7,a+3),
                     (a&32u) ? COL(WOOD,3) : COL(WOOD,5));
            }
            face(p,q,wheel_point(y,R-4,b),wheel_point(y,R-4,a),
                 plane ? COL(WOOD,5) : COL(WOOD,2));
            if (plane && step==4 && !(j&7)) {
                World peg=wheel_point(y,R-2,a);
                facade(peg.x-1,peg.x+2,y,peg.z-1,peg.z+2,COL(CANDY,6));
            }
            if (plane && !(j&7))
                face(wheel_point(y,R-3,a-1),wheel_point(y,R-3,a+1),
                     wheel_point(y,4,a+3),wheel_point(y,4,a-3),COL(WOOD,4));
        }
    }
    box(140,150,FRONT,FRONT+4,23,33,COL(CANDY,6),COL(WOOD,2),COL(WOOD,3));
    facade(143,147,FRONT+4,25,30,COL(CANDY,6));
    if (depth<390) {
        ps2_mill_spray(phase);
        ps2_mill_rushes(92,327);
        ps2_mill_rushes(157,349);
        ps2_mill_rushes(108,357);
    }
}

/* The grocer's copper cupola makes the market visible over the benches.
 * The four roof slopes meet at the flagpole. A pair of hinged panels
 * carries a ripple from the fixed hoist to the forked pennant tip. */
static void ps2_market_roof(int x, int y)
{
    int front=y-18, back=front-34;
    box(x-19,x+19,back,front,64,91,COL(MINT,2),COL(BONE,6),COL(PEACH,4));
    for (int dx=-10;dx<=10;dx+=10) {
        facade(x+dx-4,x+dx+4,front,69,88,COL(WOOD,2));
        facade(x+dx-2,x+dx+2,front,70,86,park_glass_ink(COL(SKY,5)));
    }
    box(x-24,x+24,back-5,front+5,88,92,COL(CANDY,6),COL(WOOD,3),COL(WOOD,2));
    World peak={x,front-17,112};
    World sw={x-24,front+5,92}, se={x+24,front+5,92};
    if (camera_x<x)
        triangle((World){x-24,back-5,92},peak,sw,COL(MINT,5));
    else
        triangle(se,peak,(World){x+24,back-5,92},COL(MINT,2));
    triangle(sw,peak,se,COL(MINT,3));
    facade(x-1,x+2,peak.y,110,136,COL(WOOD,2));
    unsigned phase=(ps2_field_clock>>1)&63u;
    int fold=wheel_sine[phase]/18, tip=wheel_sine[(phase+52u)&63u]/12;
    World low={x+13,peak.y+fold,120+fold}, high={low.x,low.y,low.z+13};
    World tail={x+29,peak.y+tip,120+tip};
    face((World){x+1,peak.y,120},(World){x+1,peak.y,133},high,low,COL(PASTEL_PINK,4));
    triangle(low,high,(World){tail.x,tail.y,tail.z+13},COL(PASTEL_PINK,3));
    triangle(low,(World){x+21,tail.y,tail.z+6},tail,COL(PASTEL_PINK,3));
    facade(x-2,x+3,peak.y,134,139,COL(CANDY,5));
}

static void ps2_market_counter(int left, int right, int y)
{
    for (int x=left+10; x<right-10; x+=17) {
        facade(x,x+12,y,3,13,COL(WOOD,3));
        facade(x+1,x+11,y,4,12,COL(MINT,3));
        facade(x+1,x+11,y,10,12,COL(MINT,2));
    }
    facade(left+7,right-7,y,15,18,COL(CANDY,5));
    facade(left+7,right-7,y,1,4,COL(WOOD,2));
}

static void ps2_market_lamp(int x,int y)
{
    facade(x-2,x+2,y,0,43,COL(WOOD,2));
    facade(x-1,x+1,y,2,42,COL(CANDY,4));
    facade(x-6,x+6,y,22,36,COL(WOOD,2));
    facade(x-4,x+4,y,24,34,park_glass_ink(COL(SKY,6)));
    facade(x-1,x+1,y,23,35,COL(CANDY,4));
    facade(x-7,x+7,y,36,39,COL(MINT,2));
    facade(x-3,x+3,y,19,22,COL(CANDY,5));
}

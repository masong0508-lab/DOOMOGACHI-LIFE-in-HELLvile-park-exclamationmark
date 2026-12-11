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

static void ps2_waterwheel(void)
{
    enum { BACK=294, FRONT=310, R=32 };
    int depth=camera_y-FRONT;
    if (depth<NEAR_Z || depth>600 || 192<camera_x-depth || 76>camera_x+depth) return;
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
    facade(73,131,294,39,43,COL(WOOD,2));
    /* A stone millrace reaches from the cut bank to the back bearing. */
    box(76,96,BACK-18,BACK+7,-4,15,COL(STONE,5),COL(STONE,4),COL(STONE,3));
    box(83,144,BACK-16,BACK-3,12,20,COL(WOOD,5),COL(WOOD,3),COL(WOOD,2));
    box(83,144,BACK-16,BACK-13,20,25,COL(BONE,5),COL(WOOD,4),COL(WOOD,3));
    box(141,149,BACK-8,BACK+1,-3,32,COL(WOOD,5),COL(WOOD,3),COL(WOOD,2));
    unsigned phase=(ps2_field_clock>>1)&63u;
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
            if (plane && !(j&7))
                face(wheel_point(y,R-3,a-1),wheel_point(y,R-3,a+1),
                     wheel_point(y,4,a+3),wheel_point(y,4,a-3),COL(WOOD,4));
        }
    }
    box(140,150,FRONT,FRONT+4,23,33,COL(CANDY,6),COL(WOOD,2),COL(WOOD,3));
    facade(143,147,FRONT+4,25,30,COL(CANDY,6));
    if (depth<390) {
        int shift=(int)((phase>>3)&3u);
        horizontal(129+shift,323,146+shift,326,-4,COL(SKY,7));
        horizontal(148,330+shift,166,333+shift,-4,COL(MINT,6));
    }
}

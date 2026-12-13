/* Arcade pieces use the field projection, light ramp, near clipping and
 * painter order. The shadow remains on the slope under flying pieces. */
static void trail_art(Point feet,const ParkPlay *p)
{
    /* Keep the particles behind the body, with a lateral curl even when
     * running straight towards the horizon. */
    int sign=p->dx<0 ? 1 : -1;
    int n=p->dash ? 7 : 5;
    for (int k=1;k<=n;++k) {
        int wave=(p->ticks/2+k*2)&7;
        int bend=(wave<4 ? wave : 8-wave)-2;
        int x=feet.x+(p->dx ? sign*(6+k*2) : (k&1 ? -1 : 1)*(7+k));
        int y=feet.y-3-k-(p->dy>0 ? k : 0);
        if (p->trail==1) {
            plat_rect(x-1,y+bend,3,2,COL(PASTEL_PINK,6));
            plat_rect(x-1,y+bend+3,3,1,COL(CANDY,7));
        } else if (p->trail==2) {
            plat_rect(x+bend,y-2*k,2,2,COL(MINT,5));
            plat_rect(x+bend,y-2*k,1,1,COL(BONE,7));
        } else if (p->trail==3) {
            plat_rect(x-1,y+2*bend,4,1,COL(SKY,7));
            plat_rect(x,y-1+2*bend,1,4,COL(CANDY,7));
        } else if (k&1) plat_rect(x-1,y,3,1,COL(CANDY,7));
    }
}

static void target_art(const ParkTarget *t,const ParkPlay *play,int index)
{
    int x=t->x,y=t->y,depth=camera_y-y;
    if (depth<NEAR_Z || depth>460 || x-43>camera_x+depth || x+43<camera_x-depth) return;
    int floor=hoof_slice_ground(x,y),z=floor+t->z;
    int hot=index==play->nearest;
    if (t->type==GATE || t->type==HURDLE) {
        if (index>play->won+2) return;
        uint8_t color=t->type==HURDLE ? COL(CANDY,6) : COL(MINT,5);
        for (int s=-1;s<=1;s+=2) {
            int a=x+36*s,h=hoof_slice_ground(a,y);
            box(a-3,a+3,y-3,y+3,h,h+48,COL(BONE,7),COL(WOOD,2),COL(WOOD,1));
            for (int v=7;v<40;v+=14) facade(a-3,a+3,y+3,h+v,h+v+7,color);
            triangle((World){a,y,h+48},(World){a-s*21,y,h+41},
                     (World){a,y,h+33},hot ? color : COL(BONE,6));
            facade(a-4,a+4,y+3,h+47,h+51,COL(CANDY,7));
        }
        if (t->type==HURDLE) {
            box(x-33,x+33,y-2,y+2,floor+9,z,COL(CANDY,7),COL(CANDY,4),COL(WOOD,2));
            for (int a=x-29;a<x+31;a+=13) facade(a,a+6,y+3,floor+10,z, COL(BONE,7));
        }
        if (hot) {
            int a=floor+40+(play->ticks/6%2)*3;
            triangle((World){x-9,y,a},(World){x+9,y,a},(World){x,y,a-11},COL(CANDY,6));
        }
        return;
    }
    if (depth<340) contact_shadow(x,y,7,4);
    int wing=(play->ticks/4+index)%2 ? 7 : 2;
    int fly=t->type==HIGH_FLY || t->type==FLY;
    int red=t->type==RAIN;
    uint8_t ink=red ? COL(PASTEL_PINK,4) : t->type==FLY ? COL(MINT,6) : COL(CANDY,6);
    if (fly) {
        for (int s=-1;s<=1;s+=2) {
            triangle((World){x,y,z},(World){x+s*15,y-3,z+wing},
                     (World){x+s*7,y-4,z+10},COL(SKY,7));
        }
    } else {
        facade(x-2,x+2,y,z+8,z+20,ink);
        facade(x-1,x+1,y,z+24,z+29,ink);
    }
    World top={x,y,z+11},low={x,y,z-10},a={x-9,y,z},b={x,y+6,z},c={x+9,y,z};
    triangle(a,b,top,ink);
    triangle(b,c,top,red ? COL(PASTEL_PINK,6) : COL(BONE,7));
    triangle(a,b,low,red ? COL(PASTEL_PINK,1) : COL(CANDY,3));
    triangle(b,c,low,ink);
    if (red) facade(x-5,x+5,y+6,z-1,z+2,COL(WOOD,1));
    else facade(x-2,x+2,y+6,z-2,z+3,COL(BONE,7));
}

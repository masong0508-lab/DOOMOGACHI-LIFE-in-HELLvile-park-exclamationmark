/* Park games run on the same 30 Hz clock and through the same projected
 * landscape as a normal walk. Leave the campaign where the player parked it. */
static ParkPlay play;
#ifdef HOOF_TWO_REFRESHES
/* Snapshot only for the renderer. Resolve input, bounds, pickups and
 * timers exactly once. Spawned and collected pieces change atomically. */
static ParkPlay play_mid;
static int play_mid_lift,play_moved;

static void play_motion(const ParkPlay *from)
{
    play_mid=play;
    play_mid.x=midway(from->x,play.x);
    play_mid.y=midway(from->y,play.y);
    int lift=park_lift(play.air);
    play_mid_lift=midway(park_lift(from->air),lift);
    play_moved=play_mid.x!=play.x || play_mid.y!=play.y || play_mid_lift!=lift;
    if (play.mode==SLALOM || !from->ticks) return;
    for (int i=0;i<PLAY_TARGETS;++i) {
        const ParkTarget *old=&from->targets[i],*end=&play.targets[i];
        ParkTarget *mid=&play_mid.targets[i];
        if (!old->live || !end->live || old->type!=end->type) continue;
        mid->x=midway(old->x,end->x);
        mid->y=midway(old->y,end->y);
        mid->z=midway(old->z,end->z);
        if (mid->x!=end->x || mid->y!=end->y || mid->z!=end->z) play_moved=1;
    }
}
#endif
static enum Page play_back;
/* A match borrows both residents, never the active story role. The first
 * result is local to this pair of runs. Individual records save as usual. */
static struct {
    unsigned turn;
    int first,prize;
} rivals;

/* The two neighbors can take turns in one continuous blackout rescue.
 * Keep the relay isolated from solo records, the active actor and the
 * campaign clock. Only the session high score survives another run. */
static struct {
    int active, leg, partner, ticks, score, won, streak, storm, handoffs;
} relay;
static int relay_record[2];
static int jump_buffer, dash_buffer;
static const int quota[3]={9,6,8};
enum { RELAY_TIME=70*30, STORM_TIME=45*30 };
static unsigned runner(void)
{
    if (relay.active) return actor()^(unsigned)relay.partner;
    return rivals.turn==2 ? 1u-actor() : actor();
}

static void games_lobby(void)
{
    relay.active=0;
    rivals.turn=0;
    play.state=LOBBY;
    notice_ticks=0;
}
static const char *const sports[]={"GATE DASH","FIREFLY RUSH","STAR CATCH"};
static const int gate_x[]={1120,1056,1056,1160,1224,1184,1088,1024,1120};
static const int fall_x[]={1110,1176,1030,1150,1230,1068,1150,998,1188,1090,1238,1080};

static int bound(int a,int lo,int hi) { return a<lo ? lo : a>hi ? hi : a; }

static void play_open(enum Page back)
{
    play_back=back;
    play=(ParkPlay){0};
    page=PARK_ARCADE;
    games_lobby();
}

static void play_start(void)
{
    notice_ticks=0;
    jump_buffer=dash_buffer=0;
    int mode=play.mode;
    play=(ParkPlay){.mode=mode,.state=RUNNING,.dir=3,.clock=30*(mode==STARFALL ? 30 : 40)};
    play.trail=hoof_trail(&game.profile[runner()]);
    if (mode==SLALOM) {
        play.x=1120; play.y=920;
        play.total=(int)(sizeof gate_x/sizeof gate_x[0]);
        for (int i=0;i<play.total;++i) {
            int jump=i%3==2;
            int x=relay.active && relay.storm ? 2240-gate_x[i] : gate_x[i];
            play.targets[i]=(ParkTarget){x,840-88*i,jump ? 16 : 0,jump ? HURDLE : GATE,1};
        }
    } else if (mode==FIREFLIES) {
        play.x=610; play.y=292;
        play.total=PLAY_TARGETS;
        for (int i=0;i<play.total;++i)
            play.targets[i]=(ParkTarget){382+146*(i%4),246-68*(i/4),0,i%3==1 ? HIGH_FLY : FLY,1};
    } else {
        play.x=1110; play.y=510;
        play.total=30;
    }
    if (relay.active) {
        play.clock=relay.ticks;
        play.chain=relay.streak;
        play.combo=play.chain ? 66 : 0;
    }
    play.nearest=-1;
    hoof_platform_logf("Hoof: park games start %s",sports[mode]);
}

static void relay_open(int storm)
{
    memset(&relay,0,sizeof relay);
    relay.storm=storm;
    relay.active=1;
    relay.ticks=storm ? STORM_TIME : RELAY_TIME;
    play.mode=SLALOM;
    play.state=HANDOFF;
    play.points=play.won=play.chain=0;
    rivals.turn=0;
    notice_ticks=0;
}

static void relay_finish(void)
{
    plat_tone(0,0,0,0);
    relay.ticks=play.clock;
    relay.score+=play.points;
    relay.streak=play.chain;
    int met=play.won>=quota[play.mode];
    hoof_platform_logf("Hoof: relay leg=%d hits=%d time=%d",play.mode+1,play.won,play.clock);
    if (met && relay.ticks && play.mode<STARFALL) {
        ++relay.leg;
        play.state=HANDOFF;
        return;
    }
    relay.won=met && play.mode==STARFALL;
    if (relay.won) {
        relay.score+=relay.ticks/3;
        if (relay.score>relay_record[relay.storm]) relay_record[relay.storm]=relay.score;
    }
    play.state=RESULTS;
}

static void play_finish(void)
{
    if (relay.active) { relay_finish(); return; }
    uint16_t *best=&game.profile[runner()].best[play.mode];
    play.state=RESULTS;
    if (play.won==play.total) play.points+=play.clock/3;
    if (play.points>*best) {
        unsigned goal=hoof_goal(play.mode);
        play.unlocked=*best<goal && (unsigned)play.points>=goal;
        *best=(uint16_t)play.points;
        play.record=1;
    }
    if (rivals.turn==1) {
        rivals.first=play.points;
        rivals.prize=play.unlocked;
        rivals.turn=2;
        play.state=HANDOFF;
    }
    hoof_platform_logf("Hoof: park turn %u",rivals.turn);
    plat_tone(0,0,0,0);
    hoof_platform_logf("Hoof: park games finish score=%d hits=%d",play.points,play.won);
}

static void play_sound(int hz,int ticks)
{
    play.sound=ticks;
    HoofTone t=hoof_voice(&game.profile[runner()],(HoofTone){(uint16_t)hz,8,WAVE_TRIANGLE},8);
    plat_tone(0,t.hz,t.vol,t.wave);
}

static void collect(ParkTarget *target)
{
    target->live=0;
    if (target->type==RAIN) {
        play.chain=0; play.combo=0; play.flash=-15;
        play.points=bound(play.points-35,0,65535);
        /* The tick still owns the terminal decrement. Keep it at one
         * even if two rain drops land during the same frame. */
        if (relay.active && relay.storm) play.clock=play.clock>60 ? play.clock-60 : 1;
        play_sound(110,7);
    } else {
        ++play.won;
        play.chain=bound(play.chain+1,1,8);
        play.combo=66;
        play.points+=80+play.chain*20+(play.air ? 40 : 0);
        play.flash=12;
        play_sound(370+play.chain*65,5);
    }
}

static void play_targets(void)
{
    int best=0x7fffffff;
    play.nearest=-1;
    if (play.mode==STARFALL && play.ticks%29==0 && play.ticks/29<play.total) {
        int k=play.ticks/29, idx=(k*5+k/12)%12;
        int storm=relay.active && relay.storm;
        int x=storm ? 2220-fall_x[idx] : fall_x[idx], y=510;
        play.targets[k%4]=(ParkTarget){x,y,110,STAR,1};
        if (storm ? (k%2)==1 : (k%3)==1)
            play.targets[4+k%4]=(ParkTarget){x+(x>1110 ? -65 : 65),y,110,RAIN,1};
    }
    for (int i=0;i<PLAY_TARGETS;++i) {
        ParkTarget *t=&play.targets[i];
        if (!t->live) continue;
        if (play.mode==SLALOM && i!=play.won) continue;
        if (play.mode==FIREFLIES) {
            int tick=play.ticks+23*i;
            int wave=tick%96;
            t->x=382+146*(i%4)+(wave<48 ? wave : 96-wave)-24;
            if (relay.active && relay.storm) t->x=1220-t->x;
            t->y=246-68*(i/4)+(tick%48<24 ? tick%48 : 48-tick%48)/2;
            t->z=(t->type==FLY ? 14 : 45)+(tick%20<10 ? tick%20 : 20-tick%20)/2;
        } else if (play.mode==STARFALL) {
            t->z-=2;
            if (t->z<=0) {
                if (t->type==STAR) play.combo=play.chain=0;
                t->live=0;
                continue;
            }
        }
        int dx=t->x-play.x,dy=t->y-play.y,distance=dx*dx+dy*dy;
        int z=park_lift(play.air);
        if (play.mode==SLALOM) {
            if (dx>=-32 && dx<=32 && dy>=-16 && dy<=16 && z>=t->z) collect(t);
        } else if (distance<=26*26 && t->z>=z-5 && t->z<=z+29) collect(t);
        if (t->live && t->type!=RAIN && distance<best) { best=distance; play.nearest=i; }
    }
}

/* A burst preserves steering. Slowing down takes a few ticks, so changing
 * lanes and landing a jump both benefit from anticipating the next gate. */
static int accelerate(int v,int goal,int change)
{
    return v+bound(goal-v,-change,change);
}

static void play_input(uint32_t pressed,uint32_t held)
{
    if (relay.active && play.state==RESULTS) {
        if (pressed&BTN_B) games_lobby();
        else if (pressed&BTN_A) relay_open(relay.storm);
        return;
    }
    if (relay.active && play.state==HANDOFF) {
        if (pressed&BTN_B) games_lobby();
        else if (!relay.leg && (pressed&(BTN_LEFT|BTN_RIGHT))) relay_open(!relay.storm);
        else if ((pressed&BTN_A) || (relay.leg && (pressed&BTN_R))) {
            if (relay.leg && (pressed&BTN_R)) {
                relay.partner^=1;
                ++relay.handoffs;
                relay.ticks+=150;
                relay.streak=0;
            }
            play.mode=relay.leg;
            play_start();
        }
        return;
    }
    if (play.state==HANDOFF) {
        if (pressed&BTN_B) games_lobby();
        else if (pressed&BTN_A) play_start();
        else if (pressed&BTN_START) save();
        return;
    }
    if (play.state==LOBBY) {
        if (pressed&BTN_B) { page=play_back; notice_ticks=0; }
        else if (pressed&BTN_A) play_start();
        else if (pressed&BTN_START) relay_open(0);
        else if (pressed&HOOF_VIEW_BUTTON) {
            rivals.turn=1;
            play.state=HANDOFF;
        } else if (pressed&(BTN_RIGHT|BTN_DOWN|BTN_R)) play.mode=(play.mode+1)%HOOF_RACES;
        else if (pressed&(BTN_LEFT|BTN_UP|BTN_L)) play.mode=(play.mode+HOOF_RACES-1)%HOOF_RACES;
        return;
    }
    if (play.state==RESULTS) {
        if (pressed&BTN_B) games_lobby();
        else if (pressed&BTN_START) save();
        else if ((pressed&BTN_A) && rivals.turn) {
            rivals.turn=1;
            notice_ticks=0;
            play.state=HANDOFF;
        } else if (pressed&BTN_A) play_start();
        return;
    }
    if (play.state==PAUSED) {
        if (pressed&BTN_B) games_lobby();
        else if (pressed&(BTN_A|BTN_START)) play.state=RUNNING;
        return;
    }
    if (pressed&(BTN_B|BTN_START)) {
        jump_buffer=dash_buffer=0;
        play.state=PAUSED;
        plat_tone(0,0,0,0);
        return;
    }
    const HoofProfile *p=&game.profile[runner()];
#ifdef HOOF_TWO_REFRESHES
    ParkPlay from=play;
#endif
    int change=p->name[0] && p->v[HP_movement]>10 ? 3 : 2;
    int dx=!!(held&BTN_RIGHT)-!!(held&BTN_LEFT),dy=!!(held&BTN_DOWN)-!!(held&BTN_UP);
    if (play.mode==STARFALL) dy=0;
    if (play.cool) --play.cool;
    if (play.dash) --play.dash;
    if (play.air) --play.air;
    if (play.flash) play.flash+=play.flash<0 ? 1 : -1;
    if (play.combo && !--play.combo) play.chain=0;
    if (play.sound && !--play.sound) plat_tone(0,0,0,0);
    /* Accept taps just before landing or cooldown. A held button must
     * never queue a second jump, including after a pause. */
    if (pressed&BTN_A) jump_buffer=4;
    if (pressed&BTN_R) dash_buffer=4;
    if (jump_buffer && !play.air) {
        jump_buffer=0; play.air=23; play_sound(640,3);
    } else if (jump_buffer) --jump_buffer;
    if (dash_buffer && !play.cool) {
        dash_buffer=0;
        play.dash=7;
        play.cool=35-(p->name[0] ? p->v[HP_attitude]/3 : 2);
        play_sound(250,4);
    } else if (dash_buffer) --dash_buffer;
    int speed=play.dash ? 11 : 6;
    if (dx && dy) speed=speed*3/4;
    play.dx=accelerate(play.dx,dx*speed,play.dash ? 5 : change);
    play.dy=accelerate(play.dy,dy*speed,play.dash ? 5 : change);
    play.x+=play.dx; play.y+=play.dy;
    if (play.mode==SLALOM) {
        play.x=bound(play.x,956,play.y>=698 ? 1204 : 1312);
        play.y=bound(play.y,106,940);
        /* A missed gate stays ahead of the camera, reachable from either side. */
        if (play.won<play.total) play.y=bound(play.y,play.targets[play.won].y,940);
    } else if (play.mode==FIREFLIES) {
        play.x=bound(play.x,335,875); play.y=bound(play.y,73,306);
    } else play.x=bound(play.x,960,1290);
    if (dx || dy) play.dir=dx ? (dx<0 ? 1 : 2) : dy<0 ? 3 : 0;
    play.stride=(play.dx || play.dy) ? (play.stride+(play.dash ? 4 : 2))&31 : 0;
    play_targets();
    ++play.ticks;
    if (!--play.clock || play.won==(relay.active ? quota[play.mode] : play.total)) play_finish();
#ifdef HOOF_TWO_REFRESHES
    else play_motion(&from);
#endif
}

static void draw_match(void)
{
    int done=play.state==RESULTS;
    int tied=done && play.points==rivals.first;
    unsigned winner=play.points>rivals.first;
    plat_clear(INK);
    plat_text(6,6,"PARK RIVALS",MINT);
    plat_text(152,6,sports[play.mode],GOLD);
    for (unsigned i=0;i<2;++i) {
        unsigned id=i ? 1-actor() : actor();
        int x=5+(int)i*117;
        int lead=done ? !tied && i==winner : i+1==rivals.turn;
        plat_rect(x,22,112,93,lead ? GOLD : PAPER);
        plat_rect(x+3,25,106,87,TEAL);
        plat_rect(x+3,91,106,21,lead ? GOLD : MINT);
        plat_text(x+9,30,i ? "P2" : "P1",PAPER);
        plat_text(x+56,30,resident(id),PAPER);
        plat_image(x+40,41,&bodies[id*16],2,0,0);
        if (done || (!i && rivals.turn==2)) {
            number(x+9,98,i ? play.points : rivals.first,INK);
            if (i ? play.unlocked : rivals.prize) plat_text(x+52,98,"+ Trail",INK);
        } else plat_text(x+9,98,lead ? "Your turn" : "Up next",INK);
    }
    if (done) {
        plat_text(7,121,tied ? "Tie game!" : winner ? "Player 2 wins!" : "Player 1 wins!",GOLD);
        plat_text(7,134,notice_ticks ? notice : "START Save both records",PAPER);
        plat_text(7,148,HOOF_A_KEY " Rematch   " HOOF_B_KEY " Games",MINT);
    } else {
        plat_text(7,121,rivals.turn==1 ? "Player 1 goes first" : "Pass the pad to Player 2",GOLD);
        plat_text(7,134,notice_ticks ? notice : rivals.turn==1 ? "Highest score wins the match." : "Beat the score on the left.",PAPER);
        plat_text(7,148,HOOF_A_KEY " Start turn   " HOOF_B_KEY " Games",MINT);
    }
}

static void draw_relay(void)
{
    static const char *const job[]={
        "Wind tore down the market lights.",
        "The lead reaches the market.",
        "The jars are lit. One last thing."
    };
    static const char *const task[]={
        "Run the wire through all 9 gates.",
        "Catch 6 fireflies in lantern jars.",
        "Catch 8 sparks to start the sign."
    };
    static const char *const cue[]={
        "Head up. Jump over the gold bars.",
        "Jump for lights high in the air.",
        "Move left or right. Avoid the rain."
    };
    int end=play.state==RESULTS;
    int lit=end && relay.won ? 3 : relay.leg;
    plat_clear(INK);
    plat_text(8,6,relay.storm ? "LAST LIGHT / STORM" : "LAST LIGHT RELAY",GOLD);
    plat_text(152,6,"SEC",MINT); number(177,6,(relay.ticks+29)/30,PAPER);
    plat_rect(6,21,228,88,TEAL);
    for (int i=0;i<3;++i) {
        int x=16+73*i;
        if (i<2) plat_rect(x+9,36,64,1,MINT);
        plat_rect(x,32,9,10,i<lit ? GOLD : INK);
        plat_rect(x+2,30,5,2,MINT);
        plat_rect(x+3,34,3,5,i<lit ? PAPER : TEAL);
        plat_text(x,47,i==0 ? "WIRE" : i==1 ? "JARS" : "SIGN",i<lit ? GOLD : PAPER);
    }
    const char *mission=job[relay.leg];
    if (relay.storm) mission=relay.leg==0 ? "The wind ripped the west line." :
        relay.leg==1 ? "The west lamps need a spark." : "One dark stop. The bus is coming.";
    plat_text(14,63,end ? relay.won ? (relay.storm ? "Headlights turn into the square." :
              "The stalls glow. Soup is on!") :
              "The last market bus has gone." : mission,PAPER);
    plat_text(14,77,end ? relay.won ? (relay.storm ? "The last shift gets a ride home." :
              "Both neighbors stay for supper.") :
              (relay.handoffs<2 && relay.leg>0 ? "Pass to gain five seconds." :
               relay.leg==0 ? "Dash between gates. Jump the gold." :
               relay.leg==1 ? "Jump for the high fireflies." : "Watch the pink rain.") : task[relay.leg],GOLD);
    if (end) {
        plat_text(14,93,"Score",MINT); number(53,93,relay.score,PAPER);
        plat_text(107,93,"Best today",MINT); number(181,93,relay_record[relay.storm],GOLD);
        plat_text(8,117,relay.won ? "All three lamps restored!" : "Time ran out",GOLD);
        plat_text(8,130,"Baton passes",PAPER); number(96,130,relay.handoffs,MINT);
        plat_text(8,146,HOOF_A_KEY " Retry    " HOOF_B_KEY " Games",PAPER);
    } else {
        plat_text(14,93,relay.storm && relay.leg==2 ? "Pink rain costs two seconds." :
                  cue[relay.leg],MINT);
        plat_text(8,116,resident(runner()),GOLD);
        plat_text(56,116,sports[relay.leg],PAPER);
        if (relay.leg) {
            plat_text(8,130,HOOF_R_KEY " Pass for +5s, lose chain",MINT);
            plat_text(8,146,HOOF_A_KEY " Keep going    " HOOF_B_KEY " Quit",PAPER);
        } else {
            plat_text(8,130,relay.storm ? "< Storm 45s > Rain takes 2s" :
                      "< Market 70s > Left/right for Storm",MINT);
            plat_text(8,146,HOOF_A_KEY " Start    " HOOF_B_KEY " Back",PAPER);
        }
    }
}

static void draw_play(int halfway)
{
    if (relay.active && (play.state==HANDOFF || play.state==RESULTS)) {
        draw_relay(); return;
    }
    static const char *const prizes[]={"Ribbon trail","Firefly trail","Comet trail"};
    static const char *const briefing[]={
        "Clear nine gates. Jump gold rails.",
        "Catch twelve lights. Jump for stars.",
        "Catch gold. Dodge the pink rain."
    };
    static const char *const hints[]={
        "Run north. Steer between the flags.",
        "Move freely. Chain catches for more.",
        "Left / right under the falling stars."
    };
    const HoofProfile *p=&game.profile[runner()];
    if (play.state==HANDOFF || (play.state==RESULTS && rivals.turn)) {
        draw_match();
        return;
    }
    if (play.state==LOBBY || play.state==RESULTS) {
        int result=play.state==RESULTS;
        plat_clear(INK);
        plat_text(8,7,result ? play.record ? "PERSONAL BEST" : "FINISH" : "UNITED PARK / PLAY",GOLD);
        plat_text(185,7,resident(runner()),PAPER);
        plat_rect(5,21,230,91,PAPER);
        plat_rect(8,24,66,85,TEAL);
        plat_rect(8,90,66,19,MINT);
        plat_image(17,25,&bodies[runner()*16],3,0,0);
        if (result) {
            plat_text(82,28,sports[play.mode],TEAL);
            plat_text(82,48,"Score",INK); number(171,48,play.points,TEAL);
            plat_text(82,63,play.mode==SLALOM ? "Gates" : "Caught",INK); number(171,63,play.won,TEAL);
            plat_text(82,78,"Record",INK); number(171,78,p->best[play.mode],TEAL);
            plat_text(82,95,play.won==play.total ? "Perfect run!" : "Time up",INK);
        } else {
            for (int i=0;i<HOOF_RACES;++i) {
                int y=25+i*28;
                if (i==play.mode) plat_rect(78,y,154,25,TEAL);
                uint8_t color=i==play.mode ? PAPER : INK;
                plat_text(83,y+3,sports[i],color);
                plat_text(83,y+14,"Best",color); number(118,y+14,p->best[i],color);
                if (hoof_trail_available(p,i+2)) plat_text(153,y+14,prizes[i],color);
                else {
                    plat_text(153,y+14,"Trail",color);
                    number(193,y+14,hoof_goal(i),color);
                }
            }
        }
        plat_text(8,118,result ? "START Save record" : briefing[play.mode],MINT);
        if (!result) plat_text(8,131,hints[play.mode],PAPER);
        else if (play.unlocked) {
            plat_text(8,131,"Unlocked",GOLD);
            plat_text(68,131,prizes[play.mode],PAPER);
        } else plat_text(8,131,"Play again or pick a new game.",PAPER);
        plat_text(8,146,notice_ticks ? notice : result ? HOOF_A_KEY " Retry   " HOOF_B_KEY " Games" :
            HOOF_A_KEY " Solo " HOOF_VIEW_KEY " Rivals START Relay " HOOF_B_KEY " Back",GOLD);
        return;
    }
    unsigned frame=play.air ? 1u : (unsigned)play.stride/8;
    const DoomoImage *pose=&bodies[runner()*16+play.dir*4+frame];
    hoof_park_phase((unsigned)play.stride);
    const ParkPlay *scene=&play;
    int lift=park_lift(play.air);
#ifdef HOOF_TWO_REFRESHES
    if (halfway && play_moved) { scene=&play_mid; lift=play_mid_lift; }
#else
    (void)halfway;
#endif
    hoof_crowd_count = 0;   /* the park games keep the lawn to themselves */
    hoof_park_view(scene->x,scene->y,pose,0,0,0,0,play.dir,NULL,scene,lift);
    plat_rect(0,0,240,15,INK);
    plat_text(5,4,sports[play.mode],MINT);
    number(92,4,play.points,play.flash ? GOLD : PAPER);
    plat_text(128,4,"x",GOLD); number(138,4,play.chain,PAPER);
    plat_text(172,4,"TIME",MINT); number(205,4,(play.clock+29)/30,play.clock<150 ? GOLD : PAPER);
    plat_rect(0,124,240,36,INK);
    plat_rect(0,124,(int)(240*(35-play.cool)/35),2,play.cool ? TEAL : MINT);
    if (play.state==PAUSED) {
        plat_text(7,131,"PAUSED",GOLD);
        plat_text(7,146,HOOF_A_KEY " Resume    " HOOF_B_KEY " Quit run",PAPER);
        return;
    }
    if (play.combo) plat_rect(0,126,240*play.combo/66,1,GOLD);
    number(6,131,play.won,GOLD); plat_text(21,131,"/",GOLD); number(30,131,relay.active ? quota[play.mode] : play.total,GOLD);
    if (play.nearest>=0) {
        const ParkTarget *t=&play.targets[play.nearest];
        int x=t->x-play.x,y=t->y-play.y;
        plat_text(55,131,x<-22 ? "LEFT" : x>22 ? "RIGHT" : "HERE",MINT);
        if (play.mode!=STARFALL) plat_text(94,131,y<-18 ? "UP" : y>18 ? "DOWN" : "",MINT);
        if (t->type==HURDLE || t->type==HIGH_FLY) plat_text(141,131,"JUMP",GOLD);
    }
    if (relay.active) {
        if (relay.storm && play.flash<0) plat_text(141,131,"-2s",GOLD);
        plat_text(181,131,"LEG",MINT); number(207,131,relay.leg+1,GOLD);
        plat_text(214,131,"/3",MINT);
    } else if (rivals.turn) {
        plat_text(178,131,rivals.turn==1 ? "P1" : "P2",GOLD);
        if (rivals.turn==2) number(199,131,rivals.first,PAPER);
    } else if (play.flash) plat_text(188,131,play.flash<0 ? "OUCH" : "NICE",GOLD);
    plat_text(6,146,HOOF_A_KEY " Jump   " HOOF_R_KEY " Dash   " HOOF_B_KEY " Pause",PAPER);
}

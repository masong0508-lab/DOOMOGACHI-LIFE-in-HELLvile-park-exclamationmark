/* The Quiet Beat. A visit is disposable. The journal only remembers the
 * accepted kit, matched trace, signed choice and opening of the shed. */
static struct {
    uint32_t serial;
    uint8_t stage, cursor, ticks;
} quiet_visit;

static const char *quiet_goal(void)
{
    static const char *const goals[] = {
        "Hear the jar at Park Lab", "Test the south peg", "Choose at the south peg",
        "Open the market kitchen", "Open the lab listening room",
        "Morning kitchen open", "Listening room open"
    };
    return goals[game.quiet.stage];
}

static int quiet_here(HoofSlicePlace p)
{
    return p != HOOF_PLACE_NONE && hoof_quiet_place(&game) == p;
}

/* Each visit is a fresh experiment. The plan and signer already live in
 * the journal. No extra chapter bit, reward, or elapsed day is needed. */
enum { ECHO_OFF, ECHO_TUNE, ECHO_REPLY, ECHO_DAWN };
static struct {
    uint8_t scene, level[4], at, note;
} echo;

static unsigned echo_target(unsigned i)
{
    static const uint8_t marks[2][2][4] = {
        {{3,1,1,3}, {1,3,3,1}}, /* Eight measures of water between four bowls. */
        {{1,4,3,2}, {4,1,2,3}}
    };
    return marks[game.quiet.stage == HOOF_QUIET_LISTEN][game.quiet.proposer-1u][i];
}

static void echo_stop(void)
{
    echo.note = 0;
    plat_tone(0,0,0,0);
}

static void echo_input(uint32_t pressed)
{
    int kitchen = game.quiet.stage == HOOF_QUIET_KITCHEN;
    unsigned i = echo.at;
    if (echo.scene != ECHO_TUNE) {
        if (pressed & BTN_A) {
            echo_stop();
            if (echo.scene == ECHO_REPLY) echo.scene = ECHO_DAWN;
            else echo.scene = ECHO_OFF;
        } else if (echo.note) {
            /* The smaller pair answers the same four pitches an octave up. */
            unsigned age = 64u - echo.note;
            unsigned pitch = 156 + 44 * echo.level[(age/8) % 4];
            plat_tone(0,(uint16_t)(pitch << (age/32)),(uint8_t)(14 - 2*(age%8)),WAVE_TRIANGLE);
            if (!--echo.note) echo_stop();
        }
        return;
    }
    if (echo.note && !--echo.note) echo_stop();
    if (pressed & (BTN_RIGHT | BTN_LEFT)) {
        unsigned n = kitchen ? 3 : 4;
        echo.at = (uint8_t)((i + (pressed & BTN_RIGHT ? 1 : n-1)) % n);
        notice_ticks = 0;
    } else if (pressed & (BTN_UP | BTN_DOWN)) {
        int d = pressed & BTN_UP ? 1 : -1;
        int a = echo.level[i]+d;
        int b = kitchen ? echo.level[i+1]-d : 0;
        if (a < 0 || a > 4 || b < 0 || b > 4) {
            tell(kitchen ? "One bowl is empty or full." : "End of the scale.");
            return;
        }
        echo.level[i] = (uint8_t)a;
        if (kitchen) echo.level[i+1] = (uint8_t)b;
        notice_ticks = 0;
        plat_tone(0,(uint16_t)(156+44*a),11,WAVE_TRIANGLE);
        echo.note = 5;
    } else if (pressed & BTN_A) {
        for (i=0;i<4;++i) {
            if (echo.level[i] == echo_target(i)) continue;
            echo.at = (uint8_t)(kitchen && i == 3 ? 2 : i);
            tell("Match the level to the gold line.");
            return;
        }
        echo_stop();
        echo.scene = ECHO_REPLY;
        echo.note = 64;
        notice_ticks = 0;
    }
}

static void draw_echo(int kitchen)
{
    unsigned signer = game.quiet.proposer-1u;
    const char *action = "Call back";
    if (echo.scene == ECHO_TUNE) {
        plat_text(8,28,kitchen ? "TUNE THE FOUR BOWLS" : "TUNE THE FOUR NEEDLES",TEAL);
        plat_text(8,40,byline(signer,signer ? "Copy the jar's four notes." :
                                                "That sound wants an answer."),INK);
        for (unsigned i=0;i<4;++i) {
            int x=12+56*(int)i;
            int selected=i==echo.at || (kitchen && i==echo.at+1u);
            int level=4*echo.level[i], goal=4*(int)echo_target(i);
            plat_rect(x,54,46,44,selected ? TEAL : INK);
            plat_rect(x+2,56,42,40,selected ? MINT : PAPER);
            if (kitchen) {
                plat_rect(x+9,60,28,20,INK);
                plat_rect(x+11,60,24,18,PAPER);
                if (level) plat_rect(x+11,78-level,24,level,TEAL);
            } else {
                plat_rect(x+21,59,4,21,INK);
                plat_rect(x+10,76-level,26,4,TEAL);
            }
            plat_rect(x+4,76-goal,5,4,INK);
            plat_rect(x+37,76-goal,5,4,INK);
            plat_rect(x+5,77-goal,36,2,GOLD);
            number(x+14,85,echo.level[i],INK);
            plat_text(x+21,85,"/",INK);
            number(x+28,85,echo_target(i),INK);
        }
        plat_text(8,105,kitchen ? "Left/Right selects a pair of bowls." :
                  "Left/Right selects a needle.",INK);
        plat_text(8,117,kitchen ? "Up pours left. Down pours right." :
                  "Up raises it. Down lowers it.",INK);
    } else {
        int dawn=echo.scene==ECHO_DAWN;
        plat_text(8,29,dawn ? (kitchen ? "FIRST BREAKFAST" : "THE FIRST WARNING") :
                  "A SMALLER PAIR OF STEPS",TEAL);
        if (!dawn) {
            plat_text(8,43,"A calf steps out beside its mother.",INK);
            plat_text(8,55,"A gold seam runs under Park Lab.",INK);
            plat_text(8,67,"Each step jolts grit against the lid.",INK);
            plat_text(8,79,"That rattled the jar.",TEAL);
            for (int i=0;i<4;++i) {
                int y=i%2 ? 81 : 76;
                int x=179+i*14;
                if (echo.note<=64-8*i) {
                    plat_rect(x,y,3,8,INK); plat_rect(x+4,y,3,8,INK);
                }
                if (echo.note<=32-8*i) {
                    plat_rect(x,y+14,2,4,TEAL); plat_rect(x+3,y+14,2,4,TEAL);
                }
            }
            action=kitchen ? "Set the table" : "Warn the driver";
        } else {
            plat_text(8,43,kitchen ? "The drivers park short of the bend." :
                      "Two small peaks. You ring the bell.",INK);
            plat_text(8,55,kitchen ? "By the time the last bowl is dry," :
                      "A cart stops an inch from the calf.",INK);
            plat_text(8,67,kitchen ? "both tracks reach the far bank." :
                      "The driver leads the calf across.",INK);
            plat_text(8,81,kitchen ? "Now the first cart waits for dawn." :
                      "Every cart waits for your all clear.",TEAL);
            action="Back to shed";
        }
        unsigned speaker=dawn ? 1u-signer : signer;
        plat_image(10,101,&bodies[speaker*16u],1,0,0);
        plat_text(37,98,resident(speaker),TEAL);
        plat_text(37,111,dawn ? (kitchen ? "Save me the seat by the door." :
                                      "I want the first watch.") :
                  signer ? "I only counted one of them." : "I nearly filled their path.",INK);
    }
    plat_rect(0,133,240,27,INK);
    plat_text(8,137,HOOF_A_KEY,MINT);
    plat_text(24,137,action,PAPER);
    plat_text(178,137,HOOF_B_KEY " Leave",PAPER);
    plat_text(8,149,notice_ticks ? notice : echo.scene==ECHO_TUNE ?
              "Level / target. Match all four." : "START Save",MINT);
}

static void quiet_open(void)
{
    echo.scene = ECHO_OFF;
    quiet_visit.serial = game.world.campaign.serial;
    quiet_visit.stage = game.quiet.stage;
    quiet_visit.cursor = quiet_visit.ticks = 0;
    page = QUIET_BEAT;
    notice_ticks = 0;
}

static void quiet_input(uint32_t pressed)
{
    unsigned step = quiet_visit.stage;
    if ((pressed & BTN_B) || game.world.campaign.serial != quiet_visit.serial ||
        step != game.quiet.stage || !quiet_here(hoof_slice_near(&game))) {
        if (echo.scene) echo_stop();
        page = FIELD;
        notice_ticks = 0;
        return;
    }
    if (echo.scene) {
        echo_input(pressed);
        return;
    }
    if (step >= HOOF_QUIET_KITCHEN && (pressed & BTN_R)) {
        echo.scene = ECHO_TUNE;
        echo.at = echo.note = 0;
        for (unsigned i=0;i<4;++i) echo.level[i] = 2;
        notice_ticks = 0;
        return;
    }
    if (++quiet_visit.ticks == 12 * HOOF_QUIET_BEATS) quiet_visit.ticks = 0;
    if ((pressed & (BTN_LEFT | BTN_RIGHT)) &&
        (step == HOOF_QUIET_TRACE || step == HOOF_QUIET_VOTE)) {
        unsigned count = step == HOOF_QUIET_TRACE ? HOOF_QUIET_BEATS : 2;
        quiet_visit.cursor = (uint8_t)((quiet_visit.cursor + (pressed & BTN_LEFT ? count-1 : 1)) % count);
        notice_ticks = 0;
    } else if (pressed & BTN_A) {
        if (step >= HOOF_QUIET_KITCHEN) {
            page = FIELD;
            notice_ticks = 0;
        } else if (hoof_quiet_act(&game,step,quiet_visit.cursor,quiet_visit.serial)) {
            hoof_platform_logf("Hoof: quiet beat stage=%u proposer=%u",
                (unsigned)game.quiet.stage,(unsigned)game.quiet.proposer);
            if (step == HOOF_QUIET_TRACE || game.quiet.stage >= HOOF_QUIET_KITCHEN)
                quiet_open();
            else {
                page = FIELD;
                tell(step == HOOF_QUIET_OFFER ? "Tie the cord at the south peg." :
                    game.quiet.stage == HOOF_QUIET_MARKET ? "Take the key to the market." :
                    "Take the key to Park Lab.");
            }
        } else if (step == HOOF_QUIET_TRACE) {
            tell(hoof_quiet_trace(&game,quiet_visit.cursor) ? "A wheel hit that beat. Try again." :
                 "The cord stayed slack. Try again.");
        } else tell("Could not sign. Check the notebook.");
    }
}

static void draw_quiet_trace(void)
{
    plat_text(8,29,"South peg / one pass of the cart",TEAL);
    plat_text(8,43,"Which tug came after both wheels?",INK);
    plat_text(8,67,"Wheel",INK);
    plat_text(8,89,"Cord",INK);
    for (unsigned i=0; i<HOOF_QUIET_BEATS; ++i) {
        int x=52+(int)i*22;
        unsigned trace=hoof_quiet_trace(&game,i);
        int chosen=i==quiet_visit.cursor;
        plat_rect(x,57,20,48,chosen ? INK : TEAL);
        plat_rect(x+1,58,18,46,chosen ? MINT : PAPER);
        if (i==quiet_visit.ticks/12u) plat_rect(x,53,20,3,TEAL);
        for (int lane=0;lane<2;++lane) {
            int y=74+lane*21;
            plat_rect(x+3,y,14,1,TEAL);
            if (trace&(1u<<lane)) {
                plat_rect(x+6,y-9,8,9,INK);
                plat_rect(x+7,y-8,6,7,GOLD);
            }
        }
    }
    unsigned mark=hoof_quiet_trace(&game,quiet_visit.cursor);
    plat_text(8,114,"< >",TEAL);
    plat_text(35,114,mark==3 ? "Wheel and cord" : mark==2 ? "Cord alone" : "Still",INK);
    number(188,114,quiet_visit.cursor+1u,INK);
    plat_text(197,114,"/ 8",TEAL);
}

static void draw_quiet(void)
{
    unsigned step=quiet_visit.stage;
    int kitchen=step==HOOF_QUIET_MARKET || step==HOOF_QUIET_KITCHEN;
    int chalk=game.plates.stage==HOOF_ROUTE_CHALK;
    const char *action="Take recorder";
    plat_clear(PAPER);
    plat_rect(0,0,240,22,INK);
    plat_text(8,7,"THE QUIET BEAT",MINT);
    plat_text(188,7,resident(actor()),PAPER);
    if (echo.scene) {
        draw_echo(kitchen);
        return;
    }
    if (step==HOOF_QUIET_OFFER) {
        plat_text(8,29,"Park Lab / after the second bell",TEAL);
        plat_text(8,44,"The cart passed. Our jar rattled.",INK);
        plat_text(8,56,"Then it rattled in the empty street.",INK);
        plat_image(12,74,&bodies[game.analyst*16u],1,0,0);
        plat_text(37,73,resident(game.analyst),TEAL);
        plat_text(37,86,"The seal never broke.",INK);
        plat_text(8,104,"Record the wheels and the peg cord.",INK);
        plat_text(8,116,"See if they jump together.",INK);
    } else if (step==HOOF_QUIET_TRACE) {
        draw_quiet_trace();
        action="Mark beat";
    } else if (step==HOOF_QUIET_VOTE) {
        int lab=quiet_visit.cursor;
        plat_text(8,28,"The west toe rose on an empty road.",TEAL);
        plat_text(8,42,"Parks withdraws the fill order.",INK);
        plat_text(8,54,"The shovel shed is ours. One key.",INK);
        plat_rect(8,69,224,17,MINT);
        plat_text(13,74,lab ? "< Listening room >" : "< Morning kitchen >",INK);
        plat_text(8,94,lab ? "Let the lab record every new print." :
                   "Serve breakfast before carts start.",INK);
        plat_text(8,106,lab ? "Catalog jobs pay 4 extra funds." :
                   "Shelf shifts earn 1 extra food.",TEAL);
        plat_text(8,119,"Left or Right. Signing is final.",INK);
        action="Sign plan";
    } else {
        plat_text(8,29,kitchen ? "MORNING KITCHEN" : "LISTENING ROOM",TEAL);
        plat_text(8,43,chalk ? "Chalk arrows lead to the old shed." :
                  "A new door on the shelter map.",INK);
        if (step<HOOF_QUIET_KITCHEN) {
            plat_text(8,58,kitchen ? "The porter saved the big soup pot." :
                      "The lab lent us a second recorder.",INK);
            plat_text(8,71,kitchen ? "Steam has fogged the window." :
                      "A wire runs under the floorboards.",INK);
            plat_text(8,85,kitchen ? "The drivers are waiting outside." :
                      "The crew waits with blank charts.",INK);
            action=kitchen ? "Serve breakfast" : "Start recording";
        } else {
            plat_text(8,58,kitchen ? "The driver sets down two bowls." :
                      "A third mark rises on the paper.",INK);
            plat_text(8,71,kitchen ? "Two spoons. A third tap from below." :
                      "No wheels. No bell. A second track.",INK);
            plat_text(8,85,kitchen ? "Stock shelves for 3 food." :
                      "Catalog jobs now pay 4 more funds.",TEAL);
            action="Back to field";
        }
        plat_image(10,101,&bodies[(game.quiet.proposer-1u)*16u],1,0,0);
        plat_text(37,103,"Plan signed by",TEAL);
        plat_text(130,103,resident(game.quiet.proposer-1u),INK);
        plat_text(37,116,game.quiet.proposer==1 ? "I kept the shovel hook." :
                  "The jar is still sealed.",INK);
    }
    plat_rect(0,133,240,27,INK);
    plat_text(8,137,HOOF_A_KEY,MINT);
    plat_text(24,137,action,PAPER);
    plat_text(178,137,HOOF_B_KEY " Leave",PAPER);
    plat_text(8,149,notice_ticks ? notice : step >= HOOF_QUIET_KITCHEN ?
              HOOF_R_KEY " Answer the jar    START Save" : "START Save",MINT);
}

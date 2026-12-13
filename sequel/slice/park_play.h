#ifndef HOOF_PARK_PLAY_H
#define HOOF_PARK_PLAY_H

/* All coordinates are in field units. Scores are committed only at the
 * finish. The course never borrows position, needs or inventory from a save. */
enum { SLALOM, FIREFLIES, STARFALL, FREE_WALK };
enum { LOBBY, RUNNING, PAUSED, RESULTS, HANDOFF };
enum { GATE, HURDLE, FLY, HIGH_FLY, STAR, RAIN, PLAY_TARGETS=12 };
typedef struct { int x,y,z,type,live; } ParkTarget;
typedef struct {
    int mode,state,clock,ticks,dir,stride,x,y,dx,dy,air,dash,cool;
    int trail,unlocked;
    int points,chain,combo,won,total,nearest,flash,sound,record;
    ParkTarget targets[PLAY_TARGETS];
} ParkPlay;

static inline int park_lift(int air)
{
    /* 24 ticks from takeoff to landing, peak 36 world units. */
    return air*(24-air)/4;
}
#endif

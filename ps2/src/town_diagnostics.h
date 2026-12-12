#ifndef PS2_TOWN_DIAGNOSTICS_H
#define PS2_TOWN_DIAGNOSTICS_H
#ifdef PS2_TOWN_TEST
typedef struct Ps2TownDiagnostics {
    unsigned cells, ground_faces, roof_faces, wall_faces, billboards, spans;
    float focus_x, focus_y, eye_y, eye_z, focal;
} Ps2TownDiagnostics;
const Ps2TownDiagnostics *ps2_town_diagnostics(void);
#endif
#endif

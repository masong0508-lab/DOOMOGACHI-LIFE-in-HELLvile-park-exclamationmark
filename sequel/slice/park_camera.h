/* The field camera, shared by the game (input, game.c) and the field
 * renderers (park_view.c, field3d/, the PS1 GTE field).
 *
 * Software field (GBA and every port's fallback): two views. "Raised" is
 * the chase view; "lower" is closer and lower over the shoulder, with
 * more sky. SELECT (Y on Dreamcast) cycles raised -> lower -> map.
 *
 * 3D fields (PS2 GS, Dreamcast PVR, PS1 GTE): the backend sets
 * hoof_camera_free at init and the camera orbits the walker. yaw turns
 * it (4096 = one turn, 0 = behind the walker looking north, 1024 =
 * looking east), tilt moves it between a low over-the-shoulder view
 * (-256) and a high view (+256), zoom shortens (-256) or lengthens
 * (+256) the arm. 0, 0, 0 is exactly the old chase camera. The game
 * eases these values; renderers only read them. The choice lasts for
 * the session (it is not saved). */
#ifndef HOOF_PARK_CAMERA_H
#define HOOF_PARK_CAMERA_H

enum { HOOF_CAM_TURN = 4096, HOOF_CAM_RANGE = 256 };

typedef struct {
    int lower;   /* software field: 0 raised, 1 lower */
    int yaw;     /* 3D: 0..4095 */
    int tilt;    /* 3D: -256 low .. 256 high */
    int zoom;    /* 3D: -256 near .. 256 far */
} HoofCamera;

extern HoofCamera hoof_camera;
extern int hoof_camera_free;   /* a 3D field backend is drawing the park */
/* The right analog stick, -128..127 (+x right, +y down), 0 without one.
 * A platform with a stick sets it before each hoof_game_tick. */
extern int hoof_camera_rx, hoof_camera_ry;

/* The world quarter turn the camera faces (0 north, 1 east, 2 south,
 * 3 west): D-pad Up walks that way. */
static inline int hoof_camera_quarter(int yaw)
{
    return ((yaw + HOOF_CAM_TURN / 8) & (HOOF_CAM_TURN - 1)) / (HOOF_CAM_TURN / 4);
}

#endif

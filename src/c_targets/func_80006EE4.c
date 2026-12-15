/* kmc-flags: -g */
#include "offroad_camera.h"
#include "offroad_race.h"

extern Camera *volatile gCamera;
extern volatile s32 gCameraEasing;
extern volatile s32 gCameraKeyIndex;
extern volatile s32 gCameraKeyClock;
extern CameraParams gCameraPreset8;   /* template */
extern void CameraTask(void);

/* Reset the race-start view state: clear the player/mode globals, point the
   camera record cursor at its table, select the start view for the current
   course, copy the 44-byte view template into the three view records and
   start the camera task. The four volatile globals are stored in source
   order in retail (CameraStartDemo declares gCamera/gCameraEasing volatile
   too, and still matches with the other two volatile). gCameraMode[0] is
   stored through an integer address: retail keeps that store in source
   order, as for a scalar; the plain element store is scheduled earlier. */
void CameraStartKeyTrack(void)
{
    gCameraView = 0;
    gViewIndex = 0;
    gCamera = gCameras;
    gCameraEasing = 0;
    gCameraKeyIndex = 0;
    gCameraKeyClock = 0;
    *(s32 *)(u32)gCameraMode = 7;
    gCameraTargets[0] = gRacerObjs[gDemoRacer];
    gCameraTarget[0] = gCameraPreset8;
    gCameraKeyParams[0] = gCameraPreset8;
    gCameraSmoothed[0] = gCameraPreset8;
    CameraFollow(&gCameraTarget[0]);
    ((CameraViewTask *)TaskCreate(CameraTask, 0xC000))->view = 0;
}

/* kmc-flags: -g */
#include "offroad_camera.h"

extern s32 gCameraView;
extern s32 gViewIndex;
extern Camera *volatile gCamera;
extern Camera gCameras[];
extern volatile s32 gCameraEasing;
extern volatile s32 gCameraKeyIndex;
extern volatile s32 gCameraKeyClock;
extern s32 gCameraMode;
extern s32 gCameraTargets;
extern s32 gRacerObjs[];
extern s32 gDemoRacer;
extern CameraParams gCameraPreset8;   /* template */
extern CameraParams gCameraTarget[];
extern CameraParams gCameraKeyParams[];
extern CameraParams gCameraSmoothed;
extern void CameraFollow(CameraParams *);
extern u32 *TaskCreate(void (*)(void), u32);
extern void CameraTask(void);

/* Reset the race-start view state: clear the player/mode globals, point the
   camera record cursor at its table, select the start view for the current
   course, copy the 44-byte view template into the three view records and
   start the camera task. The four volatile globals are stored in source
   order in retail (CameraStartDemo declares gCamera/gCameraEasing volatile
   too, and still matches with the other two volatile). */
void CameraStartKeyTrack(void)
{
    gCameraView = 0;
    gViewIndex = 0;
    gCamera = gCameras;
    gCameraEasing = 0;
    gCameraKeyIndex = 0;
    gCameraKeyClock = 0;
    gCameraMode = 7;
    gCameraTargets = gRacerObjs[gDemoRacer];
    gCameraTarget[0] = gCameraPreset8;
    gCameraKeyParams[0] = gCameraPreset8;
    gCameraSmoothed = gCameraPreset8;
    CameraFollow(&gCameraTarget[0]);
    TaskCreate(CameraTask, 0xC000)[5] = 0;
}

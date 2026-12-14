/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_camera.h"
extern u32 gDemoRacer,gDemoSegment,gRacerObjs[],gCameraView,gViewIndex;
extern u32 gCameras[],gCameraTargets;
extern volatile u32 gCamera,gCameraEasing;
extern u32 gCameraKeyIndex,gCameraKeyClock,gCameraMode;
extern CameraParams gCameraKeyParams,gCameraPreset5,gCameraTarget,gCameraPreset0,gCameraSmoothed;
extern void CameraFollow(CameraParams *),TrackSettleSections(void),CameraSnapFollower(void),CameraUpdateFollower(void),CameraTask(void);
extern u32 *TaskCreate(u32,u32);
/* Demo camera setup: view 0 follows the demo racer's object; demo segment 1 plays
   preset 5 as mode 6, segments 2 and 3 use preset 0 in mode 9. Settles the
   track sections, snaps the follower and starts CameraTask for view 0. */
void CameraStartDemo(void)
{
    u32 selected=gRacerObjs[gDemoRacer];
    u32 mode=gDemoSegment;
    u32 *task;
    u32 cameraAddr;
    gCameraView=0;gViewIndex=0;
    cameraAddr=(u32)(unsigned long)gCameras;
    gCamera=cameraAddr;
    gCameraEasing=0;gCameraTargets=selected;
    switch((s32)(mode-1)){
    case 0:
        gCameraKeyIndex=0;gCameraKeyClock=0;gCameraMode=6;
        gCameraKeyParams=gCameraPreset5;gCameraTarget=gCameraPreset5;
        break;
    case 1:case 2:
        gCameraMode=9;gCameraTarget=gCameraPreset0;
        break;
    }
    gCameraSmoothed=gCameraTarget;
    CameraFollow(&gCameraTarget);
    TrackSettleSections();CameraSnapFollower();CameraUpdateFollower();
    task=TaskCreate((u32)(unsigned long)CameraTask,0x8C00);
    task[5]=0;
}

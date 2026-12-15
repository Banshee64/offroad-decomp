/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_camera.h"
#include "offroad_race.h"
/* volatile here as in CameraStartKeyTrack: retail stores these in source order */
extern volatile u32 gCameraEasing;
extern Camera *volatile gCamera;
extern s32 gCameraKeyIndex[], gCameraKeyClock[];
extern CameraParams gCameraPreset5, gCameraPreset0;
extern void TrackSettleSections(void), CameraSnapFollower(void), CameraUpdateFollower(void), CameraTask(void);
/* Demo camera setup: view 0 follows the demo racer's object; demo segment 1 plays
   preset 5 as mode 6, segments 2 and 3 use preset 0 in mode 9. Settles the
   track sections, snaps the follower and starts CameraTask for view 0. */
void CameraStartDemo(void)
{
    RacerBody *selected=gRacerObjs[gDemoRacer];
    u32 mode=gDemoSegment;
    CameraViewTask *task;
    gCameraView=0;gViewIndex=0;
    gCamera=gCameras;
    gCameraEasing=0;gCameraTargets[0]=selected;
    switch((s32)(mode-1)){
    case 0:
        gCameraKeyIndex[0]=0;gCameraKeyClock[0]=0;gCameraMode[0]=6;
        gCameraKeyParams[0]=gCameraPreset5;gCameraTarget[0]=gCameraPreset5;
        break;
    case 1:case 2:
        gCameraMode[0]=9;gCameraTarget[0]=gCameraPreset0;
        break;
    }
    gCameraSmoothed[0]=gCameraTarget[0];
    CameraFollow(&gCameraTarget[0]);
    TrackSettleSections();CameraSnapFollower();CameraUpdateFollower();
    task=TaskCreate(CameraTask,0x8C00);
    task->view=0;
}

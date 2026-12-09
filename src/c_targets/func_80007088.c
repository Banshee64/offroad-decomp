/* kmc-flags: -g */
#include "offroad_dma_matching.h"
/* Only the observed 44-byte copy extent is described here, not field meanings. */
typedef struct {u32 words[11];} RuntimeViewRecord;
extern u32 gDemoRacer,gDemoSegment,gRacerObjs[],gCameraView,gViewIndex;
extern u32 gCameras[],gCameraTargets;
extern volatile u32 gCamera,gCameraEasing;
extern u32 gCameraKeyIndex,gCameraKeyClock,gCameraMode;
extern RuntimeViewRecord gCameraKeyParams,gCameraPreset5,gCameraTarget,gCameraPreset0,gCameraSmoothed;
extern void CameraFollow(RuntimeViewRecord *),TrackSettleSections(void),CameraSnapFollower(void),CameraUpdateFollower(void),CameraTask(void);
extern u32 *TaskCreate(u32,u32);
void CameraStartDemo(void)
{
    u32 selected=gRacerObjs[gDemoRacer];
    u32 mode=gDemoSegment;
    u32 *task;
    u32 address;
    gCameraView=0;gViewIndex=0;
    address=(u32)(unsigned long)gCameras;
    gCamera=address;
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

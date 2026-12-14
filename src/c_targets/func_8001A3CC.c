/* kmc-flags: -g */
#include "offroad_racer.h"
#include "offroad_camera.h"

extern s32 gCameraModeChoice[];
extern s32 gPlayerRacers[];
extern Racer gRacers[];
extern u32 gPadEnableMask;
extern s32 RacerPlayerIndex(void);
extern CameraViewTask *TaskCreateRaw(void (*)(void), u32);
extern void CameraForceMode4(s32);
extern void CameraPickMode0Task(void);
extern void CameraPickMode2Task(void);
extern void CameraPickMode1Task(void);

/* Start the task matching slot state gCameraModeChoice[slot] (state 4 is handled
   directly), then set gPadEnableMask flags unless the player's racer has flag 8. */
void RacerRestoreCameraMode(void)
{
    s32 slot = RacerPlayerIndex();
    CameraViewTask *task;

    switch (gCameraModeChoice[slot]) {
    case 0:
        task = TaskCreateRaw(CameraPickMode0Task, 0xC00);
        task->view = slot;
        break;
    case 2:
        task = TaskCreateRaw(CameraPickMode2Task, 0xC00);
        task->view = slot;
        break;
    case 4:
        CameraForceMode4(slot);
        break;
    default:
        task = TaskCreateRaw(CameraPickMode1Task, 0xC00);
        task->view = slot;
        break;
    }
    if (!(gRacers[gPlayerRacers[slot]].flags & 8)) {
        gPadEnableMask |= 0x40700000;
    }
}

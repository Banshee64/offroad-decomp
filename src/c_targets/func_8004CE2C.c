/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_object.h"
#include "offroad_camera.h"
extern s32 gCameraEasing[];
extern void CameraMode0Wait(u32), TaskExit(void);
/* Switch the task's player (word 5) to camera mode 0 with easing, then wait in
   CameraMode0Wait. */
void CameraMode0Task(void)
{
    u32 index = TASK_CTX(u32)[5];
    gCameraMode[index] = 0;
    gCameraEasing[index] = 1;
    CameraMode0Wait(index);
    TaskExit();
}

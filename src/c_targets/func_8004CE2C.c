/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 *gCurrentTask, gCameraMode[], gCameraEasing[];
extern void CameraMode0Wait(u32), TaskExit(void);
void CameraMode0Task(void)
{
    u32 index = gCurrentTask[5];
    gCameraMode[index] = 0;
    gCameraEasing[index] = 1;
    CameraMode0Wait(index);
    TaskExit();
}

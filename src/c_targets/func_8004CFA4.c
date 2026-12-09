/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 gCameraMode[], gCameraEasing[], gObjFlagCameraSettled;
extern u32 *gCameraTargets[];
extern void TaskExit(void);
void CameraSetMode(u32 mode, u32 index)
{
    if (gCameraMode[index] == mode) gCameraEasing[index] = 0;
    else gCameraEasing[index] = 1;
    gCameraMode[index] = mode;
    gCameraTargets[index][5] &= ~gObjFlagCameraSettled;
    TaskExit();
}

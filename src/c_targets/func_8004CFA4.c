/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 gCameraMode[], gCameraEasing[], gObjFlagCameraSettled;
extern u32 *gCameraTargets[];
extern void TaskExit(void);
/* Set player index's camera mode (easing in unless it already is that mode),
   clear its camera target's settled flag and exit the task. */
void CameraSetMode(u32 mode, u32 index)
{
    if (gCameraMode[index] == mode) gCameraEasing[index] = 0;
    else gCameraEasing[index] = 1;
    gCameraMode[index] = mode;
    gCameraTargets[index][5] &= ~gObjFlagCameraSettled;
    TaskExit();
}

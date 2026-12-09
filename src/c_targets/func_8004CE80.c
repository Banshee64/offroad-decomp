/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gCameraMode[], gCameraEasing[], gObjFlagCameraSettled;
extern u32 *gCameraTargets[];
extern void TaskWait(s32, s32), TaskExit(void);
void CameraMode0Wait(u32 index)
{
    do {
        TaskWait(0, 1);
        if (gCameraMode[index]) goto done;
    } while (gCameraEasing[index]);
    gCameraTargets[index][5] |= gObjFlagCameraSettled;
done:
    TaskExit();
}

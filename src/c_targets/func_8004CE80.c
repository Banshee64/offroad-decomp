/* kmc-flags: -g */
#include "offroad_scene.h"
extern u32 gCameraMode[], gCameraEasing[], gObjFlagCameraSettled;
extern RacerBody *gCameraTargets[];
extern void TaskWait(s32, s32), TaskExit(void);
/* Wait frame by frame until player index's camera has eased in (then mark its
   camera target settled) or its mode changes; then exit the task. */
void CameraMode0Wait(u32 index)
{
    do {
        TaskWait(0, 1);
        if (gCameraMode[index]) goto done; /* skips the settle step; TaskExit is shared */
    } while (gCameraEasing[index]);
    gCameraTargets[index]->flags |= gObjFlagCameraSettled;
done:
    TaskExit();
}

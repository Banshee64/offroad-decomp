/* kmc-flags: -g */
#include "offroad_scene.h"
#include "offroad_camera.h"
extern s32 gCameraEasing[];
extern void TaskExit(void);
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

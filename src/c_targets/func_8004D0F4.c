#include "offroad_types.h"
extern u32 *gCameraTargets[];
extern u32 gCameraMode[], gCameraModeChoice[], gCameraEasing[], gObjFlagCameraSettled;
extern u8 gCabinetLamps;
/* Put player slot's camera straight into mode 4 (also the stored choice), easing
   in, with the cabinet lamp bits cleared and the target's settled flag cleared. */
void CameraForceMode4(u32 slot)
{
    u32 *object = gCameraTargets[slot];
    gCameraMode[slot] = 4;
    gCameraModeChoice[slot] = 4;
    gCameraEasing[slot] = 1;
    gCabinetLamps &= 0xf1;
    object[5] &= ~gObjFlagCameraSettled;
}

#include "offroad_types.h"
extern u32 *gCameraTargets[];
extern u32 gCameraMode[], D_800D52D8[], gCameraEasing[], D_8007F974;
extern u8 D_80094960;
void CameraForceMode4(u32 slot)
{
    u32 *object = gCameraTargets[slot];
    gCameraMode[slot] = 4;
    D_800D52D8[slot] = 4;
    gCameraEasing[slot] = 1;
    D_80094960 &= 0xf1;
    object[5] &= ~D_8007F974;
}

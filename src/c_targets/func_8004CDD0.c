/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern u8 gCabinetLamps;
extern s32 gCameraModeChoice[];
extern void CameraMode0Task(void);
extern void TaskExit(void);

void CameraPickMode0Task(void)
{
    gCabinetLamps = (gCabinetLamps & 0xF1) | 2;
    gCameraModeChoice[gCurrentTask[5]] = 0;
    CameraMode0Task();
    TaskExit();
}

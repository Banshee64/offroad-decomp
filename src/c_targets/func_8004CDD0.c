/* kmc-flags: -g */
#include "offroad_object.h"
extern PlayerTask *gCurrentTask; /* current scheduler context */
extern u8 gCabinetLamps;
extern s32 gCameraModeChoice[];
extern void CameraMode0Task(void);
extern void TaskExit(void);

/* Camera-pick task, mode 0: set the cabinet lamp bits to 2, store choice 0 for
   the task's player and run CameraMode0Task. */
void CameraPickMode0Task(void)
{
    gCabinetLamps = (gCabinetLamps & 0xF1) | 2;
    gCameraModeChoice[gCurrentTask->player] = 0;
    CameraMode0Task();
    TaskExit();
}

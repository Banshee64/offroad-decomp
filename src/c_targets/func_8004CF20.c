/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 *gCurrentTask;
extern u8 gCabinetLamps;
extern u32 gCameraModeChoice[];
extern void CameraMode1Task(void);
/* Camera-pick task, mode 1: set the cabinet lamp bits to 4, store choice 1 for
   the task's player (word 5) and run CameraMode1Task. */
void CameraPickMode1Task(void)
{
    u32 index = gCurrentTask[5];
    gCabinetLamps = (gCabinetLamps & 0xF1) | 4;
    gCameraModeChoice[index] = 1;
    CameraMode1Task();
}

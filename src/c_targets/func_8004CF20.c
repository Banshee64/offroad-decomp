/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 *gCurrentTask;
extern u8 gCabinetLamps;
extern u32 gCameraModeChoice[];
extern void CameraMode1Task(void);
void CameraPickMode1Task(void)
{
    u32 index = gCurrentTask[5];
    gCabinetLamps = (gCabinetLamps & 0xF1) | 4;
    gCameraModeChoice[index] = 1;
    CameraMode1Task();
}

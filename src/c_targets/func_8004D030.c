/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 *gCurrentTask;
extern u8 gCabinetLamps;
extern u32 gCameraModeChoice[];
extern void CameraMode2Task(void);
void CameraPickMode2Task(void)
{
    u32 index = gCurrentTask[5];
    gCabinetLamps = (gCabinetLamps & 0xF1) | 8;
    gCameraModeChoice[index] = 2;
    CameraMode2Task();
}

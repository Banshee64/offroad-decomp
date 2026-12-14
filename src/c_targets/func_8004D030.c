/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 *gCurrentTask;
extern u8 gCabinetLamps;
extern u32 gCameraModeChoice[];
extern void CameraMode2Task(void);
/* Camera-pick task, mode 2: set the cabinet lamp bits to 8, store choice 2 for
   the task's player (word 5) and run CameraMode2Task. */
void CameraPickMode2Task(void)
{
    u32 index = gCurrentTask[5];
    gCabinetLamps = (gCabinetLamps & 0xF1) | 8;
    gCameraModeChoice[index] = 2;
    CameraMode2Task();
}

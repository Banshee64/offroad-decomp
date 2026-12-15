/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_camera.h"
#include "offroad_race.h"
extern void CameraMode1Task(void);
/* Camera-pick task, mode 1: set the cabinet lamp bits to 4, store choice 1 for
   the task's player (word 5) and run CameraMode1Task. */
void CameraPickMode1Task(void)
{
    u32 index = TASK_CTX(u32)[5];
    gCabinetLamps = (gCabinetLamps & 0xF1) | 4;
    gCameraModeChoice[index] = 1;
    CameraMode1Task();
}

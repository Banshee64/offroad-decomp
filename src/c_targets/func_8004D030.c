/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_camera.h"
#include "offroad_race.h"
extern void CameraMode2Task(void);
/* Camera-pick task, mode 2: set the cabinet lamp bits to 8, store choice 2 for
   the task's player (word 5) and run CameraMode2Task. */
void CameraPickMode2Task(void)
{
    u32 index = TASK_CTX(u32)[5];
    gCabinetLamps = (gCabinetLamps & 0xF1) | 8;
    gCameraModeChoice[index] = 2;
    CameraMode2Task();
}

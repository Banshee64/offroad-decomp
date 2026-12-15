/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_object.h"
extern void CameraSetMode(u32, u32);
/* Switch the task's player (word 5) to camera mode 1. */
void CameraMode1Task(void)
{
    CameraSetMode(1, TASK_CTX(u32)[5]);
}

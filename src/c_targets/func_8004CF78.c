/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 *gCurrentTask;
extern void CameraSetMode(u32, u32);
/* Switch the task's player (word 5) to camera mode 1. */
void CameraMode1Task(void)
{
    CameraSetMode(1, gCurrentTask[5]);
}

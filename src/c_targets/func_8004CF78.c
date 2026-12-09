/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 *gCurrentTask;
extern void CameraSetMode(u32, u32);
void CameraMode1Task(void)
{
    CameraSetMode(1, gCurrentTask[5]);
}

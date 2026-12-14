/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 *gCurrentTask;
extern u8 gCabinetLamps;
extern void CameraSetMode(u32, u32);
/* Switch the task's player (word 5) to camera mode 4 and clear the cabinet lamp bits. */
void CameraMode4Task(void)
{
    u32 player = gCurrentTask[5];
    gCabinetLamps &= 0xf1;
    CameraSetMode(4, player);
}

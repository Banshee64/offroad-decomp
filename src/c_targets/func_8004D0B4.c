/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_object.h"
#include "offroad_race.h"
extern void CameraSetMode(u32, u32);
/* Switch the task's player (word 5) to camera mode 4 and clear the cabinet lamp bits. */
void CameraMode4Task(void)
{
    u32 player = TASK_CTX(u32)[5];
    gCabinetLamps &= 0xf1;
    CameraSetMode(4, player);
}

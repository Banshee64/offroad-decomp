/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 *gCurrentTask;
extern u8 D_80094960;
extern void CameraSetMode(u32, u32);
void CameraMode4Task(void)
{
    u32 value = gCurrentTask[5];
    D_80094960 &= 0xf1;
    CameraSetMode(4, value);
}

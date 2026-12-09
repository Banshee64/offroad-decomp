/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask;
extern void CameraSetMode(u32, u32);
void CameraMode2Task(void)
{
    CameraSetMode(2, gCurrentTask[5]);
}

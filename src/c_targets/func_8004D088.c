/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask;
extern void CameraSetMode(u32, u32);
/* Switch the task's player (word 5) to camera mode 2. */
void CameraMode2Task(void)
{
    CameraSetMode(2, gCurrentTask[5]);
}

/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
extern void CameraSetMode(u32, u32);
/* Switch the task's player (word 5) to camera mode 2. */
void CameraMode2Task(void)
{
    CameraSetMode(2, TASK_CTX(u32)[5]);
}

/* kmc-flags: -g */
#include "offroad_types.h"
extern void TaskKill(s32);

/* Progression-task destroy helper: release the handle stored at +0x58. */
void ObjKillTask(u32 *task)
{
    TaskKill(task[0x58 / 4]);
}

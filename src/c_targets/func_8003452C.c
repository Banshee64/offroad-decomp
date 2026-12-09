/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern void PlayerSlotCycleStep(void);

/* Scheduler step: set context words 5/6, then continue at PlayerSlotCycleStep. */
void PlayerSlotCycleTask(void)
{
    gCurrentTask[5] = 8;
    gCurrentTask[6] = 0;
    TaskSetNext((u32)PlayerSlotCycleStep, 0);
}

/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
extern void PlayerSlotCycleStep(void);

/* Scheduler step: set context words 5/6, then continue at PlayerSlotCycleStep. */
void PlayerSlotCycleTask(void)
{
    TASK_CTX(u32)[5] = 8;
    TASK_CTX(u32)[6] = 0;
    TaskSetNext((u32)PlayerSlotCycleStep, 0);
}

/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
extern void FinishLoopSoundStep(void);

/* Scheduler step: clear context word 5, then continue at FinishLoopSoundStep. */
void FinishLoopSoundTask(void)
{
    TASK_CTX(u32)[5] = 0;
    TaskSetNext((u32)FinishLoopSoundStep, 0);
}

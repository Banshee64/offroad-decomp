/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern void FinishLoopSoundStep(void);

/* Scheduler step: clear context word 5, then continue at FinishLoopSoundStep. */
void FinishLoopSoundTask(void)
{
    gCurrentTask[5] = 0;
    TaskSetNext((u32)FinishLoopSoundStep, 0);
}

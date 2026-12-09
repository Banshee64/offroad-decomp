/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gRaceTimeLeft;
extern void TaskSetNext(u32 callback, s32 delay);
extern void RaceTimerStep(void);

/* Scheduler step: copy gRaceTimeLeft into context word 5, continue at RaceTimerStep. */
void RaceTimerTask(void)
{
    gCurrentTask[5] = gRaceTimeLeft;
    TaskSetNext((u32)RaceTimerStep, 2);
}

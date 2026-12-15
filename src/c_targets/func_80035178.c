/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
#include "offroad_race.h"
extern void RaceTimerStep(void);

/* Scheduler step: copy gRaceTimeLeft into context word 5, continue at RaceTimerStep. */
void RaceTimerTask(void)
{
    TASK_CTX(u32)[5] = gRaceTimeLeft;
    TaskSetNext((u32)RaceTimerStep, 2);
}

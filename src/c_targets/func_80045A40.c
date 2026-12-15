/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_object.h"
#include "offroad_race.h"
extern void PickupSpawnTask(void);
/* Pickup task start step: clear context word 5, then run PickupSpawnTask once
   the race has started, else come back here next frame (context word 1). */
void PickupWaitTask(void)
{
    u32 *context = TASK_CTX(u32);
    context[5] = 0;
    if (gRaceStarted) TaskSetNext((u32)(unsigned long)PickupSpawnTask, 0);
    else TaskSetNext(context[1], 1);
}

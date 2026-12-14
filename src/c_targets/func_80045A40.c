/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 *gCurrentTask;
extern u32 gRaceStarted;
extern void PickupSpawnTask(void), TaskSetNext(u32, u32);
/* Pickup task start step: clear context word 5, then run PickupSpawnTask once
   the race has started, else come back here next frame (context word 1). */
void PickupWaitTask(void)
{
    u32 *context = gCurrentTask;
    context[5] = 0;
    if (gRaceStarted) TaskSetNext((u32)(unsigned long)PickupSpawnTask, 0);
    else TaskSetNext(context[1], 1);
}

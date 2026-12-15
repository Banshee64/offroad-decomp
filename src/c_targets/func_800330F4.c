/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
#include "offroad_race.h"
extern void PlayerSlotCycleTask(void);
extern void DemoRaceWaitTimer(void);
extern void ClockStartCountdown(void);
extern void RacerRestoreCallbacks(void);

/* Attract-demo race step: once the race has started, start the player-slot
 * cycle task (link play on), the countdown clock and the saved racer
 * callbacks, then wait in DemoRaceWaitTimer. */
void DemoRaceWait(void)
{
    if (gRaceStarted != 0) {
        if (gLinkDisabled == 0) {
            TaskCreate(PlayerSlotCycleTask, 0x8C00);
        }
        ClockStartCountdown();
        RacerRestoreCallbacks();
        TaskSetNext((u32)DemoRaceWaitTimer, 1);
        return;
    }
    TaskSetNext(TASK_CTX(u32)[1], 1);
}

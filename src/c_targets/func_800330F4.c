/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gRaceStarted;
extern s32 gLinkDisabled;
extern void PlayerSlotCycleTask(void);
extern void DemoRaceWaitTimer(void);
extern void ClockStartCountdown(void);
extern void RacerRestoreCallbacks(void);
extern void TaskCreate(void (*callback)(void), u32 mask);
extern void TaskSetNext(u32 callback, s32 delay);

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
    TaskSetNext(gCurrentTask[1], 1);
}

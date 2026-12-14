/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gRaceTimeLeft;
extern s32 gRaceTimeUp;
extern s32 gLinkDisabled;
extern s32 gRaceEndReady;
extern void ClockStop(void);
extern void DemoRaceEnd(void);

/* Attract-demo race step: when the race clock runs out, stop it, flag time
 * up (and race end ready when link play is off) and go to DemoRaceEnd. */
void DemoRaceWaitTimer(void)
{
    if (gRaceTimeLeft != 0) {
        TaskSetNext(gCurrentTask[1], 1);
        return;
    }
    ClockStop();
    gRaceTimeUp = 1;
    if (gLinkDisabled != 0) {
        gRaceEndReady = 1;
    }
    TaskSetNext((u32)DemoRaceEnd, 0);
}

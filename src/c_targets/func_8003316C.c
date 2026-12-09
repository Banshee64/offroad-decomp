/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gRaceTimeLeft;
extern s32 D_8015E5D0;
extern s32 D_80082750;
extern s32 D_800903F4;
extern void ClockStop(void);
extern void DemoRaceEnd(void);

void DemoRaceWaitTimer(void)
{
    if (gRaceTimeLeft != 0) {
        TaskSetNext(gCurrentTask[1], 1);
        return;
    }
    ClockStop();
    D_8015E5D0 = 1;
    if (D_80082750 != 0) {
        D_800903F4 = 1;
    }
    TaskSetNext((u32)DemoRaceEnd, 0);
}

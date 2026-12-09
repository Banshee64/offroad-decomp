/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gTrackTimeLimit;
extern s32 gTrack;
extern s32 gLinkSession;
extern s32 gFreePlay;
extern s32 ArcadeValueGet(s32);
extern void ClockResetTime(s32);
extern void ClockClear(void);
extern void ArcadeStubCount(s32);
extern void HudFreeRaceTask(void);
extern void CountdownShow1(void);
extern void TaskCreate(void (*callback)(void), u32 mask);
extern void TaskSetNext(u32 callback, s32 delay);

void RaceIntroTask(void)
{
    ClockResetTime(gTrackTimeLimit + ArcadeValueGet(31));
    ClockClear();
    ArcadeStubCount(gTrack * 4 + 180);
    if (gLinkSession != 0) {
        s32 value = ArcadeValueGet(41);

        if ((gFreePlay == 0) && (value != 0)) {
            if (!(gLinkSession < value)) {
                TaskCreate(HudFreeRaceTask, 0x1800);
            }
        }
    } else if (gFreePlay == 0 && ArcadeValueGet(29) != 0) {
        TaskCreate(HudFreeRaceTask, 0x1800);
    }
    TaskSetNext((u32)CountdownShow1, 0);
}

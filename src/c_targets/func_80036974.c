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

/* Race intro task: set the race clock (track limit + arcade value 31), count
 * the track in the arcade counters, start the free-race banner task when the
 * arcade settings allow it (value 41 vs the link session, value 29 alone),
 * then run the countdown (CountdownShow1). */
void RaceIntroTask(void)
{
    ClockResetTime(gTrackTimeLimit + ArcadeValueGet(31));
    ClockClear();
    ArcadeStubCount(gTrack * 4 + 180);
    if (gLinkSession != 0) {
        s32 freeRaceLimit = ArcadeValueGet(41);

        if ((gFreePlay == 0) && (freeRaceLimit != 0)) {
            if (!(gLinkSession < freeRaceLimit)) {
                TaskCreate(HudFreeRaceTask, 0x1800);
            }
        }
    } else if (gFreePlay == 0 && ArcadeValueGet(29) != 0) {
        TaskCreate(HudFreeRaceTask, 0x1800);
    }
    TaskSetNext((u32)CountdownShow1, 0);
}

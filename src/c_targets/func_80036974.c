/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_race.h"
extern s32 gFreePlay;
extern void ClockClear(void);
extern void HudFreeRaceTask(void);
extern void CountdownShow1(void);

/* Race intro task: set the race clock (track limit + the arcade start bonus), count
 * the track in the arcade audits, start the free-race banner task when the
 * arcade settings allow it (linked play or first place),
 * then run the countdown (CountdownShow1). */
void RaceIntroTask(void)
{
    ClockResetTime(gTrackTimeLimit + ArcadeValueGet(ARCADE_START_BONUS_TIME));
    ClockClear();
    ArcadeStubCount(gTrack * 4 + AUDIT_TRACK_STARTS);
    if (gLinkSession != 0) {
        s32 freeRaceLimit = ArcadeValueGet(ARCADE_MULTI_PLAYER_FREE_RACE);

        if ((gFreePlay == 0) && (freeRaceLimit != 0)) {
            if (!(gLinkSession < freeRaceLimit)) {
                TaskCreate(HudFreeRaceTask, 0x1800);
            }
        }
    } else if (gFreePlay == 0 && ArcadeValueGet(ARCADE_FIRST_PLACE_FREE_RACE) != 0) {
        TaskCreate(HudFreeRaceTask, 0x1800);
    }
    TaskSetNext((u32)CountdownShow1, 0);
}

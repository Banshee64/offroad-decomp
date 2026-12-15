/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_racer.h"
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_draw.h"

extern s32 gRaceTimeUp;
extern s32 gRaceEndReady;
extern s32 gTimeUpLocal;
extern s32 gTimeUpAll;
extern void RaceFinishTask(void);

/* Race clock step: below 11 seconds (no player hidden by flag 8) cue the
 * announcer at 10 and beep each second under 4, flag time up at 0 (single
 * player); task word 5 holds the last second seen. In game mode 4, flag race
 * time up and go to RaceFinishTask. */
void RaceTimerStep(void)
{
    u32 hidden;
    u32 count;

    gScreenBlanked = 0;
    if (gGameMode != 4) {
        hidden = gRacers[gPlayerRacers[0]].flags & 8;
        if (gNumPlayers == 2) {
            hidden |= gRacers[gPlayerRacers[1]].flags & 8;
        }
        count = gRaceTimeLeft;
        if (count < TASK_CTX(u32)[5] && ((count < 11) & (hidden == 0))) {
            if (count == 10) {
                gAnnouncerEvents |= 1;
            } else if (count < 4 && gNumPlayers == 1) {
                SoundPlayInOwnSlot(960);
            }
            if (gRaceTimeLeft == 0 && gNumPlayers == 1) {
                gTimeUpLocal = 1;
                if (gLinkSession == 0) {
                    gTimeUpAll = 1;
                }
            }
        }
        TASK_CTX(u32)[5] = gRaceTimeLeft;
        TaskSetNext(TASK_CTX(u32)[1], 1);
    } else {
        gRaceTimeUp = 1;
        if (gLinkSession == 0) {
            gRaceEndReady = 1;
        }
        TaskSetNext((u32)RaceFinishTask, 1);
    }
}

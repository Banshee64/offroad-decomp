/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_draw.h"
extern s32 gLocalRaceStarted;
extern void RaceJudgeLaunchStep(void);

/* Same fade-in as CountdownShow2; when it ends, reset state for the next
   step (RaceJudgeLaunchStep). */
void CountdownShowGo(void)
{
    if ((s32)TASK_CTX(u32)[6] > 0) {
        gCountdownScale += 0.1f;
        if (gCountdownScale > 1.0f) {
            gCountdownScale = 1.0f;
        }
        TASK_CTX(u32)[6] -= gFrameTicks;
        TaskSetNext(TASK_CTX(u32)[1], 1);
        return;
    }
    SoundStopSlot(0);
    SoundPlayInOwnSlot(0x4B0);
    gCountdownSprite = 3;
    gLocalRaceStarted = 1;
    gCountdownScale = 0.1f;
    if (gLinkSession == 0) {
        gRaceStarted = 1;
    }
    TASK_CTX(u32)[5] = gNumRacers - 1;
    TASK_CTX(u32)[6] = 0;
    TASK_CTX(u32)[7] = 60;
    if (gMusicEnabled != 0) {
        gPadEnableMask |= 0x20000;
    }
    gPadInputPressed[0] &= 0xBFFDFFFF;
    gPadInputPressed[1] &= 0xBFFDFFFF;
    TaskSetNext((u32)RaceJudgeLaunchStep, 1);
}

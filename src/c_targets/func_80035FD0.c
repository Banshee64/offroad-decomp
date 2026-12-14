/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_racer.h"
#include "offroad_race.h"

extern RaceCountdownTask *gCurrentTask; /* current scheduler context */
extern s32 gRaceTimeLeft;
extern s32 gPlayerFinished;
extern s32 gNumRacers;
extern Racer gRacers[];
extern s32 gNumHumanRacers;
extern s32 gFrameTicks;
extern s32 gNumPlayers;
extern RaceTime gRaceTime;
extern RaceTime gFinishTime;
extern s32 gSavedCameraModes[];
extern s32 gCameraModeChoice[];
extern s32 gRaceTimeExpired;
extern s32 gTrack;
extern s32 gLinkSession;
extern u32 gPadEnableMask;
extern s32 gGameMode;
extern s32 gRaceEndedByTimeout;
extern void ArcadeStubCount(s32);
extern void TaskSetNext(u32 callback, s32 delay);

/* Race-end countdown task (timer in the task). While counting: aborts
   (clearing flag 0x200 on every record) if gRaceTimeLeft or gPlayerFinished is
   set, sets flag 0x200 on all records at 180, and ends early once all
   gNumHumanRacers finishers have float 0xF0 below 1. When it runs out: silences
   the engines, records the final time, copies gCameraModeChoice to gSavedCameraModes,
   plays the result jingles and switches gGameMode to state 4. */
void RaceEndCountdownTask(void)
{
    s32 i;
    s32 n;

    if (gCurrentTask->timer > 0) {
        if (gRaceTimeLeft != 0 || gPlayerFinished != 0) {
            for (i = 0; i < gNumRacers; i++) {
                gRacers[i].flags &= ~0x200;
            }
            TaskSetNext(gCurrentTask->callback, -1);
            return;
        }
        if (gCurrentTask->timer == 180) {
            for (i = 0; i < gNumRacers; i++) {
                gRacers[i].flags |= 0x200;
            }
        }
        n = 0;
        for (i = 0; i < gNumRacers; i++) {
            if ((gRacers[i].flags & 1) && gRacers[i].speed < 1.0f) {
                n++;
            }
        }
        if (n == gNumHumanRacers) {
            gCurrentTask->timer = 0;
        }
        gCurrentTask->timer -= gFrameTicks;
        TaskSetNext(gCurrentTask->callback, 1);
        return;
    }
    for (i = 0; i < gNumPlayers; i++) {
        SoundUpdateEngine(0, 0, 0, i);
    }
    SoundStopPlayer(2);
    gFinishTime.minutes = gRaceTime.minutes;
    gFinishTime.seconds = gRaceTime.seconds;
    gFinishTime.hundredths = gRaceTime.hundredths;
    for (i = 0; i < gNumPlayers; i++) {
        gSavedCameraModes[i] = gCameraModeChoice[i];
    }
    gRaceTimeExpired = 1;
    ArcadeStubCount(120);
    ArcadeStubCount(gTrack * 4 + 183);
    if (gLinkSession != 0) {
        ArcadeStubCount(133);
    } else {
        ArcadeStubCount(129);
    }
    gPadEnableMask &= 0xBF8DFFFF;
    MusicPlay(6);
    gGameMode = 4;
    gRaceEndedByTimeout = 1;
    TaskSetNext(gCurrentTask->callback, -1);
}

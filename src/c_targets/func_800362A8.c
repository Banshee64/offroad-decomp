/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_racer.h"
#include "offroad_race.h"

extern RaceCountdownTask *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern s32 gFinishCountdown;
extern s32 gNumPlayers;
extern s32 gPlayerRacers[];
extern s32 gCameraModeChoice[];
extern Racer gRacers[];
extern RaceTime gRaceTime; /* the race clock */
extern RaceTime gFinishTime;
extern u32 gPadEnableMask;
extern s32 gSavedCameraModes;
extern s32 gRaceEndedByTimeout;
extern s32 gGameMode;
extern void ClockStop(void);
extern void TaskSetNext(u32 callback, s32 delay);

/* Count the task timer down (mirrored in gFinishCountdown); when done, stop the
   sounds, snapshot the clock for the single-player case and switch to
   state 4. */
void RaceFinishCountdownTask(void)
{
    if (gCurrentTask->timer > 0) {
        s32 remaining = gCurrentTask->timer - gFrameTicks;

        gCurrentTask->timer = remaining;
        gFinishCountdown = remaining;
        TaskSetNext(gCurrentTask->callback, 1);
        return;
    }
    ClockStop();
    if (gNumPlayers == 1) {
        if (!(gRacers[gPlayerRacers[0]].flags & 8)) {
            SoundUpdateEngine(0, 0, 0, 0);
            SoundStopPlayer(2);
            gFinishTime.minutes = gRaceTime.minutes;
            gFinishTime.seconds = gRaceTime.seconds;
            gFinishTime.hundredths = gRaceTime.hundredths;
            gPadEnableMask &= 0xBF8DFFFF;
            gSavedCameraModes = gCameraModeChoice[0];
            MusicPlay(6);
        }
    } else {
        SoundUpdateEngine(0, 0, 0, 0);
        SoundUpdateEngine(0, 0, 0, 1);
        SoundStopPlayer(2);
    }
    gRaceEndedByTimeout = 0;
    gGameMode = 4;
    TaskSetNext(gCurrentTask->callback, -1);
}

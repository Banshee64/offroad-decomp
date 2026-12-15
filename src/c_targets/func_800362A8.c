/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_racer.h"
#include "offroad_race.h"
#include "offroad_camera.h"

extern s32 gFinishCountdown;
extern s32 gRaceEndedByTimeout;
extern void ClockStop(void);

/* Count the task timer down (mirrored in gFinishCountdown); when done, stop the
   sounds, snapshot the clock for the single-player case and switch to
   state 4. */
void RaceFinishCountdownTask(void)
{
    if (TASK_CTX(RaceCountdownTask)->timer > 0) {
        s32 remaining = TASK_CTX(RaceCountdownTask)->timer - gFrameTicks;

        TASK_CTX(RaceCountdownTask)->timer = remaining;
        gFinishCountdown = remaining;
        TaskSetNext(TASK_CTX(RaceCountdownTask)->callback, 1);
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
            gSavedCameraModes[0] = gCameraModeChoice[0];
            MusicPlay(6);
        }
    } else {
        SoundUpdateEngine(0, 0, 0, 0);
        SoundUpdateEngine(0, 0, 0, 1);
        SoundStopPlayer(2);
    }
    gRaceEndedByTimeout = 0;
    gGameMode = 4;
    TaskSetNext(TASK_CTX(RaceCountdownTask)->callback, -1);
}

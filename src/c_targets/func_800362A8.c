/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    u32 flags;
    u8 unk4[0x2F4 - 4];
} Record80103BF0; /* 0x2F4 bytes */

extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern s32 gFinishCountdown;
extern s32 gNumPlayers;
extern s32 gPlayerRacers[];
extern s32 gCameraModeChoice[];
extern Record80103BF0 gRacers[];
extern u32 gRaceTime; /* clock: minutes */
extern u32 D_800962FC; /* seconds */
extern u32 D_80096300; /* hundredths */
extern u32 gFinishTime;
extern u32 D_80092948;
extern u32 D_8009294C;
extern u32 gPadEnableMask;
extern s32 gSavedCameraModes;
extern s32 gRaceEndedByTimeout;
extern s32 gGameMode;
extern void ClockStop(void);
extern void TaskSetNext(u32 callback, s32 delay);

/* Count context word 5 down (mirrored in gFinishCountdown); when done, stop the
   sounds, snapshot the clock for the single-player case and switch to
   state 4. */
void RaceFinishCountdownTask(void)
{
    if ((s32)gCurrentTask[5] > 0) {
        s32 remaining = gCurrentTask[5] - gFrameTicks;

        gCurrentTask[5] = remaining;
        gFinishCountdown = remaining;
        TaskSetNext(gCurrentTask[1], 1);
        return;
    }
    ClockStop();
    if (gNumPlayers == 1) {
        if (!(gRacers[gPlayerRacers[0]].flags & 8)) {
            SoundUpdateEngine(0, 0, 0, 0);
            SoundStopPlayer(2);
            gFinishTime = gRaceTime;
            D_80092948 = D_800962FC;
            D_8009294C = D_80096300;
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
    TaskSetNext(gCurrentTask[1], -1);
}

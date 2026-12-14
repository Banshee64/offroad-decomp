/* kmc-flags: -g */
#include "offroad_sound.h"
extern s32 gTrack;
extern s32 gLocalRaceStarted;
extern s32 gLinkDisabled;
extern s32 gRaceStarted;
extern void FrameCountersReset(void);
extern void TaskSetNext(u32 callback, s32 delay);
extern void DemoRaceWait(void);

/* Attract-demo race task, first step: reset the frame counters, start the
 * track's music, mark the local race started (and the race too when link
 * play is off), then wait in DemoRaceWait. */
void DemoRaceMusicTask(void)
{
    FrameCountersReset();
    MusicForceTrack(gTrack);
    gLocalRaceStarted = 1;
    if (gLinkDisabled != 0) {
        gRaceStarted = 1;
    }
    TaskSetNext((u32)DemoRaceWait, 1);
}

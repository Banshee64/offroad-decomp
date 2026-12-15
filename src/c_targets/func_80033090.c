/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_race.h"
#include "offroad_os.h"
extern s32 gLocalRaceStarted;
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

/* kmc-flags: -g */
#include "offroad_sound.h"
extern s32 gTrack;
extern s32 D_80095998;
extern s32 D_80082750;
extern s32 gRaceStarted;
extern void FrameCountersReset(void);
extern void TaskSetNext(u32 callback, s32 delay);
extern void DemoRaceWait(void);

void DemoRaceMusicTask(void)
{
    FrameCountersReset();
    MusicForceTrack(gTrack);
    D_80095998 = 1;
    if (D_80082750 != 0) {
        gRaceStarted = 1;
    }
    TaskSetNext((u32)DemoRaceWait, 1);
}

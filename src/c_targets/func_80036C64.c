/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern s32 gCountdownSprite;
extern s32 D_80095998;
extern s32 D_80105D84;
extern s32 gRaceStarted;
extern s32 gNumRacers;
extern u32 D_8006D068;
extern volatile u32 gPadInputPressed[2];
extern float gCountdownScale;
extern void TaskSetNext(u32 callback, s32 delay);
extern void RaceJudgeLaunchStep(void);

/* Same fade-in as CountdownShow2; when it ends, reset state for the next
   step (RaceJudgeLaunchStep). */
void CountdownShowGo(void)
{
    if ((s32)gCurrentTask[6] > 0) {
        gCountdownScale += 0.1f;
        if (gCountdownScale > 1.0f) {
            gCountdownScale = 1.0f;
        }
        gCurrentTask[6] -= gFrameTicks;
        TaskSetNext(gCurrentTask[1], 1);
        return;
    }
    SoundStopSlot(0);
    SoundPlayInOwnSlot(0x4B0);
    gCountdownSprite = 3;
    D_80095998 = 1;
    gCountdownScale = 0.1f;
    if (D_80105D84 == 0) {
        gRaceStarted = 1;
    }
    gCurrentTask[5] = gNumRacers - 1;
    gCurrentTask[6] = 0;
    gCurrentTask[7] = 60;
    if (gMusicEnabled != 0) {
        D_8006D068 |= 0x20000;
    }
    gPadInputPressed[0] &= 0xBFFDFFFF;
    gPadInputPressed[1] &= 0xBFFDFFFF;
    TaskSetNext((u32)RaceJudgeLaunchStep, 1);
}

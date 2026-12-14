/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gCameraMode[];
extern s32 gNumPlayers;
extern volatile u32 gPadInputPressed[2];
extern u32 gPadEnableMask;
extern s32 gRaceHudActive;
extern s32 gCountdownSprite;
extern float gCountdownScale;
extern s32 RandUpTo(s32);
extern void TaskSetNext(u32 callback, s32 delay);
extern void CountdownShow2(void);

/* Countdown, first step: wait until no player camera is in an intro mode (>=
 * 3), then enable the race pad bits, pick a random 85-114 tick hold in task
 * word 6, play sound 1182, show countdown sprite 1 and go to CountdownShow2. */
void CountdownShow1(void)
{
    if (gCameraMode[0] >= 3) {
        TaskSetNext(gCurrentTask[1], 1);
        return;
    }
    if (gNumPlayers == 2 && gCameraMode[1] >= 3) {
        TaskSetNext(gCurrentTask[1], 1);
        return;
    }
    gRaceHudActive = 1;
    gPadInputPressed[0] &= 0xFF8FFFFF;
    gPadEnableMask |= 0x700000;
    gPadInputPressed[1] &= 0xFF8FFFFF;
    gCurrentTask[6] = RandUpTo(30) + 85;
    SoundPlayInOwnSlot(1182);
    gCountdownSprite = 1;
    gCountdownScale = 0.1f;
    TaskSetNext((u32)CountdownShow2, 0);
}

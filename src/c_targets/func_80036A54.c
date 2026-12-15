/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_racer.h"
#include "offroad_object.h"
#include "offroad_camera.h"
#include "offroad_race.h"
#include "offroad_draw.h"
extern void CountdownShow2(void);

/* Countdown, first step: wait until no player camera is in an intro mode (>=
 * 3), then enable the race pad bits, pick a random 85-114 tick hold in task
 * word 6, play sound 1182, show countdown sprite 1 and go to CountdownShow2. */
void CountdownShow1(void)
{
    if (gCameraMode[0] >= 3) {
        TaskSetNext(TASK_CTX(u32)[1], 1);
        return;
    }
    if (gNumPlayers == 2 && gCameraMode[1] >= 3) {
        TaskSetNext(TASK_CTX(u32)[1], 1);
        return;
    }
    gRaceHudActive = 1;
    gPadInputPressed[0] &= 0xFF8FFFFF;
    gPadEnableMask |= 0x700000;
    gPadInputPressed[1] &= 0xFF8FFFFF;
    TASK_CTX(u32)[6] = RandUpTo(30) + 85;
    SoundPlayInOwnSlot(1182);
    gCountdownSprite = 1;
    gCountdownScale = 0.1f;
    TaskSetNext((u32)CountdownShow2, 0);
}

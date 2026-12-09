/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern s32 gCountdownSprite;
extern float gCountdownScale;
extern void TaskSetNext(u32 callback, s32 delay);
extern void CountdownShowGo(void);

/* While context word 6 is positive: raise gCountdownScale by 0.1 (capped at 1.0)
   and count word 6 down. Otherwise restart the fade at 0.1 and continue at
   CountdownShowGo. */
void CountdownShow2(void)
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
    SoundPlayInOwnSlot(0x4A7);
    gCountdownSprite = 2;
    gCountdownScale = 0.1f;
    gCurrentTask[6] += 85;
    TaskSetNext((u32)CountdownShowGo, 0);
}

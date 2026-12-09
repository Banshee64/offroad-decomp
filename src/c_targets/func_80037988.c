/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern u8 *gSoundSlotsPtr;
extern void TaskSetNext(u32 callback, s32 delay);

/* Keep the handle in context word 5 only while its record id (s16 at +2 of a
   16-byte entry) is 0x1B3; otherwise (re)create it, then resume word 1. */
void FinishLoopSoundStep(void)
{
    u32 handle = gCurrentTask[5];

    if (handle != 0 && *(s16 *)(gSoundSlotsPtr + handle * 16 + 2) != 0x1B3) {
        gCurrentTask[5] = 0;
    }
    if (gCurrentTask[5] == 0) {
        gCurrentTask[5] = SoundPlayScaled(0x1B3, 0xB0, 1.0f);
    }
    TaskSetNext(gCurrentTask[1], 1);
}

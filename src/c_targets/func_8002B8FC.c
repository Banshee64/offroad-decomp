/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);

/* Release the handle in context word 6 (if any), then return to the callback in word 1. */
void ObjFlySoundStop(void)
{
    u32 handle = gCurrentTask[6];

    if (handle != 0) {
        SoundStopSlot(handle);
    }
    TaskSetNext(gCurrentTask[1], -1);
}

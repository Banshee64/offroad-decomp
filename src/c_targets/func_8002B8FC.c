/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"

/* Release the handle in context word 6 (if any), then return to the callback in word 1. */
void ObjFlySoundStop(void)
{
    u32 handle = TASK_CTX(u32)[6];

    if (handle != 0) {
        SoundStopSlot(handle);
    }
    TaskSetNext(TASK_CTX(u32)[1], -1);
}

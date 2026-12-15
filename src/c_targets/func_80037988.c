/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"

/* Keep the context's sound slot handle only while that slot still plays sound
   0x1B3; otherwise (re)start it, then resume the callback. */
void FinishLoopSoundStep(void)
{
    u32 handle = TASK_CTX(SoundLoopTask)->handle;

    if (handle != 0 && gSoundSlotsPtr[handle].id != 0x1B3) {
        TASK_CTX(SoundLoopTask)->handle = 0;
    }
    if (TASK_CTX(SoundLoopTask)->handle == 0) {
        TASK_CTX(SoundLoopTask)->handle = SoundPlayScaled(0x1B3, 0xB0, 1.0f);
    }
    TaskSetNext(TASK_CTX(SoundLoopTask)->callback, 1);
}

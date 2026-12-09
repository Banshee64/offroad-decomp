/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    u8 unk0[0x4];
    u32 callback;
    u8 unk8[0x14 - 0x8];
    u32 handle;
} Ctx;

extern Ctx *gCurrentTask; /* current scheduler context */
extern SoundSlot *gSoundSlotsPtr;
extern void TaskSetNext(u32 callback, s32 delay);

/* Keep the context's sound slot handle only while that slot still plays sound
   0x1B3; otherwise (re)start it, then resume the callback. */
void FinishLoopSoundStep(void)
{
    u32 handle = gCurrentTask->handle;

    if (handle != 0 && gSoundSlotsPtr[handle].id != 0x1B3) {
        gCurrentTask->handle = 0;
    }
    if (gCurrentTask->handle == 0) {
        gCurrentTask->handle = SoundPlayScaled(0x1B3, 0xB0, 1.0f);
    }
    TaskSetNext(gCurrentTask->callback, 1);
}

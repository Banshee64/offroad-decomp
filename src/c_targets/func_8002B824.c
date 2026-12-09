/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjFlySoundWait(void);
/* Scheduler step: store SoundPlayInOwnSlot(0x57) in context word 6, then continue at ObjFlySoundWait. */
void ObjFlySoundTask(void)
{
    gCurrentTask[6] = SoundPlayInOwnSlot(0x57);
    TaskSetNext((u32)ObjFlySoundWait, 0);
}

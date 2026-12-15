/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
extern void ObjFlySoundWait(void);
/* Scheduler step: store SoundPlayInOwnSlot(0x57) in context word 6, then continue at ObjFlySoundWait. */
void ObjFlySoundTask(void)
{
    TASK_CTX(u32)[6] = SoundPlayInOwnSlot(0x57);
    TaskSetNext((u32)ObjFlySoundWait, 0);
}

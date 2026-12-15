/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"

extern void ObjFlyPathStartTask(void);
extern void ObjFlySoundStop(void);

/* Wait while sound slot `handle` still holds sound id 0x57 and an
   ObjFlyPathStartTask task still exists; then continue at ObjFlySoundStop. */
void ObjFlySoundWait(void)
{
    u32 handle = TASK_CTX(ObjFlySoundCtx)->handle;

    if (handle != 0) {
        if (gSoundSlotsPtr[handle].id != 0x57) {
            TaskSetNext(TASK_CTX(ObjFlySoundCtx)->callback, -1);
            return;
        }
    } else {
        TaskSetNext(TASK_CTX(ObjFlySoundCtx)->callback, -1);
        return;
    }
    if (TaskFind(ObjFlyPathStartTask) == 0) {
        TaskSetNext((u32)ObjFlySoundStop, 0);
        return;
    }
    TaskSetNext(TASK_CTX(ObjFlySoundCtx)->callback, 1);
}

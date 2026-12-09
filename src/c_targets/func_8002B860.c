/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern u8 *gSoundSlotsPtr;
extern OffroadSchedulerItem *TaskFind(void *entry);
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjFlyPathStartTask(void);
extern void ObjFlySoundStop(void);

/* Wait while the handle in context word 6 is a 0x57 record and a
   ObjFlyPathStartTask task still exists; then continue at ObjFlySoundStop. */
void ObjFlySoundWait(void)
{
    u32 handle = gCurrentTask[6];

    if (handle != 0) {
        if (*(s16 *)(gSoundSlotsPtr + handle * 16 + 2) != 0x57) {
            TaskSetNext(gCurrentTask[1], -1);
            return;
        }
    } else {
        TaskSetNext(gCurrentTask[1], -1);
        return;
    }
    if (TaskFind(ObjFlyPathStartTask) == 0) {
        TaskSetNext((u32)ObjFlySoundStop, 0);
        return;
    }
    TaskSetNext(gCurrentTask[1], 1);
}

/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    u8 unk0[0x4];
    u32 callback;
    u8 unk8[0x18 - 0x8];
    u32 handle;
} Ctx;

extern Ctx *gCurrentTask; /* current scheduler context */
extern SoundSlot *gSoundSlotsPtr;
extern OffroadSchedulerItem *TaskFind(void *entry);
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjFlyPathStartTask(void);
extern void ObjFlySoundStop(void);

/* Wait while sound slot `handle` still holds sound id 0x57 and an
   ObjFlyPathStartTask task still exists; then continue at ObjFlySoundStop. */
void ObjFlySoundWait(void)
{
    u32 handle = gCurrentTask->handle;

    if (handle != 0) {
        if (gSoundSlotsPtr[handle].id != 0x57) {
            TaskSetNext(gCurrentTask->callback, -1);
            return;
        }
    } else {
        TaskSetNext(gCurrentTask->callback, -1);
        return;
    }
    if (TaskFind(ObjFlyPathStartTask) == 0) {
        TaskSetNext((u32)ObjFlySoundStop, 0);
        return;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}

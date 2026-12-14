/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjDelayedFlyCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjCellFlyWait(void);

/* Snapshot the object's section and slot into the task, clear its slot and flags 0x11. */
void ObjCellFlyTask(void)
{
    SceneObject *object;

    gCurrentTask->dist = 0.0f;
    gCurrentTask->section = OBJ_SECTION(gCurrentTask->obj);
    gCurrentTask->homeSlot = gCurrentTask->obj->slot;
    gCurrentTask->obj->slot = 0;
    object = gCurrentTask->obj;
    object->flags &= ~0x11;
    TaskSetNext((u32)ObjCellFlyWait, 0);
}

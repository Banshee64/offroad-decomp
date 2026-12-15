/* kmc-flags: -g */
#include "offroad_object.h"
extern void ObjCellFlyWait(void);

/* Snapshot the object's section and slot into the task, clear its slot and flags 0x11. */
void ObjCellFlyTask(void)
{
    SceneObject *object;

    TASK_CTX(ObjDelayedFlyCtx)->dist = 0.0f;
    TASK_CTX(ObjDelayedFlyCtx)->section = OBJ_SECTION(TASK_CTX(ObjDelayedFlyCtx)->obj);
    TASK_CTX(ObjDelayedFlyCtx)->homeSlot = TASK_CTX(ObjDelayedFlyCtx)->obj->slot;
    TASK_CTX(ObjDelayedFlyCtx)->obj->slot = 0;
    object = TASK_CTX(ObjDelayedFlyCtx)->obj;
    object->flags &= ~0x11;
    TaskSetNext((u32)ObjCellFlyWait, 0);
}

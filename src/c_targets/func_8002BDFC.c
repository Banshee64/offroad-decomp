/* kmc-flags: -g */
#include "offroad_object.h"
extern void ObjDelayedFlyWait(void);

/* Same as ObjCellFlyTask plus a 40-tick timer. */
void ObjDelayedFlyTask(void)
{
    SceneObject *object;

    TASK_CTX(ObjDelayedFlyCtx)->dist = 0.0f;
    TASK_CTX(ObjDelayedFlyCtx)->section = OBJ_SECTION(TASK_CTX(ObjDelayedFlyCtx)->obj);
    TASK_CTX(ObjDelayedFlyCtx)->homeSlot = TASK_CTX(ObjDelayedFlyCtx)->obj->slot;
    TASK_CTX(ObjDelayedFlyCtx)->obj->slot = 0;
    object = TASK_CTX(ObjDelayedFlyCtx)->obj;
    TASK_CTX(ObjDelayedFlyCtx)->timer = 40;
    object->flags &= ~0x11;
    TaskSetNext((u32)ObjDelayedFlyWait, 0);
}

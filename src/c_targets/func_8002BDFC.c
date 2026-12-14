/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjDelayedFlyCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjDelayedFlyWait(void);

/* Same as ObjCellFlyTask plus a 40-tick timer. */
void ObjDelayedFlyTask(void)
{
    SceneObject *object;

    gCurrentTask->dist = 0.0f;
    gCurrentTask->section = OBJ_SECTION(gCurrentTask->obj);
    gCurrentTask->homeSlot = gCurrentTask->obj->slot;
    gCurrentTask->obj->slot = 0;
    object = gCurrentTask->obj;
    gCurrentTask->timer = 40;
    object->flags &= ~0x11;
    TaskSetNext((u32)ObjDelayedFlyWait, 0);
}

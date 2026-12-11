/* kmc-flags: -g */
#include "offroad_object.h"

extern ObjToppleCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gPathLeaderDone;
extern void ObjToppleDelay(void);

void ObjToppleTask(void)
{
    if (gPathLeaderDone != 0) {
        SceneObject *object = gCurrentTask->obj;

        object->flags &= ~0x11;
        gCurrentTask->section = OBJ_SECTION(gCurrentTask->obj);
        gCurrentTask->speed = 0;
        gCurrentTask->angle = (s32)gCurrentTask->obj->angle[0];
        gCurrentTask->sound = 0;
        gCurrentTask->timer = 58;
        TaskSetNext((u32)ObjToppleDelay, 1);
        return;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}

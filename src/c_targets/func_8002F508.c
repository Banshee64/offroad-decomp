/* kmc-flags: -g */
/* Detach the task's object from it (gObjFlagHasTask, task link) and end the task; the object stays. */
#include "offroad_object.h"
extern SceneTask *gCurrentTask;
extern u32 gObjFlagHasTask;
extern void TaskSetNext(u32,s32);
void ObjDetachExit(void)
{
    SceneTask *context=gCurrentTask;
    SceneObject *object=context->obj;
    object->flags&=~gObjFlagHasTask;
    context->obj->task=0;
    TaskSetNext(context->callback,-1);
}

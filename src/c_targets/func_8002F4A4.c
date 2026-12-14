/* kmc-flags: -g */
/* Detach the task's object from it (gObjFlagHasTask, task link), free the object and end the task. */
#include "offroad_object.h"
extern SceneTask *gCurrentTask;
extern u32 gObjFlagHasTask;
extern void ObjFree(SceneObject *),TaskSetNext(u32,s32);
void ObjRemoveTask(void)
{
    SceneTask *context=gCurrentTask;
    SceneObject *object=context->obj;
    object->flags&=~gObjFlagHasTask;
    context->obj->task=0;
    ObjFree(context->obj);
    TaskSetNext(gCurrentTask->callback,-1);
}

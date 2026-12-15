/* kmc-flags: -g */
/* Detach the task's object from it (gObjFlagHasTask, task link), free the object and end the task. */
#include "offroad_object.h"
void ObjRemoveTask(void)
{
    SceneTask *context=TASK_CTX(SceneTask);
    SceneObject *object=context->obj;
    object->flags&=~gObjFlagHasTask;
    context->obj->task=0;
    ObjFree(context->obj);
    TaskSetNext(TASK_CTX(SceneTask)->callback,-1);
}

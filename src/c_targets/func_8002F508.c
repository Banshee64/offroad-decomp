/* kmc-flags: -g */
/* Detach the task's object from it (gObjFlagHasTask, task link) and end the task; the object stays. */
#include "offroad_object.h"
void ObjDetachExit(void)
{
    SceneTask *context=TASK_CTX(SceneTask);
    SceneObject *object=context->obj;
    object->flags&=~gObjFlagHasTask;
    context->obj->task=0;
    TaskSetNext(context->callback,-1);
}

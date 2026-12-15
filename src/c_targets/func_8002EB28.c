/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_dma_matching.h"
extern void ObjReleaseEnd(void);
/* Detach the object from its task, keep 256 and the object's progress in its
   task and end through ObjReleaseEnd. */
void ObjReleaseBTask(void)
{
    ObjReleaseCtx *context=TASK_CTX(ObjReleaseCtx);
    SceneObject *object=context->obj;
    object->flags&=~gObjFlagHasTask;
    context->obj->task=0;
    context->wait=256;
    context->progress=context->obj->progress;
    TaskSetNext((u32)(unsigned long)ObjReleaseEnd,1);
}

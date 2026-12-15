/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_sound.h"
extern void ObjAwaitApproach(ObjApproachCtx *, SceneObject *);
/* Approach task for the task's object: ObjAwaitApproach with range 6400
   and no sound. */
void ObjApproachSilentTask(void)
{
    ObjApproachCtx *context = TASK_CTX(ObjApproachCtx);
    SceneObject *object = context->obj;
    context->range = 6400;
    context->sound = 0;
    ObjAwaitApproach(context, object);
}

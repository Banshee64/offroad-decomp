/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_sound.h"
extern void ObjAwaitApproach(ObjApproachCtx *, SceneObject *);
/* Approach-sound task for the task's object: ObjAwaitApproach with range
   12800, sound 93 at volume 255. */
void ObjApproachSound93Task(void)
{
    ObjApproachCtx *context = TASK_CTX(ObjApproachCtx);
    SceneObject *object = context->obj;
    context->range = 12800;
    context->sound = 93;
    context->volume = 255;
    ObjAwaitApproach(context, object);
}

/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_sound.h"
extern ObjApproachCtx *gCurrentTask;
extern void ObjAwaitApproach(ObjApproachCtx *, SceneObject *);
/* Approach-sound task for the task's object: ObjAwaitApproach with range
   12800, sound 255 at volume 255. */
void ObjApproachSound255Task(void)
{
    ObjApproachCtx *context = gCurrentTask;
    SceneObject *object = context->obj;
    context->range = 12800;
    context->sound = 255;
    context->volume = 255;
    ObjAwaitApproach(context, object);
}

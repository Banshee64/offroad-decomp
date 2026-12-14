/* kmc-flags: -g */
#include "offroad_object_lifecycle.h"
/* Stop an object's anim and task and push it on the free list. */
void ObjRelease(OffroadListObject *object) {
    if (object->flags & gObjFlagHasAnim) AnimStop(object);
    if (object->flags & gObjFlagHasTask) ObjKillTask(object);
    object->next = gObjFreeList;
    gObjFreeList = object;
}

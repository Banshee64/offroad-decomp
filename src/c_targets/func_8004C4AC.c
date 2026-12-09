/* kmc-flags: -g */
#include "offroad_object_lifecycle.h"
void ObjRelease(OffroadListObject *object) {
    if (object->flags & gObjFlagHasAnim) AnimStop(object);
    if (object->flags & gObjFlagHasTask) ObjKillTask(object);
    object->next = gObjFreeList;
    gObjFreeList = object;
}

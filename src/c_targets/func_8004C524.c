/* kmc-flags: -g */
#include "offroad_object_lifecycle.h"
/* Find object on the secondary list after node, unlink and free it: vehicle
   objects (flag 0x2000) go to gVehObjFreeList; others stop their anim and task,
   go to gObjFreeList and lose gObjFlagActive (pickups, flag 0x400, also lower
   gPickupCount). Flag 0x1000 objects lower their section's object count. */
void ObjFreeFromList(OffroadListObject *object, OffroadListObject *node) {
    OffroadListObject *previous;
    do {
        previous = node;
        node = node->nextSecondary;
        if (!node) goto done;
    } while (node != object);
    if (object->flags & 0x1000) gSectionObjCounts[object->counterIndex]--;
    if (object->flags & 0x2000) {
        previous->nextSecondary = object->nextSecondary;
        object->next = gVehObjFreeList;
        gVehObjFreeList = object;
    } else {
        if (object->flags & 0x400) gPickupCount--;
        if (object->flags & gObjFlagHasAnim) AnimStop(object);
        if (object->flags & gObjFlagHasTask) ObjKillTask(object);
        previous->nextSecondary = object->nextSecondary;
        object->next = gObjFreeList;
        gObjFreeList = object;
        object->flags &= ~gObjFlagActive;
    }
done:
}

/* kmc-flags: -g */
#include "offroad_object_lifecycle.h"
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

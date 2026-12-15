/* kmc-flags: -g */
#include "offroad_object_lifecycle.h"
/* Free an object from whichever list holds it: the active or dormant list
   (stopping its anim and task and leaving its double list), or through
   ObjFreeFromList for the 0x800 linked/unlinked lists, pickups (0x400), the
   0x1000 list or the 0x4000 list. */
void ObjFree(SceneObject *object) {
    SceneObject *node, *previous, *selected;
    if (object->flags & gObjFlagActive) {
        node = gObjActiveSentinel;
    }
    else node = gObjDormantSentinel;
    if (!(object->flags & 0x5400)) {
        if (!(object->flags & 0x800)) {
            do {
                previous = node;
                node = node->next;
                if (!node) return;
            } while (node != object);
            if (object->flags & gObjFlagHasAnim) AnimStop(object);
            if (object->flags & gObjFlagHasTask) ObjKillTask(object);
            if (object->flags & 0x300) ObjDListUnlink((ObjDListNode *)object); /* the object is the list node */
            previous->next = object->next;
            object->next = gObjFreeList;
            gObjFreeList = object;
        } else {
            ObjFreeFromList(object, gObjLinkedListPtr);
            selected = gObjUnlinkedListPtr;
            ObjFreeFromList(object, selected);
        }
    } else if (object->flags & 0x400) {
        selected = gPickupListPtr;
        ObjFreeFromList(object, selected);
    } else if (object->flags & 0x1000) {
        selected = gObjList1000Ptr;
        ObjFreeFromList(object, selected);
    }
    else ObjFreeFromList(object, gObjList4000Ptr);
}

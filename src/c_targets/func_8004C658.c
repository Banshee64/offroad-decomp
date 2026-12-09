/* kmc-flags: -g */
#include "offroad_object_lifecycle.h"
void ObjFree(OffroadListObject *object) {
    OffroadListObject *node, *previous, *selected;
    if (object->flags & gObjFlagActive) {
        node = gObjActiveSentinel;
    }
    else node = gObjDormantSentinel;
    if (!(object->flags & 0x5400)) {
        if (!(object->flags & 0x800)) {
            do {
                previous = node;
                node = node->next;
                if (!node) goto done;
            } while (node != object);
            if (object->flags & D_8007F970) AnimStop(object);
            if (object->flags & gObjFlagHasTask) ObjKillTask(object);
            if (object->flags & 0x300) ObjDListUnlink(object);
            previous->next = object->next;
            object->next = gObjFreeList;
            gObjFreeList = object;
        } else {
            ObjFreeFromList(object, D_8007F868);
            selected = D_8007F86C;
            ObjFreeFromList(object, selected);
        }
    } else if (object->flags & 0x400) {
        selected = D_8007F864;
        ObjFreeFromList(object, selected);
    } else if (object->flags & 0x1000) {
        selected = D_8007F870;
        ObjFreeFromList(object, selected);
    }
    else ObjFreeFromList(object, D_8007F878);
done:
}

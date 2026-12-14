/* kmc-flags: -g */
#include "offroad_object_lifecycle.h"

/* Move `object` from the gObjUnlinkedListPtr secondary list to the head of the
   gObjLinkedListPtr list and return that list's previous head. The miss path
   falls off the end, as retail does (beqz straight to jr ra, v0 unset).
   The return value is the evidence: local-alloc gives the old head v0 only
   through the return-register suggestion; as a void function the two tail
   loads tie and node->listNext takes v0 instead. Callers ignore it. */
SceneObject *ObjListMoveToLinked(SceneObject *object) {
    SceneObject *node, *destination, *previous, *oldNext, *oldDest;

    node = gObjUnlinkedListPtr;
    destination = gObjLinkedListPtr;
loop:
    previous = node;
    node = node->listNext;
    if (node) {
        if (object != node) goto loop; /* a C loop adds a loop exit block */
        oldNext = node->listNext;
        oldDest = destination->listNext;
        previous->listNext = oldNext;
        node->listNext = oldDest;
        destination->listNext = node;
        return oldDest;
    }
}

/* kmc-flags: -g */
#include "offroad_object_lifecycle.h"

/* Move `object` from the D_8007F86C secondary list to the head of the
   D_8007F868 list and return that list's previous head. The miss path
   falls off the end, as retail does (beqz straight to jr ra, v0 unset).
   The return value is the evidence: local-alloc gives the old head v0 only
   through the return-register suggestion; as a void function the two tail
   loads tie and node->nextSecondary takes v0 instead. Callers ignore it. */
OffroadListObject *ObjListMoveToLinked(OffroadListObject *object) {
    OffroadListObject *node, *destination, *previous, *oldNext, *oldDest;

    node = D_8007F86C;
    destination = D_8007F868;
loop:
    previous = node;
    node = node->nextSecondary;
    if (node) {
        if (object != node) goto loop;
        oldNext = node->nextSecondary;
        oldDest = destination->nextSecondary;
        previous->nextSecondary = oldNext;
        node->nextSecondary = oldDest;
        destination->nextSecondary = node;
        return oldDest;
    }
}

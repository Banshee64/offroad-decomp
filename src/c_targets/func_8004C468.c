#include "offroad_object_lifecycle.h"
void func_8004C468(OffroadListObject *object) {
#ifdef OFFROAD_HOST_TEST
    OffroadListObject *node;
    OffroadListObject *destination, *oldNext;
#else
    /* Preserve the original leaf's operand allocation without encoding its body. */
    register OffroadListObject *node __asm__("$5");
    register OffroadListObject *destination __asm__("$6");
    register OffroadListObject *oldNext __asm__("$3");
#endif
    OffroadListObject *oldDestination;
    OffroadListObject *previous;
    node = D_8007F86C;
    destination = D_8007F868;
    do {
        previous = node;
        node = node->nextSecondary;
        if (!node) return;
    } while (object != node);
    oldNext = node->nextSecondary;
    oldDestination = destination->nextSecondary;
    previous->nextSecondary = oldNext;
    node->nextSecondary = oldDestination;
    destination->nextSecondary = node;
}

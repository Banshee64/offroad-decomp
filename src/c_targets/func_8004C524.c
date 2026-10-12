#include "offroad_object_lifecycle.h"
void func_8004C524(OffroadListObject *object, OffroadListObject *node) {
    OffroadListObject *previous;
    do {
        previous = node;
        node = node->nextSecondary;
        if (!node) goto done;
    } while (node != object);
    if (object->flags & 0x1000) D_80082784[object->counterIndex]--;
    if (object->flags & 0x2000) {
        previous->nextSecondary = object->nextSecondary;
        object->next = D_8007F838;
        D_8007F838 = object;
    } else {
        if (object->flags & 0x400) D_800D52D0--;
        if (object->flags & D_8007F970) func_80004278(object);
        if (object->flags & D_8007F96C) func_800284F0(object);
        previous->nextSecondary = object->nextSecondary;
        object->next = D_8007F834;
        D_8007F834 = object;
        object->flags &= ~D_8007F95C;
    }
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

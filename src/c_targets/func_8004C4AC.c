#include "offroad_object_lifecycle.h"
void func_8004C4AC(OffroadListObject *object) {
    if (object->flags & D_8007F970) func_80004278(object);
    if (object->flags & D_8007F96C) func_800284F0(object);
    object->next = D_8007F834;
    D_8007F834 = object;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

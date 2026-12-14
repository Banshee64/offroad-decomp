/* kmc-flags: -g */
#include "offroad_object_lifecycle.h"
/* ObjFreeFromList on the 0x2000 object list. */
void ObjFreeFromList2000(OffroadListObject *object) {
    ObjFreeFromList(object, gObjList2000Ptr);
}

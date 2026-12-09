/* kmc-flags: -g */
#include "offroad_object_lifecycle.h"
void ObjFreeFromList2000(OffroadListObject *object) {
    ObjFreeFromList(object, gObjList2000Ptr);
}

/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_object.h"
/* Relink pass over the pickup list on axis (ObjListRelink, no skip mask). */
void ObjRelinkPickups(s32 axis)
{
    ObjListRelink(0, (SceneObject *)gPickupList, axis); /* the sentinel is read as a list head object */
}

/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_object.h"
extern u32 gObjList4000[];
/* Relink pass over gObjList4000 on axis (ObjListRelink, no skip mask). */
void ObjRelinkList4000(s32 axis)
{
    ObjListRelink(0, (SceneObject *)gObjList4000, axis); /* the sentinel is read as a list head object */
}

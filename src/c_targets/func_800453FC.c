/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
extern u32 gObjList2000[];
/* Relink pass over gObjList2000 on axis (ObjListRelink, no skip mask). */
void ObjRelinkList2000(s32 axis)
{
    ObjListRelink(0, (SceneObject *)gObjList2000, axis); /* the sentinel is read as a list head object */
}

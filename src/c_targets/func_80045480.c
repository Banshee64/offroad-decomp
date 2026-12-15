/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_object.h"
extern u32 gObjRelinkSkipMask;
/* Relink pass over gObjChildLinked on axis, skipping gObjRelinkSkipMask records
   (ObjRelinkChildrenSel handles those). */
void ObjRelinkChildren(s32 axis)
{
    ObjListRelink(gObjRelinkSkipMask, (SceneObject *)gObjChildLinked, axis); /* the sentinel is read as a list head object */
}

/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gObjList2000[];
extern void ObjListRelink(u32, u32 *, s32);
/* Relink pass over gObjList2000 on axis (ObjListRelink, no skip mask). */
void ObjRelinkList2000(s32 axis)
{
    ObjListRelink(0, gObjList2000, axis);
}

/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 gObjList4000[];
extern void ObjListRelink(u32, u32 *, s32);
/* Relink pass over gObjList4000 on axis (ObjListRelink, no skip mask). */
void ObjRelinkList4000(s32 axis)
{
    ObjListRelink(0, gObjList4000, axis);
}

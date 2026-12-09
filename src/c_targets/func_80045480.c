/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 gObjChildLinked[], gObjRelinkSkipMask;
extern void ObjListRelink(u32, u32 *, s32);
void ObjRelinkChildren(s32 axis)
{
    ObjListRelink(gObjRelinkSkipMask, gObjChildLinked, axis);
}

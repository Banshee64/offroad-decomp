/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 D_800970B0[], D_8007F994;
extern void ObjListRelink(u32, u32 *, s32);
void ObjRelinkChildren(s32 axis)
{
    ObjListRelink(D_8007F994, D_800970B0, axis);
}

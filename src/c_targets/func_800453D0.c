/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 D_800970C4[];
extern void ObjListRelink(u32, u32 *, s32);
void ObjRelinkList4000(s32 axis)
{
    ObjListRelink(0, D_800970C4, axis);
}

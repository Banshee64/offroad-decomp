/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_80095988[];
extern void ObjListRelink(u32, u32 *, s32);
void ObjRelinkList2000(s32 axis)
{
    ObjListRelink(0, D_80095988, axis);
}

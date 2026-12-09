/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 gPickupList[];
extern void ObjListRelink(u32, u32 *, s32);
void ObjRelinkPickups(s32 axis)
{
    ObjListRelink(0, gPickupList, axis);
}

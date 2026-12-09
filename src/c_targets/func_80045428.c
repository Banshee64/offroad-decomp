/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gTrackObjSentinel[];
extern void ObjListRelink(u32, u32 *, s32);
void ObjRelinkList1000(s32 axis)
{
    ObjListRelink(0, gTrackObjSentinel, axis);
}

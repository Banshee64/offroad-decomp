/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 *gObjList1000Ptr;
extern void ObjSubListFreeTagged(u32 *, u32, u32);

/* Free the tagged objects (tag & mask == id) on the 0x1000 list. */
void ObjFreeTagged1000(u32 id, u32 mask)
{
    ObjSubListFreeTagged(gObjList1000Ptr, id, mask);
}

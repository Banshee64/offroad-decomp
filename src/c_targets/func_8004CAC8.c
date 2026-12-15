/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_object.h"

/* Free the tagged objects (tag & mask == id) on the 0x1000 list. */
void ObjFreeTagged1000(u32 id, u32 mask)
{
    ObjSubListFreeTagged(gObjList1000Ptr, id, mask);
}

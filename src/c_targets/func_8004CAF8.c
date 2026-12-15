/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_object.h"

/* Free the tagged objects (tag & mask == id) on the pickup (0x400) list. */
void ObjFreeTagged400(u32 id, u32 mask)
{
    ObjSubListFreeTagged(gPickupListPtr, id, mask);
}

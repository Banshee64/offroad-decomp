/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 *gPickupListPtr;
extern void ObjSubListFreeTagged(u32 *, u32, u32);

/* Free the tagged objects (tag & mask == id) on the pickup (0x400) list. */
void ObjFreeTagged400(u32 id, u32 mask)
{
    ObjSubListFreeTagged(gPickupListPtr, id, mask);
}

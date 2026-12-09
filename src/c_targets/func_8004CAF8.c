/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 *gPickupListPtr;
extern void ObjSubListFreeTagged(u32 *, u32, u32);

void ObjFreeTagged400(u32 id, u32 mask)
{
    ObjSubListFreeTagged(gPickupListPtr, id, mask);
}

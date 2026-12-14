/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern void ObjFreeTagged800(u32, u32), ObjFreeTagged1000(u32, u32);
extern void ObjFreeTaggedDormant(u32, u32), ObjFreeTaggedActive(u32, u32);

/* Free every object whose tag & mask == id, from all four tagged lists. */
void ObjFreeTagged(u32 id, u32 mask)
{
    ObjFreeTagged800(id, mask);
    ObjFreeTagged1000(id, mask);
    ObjFreeTaggedDormant(id, mask);
    ObjFreeTaggedActive(id, mask);
}

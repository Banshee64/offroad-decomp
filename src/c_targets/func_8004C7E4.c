/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern void ObjFreeTagged800(u32, u32), ObjFreeTagged1000(u32, u32);
extern void ObjFreeTaggedMain(u32, u32), ObjFreeTaggedDrawn(u32, u32);

void ObjFreeTagged(u32 id, u32 mask)
{
    ObjFreeTagged800(id, mask);
    ObjFreeTagged1000(id, mask);
    ObjFreeTaggedMain(id, mask);
    ObjFreeTaggedDrawn(id, mask);
}

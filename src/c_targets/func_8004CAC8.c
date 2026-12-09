/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 *D_8007F870;
extern void ObjSubListFreeTagged(u32 *, u32, u32);

void ObjFreeTagged1000(u32 id, u32 mask)
{
    ObjSubListFreeTagged(D_8007F870, id, mask);
}

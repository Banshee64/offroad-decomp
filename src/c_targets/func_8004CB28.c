/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_8007F868, *D_8007F86C;
extern void ObjSubListFreeTagged(u32 *, u32, u32);

void ObjFreeTagged800(u32 id, u32 mask)
{
    ObjSubListFreeTagged(D_8007F868, id, mask);
    ObjSubListFreeTagged(D_8007F86C, id, mask);
}

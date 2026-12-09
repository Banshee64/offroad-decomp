/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gObjLinkedListPtr, *gObjUnlinkedListPtr;
extern void ObjSubListFreeTagged(u32 *, u32, u32);

void ObjFreeTagged800(u32 id, u32 mask)
{
    ObjSubListFreeTagged(gObjLinkedListPtr, id, mask);
    ObjSubListFreeTagged(gObjUnlinkedListPtr, id, mask);
}

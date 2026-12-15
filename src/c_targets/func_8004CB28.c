/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"

/* Free the tagged objects (tag & mask == id) on the linked and unlinked 0x800 lists. */
void ObjFreeTagged800(u32 id, u32 mask)
{
    ObjSubListFreeTagged(gObjLinkedListPtr, id, mask);
    ObjSubListFreeTagged(gObjUnlinkedListPtr, id, mask);
}

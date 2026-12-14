/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gObjActiveSentinel;
extern u32 gObjFreeList, gObjFlagPersistent, gObjFlagHasAnim, gObjFlagHasTask, gObjFlagActive;
extern void AnimStop(u32 *), ObjKillTask(u32 *), ObjDListUnlink(u32 *);

/* Free every active object whose tag & mask == id, unless it is gObjFlagPersistent. */
void ObjFreeTaggedActive(u32 id, u32 mask)
{
    u32 *current = gObjActiveSentinel;
    u32 *previous;
    u32 *retired;

    for (;;) {
        previous = current;
        current = (u32 *)(unsigned long)current[0];
        if (!current) {
            return;
        }
        for (;;) {
            u32 flags;
            u32 old_free;

            retired = current;
            if ((current[6] & mask) != id) {
                break;
            }
            flags = current[5];
            if (flags & gObjFlagPersistent) {
                break;
            }
            if (flags & gObjFlagHasAnim) AnimStop(current);
            if (current[5] & gObjFlagHasTask) ObjKillTask(current);
            if (current[5] & 0x300) ObjDListUnlink(current);
            current[5] &= ~gObjFlagActive;
            current = (u32 *)(unsigned long)current[0];
            old_free = gObjFreeList;
            gObjFreeList = (u32)(unsigned long)retired;
            previous[3] = (u32)(unsigned long)current;
            previous[0] = (u32)(unsigned long)current;
            retired[0] = old_free;
            if (!current) {
                return;
            }
        }
    }
}

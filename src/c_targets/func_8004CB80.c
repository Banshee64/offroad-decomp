/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gObjDormantSentinel;
extern u32 gObjFreeList, gObjFlagPersistent, gObjFlagHasAnim, gObjFlagHasTask;
extern void AnimStop(u32 *), ObjKillTask(u32 *), ObjDListUnlink(u32 *);

/* Free every dormant object whose tag & mask == id, unless it is gObjFlagPersistent. */
void ObjFreeTaggedDormant(u32 id, u32 mask)
{
    u32 *current = gObjDormantSentinel;
    u32 *previous;
    u32 *retired;

    for (;;) {
        previous = current;
        current = (u32 *)(unsigned long)current[0];
        for (;;) {
            u32 flags;
            u32 old_free;

            if (!current) {
                return;
            }
            retired = current;
            if ((retired[6] & mask) != id) {
                break;
            }
            flags = retired[5];
            if (flags & gObjFlagPersistent) {
                break;
            }
            if (flags & gObjFlagHasAnim) AnimStop(retired);
            if (retired[5] & gObjFlagHasTask) ObjKillTask(retired);
            if (retired[5] & 0x300) ObjDListUnlink(retired);
            current = (u32 *)(unsigned long)current[0];
            old_free = gObjFreeList;
            gObjFreeList = (u32)(unsigned long)retired;
            previous[0] = (u32)(unsigned long)current;
            retired[0] = old_free;
        }
    }
}

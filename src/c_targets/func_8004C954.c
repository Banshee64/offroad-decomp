/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gObjFreeList, gObjFlagPersistent, gObjFlagHasAnim, gObjFlagHasTask, gObjFlagActive;
extern u32 *gSectionObjCounts;
extern void AnimStop(u32 *), ObjKillTask(u32 *);

/* Unlink matching objects onto the free list at gObjFreeList; flagged ones only
 * have pointer fields 2 and 4 turned back into ids and stay linked. */
void ObjSubListFreeTagged(u32 *current, u32 id, u32 mask)
{
    u32 *previous;
    u32 *retired;
    u32 flags;
    u32 link;

    for (;;) {
        previous = current;
        current = (u32 *)(unsigned long)current[1];
check:
        if (!current) {
            return;
        }
        retired = current;
        if ((retired[6] & mask) != id) {
            continue;
        }
        flags = retired[5];
        if (flags & gObjFlagPersistent) {
            retired[5] = flags & ~gObjFlagActive;
            if (retired[2] & 0x80000000) {
                retired[2] = ((u32 *)(unsigned long)retired[2])[6] >> 16;
            }
            if (retired[4] & 0x80000000) {
                retired[4] = ((u32 *)(unsigned long)retired[4])[6] >> 16;
            }
            continue;
        }
        if (flags & 0x1000) {
            gSectionObjCounts[((s32)retired[6] >> 16) & 0xFF]--;
        }
        if (retired[5] & gObjFlagHasAnim) {
            AnimStop(retired);
        }
        if (retired[5] & gObjFlagHasTask) {
            ObjKillTask(retired);
        }
        current[5] &= ~gObjFlagActive;
        current = (u32 *)(unsigned long)current[1];
        link = gObjFreeList;
        gObjFreeList = (u32)(unsigned long)retired;
        previous[1] = (u32)(unsigned long)current;
        retired[0] = link;
        goto check;
    }
}

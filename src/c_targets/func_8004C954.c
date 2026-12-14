/* kmc-flags: -g */
#include "offroad_scene.h"
extern SceneObject *gObjFreeList;
extern u32 gObjFlagPersistent, gObjFlagHasAnim, gObjFlagHasTask, gObjFlagActive;
extern u32 *gSectionObjCounts;
extern void AnimStop(SceneObject *), ObjKillTask(SceneObject *);

/* Free the objects on the secondary list after current whose tag & mask == id;
 * gObjFlagPersistent ones only go inactive, with slot and prevSlot pointers turned back into ids. */
void ObjSubListFreeTagged(SceneObject *current, u32 id, u32 mask)
{
    SceneObject *previous;
    SceneObject *retired;
    u32 flags;
    SceneObject *link;

    for (;;) {
        previous = current;
        current = current->listNext;
check:
        if (!current) {
            return;
        }
        retired = current;
        if ((retired->tag & mask) != id) {
            continue;
        }
        flags = retired->flags;
        if (flags & gObjFlagPersistent) {
            retired->flags = flags & ~gObjFlagActive;
            if (retired->slot & 0x80000000) {
                retired->slot = ((SceneObject *)(unsigned long)retired->slot)->tag >> 16;
            }
            if (retired->prevSlot & 0x80000000) {
                retired->prevSlot = ((SceneObject *)(unsigned long)retired->prevSlot)->tag >> 16;
            }
            continue;
        }
        if (flags & 0x1000) {
            gSectionObjCounts[((s32)retired->tag >> 16) & 0xFF]--;
        }
        if (retired->flags & gObjFlagHasAnim) {
            AnimStop(retired);
        }
        if (retired->flags & gObjFlagHasTask) {
            ObjKillTask(retired);
        }
        current->flags &= ~gObjFlagActive;
        current = current->listNext;
        link = gObjFreeList;
        gObjFreeList = retired;
        previous->listNext = current;
        retired->next = link;
        goto check; /* re-test without stepping; a nested loop changes 10 words */
    }
}

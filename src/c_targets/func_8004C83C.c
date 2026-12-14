/* kmc-flags: -g */
#include "offroad_scene.h"
extern SceneObject *gObjActiveSentinel, *gObjFreeList;
extern u32 gObjFlagPersistent, gObjFlagHasAnim, gObjFlagHasTask, gObjFlagActive;
extern void AnimStop(SceneObject *), ObjKillTask(SceneObject *), ObjDListUnlink(SceneObject *);

/* Free every active object whose tag & mask == id, unless it is gObjFlagPersistent. */
void ObjFreeTaggedActive(u32 id, u32 mask)
{
    SceneObject *current = gObjActiveSentinel;
    SceneObject *previous;
    SceneObject *retired;

    for (;;) {
        previous = current;
        current = current->next;
        if (!current) {
            return;
        }
        for (;;) {
            u32 flags;
            SceneObject *old_free;

            retired = current;
            if ((current->tag & mask) != id) {
                break;
            }
            flags = current->flags;
            if (flags & gObjFlagPersistent) {
                break;
            }
            if (flags & gObjFlagHasAnim) AnimStop(current);
            if (current->flags & gObjFlagHasTask) ObjKillTask(current);
            if (current->flags & 0x300) ObjDListUnlink(current);
            current->flags &= ~gObjFlagActive;
            current = current->next;
            old_free = gObjFreeList;
            gObjFreeList = retired;
            previous->link = current;
            previous->next = current;
            retired->next = old_free;
            if (!current) {
                return;
            }
        }
    }
}

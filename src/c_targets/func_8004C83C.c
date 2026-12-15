/* kmc-flags: -g */
#include "offroad_scene.h"
#include "offroad_object.h"
extern SceneObject *gObjActiveSentinel;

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
            if (current->flags & 0x300) ObjDListUnlink((ObjDListNode *)current); /* the object is the list node */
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

/* kmc-flags: -g */
#include "offroad_scene.h"
#include "offroad_object.h"
extern SceneObject *gObjDormantSentinel;

/* Free every dormant object whose tag & mask == id, unless it is gObjFlagPersistent. */
void ObjFreeTaggedDormant(u32 id, u32 mask)
{
    SceneObject *current = gObjDormantSentinel;
    SceneObject *previous;
    SceneObject *retired;

    for (;;) {
        previous = current;
        current = current->next;
        for (;;) {
            u32 flags;
            SceneObject *old_free;

            if (!current) {
                return;
            }
            retired = current;
            if ((retired->tag & mask) != id) {
                break;
            }
            flags = retired->flags;
            if (flags & gObjFlagPersistent) {
                break;
            }
            if (flags & gObjFlagHasAnim) AnimStop(retired);
            if (retired->flags & gObjFlagHasTask) ObjKillTask(retired);
            if (retired->flags & 0x300) ObjDListUnlink((ObjDListNode *)retired); /* the object is the list node */
            current = current->next;
            old_free = gObjFreeList;
            gObjFreeList = retired;
            previous->next = current;
            retired->next = old_free;
        }
    }
}

/* kmc-flags: -g */
#include "offroad_scene.h"
#include "offroad_object.h"

extern u32 gObjList2000[], gObjList4000[];
extern u32 gObjDoubleListMask;
extern u32 gObjPersistentList[], gObjList100[], gObjList200[];

/* File an object into the list selected by its flag bits. */
void ObjLink(SceneObject *object)
{
    u32 flags = object->flags;

    if (flags & 0x400) {
        gPickupCount++;
        ObjListPush((SceneObject *)gPickupList, object); /* list sentinel: listNext at word 1 */
    } else if (flags & 0x800) {
        u32 *list = gObjOrphanList;

        flags = object->slot; /* the parent object (flag 0x800) */
        if ((s32)flags < 0) {
            flags = ((SceneObject *)flags)->flags;
            if ((s32)flags < 0) {
                list = gObjChildLinked;
            }
        }
        ObjListPush((SceneObject *)list, object); /* list sentinel: listNext at word 1 */
    } else if (flags & 0x1000) {
        ObjListPush((SceneObject *)gTrackObjSentinel, object); /* list sentinel: listNext at word 1 */
    } else if (flags & 0x2000) {
        ObjListPush((SceneObject *)gObjList2000, object); /* list sentinel: listNext at word 1 */
    } else if (flags & 0x4000) {
        ObjListPush((SceneObject *)gObjList4000, object); /* list sentinel: listNext at word 1 */
    } else {
        u32 kind;

        flags |= gObjFlagActive;
        kind = flags & gObjFlagPersistent;
        object->flags = flags;
        {
            SceneObject **head = &gObjActiveList;

            object->link = object->next = *head;
            *head = object;
        }
        if (kind) {
            if (flags & gObjDoubleListMask) {
                ObjListPushDouble((ObjDListNode *)gObjPersistentList, (ObjDListNode *)object); /* the object is the list node */
            }
        } else if (flags & 0x100) {
            ObjListPushDouble((ObjDListNode *)gObjList100, (ObjDListNode *)object);
        } else if (flags & 0x200) {
            ObjListPushDouble((ObjDListNode *)gObjList200, (ObjDListNode *)object);
        }
    }
}

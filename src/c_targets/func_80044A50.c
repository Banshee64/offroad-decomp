/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
extern u32 gObjDoubleListMask;
extern u32 gObjList2000[], gObjList4000[];
extern u32 gObjPersistentList[], gObjList100[], gObjList200[];

/* Add an object to the dormant lists: start its animation when it has one,
 * then push it on the pickup, orphan/child, track, 0x2000 or 0x4000 list by
 * its flags; other objects go on the dormant list and, when persistent (and
 * double-listed) or flagged 0x100/0x200, also on that double list. */
void ObjAddDormant(SceneObject *object)
{
    /* Routing uses the flags captured before the optional callback. */
    u32 flags = object->flags;
    u32 *list;
    if (flags & gObjFlagHasAnim)
        object->task = (SceneTask *)AnimStart(object, (s32 *)object->model); /* the model word holds the script */
    if (flags & 0x400) {
        gPickupCount++;
        ObjListPush(gPickupListPtr, object);
        return;
    } else if (flags & 0x800) {
        flags = object->slot; /* the parent object (flag 0x800) */
        list = gObjOrphanList;
        if ((s32)flags < 0) {
            flags = ((SceneObject *)(unsigned long)flags)->flags;
            if ((s32)flags < 0) list = gObjChildLinked;
        }
    } else if (flags & 0x1000) {
        list = gTrackObjSentinel;
    } else if (flags & 0x2000) {
        list = gObjList2000;
    } else if (flags & 0x4000) {
        list = gObjList4000;
    } else {
        goto ordinary; /* retail block order: the dormant-list code comes last */
    }
    ObjListPush((SceneObject *)list, object); /* list sentinels: listNext at word 1 */
    return;
ordinary:
    {
        u32 mask;
        list = (u32 *)&gObjDormantHead;
        mask = flags & gObjFlagPersistent;
        object->next = (SceneObject *)(unsigned long)list[0];
        list[0] = (u32)(unsigned long)object;
        if (mask) {
            if (!(flags & gObjDoubleListMask)) return;
            list = gObjPersistentList;
        } else if (flags & 0x100) {
            list = gObjList100;
        } else if (flags & 0x200) {
            list = gObjList200;
        } else return;
        ObjListPushDouble((ObjDListNode *)list, (ObjDListNode *)object); /* the object is the list node */
    }
}

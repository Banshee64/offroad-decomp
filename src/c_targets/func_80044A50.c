/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gObjFlagHasAnim, gObjFlagPersistent, gObjDoubleListMask;
extern u32 gPickupCount;
extern u32 *gPickupListPtr;
extern u32 gObjOrphanList[], gObjChildLinked[], gTrackObjSentinel[];
extern u32 gObjList2000[], gObjList4000[], gObjDormantHead[];
extern u32 gObjPersistentList[], gObjList100[], gObjList200[];
extern u32 AnimStart(u32 *, u32);
extern void ObjListPush(u32 *, u32 *), ObjListPushDouble(u32 *, u32 *);

void ObjAddDormant(u32 *object)
{
    /* Routing uses the flags captured before the optional callback. */
    u32 flags = object[5];
    u32 *list;
    if (flags & gObjFlagHasAnim)
        object[22] = AnimStart(object, object[21]);
    if (flags & 0x400) {
        gPickupCount++;
        ObjListPush(gPickupListPtr, object);
        goto done;
    } else if (flags & 0x800) {
        flags = object[2];
        list = gObjOrphanList;
        if ((s32)flags < 0) {
            flags = ((u32 *)(unsigned long)flags)[5];
            if ((s32)flags < 0) list = gObjChildLinked;
        }
    } else if (flags & 0x1000) {
        list = gTrackObjSentinel;
    } else if (flags & 0x2000) {
        list = gObjList2000;
    } else if (flags & 0x4000) {
        list = gObjList4000;
    } else {
        goto ordinary;
    }
    ObjListPush(list, object);
    goto done;
ordinary:
    {
        u32 mask;
        list = gObjDormantHead;
        mask = flags & gObjFlagPersistent;
        object[0] = list[0];
        list[0] = (u32)(unsigned long)object;
        if (mask) {
            if (!(flags & gObjDoubleListMask)) goto done;
            list = gObjPersistentList;
        } else if (flags & 0x100) {
            list = gObjList100;
        } else if (flags & 0x200) {
            list = gObjList200;
        } else goto done;
        ObjListPushDouble(list, object);
    }
done:
}

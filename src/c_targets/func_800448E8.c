/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gPickupCount;
extern u32 gPickupList[], gObjOrphanList[], gObjChildLinked[], gTrackObjSentinel[], gObjList2000[], gObjList4000[];
extern u32 *gObjActiveList;
extern u32 gObjFlagActive, gObjFlagPersistent, gObjDoubleListMask;
extern u32 D_80096140[], gObjList100[], gObjList200[];
extern void ObjListPush(u32 *, u32 *), ObjListPushDouble(u32 *, u32 *);

/* File an object into the list selected by its flag bits (word 5). */
void ObjLink(u32 *object)
{
    u32 flags = object[5];

    if (flags & 0x400) {
        gPickupCount++;
        ObjListPush(gPickupList, object);
    } else if (flags & 0x800) {
        u32 *list = gObjOrphanList;

        flags = object[2];
        if ((s32)flags < 0) {
            flags = ((u32 *)flags)[5];
            if ((s32)flags < 0) {
                list = gObjChildLinked;
            }
        }
        ObjListPush(list, object);
    } else if (flags & 0x1000) {
        ObjListPush(gTrackObjSentinel, object);
    } else if (flags & 0x2000) {
        ObjListPush(gObjList2000, object);
    } else if (flags & 0x4000) {
        ObjListPush(gObjList4000, object);
    } else {
        u32 kind;

        flags |= gObjFlagActive;
        kind = flags & gObjFlagPersistent;
        object[5] = flags;
        {
            u32 **head = &gObjActiveList;

            object[3] = object[0] = (u32)*head;
            *head = object;
        }
        if (kind) {
            if (flags & gObjDoubleListMask) {
                ObjListPushDouble(D_80096140, object);
            }
        } else if (flags & 0x100) {
            ObjListPushDouble(gObjList100, object);
        } else if (flags & 0x200) {
            ObjListPushDouble(gObjList200, object);
        }
    }
}

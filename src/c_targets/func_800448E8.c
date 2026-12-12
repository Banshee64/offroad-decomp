/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct SceneObj SceneObj;
struct SceneObj {
    SceneObj *next;
    u8 pad4[0x4];
    SceneObj *parent;
    SceneObj *unkC;
    u8 pad10[0x4];
    u32 flags;
};

extern s32 gPickupCount;
extern u32 gPickupList[], gObjOrphanList[], gObjChildLinked[], gTrackObjSentinel[], gObjList2000[], gObjList4000[];
extern SceneObj *gObjActiveList;
extern u32 gObjFlagActive, gObjFlagPersistent, gObjDoubleListMask;
extern u32 gObjPersistentList[], gObjList100[], gObjList200[];
extern void ObjListPush(u32 *, SceneObj *), ObjListPushDouble(u32 *, SceneObj *);

/* File an object into the list selected by its flag bits. */
void ObjLink(SceneObj *object)
{
    u32 flags = object->flags;

    if (flags & 0x400) {
        gPickupCount++;
        ObjListPush(gPickupList, object);
    } else if (flags & 0x800) {
        u32 *list = gObjOrphanList;

        flags = (u32)object->parent;
        if ((s32)flags < 0) {
            flags = ((SceneObj *)flags)->flags;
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
        object->flags = flags;
        {
            SceneObj **head = &gObjActiveList;

            object->unkC = object->next = *head;
            *head = object;
        }
        if (kind) {
            if (flags & gObjDoubleListMask) {
                ObjListPushDouble(gObjPersistentList, object);
            }
        } else if (flags & 0x100) {
            ObjListPushDouble(gObjList100, object);
        } else if (flags & 0x200) {
            ObjListPushDouble(gObjList200, object);
        }
    }
}

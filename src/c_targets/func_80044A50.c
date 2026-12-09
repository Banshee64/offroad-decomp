/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_8007F970, D_8007F964, D_8007F9A0;
extern u32 gPickupCount;
extern u32 *D_8007F864;
extern u32 D_8010223C[], D_800970B0[], D_8015E688[];
extern u32 D_80095988[], D_800970C4[], gObjDormantHead[];
extern u32 D_80096140[], D_80101F64[], D_80103ABC[];
extern u32 AnimStart(u32 *, u32);
extern void ObjListPush(u32 *, u32 *), ObjListPushDouble(u32 *, u32 *);

void ObjAddDormant(u32 *object)
{
    /* Routing uses the flags captured before the optional callback. */
    u32 flags = object[5];
    u32 *list;
    if (flags & D_8007F970)
        object[22] = AnimStart(object, object[21]);
    if (flags & 0x400) {
        gPickupCount++;
        ObjListPush(D_8007F864, object);
        goto done;
    } else if (flags & 0x800) {
        flags = object[2];
        list = D_8010223C;
        if ((s32)flags < 0) {
            flags = ((u32 *)(unsigned long)flags)[5];
            if ((s32)flags < 0) list = D_800970B0;
        }
    } else if (flags & 0x1000) {
        list = D_8015E688;
    } else if (flags & 0x2000) {
        list = D_80095988;
    } else if (flags & 0x4000) {
        list = D_800970C4;
    } else {
        goto ordinary;
    }
    ObjListPush(list, object);
    goto done;
ordinary:
    {
        u32 mask;
        list = gObjDormantHead;
        mask = flags & D_8007F964;
        object[0] = list[0];
        list[0] = (u32)(unsigned long)object;
        if (mask) {
            if (!(flags & D_8007F9A0)) goto done;
            list = D_80096140;
        } else if (flags & 0x100) {
            list = D_80101F64;
        } else if (flags & 0x200) {
            list = D_80103ABC;
        } else goto done;
        ObjListPushDouble(list, object);
    }
done:
}

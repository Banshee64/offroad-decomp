#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern u32 D_8007F970, D_8007F964, D_8007F9A0;
extern u32 D_800D52D0;
extern u32 *D_8007F864;
extern u32 D_8010223C[], D_800970B0[], D_8015E688[];
extern u32 D_80095988[], D_800970C4[], D_801020B0[];
extern u32 D_80096140[], D_80101F64[], D_80103ABC[];
extern u32 func_800041AC(u32 *, u32);
extern void func_80044BE0(u32 *, u32 *), func_80044BF4(u32 *, u32 *);

void func_80044A50(u32 *object)
{
    /* Routing uses the flags captured before the optional callback. */
    u32 flags = object[5];
    u32 *list;
    if (flags & D_8007F970)
        object[22] = func_800041AC(object, object[21]);
    if (flags & 0x400) {
        D_800D52D0++;
        func_80044BE0(D_8007F864, object);
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("");
#endif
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
    func_80044BE0(list, object);
    goto done;
ordinary:
    {
        u32 mask;
        list = D_801020B0;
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
        func_80044BF4(list, object);
    }
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif

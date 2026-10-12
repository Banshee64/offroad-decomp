/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_800D52D0;
extern u32 D_801067B8[], D_8010223C[], D_800970B0[], D_8015E688[], D_80095988[], D_800970C4[];
extern u32 *D_8012C270;
extern u32 D_8007F95C, D_8007F964, D_8007F9A0;
extern u32 D_80096140[], D_80101F64[], D_80103ABC[];
extern void func_80044BE0(u32 *, u32 *), func_80044BF4(u32 *, u32 *);

/* File an object into the list selected by its flag bits (word 5). */
void func_800448E8(u32 *object)
{
    u32 flags = object[5];

    if (flags & 0x400) {
        D_800D52D0++;
        func_80044BE0(D_801067B8, object);
    } else if (flags & 0x800) {
        u32 *list = D_8010223C;

        flags = object[2];
        if ((s32)flags < 0) {
            flags = ((u32 *)flags)[5];
            if ((s32)flags < 0) {
                list = D_800970B0;
            }
        }
        func_80044BE0(list, object);
    } else if (flags & 0x1000) {
        func_80044BE0(D_8015E688, object);
    } else if (flags & 0x2000) {
        func_80044BE0(D_80095988, object);
    } else if (flags & 0x4000) {
        func_80044BE0(D_800970C4, object);
    } else {
        u32 kind;

        flags |= D_8007F95C;
        kind = flags & D_8007F964;
        object[5] = flags;
        {
            u32 **head = &D_8012C270;

            object[3] = object[0] = (u32)*head;
            *head = object;
        }
        if (kind) {
            if (flags & D_8007F9A0) {
                func_80044BF4(D_80096140, object);
            }
        } else if (flags & 0x100) {
            func_80044BF4(D_80101F64, object);
        } else if (flags & 0x200) {
            func_80044BF4(D_80103ABC, object);
        }
    }
}

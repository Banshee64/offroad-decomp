/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct { u32 base, offset; } ObjectTemplateEntry;
extern ObjectTemplateEntry D_8007F9C0[];
extern u32 *D_8012C334;
extern volatile u32 D_8012C270;
extern u32 D_8007F970, D_8007F95C;
extern u32 *func_80044510(void *);
extern u32 func_800041AC(volatile u32 *, u32);

u32 *func_800447C0(s32 index)
{
    u32 *object = func_80044510((void *)(unsigned long)
        (D_8007F9C0[index].offset + D_8007F9C0[index].base));
    if (object != 0) object[5] = 0x10000;
    D_8012C334 = object;
    return object;
}

void func_80044818(volatile u32 *object)
{
    volatile u32 *head;
    u32 flags;
    if (object[5] & D_8007F970)
        object[22] = func_800041AC(object, object[21]);
    flags = object[5] | D_8007F95C;
    head = &D_8012C270;
    object[5] = flags;
    object[0] = *head;
    object[3] = *head;
    *head = (u32)(unsigned long)object;
}

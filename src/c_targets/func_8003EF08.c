/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    s32 unk4;
    u8 unk8[0x14 - 0x8];
    float x;
    float unk18;
    float z;
} Shape;

extern s32 D_80096990;
extern s32 D_8012C340;
extern float D_8010337C;
extern float D_80097158;
extern void func_8003F078(float, float, Shape *, s32, s32, Shape *, s32);
extern void func_8003EF98(float, float, Shape *, s32, s32, Shape *);

/* Like func_8003EDAC without the flag-8 case. Note: retail reads the
   flags through a pointer that is never initialised (it uses whatever is
   in v0 on entry); `unset` reproduces that. */
void func_8003EF08(float x, float z, Shape *shape, s32 key, s32 arg4)
{
    Shape *unset;
    u32 flags = unset->flags;
    s32 n;

    D_80096990 = key;
    D_8010337C = x;
    D_80097158 = z;
    D_8012C340 = arg4;
    if (flags & 1) {
        n = shape->unk4;
        func_8003F078(shape->x - x, shape->z - z, shape, key, arg4, shape, n);
    } else {
        func_8003EF98(x, z, shape, key, arg4, shape);
    }
}

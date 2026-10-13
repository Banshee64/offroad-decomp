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
extern void func_8003FA8C(float, float, Shape *, s32, s32, u32);
extern void func_8003F078(float, float, Shape *, s32, s32, Shape *, s32);
extern void func_8003EF98(float, float, Shape *, s32, s32, Shape *);

/* Test point (x, z) against `shape` by its kind: flag 8 shapes via
   func_8003FA8C, flag 1 shapes relative to their origin via func_8003F078,
   the rest via func_8003EF98. Records the query in D_80096990/D_8012C340
   and the point in D_8010337C/D_80097158. */
void func_8003EDAC(float x, float z, Shape *shape, s32 key, s32 arg4)
{
    u32 flags = shape->flags;
    s32 n;

    D_80096990 = key;
    D_8012C340 = arg4;
    if (flags & 8) {
        func_8003FA8C(x, z, shape, key, arg4, flags);
        return;
    }
    D_8010337C = x;
    D_80097158 = z;
    if (flags & 1) {
        n = shape->unk4;
        func_8003F078(shape->x - x, shape->z - z, shape, key, arg4, shape, n);
    } else {
        func_8003EF98(x, z, shape, key, arg4, shape);
    }
}

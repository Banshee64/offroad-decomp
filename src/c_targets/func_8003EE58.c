/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x14];
    u32 flags;
    u8 unk18[0x30 - 0x18];
    float x;
    float unk34;
    float z;
    u8 unk3C[0x54 - 0x3C];
    s32 unk54;
} Body;

extern s32 D_80096990;
extern s32 D_8012C340;
extern float D_8010337C;
extern float D_80097158;
extern void func_8003FE94(float, float, Body *, s32, s32, u32);
extern void func_8003F5CC(float, float, Body *, s32, s32, Body *, s32);
extern void func_8003F464(float, float, Body *, s32, s32, Body *, u32);

/* Body variant of func_8003EDAC: dispatch the point test on the body's
   flags word (0x14). */
void func_8003EE58(float x, float z, Body *body, s32 key, s32 arg4)
{
    u32 flags = body->flags;
    s32 n;

    D_80096990 = key;
    D_8012C340 = arg4;
    if (flags & 8) {
        func_8003FE94(x, z, body, key, arg4, flags);
        return;
    }
    D_8010337C = x;
    D_80097158 = z;
    if (flags & 1) {
        n = body->unk54;
        func_8003F5CC(body->x - x, body->z - z, body, key, arg4, body, n);
    } else {
        func_8003F464(x, z, body, key, arg4, body, flags);
    }
}

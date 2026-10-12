#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern u32 D_801A9E00[][6];
extern s32 D_8006D9A0;
extern u32 D_80096A2C[], D_800920B8[];
extern s32 D_80096340[];
extern u32 func_80040E44(u32), func_80040E4C(u32, u32);

void func_8002F9C8(s32 index)
{
    u32 handle = func_80040E44(((u32 *)(unsigned long)D_801A9E00[index][0])[1]);
    D_80096A2C[D_8006D9A0] = handle;
    handle = func_80040E4C(((u32 *)(unsigned long)D_801A9E00[index][0])[3],
                         ((u32 *)(unsigned long)D_801A9E00[index][0])[2]);
    D_800920B8[D_8006D9A0] = handle;
    D_80096340[D_8006D9A0++] = index;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

void func_8002FA7C(s32 index, u32 handle)
{
    D_80096A2C[D_8006D9A0] = handle;
    handle = func_80040E4C(((u32 *)(unsigned long)D_801A9E00[index][0])[3],
                         ((u32 *)(unsigned long)D_801A9E00[index][0])[2]);
    D_800920B8[D_8006D9A0] = handle;
    D_80096340[D_8006D9A0++] = index;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif

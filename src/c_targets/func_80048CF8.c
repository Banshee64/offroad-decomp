/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80103AFC, *D_8015E5CC;
extern s32 func_8004904C(u32 *, s32, s32);

u32 func_80048CF8(float *object, s32 index)
{
    u32 result;
    u32 *base;
    u32 *record;
    float x, z;
    s32 ix, iz;
    /* Select one neighboring record, then return its ID, not its address. */
    base = D_80103AFC;
    index = (u32)index << 4;
    x = object[12];
    z = object[14];
    record = (u32 *)((unsigned long)base + (u32)index);
    ix = (s32)x;
    iz = (s32)z;
    func_8004904C(record, ix, iz);
    result = D_8015E5CC[1];
    return result;
}

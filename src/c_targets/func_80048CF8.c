#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern u32 *D_80103AFC, *D_8015E5CC;
extern s32 func_8004904C(u32 *, s32, s32);

u32 func_80048CF8(float *object, s32 index)
{
    SCHEDULER_RESULT(u32, result);
    SCHEDULER_RESULT(u32 *, base);
    u32 *record;
    float x, z;
    s32 ix, iz;
    /* Select one neighboring record, then return its ID, not its address. */
    base = D_80103AFC;
    index = (u32)index << 4;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(base), "=r"(index)
                     : "0"(base), "1"(index));
#endif
    x = object[12];
    z = object[14];
    record = (u32 *)((unsigned long)base + (u32)index);
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(x), "=f"(z), "=r"(record)
                     : "0"(x), "1"(z), "2"(record));
#endif
    ix = (s32)x;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : "=r"(ix) : "0"(ix));
#endif
    iz = (s32)z;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : "=r"(iz) : "0"(iz));
#endif
    func_8004904C(record, ix, iz);
    result = D_8015E5CC[1];
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif

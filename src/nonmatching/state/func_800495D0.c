#include "offroad_scheduler_matching.h"
extern u32 D_80100200[], D_80101F90[];
void func_800495D0(u32 identifier, u32 value)
{
#ifdef OFFROAD_HOST_TEST
    u32 index, bit;
#else
    register u32 index __asm__("$4");
    register u32 bit __asm__("$6");
#endif
#ifndef OFFROAD_HOST_TEST
    u32 frame_padding[2];
#endif
    index = identifier >> 16;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(index) : "0"(index));
#endif
    bit = index & 31;
    D_80100200[index] = value;
    D_80101F90[index >> 5] |= 1U << bit;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=m"(frame_padding));
#endif
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

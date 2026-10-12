#include "offroad_dma_matching.h"
extern float func_80046888(void);
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
s32 func_80046964(u32 limit)
{
    DMA_LOCAL(double, converted, "$f2") = (double)limit;
    DMA_LOCAL(float, fraction, "$f0") = 0.99999f;
    float extent, sample;
    s32 result;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : "=f"(converted), "=f"(fraction) : "0"(converted), "1"(fraction));
#endif
    extent = (float)converted + fraction;
    sample = func_80046888();
    result = (s32)__builtin_fabsf(extent * sample);
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif

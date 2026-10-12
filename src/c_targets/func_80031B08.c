/* Apply five unsigned parameter values to the runtime tuning fields. */
#include "offroad_dma_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#define SCALED(v, factor) ({ DMA_LOCAL(double, d, "$f2") = (double)(v); \
    DMA_LOCAL(float, f, "$f0") = (factor); \
    __asm__ volatile("nop" : "=f"(d), "=f"(f) : "0"(d), "1"(f)); (float)d * f; })
#else
#define SCALED(v, factor) ((float)(v) * (factor))
#endif
void func_80031B08(u32 *object, u32 *values)
{
    float *fields = (float *)object;
    object[0x2C8 / 4] = values[0];
    fields[0x2D0 / 4] += SCALED(values[4], 0.06f);
    fields[0x2CC / 4] += SCALED(values[3], 0.085f);
    fields[0x2DC / 4] -= SCALED(values[3], 0.04f);
    fields[0x2D8 / 4] += SCALED(values[1], 0.015f);
    {
        DMA_LOCAL(float, scaled, "$f2") = SCALED(values[2], 2.3466666f);
        float minimum;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=f"(scaled) : "0"(scaled));
#endif
        minimum = 0.5f;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop" : "=f"(minimum) : "0"(minimum) : "memory");
#endif
        fields[0x2E4 / 4] = scaled;
        if (fields[0x2DC / 4] < minimum) fields[0x2DC / 4] = minimum;
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
#undef SCALED

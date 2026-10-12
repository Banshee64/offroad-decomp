/* Convert the two relative projections into the object's output components. */
#include "offroad_dma_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern void func_8004A4A8(u32 *, float *, float *, float *);
extern s32 func_8002837C(float *);
extern float func_80042A30(float);
s32 func_8004A53C(u32 *object, float *vector)
{
    float first, second;
    s32 a, b, value;
    SCHEDULER_RESULT(s32, result);
    DMA_LOCAL(float, factor, "$f6");
    DMA_LOCAL(float, x, "$f4");
    DMA_LOCAL(float, y, "$f2");
    DMA_LOCAL(float, scale, "$f20");
    func_8004A4A8(object, vector, &first, &second);
    first *= 0.000000000931322574615478515625f;
    second *= 0.000000000931322574615478515625f;
    a = func_8002837C(&first);
    b = func_8002837C(&second);
    scale = 0.000000000931322574615478515625f;
    {
        DMA_LOCAL(float, converted, "$f6") = (float)a;
#ifndef OFFROAD_HOST_TEST
        __asm__("" : "=f"(converted) : "0"(converted));
#endif
        x = first - converted;
    }
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "f"(x) : "memory");
#endif
    y = second;
#ifndef OFFROAD_HOST_TEST
    __asm__("nop" : "=f"(x), "=f"(y) : "0"(x), "1"(y));
#endif
    factor = x * scale;
    {
        DMA_LOCAL(float, converted, "$f0") = (float)b;
#ifndef OFFROAD_HOST_TEST
        __asm__("" : "=f"(converted) : "0"(converted));
#endif
        y -= converted;
    }
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "f"(y) : "memory");
#endif
    value = ((s32 *)vector)[0x4C / 4];
#ifndef OFFROAD_HOST_TEST
    __asm__("nop" : "=f"(y) : "0"(y), "r"(value));
#endif
    scale *= y;
    {
        DMA_LOCAL(float, converted, "$f12") = (float)value;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : "f"(converted) : "memory");
#endif
        first = x;
        second = y;
        first = factor;
        second = scale;
        factor = func_80042A30(converted);
    }
#ifndef OFFROAD_HOST_TEST
    __asm__("nop" : "=f"(factor) : "0"(factor));
#endif
    {
        float firstOut = first * factor;
        float secondOut = second * factor;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(value) : "0"(value), "f"(firstOut), "f"(secondOut));
#endif
        result = value;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(result) : "0"(result), "f"(firstOut), "f"(secondOut) : "memory");
#endif
        first = firstOut;
        second = secondOut;
    }
    vector[0x24 / 4] = first;
    vector[0x2C / 4] = second;
    SCHEDULER_VOID_RETURN_BARRIER();
    return result;
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif

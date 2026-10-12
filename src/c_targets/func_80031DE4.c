/* Reduce four live per-entry tuning values after publishing the selected count. */
#include "offroad_dma_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern u32 D_800D5310[];
extern u32 D_80103BF0[];
extern s32 D_8012C498[][6];
extern s32 func_80046964(u32);
void func_80031DE4(u32 index)
{
    DMA_LOCAL(s32 *, values, "$5");
    s32 *value;
    DMA_LOCAL(u32, i, "$17");
    DMA_LOCAL(float, scale, "$f24");
    DMA_LOCAL(float, bias, "$f22");
    DMA_LOCAL(float, fraction, "$f20");
    scale = 0.17776f;
#ifndef OFFROAD_HOST_TEST
    __asm__("nop" : "=f"(scale) : "0"(scale));
#endif
#ifdef OFFROAD_HOST_TEST
    bias = 0.001f;
#else
    /* Keep this literal load after the scale setup, between callee-save stores. */
    __asm__("li.s %0,0.001\n\tnop" : "=f"(bias) : "f"(scale));
#endif
    i = 1;
    fraction = 0.13f;
#ifndef OFFROAD_HOST_TEST
    __asm__("nop" : "=f"(fraction) : "0"(fraction));
#endif
    values = D_8012C498[index];
    values[0] = D_80103BF0[D_800D5310[index] * (0x2F4 / 4) + 0x2C8 / 4];
    value = values + 1;
    for (; i < 5; i++) {
        s32 amount = (s32)((float)*value * scale + bias);
        s32 random;
        s32 current, fixed, remaining;
        DMA_NOP();
        random = func_80046964((u32)amount);
        current = *value;
        fixed = (s32)((float)current * fraction);
        remaining = (s32)((u32)current - ((u32)random + (u32)fixed));
        *value = remaining;
        if (remaining < 0) *value = 0;
        value++;
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif

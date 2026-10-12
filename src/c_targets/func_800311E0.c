#include "offroad_dma_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern u32 *D_80096A50[], D_800876B4[], D_80096378[];
extern void func_8004471C(u32 *);
void func_800311E0(void)
{
    DMA_LOCAL(s32, i, "$16") = 0;
    DMA_LOCAL(u32 *, indices, "$20") = D_80096378;
    DMA_LOCAL(u32 *, values, "$19") = D_800876B4;
    DMA_LOCAL(u32 **, objects, "$18") = D_80096A50;
    DMA_LOCAL(u32 *, object, "$17");
    do {
        DMA_LOCAL(u32, value, "$2");
        DMA_LOCAL(s32, remainder, "$3");
        object = *objects;
        func_8004471C(object);
        if (i >= 0) remainder = i;
        else remainder = i + 3;
        value = *values++;
        objects++;
        remainder = i - (remainder >> 2) * 4;
        object[6] = ((u32)remainder << 16) | 0x2000;
        object[7] = value;
        *indices++ = i;
        i++;
    } while (i < 8);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif

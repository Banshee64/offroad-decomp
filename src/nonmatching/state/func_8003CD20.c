#include "offroad_dma_matching.h"
extern u32 D_8006EB10[], D_8006EB34[];
extern u32 D_8009708C, D_801001C8, D_800971B8, D_80090420;
extern u32 D_8010011C, D_8010012C, D_8015E63C, D_80096180;
extern float D_800963D0, D_800963D4;
extern u32 func_80040DE8(u32, u32 *);
void func_8003CD20(u32 index)
{
    DMA_LOCAL(u32, offset, "$16") = index * 4;
    u32 loaded;
    DMA_LOCAL(u32, selected, "$3");
    DMA_LOCAL(u32, asset, "$4") = D_8006EB10[offset / 4];
    DMA_LOCAL(u32 *, output, "$5");
    DMA_LOCAL(u32, doubled, "$2") = index * 2;
    float x, y;
    DMA_KEEP(doubled);
    output = &D_801001C8;
    D_8009708C = doubled;
    DMA_KEEP(asset);
    DMA_KEEP(output);
    DMA_NOP();
    loaded = func_80040DE8(asset, output);
    selected = D_8006EB34[offset / 4];
    x = 180.0f;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : "=f"(x) : "0"(x));
#endif
    y = -154.0f;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : "=f"(y) : "0"(y));
#endif
    D_800971B8 = loaded;
    D_80090420 = 5;
    D_8010011C = 0;
    D_8010012C = 0;
    D_8015E63C = 10;
    D_80096180 = selected;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : : "memory");
#endif
    D_800963D0 = x;
    D_800963D4 = y;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

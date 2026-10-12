#include "offroad_dma_matching.h"
extern u32 D_800D67F8[], D_8015E5B0, D_8015E5B4, D_80082750;
extern void func_80015160(u32 *), func_80048330(void);
s32 func_80046C68(void)
{
    DMA_LOCAL(u32 *, coordinates, "$16") = D_800D67F8 + 2;
    DMA_LOCAL(u32 *, command, "$19") = coordinates - 2;
    DMA_LOCAL(u32 *, argument, "$4") = command;
    DMA_LOCAL(u32, one, "$20") = 1;
    DMA_LOCAL(u32, right, "$18") = 511;
    DMA_LOCAL(u32, bottom, "$17") = 399;
    SCHEDULER_RESULT(s32, result);
#ifndef OFFROAD_HOST_TEST
    __asm__("" : "=r"(coordinates) : "0"(coordinates));
#endif
    D_8015E5B0 = one;
    coordinates[0]=0; coordinates[1]=0;
    coordinates[2]=right; coordinates[3]=0;
    coordinates[4]=right; coordinates[5]=bottom;
    coordinates[6]=0; coordinates[7]=bottom;
    coordinates[-2]=0; coordinates[-1]=0;
    DMA_KEEP(argument);
    func_80015160(argument);
    if (!D_80082750) func_80048330();
    argument = command;
    DMA_KEEP(argument);
    coordinates[0]=0; coordinates[1]=0;
    coordinates[2]=right; coordinates[3]=0;
    coordinates[4]=right; coordinates[5]=bottom;
    coordinates[6]=0; coordinates[7]=bottom;
    coordinates[-2]=0; coordinates[-1]=0;
    func_80015160(argument);
    result = 0;
    D_8015E5B4 = one;
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();

#include "offroad_dma_matching.h"
extern u32 D_801DF530[], D_801E3180[], D_80103B78, D_80105FA4;
extern u32 D_80097088, D_80096970, D_80096A34, D_80106720;
extern u32 D_800D4330[], *D_800928E4, D_800D52A8;
extern u32 func_80040DE8(u32 *, u32 *);
void func_80038040(void)
{
    DMA_LOCAL(u32 *, asset, "$4") = D_801DF530;
    DMA_LOCAL(u32 *, output, "$5") = &D_80103B78;
    u32 loaded;
    DMA_LOCAL(u32 *, pool, "$3");
    DMA_LOCAL(s32, offset, "$4");
    DMA_LOCAL(u32, next, "$5");
    DMA_KEEP(asset); DMA_KEEP(output); DMA_NOP();
    loaded = func_80040DE8(asset, output);
    asset = D_801E3180;
    output = &D_80105FA4;
    D_80097088 = loaded;
    DMA_KEEP(asset); DMA_KEEP(output); DMA_NOP();
    loaded = func_80040DE8(asset, output);
    pool = D_800D4330;
    next = (u32)(unsigned long)pool + 0xF78;
    offset = 0xF50;
    D_80096970 = loaded;
    D_80096A34 = 0;
    D_80106720 = 0;
    D_800928E4 = pool;
    do {
        *(u32 *)((unsigned long)D_800D4330 + offset) = next;
        offset -= 0x28;
        next -= 0x28;
    } while (offset >= 0);
    D_800D52A8 = 0;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

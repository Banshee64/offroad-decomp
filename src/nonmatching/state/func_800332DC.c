#include "offroad_dma_matching.h"
extern volatile u32 D_80105D80, D_801032EC, D_80088298, D_800963B4, D_801021B8;
extern volatile u32 D_800970A4, D_8012C20C, D_8015E638, D_80105EE0;
extern u32 D_80087734[];
void func_800332DC(void)
{
    DMA_LOCAL(u32, mode, "$2") = 4;
    DMA_LOCAL(u32, x, "$4") = 256;
    DMA_LOCAL(u32, y, "$3") = 352;
    DMA_KEEP(mode); DMA_KEEP(x); DMA_KEEP(y);
    D_80105D80 = mode;
    D_801032EC = 20;
    D_80088298 = (u32)(unsigned long)D_80087734;
    D_800963B4 = x;
    D_801021B8 = y;
    D_800970A4 = 0;
    D_8012C20C = y;
    D_8015E638 = x;
    D_80105EE0 = 332;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

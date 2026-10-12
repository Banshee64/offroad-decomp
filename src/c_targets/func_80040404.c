#include "offroad_dma_matching.h"
extern u32 D_8015E5D4, D_8009714C;
extern void func_80040554(u32, u32);
void func_80040404(u32 argument)
{
    DMA_LOCAL(u32, mode, "$5") = D_8015E5D4;
    D_8009714C = 28;
    DMA_KEEP(mode);
    DMA_NOP();
    func_80040554(argument, mode);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

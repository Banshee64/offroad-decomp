#include "offroad_dma_matching.h"
extern u32 *D_80106000, D_8010227C[], D_801067C4[];
extern void func_8004CE80(u32), func_80043FF0(void);
void func_8004CE2C(void)
{
    DMA_LOCAL(u32, index, "$4") = D_80106000[5];
    D_8010227C[index] = 0;
    D_801067C4[index] = 1;
    DMA_KEEP(index);
    DMA_NOP();
    func_8004CE80(index);
    func_80043FF0();
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

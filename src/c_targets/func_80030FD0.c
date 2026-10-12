#include "offroad_dma_matching.h"
extern u32 D_800903BC, D_800903C0, D_80102334, D_8012C1F0, D_800D5920;
extern u8 D_80094960;
extern void func_80040DC0(void), func_80006C50(void), func_80004160(void), func_800078D4(void);
void func_80030FD0(void)
{
    DMA_LOCAL(u32 *, word, "$3") = &D_800903BC;
    *word &= 0xC083;
    DMA_KEEP(word);
    D_800903C0 &= 0xC083;
    DMA_NOP();
    func_80040DC0();
    D_80094960 = 0;
    DMA_NOP();
    func_80006C50();
    func_80004160();
    func_800078D4();
    D_8012C1F0 = 0;
    D_800D5920 = D_80102334 & 2;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

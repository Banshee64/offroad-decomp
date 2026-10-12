#include "offroad_dma_matching.h"
extern u32 *D_80106000;
extern u8 D_80094960;
extern u32 D_800D52D8[];
extern void func_8004D088(void);
void func_8004D030(void)
{
    u32 index = D_80106000[5];
    D_80094960 = (D_80094960 & 0xF1) | 8;
    D_800D52D8[index] = 2;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set nomove");
#endif
    func_8004D088();
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set move");
#endif
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

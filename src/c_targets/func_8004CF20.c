#include "offroad_dma_matching.h"
extern u32 *D_80106000;
extern u8 D_80094960;
extern u32 D_800D52D8[];
extern void func_8004CF78(void);
void func_8004CF20(void)
{
    u32 index = D_80106000[5];
    D_80094960 = (D_80094960 & 0xF1) | 4;
    D_800D52D8[index] = 1;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set nomove");
#endif
    func_8004CF78();
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set move");
#endif
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

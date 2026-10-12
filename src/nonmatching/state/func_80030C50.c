#include "offroad_dma_matching.h"
extern u32 D_800D52E0, D_800CF630[];
extern void func_80015160(u32 *);
void func_80030C50(void)
{
    DMA_LOCAL(u32, count, "$2") = D_800D52E0;
    DMA_LOCAL(u32 *, command, "$16") = D_800CF630;
    DMA_LOCAL(u32, sentinel, "$3") = (u32)-1;
    D_800D52E0 = --count;
    DMA_KEEP(sentinel);
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set nomove");
#endif
    if (count != sentinel) do {
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile(".set move");
#endif
        command[0] |= 0x200;
        func_80015160(command);
        count = D_800D52E0 - 1;
        D_800D52E0 = count;
        command += 15;
    } while (count != (u32)-1);
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set move");
#endif
    D_800D52E0 = 0;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

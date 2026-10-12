#include "offroad_dma_matching.h"
extern u32 D_800969F0;
extern volatile u32 D_800969F4, D_800969F8, D_800969FC;
extern volatile u32 D_80096A00, D_80096A04, D_80096A08, D_80096A0C;
extern volatile u32 D_80096A10, D_80096A14, D_80096A18, D_80096A1C;
extern volatile u32 D_80096A20, D_80096A24, D_80096A28;
extern void func_80015160(volatile void *);

void func_80039C54(u32 offset)
{
    DMA_LOCAL(u32 *, command, "$3");
    DMA_LOCAL(u32, upper, "$2");
    command = &D_800969F0;
    *command = 0x2000;
    D_800969F8 = 437;
    D_80096A00 = 500; D_80096A08 = 500;
    D_80096A10 = 402;
    DMA_KEEP(offset);
    D_800969FC = offset + 290;
    DMA_KEEP(offset);
    upper = offset + 270;
    offset += 370;
    D_80096A0C = offset; D_80096A14 = offset;
    D_800969F4 = 0; D_80096A28 = 0;
    D_80096A04 = upper;
    D_80096A18 = 0; D_80096A1C = 0;
    D_80096A20 = 0; D_80096A24 = 0;
    __asm__ volatile("" ::: "memory");
    func_80015160(command);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

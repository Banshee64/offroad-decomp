#include "offroad_dma_matching.h"
extern u32 D_800969F0;
extern volatile u32 D_800969F4, D_800969F8, D_800969FC;
extern volatile u32 D_80096A00, D_80096A04, D_80096A08, D_80096A0C;
extern volatile u32 D_80096A10, D_80096A14, D_80096A18, D_80096A1C;
extern volatile u32 D_80096A20, D_80096A24, D_80096A28;
extern void func_80015160(volatile void *);

void func_80039AF4(void)
{
    DMA_LOCAL(u32 *, command, "$4");
    DMA_LOCAL(u32, left, "$3");
    DMA_LOCAL(u32, bottom, "$2");
    command = &D_800969F0;
    bottom = 0x2000;
    left = 228;
    __asm__ volatile("" : "=r"(bottom), "=r"(left) : "0"(bottom), "1"(left));
    *command = bottom;
    bottom = 284;
    D_80096A00 = bottom; D_80096A08 = bottom;
    bottom = 21;
    D_800969FC = bottom; D_80096A04 = bottom;
    bottom = 74;
    D_800969F4 = 0; D_80096A28 = 0;
    D_800969F8 = left; D_80096A10 = left;
    D_80096A0C = bottom; D_80096A14 = bottom;
    D_80096A18 = 0; D_80096A1C = 0;
    D_80096A20 = 0; D_80096A24 = 0;
    DMA_NOP();
    func_80015160(command);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

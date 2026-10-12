#include "offroad_dma_matching.h"
extern u32 D_800969F0;
extern volatile u32 D_800969F4, D_800969F8, D_800969FC;
extern volatile u32 D_80096A00, D_80096A04, D_80096A08, D_80096A0C;
extern volatile u32 D_80096A10, D_80096A14, D_80096A18, D_80096A1C;
extern volatile u32 D_80096A20, D_80096A24, D_80096A28;
extern void func_80015160(volatile void *);

void func_80039BA4(u32 offset)
{
    u32 *command;
    DMA_LOCAL(u32, left, "$3");
    DMA_LOCAL(u32, top, "$2");
    command = &D_800969F0;
    top = 0x2000;
    left = 24;
    __asm__ volatile("" : "=r"(command), "=r"(top), "=r"(left) : "0"(command), "1"(top), "2"(left));
    *command = top;
    top = 134;
    D_80096A00 = top; D_80096A08 = top;
    DMA_KEEP(offset);
    top = offset + 72;
    offset += 122;
    D_80096A0C = offset; D_80096A14 = offset;
    D_800969F4 = 0; D_80096A28 = 0;
    D_800969F8 = left; D_80096A10 = left;
    D_800969FC = top; D_80096A04 = top;
    D_80096A18 = 0; D_80096A1C = 0;
    D_80096A20 = 0; D_80096A24 = 0;
    __asm__ volatile("" ::: "memory");
    func_80015160(command);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

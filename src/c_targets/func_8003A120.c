#include "offroad_dma_matching.h"
extern u32 D_800969F0;
extern volatile u32 D_800969F8, D_800969FC, D_80096A00, D_80096A04;
extern volatile u32 D_80096A08, D_80096A0C, D_80096A10, D_80096A14;
extern void func_80015160(void *);
void func_8003A120(u32 flags, u32 x, u32 y, u32 width, volatile u32 height)
{
    volatile u32 *command = &D_800969F0;
    u32 bottom;
    *command = flags;
    bottom = height;
    if (!flags) *command = 0x2000;
    D_80096A08 = x + width; D_80096A00 = x + width;
    D_80096A10 = x; D_800969F8 = x;
    D_80096A04 = y; D_800969FC = y;
    D_80096A14 = y + bottom; D_80096A0C = y + bottom;
    DMA_KEEP(command);
    func_80015160((void *)command);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

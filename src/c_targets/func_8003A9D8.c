#include "offroad_dma_matching.h"
extern u32 D_80103370, D_8010220C;
extern u32 D_800969F0;
extern volatile u32 D_800969F4, D_800969F8, D_800969FC;
extern volatile u32 D_80096A00, D_80096A04, D_80096A08, D_80096A0C;
extern volatile u32 D_80096A10, D_80096A14, D_80096A18, D_80096A1C;
extern volatile u32 D_80096A20, D_80096A24, D_80096A28;
extern void func_80015160(volatile void *);

void func_8003A9D8(u32 x, u32 y, u32 width, u32 height,
                   volatile u32 *descriptor, u32 texels, u32 palettes)
{
    DMA_LOCAL(u32 *, command, "$10");
    DMA_LOCAL(u32, right, "$6");
    DMA_LOCAL(u32, bottom, "$7");
    u32 mode = D_80103370;
    u32 flags;
    right = x + width;
    flags = descriptor[0];
    command = &D_800969F0;
    bottom = y + height;
    D_8010220C = right;
    *command = flags | 0x200;
    if (mode) *command = flags | 0x2200;
    D_800969F4 = texels + descriptor[1] * 2;
    {
        u32 palette = descriptor[5];
        D_800969F8 = x; D_800969FC = y;
        D_80096A00 = right; D_80096A04 = y;
        D_80096A08 = right; D_80096A0C = bottom;
        D_80096A10 = x; D_80096A14 = bottom;
        D_80096A28 = palettes + palette * 128;
    }
    D_80096A18 = descriptor[4];
    D_80096A1C = descriptor[4] + descriptor[2] - 1;
    {
        u32 h = descriptor[3];
        u32 u = descriptor[4];
        u32 w = descriptor[2];
        D_80096A20 = ((h - 1) << 8) | (u + w - 1);
    }
    {
        u32 h = descriptor[3];
        u32 u = descriptor[4];
        D_80096A24 = ((h - 1) << 8) | u;
    }
    __asm__ volatile("" ::: "memory");
    func_80015160(command);
    D_8010220C++;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

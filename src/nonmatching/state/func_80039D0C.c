#include "offroad_dma_matching.h"
extern volatile u32 D_8010220C, D_80096410;
extern u32 D_800907E4, D_80095F90;
extern u32 D_801ACFA0[];
extern void func_8003A7C4(s32, u32, u32, u32, u32, s32);
extern void func_8003A9D8(u32, u32, u32, u32, volatile u32 *, u32, u32);

void func_80039D0C(u32 first, u32 second, u32 third, u32 offset)
{
    DMA_LOCAL(u32, value, "$16");
    DMA_LOCAL(u32, last, "$20");
    DMA_LOCAL(u32, byteOffset, "$17");
    DMA_LOCAL(s32, bank, "$18");
    u32 *descriptor;
    DMA_LOCAL(u32, y, "$6");
    u32 x;
    value = second;
    last = third;
    bank = 20;
    byteOffset = offset * 2;
    x = D_8010220C;
    y = D_80096410;
    func_8003A7C4(first & 0xFFFF, x, y,
                   D_800907E4 + byteOffset, D_80095F90, bank);
    {
        DMA_LOCAL(u32, width, "$6");
        DMA_LOCAL(u32, height, "$7");
        DMA_LOCAL(u32, drawX, "$4");
        DMA_LOCAL(u32, drawY, "$5");
        DMA_LOCAL(u32, texels, "$2");
        DMA_LOCAL(u32, palettes, "$3");
        width = 6;
        DMA_KEEP(width);
        drawX = D_8010220C;
        drawY = D_80096410;
        texels = D_800907E4;
        palettes = D_80095F90;
        height = 18;
        __asm__ volatile("" : "=r"(drawX), "=r"(drawY), "=r"(texels), "=r"(palettes), "=r"(height)
                          : "0"(drawX), "1"(drawY), "2"(texels), "3"(palettes), "4"(height));
        descriptor = D_801ACFA0 + 6;
        /* Keep the KMC stack-argument store before the texel-address addition. */
        func_8003A9D8(drawX, drawY, width, height, descriptor,
                       ({ DMA_KEEP(texels); texels + byteOffset; }), palettes);
    }
    value &= 0xFFFF;
    if (value < 10) {
        func_8003A7C4(0, D_8010220C, D_80096410,
                       D_800907E4 + byteOffset, D_80095F90, bank);
    }
    func_8003A7C4(value, D_8010220C, D_80096410,
                   D_800907E4 + byteOffset, D_80095F90, bank);
    func_8003A9D8(D_8010220C, D_80096410, 4, 18, descriptor - 6,
                   D_800907E4 + byteOffset, D_80095F90);
    value = last & 0xFFFF;
    if (value < 10) {
        func_8003A7C4(0, D_8010220C, D_80096410,
                       D_800907E4 + byteOffset, D_80095F90, bank);
    }
    func_8003A7C4(value, D_8010220C, D_80096410,
                   D_800907E4 + byteOffset, D_80095F90, bank);
    func_8003A9D8(D_8010220C, D_80096410, 12, 18, descriptor + 6,
                   D_800907E4 + byteOffset, D_80095F90);
    DMA_KEEP(descriptor);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

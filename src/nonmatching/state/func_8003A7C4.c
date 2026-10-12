#include "offroad_dma_matching.h"
extern signed char D_80106788[16], D_8006E824[];
extern volatile u32 D_80100130, D_8010220C;
extern s32 D_801ACC40[][6];
extern u32 D_8006E600[];
extern void func_8003A9D8(u32, u32, u32, u32, void *, u32, u32);
typedef s32 (*HudDescriptors)[6];

void func_8003A7C4(s32 value, u32 x, u32 y, u32 texels, u32 palettes, s32 bank)
{
    signed char *cursor = &D_80106788[15];
    s32 width = 0;
    if (value < 0) value = 0;
    *cursor = 0;
    if (!value) {
        *--cursor = '0';
        width = D_801ACC40[D_8006E824[bank + '0']][2];
        DMA_KEEP(width);
        DMA_NOP();
    } else {
        DMA_LOCAL(float, tenth, "$f6");
        DMA_LOCAL(float, bias, "$f4");
        tenth = 0.1f;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop" : "=f"(tenth) : "0"(tenth));
#endif
        bias = 0.01f;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop" : "=f"(bias) : "0"(bias));
#endif
        do {
            s32 quotient = (s32)((float)value * tenth + bias);
            s32 digit = (u32)value - (u32)quotient * 10;
            *--cursor = digit + '0';
            width += D_801ACC40[D_8006E824[digit + bank + '0']][2];
            value = quotient;
        } while (value);
    }
    {
        u32 flags = D_80100130;
        D_8010220C = x;
        if (flags & 4) D_8010220C = x - (width >> 1);
    }
    {
      signed char raw = *cursor;
      if (raw) {
      DMA_LOCAL(u32 *, widths, "$17");
      DMA_LOCAL(u32 *, heights, "$20");
      signed char *map;
      DMA_LOCAL(HudDescriptors, descriptors, "$19");
      widths = D_8006E600;
      heights = D_8006E600 + 1;
      DMA_KEEP(widths); DMA_KEEP(heights);
      map = bank + D_8006E824;
      DMA_KEEP(map);
      descriptors = D_801ACC40;
      DMA_KEEP(descriptors);
      do {
        DMA_LOCAL(s32, ch, "$3");
        s32 glyph;
        ch = raw;
        glyph = map[ch];
        ch -= '0';
        DMA_KEEP(ch);
        cursor++;
        func_8003A9D8(D_8010220C, y, widths[ch * 2], heights[ch * 2], descriptors[glyph], texels, palettes);
        raw = *cursor;
      } while (*cursor);
     }
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

#include "offroad_dma_matching.h"
extern signed char D_80106788[16], D_8006E824[];
extern volatile u32 D_80100130, D_8010220C;
extern s32 D_801ACC40[][6];
extern void func_8003AB20(void *, u32, u32, u32, u32);

void func_8003A5E4(s32 value, u32 x, u32 y, u32 texels, u32 palettes, s32 bank)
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
      signed char ch = *cursor;
#ifndef OFFROAD_HOST_TEST
      __asm__(".set nomove");
#endif
      if (ch) {
        signed char *map = bank + D_8006E824;
#ifndef OFFROAD_HOST_TEST
        __asm__(".set move");
#endif
        DMA_KEEP(map);
        do {
            s32 glyph = map[ch];
            cursor++;
            func_8003AB20(D_801ACC40[glyph], D_8010220C, y, texels, palettes);
            ch = *cursor;
        } while (ch);
      }
    }
#ifndef OFFROAD_HOST_TEST
    __asm__(".set move");
#endif
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

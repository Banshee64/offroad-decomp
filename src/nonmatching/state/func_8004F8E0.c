#include "offroad_dma_matching.h"

extern s32 D_8012C220, D_801067CC;
extern volatile s32 D_80084A00, D_80100138;
extern volatile s32 D_80000300, D_800963D8;
extern volatile u32 D_8006D0C4, D_800971A0, D_8009698C, D_80097134, D_800928D0;
extern u32 D_80084D60, D_80085620, D_800851C0;
extern volatile u32 D_80084D5C, D_8008561C, D_800851BC, D_800851CC, D_800851D0;
extern void *D_800971A8[];
extern void func_8005DF50(u32), func_8005E400(s32), func_8005E0C0(void *);
extern void func_8004FE60(void);

void func_8004F8E0(void)
{
    s32 framebuffer;
    s32 change, region;
    DMA_LOCAL(u32, a, "$5");
    DMA_LOCAL(u32, b, "$3");
    DMA_LOCAL(u32, c, "$6");
    DMA_LOCAL(u32, d, "$7");
    DMA_LOCAL(volatile u32 *, word, "$4");
    DMA_LOCAL(s32, one, "$16");
    DMA_LOCAL(s32, invalid, "$2");
    framebuffer = D_8012C220;
    change = D_80084A00;
    invalid = -1;
    DMA_KEEP(invalid);
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : : "$31");
#endif
    D_8012C220 = invalid;
    D_801067CC = framebuffer;
    one = 1;
    if (change) {
        u32 mode = D_8006D0C4;
        D_80100138 = one;
        DMA_NOP();
        func_8005DF50(mode);
        region = D_80000300;
        D_80084A00 = 0;
        if (region == one) {
            u32 delta = 0xFFFF0;
            word = &D_80084D60;
            a = *word; b = D_80084D5C;
            *word = 0x21A;
            DMA_KEEP(word);
            D_8009698C = b; b += delta;
            D_800971A0 = a; D_80084D5C = b;
        } else if (region == 2) {
            u32 delta = 0xFFFF0;
            word = &D_80085620;
            a = *word; b = D_8008561C;
            *word = 0x21A;
            DMA_KEEP(word);
            D_8009698C = b; b += delta;
            D_800971A0 = a; D_8008561C = b;
        } else {
            u32 delta = 0xFFFF0;
            u32 timing = 0x320258;
            word = &D_800851C0;
            a = *word; b = D_800851BC;
            c = D_800851CC; d = D_800851D0;
            *word = 0x21A;
            DMA_KEEP(word);
            D_800851CC = 0x358; D_800851D0 = timing;
            D_8009698C = b; b += delta;
            D_800971A0 = a; D_80097134 = c; D_800928D0 = d;
            D_800851BC = b;
        }
        D_800963D8 = 1;
        __asm__ volatile("" ::: "memory");
        func_8005E400(0);
    }
    {
        DMA_LOCAL(void *, frame, "$4");
        DMA_KEEP(framebuffer);
        frame = D_800971A8[framebuffer * 2];
        DMA_KEEP(frame);
        DMA_NOP();
        func_8005E0C0(frame);
    }
    func_8004FE60();
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

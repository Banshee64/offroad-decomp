#include "offroad_dma_matching.h"
extern volatile s32 D_80000300, D_800963D8, D_80100138;
extern volatile u32 D_8006D0C4;
extern void *D_80096988;
extern u8 D_80084D40[], D_800851A0[], D_80085600[];
extern u8 D_8008A000[], D_80089880[], D_800886C8[];
#ifdef OFFROAD_HOST_TEST
#define bootStackTop D_80089880
#else
extern u8 bootStackTop[] __asm__("D_80089880");
#endif
extern void func_8005DB70(s32), func_8005DF00(void *), func_8005E400(s32);
extern void func_8005DF50(u32), func_800609F0(s32, void *, void *, s32);
extern void func_80061F20(void *, s32, void (*)(void *), void *, void *, s32);
extern void func_800628B0(void *), func_8004F0CC(void *);

void func_8004EFCC(void *argument)
{
    void *mode;
    s32 region;
    u32 features;
    (void)argument;
    func_8005DB70(254);
    region = D_80000300;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set nomove");
#endif
    if (region == 1) {
        mode = D_80084D40;
    }
    else {
        mode = D_800851A0;
        if (region == 2) mode = D_80085600;
    }
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set move");
#endif
    func_8005DF00(mode);
    D_80096988 = mode;
    D_800963D8 = 0;
    __asm__ volatile("" ::: "memory");
    func_8005E400(1);
    features = D_8006D0C4;
    D_80100138 = 1;
    DMA_NOP();
    func_8005DF50(features);
    func_800609F0(150, D_8008A000, D_80089880, 480);
    func_80061F20(D_800886C8, 2, func_8004F0CC, 0, bootStackTop, 10);
    func_800628B0(D_800886C8);
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set nomove");
#endif
    for (;;) {}
}
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif

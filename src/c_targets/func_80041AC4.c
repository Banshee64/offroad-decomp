#include "offroad_dma_matching.h"
extern volatile s32 D_8006EC20, D_80102210;
extern s32 D_80102278;
extern volatile u32 D_800903B8[];
extern void (*D_8006EC14)(void);
extern void (*volatile D_8012C350)(void);
extern void func_80047668(s32), func_80048160(void), func_80046C68(void);
extern void func_80030E50(void), func_80016A28(s32), func_8004F600(void);
extern s32 func_8004F6CC(s32);
extern void func_80043C50(void), func_80043E28(void (*)(void), u32);
extern void func_80032630(void), func_80053DA4(s32);

s32 func_80041AC4(void)
{
    SCHEDULER_RESULT(s32, result);
    DMA_LOCAL(s32, two, "$16");
    result = D_8006EC20;
    if (result >= 0) {
        DMA_LOCAL(volatile u32 *, input, "$3");
        input = D_800903B8;
        DMA_KEEP(input);
        input = (volatile u32 *)((u32)result * 4 + (unsigned long)input);
        DMA_KEEP(input);
        if ((*input & 4) || (*input & 0x20)) {
            DMA_LOCAL(s32, selection, "$3");
            selection = D_80102278;
            DMA_KEEP(selection);
            two = 2;
            if (selection == 1) {
                DMA_KEEP(two);
                D_80102278 = 2;
#ifndef OFFROAD_HOST_TEST
                __asm__ volatile(".set nomove");
#endif
                goto notify;
            } else if (selection == two) {
                D_80102278 = 0;
notify:
#ifndef OFFROAD_HOST_TEST
                __asm__ volatile(".set move");
#endif
                func_80047668(0x43B);
            } else if (selection == 3) {
                void (*next)(void);
                func_80048160();
                func_80046C68();
                func_80030E50();
                func_80016A28(0);
                func_8004F6CC(0);
                func_8004F600();
                func_80016A28(0);
                func_8004F6CC(0);
                func_8004F600();
                func_80043C50();
                func_80043E28(func_80032630, 0xD000);
                next = D_8006EC14;
                D_80102210 = two;
                D_8006EC20 = 0;
                D_8012C350 = next;
#ifndef OFFROAD_HOST_TEST
                __asm__ volatile(".set nomove");
#endif
            } else {
#ifndef OFFROAD_HOST_TEST
                __asm__ volatile(".set move");
#endif
                func_80053DA4(1);
                D_8006EC20 = 0;
            }
        }
        if ((D_800903B8[D_8006EC20] & 0x02000000) && D_80102278 == 0) {
            func_80047668(0x42F);
            D_80102278 = 1;
        }
        if ((D_800903B8[D_8006EC20] & 0x04000000) && D_80102278 == 1) {
            func_80047668(0x42F);
            D_80102278 = 0;
        }
        if ((D_800903B8[D_8006EC20] & 0x02000000) && D_80102278 == 2) {
            func_80047668(0x42F);
            D_80102278 = 3;
        }
        if ((D_800903B8[D_8006EC20] & 0x04000000) && D_80102278 == 3) {
            func_80047668(0x42F);
            D_80102278 = 2;
        }
        result = D_8006EC20;
    }
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();

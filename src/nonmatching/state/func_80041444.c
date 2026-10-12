#include "offroad_dma_matching.h"
extern volatile s32 D_800969AC, D_8006D0A0, D_8006EC20, D_8009639C;
extern volatile u32 D_8009599C, D_80102210, D_8012C500;
extern u8 D_80094A70[], D_80094AB8[];
extern void *D_80100100;
extern u32 D_800CF60C[];
extern u32 *D_80103AFC;
extern void (*volatile D_8012C350)(void);
extern void func_800416F8(void), func_80016A28(s32), func_80043EFC(void);
extern s32 func_80045020(s32), func_8004F6CC(s32);
extern void func_80044C14(s32, s32), func_8001856C(s32);
extern void func_8004D160(void), func_8001775C(s32), func_800451D0(s32);
extern void func_80011BD0(void), func_80044F68(s32), func_80044EF0(void);
extern void func_800380E0(u32), func_80030C50(void);
extern void func_8004F600(void), func_80048358(void);

void func_80041444(void)
{
    DMA_LOCAL(s32, one, "$16");
    DMA_LOCAL(s32, argument, "$4");
    DMA_LOCAL(u8 *, buffer, "$2");
    D_800969AC = 2;
    DMA_NOP();
    func_80043EFC();
    buffer = D_80094A70;
    DMA_KEEP(buffer);
    D_8009599C = 0;
    D_8006D0A0 = 0;
    D_80100100 = buffer;
    __asm__ volatile("" ::: "memory");
    func_80016A28(1);
    argument = D_8006D0A0;
    DMA_KEEP(argument); DMA_NOP();
    {
        s32 searchCount = func_80045020(argument);
        func_80044C14(searchCount, D_8006D0A0);
    }
    argument = D_8006D0A0;
    DMA_KEEP(argument); DMA_NOP();
    func_8001856C(argument);
    if (D_80103AFC[D_800CF60C[D_8006D0A0] * 4] & 4) func_8004D160();
    else func_8001775C(0);
    argument = D_8006D0A0;
    DMA_KEEP(argument); DMA_NOP();
    func_800451D0(argument);
    func_80011BD0();
    if (!D_8006EC20 && D_80102210 - 3 < 2) {
        argument = D_8009599C;
        DMA_KEEP(argument); DMA_NOP();
        func_800380E0(argument);
    }
    func_8004F6CC(0);
    func_8004F600();
    D_8009599C = 1;
    D_8006D0A0 = 1;
    D_80100100 = D_80094AB8;
    __asm__ volatile("" ::: "memory");
    func_80016A28(1);
    argument = D_8006D0A0;
    DMA_KEEP(argument); DMA_NOP();
    {
        s32 searchCount = func_80045020(argument);
        func_80044C14(searchCount, D_8006D0A0);
    }
    argument = D_8006D0A0;
    DMA_KEEP(argument); DMA_NOP();
    func_8001856C(argument);
    if (D_80103AFC[D_800CF60C[D_8006D0A0] * 4] & 4) func_8004D160();
    else func_8001775C(0);
    argument = D_8006D0A0;
    DMA_KEEP(argument); DMA_NOP();
    func_800451D0(argument);
    func_80011BD0();
    if (!D_8006EC20 && D_80102210 - 3 < 2) {
        argument = D_8009599C;
        DMA_KEEP(argument); DMA_NOP();
        func_800380E0(argument);
    }
    argument = D_8006D0A0;
    DMA_KEEP(argument);
    one = 1;
    DMA_KEEP(one);
    func_80044F68(one - argument);
    func_80044EF0();
    func_80030C50();
    func_8004F6CC(0);
    func_8004F600();
    D_8009639C = one;
    DMA_NOP();
    func_80048358();
    {
        DMA_LOCAL(u32, frames, "$3");
        DMA_LOCAL(u32, display, "$4");
        frames = D_8012C500;
        DMA_KEEP(frames);
        display = D_8009599C;
        DMA_KEEP(display);
        D_8012C350 = func_800416F8;
        __asm__ volatile("" : "=r"(frames), "=r"(display) : "0"(frames), "1"(display) : "memory");
        D_8012C500 = frames + 1;
        D_8009599C = display ^ 1;
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

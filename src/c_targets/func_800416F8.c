#include "offroad_dma_matching.h"
extern volatile s32 D_801001CC, D_800969AC, D_8006D0A0, D_8006EC20;
extern volatile u32 D_8009599C, D_80102210, D_8012C500;
extern volatile s32 D_8015E5B0, D_8009639C;
extern u8 D_80094A70[];
extern void *D_80100100;
extern u32 D_800CF60C[];
extern u32 *D_80103AFC;
extern void (*volatile D_8012C350)(void);
extern void func_80016A28(s32), func_800111EC(void), func_800110B0(void);
extern s32 func_8004197C(s32);
extern void func_80043EFC(void), func_8004D700(void);
extern s32 func_80045020(s32);
extern void func_80044C14(s32, s32), func_8001856C(s32);
extern void func_8004D160(void), func_8001775C(s32), func_800451D0(s32);
extern void func_80011BD0(void), func_80044F68(s32), func_80044EF0(void);
extern void func_80039160(u32), func_80030C50(void), func_80041D4C(s32);
extern s32 func_8004F6CC(s32);
extern void func_8004F600(void), func_80048358(void);

void func_800416F8(void)
{
    s32 elapsed = D_801001CC;
    D_801001CC = 0;
    D_800969AC = elapsed;
    __asm__ volatile("" ::: "memory");
    func_80016A28(1);
    func_800111EC();
    if (!func_8004197C(1)) {
        func_800110B0();
        func_80043EFC();
    }
    func_8004D700();
    if (D_8012C350 == func_800416F8) {
        DMA_LOCAL(u32, frame, "$4");
        DMA_LOCAL(u8 *, selected, "$2");
        DMA_LOCAL(u8 *, base, "$3");
        DMA_LOCAL(s32, argument, "$4");
        frame = D_8009599C;
        DMA_KEEP(frame);
        base = D_80094A70;
        DMA_KEEP(base);
        selected = (u8 *)(frame * 72 + (unsigned long)base);
        DMA_KEEP(selected);
        D_8006D0A0 = frame;
        D_80100100 = selected;
        DMA_NOP();
        {
            s32 searchCount = func_80045020(frame);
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
        func_80044F68(1 - D_8006D0A0);
        func_80044EF0();
        if (!D_8006EC20 && D_80102210 - 3 < 2) {
            argument = D_8009599C;
            DMA_KEEP(argument); DMA_NOP();
            func_80039160(argument);
        }
        func_80030C50();
        func_80041D4C(1);
        func_8004F6CC(0);
        {
            s32 now = D_801001CC;
            s32 limit = D_8015E5B0;
            if (now < limit) {
                do { now = D_801001CC; } while (now < limit);
            }
        }
        func_8004F600();
        D_8009639C = 1;
        DMA_NOP();
        func_80048358();
        {
            u32 frames = D_8012C500;
            u32 display = D_8009599C;
            D_8012C500 = frames + 1;
            D_8009599C = display ^ 1;
        }
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

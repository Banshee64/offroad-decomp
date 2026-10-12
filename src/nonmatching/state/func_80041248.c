#include "offroad_dma_matching.h"
extern volatile s32 D_801001CC, D_800969AC, D_8006D0A0, D_8006EC20;
extern volatile s32 D_8012C1F0, D_8015E5B0, D_8009639C;
extern volatile u32 D_8009599C, D_80102210, D_8012C500;
extern u32 D_800CF60C[];
extern u32 *D_80103AFC;
extern void (*volatile D_8012C350)(void);
extern void func_80016A28(s32), func_800111EC(void), func_800110B0(void);
extern s32 func_8004197C(s32), func_80045020(s32);
extern void func_80043EFC(void), func_8004D700(void);
extern void func_80044C14(s32, s32), func_8001856C(s32);
extern void func_8004D160(void), func_8001775C(s32), func_800451D0(s32);
extern void func_80011BD0(void), func_80044F68(s32), func_80044EF0(void);
extern void func_800380E0(u32), func_80030C50(void), func_80041D4C(s32);
extern s32 func_8004F6CC(s32);
extern void func_8004F600(void), func_80048358(void);

void func_80041248(void)
{
    s32 elapsed = D_801001CC;
    D_801001CC = 0;
    D_8006D0A0 = 0;
    D_800969AC = elapsed;
    func_80016A28(0);
    func_800111EC();
    if (!func_8004197C(0)) {
        func_800110B0();
        func_80043EFC();
    }
    func_8004D700();
    if (D_8012C350 == func_80041248) {
        if (!D_8009599C) {
            func_80044F68(0);
            func_80044EF0();
        } else {
            func_80044C14(func_80045020(0), 0);
        }
        func_8001856C(0);
        {
            s32 current = D_800969AC;
            s32 maximum = D_8012C1F0;
            if ((s32)((u32)current - (u32)maximum) > 0) D_8012C1F0 = current;
        }
        if (D_80103AFC[D_800CF60C[0] * 4] & 4) func_8004D160();
        else func_8001775C(0);
        func_800451D0(0);
        func_80011BD0();
        if (!D_8006EC20 && D_80102210 - 3 < 2) func_800380E0(0);
        func_80030C50();
        func_80041D4C(0);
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

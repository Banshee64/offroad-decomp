#include "offroad_dma_matching.h"
extern volatile s32 D_801001CC, D_800969AC, D_8012C1F0, D_8015E5B0, D_8009639C;
extern volatile u32 D_8012C500, D_8009599C;
extern void func_80016A28(s32), func_800111EC(void), func_800110B0(void);
extern void func_80043EFC(void), func_8004D700(void), func_80030C50(void);
extern s32 func_8004F6CC(s32);
extern void func_8004F600(void), func_80048358(void);

void func_80041148(void)
{
    s32 elapsed = D_801001CC;
    D_801001CC = 0;
    D_800969AC = elapsed;
    func_80016A28(0);
    {
        s32 current = D_800969AC;
        s32 maximum = D_8012C1F0;
        if ((s32)((u32)current - (u32)maximum) > 0) D_8012C1F0 = current;
    }
    func_800111EC();
    func_800110B0();
    func_80043EFC();
    func_8004D700();
    func_80030C50();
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
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

#include "offroad_dma_matching.h"
extern volatile s32 D_8006EC20;
extern volatile s32 D_801001CC, D_8015E5B0;
extern void func_80007930(void);

void func_80041918(void)
{
    if (!D_8006EC20) func_80007930();
    {
        u32 ticks = D_801001CC;
        u32 limit = D_8015E5B0;
        D_801001CC = ticks + 1;
        (void)D_801001CC;
        if (limit >= 5) D_8015E5B0 = 2;
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

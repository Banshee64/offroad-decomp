#include "offroad_dma_matching.h"
extern s32 D_800903D8, D_800969AC;
extern u32 D_800CF618, D_800928E0, D_801BE8B0[];
extern void func_8003AB20(void *, u32, u32, u32, u32);
void func_8003AE88(u32 x, u32 y)
{
    s32 counter = (u32)D_800903D8 - (u32)D_800969AC;
    D_800903D8 = counter;
    if (counter > 0)
        func_8003AB20(D_801BE8B0, x, y, D_800928E0, D_800CF618);
    else if (counter < -10) D_800903D8 = 20;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

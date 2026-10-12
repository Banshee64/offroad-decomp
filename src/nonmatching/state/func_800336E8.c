#include "offroad_dma_matching.h"
extern u32 *D_80106000;
extern void func_80043EBC(u32,s32);
void func_800336E8(void)
{
    func_80043EBC(D_80106000[1],-1);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

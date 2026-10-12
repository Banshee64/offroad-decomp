#include "offroad_dma_matching.h"
extern u32 *D_80106000;
extern void func_8004CFA4(u32, u32);
void func_8004CF78(void)
{
    func_8004CFA4(1, D_80106000[5]);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

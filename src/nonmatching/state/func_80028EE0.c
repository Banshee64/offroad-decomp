#include "offroad_dma_matching.h"
extern u32 *D_80106000;
extern void func_80028D94(u32 *, u32 *);
void func_80028EE0(void)
{
    u32 *context = D_80106000;
    u32 *object = (u32 *)(unsigned long)context[5];
    context[6] = 6400;
    context[7] = 0;
    func_80028D94(context, object);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

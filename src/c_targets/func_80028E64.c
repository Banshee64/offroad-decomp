#include "offroad_dma_matching.h"
extern u32 *D_80106000;
extern void func_80028D94(u32 *, u32 *);
void func_80028E64(void)
{
    u32 *context = D_80106000;
    u32 *object = (u32 *)(unsigned long)context[5];
    context[6] = 12800;
    context[7] = 255;
    context[8] = 255;
    func_80028D94(context, object);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

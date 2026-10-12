#include "offroad_scheduler_matching.h"
extern u32 *D_80106000;
extern u32 D_80101B28;
extern void func_80045A90(void), func_80043EBC(u32, u32);
void func_80045A40(void)
{
    u32 *context = D_80106000;
    context[5] = 0;
    if (D_80101B28) func_80043EBC((u32)(unsigned long)func_80045A90, 0);
    else func_80043EBC(context[1], 1);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

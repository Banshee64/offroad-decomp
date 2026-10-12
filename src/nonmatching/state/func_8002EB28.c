#include "offroad_dma_matching.h"
extern u32 *D_80106000,D_8007F96C;
extern void func_8002EB90(void),func_80043EBC(u32,s32);
void func_8002EB28(void)
{
    DMA_LOCAL(u32 *, context, "$4")=D_80106000;
    u32 *object=(u32 *)(unsigned long)context[5];
    DMA_LOCAL(u32 *, refreshed, "$3");
    object[5]&=~D_8007F96C;
    ((u32 *)(unsigned long)context[5])[22]=0;
    refreshed=(u32 *)(unsigned long)context[5];
    DMA_KEEP(refreshed);
    context[6]=256;
    context[7]=refreshed[8];
    func_80043EBC((u32)(unsigned long)func_8002EB90,1);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

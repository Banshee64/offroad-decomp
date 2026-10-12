/* Detach the current object, run cleanup, and terminate through the live context. */
#include "offroad_dma_matching.h"
extern u32 *D_80106000,D_8007F96C;
extern void func_8004C658(u32 *),func_80043EBC(u32,s32);
void func_8002F4A4(void)
{
    DMA_LOCAL(u32 *,context,"$4")=D_80106000;
    DMA_LOCAL(u32 *,object,"$5")=(u32 *)(unsigned long)context[5];
    object[5]&=~D_8007F96C;
    ((u32 *)(unsigned long)context[5])[22]=0;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set nomove");
#endif
    func_8004C658((u32 *)(unsigned long)context[5]);
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set move");
#endif
    func_80043EBC(D_80106000[1],-1);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

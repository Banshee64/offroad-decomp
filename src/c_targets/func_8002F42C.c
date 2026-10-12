/* Advance the signed channel level by four, clamp, and dispatch the live continuation. */
#include "offroad_dma_matching.h"
extern s16 *D_80081830;
extern s32 D_800D5924;
extern u32 *D_80106000;
extern void func_80046EE0(u32,s32),func_80043EBC(u32,s32);
void func_8002F42C(void)
{
    s32 current=D_80081830[0],limit=D_800D5924;
    DMA_LOCAL(s32,value,"$5");
    DMA_LOCAL(u32,callback,"$4");
    if(current>=limit){callback=D_80106000[1];DMA_KEEP(callback);value=-1;goto dispatch;}
    value=current+4;
    if(limit<value)value=limit;
    func_80046EE0(0,value);
    callback=D_80106000[1];DMA_KEEP(callback);value=1;
dispatch:
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set nomove");
#endif
    func_80043EBC(callback,value);
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set move");
#endif
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

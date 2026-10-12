#include "offroad_dma_matching.h"
extern u32 D_80102210, D_8007F96C;
extern u32 *D_80106000;
extern void func_8002ECEC(void),func_80043EBC(u32,s32);
void func_8002EBBC(void)
{
    DMA_LOCAL(u32 *,context,"$5")=D_80106000;
    DMA_LOCAL(u32 *,object,"$3");
    DMA_LOCAL(u32 *,attached,"$2");
    u32 *records;
    u32 index;
    DMA_LOCAL(u32,callback,"$4");
    DMA_LOCAL(s32,delay,"$5");
    if(D_80102210!=3){
        object=(u32 *)(unsigned long)context[5];
        if(object[22]==(u32)(unsigned long)context){
            object[22]=0;
            attached=(u32 *)(unsigned long)context[5];
            attached[5]&=~D_8007F96C;
        }
        callback=D_80106000[1];delay=-1;goto dispatch;
    }
    context[8]=0;
    index=((volatile u32 *)context)[8];records=(u32 *)(unsigned long)context[7];
    context[10]=0;context[11]=0;context[12]=0;
    if(records[index*9+1]&4){
        attached=(u32 *)(unsigned long)context[5];
        context[6]=0;context[13]=attached[8];
    }
    index=context[8];records=(u32 *)(unsigned long)context[7];
    if(records[index*9+1]&6){
        DMA_LOCAL(u32 *,live,"$2")=D_80106000;
        DMA_LOCAL(u32 *,linked,"$4");
        object=(u32 *)(unsigned long)live[5];
        linked=(u32 *)(unsigned long)object[22];
        if(linked==live){
            object[22]=0;
            attached=(u32 *)(unsigned long)linked[5];
            attached[5]&=~D_8007F96C;
        }
    }
    callback=(u32)(unsigned long)func_8002ECEC;delay=0;
dispatch:
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set nomove");
#endif
    func_80043EBC(callback,delay);
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set move");
#endif
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

#include "offroad_dma_matching.h"
extern u32 *D_80106000;
extern u32 D_8007F96C;
extern s16 *D_80081830;
extern s32 D_800D5924;
extern void func_80048068(u32),func_80043EBC(u32,s32),func_8002F42C(void);
void func_8002F2FC(void)
{
    DMA_LOCAL(u32 *,context,"$5")=D_80106000;
    /* Retain this state block even if a callback replaces the live context. */
    u32 *state=context+5;
    u32 *records=(u32 *)(unsigned long)context[7];
    u32 index=context[8];
    DMA_LOCAL(u32 *,object,"$2");
    DMA_LOCAL(u32 *,linked,"$3");
    DMA_LOCAL(u32,callback,"$4");
    DMA_LOCAL(s32,delay,"$5");
    u32 handle;
    if(!(records[index*9+1]&4)){
        object=(u32 *)(unsigned long)context[5];
        linked=(u32 *)(unsigned long)object[22];
        if(linked==context){
            object[22]=0;
            object=(u32 *)(unsigned long)linked[5];
            object[5]&=~D_8007F96C;
        }
    }
    handle=state[5];
    if(handle){
        if(state[6]==(u32)(s32)D_80081830[handle*8+1])func_80048068(handle);
        records=(u32 *)(unsigned long)state[2];index=state[3];
        if((records[index*9+1]&2) && D_80081830[0]<D_800D5924){
            D_80106000[3]|=1;
            callback=(u32)(unsigned long)func_8002F42C;delay=0;goto dispatch;
        }
    }
    callback=D_80106000[1];DMA_KEEP(callback);delay=-1;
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

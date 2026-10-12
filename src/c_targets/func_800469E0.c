/* Find the first active player slot referring to this 756-byte model record. */
#include "offroad_dma_matching.h"
extern s32 D_8006DA10;
extern u32 D_800D5310[];
extern u8 D_80103BF0[];
s32 func_800469E0(u32 object)
{
    s32 index=0,count;
    DMA_LOCAL(s32,initial,"$2")=D_8006DA10;
    u32 base;
    u32 *slot;
    SCHEDULER_RESULT(s32,result);
#ifndef OFFROAD_HOST_TEST
    u32 frame[2];
#endif
    if(initial>0){base=(u32)(unsigned long)D_80103BF0;count=initial;slot=D_800D5310;do {
        if(object==*slot*756+base){result=index;goto done;}
        index++;slot++;
    }while(index<count);}
    result=-1;
done:
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=m"(frame));
#endif
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();

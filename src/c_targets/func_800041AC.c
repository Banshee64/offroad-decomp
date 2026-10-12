/* Allocate descriptor state and publish its first object values; null on exhaustion. */
#include "offroad_dma_matching.h"
extern u32 D_8012C338,D_80105EAC;
u32 func_800041AC(u32 *object,u32 *descriptor)
{
    DMA_LOCAL(u32 *,entry,"$6")=(u32 *)(unsigned long)D_8012C338;
    u32 next;
    SCHEDULER_RESULT(u32,result);
    if(!entry){DMA_KEEP(entry);result=0;goto done;}
    next=entry[0];
    entry[3]=0;entry[1]=(u32)(unsigned long)object;
    entry[4]=(u32)(unsigned long)descriptor;entry[0]=D_80105EAC;
    entry[2]=descriptor[1];object[21]=descriptor[2];
    D_80105EAC=(u32)(unsigned long)entry;D_8012C338=next;
    if(entry[2]&0x10000000){
        object[23]=descriptor[2]|0x60000000;
        entry[3]++;
        entry[2]=descriptor[3];object[21]=descriptor[4];
    }
    result=(u32)(unsigned long)entry;
done:
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();

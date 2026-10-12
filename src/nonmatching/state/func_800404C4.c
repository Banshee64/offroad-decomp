/* Search an inclusive candidate range; preserve the winner on total failure. */
#include "offroad_dma_matching.h"
extern u32 D_8009714C,D_8012C4FC;
extern s32 func_80040648(u32,u32,float);
s32 func_800404C4(u32 *object)
{
    u32 remaining=object[10],base=object[11],offset=0;
    SCHEDULER_RESULT(s32,result);
    do{
        result=func_80040648(base+offset,object[8],-1.0f);
        DMA_KEEP(result);
        remaining--;
        if(result==1)goto found;
        offset+=D_8009714C;
    }while((s32)remaining>=0);
    result=0;goto done;
found:
    D_8012C4FC=offset;result=1;
done:
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();

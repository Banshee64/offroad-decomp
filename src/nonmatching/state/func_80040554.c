/* Try cached offsets first, then the inclusive range using the captured base. */
#include "offroad_dma_matching.h"
extern u32 *D_800963BC;
extern u32 D_8009714C,D_8012C4FC;
extern s32 func_80040648(u32,u32,float);
s32 func_80040554(u32 *object,s32 count)
{
    u32 offset,i,remaining;
    DMA_LOCAL(u32 *,saved,"$22")=object;
    DMA_LOCAL(u32,base,"$21")=object[11];
    DMA_LOCAL(s32,success,"$20");
    SCHEDULER_RESULT(s32,result);
    if(count>0){
        remaining=(u32)count-1;i=0;
        success=1;
        do{
            offset=D_800963BC[i];
            if((s32)offset>=0 && func_80040648(object[11]+offset,object[8],0.0f)==success)goto found;
            remaining--;i++;
        }while((s32)remaining>=0);
    }
    remaining=saved[10];offset=0;
    do{
        result=func_80040648(base+offset,object[8],1.0f);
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

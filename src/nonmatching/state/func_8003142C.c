#include "offroad_dma_matching.h"
extern s32 D_8006DA10,D_800D5310[];
extern u32 D_80103BF0[];
s32 func_8003142C(u32 *model)
{
    DMA_LOCAL(s32, count, "$2")=D_8006DA10;
    DMA_LOCAL(s32, i, "$5")=0;
    SCHEDULER_RESULT(s32,result);
#ifndef OFFROAD_HOST_TEST
    u32 reserved;
#endif
    if(count>0) {
        DMA_LOCAL(u32 *, base, "$8")=D_80103BF0;
        DMA_LOCAL(s32, limit, "$7")=count;
        DMA_LOCAL(s32 *, ids, "$6")=D_800D5310;
        do {
            if(model==(u32 *)((u32)*ids*756+(unsigned long)base)) {
                result=i;
                goto done;
            }
            i++;
            ids++;
        } while(i<limit);
    }
    result=0;
done:
#ifndef OFFROAD_HOST_TEST
    __asm__("" : "=m"(reserved));
#endif
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();

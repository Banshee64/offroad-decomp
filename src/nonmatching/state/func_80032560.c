#include "offroad_dma_matching.h"
extern s32 D_80102210, D_800D5310, D_80101B1C;
extern u32 D_80103BF0[];
extern s32 D_80103C24[];
s32 func_80032560(s32 threshold)
{
    SCHEDULER_RESULT(s32, result);
#ifndef OFFROAD_HOST_TEST
    u32 reserved;
#endif
    if (D_80102210==1) {
        result=D_80103C24[D_800D5310*189] >= threshold;
    } else {
        DMA_LOCAL(s32, count, "$2")=D_80101B1C;
        DMA_LOCAL(s32, i, "$5")=0;
        DMA_LOCAL(s32, limit, "$6");
        DMA_LOCAL(u32, offset, "$3");
        if(count>0) {
            limit=count;
            offset=0;
            do {
                if (*(u32 *)(offset+(unsigned long)D_80103BF0)&1) {
                    if(*(s32 *)(offset+(unsigned long)D_80103C24) >= threshold) {
                        result=1;
                        goto done;
                    }
                }
                i++;
                offset+=756;
            } while(i<limit);
        }
        result=0;
    }
done:
#ifndef OFFROAD_HOST_TEST
    __asm__("" : "=m"(reserved));
#endif
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();

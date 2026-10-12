#include "offroad_dma_matching.h"
extern s32 D_80102210, D_800D5310, D_80101B1C;
extern u32 D_80103BF0[];
extern s32 D_80103C44[];
s32 func_8003249C(s32 lower, s32 upper)
{
    SCHEDULER_RESULT(s32, result);
#ifndef OFFROAD_HOST_TEST
    u32 reserved;
#endif
    if (D_80102210==1) {
        DMA_LOCAL(s32, value, "$6")=D_80103C44[D_800D5310*189];
        DMA_LOCAL(s32, inside, "$3")=0;
        if (lower < value) {
            inside=value < upper;
            DMA_KEEP(inside);
        }
        result=inside;
    } else {
        DMA_LOCAL(s32, count, "$2")=D_80101B1C;
        DMA_LOCAL(s32, i, "$7")=0;
        DMA_LOCAL(s32, limit, "$8");
        DMA_LOCAL(u32, offset, "$6");
        if(count>0) {
            limit=count;
            offset=0;
            do {
                if (*(u32 *)(offset+(unsigned long)D_80103BF0)&1) {
                    DMA_LOCAL(s32, value, "$3")=*(s32 *)(offset+(unsigned long)D_80103C44);
                    DMA_LOCAL(s32, below, "$2")=lower < value;
                    DMA_KEEP(below);
                    if(below) {
                        DMA_LOCAL(s32, above, "$2")=value < upper;
                        DMA_KEEP(above);
                        if(above) {
                            result=1;
                            goto done;
                        }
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

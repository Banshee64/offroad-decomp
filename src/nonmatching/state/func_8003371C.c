#include "offroad_dma_matching.h"
extern u32 * volatile D_80082730,* volatile D_80106000;
extern volatile u32 D_8012C268,D_80101F58;
extern u32 D_80101D58,D_8009615C,D_800D4264;
extern void func_80033794(void),func_80043EBC(u32,s32);
void func_8003371C(void)
{
    u32 cost=D_80082730[9];
    u32 total=D_8012C268+D_80101F58;
    DMA_LOCAL(u32 *, context, "$4")=D_80106000;
    D_80101D58=-1;
    context[5]=total;
    context[6]=20;
    D_8009615C=total;
    D_800D4264=cost;
    func_80043EBC((u32)(unsigned long)func_80033794,1);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

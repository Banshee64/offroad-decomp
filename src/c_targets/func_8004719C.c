/* Trigger the update only when flag 0x100 is set and the signed count is at least 15. */
#include "offroad_dma_matching.h"
extern u32 D_801021FC;
extern s32 D_8012C2D0;
extern void func_8004714C(void);
void func_8004719C(void)
{
    DMA_LOCAL(u32 *,flags,"$2")=&D_801021FC;
    DMA_KEEP(flags);
    if((*flags&256) && D_8012C2D0>=15)func_8004714C();
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

/* Reset three fields of a 16-byte runtime slot, then notify handle + 1. */
#include "offroad_dma_matching.h"
typedef struct {s16 a,b,c,d;u32 unused;float scale;} RuntimeSlot;
extern volatile RuntimeSlot D_80103380[];
extern void func_80054718(u32);
void func_80048068(u32 handle)
{
    DMA_LOCAL(float,scale,"$f0")=1.0f;
#ifndef OFFROAD_HOST_TEST
    /* Keep the FPU delay NOP ahead of the index calculation. */
    __asm__("nop" : "=f"(scale), "=r"(handle) : "0"(scale), "1"(handle));
#endif
    D_80103380[handle].b=-1;
    D_80103380[handle].scale=scale;
    D_80103380[handle].d=0;
    func_80054718(handle+1);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

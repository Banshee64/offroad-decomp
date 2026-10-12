#include "offroad_dma_matching.h"
extern u32 D_8007F970;
extern u32 func_800041AC(u32 *, u32);
extern void func_800448E8(u32 *);
void func_80044894(u32 *object)
{
    if (object[5] & D_8007F970) {
        DMA_LOCAL(u32, value, "$5") = object[21];
        DMA_KEEP(value);
        DMA_NOP();
        object[22] = func_800041AC(object, value);
    }
    func_800448E8(object);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

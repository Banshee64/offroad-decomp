#include "offroad_dma_matching.h"
extern u32 D_8007F96C, D_8006D2B4[];
extern u32 *func_80043E28(u32, u32);
u32 *func_800287E0(u32 *object, u32 index, u32 group)
{
    SCHEDULER_RESULT(u32 *, child);
    child = func_80043E28(D_8006D2B4[index], (group << 16) | 0xA00);
    if (child) {
        child[5] = (u32)(unsigned long)object;
        object[22] = (u32)(unsigned long)child;
    } else {
        child = 0;
        object[5] &= ~D_8007F96C;
    }
    SCHEDULER_RETURN_BARRIER(child);
    return child;
}
SCHEDULER_RETURN_TAIL();
